// Klang ohne Aufnahmen: jede Kennung wird aus Rauschen, Moden und Tropfen berechnet und in einem eigenen Raummischer ausgegeben.
#pragma once
#include "Aether/Hall.h"
#include "Aether/Hear.h"
#include <array>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>

namespace aether {

constexpr int kClipRate = 44100;
struct Clip { std::vector<float> s; bool loop = false; float ref = 4; }; // ref: Entfernung mit halber Lautstaerke

AETHERIACORE_API const std::vector<std::string>& soundIds();
AETHERIACORE_API int soundVariants(const std::string& id);
struct SoundInfo { int variants = 0; float ref = 4; bool loop = false, heavy = false; }; AETHERIACORE_API SoundInfo soundInfo(const std::string& id); // ohne zu rechnen; variants 0: gibt es nicht; heavy: grosser Einschlag, dem die Musik weicht
AETHERIACORE_API int soundEarly(const std::string& id);           // Grundstock: 0 gehoert nicht dazu, sonst sein Platz darin (1 zuerst). Wird vor allem anderen gerechnet
AETHERIACORE_API Clip synth(const std::string& id, int variant = 0);

// Einmal berechnete Klaenge, danach unveraenderlich. build() darf in einem Hintergrundfaden laufen; fehlende Klaenge bleiben bis dahin stumm.
class AETHERIACORE_API SoundBank {
public:
	SoundBank(); void build(int threads = 4);
	const Clip* find(const std::string& id, uint32_t pick) const; bool known(const std::string& id) const { return index.count(id) > 0; }
	bool ready() const { return done.load(std::memory_order_acquire) == int(clips.size()); }
private:
	struct Slot { Clip c; std::string id; int variant = 0; std::atomic<bool> ok{false}; };
	std::vector<std::unique_ptr<Slot>> clips; std::map<std::string, std::pair<int, int>> index; std::atomic<int> done{0}, next{0};
};

// frame() ruft der Spielfaden, render() der Tonfaden.
class AETHERIACORE_API Mixer {
public:
	explicit Mixer(const SoundBank& b) : bank(b) {}
	void frame(const EarState& e, const std::vector<Cue>& cues, const std::vector<LoopVoice>& loops);
	void render(float* stereo, int frames, int rate);
	int voices() const { return active; }
private:
	struct Voice { const Clip* c = nullptr; double at = 0; float pitch = 1, vol = 0, pan = 0, itd = 0, cut = 18000, send = 0; float l = 0, r = 0, zl = 0, zr = 0, k = 1; bool loop = false, flat = false, used = false, fresh = true; Bus bus = Bus::Sound; V3 p; float base = 1, muf = 0; std::string id; };
	void place(Voice& v, const EarState& e) const;
	const SoundBank& bank; std::mutex mx; EarState ear, inEar; std::vector<Cue> inCues; std::vector<LoopVoice> inLoops; bool fresh = false; std::vector<LoopVoice> curLoops;
	std::array<Voice, size_t(kHearVoices)> one; std::array<Voice, kLoopSlots> lo; uint64_t played = 0; double off = 0; std::atomic<int> active{0}; uint32_t pick = 1;
	Hall hall; float limit = 1;
};

} // namespace aether
