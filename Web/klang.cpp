// Klangrechner fuer den Browser: kleines eigenes WebAssembly, laeuft in Workern (Web/klang/arbeiter.js) und kennt nur die Rezepte aus Synth.cpp.
// Alle Zeiger gelten bis zum naechsten Aufruf.
#include "Aether/Synth.h"
#include <cmath>
#include <cstdio>
#include <emscripten.h>
using namespace aether;

namespace {
Clip clip; std::vector<int16_t> small; float gain = 1; std::vector<float> wet[2];
// Faltungshall: fruehe Wuerfe an die Waende, dann abklingendes Rauschen, das im Dunkeln laenger lebt als oben herum. Geeicht am Hall des Mischers, und zwar
// getrennt: das Ausklingen an dem, was dort nach einer Zehntelsekunde noch lebt, die Wuerfe am Rest. Nach der Gesamtkraft allein klaenge die Grotte viel zu hell.
struct Room { float size, len, t60, pre, build, top, end; };
const Room kRooms[2] = {{.12f, 1.1f, .92f, .006f, .010f, 7200, 710}, {1.f, 3.4f, 2.65f, .021f, .028f, 1210, 240}}; // angepasst, bis jedes Band von 90 Hz bis 6 kHz so ausklingt wie im Mischer (3 dB)
constexpr float kLate = .1f;
double force(const std::vector<float>& x, size_t from, size_t to, int rate) { // Kraft zwischen 250 Hz und 3 kHz, wo das Ohr den Raum hoert
	const float kh = 1 - std::exp(-kTau * 250.f / float(rate)), kl = 1 - std::exp(-kTau * 3000.f / float(rate)); float h = 0, l = 0; double e = 0; for (size_t i = 0; i < std::min(to, x.size()); ++i) { h += kh * (x[i] - h); l += kl * (x[i] - h - l); if (i >= from) e += double(l) * l; } return e;
}
void hallOf(bool big, int rate) {
	const Room& R = kRooms[big]; const size_t n = size_t(R.len * float(rate)), late = size_t(kLate * float(rate)); Hall h; h.tune(rate); std::vector<float> want[2]; for (auto& w : want) w.assign(n, 0.f); for (size_t i = 0; i < n; ++i) h.run(i ? 0.f : 1.f, R.size, want[0][i], want[1][i]);
	const double tail = (force(want[0], late, n, rate) + force(want[1], late, n, rate)) * .5, front = (force(want[0], 0, late, rate) + force(want[1], 0, late, rate)) * .5;
	Rng rng(big ? 4711u : 815u); struct Tap { float t, g; }; static const Tap taps[2][7] = {{{.0061f, .8f}, {.0094f, -.6f}, {.0131f, .55f}, {.0177f, -.42f}, {.0229f, .36f}, {.0302f, .28f}, {.0371f, -.2f}}, {{.021f, .7f}, {.034f, .55f}, {.047f, -.5f}, {.063f, .45f}, {.083f, -.38f}, {.109f, .3f}, {.137f, .24f}}};
	for (int c = 0; c < 2; ++c) {
		std::vector<float>& o = wet[c]; o.assign(n, 0.f); float lp = 0, lp2 = 0, hp = 0; const float khp = 1 - std::exp(-kTau * 60.f / float(rate));
		for (size_t i = 0; i < n; ++i) { const float t = float(i) / float(rate), u = t - R.pre; if (u < 0) continue; const float env = std::exp(-6.91f * u / R.t60) * (1 - std::exp(-u / R.build)), fc = R.end + (R.top - R.end) * std::exp(-u * 3.2f / R.t60), k = 1 - std::exp(-kTau * std::min(fc, float(rate) * .4f) / float(rate)); lp += k * (rng.range(-1, 1) - lp); lp2 += k * (lp - lp2); hp += khp * (lp2 - hp); o[i] = (lp2 - hp) * env; }
		const float g = float(std::sqrt(tail / std::max(1e-12, force(o, late, n, rate)))); for (float& v : o) v *= g;
		std::vector<float> first(n, 0.f); for (const Tap& q : taps[big]) { const size_t at = size_t(q.t * (c ? 1.13f : .94f) * float(rate)); for (size_t j = 0; j < 24 && at + j < n; ++j) first[at + j] += q.g * std::exp(-float(j) * .32f); }
		const double rest = std::max(.1 * front, front - force(o, 0, late, rate)); const float f = float(std::sqrt(rest / std::max(1e-12, force(first, 0, late, rate)))); for (size_t i = 0; i < n; ++i) o[i] += first[i] * f;
		for (size_t i = 0, m = n / 5; i < m; ++i) o[n - 1 - i] *= float(i) / float(m);
	}
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* liste() { // [Kennung, Fassungen, Schleife, Platz im Grundstock oder 0] in der Reihenfolge von soundIds()
	static std::string j; if (!j.empty()) return j.c_str(); j = "["; for (const std::string& id : soundIds()) { const SoundInfo s = soundInfo(id); j += "[\"" + id + "\"," + std::to_string(s.variants) + "," + (s.loop ? "1," : "0,") + std::to_string(soundEarly(id)) + "],"; } j.back() = ']'; return j.c_str();
}
EMSCRIPTEN_KEEPALIVE int rechne(const char* id, int fassung) { clip = synth(id, fassung); return int(clip.s.size()); }
EMSCRIPTEN_KEEPALIVE const float* werte() { return clip.s.data(); }
EMSCRIPTEN_KEEPALIVE const int16_t* knapp() { // dieselben Werte in 16 Bit, ausgesteuert auf die Spitze; staerke() macht daraus wieder den alten Pegel
	float pk = 1e-6f; for (float v : clip.s) pk = std::max(pk, std::fabs(v)); gain = pk / 32767.f; small.resize(clip.s.size());
	for (size_t i = 0; i < small.size(); ++i) small[i] = int16_t(std::lround(clip.s[i] / gain)); return small.data();
}
EMSCRIPTEN_KEEPALIVE float staerke() { return gain; }
EMSCRIPTEN_KEEPALIVE int hallLaenge(int gross, int rate) { hallOf(gross != 0, rate); return int(wet[0].size()); }
EMSCRIPTEN_KEEPALIVE const float* hallWerte(int seite) { return wet[seite & 1].data(); }
EMSCRIPTEN_KEEPALIVE int klangRate() { return kClipRate; }
}
