// Klang ohne Aufnahmen: jede Kennung wird aus Rauschen, Moden und Tropfen berechnet und in einem eigenen Raummischer ausgegeben.
#pragma once
#include "Aether/Show.h"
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

struct EarState { V3 p; Quat q; float master = 1, music = 1, sound = 1, room = 0, size = .5f, muffle = 0; double time = 0; }; // room: Hallanteil, size: Nachhall

AETHERIACORE_API EarState earOf(const Show& s, const Options& o); // Ohr am Kameraort: Hall in Grotte und Raum, Daempfung hinter Waenden und unter Wasser

// frame() ruft der Spielfaden, render() der Tonfaden.
class AETHERIACORE_API Mixer {
public:
	explicit Mixer(const SoundBank& b) : bank(b) {}
	void frame(const EarState& e, const std::vector<Cue>& cues, const std::vector<LoopVoice>& loops);
	void render(float* stereo, int frames, int rate);
	int voices() const { return active; }
private:
	struct Voice { const Clip* c = nullptr; double at = 0; float pitch = 1, vol = 0, pan = 0, itd = 0, cut = 18000, send = 0; float l = 0, r = 0, zl = 0, zr = 0, k = 1; bool loop = false, music = false, flat = false, used = false, fresh = true; V3 p; float base = 1, muf = 0; std::string id; };
	void place(Voice& v, const EarState& e, float muffle) const;
	const SoundBank& bank; std::mutex mx; EarState ear, inEar; std::vector<Cue> inCues; std::vector<LoopVoice> inLoops; bool fresh = false; std::vector<LoopVoice> curLoops;
	std::array<Voice, 48> one; std::array<Voice, 18> lo; uint64_t played = 0; double off = 0; std::atomic<int> active{0}; uint32_t pick = 1;
	std::array<std::vector<float>, 6> line; std::array<int, 6> li{}; std::array<float, 6> lz{}; int lineRate = 0; float limit = 1;
};

} // namespace aether
