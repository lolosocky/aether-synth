// MpcConvolver.h - Aether's convolution reverb on the MPC: plugin/SplitConvolver.h without JUCE.
//
// The tail [2P, end) is SplitConvolver's (uniform partitions of P samples, the work for each output block spread
// over the P samples before it plays). The head [0, 2P), which the desktop gives to JUCE's zero-latency convolver,
// is a uniformly partitioned convolution in blocks of B = 128 samples here, so the whole reverb plays B samples
// (2.9 ms at 44.1 kHz) late: the tail is delayed to match. On a reverb send that is a sliver more pre-delay.
// FFTs: a plain radix-2 complex FFT (Fft below), with JUCE's real-only packing and scaling.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <memory>
#include <mutex>
#include <vector>

namespace lgnmpc {

// In-place complex FFT of size n (a power of two) on interleaved re/im floats.
class Fft {
public:
    void init(int order) {
        n = 1 << order;
        rev.assign((size_t)n, 0);
        for (int i = 0, j = 0; i < n; i++) {
            rev[(size_t)i] = j;
            int bit = n >> 1;
            while (j & bit) { j ^= bit; bit >>= 1; }
            j |= bit;
        }
        tw.assign((size_t)n, 0.0f);
        for (int i = 0; i < n / 2; i++) { const double a = -2.0 * M_PI * i / n; tw[(size_t)2 * i] = (float)std::cos(a); tw[(size_t)2 * i + 1] = (float)std::sin(a); }
    }
    int size() const { return n; }
    void complexFft(float* d, bool inverse) const {
        for (int i = 0; i < n; i++) { const int j = rev[(size_t)i]; if (j > i) { std::swap(d[2 * i], d[2 * j]); std::swap(d[2 * i + 1], d[2 * j + 1]); } }
        for (int len = 2; len <= n; len <<= 1) {
            const int half = len >> 1, step = n / len;
            for (int s = 0; s < n; s += len) {
                for (int k = 0; k < half; k++) {
                    const float wr = tw[(size_t)2 * k * step], wi = inverse ? -tw[(size_t)2 * k * step + 1] : tw[(size_t)2 * k * step + 1];
                    float* a = d + 2 * (s + k); float* b = d + 2 * (s + k + half);
                    const float br = b[0] * wr - b[1] * wi, bi = b[0] * wi + b[1] * wr;
                    b[0] = a[0] - br; b[1] = a[1] - bi; a[0] += br; a[1] += bi;
                }
            }
        }
    }
    // d: 2n floats; the first n are real input. Out: interleaved complex bins 0..n-1 (as JUCE's real-only forward).
    void forwardReal(float* d) const {
        for (int i = n - 1; i >= 0; i--) { d[2 * i] = d[i]; d[2 * i + 1] = 0.0f; }
        complexFft(d, false);
    }
    // d: n interleaved complex bins (conjugate-symmetric). Out: the real signal in d[0..n), scaled by 1/n (as JUCE).
    void inverseReal(float* d) const {
        complexFft(d, true);
        const float s = 1.0f / (float)n;
        for (int i = 0; i < n; i++) d[i] = d[2 * i] * s;
    }
private:
    int n = 0; std::vector<int> rev; std::vector<float> tw;
};

class MpcConvolver {
public:
    void prepare(double sampleRate, int maxBlock, double maxSeconds = 15.5) {
        std::lock_guard<std::mutex> cl(cfgLock);
        sr = sampleRate;
        P = sampleRate <= 50000 ? 2048 : sampleRate <= 100000 ? 4096 : 8192;
        N = 2 * P; NB = P + 1;
        fft.init((int)std::lround(std::log2((double)N)));
        Kmax = (int)std::ceil(maxSeconds * sampleRate / P) + 1;
        for (int c = 0; c < 2; c++) {
            fdlRe[c].assign((size_t)Kmax * NB, 0.0f); fdlIm[c].assign((size_t)Kmax * NB, 0.0f);
            for (auto& b : in[c]) b.assign((size_t)P, 0.0f);
            for (auto& o : out[c]) o.assign((size_t)P, 0.0f);
            for (int j = 0; j < 2; j++) { accRe[j][c].assign((size_t)NB, 0.0f); accIm[j][c].assign((size_t)NB, 0.0f); }
            tailOut[c].assign((size_t)std::max(1, maxBlock), 0.0f);
            delay[c].assign((size_t)HB, 0.0f);
            hIn[c].assign((size_t)HB, 0.0f); hOut[c].assign((size_t)HB, 0.0f);
            hFdlRe[c].assign((size_t)HK * (HB + 1), 0.0f); hFdlIm[c].assign((size_t)HK * (HB + 1), 0.0f);
            hPrev[c].assign((size_t)HB, 0.0f);
        }
        hfft.init((int)std::lround(std::log2((double)(2 * HB))));
        work.assign((size_t)N * 2, 0.0f); work2.assign((size_t)N * 2, 0.0f); hwork.assign((size_t)HB * 4, 0.0f);
        fade.assign((size_t)P, 0.0f);
        for (int i = 0; i < P; i++) fade[(size_t)i] = (float)(0.5 - 0.5 * std::cos(M_PI * (i + 0.5) / P));
        { std::lock_guard<std::mutex> sl(lock); retired.reserve(16); }
        reset();
        for (int c = 0; c < 2; c++) { std::fill(fdlRe[c].begin(), fdlRe[c].end(), 0.0f); std::fill(fdlIm[c].begin(), fdlIm[c].end(), 0.0f); }
        prepared = true;
    }

    void reset() {
        for (int c = 0; c < 2; c++) {
            for (auto& b : in[c]) std::fill(b.begin(), b.end(), 0.0f);
            for (auto& o : out[c]) std::fill(o.begin(), o.end(), 0.0f);
            std::fill(delay[c].begin(), delay[c].end(), 0.0f);
            std::fill(hIn[c].begin(), hIn[c].end(), 0.0f); std::fill(hOut[c].begin(), hOut[c].end(), 0.0f);
            std::fill(hFdlRe[c].begin(), hFdlRe[c].end(), 0.0f); std::fill(hFdlIm[c].begin(), hFdlIm[c].end(), 0.0f);
            std::fill(hPrev[c].begin(), hPrev[c].end(), 0.0f);
        }
        clearAcc();
        fdlNewest = 0; fdlCount = 0; pos = 0; unit = 0; wDone = 0; fill = 2; outCur = 0; firstJob = true;
        hPos = 0; hNewest = 0; dPos = 0;
        if (fadingOut) bury(fadingOut);
    }

    // Any thread but the audio thread: builds the head and tail partitions; the audio thread picks them up at its next
    // partition boundary and crossfades from the previous response over one partition.
    void setImpulse(const std::vector<float>& L, const std::vector<float>& R) {
        std::lock_guard<std::mutex> cl(cfgLock);
        if (!prepared) return;
        const int len = (int)std::min(L.size(), R.size());
        auto t = std::make_shared<Tail>();
        t->K = std::max(0, std::min(Kmax, (len - 2 * P + P - 1) / P));
        std::vector<float> w((size_t)N * 2);
        for (int c = 0; c < 2; c++) {
            const float* src = c ? R.data() : L.data();
            t->re[c].assign((size_t)t->K * NB, 0.0f); t->im[c].assign((size_t)t->K * NB, 0.0f);
            for (int k = 0; k < t->K; k++) {
                std::fill(w.begin(), w.end(), 0.0f);
                const int s0 = 2 * P + k * P, cnt = std::min(P, len - s0);
                for (int i = 0; i < cnt; i++) w[(size_t)i] = src[s0 + i];
                fft.forwardReal(w.data());
                float* gr = t->re[c].data() + (size_t)k * NB; float* gi = t->im[c].data() + (size_t)k * NB;
                for (int b = 0; b < NB; b++) { gr[b] = w[(size_t)2 * b]; gi[b] = w[(size_t)2 * b + 1]; }
            }
            // head: the first 2P samples in HK partitions of HB
            const int HNB = HB + 1;
            t->hre[c].assign((size_t)HK * HNB, 0.0f); t->him[c].assign((size_t)HK * HNB, 0.0f);
            std::vector<float> hw((size_t)HB * 4);
            for (int k = 0; k < HK; k++) {
                std::fill(hw.begin(), hw.end(), 0.0f);
                const int s0 = k * HB, cnt = std::max(0, std::min(HB, std::min(len, 2 * P) - s0));
                for (int i = 0; i < cnt; i++) hw[(size_t)i] = src[s0 + i];
                hfft.forwardReal(hw.data());
                for (int b = 0; b < HNB; b++) { t->hre[c][(size_t)k * HNB + b] = hw[(size_t)2 * b]; t->him[c][(size_t)k * HNB + b] = hw[(size_t)2 * b + 1]; }
            }
        }
        std::lock_guard<std::mutex> sl(lock);
        pending = std::move(t);
    }

    void collectGarbage() { std::lock_guard<std::mutex> sl(lock); retired.clear(); }

    // Audio thread. In place, stereo (the wet signal, HB samples late); n must not exceed prepare()'s maxBlock.
    void process(float* L, float* R, int n) {
        if (!prepared || n <= 0 || n > (int)tailOut[0].size()) return;
        float* io[2] = { L, R };
        for (int i = 0; i < n;) {
            const int m = std::min(n - i, P - pos);
            for (int c = 0; c < 2; c++) {
                std::copy(io[c] + i, io[c] + i + m, in[c][fill].begin() + pos);
                std::copy(out[c][outCur].begin() + pos, out[c][outCur].begin() + pos + m, tailOut[c].begin() + i);
            }
            pos += m; i += m;
            work_until(pos == P ? 1.0 : (double)pos / P);
            if (pos == P) boundary();
        }
        // head (latency HB) plus the tail delayed by HB to match
        for (int i = 0; i < n; i++) {
            for (int c = 0; c < 2; c++) {
                const float x = io[c][i];
                hIn[c][(size_t)hPos] = x;
                const float tail = delay[c][(size_t)dPos];
                delay[c][(size_t)dPos] = tailOut[c][(size_t)i];
                io[c][i] = hOut[c][(size_t)hPos] + tail;
            }
            dPos = (dPos + 1) % HB;
            if (++hPos == HB) { hPos = 0; headBlock(); }
        }
    }

private:
    static constexpr int HB = 128, HK = 32;   // head: 32 partitions of 128 = the first 4096 samples (2P at 44.1 / 48 kHz)
    struct Tail { int K = 0; std::vector<float> re[2], im[2], hre[2], him[2]; };
    static constexpr double kFftWeight = 6;

    void headBlock() {
        const Tail* t = active.get();
        const int HNB = HB + 1;
        hNewest = (hNewest + 1) % HK;
        for (int c = 0; c < 2; c++) {
            float* w = hwork.data();
            std::copy(hPrev[c].begin(), hPrev[c].end(), w); std::copy(hIn[c].begin(), hIn[c].end(), w + HB);
            std::copy(hIn[c].begin(), hIn[c].end(), hPrev[c].begin());
            std::fill(w + 2 * HB, w + 4 * HB, 0.0f);
            hfft.forwardReal(w);
            float* xr = hFdlRe[c].data() + (size_t)hNewest * HNB; float* xi = hFdlIm[c].data() + (size_t)hNewest * HNB;
            for (int b = 0; b < HNB; b++) { xr[b] = w[2 * b]; xi[b] = w[2 * b + 1]; }
            if (!t || t->hre[c].empty()) { std::fill(hOut[c].begin(), hOut[c].end(), 0.0f); continue; }
            std::fill(w, w + 4 * HB, 0.0f);
            for (int k = 0; k < HK; k++) {
                const int slot = (hNewest - k + HK) % HK;
                const float* ar = hFdlRe[c].data() + (size_t)slot * HNB; const float* ai = hFdlIm[c].data() + (size_t)slot * HNB;
                const float* gr = t->hre[c].data() + (size_t)k * HNB; const float* gi = t->him[c].data() + (size_t)k * HNB;
                for (int b = 0; b < HNB; b++) { w[2 * b] += ar[b] * gr[b] - ai[b] * gi[b]; w[2 * b + 1] += ar[b] * gi[b] + ai[b] * gr[b]; }
            }
            for (int b = HNB; b < 2 * HB; b++) { w[2 * b] = w[2 * (2 * HB - b)]; w[2 * b + 1] = -w[2 * (2 * HB - b) + 1]; }
            hfft.inverseReal(w);
            std::copy(w + HB, w + 2 * HB, hOut[c].begin());
        }
    }

    int jobK() const { return std::max(active ? active->K : 0, fadingOut ? fadingOut->K : 0); }
    double weight(int u, int K) const { return (u < 2 || u >= K + 2) ? kFftWeight : 1.0; }
    void work_until(double frac) {
        const int K = jobK(), U = K + 4;
        const double total = 4 * kFftWeight + K;
        const double target = frac >= 1.0 ? 1e300 : total * frac;
        while (unit < U && wDone + weight(unit, K) <= target + 1e-9) { runUnit(unit, K); wDone += weight(unit, K); unit++; }
    }
    void runUnit(int u, int K) { if (u < 2) { forward(u); return; } if (u < K + 2) { mac(u - 2); return; } inverse(u - (K + 2)); }
    void forward(int c) {
        if (firstJob) return;
        const int older = (fill + 1) % 3, newer = (fill + 2) % 3;
        float* w = work.data();
        std::copy(in[c][older].begin(), in[c][older].end(), w); std::copy(in[c][newer].begin(), in[c][newer].end(), w + P);
        std::fill(w + N, w + 2 * N, 0.0f);
        fft.forwardReal(w);
        float* xr = fdlRe[c].data() + (size_t)fdlNewest * NB; float* xi = fdlIm[c].data() + (size_t)fdlNewest * NB;
        for (int b = 0; b < NB; b++) { xr[b] = w[2 * b]; xi[b] = w[2 * b + 1]; }
    }
    void mac(int k) {
        if (k >= fdlCount) return;
        const int slot = (fdlNewest - k + Kmax) % Kmax;
        for (int j = 0; j < 2; j++) {
            const Tail* t = j == 0 ? active.get() : fadingOut.get();
            if (!t || k >= t->K) continue;
            for (int c = 0; c < 2; c++) {
                const float* xr = fdlRe[c].data() + (size_t)slot * NB; const float* xi = fdlIm[c].data() + (size_t)slot * NB;
                const float* gr = t->re[c].data() + (size_t)k * NB; const float* gi = t->im[c].data() + (size_t)k * NB;
                float* ar = accRe[j][c].data(); float* ai = accIm[j][c].data();
                for (int b = 0; b < NB; b++) { ar[b] += xr[b] * gr[b] - xi[b] * gi[b]; ai[b] += xr[b] * gi[b] + xi[b] * gr[b]; }
            }
        }
    }
    void toTime(int j, int c, float* dst) {
        float* w = work2.data(); const float* ar = accRe[j][c].data(); const float* ai = accIm[j][c].data();
        for (int b = 0; b < NB; b++) { w[2 * b] = ar[b]; w[2 * b + 1] = ai[b]; }
        for (int b = NB; b < N; b++) { w[2 * b] = ar[N - b]; w[2 * b + 1] = -ai[N - b]; }
        fft.inverseReal(w);
        std::copy(w + P, w + N, dst);
    }
    void inverse(int c) {
        float* d = out[c][1 - outCur].data();
        if (active) toTime(0, c, d); else std::fill(d, d + P, 0.0f);
        if (fadingOut) {
            float* o = work.data();
            toTime(1, c, o);
            for (int i = 0; i < P; i++) d[i] = d[i] * fade[(size_t)i] + o[i] * (1.0f - fade[(size_t)i]);
        }
    }
    void boundary() {
        outCur = 1 - outCur;
        if (fadingOut) bury(fadingOut);
        {
            std::unique_lock<std::mutex> sl(lock, std::try_to_lock);
            if (sl.owns_lock()) {
                for (auto& g : graves) if (g && retired.size() < retired.capacity()) retired.push_back(std::move(g));
                if (pending) { if (active) fadingOut = std::move(active); active = std::move(pending); pending.reset(); }
            }
        }
        fill = (fill + 1) % 3;
        fdlNewest = (fdlNewest + 1) % Kmax; fdlCount = std::min(Kmax, fdlCount + 1);
        firstJob = false;
        clearAcc();
        pos = 0; unit = 0; wDone = 0;
    }
    void clearAcc() { for (int j = 0; j < 2; j++) for (int c = 0; c < 2; c++) { std::fill(accRe[j][c].begin(), accRe[j][c].end(), 0.0f); std::fill(accIm[j][c].begin(), accIm[j][c].end(), 0.0f); } }
    void bury(std::shared_ptr<const Tail>& t) { for (auto& g : graves) if (!g) { g = std::move(t); break; } t.reset(); }

    double sr = 48000; bool prepared = false;
    int P = 2048, N = 4096, NB = 2049, Kmax = 1;
    Fft fft, hfft;
    std::vector<float> fdlRe[2], fdlIm[2], in[2][3], out[2][2], accRe[2][2], accIm[2][2], work, work2, fade, tailOut[2];
    std::vector<float> delay[2], hIn[2], hOut[2], hFdlRe[2], hFdlIm[2], hPrev[2], hwork;
    int fdlNewest = 0, fdlCount = 0, pos = 0, unit = 0, fill = 2, outCur = 0; double wDone = 0; bool firstJob = true;
    int hPos = 0, hNewest = 0, dPos = 0;
    std::shared_ptr<const Tail> active, fadingOut, pending, graves[8];
    std::vector<std::shared_ptr<const Tail>> retired;
    std::mutex lock, cfgLock;
};

} // namespace lgnmpc
