#include "Aether/Lichterzug.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"

namespace aether {
static const Xf& platz() { static const Xf X = [] { for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == "hochlaub") return hamletPlan(h).at; return Xf{}; }(); return X; }
static float front(float t) { return -3.f + (kWelleHoch + 6.f) * std::pow(sat(t / kWelleZeit), 1.15f); }
static const char* const kOben[] = {"krone.ausguck", "laden.gast.vor", "bogner.warten.vor", "klang.noten.vor", "garten.schule.vor"};

void Lichterzug::tick(const Game& g, float dt) {
	const int soll = int(g.f.get("hochlaub.licht")); if (soll != stand) { stand = soll; t = 0; } else if (stand) t += dt; if (stand != 2 || !zug.empty()) return;
	const Nav& N = g.world.nav; const int ziel = N.find("hochlaub.mitte"); if (ziel < 0) return; for (const char* q : kOben) { const int von = N.find(std::string("hochlaub.") + q); std::vector<V3> P; if (von >= 0) for (int i : N.route(von, ziel)) P.push_back(N.n[size_t(i)].p); while (P.size() > 2 && distXY(P[P.size() - 2], platz().p) < 7.5f) P.pop_back(); if (P.size() > 2) P.pop_back(); /* die Mitte bleibt frei */ zug.push_back(std::move(P)); }
}
Lichterzug::Kopf Lichterzug::kopf() const { Kopf k; k.mitte = platz().p; if (stand == 1) { k.mitte.z -= 1e4f; k.rest = mix(1.f, kLichtRest, smooth(0, 1.4f, t)); } else if (stand == 2 && t < kWelleZeit) { k.mitte.z += front(t); k.rest = kLichtRest; } else k.mitte.z += 1e4f; return k; }
float Lichterzug::an(V3 p) const { // dieselbe Formel wie in Web/bild/stoffe.js
	const Kopf k = kopf(); if (k.rest >= 1) return 1; const float innen = 1 - smooth(kWelleWeit, kWelleWeit + 14, distXY(p, k.mitte)), d = p.z - k.mitte.z; return mix(1.f, mix(k.rest, 1.f, 1 - smooth(-2.5f, 1.5f, d)) + .9f * std::exp(-sqr((d + 1.5f) / 2.2f)), innen);
}
static float weit(const std::vector<V3>& P) { float L = 0; for (size_t i = 0; i + 1 < P.size(); ++i) L += dist(P[i], P[i + 1]); return L; }
static V3 auf(const std::vector<V3>& P, float s, float& yaw) { for (size_t i = 0; i + 1 < P.size(); ++i) { const float l = dist(P[i], P[i + 1]); if (s <= l || i + 2 == P.size()) { if (l > .01f) yaw = yawOf(P[i + 1] - P[i]); return mix(P[i], P[i + 1], sat(s / std::max(.01f, l))); } s -= l; } return P.empty() ? V3{} : P.back(); }
static Geo traeger(int art) { // von weitem gesehen: Umhang, Kapuze, Laterne am Stab
	static const uint32_t stoff[] = {0x7c9088, 0xa9b0a2, 0x6f8a58, 0x8f82ac}; Geo g; Kit k(g, {}, uint32_t(art) + 3u); k.collide = false; const Col c = hex(stoff[art]); const float h = art == 3 ? .78f : 1.f;
	k.lathe(Mat::Cloth, {}, {{.27f * h, .04f}, {.22f * h, .55f * h}, {.20f * h, 1.18f * h}, {.12f * h, 1.40f * h}, {.13f * h, 1.55f * h}, {.10f * h, 1.70f * h}, {0, 1.78f * h}}, 7, c); k.path(Mat::Bark, {{.20f, .16f, .5f * h}, {.26f, .17f, 1.5f * h}, {.40f, .16f, 1.72f * h}, {.52f, .15f, 1.62f * h}}, .016f, 4, hex(0x8d7c68)); k.lathe(Mat::Glow, {.52f, .15f, 1.30f * h}, {{0, 0}, {.10f, .07f}, {.08f, .20f}, {0, .30f}}, 6, (art % 2 ? hex(0xa8f0d8) : hex(0xffc070)) * 1.1f); return g;
}
void Lichterzug::bau(const Game& g, V3 eye, Geo& out) const {
	const Xf& X = platz(); if (stand != 2 || dist(eye, X.p) > 330.f) return; const float hoch = front(t), uhr = float(std::fmod(g.time, 628.318530718));
	// Tropfen steigen auf, sobald die Welle sie erreicht: in den Kronen, ueber den Bruecken und dem Kreis
	static const std::array<Geo, 2> tropfen = [] { std::array<Geo, 2> a; for (int i = 0; i < 2; ++i) { Kit k(a[size_t(i)], {}, 5); k.collide = false; k.lathe(Mat::Glow, {0, 0, -.16f}, {{0, 0}, {.11f, .08f}, {.08f, .20f}, {0, .34f}}, 6, (i ? hex(0xa8f0d8) : hex(0xffcf8a)) * 1.15f); } return a; }();
	for (int i = 0; i < 200; ++i) { Rng r(uint32_t(i) * 7919u + 11u); const bool krone = i % 5 != 0; const float a = r.range(0, kTau), R = krone ? 14.f + 26.f * std::sqrt(r.f()) : 30.f * std::sqrt(r.f()), z = krone ? mix(20.f, kWelleHoch - 4, std::pow(r.f(), .8f)) : r.range(7.f, 21.f), alt = t - kWelleZeit * std::pow(sat((z + 3) / (kWelleHoch + 6)), 1 / 1.15f) - 1.2f * r.f(); if (alt <= 0 || hoch < z) continue;
		const float p = r.range(0, kTau), s = smooth(0, 1.6f, alt) * r.range(.7f, 1.35f); V3 o = yawDir(a + .10f * std::sin(uhr * .07f + p)) * R + V3{0, 0, 1} * (z - 1.4f * (1 - smooth(0, 5, alt)) + .5f * std::sin(uhr * .4f + p)); o.x += .4f * std::sin(uhr * .31f + p * 2); const Xf W = X * Xf{o, qYaw(p)}; for (const Mat m : {Mat::Glow}) out[m].append(tropfen[size_t(i % 3 == 0)].m[size_t(m)], W, s); }
	// Traeger: die Kette steht schon auf den Treppen und geht los, wenn das Licht bei ihr ist. Wer unten ist, stellt sich um den Kreis
	static const std::array<Geo, 4> leute = [] { std::array<Geo, 4> a; for (int i = 0; i < 4; ++i) a[size_t(i)] = traeger(i); return a; }(); int unten = 0;
	for (size_t b = 0; b < zug.size(); ++b) { const std::vector<V3>& P = zug[b]; const float L = weit(P); if (P.size() < 2) continue; for (int i = 0; float(i) * 2.6f < L * .92f; ++i) { Rng r(uint32_t(b) * 911u + uint32_t(i) * 37u + 5u); const float s0 = float(i) * 2.6f + r.range(-.4f, .4f), s = std::max(0.f, s0) + 1.15f * std::max(0.f, t - kWelleZeit * .55f); float yaw = 0; V3 p = auf(P, std::min(s, L), yaw); if (p.z - X.p.z > hoch) continue; const int art = r.f() < .15f ? 3 : int(b + size_t(i)) % 3; const float gang = uhr * 5.2f + r.range(0, kTau);
			if (s >= L) { const int n = unten++; const float a = float(n) * 2.39996f, R = 7.6f + .95f * float(n / 26); const V3 q = X.at(yawDir(a) * R); const float k = smooth(0, 6, (s - L) / 1.15f); p = mix(p, {q.x, q.y, p.z}, k); yaw = k < .98f && len(flat(q - p)) > .3f ? yawOf(q - p) : yawOf(X.p - p); } else { p += V3{-std::sin(yaw), std::cos(yaw), 0} * r.range(-.22f, .22f); p.z += .03f * std::fabs(std::sin(gang)); }
			const Geo& G = leute[size_t(art)]; const Xf W{p, qYaw(yaw + .06f * std::sin(gang))}; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!G.m[m].empty()) out.m[m].append(G.m[m], W); } }
}
} // namespace aether
