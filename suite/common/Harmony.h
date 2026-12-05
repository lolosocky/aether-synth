// Shared by LGN Progression and LGN Bassline: the progression link file, MIDI export to a temp file,
// a drag-out tile, a loop player that turns transport positions into note events, and a mini keyboard.
#pragma once
#include "Suite.h"
#include "../dsp/Theory.h"

namespace lgn::harmony {
namespace th = lgn::theory;

// ---------------------------------------------------------------- serialising chords
inline juce::ValueTree slotsToTree(const std::vector<th::Slot>& slots, const juce::Identifier& type = "slots") {
    juce::ValueTree t(type);
    for (auto& s : slots) {
        juce::ValueTree c("chord");
        c.setProperty("root", s.chord.root, nullptr); c.setProperty("q", (int)s.chord.q, nullptr);
        c.setProperty("ext", (int)s.chord.ext, nullptr); c.setProperty("inv", s.chord.inv, nullptr); c.setProperty("beats", s.beats, nullptr);
        t.appendChild(c, nullptr);
    }
    return t;
}
inline std::vector<th::Slot> slotsFromTree(const juce::ValueTree& t) {
    std::vector<th::Slot> out;
    for (auto c : t) {
        th::Slot s;
        s.chord.root = th::pcOf((int)c.getProperty("root", 0));
        s.chord.q = (th::Q)juce::jlimit(0, (int)th::Q::count - 1, (int)c.getProperty("q", 0));
        s.chord.ext = (th::Ext)juce::jlimit(0, (int)th::Ext::count - 1, (int)c.getProperty("ext", 0));
        s.chord.inv = juce::jlimit(0, 3, (int)c.getProperty("inv", 0));
        s.beats = juce::jlimit(0.5, 32.0, (double)c.getProperty("beats", 4.0));
        out.push_back(s);
    }
    return out;
}

// ---------------------------------------------------------------- the link between the two plugins
// Progression writes its chords here whenever they change; Bassline follows the newest version.
// A file rather than memory because the plugins are separate binaries (and may run in separate processes).
struct Link {
    int key = 0; th::Scale scale = th::Scale::Minor; std::vector<th::Slot> slots; juce::int64 stamp = 0;
    static juce::File file() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("LGN").getChildFile("Progression link.xml"); }
    static void write(int key, th::Scale scale, const std::vector<th::Slot>& slots) {
        auto t = slotsToTree(slots, "lgnprogression");
        t.setProperty("key", key, nullptr); t.setProperty("scale", (int)scale, nullptr);
        t.setProperty("stamp", juce::Time::currentTimeMillis(), nullptr);
        auto f = file(); f.getParentDirectory().createDirectory();
        if (auto xml = t.createXml()) {
            auto tmp = f.getSiblingFile("Progression link.tmp");
            if (xml->writeTo(tmp)) tmp.moveFileTo(f);
        }
    }
    static std::optional<Link> read() {
        auto f = file();
        if (!f.existsAsFile()) return std::nullopt;
        auto xml = juce::XmlDocument::parse(f);
        if (!xml) return std::nullopt;
        auto t = juce::ValueTree::fromXml(*xml);
        if (!t.hasType("lgnprogression")) return std::nullopt;
        Link l; l.key = th::pcOf((int)t.getProperty("key", 0)); l.scale = (th::Scale)juce::jlimit(0, (int)th::Scale::count - 1, (int)t.getProperty("scale", 1));
        l.slots = slotsFromTree(t); l.stamp = (juce::int64)t.getProperty("stamp", 0);
        if (l.slots.empty()) return std::nullopt;
        return l;
    }
};

// ---------------------------------------------------------------- MIDI files
inline juce::File writeTempMidi(const std::vector<th::Note>& notes, double bpm, const juce::String& name) {
    auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("LGN MIDI");
    dir.createDirectory();
    auto f = dir.getChildFile(juce::File::createLegalFileName(name) + ".mid");
    const auto bytes = th::writeMidi(notes, bpm, name.toStdString());
    f.replaceWithData(bytes.data(), bytes.size());
    return f;
}
// notes from a .mid file (all tracks merged), in beats
inline std::vector<th::Note> readMidiNotes(const juce::File& f, juce::String& error) {
    std::vector<th::Note> out;
    juce::FileInputStream in(f);
    juce::MidiFile mf;
    if (!in.openedOk() || !mf.readFrom(in)) { error = "Couldn't read that MIDI file"; return out; }
    const int tpq = mf.getTimeFormat();
    if (tpq <= 0) { error = "That MIDI file uses SMPTE time, which isn't supported"; return out; }
    for (int t = 0; t < mf.getNumTracks(); t++) {
        juce::MidiMessageSequence seq(*mf.getTrack(t));
        seq.updateMatchedPairs();
        for (int i = 0; i < seq.getNumEvents(); i++) {
            auto* e = seq.getEventPointer(i);
            if (!e->message.isNoteOn() || e->message.getChannel() == 10) continue;   // skip drums
            const double on = e->message.getTimeStamp() / tpq;
            const double off = e->noteOffObject ? e->noteOffObject->message.getTimeStamp() / tpq : on + 1;
            out.push_back({ e->message.getNoteNumber(), on, std::max(0.05, off - on), e->message.getVelocity(), false });
        }
    }
    if (out.empty()) error = "No notes in that MIDI file";
    // start at the first bar line that holds a note
    double first = 1e9; for (auto& n : out) first = std::min(first, n.start);
    const double shift = std::floor(first / 4.0 + 1e-9) * 4.0;
    for (auto& n : out) n.start -= shift;
    return out;
}

// ---------------------------------------------------------------- a tile to drag MIDI out of the plugin
class DragTile : public juce::Component, public juce::SettableTooltipClient {
public:
    std::function<juce::File()> makeFile;      // writes the file to drag
    std::function<juce::String()> caption;     // the line under the title
    juce::Colour accent;
    explicit DragTile(juce::Colour a) : accent(a) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        setTooltip("Drag into FL Studio's piano roll or playlist. Click to save the .mid file instead.");
    }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(2);
        station::drawShadow(g, r, 10, 1.0f);
        g.setColour(station::well); g.fillRoundedRectangle(r, 10);
        if (hover || dragging) station::drawGlow(g, r, 10, accent, dragging ? 1.0f : 0.6f);
        g.setColour(accent.withAlpha(hover ? 1.0f : 0.75f)); g.drawRoundedRectangle(r.reduced(0.5f), 10, 1.4f);
        // icon: a little piano-roll page with an arrow
        auto ic = r.withWidth(r.getHeight()).reduced(r.getHeight() * 0.24f);
        g.setColour(accent);
        for (int i = 0; i < 4; i++) g.fillRoundedRectangle(ic.getX() + ic.getWidth() * (0.08f + 0.18f * i), ic.getY() + ic.getHeight() * (0.62f - 0.16f * (i % 3)), ic.getWidth() * 0.22f, ic.getHeight() * 0.12f, 1.5f);
        juce::Path arrow; const float ax = ic.getRight() - 2, ay = ic.getY() + 4;
        arrow.startNewSubPath(ax - 12, ay + 12); arrow.lineTo(ax, ay); arrow.startNewSubPath(ax - 8, ay); arrow.lineTo(ax, ay); arrow.lineTo(ax, ay + 8);
        g.strokePath(arrow, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        auto t = r.withTrimmedLeft(r.getHeight() * 0.9f).reduced(4, 0);
        station::drawCaps(g, "Drag MIDI", t.removeFromTop(t.getHeight() * 0.56f).withTrimmedTop(4), juce::Justification::bottomLeft, 13.0f, station::ink, station::bold);
        g.setColour(station::dim); g.setFont(station::mono(10.5f));
        g.drawFittedText(caption ? caption() : juce::String(), t.toNearestInt(), juce::Justification::topLeft, 1);
    }
    void mouseEnter(const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (dragging || e.getDistanceFromDragStart() < 6 || !makeFile) return;
        dragging = true; repaint();
        const auto f = makeFile();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this, [this] { dragging = false; repaint(); });
        else { dragging = false; repaint(); }
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (dragging || e.getDistanceFromDragStart() >= 6 || !makeFile) return;
        const auto f = makeFile();
        if (!f.existsAsFile()) return;
        chooser = std::make_unique<juce::FileChooser>("Save MIDI", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(f.getFileName()), "*.mid");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [f](const juce::FileChooser& fc) {
            auto dest = fc.getResult();
            if (dest != juce::File()) f.copyFileTo(dest.withFileExtension("mid"));
        });
    }
private:
    bool hover = false, dragging = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

// ---------------------------------------------------------------- loop playback
// A fixed-size copy of what to play, swapped in from the message thread without allocating on the audio thread.
struct PlayData {
    static constexpr int kMaxNotes = 1536, kMaxSlots = 32, kMaxVoice = 10;
    int count = 0; std::array<th::Note, kMaxNotes> notes{};
    double loop = 16;
    int slots = 0; std::array<double, kMaxSlots> slotStart{}; std::array<double, kMaxSlots> slotBeats{};
    std::array<std::array<int, kMaxVoice>, kMaxSlots> voicing{}; std::array<int, kMaxSlots> voicingSize{};
};
class Shared {
public:
    void publish(const PlayData& d) { const juce::SpinLock::ScopedLockType l(lock); data = d; version++; }
    // audio thread: copy if newer and the lock is free
    bool fetch(PlayData& into, uint64_t& seen) {
        if (version.load() == seen) return false;
        const juce::SpinLock::ScopedTryLockType l(lock);
        if (!l.isLocked()) return false;
        into = data; seen = version.load(); return true;
    }
private:
    juce::SpinLock lock; PlayData data; std::atomic<uint64_t> version{ 1 };
};

// Where in the loop we are: the host's transport when it plays (and following is on), else the plugin's own Play button.
struct Clock {
    bool playing = false; double beat = 0, bpm = 120;
    double internal = 0; bool wasPlaying = false;
    // returns true while playing; [a, b) is the block's beat range
    bool advance(juce::AudioPlayHead* ph, bool follow, bool ownPlay, int n, double sr, double& a, double& b, bool& restarted) {
        bool hostPlaying = false; double ppq = 0;
        if (ph) if (auto pos = ph->getPosition()) {
            if (auto x = pos->getBpm()) bpm = juce::jlimit(20.0, 400.0, *x);
            hostPlaying = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) ppq = *q; else hostPlaying = false;
        }
        const double span = n * bpm / 60.0 / sr;
        restarted = false;
        if (follow && hostPlaying) {
            a = ppq; b = ppq + span;
            if (!wasPlaying || std::abs(ppq - beat) > 0.05) restarted = true;   // started, or jumped
            beat = b; playing = wasPlaying = true; internal = 0;
            return true;
        }
        if (ownPlay) {
            if (!wasPlaying) { internal = 0; restarted = true; }
            a = internal; b = internal + span; internal = b; beat = b;
            playing = wasPlaying = true;
            return true;
        }
        playing = wasPlaying = false; internal = 0;
        return false;
    }
};

// Plays a PlayData loop into note on/off callbacks over a block, in 32-sample steps.
template <class On, class Off, class Render>
void playLoop(const PlayData& d, double a, double b, bool restarted, int n, On&& on, Off&& off, Render&& render) {
    if (d.count == 0 || d.loop <= 0) { render(0, n); return; }
    const int step = 32;
    std::vector<double>* unused = nullptr; (void)unused;
    for (int o = 0; o < n; o += step) {
        const int m = std::min(step, n - o);
        const double sa = a + (b - a) * o / n, sb = a + (b - a) * (o + m) / n;
        if (restarted && o == 0) {
            // starting mid-loop: sound whatever should already be held
            const double pos = std::fmod(std::fmod(sa, d.loop) + d.loop, d.loop);
            for (int i = 0; i < d.count; i++) { auto& x = d.notes[(size_t)i]; if (x.start < pos - 1e-6 && x.start + x.len > pos + 0.02) on(x.pitch, x.vel); }
        }
        // offs before ons so repeated notes retrigger
        for (int pass = 0; pass < 2; pass++) {
            const double k0 = std::floor(sa / d.loop);
            for (double k = k0 - 1; k * d.loop < sb; k += 1)
                for (int i = 0; i < d.count; i++) {
                    auto& x = d.notes[(size_t)i];
                    const double t = k * d.loop + (pass == 0 ? x.start + x.len : x.start);
                    if (t >= sa && t < sb) { if (pass == 0) off(x.pitch); else on(x.pitch, x.vel); }
                }
        }
        render(o, m);
    }
}

// ---------------------------------------------------------------- a mini keyboard that lights notes
class MiniKeys : public juce::Component {
public:
    int low = 36, high = 84;
    std::vector<int> lit, bass;
    juce::Colour accent;
    explicit MiniKeys(juce::Colour a) : accent(a) {}
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        station::drawWell(g, r, 6);
        r = r.reduced(6);
        auto isBlack = [](int n) { const int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; };
        int whites = 0; for (int n = low; n <= high; n++) whites += !isBlack(n);
        const float w = r.getWidth() / (float)whites;
        auto has = [](const std::vector<int>& v, int n) { return std::find(v.begin(), v.end(), n) != v.end(); };
        float x = r.getX();
        std::vector<std::pair<int, float>> blacks;
        for (int n = low; n <= high; n++) {
            if (isBlack(n)) { blacks.push_back({ n, x }); continue; }
            auto k = juce::Rectangle<float>(x + 0.5f, r.getY(), w - 1.0f, r.getHeight());
            const bool on = has(lit, n), b = has(bass, n);
            g.setColour(on ? accent : b ? accent.withAlpha(0.55f) : juce::Colour(0xffc9c6bd));
            g.fillRoundedRectangle(k, 2);
            if (on) station::drawGlow(g, k, 2, accent, 0.5f);
            if (n % 12 == 0) { g.setColour(station::shadowInk.withAlpha(0.55f)); g.setFont(station::mono(8.0f)); g.drawText("C" + juce::String(n / 12 - 1), k.removeFromBottom(12), juce::Justification::centred); }
            x += w;
        }
        for (auto [n, bx] : blacks) {
            auto k = juce::Rectangle<float>(bx - w * 0.32f, r.getY(), w * 0.64f, r.getHeight() * 0.6f);
            const bool on = has(lit, n), b = has(bass, n);
            g.setColour(on ? accent : b ? accent.withAlpha(0.55f) : juce::Colour(0xff141518));
            g.fillRoundedRectangle(k, 2);
            if (on) station::drawGlow(g, k, 2, accent, 0.5f);
        }
    }
};
} // namespace lgn::harmony
