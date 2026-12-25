// Werkbank der Klangsynthese: Bausteine und Verzeichnis. Nur fuer die Rezeptdateien im Kern.
#pragma once
#include "Aether/Synth.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>

namespace aether::syn {

inline constexpr float R = float(kClipRate);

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
	// ---- Bausteine fuer grosse Wesen: Kehle, Tiefbass, Schwung, Geroell, Halle
	using Fn = float (*)(float);
	void drive(float k) { float pk = 1e-6f; for (float v : s) pk = std::max(pk, std::fabs(v)); for (float& v : s) v = std::tanh(v / pk * k); }
	// Fallender Tiefton. Die Saettigung legt Obertoene darueber, damit er auch auf kleinen Lautsprechern traegt.
	void sub(float t, float f0, float f1, float len_, float a, float atk = .004f, float grit = 1.8f) { const int i0 = int(t * R), n = int(len_ * R); float ph = 0; for (int i = 0; i < n; ++i) { const float x = float(i) / float(n), sec = float(i) / R; ph += kTau * (f1 + (f0 - f1) * std::exp(-x * 6)) / R; put(i0 + i, a * std::tanh(grit * std::sin(ph)) * std::min(1.f, sec / atk) * std::pow(1 - x, 1.8f)); } }
	// Schwerer Schwung: Luft rauscht am hellsten, wenn er am schnellsten ist (peak 0..1)
	void swing(float t, float len_, float a, float f0, float f1, float peak, float q, float sharp = 2.4f) { const int i0 = int(t * R), n = int(len_ * R); float lo = 0, bp = 0, l2 = 0, b2 = 0, w = 0; for (int i = 0; i < n; ++i) { const float x = float(i) / float(n), u = x < peak ? x / peak : (1 - x) / (1 - peak), e = std::pow(smooth(0, 1, u), sharp), f = f0 * std::pow(f1 / f0, e); const float g = 2 * std::sin(kPi * std::min(f, R * .15f) / R), g2 = 2 * std::sin(kPi * std::min(f * 2.7f, R * .15f) / R); w = white(); const float qa = std::min(q, 1.6f / g - .5f * g), qb = std::min(q * 1.6f, 1.6f / g2 - .5f * g2); /* sonst laeuft das Filter ueber */ const float hp = w - lo - qa * bp; bp += g * hp; lo += g * bp; const float h2 = w - l2 - qb * b2; b2 += g2 * h2; l2 += g2 * b2; put(i0 + i, a * e * (bp + .45f * b2 * e)); } }
	// Steine: dumpfe Brocken und Kies, dichter am Anfang
	void rubble(float t, float len_, int n, float a, float big = 1) { for (int i = 0; i < n; ++i) { const float x = std::pow(r.f(), 1.7f), at = t + len_ * x, k = 1.7f * a * (1 - .8f * x) * r.range(.35f, 1.f), f = r.range(170, 720) / big; mode(at, f, k * .8f, r.range(.018f, .05f) * big, .5f); mode(at, f * 2.3f, k * .35f, .014f * big, .2f); puff(at, r.range(.03f, .08f) * big, 1.8f * k, r.range(1800, 5200) / big, 700, .6f, .0008f); } }
	// Riss: viele kurze Brueche dicht hintereinander
	void crack(float t, float len_, int n, float a) { for (int i = 0; i < n; ++i) { const float x = std::pow(r.f(), 2.2f); puff(t + len_ * x, r.range(.006f, .024f), 3.4f * a * (1 - .7f * x) * r.range(.4f, 1.f), r.range(2600, 6800), r.range(700, 1800), .45f, .0003f); } }
	// Kehle eines Riesen: Stimmlippen mit unruhigen Schwingungen und halbem Takt, Atem im selben Takt, wandernde Resonanzen. f: Hz, amp und open 0..1 ueber die Dauer (x 0..1).
	void throat(float t, float len_, Fn f, Fn amp, Fn open, float rough, float breath, float a, float size = 1) {
		static const float shut[4] = {250, 640, 1750, 2700}, wide[4] = {690, 1180, 2350, 3300}, gain[4] = {1.f, .85f, .42f, .20f}, wid[4] = {.24f, .18f, .16f, .16f}; const int i0 = int(t * R), n = int(len_ * R); float lo[4] = {}, bp[4] = {}, ph[3] = {}, jit[3] = {1, 1, 1}, am[3] = {1, 1, 1}, sway = 0, z = 0; int cyc[3] = {};
		static const float mult[3] = {1, .5f, 1.498f}, lv[3] = {1, .8f, .35f};
		for (int i = 0; i < n; ++i) { const float x = float(i) / float(n), e = amp(x), o = open(x), hz = f(x); sway += .0006f * (white() - sway); float src = 0, gate = 0;
			for (int v = 0; v < 3; ++v) { ph[v] += hz * mult[v] * jit[v] * (1 + sway * 3 * rough) / R; if (ph[v] >= 1) { ph[v] -= 1; ++cyc[v]; jit[v] = 1 + .07f * rough * white(); am[v] = (1 - .45f * rough * (cyc[v] % 2 ? 1.f : 0.f)) * (1 - .4f * rough * r.f()); } const float p = ph[v], g = std::exp(-p * 7) - .1427f; src += lv[v] * am[v] * g; if (v == 0) gate = .25f + .75f * std::exp(-p * 3.5f); }
			const float air = white(); z += .35f * (air - z); src = src * (1 - .35f * breath) + z * breath * gate; float y = 0; for (int q = 0; q < 4; ++q) { const float fc = mix(shut[q], wide[q], o) / size, g = 2 * std::sin(kPi * std::min(fc, R * .15f) / R), hp = src - lo[q] - wid[q] * bp[q]; bp[q] += g * hp; lo[q] += g * bp[q]; y += gain[q] * bp[q]; }
			put(i0 + i, a * e * std::tanh(1.7f * y + .5f * src)); } }
	// Halle: acht verschraenkte Verzoegerungen, hohe Anteile klingen zuerst aus. wet: Anteil, rt: Nachhall in s
	void hall(float wet, float rt, float bright = .5f) {
		static const float d[8] = {.0431f, .0533f, .0617f, .0709f, .0797f, .0887f, .0971f, .1093f}; const size_t n0 = s.size(), n = std::min(size_t(12.5f * R), n0 + size_t(rt * .8f * R)); std::vector<float> line[8]; float z[8] = {}, g[8]; size_t p[8] = {}; for (int i = 0; i < 8; ++i) { line[i].assign(size_t(d[i] * R), 0.f); g[i] = std::pow(10.f, -3 * d[i] / rt); }
		const std::vector<float> dry = s; s.resize(n, 0.f); const size_t pre = size_t(.022f * R); for (size_t i = 0; i < n; ++i) { const float in = i >= pre && i - pre < n0 ? dry[i - pre] : 0.f; float o[8], sum = 0; for (int k = 0; k < 8; ++k) { z[k] += bright * (line[k][p[k]] - z[k]); o[k] = z[k] * g[k]; sum += o[k]; } sum *= .25f; for (int k = 0; k < 8; ++k) { line[k][p[k]] = in * (k % 2 ? -1.f : 1.f) + o[k] - sum; if (++p[k] >= line[k].size()) p[k] = 0; } s[i] += wet * (o[0] - o[1] + o[2] - o[3] + o[4] - o[5] + o[6] - o[7]) * .5f; } }
	// Saegezahn-Gruppe durch einen Tiefpass, der sich mit der Lautstaerke oeffnet (Blech, Streicher)
	void saws(float t, float len_, float f, int voices, float spread, Fn amp, float cut0, float cut1, float a, float k = 1.4f) { const int i0 = int(t * R), n = int(len_ * R); std::vector<float> ph(static_cast<size_t>(voices)); for (float& p : ph) p = r.f(); float l1 = 0, l2 = 0; for (int i = 0; i < n; ++i) { const float x = float(i) / float(n), e = amp(x); float y = 0; for (int v = 0; v < voices; ++v) { float& p = ph[size_t(v)]; p += f * (1 + spread * (float(v) / float(std::max(1, voices - 1)) - .5f)) / R; p -= std::floor(p); y += 2 * p - 1; } y /= std::sqrt(float(voices)); const float c = 1 - std::exp(-kTau * mix(cut0, cut1, e) / R); l1 += c * (y - l1); l2 += c * (l1 - l2); put(i0 + i, a * e * std::tanh(k * l2)); } }
};

inline float wob(float u, int n, float ph) { return std::sin(kTau * (u * float(n) + ph)); } // n ganze Schwingungen je Schleife
inline constexpr auto one = [](float) { return 1.f; };

// ------------------------------------------------------------------ Werkbank: schnelle Bausteine fuer Stimmen, Waffen, Instrumente
// Filter zweiter Ordnung, bei jeder Frequenz stabil; band() hat am Gipfel Verstaerkung 1
struct Svf {
	float a1 = 0, a2 = 0, a3 = 0, k = 1, x = 0, y = 0, bp = 0, lp = 0;
	void set(float f, float q) { const float g = std::tan(kPi * clampf(f, 12.f, R * .45f) / R); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
	void run(float in) { const float v = in - y; bp = a1 * x + a2 * v; lp = y + a2 * x + a3 * v; x = 2 * bp - x; y = 2 * lp - y; }
	float band(float in) { run(in); return bp * k; } float low(float in) { run(in); return lp; } float high(float in) { run(in); return in - k * bp - lp; }
};
// Eigenschwingungen eines Stoffs: Verhaeltnis, Staerke, Dauer
struct Modes { int n; float k[10], g[10], d[10]; };
inline constexpr Modes kStoneM{7, {1, 1.41f, 1.83f, 2.27f, 2.93f, 3.61f, 4.77f}, {1, .8f, .7f, .5f, .4f, .3f, .2f}, {1, .8f, .62f, .5f, .4f, .3f, .2f}},
	kWoodM{5, {1, 2.57f, 4.64f, 6.98f, 9.6f}, {1, .5f, .28f, .14f, .07f}, {1, .5f, .3f, .2f, .13f}},
	kBarM{6, {1, 2.756f, 5.404f, 8.933f, 13.34f, 18.6f}, {1, .62f, .42f, .27f, .16f, .1f}, {1, .62f, .42f, .3f, .2f, .15f}},
	kPlateM{10, {1, 1.52f, 2.03f, 2.43f, 3.16f, 3.73f, 4.25f, 5.02f, 6.13f, 7.31f}, {1, .85f, .8f, .7f, .62f, .52f, .42f, .34f, .26f, .2f}, {1, .9f, .74f, .66f, .52f, .45f, .38f, .3f, .24f, .18f}},
	kAnvilM{7, {1, 1.47f, 2.09f, 2.56f, 3.39f, 4.08f, 5.6f}, {1, .8f, .9f, .6f, .5f, .4f, .25f}, {1, .8f, .7f, .55f, .42f, .33f, .22f}},
	kBellM{10, {.5f, 1, 1.189f, 1.498f, 2.f, 2.514f, 2.662f, 3.011f, 4.166f, 5.433f}, {.5f, .8f, .6f, .26f, .75f, .24f, .22f, .24f, .16f, .09f}, {1.5f, 1, .62f, .45f, .5f, .26f, .22f, .2f, .13f, .09f}},
	kGlassM{6, {1, 2.32f, 4.25f, 6.63f, 9.38f, 12.2f}, {1, .5f, .3f, .2f, .12f, .07f}, {1, .6f, .42f, .3f, .2f, .14f}},
	kShellM{5, {1, 1.73f, 2.41f, 3.92f, 5.6f}, {1, .8f, .5f, .35f, .2f}, {1, .75f, .5f, .35f, .25f}},
	kDrumM{9, {1, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f, 4.06f}, {1, .62f, .42f, .32f, .3f, .22f, .16f, .12f, .08f}, {1, .5f, .4f, .32f, .28f, .24f, .2f, .17f, .13f}};
// Mundstellung: Formanten in Hz und ihre Staerke
struct Vow { float f[5], g[5]; };
inline constexpr Vow kA{{730, 1090, 2440, 3400, 4300}, {1, .62f, .28f, .17f, .08f}}, kE{{530, 1840, 2480, 3500, 4400}, {1, .42f, .3f, .15f, .08f}}, kI{{290, 2250, 3000, 3700, 4500}, {1, .26f, .22f, .13f, .07f}},
	kO{{500, 860, 2410, 3250, 4200}, {1, .5f, .11f, .07f, .04f}}, kU{{310, 760, 2240, 3200, 4100}, {1, .28f, .06f, .04f, .02f}}, kOe{{480, 1380, 2300, 3300, 4200}, {1, .42f, .2f, .1f, .05f}}, kM{{230, 980, 2180, 2900, 3900}, {1, .14f, .06f, .04f, .02f}};
struct Say { float size = 1 /* 1 Mensch, 2 doppelt so langer Rachen */, rough = .2f, breath = .2f, growl = 0 /* Knurren: Tiefe */, growlHz = 27, half = 0 /* halber Takt */, vib = 0, vibHz = 5.2f, bright = .5f, whisper = 0; int n = 1; float spread = .012f, a = 1; };

inline float hump(float x, float peak, float sharp = 2.f) { const float u = x < peak ? x / peak : (1 - x) / (1 - peak); return std::pow(smooth(0, 1, u), sharp); } // 0 .. 1 bei peak .. 0
inline float fall(float x, float atk, float pw = 2.f) { return std::min(1.f, x / atk) * std::pow(std::max(0.f, 1 - x), pw); }
inline float half(float n) { return std::pow(2.f, n / 12.f); }

struct Bench : B {
	using B::B;
	float n() { return float(int32_t(r.next())) * 4.6566e-10f; }              // weisses Rauschen -1..1
	int at(float t) const { return int(t * R); } float end() const { return float(s.size()) / R; }
	// Schreibt n Abtastungen ab t; g(i) liefert sie. Schleifen laufen ringfoermig.
	template <class G> void lay(float t, int cnt, G&& g) {
		const int i0 = int(std::floor(t * R)); if (loop) { const int N = int(s.size()); int j = ((i0 % N) + N) % N; for (int i = 0; i < cnt; ++i) { s[size_t(j)] += g(i); if (++j == N) j = 0; } return; }
		int i = 0; for (; i < cnt && i0 + i < 0; ++i) (void)g(i); const int e = std::min(cnt, int(R * 14) - i0); if (e <= i) return; if (size_t(i0 + e) > s.size()) s.resize(size_t(i0 + e), 0.f); float* o = s.data(); for (; i < e; ++i) o[i0 + i] += g(i);
	}
	// Ausklingender Ton als drehender Zeiger, rund zehnmal schneller als mode(). drop: Tonhoehenabfall im Anschlag, dt seine Dauer
	void ring(float t, float f, float a, float tau, float atk = .0012f, float drop = 0, float dt = .02f) {
		if (f > R * .42f || std::fabs(a) < 1e-6f) return; const int cnt = int(std::min(9.f, tau * 6.6f) * R), na = std::max(1, int(atk * R)); const float d = std::exp(-1 / (tau * R)); float x = 0, y = 1, c = 0, q = 0; auto tune = [&](float hz) { const float w = kTau * std::min(hz, R * .45f) / R; c = std::cos(w) * d; q = std::sin(w) * d; }; tune(f * (1 + drop));
		const int nd = drop != 0 ? int(dt * 7 * R) : 0; lay(t, cnt, [&](int i) { if (i < nd && (i & 31) == 0) tune(f * (1 + drop * std::exp(-float(i) / (dt * R)))); const float X = x * c + y * q; y = y * c - x * q; x = X; return i < na ? a * x * float(i) / float(na) : a * x; });
	}
	// Anschlag auf einen Stoff. hard 0 weich .. 1 hart: mehr oder weniger hohe Schwingungen; loose streut die Tonhoehen
	void strike(float t, const Modes& m, float f, float a, float tau, float hard = 1, float loose = 0, float drop = 0) { for (int i = 0; i < m.n; ++i) { const float g = a * m.g[i] * std::exp((hard - 1) * float(i) * .75f); if (g > a * .004f) ring(t, f * m.k[i] * (1 + loose * r.range(-1, 1)), g, tau * m.d[i], .0008f, i < 2 ? drop : 0.f); } }
	// Rauschen durch ein bewegtes Bandfilter. amp und hz ueber die Dauer 0..1; a ist ungefaehr die Spitze, gleich laut bei jeder Tonhoehe
	template <class E, class F> void air(float t, float len_, float a, float q, E amp, F hz) {
		const int cnt = int(len_ * R); if (cnt < 8) return; Svf v; float e = amp(0.f), de = 0, nrm = 1; const float inv = 1 / float(cnt);
		lay(t, cnt, [&](int i) { if ((i & 31) == 0) { const float x = float(i) * inv, f = hz(x); v.set(f, q); nrm = a * std::min(9.f, .33f / std::sqrt(1.05f * clampf(f, 30.f, 16000.f) / (q * R))); de = (amp(std::min(1.f, x + 32 * inv)) - e) / 32; } e += de; return nrm * e * v.band(n()); });
	}
	void hiss(float t, float len_, float a, float f0, float f1, float q = .7f, float atk = .01f, float pw = 2.f) { air(t, len_, a, q, [=](float x) { return fall(x, atk, pw); }, [=](float x) { return f0 * std::pow(f1 / f0, x); }); }
	// Kurzer Schlag aus Rauschen: das, was ein Treffer in den ersten Millisekunden ist
	void tick(float t, float f, float a, float len_ = .008f, float q = .8f) { hiss(t, len_, a, f, f * .7f, q, .02f, 2.6f); }
	// Streut n Ereignisse ueber len; bend > 1 haeuft sie am Anfang, < 1 am Ende. g(Zeit, Anteil 0..1, Zufall 0..1)
	template <class G> void scatter(float t, float len_, int cnt, float bend, G&& g) { for (int i = 0; i < cnt; ++i) { const float x = std::pow(r.f(), bend); g(t + len_ * x, x, r.f()); } }
	// Tiefer Stoss mit Saettigung, damit er auch auf kleinen Lautsprechern traegt
	void thud(float t, float f, float a, float len_, float drop = 1.6f, float grit = 1.7f) { sub(t, f * (1 + drop), f, len_, a, .002f, grit); }

	// ---- Stoffe
	void stone(float t, float f, float a, float tau, float hard = .7f) { strike(t, kStoneM, f, a * .7f, tau, hard, .04f, .12f); tick(t, f * 9, a * .55f * hard, .012f); }
	void timber(float t, float f, float a, float tau, float hard = .7f) { strike(t, kWoodM, f, a, tau, hard, .02f, .06f); tick(t, f * 6, a * .4f * hard, .010f); }
	void clank(float t, float f, float a, float tau, float hard = .8f) { strike(t, kPlateM, f, a * .42f, tau, hard, .02f); strike(t + .0004f, kPlateM, f * 1.0065f, a * .3f, tau * .85f, hard, .02f); tick(t, 5200, a * .4f * hard, .006f); }
	void blade(float t, float f, float a, float tau, float hard = 1) { strike(t, kBarM, f, a * .6f, tau, hard, .004f); strike(t, kBarM, f * 1.0042f, a * .45f, tau * .9f, hard, .004f); }
	void glassy(float t, float f, float a, float tau, float hard = 1) { strike(t, kGlassM, f, a * .7f, tau, hard, .01f); ring(t, f * 1.006f, a * .3f, tau * .9f); }
	void chime(float t, float f, float a, float tau) { strike(t, kBellM, f, a * .6f, tau, 1, 0); strike(t, kBellM, f * 1.0019f, a * .3f, tau * .9f, 1, 0); }
	// Scherben: ein Riss und viele kleine helle Stuecke, die springen und liegen bleiben
	void shatter(float t, float len_, int cnt, float a, float f0, float f1, float tau = .05f) { crack(t, .05f, 7, a * .45f); scatter(t, len_, cnt, 2.1f, [&](float q, float x, float u) { const float f = f0 * std::pow(f1 / f0, r.f()), g = a * (1 - .75f * x) * (.2f + .8f * u * u); ring(q, f, g * .5f, tau * r.range(.5f, 1.8f), .0004f); ring(q, f * 2.32f, g * .22f, tau * r.range(.3f, .8f), .0004f); if (u > .5f) tick(q, 7000, g * .35f, .003f); }); }
	// Brocken und Kies
	void debris(float t, float len_, int cnt, float a, float big, float bend = 1.8f) { scatter(t, len_, cnt, bend, [&](float q, float x, float u) { const float k = a * (1 - .7f * x) * (.25f + .75f * u), f = r.range(190, 760) / big; strike(q, kStoneM, f, k * .5f, r.range(.012f, .034f) * big, .6f, .08f, .3f); hiss(q, r.range(.02f, .06f) * big, k * .55f, r.range(2200, 5200) / big, 800 / big, .7f, .02f, 2.4f); }); }
	void splinters(float t, float len_, int cnt, float a, float f) { scatter(t, len_, cnt, 1.9f, [&](float q, float x, float u) { const float k = a * (1 - .7f * x) * (.3f + .7f * u); strike(q, kWoodM, f * r.range(.6f, 2.6f), k * .7f, r.range(.012f, .05f), .8f, .05f); tick(q, r.range(2000, 5200), k * .5f, r.range(.004f, .012f)); }); }
	void links(float t, float len_, int cnt, float a, float f = 2600, float bend = 1) { scatter(t, len_, cnt, bend, [&](float q, float, float u) { const float k = a * (.3f + .7f * u); for (int i = 0; i < 2; ++i) strike(q + r.range(0, .012f), kPlateM, f * r.range(.7f, 1.7f), k * .22f, r.range(.012f, .05f), .9f, .06f); tick(q, 6500, k * .25f, .003f); }); }
	void coins(float t, float len_, int cnt, float a, float f, float bend = 1.4f) { scatter(t, len_, cnt, bend, [&](float q, float, float u) { const float F = f * r.range(.85f, 1.5f), k = a * (.3f + .7f * u); ring(q, F, k * .4f, .05f, .0004f); ring(q, F * 1.53f, k * .35f, .035f, .0004f); ring(q, F * 2.4f, k * .25f, .02f, .0003f); }); }
	void drips(float t, float len_, int cnt, float a, float f0, float f1, float tau = .02f) { scatter(t, len_, cnt, 1, [&](float q, float, float u) { drop(q, f0 * std::pow(f1 / f0, r.f()), a * (.25f + .75f * u * u), tau * r.range(.6f, 1.5f), r.range(.3f, .9f)); }); }
	// Blasen aus der Tiefe: Ton steigt, danach ein Platzen
	void bubble(float t, float f, float a, float tau, float pop = .5f) { const int cnt = int(tau * 5 * R); float ph = 0; lay(t, cnt, [&](int i) { const float x = float(i) / (tau * R); ph += kTau * f * (1 + .9f * x / 5) / R; return a * std::sin(ph) * std::exp(-x) * std::min(1.f, x * 9); }); if (pop > 0) tick(t + tau * 1.1f, f * 5, a * pop, .010f); }
	// Haftreibung: kurze Rucke, die den Stoff anregen. Knarrende Balken, Taue, Ranken, Tueren
	template <class E> void creak(float t, float len_, const Modes& m, float f, float a, float rate0, float rate1, E amp, float tau = .014f, float jitter = .35f) { float x = 0; while (x < 1) { const float e = amp(x); if (e > .01f) { strike(t + x * len_, m, f * (1 + .05f * r.range(-1, 1)), a * e * r.range(.5f, 1.f), tau, .8f, .03f); tick(t + x * len_, f * 7, a * e * .22f, .004f); } x += (1 + jitter * r.range(-1, 1)) / (len_ * rate0 * std::pow(rate1 / rate0, x)); } }
	// Mahlen: Reibung mit Koernung, im Takt der Drehung (turn: Umdrehungen je Sekunde)
	template <class E> void grind(float t, float len_, float f, float a, E amp, float grit = .5f, float turn = 0) {
		const int cnt = int(len_ * R); if (cnt < 8) return; Svf v[4]; static constexpr float k[4] = {1, 2.13f, 4.3f, 8.7f}, g[4] = {1, .8f, .5f, .3f}; for (int i = 0; i < 4; ++i) v[i].set(f * k[i], i == 0 ? 1.6f : 2.8f); float e = 0, z = 0, hit = 0; const float inv = 1 / float(cnt), pr = 260 * grit / R;
		lay(t, cnt, [&](int i) { if ((i & 63) == 0) e = amp(float(i) * inv) * (turn > 0 ? .62f + .38f * std::sin(kTau * turn * float(i) / R) : 1.f); const float w = n(); if (r.f() < pr) hit = 1.6f * r.f(); hit *= .992f; z += .004f * (w - z); const float in = w * (.28f + hit) * (1 + 14 * std::fabs(z)); float y = 0; for (int q = 0; q < 4; ++q) y += g[q] * v[q].band(in); return a * e * y * .9f; });
	}
	// Feuer: dumpfes Flackern und Knacken
	template <class E> void blaze(float t, float len_, float a, E amp, float crackle = 1, float body = 170) { Svf lo, md; lo.set(body, .7f); md.set(body * 5, .6f); const int cnt = int(len_ * R); float e = 0, fl = 0, ft = .5f; const float inv = 1 / float(std::max(1, cnt)); lay(t, cnt, [&](int i) { if ((i & 63) == 0) { if ((i & 1023) == 0) ft = r.f(); fl += .035f * (ft - fl); e = amp(float(i) * inv) * (.35f + 1.3f * fl); } const float w = n(); return a * e * (2.3f * lo.band(w) + .55f * md.band(w)); }); const int m = int(len_ * 26 * crackle); for (int i = 0; i < m; ++i) { const float x = r.f(), u = r.f(), k = a * amp(x) * u * u; if (k > .01f) { tick(t + x * len_, r.range(1200, 5200), k * 1.1f, r.range(.002f, .009f)); if (u > .7f) ring(t + x * len_, r.range(700, 2200), k * .3f, .006f); } } }
	// Papier und Tuch: unregelmaessiges Knittern
	template <class E> void crinkle(float t, float len_, float a, E amp, float f = 3600, float rate = 70) { const int m = int(len_ * rate); for (int i = 0; i < m; ++i) { const float x = r.f(), u = r.f(), k = a * amp(x) * u * u; if (k > .008f) hiss(t + x * len_, r.range(.004f, .024f), k, f * r.range(.6f, 1.7f), f * r.range(.5f, 1.2f), 1.1f, .1f, 1.6f); } }
	template <class E> void rustle(float t, float len_, float a, E amp, float f = 4200, float q = .8f, float speed = 14) { float g = .5f, to = .5f; air(t, len_, a, q, [&](float x) { if (r.f() < speed * 32 / R * 4) to = r.f(); g += .3f * (to - g); return amp(x) * (.25f + 1.1f * g * g); }, [&](float) { return f * (.8f + .5f * g); }); }
	// Reissen: dichte kleine Brueche, Rate und Helligkeit steigen
	void tear(float t, float len_, float a, float rate0, float rate1, float f0, float f1) { float x = 0; while (x < 1) { hiss(t + x * len_, r.range(.002f, .006f), a * r.range(.35f, 1.f) * std::min(1.f, 12 * x) * (1 - .3f * x), f0 * std::pow(f1 / f0, x) * r.range(.8f, 1.3f), f0 * std::pow(f1 / f0, x) * .7f, .8f, .08f, 1.4f); x += r.range(.5f, 1.5f) / (len_ * rate0 * std::pow(rate1 / rate0, x)); } }
	// Fluegelschlag: Luft wird gedrueckt, dazu Haut oder Federn
	void flap(float t, float len_, float a, float f, float feather = .3f) { air(t, len_, a, .8f, [](float x) { return hump(x, .38f, 1.6f); }, [=](float x) { return f * (.6f + 1.1f * hump(x, .4f)); }); sub(t + len_ * .12f, f * .55f, f * .3f, len_ * .8f, a * .5f, .03f, 1.2f); if (feather > 0) air(t + len_ * .1f, len_ * .8f, a * feather, .7f, [](float x) { return hump(x, .3f, 2.4f); }, [](float x) { return 2600 - 1300 * x; }); }
	// Schwung: Luft rauscht am hellsten, wenn die Waffe am schnellsten ist
	void whoosh(float t, float len_, float a, float f0, float f1, float peak = .55f, float q = 1.2f, float sharp = 2.2f) { air(t, len_, a, q, [=](float x) { return hump(x, peak, sharp); }, [=](float x) { return f0 * std::pow(f1 / f0, hump(x, peak, 1.f)); }); air(t, len_, a * .4f, q * .7f, [=](float x) { return hump(x, peak, sharp * 1.7f); }, [=](float x) { return 2.6f * f0 * std::pow(f1 / f0, hump(x, peak, 1.f)); }); }
	// Atem oder Sog: steigt bis zum Ende und reisst ab
	void suck(float t, float len_, float a, float f0, float f1, float q = 1, float pw = 2) { air(t, len_, a, q, [=](float x) { return std::pow(x, pw) * smooth(1.f, .97f, x); }, [=](float x) { return f0 * std::pow(f1 / f0, x); }); }

	// Kehle: Stimmlippen mit offener und geschlossener Zeit, Atem im selben Takt, fuenf Formanten auf dem Weg durch path. hz und amp ueber 0..1
	template <class P, class A> void say(float t, float len_, const Say& q, P hz, A amp, std::initializer_list<Vow> path) { say(t, len_, q, hz, amp, path.begin(), int(path.size())); }
	template <class P, class A> void say(float t, float len_, const Say& q, P hz, A amp, const Vow* pv, int np) {
		const int cnt = int(len_ * R); if (cnt < 16) return; struct Cord { float p = 0, jit = 1, am = 1, det = 1; int cyc = 0; }; Cord c[6]; const int nv = std::clamp(q.n, 1, 6); for (int i = 0; i < nv; ++i) { c[i].p = i ? r.f() : 0.f; c[i].det = nv > 1 ? 1 + q.spread * (2 * float(i) / float(nv - 1) - 1) : 1.f; }
		Svf F[5]; float gain[5] = {}, f0 = hz(0.f), e = 0, de = 0, sway = 0, air_ = 0, lp = 0, gp = 0, gn = 0, vp = r.f(), oq = .6f, tilt = .5f; const float inv = 1 / float(cnt), scale = 1 / std::sqrt(float(nv)); static constexpr float sign[5] = {1, -1, 1, -1, 1};
		lay(t, cnt, [&](int i) {
			if ((i & 31) == 0) { const float x = float(i) * inv, w = clampf(x, 0, 1) * float(np - 1); const int a = std::min(np - 1, int(w)), b = std::min(np - 1, a + 1); const float u = smooth(0, 1, w - float(a)); if ((i & 63) == 0) for (int j = 0; j < 5; ++j) { const float f = mix(pv[a].f[j], pv[b].f[j], u) / q.size, bw = (55 + .065f * f * q.size) * (1 + .9f * q.rough) / std::sqrt(q.size); F[j].set(f, clampf(f / bw, 1.6f, 16.f)); gain[j] = mix(pv[a].g[j], pv[b].g[j], u) * sign[j]; }
				const float e1 = amp(std::min(1.f, x + 32 * inv)); de = (e1 - e) / 32; vp += q.vibHz * 32 / R; sway += .02f * (n() - sway); f0 = hz(x) * (1 + q.vib * std::sin(kTau * vp) + .35f * q.rough * sway); gn += .1f * (n() - gn); gp += q.growlHz * (1 + .6f * gn) * 32 / R; oq = .66f - .2f * e1; tilt = 1 - std::exp(-kTau * (500 + 5200 * q.bright * (.25f + .75f * e1)) / R); }
			e += de; float src = 0, gate = 0; for (int v = 0; v < nv; ++v) { Cord& k = c[v]; k.p += f0 * k.det * k.jit / R; if (k.p >= 1) { k.p -= 1; ++k.cyc; k.jit = 1 + .05f * q.rough * n(); k.am = (1 - .5f * q.rough * r.f()) * ((k.cyc & 1) ? 1 - q.half : 1.f); } if (k.p < oq) { const float u = k.p / oq; src += k.am * (2 * u - 3 * u * u); gate += u * (1 - u) * 4; } }
			src *= scale; lp += tilt * (src - lp); const float w = n(); air_ += .5f * (w - air_); const float gr = q.growl > 0 ? 1 - q.growl * (.5f + .5f * std::sin(kTau * gp)) : 1.f; const float in = lp * (1 - q.whisper) * gr * 1.5f + air_ * (q.whisper * .8f + q.breath * (.18f + .55f * gate * scale) * (1 - q.whisper)); float y = 0; for (int j = 0; j < 5; ++j) y += gain[j] * F[j].band(in);
			return q.a * e * std::tanh(1.5f * y + .22f * lp * (1 - q.whisper) * gr); });
	}

	// Mund ueber dem, was schon da ist: Muehlsteine, Balken, Wind reden mit Vokalen
	void mouth(const Vow* pv, int np, float size, float wet, float t = 0, float len_ = 0) {
		const int i0 = at(t), cnt = len_ > 0 ? std::min(int(len_ * R), int(s.size()) - i0) : int(s.size()) - i0; if (cnt < 16) return; Svf F[5]; float g[5] = {}; const float inv = 1 / float(cnt);
		for (int i = 0; i < cnt; ++i) { if ((i & 63) == 0) { const float w = float(i) * inv * float(np - 1); const int a = std::min(np - 1, int(w)), b2 = std::min(np - 1, a + 1); const float u = smooth(0, 1, w - float(a)); for (int j = 0; j < 5; ++j) { const float f = mix(pv[a].f[j], pv[b2].f[j], u) / size; F[j].set(f, 7); g[j] = mix(pv[a].g[j], pv[b2].g[j], u) * (j & 1 ? -1.f : 1.f); } } float& v = s[size_t(i0 + i)]; float y = 0; for (int j = 0; j < 5; ++j) y += g[j] * F[j].band(v); v = (1 - wet) * v + 2.6f * wet * y; }
	}
	// Grundton mit Obertoenen in einem Durchgang: Pfeifen, Saiten, Zungen, Glas. hz und amp ueber 0..1, g: Staerke je Teilton, open: leise Toene werden dunkler
	template <class H, class E> void series(float t, float len_, float a, H hz, E amp, std::initializer_list<float> g, float open = 0, float grit = 0) {
		const int cnt = int(len_ * R), m = std::min(16, int(g.size())); if (cnt < 8 || m < 1) return; const float inv = 1 / float(cnt); float w[16], k[16] = {}, x = 0, y = 1, c = 1, q = 0, e = amp(0.f), de = 0, lz = 0; std::copy_n(g.begin(), m, w); int top_ = m;
		lay(t, cnt, [&](int i) {
			if ((i & 31) == 0) { const float u = float(i) * inv; if (grit > 0) lz += .12f * (n() - lz); const float f = hz(u) * (1 + grit * lz), p = kTau * std::min(f, R * .45f) / R; c = std::cos(p); q = std::sin(p); const float e1 = amp(std::min(1.f, u + 32 * inv)); de = (e1 - e) / 32; const float o = open > 0 ? std::pow(clampf(e1, .02f, 1), open) : 1.f; float d = 1; top_ = 1; for (int j = 0; j < m; ++j) { k[j] = f * float(j + 1) < R * .45f ? w[j] * d : 0.f; if (k[j] != 0) top_ = j + 1; d *= o; } const float fix = 1.5f - .5f * (x * x + y * y); x *= fix; y *= fix; }
			const float X = x * c + y * q; y = y * c - x * q; x = X; e += de; float s0 = 0, s1 = x, o = k[0] * x; for (int j = 1; j < top_; ++j) { const float s2 = 2 * y * s1 - s0; s0 = s1; s1 = s2; o += k[j] * s2; } return a * e * o; });
	}
	template <class H, class E> void tone(float t, float len_, float a, H hz, E amp) { series(t, len_, a, hz, amp, {1.f}); }
	// Strom: Pulse in unruhigem Takt durch ein helles Band, darunter das Brummen
	template <class E> void zap(float t, float len_, float a, E amp, float rate = 110, float f = 3200) {
		Svf v, u; v.set(f, 1.1f); u.set(f * .36f, 1.4f); const int cnt = int(len_ * R); const float inv = 1 / float(std::max(1, cnt)); float nx = 0, pulse = 0, e = 0, on = 1;
		lay(t, cnt, [&](int i) { if ((i & 63) == 0) { e = amp(float(i) * inv); if (r.f() < .035f) on = r.f() < .35f ? .12f : 1.f; } if (float(i) >= nx) { nx = float(i) + R / (rate * r.range(.55f, 1.6f)); pulse = on * r.range(.5f, 1.3f) * (r.f() < .5f ? -1.f : 1.f); } pulse *= .985f; const float in = pulse * (1 + .8f * n()); return a * e * (1.6f * v.band(in) + 1.1f * u.band(in) + .18f * pulse); });
	}
	// Fell: Membran mit Anschlag, der Ton sackt im ersten Augenblick ab
	void skin(float t, float f, float a, float tau, float hard = .5f, float drop = .45f) { strike(t, kDrumM, f, a * .8f, tau, hard, .004f, drop); thud(t, f, a * .75f, tau * 1.6f, .8f, 1.5f); hiss(t, .035f, a * (.25f + .5f * hard), 900 + 2600 * hard, 300, .7f, .02f, 2.4f); }
	// Seeeis: hohe Anteile kommen zuerst an, der Ton stuerzt in einem Augenblick herunter
	void pew(float t, float f, float a, float tau = .07f, float fall_ = 9) { ring(t, f, a, tau, .0006f, fall_, .011f); ring(t + .003f, f * 1.51f, a * .4f, tau * .6f, .0006f, fall_, .009f); }

	// ---- Nachbearbeitung
	void flip() { std::reverse(s.begin(), s.end()); }
	void soften(float fc) { low(fc); }
	void gain(float k) { for (float& v : s) v *= k; }
	float top() const { float p = 1e-6f; for (float v : s) p = std::max(p, std::fabs(v)); return p; }
	void level(float p) { gain(p / top()); }                                  // setzt die bisherige Spitze, damit Schichten danach verlaesslich darueber liegen
	// Mischt eine zweite Werkbank ein (z. B. rueckwaerts oder verhallt)
	void add(const Bench& o, float t, float k) { const int cnt = int(o.s.size()); lay(t, cnt, [&](int i) { return k * o.s[size_t(i)]; }); }
	// Roehre oder Helm: kurze Rueckkopplung faerbt hohl
	void tube(float hz, float fb, float wet) { const size_t d = size_t(std::max(4.f, R / hz)); std::vector<float> z(d, 0.f); size_t p = 0; float lp = 0; const float dry = 1 - .4f * wet; s.resize(s.size() + (loop ? 0 : d * 10), 0.f); for (int pass = loop ? 0 : 1; pass < 2; ++pass) for (float& v : s) { lp += .45f * (z[p] - lp); const float y = v + fb * lp; z[p] = y; if (++p == d) p = 0; if (pass) v = dry * v + wet * y; } }
	void tremble(float hz, float depth, float ph = 0) { const float w = kTau * hz / R; for (size_t i = 0; i < s.size(); ++i) s[i] *= 1 - depth * (.5f + .5f * std::sin(w * float(i) + ph * kTau)); }
	void fadeIn(float sec) { const size_t m = std::min(s.size(), size_t(sec * R)); for (size_t i = 0; i < m; ++i) s[i] *= float(i) / float(m); }
	void cut(float sec, float out) { const size_t m = size_t(sec * R), f = size_t(out * R); if (m >= s.size()) return; s.resize(std::min(s.size(), m)); for (size_t i = 0; i < std::min(f, s.size()); ++i) s[s.size() - 1 - i] *= float(i) / float(f); }
};

// ------------------------------------------------------------------ Verzeichnis: jede Datei traegt ihre Klaenge ein
struct Sound { std::string id, group; int tier = 0, var = 1; float peak = .5f, ref = 4; bool loop = false; std::function<void(Bench&, int)> make; float loud = 0; }; // loud > 0: so laut wird die lauteste Stelle (gehoerrichtig gemessen), peak ist dann nur die Grenze der Spitzen
struct Def { const char* id; int var; float peak, ref; bool loop; void (*fn)(B&, int); };       // alte Tafel in Synth.cpp
struct Tone { const char* id; int var; float peak, ref; bool loop; void (*fn)(Bench&, int); };   // neue Tafeln
void enter(Sound s);                                                          // doppelte Kennung: der erste Eintrag gilt, der Test meldet es
template <size_t N> void enterAll(const Tone (&t)[N], const char* group, int tier) { for (const Tone& d : t) enter({d.id, group, tier, d.var, d.peak, d.ref, d.loop, d.fn}); }
void enterWardens(); void enterArms(); void enterTones(); void enterPlaces(); void enterDesk(); // VoiceBook.cpp, SynthArms.cpp, SynthTones.cpp, SynthPlaces.cpp, SynthDesk.cpp
int doubles();                                                                // Zahl der abgewiesenen doppelten Kennungen

} // namespace aether::syn
