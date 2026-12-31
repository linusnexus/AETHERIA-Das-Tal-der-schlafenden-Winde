#include "Aether/Laternenleute.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"

namespace aether {
static const Xf& platz() { static const Xf X = [] { for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == "hochlaub") return hamletPlan(h).at; return Xf{}; }(); return X; }
static float front(float t) { return -3.f + (kWelleHoch + 6.f) * std::pow(sat(t / kWelleZeit), 1.15f); }
static const char* const kOben[] = {"krone.steg" /* der Wegpunkt am Ausguck */, "laden.gast.vor", "bogner.warten.vor", "klang.noten.vor", "garten.schule.vor"};

static float weit(const std::vector<V3>& P) { float L = 0; for (size_t i = 0; i + 1 < P.size(); ++i) L += dist(P[i], P[i + 1]); return L; }
static V3 auf(const std::vector<V3>& P, float s, float& yaw) { for (size_t i = 0; i + 1 < P.size(); ++i) { const float l = dist(P[i], P[i + 1]); if (s <= l || i + 2 == P.size()) { if (l > .01f) yaw = yawOf(P[i + 1] - P[i]); return mix(P[i], P[i + 1], sat(s / std::max(.01f, l))); } s -= l; } return P.empty() ? V3{} : P.back(); }
void Lichterzug::tick(const Game& g, float dt) {
	const int soll = int(g.f.get("hochlaub.licht")); if (soll != stand) { stand = soll; t = 0; } else if (stand) t += dt; if (stand != 2 || !zug.empty()) return;
	const Nav& N = g.world.nav; const int ziel = N.find("hochlaub.mitte"); if (ziel < 0) return; for (const char* q : kOben) { const int von = N.find(std::string("hochlaub.") + q); std::vector<V3> P; if (von >= 0) for (int i : N.route(von, ziel)) P.push_back(N.n[size_t(i)].p); while (P.size() > 2 && distXY(P[P.size() - 2], platz().p) < 7.5f) P.pop_back(); if (P.size() > 2) P.pop_back(); /* die Mitte bleibt frei */ zug.push_back(std::move(P)); }
}
Lichterzug::Kopf Lichterzug::kopf() const { Kopf k; k.mitte = platz().p; if (stand == 1) { k.mitte.z -= 1e4f; k.rest = mix(1.f, kLichtRest, smooth(0, 1.4f, t)); } else if (stand == 2 && t < kWelleZeit) { k.mitte.z += front(t); k.rest = kLichtRest; } else k.mitte.z += 1e4f; return k; }
float Lichterzug::an(V3 p) const { // dieselbe Formel wie in Web/bild/stoffe.js
	const Kopf k = kopf(); if (k.rest >= 1) return 1; const float innen = 1 - smooth(kWelleWeit, kWelleWeit + 14, distXY(p, k.mitte)), d = p.z - k.mitte.z; return mix(1.f, mix(k.rest, 1.f, 1 - smooth(-2.5f, 1.5f, d)) + .9f * std::exp(-sqr((d + 1.5f) / 2.2f)), innen);
}
V3 lichterMitte() { return platz().p; }
namespace { struct Zug { std::vector<Traeger> liste; std::vector<float> start; std::vector<int> platz; std::vector<V2> kreis; }; // Art und Versatz, Stelle am Weg, Reihenfolge der Ankunft; Plaetze am Kreis: Winkel, Halbmesser
}
static Zug aufstellen(const World& w, const std::vector<std::vector<V3>>& zug) {
	Zug Z; std::vector<Traeger>& liste = Z.liste; std::vector<float>& start = Z.start; for (size_t b = 0; b < zug.size(); ++b) { const float L = zug[b].size() < 2 ? 0.f : weit(zug[b]); for (int i = 0; float(i) * 3.1f < L * .92f; ++i) { Rng r(uint32_t(b) * 911u + uint32_t(i) * 37u + 5u); Traeger q; q.id = uint32_t(b) * 256u + uint32_t(i); start.push_back(float(i) * 3.1f + r.range(-.4f, .4f)); q.art = r.f() < .15f ? 3 : int(b + size_t(i)) % 3; q.gang = r.range(0, kTau); q.tempo = r.range(-.22f, .22f); /* hier: Versatz quer zum Weg */ liste.push_back(q); } }
	std::vector<int> nach(liste.size()); for (size_t i = 0; i < nach.size(); ++i) nach[i] = int(i); const auto rest = [&](int i) { return weit(zug[liste[size_t(i)].id / 256]) - start[size_t(i)]; }; std::stable_sort(nach.begin(), nach.end(), [&](int a, int b) { return rest(a) < rest(b); }); Z.platz.assign(nach.size(), 0); for (size_t n = 0; n < nach.size(); ++n) Z.platz[size_t(nach[n])] = int(n); const Xf& X = platz(); // wer zuerst ankommt, steht zuvorderst
	for (int n = 0; Z.kreis.size() < nach.size() && n < 400; ++n) { const float a = float(n) * 2.39996f, R = 7.6f + .95f * float(n / 26); bool frei = true; for (int k = 0; k < 5 && frei; ++k) { const V3 q = X.at(yawDir(a) * R + (k ? yawDir(kPi * .5f * float(k)) * .35f : V3{})); const float b = w.terrain.height(q.x, q.y); const RayHit h = w.col.ray({q.x, q.y, b + 2.2f}, {0, 0, -1}, 2.2f); frei = !h.hit || h.p.z < b + .16f; } if (frei) Z.kreis.push_back({a, R}); } return Z; // nicht auf Baenke und Steine // wer zuerst ankommt, steht zuvorderst
}
std::vector<Traeger> laternenleute(const Game& g, const Lichterzug& z) { // die Kette steht schon auf den Treppen und geht los, wenn das Licht bei ihr ist. Wer unten ist, geht aussen herum an seinen Platz am Kreis
	std::vector<Traeger> o; if (z.stand != 2 || z.zug.empty()) return o; static const Zug Z = aufstellen(g.world, z.zug); /* die Wege liegen fest */ const float t = z.t; const Xf& X = platz(); const float hoch = front(t), uhr = float(std::fmod(g.time, 628.318530718)), weg = 1.15f * std::max(0.f, t - kWelleZeit * .55f);
	for (size_t i = 0; i < Z.liste.size(); ++i) { Traeger q = Z.liste[i]; const std::vector<V3>& P = z.zug[q.id / 256]; const float L = weit(P), s = std::max(0.f, Z.start[i]) + weg, vers = q.tempo; float yaw = 0; V3 p = auf(P, std::min(s, L), yaw); if (p.z - X.p.z > hoch) continue; q.gang = uhr * 5.2f + q.gang; q.tempo = weg > 0 && Z.start[i] + weg > 0 ? 1.15f : 0.f;
		if (s >= L) { const int n = Z.platz[i]; const V3 v = X.toLocal(p); const float a0 = yawOf(v), r0 = len(flat(v)), a1 = Z.kreis[size_t(n)].x, r1 = Z.kreis[size_t(n)].y, da = wrapPi(a1 - a0), bogen = std::max(.5f, std::fabs(da) * (r0 + r1) * .5f + std::fabs(r1 - r0)), k = sat((s - L) / bogen); V3 am = yawDir(a0 + da * k) * mix(r0, r1, k); for (const float w : {28.f, 118.f, -62.f, -100.f}) if (const V3 b = yawDir(w * kPi / 180) * 9.3f; true) if (const float d = dist(am, b); d < 1.4f) am = b + norm(am - b, yawDir(a0)) * mix(1.15f, 1.4f, d / 1.4f); /* um die vier Baenke aus ElfenBau.cpp herum */ am = X.at(am); p = {am.x, am.y, mix(p.z, g.world.terrain.height(am.x, am.y), sat(k * 4))}; const float zurMitte = yawOf(X.p - p), lauf = std::fabs(da) * r1 > std::fabs(r1 - r0) ? yawOf(X.dir(yawDir(a0 + da * k + (da > 0 ? kPi : -kPi) * .5f))) : yawOf(X.dir(yawDir(a0) * (r1 > r0 ? 1.f : -1.f))); const float w = smooth(1.2f, 0, bogen * (1 - k)); q.yaw = lauf + wrapPi(zurMitte - lauf) * w; q.tempo = k < 1 ? 1.15f : 0.f; }
		else { q.yaw = yaw; p += V3{-std::sin(yaw), std::cos(yaw), 0} * vers; } q.p = p; o.push_back(q); } return o;
}
void Lichterzug::bau(const Game& g, V3 eye, Geo& out) const {
	const Xf& X = platz(); if (stand != 2 || dist(eye, X.p) > 330.f) return; const float hoch = front(t), uhr = float(std::fmod(g.time, 628.318530718));
	// Tropfen steigen auf, sobald die Welle sie erreicht: in den Kronen, ueber den Bruecken und dem Kreis
	static const std::array<Geo, 2> tropfen = [] { std::array<Geo, 2> a; for (int i = 0; i < 2; ++i) { Kit k(a[size_t(i)], {}, 5); k.collide = false; k.lathe(Mat::Glow, {0, 0, -.16f}, {{0, 0}, {.11f, .08f}, {.08f, .20f}, {0, .34f}}, 6, (i ? hex(0xa8f0d8) : hex(0xffcf8a)) * 1.15f); } return a; }();
	for (int i = 0; i < 200; ++i) { Rng r(uint32_t(i) * 7919u + 11u); const bool krone = i % 5 != 0; const float a = r.range(0, kTau), R = krone ? 14.f + 26.f * std::sqrt(r.f()) : 30.f * std::sqrt(r.f()), z = krone ? mix(20.f, kWelleHoch - 4, std::pow(r.f(), .8f)) : r.range(7.f, 21.f), alt = t - kWelleZeit * std::pow(sat((z + 3) / (kWelleHoch + 6)), 1 / 1.15f) - 1.2f * r.f(); if (alt <= 0 || hoch < z) continue;
		const float p = r.range(0, kTau), s = smooth(0, 1.6f, alt) * r.range(.7f, 1.35f); V3 o = yawDir(a + .10f * std::sin(uhr * .07f + p)) * R + V3{0, 0, 1} * (z - 1.4f * (1 - smooth(0, 5, alt)) + .5f * std::sin(uhr * .4f + p)); o.x += .4f * std::sin(uhr * .31f + p * 2); const Xf W = X * Xf{o, qYaw(p)}; for (const Mat m : {Mat::Glow}) out[m].append(tropfen[size_t(i % 3 == 0)].m[size_t(m)], W, s); }
	for (const NahesGlas& q : nahesGlas()) out[Mat::Glass].append(laternenGlas()[Mat::Glass], q.x, q.s);
	for (const Traeger& q : laternenleute(g, *this)) { static const float mass[] = {1.f, 1.03f, 1.f, .74f}; if (dist(q.p + V3{0, 0, 1.4f * mass[q.art]}, eye) < kLaterneNah) continue; const Geo& G = laterneFern(q.art, laterneWarm(q.id), dist(q.p, eye) > kLaterneWeit); const bool geht = q.tempo > .05f; const Xf x{q.p + V3{0, 0, geht ? .03f * std::fabs(std::sin(q.gang)) : 0.f}, qYaw(q.yaw + (geht ? .06f : .015f) * std::sin(q.gang))}; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!G.m[m].empty()) out.m[m].append(G.m[m], x); }
}
} // namespace aether
