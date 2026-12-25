// Klangrechner fuer den Browser: kleines eigenes WebAssembly, laeuft in Workern (Web/klang/arbeiter.js) und kennt nur die Rezepte aus Synth.cpp.
// Alle Zeiger gelten bis zum naechsten Aufruf.
#include "Aether/Synth.h"
#include <cmath>
#include <cstdio>
#include <emscripten.h>
using namespace aether;

namespace {
Clip clip; std::vector<int16_t> small; float gain = 1; std::vector<float> wet[2];
// Faltungshall: fruehe Wuerfe an die Waende, dann abklingendes Rauschen, das im Dunkeln laenger lebt als oben herum. Laut wie Hall im Mischer.
void hallOf(bool big, int rate) {
	const float size = big ? 1.f : .12f, len_ = big ? 3.4f : .95f, t60 = big ? 3.0f : .72f, pre = big ? .021f : .006f, build = big ? .070f : .016f, top = big ? 5200.f : 6800.f, end = big ? 900.f : 2100.f;
	const size_t n = size_t(len_ * float(rate)); Hall h; h.tune(rate); double want = 0; for (size_t i = 0; i < n; ++i) { float l, r; h.run(i ? 0.f : 1.f, size, l, r); want += double(l) * l + double(r) * r; }
	Rng rng(big ? 4711u : 815u); double got = 0; struct Tap { float t, g; }; static const Tap taps[2][7] = {{{.0061f, .8f}, {.0094f, -.6f}, {.0131f, .55f}, {.0177f, -.42f}, {.0229f, .36f}, {.0302f, .28f}, {.0371f, -.2f}}, {{.021f, .7f}, {.034f, .55f}, {.047f, -.5f}, {.063f, .45f}, {.083f, -.38f}, {.109f, .3f}, {.137f, .24f}}};
	for (int c = 0; c < 2; ++c) {
		std::vector<float>& o = wet[c]; o.assign(n, 0.f); float lp = 0, lp2 = 0, hp = 0; const float khp = 1 - std::exp(-kTau * 110.f / float(rate));
		for (size_t i = 0; i < n; ++i) { const float t = float(i) / float(rate), u = t - pre; if (u < 0) continue; const float env = std::exp(-6.91f * u / t60) * (1 - std::exp(-u / build)), fc = end + (top - end) * std::exp(-u * 3.2f / t60), k = 1 - std::exp(-kTau * std::min(fc, float(rate) * .4f) / float(rate)); lp += k * (rng.range(-1, 1) - lp); lp2 += k * (lp - lp2); hp += khp * (lp2 - hp); o[i] = (lp2 - hp) * env; }
		double e = 0; for (float v : o) e += double(v) * v; const float g = float(std::sqrt(want * .5 * .80 / std::max(1e-12, e))), first = float(std::sqrt(want * .5 * .20)); for (float& v : o) v *= g; // ein Fuenftel der Kraft steckt in den ersten Wuerfen
		double te = 0; for (const Tap& q : taps[big]) te += double(q.g) * q.g; for (const Tap& q : taps[big]) { const size_t at = size_t(q.t * (c ? 1.13f : .94f) * float(rate)); for (size_t j = 0; j < 24 && at + j < n; ++j) o[at + j] += q.g * first / float(std::sqrt(te)) * std::exp(-float(j) * .32f) * .69f; }
		for (size_t i = 0, f = n / 5; i < f; ++i) o[n - 1 - i] *= float(i) / float(f); for (float v : o) got += double(v) * v;
	}
	const float g = float(std::sqrt(want / std::max(1e-12, got))); for (auto& o : wet) for (float& v : o) v *= g;
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE const char* liste() { // [Kennung, Fassungen, Schleife, Grundstock] in der Reihenfolge von soundIds()
	static std::string j; if (!j.empty()) return j.c_str(); j = "["; for (const std::string& id : soundIds()) { const SoundInfo s = soundInfo(id); j += "[\"" + id + "\"," + std::to_string(s.variants) + "," + (s.loop ? "1," : "0,") + (soundEarly(id) ? "1]," : "0],"); } j.back() = ']'; return j.c_str();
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
