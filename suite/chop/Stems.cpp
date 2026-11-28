// Demucs v4 inference driver for LGN Chop. Mirrors demucs.cpp's demucs_inference (normalise, one random
// shift, 7.8 s segments with 25% overlap and a triangular cross-fade) but runs the segments in parallel.
#include "Stems.h"
#include "model.hpp"
#include "dsp.hpp"
#include "tensor.hpp"
#include <Eigen/Dense>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <mutex>
#include <random>
#include <thread>
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
 #include <xmmintrin.h>
#endif
#if defined(__x86_64__) || defined(_M_X64)
 #if defined(_MSC_VER)
  #include <intrin.h>
 #else
  #include <cpuid.h>
 #endif
#endif

namespace lgn::stems {

struct Model { demucscpp::demucs_model m; };

std::shared_ptr<Model> load(const std::string& path, std::string& err) {
    {   std::ifstream f(path, std::ios::binary);
        if (!f) { err = "Model file not found: " + path; return nullptr; }
        int magic = 0; f.read(reinterpret_cast<char*>(&magic), 4);
        if (magic != 0x646d6334) { err = "Not a 4-stem Demucs v4 model: " + path; return nullptr; }
    }
    auto m = std::make_shared<Model>();
    try {
        if (!demucscpp::load_demucs_model(path, &m->m)) { err = "Could not read the model file"; return nullptr; }
    } catch (const std::exception& e) { err = e.what(); return nullptr; }
    return m;
}

bool cpuSupported() {
#if defined(__x86_64__) || defined(_M_X64)
    int r[4] = {};
  #if defined(_MSC_VER)
    __cpuidex(r, 7, 0); const bool avx2 = (r[1] & (1 << 5)) != 0;
    __cpuid(r, 1); const bool fma = (r[2] & (1 << 12)) != 0, osx = (r[2] & (1 << 27)) != 0;
  #else
    unsigned a, b, c, d;
    __cpuid_count(7, 0, a, b, c, d); const bool avx2 = (b & (1u << 5)) != 0;
    __cpuid(1, a, b, c, d); const bool fma = (c & (1u << 12)) != 0, osx = (c & (1u << 27)) != 0;
    (void) r;
  #endif
    return avx2 && fma && osx;
#else
    return true;
#endif
}

namespace {
struct Cancelled {};
// Denormal floats make the attention and decoder layers several times slower on x86.
void flushDenormals() {
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
    _mm_setcsr(_mm_getcsr() | 0x8040);   // FTZ | DAZ
#elif defined(__aarch64__) && !defined(_MSC_VER)
    uint64_t fpcr; __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr)); __asm__ volatile("msr fpcr, %0" :: "r"(fpcr | (1ull << 24)));
#endif
}
// the zero padding demucs.cpp uses around a short segment: floor(total/2) on the left
int leftPad(int total) { return (int)std::floor(total / 2.0f); }

// one model over the whole (normalised, shifted) mix: segments in parallel, weighted overlap-add
bool splitInference(const demucscpp::demucs_model& model, const Eigen::MatrixXf& mix, Eigen::Tensor3dXf& out,
                    int threads, const std::atomic<bool>& cancel, const std::function<void(float)>& progress, float p0, float pSpan) {
    const int segment = (int)(demucscpp::SEGMENT_LEN_SECS * demucscpp::SUPPORTED_SAMPLE_RATE);
    const int stride = (int)((1 - demucscpp::OVERLAP) * segment);
    const int length = (int)mix.cols();
    out = Eigen::Tensor3dXf(kStems, 2, length); out.setZero();
    Eigen::VectorXf weight(segment); weight.setZero();
    weight.head(segment / 2) = Eigen::VectorXf::LinSpaced(segment / 2, 1, (float)(segment / 2));
    weight.tail(segment / 2) = weight.head(segment / 2).reverse();
    weight /= weight.maxCoeff();
    weight = weight.array().pow(demucscpp::TRANSITION_POWER);
    Eigen::VectorXf sumWeight = Eigen::VectorXf::Zero(length);

    std::vector<int> offsets; for (int o = 0; o < length; o += stride) offsets.push_back(o);
    std::atomic<int> next{ 0 }, done{ 0 };
    std::atomic<bool> failed{ false };
    std::mutex lock;
    auto worker = [&] {
        flushDenormals();
        demucscpp::demucs_segment_buffers buffers(2, segment, kStems);
        demucscpp::stft_buffers stftBuf(buffers.padded_segment_samples);
        // demucs.cpp reports progress between layers; throwing from there is how a cancel stops a segment early
        auto quiet = [&cancel](float, const std::string&) { if (cancel.load()) throw Cancelled{}; };
        for (;;) {
            const int i = next.fetch_add(1);
            if (i >= (int)offsets.size() || cancel.load() || failed.load()) return;
            const int offset = offsets[(size_t)i];
            const int chunkLen = std::min(segment, length - offset);
            const int left = leftPad(segment - chunkLen);
            buffers.mix.setZero();
            buffers.mix.block(0, left, 2, chunkLen) = mix.block(0, offset, 2, chunkLen);
            try { demucscpp::model_inference(model, buffers, stftBuf, quiet, 0.0f, 0.0f); }
            catch (const Cancelled&) { return; }
            catch (...) { failed = true; return; }   // out of memory, most likely
            {   std::lock_guard<std::mutex> g(lock);
                for (int s = 0; s < kStems; s++)
                    for (int c = 0; c < 2; c++)
                        for (int k = 0; k < chunkLen && offset + k < length; k++)
                            out(s, c, offset + k) += weight(k % chunkLen) * buffers.targets_out(s, c, k + left);
                for (int k = 0; k < chunkLen && offset + k < length; k++) sumWeight(offset + k) += weight(k % chunkLen);
            }
            const int d = done.fetch_add(1) + 1;
            if (progress) progress(p0 + pSpan * (float)d / (float)offsets.size());
        }
    };
    const int nThreads = std::max(1, std::min(threads, (int)offsets.size()));
    std::vector<std::thread> pool;
    for (int t = 1; t < nThreads; t++) pool.emplace_back(worker);
    worker();
    for (auto& t : pool) t.join();
    if (cancel.load() || failed.load()) return false;
    for (int s = 0; s < kStems; s++)
        for (int c = 0; c < 2; c++)
            for (int k = 0; k < length; k++) out(s, c, k) /= sumWeight(k);
    return true;
}
} // namespace

bool separate(const std::vector<std::shared_ptr<Model>>& models, const float* L, const float* R, int n, Result& result,
              int threads, const std::atomic<bool>& cancel, const std::function<void(float)>& progress, unsigned seed) {
    if (models.empty() || n <= 0) return false;
    Eigen::MatrixXf audio(2, n);
    for (int i = 0; i < n; i++) { audio(0, i) = L[i]; audio(1, i) = R[i]; }
    // normalise by the mono mix's mean and standard deviation
    const Eigen::VectorXf mono = audio.colwise().mean();
    const float mean = mono.mean();
    float sd = n > 1 ? std::sqrt((mono.array() - mean).square().sum() / (float)(n - 1)) : 1.0f;
    if (!(sd > 1e-8f)) sd = 1e-8f;   // digital silence
    audio = ((audio.array() - mean) / sd).matrix();

    // one random time shift of up to half a second, undone on the output
    const int maxShift = (int)(demucscpp::MAX_SHIFT_SECS * demucscpp::SUPPORTED_SAMPLE_RATE);
    Eigen::MatrixXf padded = Eigen::MatrixXf::Zero(2, n + 2 * maxShift);
    padded.block(0, maxShift, 2, n) = audio;
    std::mt19937 rng(seed);
    const int offset = (int)(rng() % (unsigned)maxShift);
    const Eigen::MatrixXf shifted = padded.block(0, offset, 2, n + maxShift - offset);

    const bool bag = models.size() == kStems;
    for (int s = 0; s < kStems; s++) for (int c = 0; c < 2; c++) result.ch[s][c].assign((size_t)n, 0.0f);
    const int runs = bag ? kStems : 1;
    for (int r = 0; r < runs; r++) {
        Eigen::Tensor3dXf out;
        if (!splitInference(models[(size_t)r]->m, shifted, out, threads, cancel, progress, (float)r / runs, 1.0f / runs)) return false;
        for (int s = 0; s < kStems; s++) {
            if (bag && s != r) continue;
            for (int c = 0; c < 2; c++) {
                auto& dst = result.ch[s][c];
                for (int i = 0; i < n; i++) dst[(size_t)i] = out(s, c, maxShift - offset + i) * sd + mean;
            }
        }
    }
    return true;
}

} // namespace lgn::stems
