// Stem separation for LGN Chop: Demucs v4 (hybrid transformer, htdemucs) inference via demucs.cpp,
// with the song's 7.8 s segments spread over worker threads.
#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace lgn::stems {

constexpr int kStems = 4;          // in Demucs order: drums, bass, other, vocals
constexpr int kRate = 44100;       // the model's sample rate
inline const char* stemName(int i) { static const char* n[kStems] = { "Drums", "Bass", "Other", "Vocals" }; return n[i]; }

struct Model;   // a loaded set of weights
// Loads one weights file. Returns nullptr and sets err on failure.
std::shared_ptr<Model> load(const std::string& path, std::string& err);

struct Result { std::vector<float> ch[kStems][2]; };

// Separates stereo 44.1 kHz audio. With one model every stem comes from it; with four fine-tuned models
// (drums, bass, other, vocals order) each stem comes from its own specialist, as in htdemucs_ft.
// progress gets values in [0, 1]. Returns false if cancelled.
bool separate(const std::vector<std::shared_ptr<Model>>& models, const float* L, const float* R, int n, Result& out,
              int threads, const std::atomic<bool>& cancel, const std::function<void(float)>& progress, unsigned seed = 1);

// true when this CPU can run the build of the inference code (AVX2 + FMA on x86)
bool cpuSupported();

} // namespace lgn::stems
