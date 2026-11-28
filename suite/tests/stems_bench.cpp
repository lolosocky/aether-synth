// Stem separation check for CI: separates raw stereo float audio (44.1 kHz) and prints the time and each
// stem's loudness over 2 s windows. With an expected profile it fails if any window is off by more than 1.5 dB,
// which catches a BLAS or compiler that computes the model differently.
#include "Stems.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 4) { std::printf("usage: stems_bench model.bin audio.f32 threads [expected.txt]\n"); return 2; }
    std::ifstream f(argv[2], std::ios::binary); f.seekg(0, std::ios::end); const size_t bytes = (size_t)f.tellg(); f.seekg(0);
    std::vector<float> s(bytes / 4); f.read(reinterpret_cast<char*>(s.data()), (std::streamsize)bytes);
    const int n = (int)(s.size() / 2); std::vector<float> L((size_t)n), R((size_t)n);
    for (int i = 0; i < n; i++) { L[(size_t)i] = s[2 * (size_t)i]; R[(size_t)i] = s[2 * (size_t)i + 1]; }
    std::string err; auto m = lgn::stems::load(argv[1], err);
    if (!m) { std::printf("load failed: %s\n", err.c_str()); return 1; }
    std::printf("cpu supported: %d\n", (int)lgn::stems::cpuSupported());
    std::atomic<bool> cancel{ false }; lgn::stems::Result res;
    const auto t0 = std::chrono::steady_clock::now();
    const bool ok = lgn::stems::separate({ m }, L.data(), R.data(), n, res, std::atoi(argv[3]), cancel, nullptr);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("separated %.1f s of audio in %.1f s (%.2fx realtime) with %s threads: %s\n", n / 44100.0, secs, n / 44100.0 / secs, argv[3], ok ? "ok" : "FAILED");
    if (!ok) return 1;
    std::vector<double> prof;
    for (int st = 0; st < 4; st++) {
        std::printf("%-7s", lgn::stems::stemName(st));
        for (int w = 0; (w + 1) * 88200 <= n; w++) {
            double e = 0; for (int i = w * 88200; i < (w + 1) * 88200; i++) e += 0.5 * (res.ch[st][0][(size_t)i] * res.ch[st][0][(size_t)i] + res.ch[st][1][(size_t)i] * res.ch[st][1][(size_t)i]);
            const double db = 10 * std::log10(e / 88200 + 1e-12); prof.push_back(db); std::printf(" %6.1f", db);
        }
        std::printf("\n");
    }
    if (argc > 4) {
        std::ifstream ex(argv[4]); std::vector<double> want; double v; while (ex >> v) want.push_back(v);
        if (want.size() != prof.size()) { std::printf("expected %zu values, got %zu\n", want.size(), prof.size()); return 1; }
        double worst = 0; for (size_t i = 0; i < want.size(); i++) if (want[i] > -50) worst = std::max(worst, std::abs(want[i] - prof[i]));
        std::printf("worst difference from the reference: %.2f dB\n", worst);
        if (worst > 1.5) { std::printf("FAIL: stems differ from the reference\n"); return 1; }
    }
    return 0;
}
