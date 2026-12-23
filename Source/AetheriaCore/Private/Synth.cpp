#include "Aether/Synth.h"
#include "Aether/Layout.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <thread>

namespace aether {
namespace {

constexpr float R = float(kClipRate);

// Arbeitsflaeche: einmalige Klaenge wachsen bei Bedarf, Schleifen schreiben ringfoermig und sind dadurch nahtlos.
struct B {
	std::vector<float> s; bool loop = false; Rng r;
	explicit B(uint32_t seed) : r(seed) {}
	void len(float sec) { s.assign(size_t(sec * R), 0.f); }
	void put(int i, float v) { const int n = int(s.size()); if (loop) { i %= n; if (i < 0) i += n; s[size_t(i)] += v; } else if (i >= 0) { if (i >= n) { if (i > int(R * 14)) return; s.resize(size_t(i) + 1, 0.f); } s[size_t(i)] += v; } }
	float white() { return r.range(-1, 1); }

	// Gedaempfte Schwingung; drop: Tonhoehenabfall im Anschlag
	void mode(float t, float f, float a, float tau, float drop = 0, float atk = .0012f) {
		const int i0 = int(t * R), n = int(std::min(9.f, tau * 7.f) * R); float ph = 0; for (int i = 0; i < n; ++i) { const float x = float(i) / R; ph += kTau * f * (1 + drop * std::exp(-x * 40)) / R; put(i0 + i, a * std::sin(ph) * std::exp(-x / tau) * std::min(1.f, x / atk)); } }
	// Rauschstoss durch ein wanderndes Bandfilter
	void puff(float t, float len_, float a, float f0, float f1, float q, float atk = .004f, float pw = 2.f) {
		const int i0 = int(t * R), n = int(len_ * R); float lo = 0, bp = 0; for (int i = 0; i < n; ++i) { const float x = float(i) / float(n), sec = float(i) / R; const float f = f0 * std::pow(f1 / f0, x), g = 2 * std::sin(kPi * std::min(f, R * .16f) / R); const float hp = white() - lo - q * bp; bp += g * hp; lo += g * bp; put(i0 + i, a * bp * std::min(1.f, sec / atk) * std::pow(1 - x, pw)); } }
	// Tropfen: Luftblase mit steigendem Ton
	void drop(float t, float f, float a, float tau, float rise = .6f) { const int i0 = int(t * R), n = int(tau * 6 * R); float ph = 0; for (int i = 0; i < n; ++i) { const float x = float(i) / R; ph += kTau * f * (1 + rise * (1 - std::exp(-x / tau))) / R; put(i0 + i, a * std::sin(ph) * std::exp(-x / tau) * std::min(1.f, x / .0015f)); } }
	void wood(float t, float f, float a, float tau) { mode(t, f, a, tau, .06f); mode(t, f * 2.63f, a * .45f, tau * .5f); mode(t, f * 4.9f, a * .22f, tau * .28f); puff(t, .012f, a * .8f, f * 5, f * 3, 1.f, .0005f); }
	void metal(float t, float f, float a, float tau) { static const float k[] = {1, 2.76f, 5.4f, 8.93f, 11.3f}; for (int i = 0; i < 5; ++i) mode(t, f * k[i], a / (1.f + float(i) * .9f), tau / (1.f + float(i) * .7f)); }
	void bell(float t, float f, float a, float tau) { static const float k[] = {.5f, 1, 1.19f, 1.5f, 2.f, 2.51f, 2.67f, 3.01f, 4.17f, 5.43f}, g[] = {.55f, .8f, .55f, .25f, .7f, .22f, .2f, .22f, .14f, .08f}, d[] = {1.5f, 1, .62f, .45f, .5f, .25f, .22f, .2f, .13f, .09f}; for (int i = 0; i < 10; ++i) { mode(t, f * k[i], a * g[i], tau * d[i], 0, .003f); mode(t, f * k[i] * 1.0018f, a * g[i] * .45f, tau * d[i] * .9f, 0, .003f); } puff(t, .05f, a * .35f, 2600, 900, .8f, .001f); }
	void pluck(float t, float f, float a, float tau, float bright) { for (int h = 1; h <= 9; ++h) mode(t, f * float(h) * std::sqrt(1 + .00018f * float(h * h)), a * std::pow(bright, float(h - 1)) / float(h) * (h % 5 == 0 ? .3f : 1.f), tau / (1 + .32f * float(h - 1)), 0, .002f); puff(t, .02f, a * .12f, f * 7, f * 4, 1.f, .001f); }
	// Durchgehendes Rauschbett mit periodischer Modulation; Anfang und Ende werden ueberblendet
	void bed(float a, float f, float q, const std::function<float(float)>& amp, const std::function<float(float)>& fm) {
		const int n = int(s.size()), x = std::min(n / 3, int(R * .7f)); std::vector<float> o(size_t(n + x)); float lo = 0, bp = 0; for (int i = -2000; i < n + x; ++i) { const float u = float((i + n) % n) / float(n); const float g = 2 * std::sin(kPi * std::min(f * fm(u), R * .16f) / R); const float hp = white() - lo - q * bp; bp += g * hp; lo += g * bp; if (i >= 0) o[size_t(i)] = bp * amp(u); }
		for (int i = 0; i < n; ++i) { float v = o[size_t(i)]; if (i < x) { const float k = float(i) / float(x); v = v * std::sin(k * kPi * .5f) + o[size_t(n + i)] * std::cos(k * kPi * .5f); } s[size_t(i)] += v * a; } }
	void low(float fc) { const float k = 1 - std::exp(-kTau * fc / R); float z = 0; if (loop) for (float v : s) z += k * (v - z); for (float& v : s) { z += k * (v - z); v = z; } }
	void high(float fc) { const float k = 1 - std::exp(-kTau * fc / R); float z = 0; if (loop) for (float v : s) z += k * (v - z); for (float& v : s) { z += k * (v - z); v -= z; } }
	void echo(float d, float g, int n) { const std::vector<float> c = s; for (int k = 1; k <= n; ++k) { const float a = std::pow(g, float(k)); const int o = int(d * float(k) * R * (1 + .013f * float(k))); for (size_t i = 0; i < c.size(); ++i) if (c[i] != 0) put(int(i) + o, c[i] * a); } }
};

float wob(float u, int n, float ph) { return std::sin(kTau * (u * float(n) + ph)); } // n ganze Schwingungen je Schleife
auto one = [](float) { return 1.f; };

struct Def { const char* id; int var; float peak, ref; bool loop; void (*fn)(B&, int); };

const Def kDefs[] = {
	// Schritte: Ferse, dann Ballen; je Untergrund eigenes Material
	{"schritt.gras", 4, .42f, 2.2f, false, [](B& b, int) { for (int k = 0; k < 2; ++k) { const float t = float(k) * b.r.range(.045f, .07f), a = k ? .7f : 1.f; b.puff(t, .10f, a, b.r.range(2600, 3600), 1700, .9f, .012f); b.puff(t + .01f, .06f, a * .5f, 6200, 4200, 1.1f, .01f); b.mode(t, 82, a * .22f, .022f); } }},
	{"schritt.kies", 4, .55f, 3.f, false, [](B& b, int) { for (int k = 0; k < 2; ++k) for (int i = 0; i < 11; ++i) { const float t = float(k) * .055f + b.r.f() * .05f; b.puff(t, b.r.range(.008f, .022f), b.r.range(.3f, 1.f), b.r.range(2200, 5600), b.r.range(1600, 3400), .5f, .0008f); } b.mode(0, 105, .35f, .02f); }},
	{"schritt.stein", 4, .5f, 3.f, false, [](B& b, int) { const float f = b.r.range(310, 390); b.wood(0, f, .5f, .012f); b.puff(0, .03f, .9f, 2400, 1200, .8f, .001f); b.puff(.055f, .045f, .5f, 3400, 1900, .9f, .006f); b.mode(0, 120, .5f, .02f); }},
	{"schritt.schnee", 4, .42f, 2.f, false, [](B& b, int) { for (int i = 0; i < 26; ++i) { const float t = .10f * float(i) / 26 + b.r.f() * .006f; b.puff(t, .012f, .3f + .7f * std::sin(kPi * float(i) / 26), b.r.range(900, 2100), b.r.range(700, 1300), .35f, .001f); } }},
	{"schritt.holz", 4, .55f, 3.4f, false, [](B& b, int v) { const float f = 128.f + 17.f * float(v); b.wood(0, f, 1, .038f); b.wood(.058f, f * 1.22f, .42f, .026f); b.puff(0, .03f, .35f, 1800, 700, .8f, .001f); if (v == 3) b.puff(.07f, .10f, .12f, 620, 780, .05f, .02f, 1.f); }},
	{"schritt.schindel", 4, .5f, 3.f, false, [](B& b, int v) { const float f = 330.f + 45.f * float(v); b.wood(0, f, .8f, .02f); b.wood(.03f, f * 1.37f, .5f, .015f); b.wood(.062f, f * .86f, .4f, .018f); b.puff(0, .05f, .4f, 3800, 2100, .8f, .002f); }},
	{"schritt.wasser", 4, .5f, 3.f, false, [](B& b, int) { b.puff(0, .20f, .7f, 900, 2600, .7f, .02f); for (int i = 0; i < 7; ++i) b.drop(b.r.range(.02f, .22f), b.r.range(420, 1300), b.r.range(.15f, .5f), b.r.range(.012f, .03f)); }},
	{"schritt.eis", 4, .45f, 3.f, false, [](B& b, int) { b.metal(0, b.r.range(1500, 1900), .4f, .05f); b.puff(0, .05f, .7f, 5200, 3300, .5f, .001f); b.mode(0, 210, .3f, .02f); for (int i = 0; i < 4; ++i) b.puff(b.r.range(.02f, .09f), .006f, .5f, 6500, 6000, .3f, .0005f); }},
	// Bewegung
	{"sprung", 3, .4f, 3.f, false, [](B& b, int) { b.puff(0, .20f, .8f, 500, 1500, .8f, .03f); b.puff(.02f, .12f, .3f, 2600, 3800, .9f, .03f); }},
	{"landung", 3, .6f, 4.f, false, [](B& b, int) { b.mode(0, 68, 1, .055f, .5f); b.puff(0, .12f, .7f, 1500, 500, .8f, .002f); b.puff(.03f, .18f, .3f, 2800, 1200, .9f, .02f); }},
	{"landung.hart", 2, .85f, 6.f, false, [](B& b, int) { b.mode(0, 52, 1.2f, .09f, .8f); b.mode(0, 96, .6f, .05f, .3f); b.puff(0, .22f, 1, 1900, 400, .7f, .001f); for (int i = 0; i < 12; ++i) b.puff(b.r.range(.04f, .34f), .014f, .4f, 3000, 1700, .5f, .001f); }},
	{"windtritt", 3, .85f, 9.f, false, [](B& b, int) { b.puff(0, .09f, .7f, 500, 2200, .5f, .03f, 1.f); b.puff(.055f, .34f, 1.3f, 3400, 380, .42f, .004f); b.mode(.055f, 74, .9f, .07f, 1.1f); b.puff(.07f, .5f, .4f, 1200, 2600, .22f, .05f); b.mode(.06f, 587, .10f, .16f); b.mode(.06f, 880, .06f, .13f); }},
	{"windtritt.genau", 1, .5f, 9.f, false, [](B& b, int) { for (int i = 0; i < 3; ++i) { static const float f[] = {1174.7f, 1480, 1760}; b.metal(.05f * float(i), f[i], .5f, .32f); } b.puff(0, .25f, .2f, 5200, 7000, .3f, .02f); }},
	{"gleiter.auf", 2, .75f, 7.f, false, [](B& b, int) { b.puff(0, .10f, .5f, 1100, 2400, .8f, .02f, 1.f); b.puff(.085f, .16f, 1.3f, 1500, 380, .7f, .001f); b.mode(.085f, 98, 1, .06f, .7f); b.wood(.10f, 420, .4f, .03f); b.wood(.14f, 510, .25f, .03f); for (int i = 0; i < 5; ++i) b.puff(.18f + .06f * float(i), .06f, .35f / (1 + float(i) * .5f), 900, 600, .7f, .012f); }},
	{"gleiter.zu", 2, .5f, 6.f, false, [](B& b, int) { for (int i = 0; i < 6; ++i) b.puff(.035f * float(i), .06f, .7f, 1500 - 120 * float(i), 800, .8f, .01f); b.wood(.2f, 370, .5f, .025f); }},
	// Nachtwache: Klinge aus Stahl und Licht. Luftzug, darueber ein singender Ton; Treffer trocken und tief, das freie Licht als Glockenspiel
	{"windsprung", 3, .7f, 7.f, false, [](B& b, int v) { b.puff(0, .30f, 1.2f, 700, 3600, .45f, .012f); b.puff(.02f, .20f, .6f, 5200, 1500, .5f, .01f); b.mode(0, 96, .5f, .05f, .9f); b.mode(.03f, 880 + 60 * float(v), .10f, .12f, .3f, .02f); }},
	{"klinge.ziehen", 1, .65f, 6.f, false, [](B& b, int) { b.puff(0, .30f, .7f, 2400, 7200, .22f, .05f, 1.f); b.metal(.20f, 1318.5f, .55f, .7f); b.metal(.21f, 1975.5f, .25f, .5f); b.pluck(.34f, 587.3f, .3f, .9f, .5f); b.pluck(.46f, 880, .3f, .9f, .5f); }},
	{"hieb", 4, .6f, 7.f, false, [](B& b, int v) { static const float f[] = {1046.5f, 1174.7f, 987.8f, 1318.5f}; b.puff(0, .17f, 1.1f, 900 + 90 * float(v), 4600, .35f, .03f); b.puff(.05f, .16f, .6f, 5200, 1400, .4f, .02f); b.mode(.04f, f[v], .13f, .20f, .12f, .02f); b.mode(.04f, f[v] * 1.503f, .07f, .16f, .12f, .02f); }},
	{"hieb.schwer", 2, .8f, 9.f, false, [](B& b, int v) { b.puff(0, .28f, 1.3f, 420, 3000, .4f, .06f); b.puff(.10f, .24f, .9f, 3800, 700, .4f, .02f); b.mode(.12f, 82, .8f, .09f, .8f); b.mode(.09f, 698.5f + 40 * float(v), .15f, .30f, .1f, .03f); b.mode(.09f, 1046.5f, .10f, .28f, .1f, .03f); }},
	{"hieb.stich", 2, .7f, 8.f, false, [](B& b, int) { b.puff(0, .13f, 1.2f, 1600, 7600, .3f, .008f); b.metal(.02f, 1760, .28f, .22f); b.puff(.07f, .22f, .5f, 6200, 2200, .35f, .01f); }},
	{"wirbel", 1, .85f, 11.f, false, [](B& b, int) { for (int i = 0; i < 2; ++i) { const float t = .23f * float(i); b.puff(t, .27f, 1.1f, 600, 3400, .4f, .09f); b.puff(t + .10f, .22f, .6f, 4200, 900, .4f, .05f); } static const float f[] = {587.3f, 880, 1174.7f}; for (int i = 0; i < 3; ++i) b.mode(.06f * float(i), f[i], .14f, .42f, .06f, .05f); }},
	{"sturz", 1, .75f, 10.f, false, [](B& b, int) { b.puff(0, .55f, 1.1f, 5600, 420, .35f, .05f, 1.f); b.mode(.02f, 1174.7f, .16f, .30f, -.35f, .03f); b.metal(0, 1568, .22f, .3f); }},
	{"einschlag", 2, .95f, 16.f, false, [](B& b, int) { b.mode(0, 46, 1.5f, .20f, 1.1f); b.mode(0, 92, .8f, .10f, .6f); b.puff(0, .34f, 1.2f, 2400, 240, .5f, .001f); for (int i = 0; i < 16; ++i) b.puff(b.r.range(.05f, .55f), .016f, .35f, 3200, 1500, .5f, .001f); b.bell(.02f, 293.7f, .35f, .9f); b.bell(.05f, 440, .22f, .8f); }},
	{"klinge.voll", 1, .55f, 7.f, false, [](B& b, int) { b.metal(0, 2349, .5f, .5f); b.pluck(.0f, 1174.7f, .4f, .6f, .4f); }},
	{"klinge.glanz", 1, .6f, 9.f, false, [](B& b, int) { static const float f[] = {587.3f, 880, 1174.7f, 1760}; for (int i = 0; i < 4; ++i) b.pluck(.055f * float(i), f[i], .55f, .9f, .45f); b.puff(0, .6f, .14f, 2400, 7600, .25f, .3f, 1.f); }},
	{"welle", 2, .95f, 16.f, false, [](B& b, int v) { b.puff(0, .20f, .8f, 600, 5200, .35f, .08f, 1.f); b.puff(.10f, .80f, 1.2f, 4200, 380, .45f, .01f); b.mode(.10f, 73.4f, 1.1f, .22f, .7f); static const float f[] = {293.7f, 440, 587.3f, 880, 1318.5f}; for (int i = 0; i < 5; ++i) b.bell(.09f + .012f * float(i), f[i] * (v ? 1.122f : 1.f), .22f, .8f); }},
	{"treffer", 4, .8f, 8.f, false, [](B& b, int v) { b.mode(0, 118 + 9 * float(v), 1.1f, .05f, .7f); b.puff(0, .07f, 1, 2600, 700, .6f, .001f); b.metal(.002f, 1244.5f + 80 * float(v), .30f, .12f); b.puff(.02f, .12f, .4f, 900, 300, .7f, .004f); }},
	{"treffer.stein", 4, .85f, 9.f, false, [](B& b, int v) { b.wood(0, 210 + 24 * float(v), 1, .035f); b.metal(0, 1660 + 90 * float(v), .5f, .16f); b.puff(0, .05f, .9f, 3600, 1500, .6f, .001f); for (int i = 0; i < 6; ++i) b.puff(b.r.range(.03f, .20f), .01f, .4f, 3600, 2000, .5f, .001f); }},
	{"wesen.frei", 3, .8f, 12.f, false, [](B& b, int v) { static const float n[3][5] = {{587.3f, 740, 880, 1174.7f, 1760}, {659.3f, 880, 987.8f, 1318.5f, 1975.5f}, {493.9f, 740, 987.8f, 1174.7f, 1480}}; b.puff(0, .22f, .7f, 700, 260, .6f, .003f); for (int i = 0; i < 5; ++i) b.pluck(.05f + .062f * float(i), n[v][i], .55f, .9f, .5f); b.bell(.36f, n[v][0], .18f, 1.f); b.puff(.05f, .8f, .14f, 1600, 6800, .25f, .25f, 1.f); }},
	{"beute", 3, .5f, 6.f, false, [](B& b, int v) { static const float f[] = {1174.7f, 1318.5f, 1480}; b.pluck(0, f[v], .6f, .5f, .45f); b.pluck(.065f, f[v] * 1.5f, .5f, .6f, .4f); }},
	{"getroffen", 2, .85f, 7.f, false, [](B& b, int) { b.mode(0, 70, 1.2f, .08f, .8f); b.puff(0, .16f, .9f, 1300, 350, .6f, .002f); b.mode(.01f, 311.1f, .28f, .20f, -.12f); b.mode(.01f, 440, .20f, .18f, -.12f); }},
	{"ausgewichen", 1, .7f, 8.f, false, [](B& b, int) { b.puff(0, .30f, .6f, 6800, 1800, .3f, .01f); b.metal(.01f, 1975.5f, .35f, .5f); b.pluck(.03f, 987.8f, .45f, .8f, .5f); b.pluck(.09f, 1480, .4f, .8f, .5f); }},
	{"zerstreut", 1, .8f, 10.f, false, [](B& b, int) { static const float f[] = {880, 698.5f, 587.3f, 440, 349.2f}; for (int i = 0; i < 5; ++i) b.pluck(.13f * float(i), f[i], .5f, 1.f, .45f); b.puff(0, 1.3f, .5f, 2600, 260, .4f, .1f, 1.f); }},
	{"heim", 1, .75f, 12.f, false, [](B& b, int) { static const float f[] = {293.7f, 440, 587.3f, 740, 880}; for (int i = 0; i < 5; ++i) b.pluck(.10f * float(i), f[i], .55f, 1.2f, .5f); b.puff(0, 1.2f, .5f, 420, 2600, .35f, .4f, 1.f); b.bell(.5f, 293.7f, .3f, 1.3f); }},
	{"ruf", 2, .95f, 40.f, false, [](B& b, int v) { const float f = v ? 98.f : 87.3f; for (int k = 0; k < 2; ++k) { const float t = 1.05f * float(k), g = k ? 1.5f : 1.f; static const float a[] = {.9f, .7f, .5f, .28f, .16f, .08f}; for (int i = 0; i < 6; ++i) b.mode(t, f * g * float(i + 1), a[i], .42f - .03f * float(i), -.03f, .16f); b.puff(t, .9f, .22f, 420, 700, .5f, .12f, 1.f); } b.puff(0, 1.6f, .5f, 300, 1500, .4f, .3f, 1.f); }}, // Alphornruf ueber die Wiese
	{"ruf.ende", 1, .95f, 40.f, false, [](B& b, int) { static const float f[] = {293.7f, 370, 440, 587.3f, 740, 880}; for (int i = 0; i < 6; ++i) b.bell(.11f * float(i), f[i], .34f, 1.6f); b.puff(0, 1.8f, .5f, 380, 2800, .35f, .5f, 1.f); b.mode(0, 73.4f, .8f, .6f, .1f, .03f); }},
	// Stimmen der Nachtwesen: Russlinge zischeln, Falter sirren, der Steinmahr mahlt
	{"russ.auf", 3, .45f, 5.f, false, [](B& b, int v) { b.puff(0, .22f, .8f, 700, 1900, .7f, .04f); for (int i = 0; i < 3; ++i) b.drop(.05f + .06f * float(i), 360 + 60 * float(v) + 50 * float(i), .4f, .02f, .8f); }},
	{"russ.ziel", 3, .55f, 6.f, false, [](B& b, int v) { for (int i = 0; i < 9; ++i) b.puff(.035f * float(i), .03f, .3f + .07f * float(i), 2600 + 160 * float(i), 1500, .35f, .003f); b.mode(0, 190 + 14 * float(v), .4f, .16f, -.3f, .05f); }},
	{"russ.sprung", 3, .55f, 6.f, false, [](B& b, int v) { b.drop(0, 420 + 50 * float(v), .7f, .06f, 1.4f); b.puff(0, .18f, .8f, 900, 2800, .6f, .02f); }},
	{"falter.auf", 2, .45f, 7.f, false, [](B& b, int) { for (int i = 0; i < 6; ++i) b.puff(.075f * float(i), .07f, .7f, 420, 900, .7f, .02f); }},
	{"falter.ziel", 2, .55f, 9.f, false, [](B& b, int v) { for (int i = 0; i < 16; ++i) b.puff(.030f * float(i), .028f, .25f + .05f * float(i), 1500 + 90 * float(i), 2100, .4f, .008f); b.mode(0, 1396.9f + 90 * float(v), .16f, .34f, .1f, .25f); b.mode(0, 1480 + 90 * float(v), .13f, .34f, .1f, .25f); }},
	{"falter.sturz", 2, .65f, 10.f, false, [](B& b, int) { b.puff(0, .55f, 1.1f, 700, 2800, .4f, .10f, 1.f); b.mode(0, 932.3f, .18f, .28f, .4f, .04f); }},
	{"mahr.auf", 2, .85f, 14.f, false, [](B& b, int) { for (int i = 0; i < 26; ++i) b.wood(b.r.range(0, 1.1f), b.r.range(90, 300), b.r.range(.2f, .8f), .03f); b.puff(0, 1.2f, .8f, 180, 420, .5f, .3f, 1.f); b.mode(.1f, 55, .8f, .5f, .1f, .2f); }},
	{"mahr.ziel", 2, .8f, 13.f, false, [](B& b, int v) { b.puff(0, .85f, .9f, 160, 700, .35f, .4f, 1.f); b.mode(0, 65.4f + 4 * float(v), .8f, .45f, .5f, .35f); b.mode(0, 98 + 6 * float(v), .5f, .40f, .5f, .35f); for (int i = 0; i < 14; ++i) b.wood(b.r.range(0, .8f), b.r.range(140, 380), .35f, .02f); }},
	{"mahr.schlag", 2, 1.f, 20.f, false, [](B& b, int) { b.mode(0, 40, 1.6f, .28f, 1.2f); b.mode(0, 78, .9f, .13f, .7f); b.puff(0, .5f, 1.2f, 1700, 160, .5f, .001f); for (int i = 0; i < 22; ++i) b.wood(b.r.range(.02f, .6f), b.r.range(160, 460), b.r.range(.15f, .5f), .02f); }},
	{"griff", 3, .45f, 3.f, false, [](B& b, int) { b.puff(0, .05f, 1, 1500, 800, .8f, .002f); b.mode(0, 150, .4f, .02f); b.puff(.05f, .09f, .35f, 2900, 1900, .8f, .02f); }},
	{"platsch", 3, .8f, 8.f, false, [](B& b, int) { b.mode(0, 72, .7f, .06f, .9f); b.puff(0, .5f, 1.2f, 900, 2900, .8f, .004f); b.puff(.10f, .8f, .4f, 3600, 1800, .8f, .08f); for (int i = 0; i < 26; ++i) b.drop(.05f + std::pow(b.r.f(), 1.6f) * .9f, b.r.range(380, 1700), b.r.range(.08f, .4f), b.r.range(.01f, .035f)); }},
	{"auftauchen", 2, .55f, 5.f, false, [](B& b, int) { b.puff(0, .35f, .8f, 700, 2300, .8f, .05f); for (int i = 0; i < 16; ++i) b.drop(b.r.range(.08f, .9f), b.r.range(700, 2100), b.r.range(.1f, .35f), b.r.range(.008f, .025f)); b.puff(.25f, .30f, .28f, 1300, 1900, .5f, .10f); }},
	{"rueckkehr", 1, .5f, 8.f, false, [](B& b, int) { b.puff(0, .9f, .5f, 400, 2600, .3f, .35f, 1.f); static const float f[] = {293.7f, 370, 440, 587.3f}; for (int i = 0; i < 4; ++i) b.pluck(.12f + .11f * float(i), f[i], .5f, .5f, .5f); }},
	{"loslassen", 2, .4f, 4.f, false, [](B& b, int) { b.mode(0, 196, .5f, .09f, -.2f); b.mode(0, 392, .3f, .06f, -.2f); b.puff(0, .15f, .6f, 1100, 2300, .6f, .01f); }},
	// Kraefte
	{"kraft.wind", 2, .8f, 9.f, false, [](B& b, int) { b.puff(0, .55f, 1.2f, 420, 2600, .32f, .10f, 1.4f); b.puff(.08f, .6f, .6f, 2600, 700, .3f, .02f); b.mode(.10f, 73, .5f, .12f, .6f); }},
	{"kraft.wasser", 2, .65f, 8.f, false, [](B& b, int) { b.puff(0, .5f, .6f, 700, 2100, .6f, .08f); for (int i = 0; i < 22; ++i) b.drop(b.r.range(0, .5f), 380 + 1200 * float(i) / 22, b.r.range(.12f, .35f), .022f); }},
	{"kraft.wurzel", 2, .75f, 8.f, false, [](B& b, int) { b.mode(0, 62, .7f, .3f, .3f, .05f); for (int i = 0; i < 16; ++i) { const float t = .05f + .85f * std::pow(float(i) / 16, .8f); b.wood(t, b.r.range(170, 420), b.r.range(.25f, .8f), .022f); } b.puff(.1f, .9f, .3f, 300, 900, .12f, .2f); }},
	{"kraft.frost", 2, .6f, 8.f, false, [](B& b, int) { for (int i = 0; i < 20; ++i) b.metal(std::pow(b.r.f(), 1.4f) * .6f, b.r.range(1700, 4300), b.r.range(.06f, .28f), b.r.range(.05f, .2f)); b.puff(0, .5f, .5f, 6200, 3200, .3f, .02f); for (int i = 0; i < 9; ++i) b.puff(b.r.range(0, .4f), .008f, .7f, 5000, 4000, .3f, .0005f); }},
	{"kraft.faden", 2, .65f, 10.f, false, [](B& b, int) { b.pluck(0, 440, 1, .5f, .72f); b.pluck(.03f, 660, .5f, .4f, .7f); b.puff(0, .28f, .5f, 1500, 6500, .3f, .01f); for (int i = 0; i < 6; ++i) b.mode(.05f + .035f * float(i), 1760 + 220 * float(i), .06f, .12f); }},
	{"kraft.stein", 2, .9f, 11.f, false, [](B& b, int) { b.mode(0, 41, 1.3f, .4f, .5f, .02f); b.mode(0, 63, .7f, .25f, .3f, .02f); b.puff(0, 1.0f, .9f, 260, 120, .6f, .06f, 1.2f); for (int i = 0; i < 30; ++i) b.puff(b.r.range(.02f, .95f), b.r.range(.01f, .03f), b.r.range(.2f, .8f), b.r.range(900, 2600), 700, .5f, .001f); b.wood(.86f, 92, 1, .07f); }},
	{"kraft.glut", 2, .6f, 8.f, false, [](B& b, int) { b.puff(0, .7f, .9f, 300, 1100, .5f, .06f); for (int i = 0; i < 24; ++i) b.puff(b.r.range(.05f, .9f), .005f, b.r.range(.2f, 1), 3800, 2600, .4f, .0004f); for (int i = 0; i < 9; ++i) for (int j = 0; j < 4; ++j) b.puff(.1f + .07f * float(i) + .018f * float(j), .012f, .22f, 2100, 1700, .5f, .003f); }},
	{"kraft.echo", 1, .6f, 10.f, false, [](B& b, int) { static const float f[] = {587.3f, 440, 293.7f}; for (int i = 0; i < 3; ++i) { const int n = int(1.1f * R); for (int k = 0; k < n; ++k) { const float x = float(k) / R, e = std::sin(kPi * float(k) / float(n)); b.put(int(.16f * float(i) * R) + k, .3f * e * e * std::sin(kTau * f[i] * x + 1.5f * std::sin(kTau * 3.1f * x)) * (.6f + .4f * x)); } } b.puff(0, 1.2f, .25f, 900, 2600, .15f, .5f, 1.f); b.echo(.23f, .45f, 3); }},
	{"lernen", 1, .75f, 20.f, false, [](B& b, int) { static const float f[] = {293.7f, 440, 587.3f, 740, 880, 1174.7f}; for (int i = 0; i < 6; ++i) b.pluck(.13f * float(i), f[i], .7f, 1.1f, .55f); b.bell(.78f, 587.3f, .35f, 1.3f); b.puff(0, 1.2f, .18f, 900, 5200, .25f, .5f, 1.f); }},
	{"schritt.neu", 1, .5f, 10.f, false, [](B& b, int) { b.pluck(0, 440, .7f, .6f, .5f); b.pluck(.14f, 587.3f, .8f, .8f, .5f); b.pluck(.14f, 740, .35f, .7f, .5f); }},
	{"fertig", 1, .6f, 10.f, false, [](B& b, int) { static const float f[] = {293.7f, 370, 440, 587.3f}; for (int i = 0; i < 4; ++i) b.pluck(.09f * float(i), f[i], .7f, .9f, .52f); b.wood(.36f, 220, .3f, .04f); }},
	// Werkstatt und Haus
	{"bau", 3, .7f, 9.f, false, [](B& b, int v) { b.wood(0, 190, 1, .045f); b.wood(.17f, 205, .8f, .045f); b.wood(.33f, 236 + 12 * float(v), .9f, .05f); b.puff(.33f, .2f, .3f, 1500, 500, .7f, .005f); }},
	{"hammer", 3, .6f, 10.f, false, [](B& b, int v) { b.wood(0, 270 + 14 * float(v), 1, .04f); b.metal(0, 1900, .22f, .03f); }},
	{"saege", 2, .45f, 8.f, false, [](B& b, int) { for (int k = 0; k < 2; ++k) { const float t0 = .40f * float(k); for (int i = 0; i < 26; ++i) b.puff(t0 + .011f * float(i), .010f, .3f + .7f * std::sin(kPi * float(i) / 26), k ? 2100.f : 2700.f, k ? 1500.f : 1900.f, .3f, .001f); } }},
	{"klopfen", 1, .6f, 6.f, false, [](B& b, int) { for (int i = 0; i < 3; ++i) b.wood(.16f * float(i), 330, .8f, .03f); }},
	{"knoten", 2, .4f, 3.f, false, [](B& b, int) { for (int i = 0; i < 3; ++i) b.puff(.11f * float(i), .10f, .7f, 700, 1700, .4f, .03f); b.puff(.36f, .05f, 1, 1300, 700, .6f, .003f); }},
	{"kurbel", 2, .6f, 8.f, false, [](B& b, int) { for (int i = 0; i < 6; ++i) { b.metal(.085f * float(i), 820, .4f, .03f); b.wood(.085f * float(i) + .01f, 260, .4f, .02f); } b.puff(0, .5f, .3f, 420, 610, .05f, .05f, 1.f); }},
	{"moebel", 2, .55f, 5.f, false, [](B& b, int) { b.puff(0, .22f, .5f, 380, 520, .12f, .03f, 1.f); b.wood(.2f, 150, 1, .05f); b.wood(.24f, 176, .5f, .04f); }},
	{"lehm", 3, .55f, 5.f, false, [](B& b, int v) { b.puff(0, .16f, .9f, 420, 190, .7f, .012f); b.mode(.01f, 118 - 8 * float(v), .7f, .05f, .5f); for (int i = 0; i < 9; ++i) b.drop(.03f + .018f * float(i) + b.r.f() * .01f, b.r.range(180, 480), .16f, .012f, .9f); b.puff(.2f, .12f, .45f, 900, 420, .8f, .02f); }},
	{"schaufel", 3, .5f, 5.f, false, [](B& b, int v) { b.puff(0, .10f, .8f, 1500, 520, .8f, .004f); b.metal(.01f, 1400 + 90 * float(v), .05f, .03f); b.puff(.34f, .22f, .5f, 700, 1300, .9f, .05f, 1.f); for (int i = 0; i < 12; ++i) b.puff(.5f + b.r.f() * .2f, .012f, b.r.f() * .4f, 1900, 900, .7f, .001f); }},
	{"scheibe", 2, .5f, 5.f, false, [](B& b, int) { b.puff(0, 1.9f, .5f, 240, 420, .5f, .2f, 1.1f); for (int i = 0; i < 22; ++i) b.drop(.1f + .075f * float(i) + b.r.f() * .03f, b.r.range(260, 620), .10f * (1 - float(i) / 30), .02f, .5f); b.wood(0, 150, .4f, .05f); }},
	{"geschirr", 3, .5f, 6.f, false, [](B& b, int v) { for (int i = 0; i < 5; ++i) { const float t = .09f * float(i) + b.r.f() * .04f, f = b.r.range(1150, 1900) + 60 * float(v), a = b.r.range(.35f, 1.f); b.mode(t, f, a, .055f); b.mode(t, f * 1.83f, a * .5f, .03f); b.mode(t, f * 2.9f, a * .25f, .016f); b.puff(t, .008f, a * .4f, 4200, 2600, .7f, .0005f); } }},
	{"besteck", 3, .4f, 4.f, false, [](B& b, int v) { for (int i = 0; i < 2; ++i) { const float t = .13f * float(i) + b.r.f() * .03f, f = 2100 + 260 * float(v) + b.r.range(-120, 120); b.mode(t, f, .9f, .04f); b.mode(t, f * 1.71f, .4f, .025f); b.puff(t, .006f, .3f, 5200, 3600, .7f, .0005f); } }},
	{"ofen.an", 1, .6f, 12.f, false, [](B& b, int) { b.puff(0, 1.6f, 1.f, 180, 720, .5f, .35f, 1.4f); b.puff(.1f, 1.2f, .4f, 900, 300, .6f, .2f); for (int i = 0; i < 26; ++i) b.puff(.2f + b.r.f() * 1.2f, .008f, b.r.range(.2f, .8f), b.r.range(1800, 4200), 1400, .6f, .0006f); }},
	{"ofen.aus", 1, .4f, 10.f, false, [](B& b, int) { b.puff(0, 1.8f, .8f, 420, 120, .5f, .15f, 1.6f); for (int i = 0; i < 5; ++i) b.metal(.4f + .33f * float(i) + b.r.f() * .1f, b.r.range(1700, 2600), .12f, .03f); }},
	{"ofentuer", 1, .6f, 10.f, false, [](B& b, int) { b.puff(0, .9f, .7f, 260, 340, .3f, .06f, .8f); for (int i = 0; i < 16; ++i) b.puff(.055f * float(i), .03f, b.r.range(.2f, .6f), 900, 500, .5f, .003f); b.mode(.9f, 74, 1, .09f, .4f); b.puff(.9f, .1f, .8f, 700, 200, .8f, .002f); }},
	{"zisch", 2, .5f, 8.f, false, [](B& b, int) { b.puff(0, .7f, .9f, 5200, 2600, .9f, .01f, 1.6f); b.puff(0, .3f, .4f, 1800, 900, .8f, .005f); }},
	{"nehmen", 2, .4f, 3.f, false, [](B& b, int) { b.puff(0, .08f, .8f, 1400, 2300, .8f, .01f); b.wood(.05f, 430, .3f, .02f); }},
	{"schaufel", 2, .5f, 5.f, false, [](B& b, int) { b.puff(0, .20f, .8f, 1500, 3100, .6f, .02f); for (int i = 0; i < 14; ++i) b.puff(.18f + b.r.f() * .3f, .02f, .4f, 1500, 800, .6f, .002f); }},
	{"seil", 2, .5f, 5.f, false, [](B& b, int) { for (int i = 0; i < 9; ++i) b.puff(.05f * float(i), .04f, .5f, 480 + 60 * float(i), 760, .12f, .008f); b.mode(.45f, 130, .7f, .07f, .3f); }},
	{"tuch", 3, .45f, 4.f, false, [](B& b, int) { b.puff(0, .28f, .8f, 1000, 2100, .8f, .07f); b.puff(.12f, .22f, .5f, 2400, 1200, .8f, .05f); }},
	{"tuer.auf", 2, .55f, 7.f, false, [](B& b, int v) { b.metal(0, 900, .25f, .025f); b.wood(.01f, 260, .5f, .025f); const float f = 320.f + 70.f * float(v); for (int i = 0; i < 30; ++i) b.puff(.08f + .016f * float(i), .02f, .35f * std::sin(kPi * float(i) / 30), f * (1 + .018f * float(i)), f * 1.2f, .04f, .002f); b.puff(.05f, .5f, .15f, 500, 900, .7f, .1f); }},
	{"tuer.zu", 2, .6f, 8.f, false, [](B& b, int) { b.puff(0, .2f, .2f, 900, 500, .7f, .05f); b.wood(.19f, 112, 1, .06f); b.wood(.2f, 170, .5f, .05f); b.metal(.22f, 760, .3f, .03f); }},
	{"webschlag", 3, .6f, 7.f, false, [](B& b, int v) { b.puff(0, .14f, .35f, 1300, 3300, .5f, .03f, 1.f); b.wood(.13f, 205 + 9 * float(v), 1, .04f); b.wood(.145f, 330, .4f, .025f); b.mode(.13f, 88, .4f, .04f); }},
	{"wurzel.fest", 1, .7f, 9.f, false, [](B& b, int) { for (int i = 0; i < 4; ++i) b.wood(.06f * float(i), 150 - 12 * float(i), .8f, .05f); b.mode(.2f, 55, 1, .14f, .4f); b.puff(.22f, .5f, .3f, 2600, 3900, .7f, .08f); }},
	{"verbruch", 1, .95f, 40.f, false, [](B& b, int) { b.puff(0, 3.4f, 1.f, 120, 52, .5f, .18f, 1.4f); b.puff(.1f, 2.7f, .5f, 420, 170, .6f, .3f, 1.3f); for (int i = 0; i < 26; ++i) { const float t = .1f + 2.6f * std::pow(b.r.f(), 1.3f), a = b.r.range(.25f, .8f) * (1 - t * .2f); b.mode(t, b.r.range(68, 190), a, .07f, .4f); b.puff(t, .06f, a * .7f, b.r.range(500, 1300), 300, .8f, .001f); } for (int i = 0; i < 90; ++i) { const float t = .3f + 2.9f * b.r.f(); b.puff(t, .012f, b.r.range(.05f, .28f) * (1 - t * .2f), b.r.range(1600, 4600), 1500, .8f, .0005f); } b.mode(2.3f, 46, 1.f, .22f, .7f); b.wood(2.31f, 92, .7f, .12f); b.echo(.31f, .34f, 3); b.low(5200); }},
	{"seilzug", 3, .6f, 8.f, false, [](B& b, int v) { for (int i = 0; i < 15; ++i) { const float t = .05f * float(i) + b.r.f() * .02f, k = float(i) / 15; b.puff(t, .035f, .45f + .4f * k, 380 + 260 * k + 40 * float(v), 620 + 300 * k, .10f, .006f); } b.mode(.78f, 104 + 12 * float(v), .9f, .10f, .25f); b.wood(.79f, 176 + 14 * float(v), .7f, .06f); for (int i = 0; i < 4; ++i) b.wood(1.0f + .16f * float(i), 210 - 12 * float(i), .22f, .05f); b.echo(.24f, .28f, 3); }},
	{"seilrutsch", 2, .6f, 9.f, false, [](B& b, int) { b.puff(0, .85f, .8f, 1500, 420, .28f, .02f, 1.1f); for (int i = 0; i < 16; ++i) b.wood(.05f * float(i) * (1 + .02f * float(i)), 300 - 7 * float(i), .3f, .02f); b.mode(.88f, 74, 1, .12f, .6f); b.puff(.89f, .3f, .5f, 700, 1600, .8f, .01f); b.echo(.27f, .3f, 3); }},
	{"bruecke.fest", 1, .85f, 16.f, false, [](B& b, int) { for (int i = 0; i < 16; ++i) b.wood(.055f * float(i), 150 + 9.f * float(i), .5f + .02f * float(i), .045f); b.mode(.92f, 73.4f, 1, .30f, .2f); b.pluck(.92f, 146.8f, .8f, .9f, .45f); b.pluck(.98f, 220, .5f, .9f, .45f); b.pluck(1.06f, 293.7f, .45f, 1.1f, .45f); b.echo(.29f, .32f, 3); }},
	{"schleuse", 1, .9f, 30.f, false, [](B& b, int) { b.puff(0, .03f, 1.2f, 4200, 1400, .4f, .0004f); b.metal(0, 620, 1.f, .5f); b.metal(.06f, 910, .6f, .35f); b.puff(.25f, 2.3f, .5f, 300, 760, .14f, .1f, 1.f); for (int i = 0; i < 24; ++i) b.metal(.3f + .088f * float(i), 480 + 8 * float(i), .16f, .03f); b.puff(.4f, 3.2f, .9f, 240, 980, .45f, 1.1f, 1.2f); b.mode(2.45f, 58, 1, .2f, .5f); b.metal(2.45f, 380, .7f, .5f); b.echo(.33f, .36f, 3); }},
	{"eis.knack", 3, .6f, 10.f, false, [](B& b, int) { b.puff(0, .03f, 1, 3800, 1500, .4f, .0004f); b.metal(0, b.r.range(900, 1400), .5f, .09f); b.mode(0, 240, .5f, .05f, 1.5f); for (int i = 0; i < 6; ++i) b.metal(b.r.range(.02f, .2f), b.r.range(2100, 3900), .14f, .05f); }},
	{"gondel.los", 1, .6f, 14.f, false, [](B& b, int) { b.metal(0, 1174.7f, .5f, .3f); b.metal(.16f, 1174.7f, .4f, .3f); b.puff(.3f, .7f, .5f, 260, 420, .1f, .15f, 1.f); b.wood(.32f, 120, .7f, .06f); }},
	{"gondel.halt", 1, .65f, 14.f, false, [](B& b, int) { b.puff(0, .45f, .5f, 460, 230, .08f, .02f, 1.f); b.wood(.40f, 96, 1, .08f); b.wood(.52f, 118, .5f, .06f); b.metal(.6f, 1174.7f, .4f, .3f); }},
	// Glocken und Tiere
	{"glocke1", 1, .9f, 150.f, false, [](B& b, int) { b.bell(0, 293.7f, 1, 2.4f); b.mode(0, 73.4f, .35f, 1.6f); }},
	{"glocke2", 1, .85f, 150.f, false, [](B& b, int) { b.bell(0, 370.f, 1, 2.1f); b.mode(0, 92.5f, .3f, 1.4f); }},
	{"glocke3", 1, .9f, 150.f, false, [](B& b, int) { b.bell(0, 440.f, .9f, 1.9f); b.bell(.004f, 220.f, .45f, 2.4f); b.mode(0, 110.f, .35f, 1.6f); }},
	{"klang.tief", 1, .7f, 40.f, false, [](B& b, int) { b.mode(0, 146.83f, 1, 1.3f, 0, .004f); b.mode(0, 293.66f, .6f, .9f); b.mode(0, 811, .25f, .25f); b.puff(0, .02f, .5f, 1800, 900, .5f, .001f); }},
	{"klang.mitte", 1, .7f, 40.f, false, [](B& b, int) { b.mode(0, 185.f, .8f, 1.2f, 0, .004f); b.mode(0, 370.f, .8f, .9f); b.mode(0, 1021, .25f, .22f); b.puff(0, .02f, .5f, 2100, 1000, .5f, .001f); }},
	{"klang.hoch", 1, .7f, 40.f, false, [](B& b, int) { b.mode(0, 220.f, .6f, 1.1f, 0, .004f); b.mode(0, 440.f, 1, .9f); b.mode(0, 1215, .25f, .2f); b.puff(0, .02f, .5f, 2400, 1200, .5f, .001f); }},
	{"himmel.ton", 1, .5f, 40.f, false, [](B& b, int) { for (float d : {-.35f, .35f}) { b.mode(0, 293.66f + d, .5f, 2.6f, 0, .5f); b.mode(0, 440.f + d * 1.4f, .22f, 2.2f, 0, .7f); } b.mode(0, 146.83f, .4f, 2.4f, 0, .4f); b.puff(0, 3.2f, .10f, 900, 600, .12f, .8f, 1.f); }},
	{"himmel.spannung", 1, .5f, 40.f, false, [](B& b, int) { for (int k = 0; k < 3; ++k) { const float f = 180.f * (1 + .26f * float(k)); for (int i = 0; i < 26; ++i) { const float x = float(i) / 26; b.mode(x * 1.05f + b.r.f() * .02f, f * (1 + .55f * x), .10f + .22f * x, .06f, 0, .012f); } } b.puff(0, 1.1f, .3f, 700, 3400, .5f, .7f, .4f); }},
	{"himmel.schlag", 1, .95f, 150.f, false, [](B& b, int) { b.puff(0, .05f, 1.2f, 5200, 1700, .45f, .0008f); b.puff(.012f, .18f, .7f, 2400, 700, .7f, .002f); b.bell(.004f, 146.83f, 1, 3.f); b.mode(0, 55, .9f, .5f, .7f); b.puff(.05f, 1.1f, .35f, 1500, 4600, .8f, .1f); }},
	{"himmel.weben", 1, .55f, 40.f, false, [](B& b, int) { static const float sc[] = {1, 1.125f, 1.25f, 1.5f, 1.667f, 2, 2.25f, 2.5f, 3, 3.333f, 4}; for (int i = 0; i < 64; ++i) { const float x = float(i) / 64, t = x * 2.15f + b.r.f() * .03f; const float f = 293.66f * sc[std::min(10, int(x * 8 + b.r.f() * 3))]; b.pluck(t, f, .16f + .2f * x, .45f, .42f); } b.puff(0, 2.3f, .4f, 500, 3800, .6f, 1.2f, .8f); b.echo(.21f, .3f, 3); }},
	{"himmel.schluss", 1, .85f, 150.f, false, [](B& b, int) { b.wood(0, 220, .5f, .05f); b.puff(0, .04f, .8f, 3600, 1500, .5f, .0008f); b.bell(.03f, 293.66f, .8f, 2.2f); b.bell(.05f, 440.f, .5f, 1.9f); b.bell(.07f, 587.3f, .35f, 1.6f); b.mode(0, 73.4f, .7f, .9f); b.echo(.38f, .28f, 2); }},
	{"schritt.band", 4, .32f, 3.f, false, [](B& b, int v) { static const float f[] = {587.3f, 659.3f, 740.f, 880.f}; b.puff(0, .09f, .6f, 2100, 1100, .8f, .008f); b.pluck(.004f, f[v % 4], .32f, .28f, .3f); b.mode(0, 110, .3f, .03f); }},
	{"paket.glocke", 3, .34f, 11.f, false, [](B& b, int v) { static const float f[3][3] = {{1568, 2093, 1760}, {1760, 1568, 2349}, {2093, 2349, 1568}}; for (int i = 0; i < 3; ++i) { const float t = .16f * float(i) + .05f * b.r.f(); b.metal(t, f[v][i], .5f - .1f * float(i), .55f); b.mode(t, f[v][i] * .5f, .10f, .4f); } b.puff(0, .5f, .16f, 420, 900, .7f, .12f, 1.2f); }},
	{"paket.zug", 1, .6f, 12.f, false, [](B& b, int) { b.mode(.30f, 330, .5f, .35f, -.12f); b.mode(.31f, 495, .25f, .3f, -.12f); b.puff(.34f, .9f, .9f, 300, 1500, .5f, .10f, 1.3f); for (int i = 0; i < 7; ++i) b.puff(.42f + .075f * float(i), .05f, .5f - .05f * float(i), 700 + 80 * float(i % 3), 380, .6f, .004f); }},
	{"paket.fang", 1, .75f, 8.f, false, [](B& b, int) { b.mode(0, 92, 1.f, .09f, .4f); b.wood(.01f, 210, .45f, .05f); b.puff(0, .16f, .9f, 900, 320, .6f, .003f); for (int i = 0; i < 9; ++i) b.puff(.10f + .05f * float(i) + .02f * b.r.f(), .05f, .3f, 2200 + 900 * b.r.f(), 1500, .5f, .004f); b.metal(.05f, 1760, .30f, .5f); b.metal(.13f, 2093, .22f, .45f); b.metal(.30f, 1568, .14f, .4f); }},
	{"paket.auf", 1, .55f, 6.f, false, [](B& b, int) { b.puff(0, .22f, .7f, 700, 3200, .5f, .02f, 1.f); for (int i = 0; i < 16; ++i) b.puff(.12f + .5f * b.r.f(), .035f, .4f * b.r.f() + .1f, 2400 + 2600 * b.r.f(), 1800, .45f, .002f); for (int i = 0; i < 5; ++i) { static const float n[] = {523, 659, 784, 988, 1319}; b.pluck(.10f + .07f * float(i), n[i], .34f, .4f, .6f); } }},
	{"paket.los", 1, .55f, 10.f, false, [](B& b, int) { b.puff(0, .03f, 1.f, 3200, 1400, .5f, .0006f); b.pluck(0, 660, .7f, .3f, .7f); b.mode(.02f, 520, .4f, .4f, .5f); b.puff(.04f, .5f, .4f, 1600, 420, .5f, .03f); }},
	{"schlitten.los", 1, .6f, 40.f, false, [](B& b, int) { b.wood(0, 150, .8f, .05f); b.puff(.05f, .9f, .5f, 600, 1900, .6f, .3f, 1.f); b.mode(.02f, 1180, .3f, .5f); b.mode(.16f, 1480, .22f, .5f); }},
	{"schlitten.halt", 1, .6f, 40.f, false, [](B& b, int) { b.puff(0, .6f, .5f, 1700, 500, .6f, .03f); b.wood(.42f, 130, .9f, .05f); b.wood(.55f, 170, .5f, .04f); b.mode(.44f, 1480, .3f, .5f); b.mode(.58f, 1180, .22f, .5f); }},
	{"glocke.antwort", 1, .75f, 400.f, false, [](B& b, int) { b.bell(1.1f, 370.f, .8f, 1.9f); b.bell(2.2f, 440.f, .6f, 1.7f); b.echo(.42f, .30f, 2); b.low(2400); }},
	{"vogel.a", 3, .4f, 14.f, false, [](B& b, int v) { float t = 0; for (int i = 0; i < 4 + v; ++i) { const float f = b.r.range(3000, 4200), up = b.r.range(-.25f, .3f), d = b.r.range(.05f, .10f); const int n = int(d * R); float ph = 0; for (int k = 0; k < n; ++k) { const float x = float(k) / float(n); ph += kTau * f * (1 + up * x) / R; b.put(int(t * R) + k, std::sin(ph) * std::sin(kPi * x)); } t += d + b.r.range(.03f, .09f); } }},
	{"vogel.b", 3, .35f, 16.f, false, [](B& b, int) { const float f = b.r.range(2500, 2900); const int n = int(.75f * R); float ph = 0; for (int k = 0; k < n; ++k) { const float x = float(k) / R; ph += kTau * f * (1 + .10f * std::sin(kTau * 17 * x) + .06f * x) / R; b.put(k, std::sin(ph) * std::sin(kPi * float(k) / float(n)) * (.6f + .4f * std::sin(kTau * 17 * x + 1))); } }},
	{"vogel.c", 2, .35f, 20.f, false, [](B& b, int v) { static const float f[] = {1650, 1240}; for (int i = 0; i < 2 + v; ++i) { const float g = f[i % 2]; const int n = int(.22f * R); float ph = 0; for (int k = 0; k < n; ++k) { const float x = float(k) / float(n); ph += kTau * g * (1 - .03f * x) / R; const float e = std::sin(kPi * std::pow(x, .7f)); b.put(int(.30f * float(i) * R) + k, (std::sin(ph) + .12f * std::sin(2 * ph)) * e); } } }},
	{"kauz", 1, .4f, 40.f, false, [](B& b, int) { static const float T[] = {0, .75f, .92f, 1.10f}, D[] = {.42f, .10f, .10f, .62f}; for (int i = 0; i < 4; ++i) { const int n = int(D[i] * R); float ph = 0; for (int k = 0; k < n; ++k) { const float x = float(k) / float(n), s = float(k) / R; ph += kTau * (415 - 25 * x + 7 * std::sin(kTau * 9 * s)) / R; b.put(int(T[i] * R) + k, (std::sin(ph) + .15f * std::sin(2 * ph)) * std::sin(kPi * std::pow(x, .8f))); } } }},
	// Instrumente, Grundton D
	{"ton.harfe", 1, .55f, 20.f, false, [](B& b, int) { b.pluck(0, 293.66f, 1, .85f, .5f); }},
	{"ton.floete", 1, .4f, 20.f, false, [](B& b, int) { const int n = int(1.15f * R); float ph = 0, z = 0; for (int k = 0; k < n; ++k) { const float x = float(k) / R, e = smooth(0, .09f, x) * smooth(1.15f, .55f, x), vib = 1 + .006f * smooth(.2f, .6f, x) * std::sin(kTau * 5.1f * x); ph += kTau * 293.66f * vib / R; z += .12f * (b.white() - z); b.put(k, e * (std::sin(ph) + .28f * std::sin(2 * ph) + .10f * std::sin(3 * ph) + .25f * z)); } }},
	{"ton.bass", 1, .6f, 20.f, false, [](B& b, int) { b.mode(0, 146.83f, 1, .7f, .02f, .006f); b.mode(0, 293.66f, .4f, .4f, 0, .004f); b.mode(0, 440.5f, .14f, .2f); }},
	{"ton.glocke", 1, .45f, 20.f, false, [](B& b, int) { b.bell(0, 293.66f, 1, 1.6f); }},
	{"ton.trommel", 1, .6f, 20.f, false, [](B& b, int) { b.mode(0, 92, 1, .11f, .5f); b.mode(0, 151, .3f, .05f); b.puff(0, .06f, .35f, 900, 400, .8f, .001f); }},
	// Schleifen
	{"bach", 1, .60f, 6.f, true, [](B& b, int) { b.len(8); b.bed(.30f, 620, .9f, [](float u) { return 1 + .25f * wob(u, 3, 0) + .15f * wob(u, 7, .3f); }, [](float u) { return 1 + .2f * wob(u, 5, .1f); }); b.bed(.10f, 2600, 1.f, [](float u) { return 1 + .4f * wob(u, 4, .6f); }, one); for (int i = 0; i < 430; ++i) b.drop(b.r.f() * 8, 320 * std::pow(2.f, b.r.range(0, 2.4f)), std::pow(b.r.f(), 2.f) * .34f, b.r.range(.010f, .034f), b.r.range(.2f, .9f)); }},
	{"wasserfall", 1, .62f, 30.f, true, [](B& b, int) { b.len(8); b.bed(.8f, 210, 1.1f, [](float u) { return 1 + .12f * wob(u, 3, 0); }, one); b.bed(.55f, 900, 1.2f, [](float u) { return 1 + .1f * wob(u, 5, .4f); }, one); b.bed(.22f, 3900, 1.2f, [](float u) { return 1 + .15f * wob(u, 7, .7f); }, one); }},
	{"wind", 1, .55f, 20.f, true, [](B& b, int) { b.len(11); b.bed(1.f, 360, .34f, [](float u) { return .75f + .28f * wob(u, 2, 0) + .2f * wob(u, 5, .2f); }, [](float u) { return 1 + .32f * wob(u, 2, .05f) + .14f * wob(u, 3, .4f); }); b.bed(.35f, 900, .22f, [](float u) { return .5f + .5f * wob(u, 3, .5f) * wob(u, 3, .5f); }, [](float u) { return 1 + .25f * wob(u, 4, .1f); }); }},
	{"regen", 1, .50f, 20.f, true, [](B& b, int) { b.len(6); b.bed(.35f, 4300, 1.2f, one, one); b.bed(.2f, 1500, 1.2f, [](float u) { return 1 + .1f * wob(u, 2, 0); }, one); for (int i = 0; i < 700; ++i) b.puff(b.r.f() * 6, .006f, std::pow(b.r.f(), 3.f) * .9f, b.r.range(2300, 6200), 2000, .6f, .0006f); for (int i = 0; i < 60; ++i) b.drop(b.r.f() * 6, b.r.range(900, 2300), b.r.f() * .14f, .01f); }},
	{"regen.dach", 1, .50f, 20.f, true, [](B& b, int) { b.len(6); b.bed(.25f, 520, .9f, one, one); for (int i = 0; i < 620; ++i) { const float a = std::pow(b.r.f(), 2.5f) * .8f, t = b.r.f() * 6; b.mode(t, b.r.range(260, 920), a, .012f, .1f); b.puff(t, .006f, a * .5f, 1800, 1000, .7f, .0006f); } b.low(2600); }},
	{"rad", 1, .60f, 9.f, true, [](B& b, int) { b.len(6.4f); for (int i = 0; i < 8; ++i) { const float t = .8f * float(i); b.puff(t, .5f, .8f, 500, 1500, .8f, .12f, 1.4f); b.puff(t + .3f, .35f, .4f, 1900, 900, .8f, .05f); for (int k = 0; k < 9; ++k) b.drop(t + b.r.range(.05f, .7f), b.r.range(300, 1100), b.r.range(.08f, .3f), .025f); b.wood(t + .38f, 84 + 6 * float(i % 3), .55f, .06f); } for (int k = 0; k < 2; ++k) for (int i = 0; i < 26; ++i) b.puff(1.1f + 3.2f * float(k) + .014f * float(i), .018f, .16f * std::sin(kPi * float(i) / 26), 280 + 4 * float(i), 330, .05f, .002f); }},
	{"webstuhl", 1, .62f, 8.f, true, [](B& b, int) { b.len(4); for (int i = 0; i < 4; ++i) { const float t = float(i); b.wood(t, 142, .7f, .05f); b.wood(t + .10f, 236, .35f, .03f); b.puff(t + .26f, .17f, .30f, 1500, 3500, .4f, .05f, 1.f); b.wood(t + .44f, i % 2 ? 402.f : 368.f, .4f, .022f); b.wood(t + .66f, 176, 1, .045f); b.mode(t + .66f, 82, .5f, .05f); b.wood(t + .70f, 300, .3f, .03f); } }},
	{"flugwind", 1, .55f, 20.f, true, [](B& b, int) { b.len(6); b.bed(1, 640, .5f, [](float u) { return .85f + .2f * wob(u, 4, 0) + .1f * wob(u, 9, .2f); }, [](float u) { return 1 + .16f * wob(u, 3, .2f); }); b.bed(.3f, 2200, .7f, one, [](float u) { return 1 + .2f * wob(u, 5, 0); }); for (int i = 0; i < 66; ++i) b.puff(6 * (float(i) + b.r.range(-.3f, .3f)) / 66, .05f, b.r.range(.15f, .5f), 420, 260, .7f, .006f); }},
	{"unterwasser", 1, .60f, 20.f, true, [](B& b, int) { b.len(8); b.bed(1, 130, .7f, [](float u) { return .8f + .25f * wob(u, 2, 0); }, [](float u) { return 1 + .2f * wob(u, 3, .3f); }); for (int g = 0; g < 9; ++g) { const float t = b.r.f() * 8; for (int i = 0; i < 7; ++i) b.drop(t + .05f * float(i) + b.r.f() * .03f, b.r.range(240, 640), .28f, .03f, .9f); } b.low(700); }},
	{"grillen", 1, .32f, 20.f, true, [](B& b, int) { b.len(6); for (int c = 0; c < 4; ++c) { const float f = 3900.f + 260.f * float(c), step = 6.f / float(5 + c); for (int i = 0; i < 5 + c; ++i) for (int k = 0; k < 9; ++k) { const float t = step * float(i) + .037f * float(c) + .034f * float(k); const int n = int(.022f * R); for (int q = 0; q < n; ++q) b.put(int(t * R) + q, .3f * std::sin(kTau * f * float(q) / R) * std::sin(kPi * float(q) / float(n))); } } }},
	{"grotte", 1, .55f, 16.f, true, [](B& b, int) { b.len(12); for (int i = 0; i < 17; ++i) { const float t = b.r.f() * 12, f = b.r.range(620, 1700), a = b.r.range(.3f, 1.f); for (int e = 0; e < 7; ++e) b.drop(t + .115f * float(e) * (1 + .1f * float(e % 2)), f, a * std::pow(.52f, float(e)), .03f, .35f); } b.bed(.35f, 120, .3f, [](float u) { return .6f + .3f * wob(u, 2, .2f); }, one); b.bed(.10f, 1400, 1.f, one, one); }},
	{"ofen", 1, .60f, 9.f, true, [](B& b, int) { b.len(9); b.bed(1, 150, .6f, [](float u) { return .8f + .16f * wob(u, 4, 0) + .1f * wob(u, 9, .3f); }, [](float u) { return 1 + .14f * wob(u, 3, .2f); }); b.bed(.22f, 620, .7f, [](float u) { return .8f + .3f * wob(u, 7, .1f); }, one); for (int i = 0; i < 120; ++i) { const float t = b.r.f() * 9, a = std::pow(b.r.f(), 2.f); b.puff(t, .007f, a * .8f, b.r.range(1500, 4200), 1300, .6f, .0006f); if (a > .6f) b.mode(t, b.r.range(380, 900), a * .25f, .012f, .1f); } }},
	{"scheibe.lauf", 1, .50f, 4.f, true, [](B& b, int) { b.len(4.2f); b.bed(.5f, 210, .5f, [](float u) { return .85f + .15f * wob(u, 6, 0); }, one); b.bed(.10f, 1500, .9f, [](float u) { return .7f + .3f * wob(u, 6, .4f); }, one); for (int i = 0; i < 6; ++i) b.wood(.7f * float(i) + .1f, 128, .16f, .03f); }},
	{"tafel", 1, .45f, 9.f, true, [](B& b, int) { b.len(11); b.bed(.10f, 420, .9f, [](float u) { return .8f + .2f * wob(u, 5, 0); }, one); for (int i = 0; i < 34; ++i) { const float t = b.r.f() * 11, f = b.r.range(1300, 2700), a = std::pow(b.r.f(), 1.5f); b.mode(t, f, a * .5f, .04f); b.mode(t, f * 1.77f, a * .2f, .022f); b.puff(t, .006f, a * .2f, 4600, 3000, .7f, .0005f); } for (int i = 0; i < 10; ++i) b.wood(b.r.f() * 11, b.r.range(190, 320), .22f, .03f); }},
	{"durchzug", 1, .50f, 12.f, true, [](B& b, int) { b.len(10); b.bed(1.f, 246, .10f, [](float u) { return .62f + .3f * wob(u, 2, .1f) + .14f * wob(u, 5, .3f); }, [](float u) { return 1 + .05f * wob(u, 2, .1f) + .02f * wob(u, 7, .4f); }); b.bed(.5f, 369, .09f, [](float u) { return .4f + .35f * wob(u, 3, .55f); }, [](float u) { return 1 + .04f * wob(u, 3, .55f); }); b.bed(.45f, 700, .5f, [](float u) { return .7f + .25f * wob(u, 2, .2f); }, [](float u) { return 1 + .22f * wob(u, 2, .2f); }); }}, // die Schachtroehre singt eine Quinte
	{"wasserband", 1, .50f, 6.f, true, [](B& b, int) { b.len(5); b.bed(.3f, 1100, .7f, [](float u) { return .8f + .3f * wob(u, 6, 0); }, [](float u) { return 1 + .3f * wob(u, 4, 0); }); for (int i = 0; i < 210; ++i) b.drop(b.r.f() * 5, b.r.range(500, 2100), b.r.f() * .35f, .02f, .8f); for (int i = 0; i < 12; ++i) b.mode(5.f * float(i) / 12, (i % 3 == 0 ? 880.f : i % 3 == 1 ? 1174.7f : 1480.f), .10f, .35f, 0, .05f); }},
};

const Def* def(const std::string& id) {
	std::string k = id; if (k.size() > 3 && k.compare(k.size() - 3, 3, ".an") == 0) k.resize(k.size() - 3); // Ausholen klingt wie die Kraft, nur leiser und tiefer (macht der Aufrufer)
	for (const Def& d : kDefs) if (k == d.id) return &d; return nullptr;
}

} // namespace

const std::vector<std::string>& soundIds() { static const std::vector<std::string> v = [] { std::vector<std::string> o; for (const Def& d : kDefs) o.push_back(d.id); return o; }(); return v; }
int soundVariants(const std::string& id) { const Def* d = def(id); return d ? d->var : 0; }

Clip synth(const std::string& id, int variant) {
	Clip c; const Def* d = def(id); if (!d) return c; uint32_t seed = 2166136261u; for (const char* q = d->id; *q; ++q) seed = (seed ^ uint32_t(*q)) * 16777619u;
	B b(seed + uint32_t(variant) * 7919u); b.loop = d->loop; d->fn(b, variant); b.high(d->loop ? 28.f : 24.f);
	if (!d->loop) { // Ende sauber ausblenden, stilles Ende abschneiden
		size_t n = b.s.size(); float pk = 0; for (float v : b.s) pk = std::max(pk, std::fabs(v)); while (n > 64 && std::fabs(b.s[n - 1]) < pk * 4e-4f) --n; b.s.resize(n); const size_t f = std::min(n / 4, size_t(R * .02f)); for (size_t i = 0; i < f; ++i) b.s[n - 1 - i] *= float(i) / float(f); for (size_t i = 0; i < std::min<size_t>(n, 24); ++i) b.s[i] *= float(i) / 24.f; }
	float pk = 1e-6f; for (float v : b.s) pk = std::max(pk, std::fabs(v)); float g = d->peak / pk; if (d->loop) { double e = 0; for (float v : b.s) e += double(v) * v; const float rms = float(std::sqrt(e / double(b.s.size()))); g = std::min(g * 1.4f, d->peak * .30f / std::max(1e-6f, rms)); }
	for (float& v : b.s) { v *= g; if (std::fabs(v) > .8f) v = (v > 0 ? 1.f : -1.f) * (.8f + .2f * std::tanh((std::fabs(v) - .8f) / .2f)); } c.s = std::move(b.s); c.loop = d->loop; c.ref = d->ref; return c;
}

// ------------------------------------------------------------------ Vorrat
SoundBank::SoundBank() { for (const Def& d : kDefs) { index[d.id] = {int(clips.size()), d.var}; for (int v = 0; v < d.var; ++v) { auto s = std::make_unique<Slot>(); s->id = d.id; s->variant = v; clips.push_back(std::move(s)); } } }
void SoundBank::build(int threads) {
	auto run = [this] { for (;;) { const int i = next.fetch_add(1); if (i >= int(clips.size())) return; Slot& s = *clips[size_t(i)]; s.c = synth(s.id, s.variant); s.ok.store(true, std::memory_order_release); done.fetch_add(1, std::memory_order_release); } };
	std::vector<std::thread> t; for (int i = 1; i < threads; ++i) t.emplace_back(run); run(); for (std::thread& x : t) x.join();
}
const Clip* SoundBank::find(const std::string& id, uint32_t pick) const { const Def* d = def(id); if (!d) return nullptr; const auto it = index.find(d->id); const Slot& s = *clips[size_t(it->second.first + int(pick % uint32_t(it->second.second)))]; return s.ok.load(std::memory_order_acquire) ? &s.c : nullptr; }

// ------------------------------------------------------------------ Raummischer
EarState earOf(const Show& s, const Options& o) {
	EarState e; e.p = s.cam.out.p; e.q = s.cam.out.q; e.master = o.master; e.music = o.music; e.sound = o.sfx; const float cave = smooth(17, 8, dist(e.p, layout::kGrotto));
	e.room = mix(.05f + .16f * s.shelter, .55f, cave); e.size = mix(.25f + .2f * s.shelter, 1, cave); e.muffle = std::max(s.muffle, s.under); return e;
}
void Mixer::frame(const EarState& e, const std::vector<Cue>& cues, const std::vector<LoopVoice>& loops) {
	const std::lock_guard<std::mutex> g(mx); inEar = e; for (const Cue& c : cues) if (inCues.size() < 64) inCues.push_back(c); inLoops = loops; fresh = true;
}
void Mixer::place(Voice& v, const EarState& e, float muffle) const {
	float g = v.base, cut = 18000; v.pan = 0; v.itd = 0; const float dst = v.flat ? 0 : dist(v.p, e.p);
	if (!v.flat) { const float x = dst / std::max(.5f, v.c ? v.c->ref : 4.f); g /= 1 + std::pow(x, 1.35f); cut /= 1 + dst / 70.f; const V3 l = rot(e.q.inv(), v.p - e.p); const float n = std::max(.3f, len(l)); const float s = clampf(l.y / n, -1, 1), near = smooth(.2f, 1.2f, dst); v.pan = s * near; v.itd = s * near * .00062f; if (l.x < 0) cut *= 1 - .45f * (-l.x / n) * near; }
	if (muffle > .01f) { cut = std::min(cut, 18000.f * std::pow(.026f, muffle)); g *= 1 - .35f * muffle; }
	v.vol = g * e.master * (v.music ? e.music : e.sound); v.cut = cut; v.send = v.music ? .10f : e.room * (.35f + .65f * smooth(1, 25, dst)) + (v.flat ? 0.f : .05f);
}
void Mixer::render(float* out, int frames, int rate) {
	std::vector<Cue> cues; bool got = false; { const std::lock_guard<std::mutex> g(mx); if (fresh) { ear = inEar; cues.swap(inCues); curLoops = inLoops; fresh = false; got = true; } }
	if (lineRate != rate) { lineRate = rate; static const float d[6] = {.0297f, .0371f, .0411f, .0437f, .0533f, .0617f}; for (size_t i = 0; i < 6; ++i) { line[i].assign(size_t(std::max(8.f, d[i] * float(rate))), 0.f); li[i] = 0; lz[i] = 0; } }
	if (got) {
		for (const Cue& c : cues) { const Clip* k = bank.find(c.id, pick++); if (!k || k->s.empty()) continue; Voice* v = nullptr; for (Voice& x : one) if (!x.used) { v = &x; break; } if (!v) { v = &one[0]; for (Voice& x : one) if (x.vol < v->vol) v = &x; } const bool an = c.id.size() > 3 && c.id.compare(c.id.size() - 3, 3, ".an") == 0; *v = Voice{}; v->used = true; v->c = k; v->p = c.p; v->flat = c.flat; v->base = c.vol * (an ? .3f : 1.f); v->pitch = clampf(c.pitch * (an ? .72f : 1.f), .2f, 4.f); v->music = c.id.compare(0, 4, "ton.") == 0; v->muf = v->music ? 0.f : (dist(c.p, ear.p) > 6 && !c.flat ? ear.muffle * .8f : 0.f); }
		for (size_t i = 0; i < lo.size(); ++i) { Voice& v = lo[i]; if (i >= curLoops.size()) { v.base = 0; continue; } const LoopVoice& L = curLoops[i]; if (!v.c || v.id != L.id) { if (v.c && v.l + v.r > .001f) { v.base = 0; continue; } const Clip* k = bank.find(L.id, 0); if (!k) continue; v = Voice{}; v.c = k; v.id = L.id; v.used = v.loop = true; v.at = double(i) * 3001.; v.l = v.r = 0; v.fresh = false; } v.p = L.p; v.base = L.vol; v.pitch = clampf(L.pitch, .3f, 3.f); v.flat = L.flat; v.muf = L.muffle; }
	}
	for (Voice& v : one) if (v.used) place(v, ear, v.muf); for (Voice& v : lo) if (v.c) place(v, ear, v.muf);
	std::fill(out, out + frames * 2, 0.f); std::vector<float> send(size_t(frames), 0.f); int n = 0; const float inc = float(kClipRate) / float(rate);
	auto mix = [&](Voice& v) {
		const std::vector<float>& s = v.c->s; const int N = int(s.size()); const float a = v.pan * .5f + .5f; const float tl = v.vol * std::cos(a * kPi * .5f) * 1.2f, tr = v.vol * std::sin(a * kPi * .5f) * 1.2f; if (v.fresh) { v.l = tl; v.r = tr; v.fresh = false; }
		if (v.loop && v.l + v.r + tl + tr < 1e-5f) { v.at = std::fmod(v.at + double(frames) * double(inc * v.pitch), double(N)); return; } ++n;
		const float sl = (tl - v.l) / float(frames), sr = (tr - v.r) / float(frames), k = 1 - std::exp(-kTau * std::min(v.cut, float(rate) * .45f) / float(rate)); const double step = double(inc * v.pitch); const double ol = v.itd > 0 ? double(v.itd) * kClipRate : 0, orr = v.itd < 0 ? -double(v.itd) * kClipRate : 0;
		auto get = [&](double x) { if (v.loop) { x = std::fmod(x, double(N)); if (x < 0) x += N; } else if (x < 0) return 0.f; const int i = int(x); if (i >= N) return 0.f; const float f = float(x - i); const float p = s[size_t(i)], q = i + 1 < N ? s[size_t(i + 1)] : v.loop ? s[0] : 0.f; return p + (q - p) * f; };
		for (int i = 0; i < frames; ++i) { const float L = get(v.at - ol), Q = get(v.at - orr); v.at += step; v.zl += k * (L - v.zl); v.zr += k * (Q - v.zr); v.l += sl; v.r += sr; out[i * 2] += v.zl * v.l; out[i * 2 + 1] += v.zr * v.r; send[size_t(i)] += (v.zl * v.l + v.zr * v.r) * .5f * v.send; }
		if (v.loop) v.at = std::fmod(v.at, double(N)); else if (v.at - std::max(ol, orr) >= N) v.used = false;
	};
	for (Voice& v : one) if (v.used) mix(v); for (Voice& v : lo) if (v.c) mix(v); active = n;
	const float fb = aether::mix(.70f, .90f, ear.size), dampK = aether::mix(.55f, .30f, ear.size); // Nachhall: sechs verschraenkte Verzoegerungen
	for (int i = 0; i < frames; ++i) {
		float t[6], sum = 0; for (size_t j = 0; j < 6; ++j) { t[j] = line[j][size_t(li[j])]; lz[j] += dampK * (t[j] - lz[j]); sum += lz[j]; } sum *= 2.f / 6.f; const float in = send[size_t(i)];
		for (size_t j = 0; j < 6; ++j) { line[j][size_t(li[j])] = in + (lz[j] - sum) * fb; if (++li[j] >= int(line[j].size())) li[j] = 0; }
		float l = out[i * 2] + (t[0] - t[2] + t[4]) * .5f, r = out[i * 2 + 1] + (t[1] - t[3] + t[5]) * .5f; const float pk = std::max(std::fabs(l), std::fabs(r)) * limit; if (pk > .92f) limit *= .92f / pk; else limit = std::min(1.f, limit + .35f / float(rate)); out[i * 2] = clampf(l * limit, -1, 1); out[i * 2 + 1] = clampf(r * limit, -1, 1);
	}
}

} // namespace aether
