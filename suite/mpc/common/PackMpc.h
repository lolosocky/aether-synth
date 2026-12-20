// PackMpc.h - loads an MPC sample pack (Content/<Name>.lgnpk, made by mpc/make_pack.py) for LGN's sampled
// instruments: an instrument's recordings are read from the card the first time a player needs them, on a worker
// thread, and shared by every instance of the plugin. The audio thread picks up new snapshots with a try-lock.
#pragma once
#include "lgn_mpc.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace lgnmpc {

// Zone: the engine's zone type (SamplerZone, BrassZone); Lib: its library (zones + index()).
template <typename Zone, typename Lib>
class PackLoader {
public:
    struct Setup {
        std::string file;                                   // e.g. "LGN Strings.lgnpk" (in Content/)
        int numInsts = 1;
        std::function<int(const std::string&)> instOf, artOf;   // name in the pack -> index, -1 to skip
        std::function<void(Lib&)> init;                      // set up an empty library before its zones are added
    };
    void configure(Setup s) { setup = std::move(s); }
    std::shared_ptr<const Lib> tryLibrary() {
        std::unique_lock<std::mutex> l(lock, std::try_to_lock);
        return l.owns_lock() ? lib : nullptr;
    }
    void want(uint64_t mask) {
        if ((wanted.fetch_or(mask) & mask) != mask) { std::lock_guard<std::mutex> l(wake); kick = true; cv.notify_one(); }
    }
    bool ready(uint64_t mask) const { return (loadedMask.load() & mask) == mask; }
    bool found() const { return ok; }
    // Every instance retains the pack while it lives. When the last one goes, the worker stops and the samples are
    // freed, so nothing keeps running (or holds memory) once the MPC unloads the plugin.
    void retain() { std::lock_guard<std::mutex> g(users_); if (users++ == 0) start(); }
    void release() { std::lock_guard<std::mutex> g(users_); if (users > 0 && --users == 0) shutdown(); }
    void start() {
        if (started.exchange(true)) return;
        open();
        if (std::getenv("LGN_SAMPLER_SYNC")) { for (int i = 0; i < setup.numInsts; i++) decode(i); return; }
        worker = std::thread([this] { run(); });
    }
    ~PackLoader() { shutdown(); }
    void shutdown() {
        { std::lock_guard<std::mutex> l(wake); quit = true; cv.notify_one(); }
        if (worker.joinable()) worker.join();
        if (file) { std::fclose(file); file = nullptr; }
        { std::lock_guard<std::mutex> g(lock); lib.reset(); retired.clear(); }
        entries.clear(); ok = false;
        wanted = 0; loadedMask = 0; kick = false; quit = false; started = false;
    }
private:
    struct Entry { Zone zone; int channels = 2; uint64_t offset = 0; };
    template <typename T> bool rd(T& v) { return std::fread(&v, sizeof(T), 1, file) == 1; }
    void open() {
        const std::string path = ::mpc::contentPath(setup.file);
        file = std::fopen(path.c_str(), "rb");
        if (!file) { ::mpc::log("samples not found: %s", path.c_str()); return; }
        char magic[8]; uint32_t version = 0, nn = 0, nz = 0;
        if (std::fread(magic, 1, 8, file) != 8 || std::memcmp(magic, "LGNMPCPK", 8) != 0 || !rd(version) || !rd(nn) || !rd(nz)) return;
        std::vector<std::string> names;
        for (uint32_t i = 0; i < nn; i++) {
            uint16_t len = 0; if (!rd(len)) return;
            std::string s(len, '\0'); if (len && std::fread(&s[0], 1, len, file) != len) return;
            names.push_back(s);
        }
        for (uint32_t i = 0; i < nz; i++) {
            uint16_t inst, art; int16_t note; uint8_t layer, layers, rr, kind, ch, pad; float root, sr; int32_t ls, le, body; uint32_t frames, res; uint64_t off;
            if (!(rd(inst) && rd(art) && rd(note) && rd(layer) && rd(layers) && rd(rr) && rd(kind) && rd(ch) && rd(pad) && rd(root) && rd(sr)
                  && rd(ls) && rd(le) && rd(body) && rd(frames) && rd(off) && rd(res))) return;
            Entry e; auto& z = e.zone;
            z.inst = inst < names.size() ? setup.instOf(names[inst]) : -1;
            z.art = art < names.size() ? setup.artOf(names[art]) : -1;
            z.note = note; z.root = root; z.layer = layer; z.layers = layers; z.rr = rr;
            z.kind = kind;   // 0 loop, 1 hold, 2 shot: the engines' enums
            z.loopStart = ls; z.loopEnd = le; z.bodyLen = body; z.sr = sr; z.frames = (int)frames;
            e.channels = ch == 1 ? 1 : 2; e.offset = off;
            if (z.inst < 0 || z.art < 0 || frames == 0) continue;
            entries.push_back(std::move(e));
        }
        ok = !entries.empty();
    }
    void decode(int inst) {
        if (!ok) return;
        std::vector<int16_t> mono;
        for (auto& e : entries) {
            if (e.zone.inst != inst || e.zone.pcm) continue;
            const size_t frames = (size_t)e.zone.frames;
            auto v = std::make_shared<std::vector<int16_t>>(frames * 2);
            if (std::fseek(file, (long)e.offset, SEEK_SET) != 0) continue;
            if (e.channels == 2) {
                if (std::fread(v->data(), sizeof(int16_t), frames * 2, file) != frames * 2) continue;
            } else {
                mono.resize(frames);
                if (std::fread(mono.data(), sizeof(int16_t), frames, file) != frames) continue;
                for (size_t i = 0; i < frames; i++) (*v)[2 * i] = (*v)[2 * i + 1] = mono[i];
            }
            e.zone.pcm = std::move(v);
            if (quit) return;
        }
        auto l = std::make_shared<Lib>();
        if (setup.init) setup.init(*l);
        for (auto& e : entries) if (e.zone.pcm) l->zones.push_back(e.zone);
        l->index();
        {
            std::lock_guard<std::mutex> g(lock);
            if (lib) retired.push_back(lib);   // the audio thread never frees a snapshot
            lib = l;
        }
        loadedMask.fetch_or(1ull << inst);
    }
    void run() {
        for (;;) {
            {
                std::unique_lock<std::mutex> l(wake);
                cv.wait_for(l, std::chrono::milliseconds(200), [this] { return kick || quit; });
                if (quit) return;
                kick = false;
            }
            const uint64_t todo = wanted.load() & ~loadedMask.load();
            if (todo && ok) for (int i = 0; i < setup.numInsts && !quit; i++) if (todo & (1ull << i)) decode(i);
        }
    }
    Setup setup;
    FILE* file = nullptr; std::vector<Entry> entries; bool ok = false;
    std::mutex lock; std::shared_ptr<const Lib> lib; std::vector<std::shared_ptr<const Lib>> retired;
    std::atomic<bool> started{ false }; std::atomic<uint64_t> wanted{ 0 }, loadedMask{ 0 };
    std::mutex users_; int users = 0;
    std::thread worker; std::mutex wake; std::condition_variable cv; bool kick = false; std::atomic<bool> quit{ false };
};

} // namespace lgnmpc
