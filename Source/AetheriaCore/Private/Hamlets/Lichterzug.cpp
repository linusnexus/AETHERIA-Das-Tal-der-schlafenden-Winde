#include "Aether/Lichterzug.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"

namespace aether {
static const Xf& platz() { static const Xf X = [] { for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == "hochlaub") return hamletPlan(h).at; return Xf{}; }(); return X; }
static constexpr V3 kHoch{0, 0, 1};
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
static Geo traeger(int art) { // von weitem gesehen: Umhang mit Falten, Kapuze, Gesicht, ein Arm haelt den Stab mit der Laterne, der andere haengt
	static const uint32_t stoff[] = {0x7a8a86, 0x9a968a, 0x6b7560, 0x6f6a7a}; Geo g; Kit k(g, {}, uint32_t(art) + 3u); k.collide = false; Col c = hex(stoff[art]) * .82f; c.a = 0; const float h = art == 3 ? .74f : art == 1 ? 1.03f : 1.f;
	const auto ring = [&](float z, float tief, float breit, float falte) { std::vector<V3> r; for (int i = 0; i < 14; ++i) { const float a = kTau * float(i) / 14, f = 1 + falte * (i % 2 ? 1.f : -1.f); r.push_back(V3{std::cos(a) * tief * f, std::sin(a) * breit * f, z} * h); } return r; };
	const std::vector<std::vector<V3>> r = {ring(.16f, .23f, .27f, .10f), ring(.60f, .17f, .22f, .08f), ring(1.05f, .14f, .20f, .04f), ring(1.32f, .13f, .235f, .02f), ring(1.44f, .09f, .15f, 0), ring(1.50f, .065f, .07f, 0)};
	for (size_t z = 0; z + 1 < r.size(); ++z) for (size_t i = 0; i < 14; ++i) { const size_t n = (i + 1) % 14; const Col f = c * (i % 2 ? 1.08f : .88f) * (z ? 1.f : .82f); k.triFace(Mat::Cloth, r[z][i], r[z][n], r[z + 1][n], f); k.triFace(Mat::Cloth, r[z][i], r[z + 1][n], r[z + 1][i], f); }
	const V3 kopf = V3{.03f, 0, 1.62f} * h; k.sphere(Mat::Leather, kopf, V3{.085f, .075f, .11f} * std::sqrt(h), 7, hex(art % 2 ? 0xd9b898 : 0xc49a78)); k.sphere(art == 2 ? Mat::Leather : Mat::Cloth, kopf + V3{-.035f, 0, .025f} * h, V3{.105f, .105f, .125f} * std::sqrt(h), 8, art == 2 ? hex(0xb8b4a4) : c * .9f); // Kapuze oder silbernes Haar
	for (const float s : {-1.f, 1.f}) { k.tube(Mat::Leather, V3{0, s * .08f, .02f} * h, V3{0, s * .08f, .30f} * h, .05f * h, .045f * h, 5, hex(0x4a4034)); k.box(Mat::Leather, V3{.04f, s * .08f, .035f} * h, V3{.11f, .045f, .035f} * h, hex(0x3f362c)); }
	const V3 hand = V3{.30f, .19f, 1.12f} * h; k.path(Mat::Cloth, {V3{0, .20f, 1.34f} * h, V3{.08f, .26f, 1.10f} * h, hand}, .048f * h, 5, c * 1.05f); k.path(Mat::Cloth, {V3{0, -.20f, 1.34f} * h, V3{-.02f, -.27f, 1.06f} * h, V3{.06f, -.25f, .82f} * h}, .046f * h, 5, c * 1.05f); k.sphere(Mat::Leather, hand, {.04f, .035f, .04f}, 5, hex(0xc49a78)); k.sphere(Mat::Leather, V3{.07f, -.25f, .78f} * h, {.035f, .03f, .045f}, 5, hex(0xc49a78));
	k.path(Mat::Bark, {V3{.30f, .19f, .02f} * h, V3{.31f, .19f, 1.5f} * h, V3{.40f, .18f, 1.80f} * h, V3{.54f, .17f, 1.74f} * h}, .015f, 4, hex(0x8d7c68)); const V3 l = V3{.54f, .17f, 1.38f} * h; k.tube(Mat::Rope, l + kHoch * (.28f * h), l + kHoch * (.36f * h), .005f, .005f, 3, hex(0xb9b08e), false); k.lathe(Mat::Glow, l, {{0, 0}, {.09f, .07f}, {.07f, .19f}, {0, .28f}}, 7, (art % 2 ? hex(0xa8f0d8) : hex(0xffc070)) * 1.1f); return g;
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
