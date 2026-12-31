// Werkzeug fuer die Orte hinter den Portalen: Boden aus einem Hoehenfeld in Kacheln, Wege, dichter Bewuchs aus den Pflanzen der Laender, begehbare Bauteile
#pragma once
#include "Aether/Fernwelt.h"
#include "Aether/Flora.h"
#include "Aether/World.h"
#include "Arch.h"
#include <functional>
#include <unordered_map>

namespace aether::gel {
inline float strecke(V2 p, V2 a, V2 b) { const V2 u = b - a, q = p - a; const float t = sat(dot(q, u) / std::max(1e-4f, dot(u, u))); return len(q - u * t); }
inline float zug(V2 p, const std::vector<V3>& w) { float d = 1e9f; for (size_t i = 0; i + 1 < w.size(); ++i) d = std::min(d, strecke(p, w[i].xy(), w[i + 1].xy())); return d; }
inline V3 auf(const std::vector<V3>& w, float s) { for (size_t i = 0; i + 1 < w.size(); ++i) { const float L = distXY(w[i], w[i + 1]); if (s <= L) return mix(w[i], w[i + 1], s / std::max(L, .01f)); s -= L; } return w.back(); }

struct Boden { // u 1000 + Art (Outland.cpp), v Abstand zum Wegrand, Farbe Grundton
	const char* id; V2 lo, hi; float zelle; std::function<float(float, float)> h, weg, art; std::function<Col(V3, V3)> ton; std::function<bool(float, float)> da; int land = -1; /* wessen Boden er zeigt (Land), 0 keines, -1 nach der Lage */
};
inline void bodenReihe(World& w, const Boden& b, int reihe, int reihen) { // Streifen in y, darin Kacheln: was hinter einem liegt, wird nicht gezeichnet
	const int NX = int((b.hi.x - b.lo.x) / b.zelle), NY = int((b.hi.y - b.lo.y) / b.zelle), K = 28; const int k0 = (NY / K + 1) * reihe / reihen, k1 = (NY / K + 1) * (reihe + 1) / reihen;
	for (int ky = k0; ky < k1; ++ky) for (int kx = 0; kx * K < NX; ++kx) { const int x0 = kx * K, x1 = std::min(NX, x0 + K), y0 = ky * K, y1 = std::min(NY, y0 + K); if (y1 <= y0) continue;
		std::vector<int> nr(size_t((x1 - x0 + 1) * (y1 - y0 + 1)), -1); Mesh M; std::vector<Tri> T; auto P = [&](int x, int y) { const float X = b.lo.x + float(x) * b.zelle, Y = b.lo.y + float(y) * b.zelle; return V3{X, Y, b.h(X, Y)}; };
		auto ecke = [&](int x, int y) { int& n = nr[size_t((y - y0) * (x1 - x0 + 1) + x - x0)]; if (n >= 0) return uint32_t(n); const V3 p = P(x, y); const float e = b.zelle * .6f; const V3 nn = norm(V3{b.h(p.x - e, p.y) - b.h(p.x + e, p.y), b.h(p.x, p.y - e) - b.h(p.x, p.y + e), 2 * e}); const float d = b.weg(p.x, p.y); Col c = b.ton(p, nn); c.a = b.land < 0 ? 0.f : 1.f; n = int(M.add({p, nn, 1000.f + (b.land < 0 ? 0.f : 10.f + 10.f * float(b.land)) + (b.art ? b.art(p.x, p.y) : 0.f), d > 2.2f ? 2.2f + 10 * smooth(4.f, 12.f, d) : d, c})); return uint32_t(n); };
		for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) { const float mx = b.lo.x + (float(x) + .5f) * b.zelle, my = b.lo.y + (float(y) + .5f) * b.zelle; if (b.da && !b.da(mx, my)) continue; const uint32_t a = ecke(x, y), c = ecke(x + 1, y), d = ecke(x + 1, y + 1), e = ecke(x, y + 1); const V3 pa = M.v[a].p, pc = M.v[c].p, pd = M.v[d].p, pe = M.v[e].p; if (std::fabs(pa.z - pd.z) < std::fabs(pc.z - pe.z)) { M.tri(a, c, d); M.tri(a, d, e); T.push_back({pa, pc, pd, uint8_t(Mat::Terrain), 0}); T.push_back({pa, pd, pe, uint8_t(Mat::Terrain), 0}); } else { M.tri(a, c, e); M.tri(c, d, e); T.push_back({pa, pc, pe, uint8_t(Mat::Terrain), 0}); T.push_back({pc, pd, pe, uint8_t(Mat::Terrain), 0}); } }
		if (M.i.empty()) continue; Geo& g = w.geo(std::string(b.id) + "boden" + std::to_string(ky) + "." + std::to_string(kx)); g[Mat::Terrain] = std::move(M); g.col = std::move(T); }
}

struct Saat { // streut Pflanzen mit Mindestabstand; feste Staemme halten auf
	World& w; std::function<float(float, float)> h; Rng r; Geo& fest; std::unordered_map<int64_t, std::vector<V3>> netz; // x, y, Halbmesser
	Saat(World& W, const char* id, std::function<float(float, float)> H, uint32_t seed) : w(W), h(std::move(H)), r(seed), fest(W.geo(std::string(id) + "staemme")) {}
	std::function<float(float, float)> deckel; std::unordered_map<uint16_t, float> hoch; // deckel(x, y): so hoch darf hier etwas hoechstens ragen, etwa im Kampfplatz
	float gedeckelt(uint16_t a, float x, float y, float s) { if (!deckel) return s; const auto [it, neu] = hoch.try_emplace(a, .01f); if (neu) for (const Mesh& m : w.protos[a].m) for (const Vertex& v : m.v) it->second = std::max(it->second, v.p.z); return std::min(s, deckel(x, y) / it->second); }
	uint16_t vorlage(Geo g, const std::string& id) { g.id = id; g.col.clear(); w.protos.push_back(std::move(g)); return uint16_t(w.protos.size() - 1); }
	struct Form { uint16_t p; float stiel; std::vector<Tri> col; }; std::vector<Form> formen; // wie eine Vorlage aufhaelt
	uint16_t pflanze(const char* id, int v, const char* vor, const std::function<void(Col&)>& um = {}) { const int k = plantKind(id); Geo g; if (k < 0) return vorlage(std::move(g), vor); growPlant(k, v, 0, g); const PlantKind& K = plantKinds()[size_t(k)]; if (um) for (Mesh& m : g.m) for (Vertex& e : m.v) um(e.c); Form f{0, K.solid ? K.stem : 0.f, {}}; if (K.solid && K.stem <= 0) f.col = g.col; f.p = vorlage(std::move(g), std::string(vor) + K.id + "." + std::to_string(v)); const uint16_t n = f.p; if (K.solid) formen.push_back(std::move(f)); return n; }
	std::vector<uint16_t> alle(const char* vor, std::initializer_list<const char*> ids, int je = 3, const std::function<void(Col&)>& um = {}) { std::vector<uint16_t> o; for (const char* id : ids) { const int k = plantKind(id); for (int v = 0; k >= 0 && v < std::min(je, plantKinds()[size_t(k)].variants); ++v) o.push_back(pflanze(id, v, vor, um)); } return o; }
	void halt(uint16_t p, const Xf& x, float s) { for (const Form& f : formen) if (f.p == p) { if (f.stiel > 0) stamm(x.p, f.stiel * s); for (Tri t : f.col) { t.a = x.at(t.a * s); t.b = x.at(t.b * s); t.c = x.at(t.c * s); fest.col.push_back(t); } return; } }
	void setze(uint16_t p, V3 at, float yaw, float s) { const Xf x{at, qYaw(yaw)}; w.inst.push_back({p, x, s, {}}); halt(p, x, s); merke(at.x, at.y, 1.5f * s); }
	static int64_t zelle(float x, float y) { return int64_t(std::floor(x / 8)) * 100003 + int64_t(std::floor(y / 8)); }
	bool frei(float x, float y, float R) const { for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) if (const auto it = netz.find(zelle(x + float(i) * 8, y + float(j) * 8)); it != netz.end()) for (const V3& q : it->second) if (len(q.xy() - V2{x, y}) < R + q.z) return false; return true; }
	void merke(float x, float y, float R) { netz[zelle(x, y)].push_back({x, y, R}); }
	void stamm(V3 p, float R, float H = 3.f, Mat m = Mat::Bark) { for (int s = 0; s < 6; ++s) { const V3 a = p + yawDir(kTau * float(s) / 6) * R - V3{0, 0, .3f}, b = p + yawDir(kTau * float(s + 1) / 6) * R - V3{0, 0, .3f}, u{0, 0, H}; fest.col.push_back({a, b, b + u, uint8_t(m), 0}); fest.col.push_back({a, b + u, a + u, uint8_t(m), 0}); } }
	// n Versuche auf dem Feld lo..hi; ok(x, y) sagt 0..1, wie gern hier etwas waechst; abstand 0: Gras, ohne Merken
	int streue(const std::vector<uint16_t>& arten, int versuche, V2 lo, V2 hi, const std::function<float(float, float)>& ok, float abstand, V2 gr, float steil = 1.1f, float neig = .08f, bool gras = false, float tief = .08f) {
		int n = 0; for (int i = 0; i < versuche; ++i) { const float x = r.range(lo.x, hi.x), y = r.range(lo.y, hi.y); const uint16_t a = arten[size_t(r.next() % uint32_t(arten.size()))]; const float s = r.range(gr.x, gr.y), yaw = r.range(0, kTau), wahl = r.f(), nx = r.range(-neig, neig), ny = r.range(-neig, neig); if (wahl >= ok(x, y)) continue; const float z = h(x, y); if (std::fabs(h(x + .7f, y) - z) + std::fabs(h(x, y + .7f) - z) > steil) continue; if (abstand > 0) { if (!frei(x, y, abstand * s)) continue; merke(x, y, abstand * s); }
			(gras ? w.grass : w.inst).push_back({a, {{x, y, z - tief * s}, Quat::between({0, 0, 1}, norm(V3{nx, ny, 1})) * qYaw(yaw)}, gedeckelt(a, x, y, s), {}}); if (!gras) halt(a, w.inst.back().x, s); ++n; } return n; }
};

inline void wasser(Mesh& M, V3 m, V2 r, int seg, const std::function<float(float)>& rand, Col c) { const uint32_t b = uint32_t(M.v.size()); const int R = 10; for (int j = 0; j <= R; ++j) for (int i = 0; i <= seg; ++i) { const float a = kTau * float(i) / float(seg), q = float(j) / float(R), f = rand(a) * q; const V3 p{m.x + std::cos(a) * r.x * f, m.y + std::sin(a) * r.y * f, m.z}; M.add({p, {0, 0, 1}, p.x * .1f, p.y * .1f, c}); } for (uint32_t j = 0; j < uint32_t(R); ++j) for (uint32_t i = 0; i < uint32_t(seg); ++i) { const uint32_t k = b + j * uint32_t(seg + 1) + i; M.quad(k, k + uint32_t(seg) + 1, k + uint32_t(seg) + 2, k + 1); } }
inline void gewoelbe(World& w, const std::string& id, V2 m, float r1, V2 l, float loch, float zr, float hoch, uint32_t sd) { // Felsdecke mit einem Loch bei l
	Mesh& M = w.geo(id)[Mat::Rock]; const int A = 96, R = 34; auto P = [&](int i, int j) { const float a = kTau * float(i) / A, t = float(j) / R; const V2 u{std::cos(a), std::sin(a)}; const V2 in = l + u * (loch + 3 * vnoise(float(i % A) * .4f, 3, sd)), aus = m + u * r1, q = in + (aus - in) * t; const float k = 1 - t * t; return V3{q.x, q.y, zr + hoch * k + 13.f * (vnoise(q.x * .045f, q.y * .045f, sd + 1) - .5f) * smooth(0, .1f, t) + 5 * (vnoise(q.x * .16f, q.y * .16f, sd + 2) - .5f) + 26.f * smooth(.09f, 0.f, t)}; };
	for (int j = 0; j <= R; ++j) for (int i = 0; i <= A; ++i) { const V3 p = P(i, j); Col c; c.r = .75f; c.g = 0; c.b = .5f * vnoise(p.x * .05f, p.y * .05f, sd + 3); c.a = .8f; M.add({p, {0, 0, -1}, p.x * .1f, p.y * .1f, c}); } for (uint32_t j = 0; j < uint32_t(R); ++j) for (uint32_t i = 0; i < uint32_t(A); ++i) { const uint32_t k = j * uint32_t(A + 1) + i; M.quad(k, k + 1, k + uint32_t(A) + 2, k + uint32_t(A) + 1); } M.smoothNormals(false);
}
inline void band(World& w, const char* id, const std::vector<V3>& W, float b, float hoch, Mat m, Col c, const std::function<float(float, float)>& h) { // Pflaster auf einem Weg, ohne eigene Kollision
	Mesh& M = w.geo(id)[m]; const uint32_t k0 = uint32_t(M.v.size()); float L = 0; for (size_t i = 0; i + 1 < W.size(); ++i) L += distXY(W[i], W[i + 1]); const int n = std::max(2, int(L / 1.6f)); for (int i = 0; i <= n; ++i) { const float s = L * float(i) / float(n); const V3 p = auf(W, s), a = auf(W, std::max(0.f, s - 2)), z = auf(W, std::min(L, s + 2)), d = norm(flat(z - a), {1, 0, 0}), q{-d.y, d.x, 0}; for (int j = 0; j < 5; ++j) { const float t = float(j) * .5f - 1; V3 e = p + q * (b * t); e.z = h(e.x, e.y) + hoch * (1 - .5f * t * t); M.add({e, {0, 0, 1}, e.x, e.y, c}); } } for (uint32_t i = 0; i < uint32_t(n); ++i) for (uint32_t j = 0; j < 4; ++j) { const uint32_t k = k0 + i * 5 + j; M.quad(k, k + 5, k + 6, k + 1); }
}
inline void licht(World& w, V3 p, float r, float k, Col c) { w.lights.push_back({p, c, r, k, false}); }
inline void nav(World& w, const char* id, const std::vector<V3>& W, bool rund) { int erst = -1, vor = -1; const size_t n = W.size() - (rund ? 1 : 0); for (size_t i = 0; i < n; ++i) { const int k = w.nav.add(i ? std::string(id) + "weg" + std::to_string(i) : std::string(id) + "tor", W[i]); if (vor >= 0) w.nav.link(vor, k); else erst = k; vor = k; } if (rund) w.nav.link(vor, erst); }
// Lichtbahn von a nach b: drei gekreuzte Blaetter, zum Rand hin aus. art 13 weicher Strahl, 23 Bahn mit ziehenden Schleiern
inline void strahl(Mesh& M, V3 a, V3 b, float r0, float r1, Col c, float a0, float a1, int art = 13) {
	const V3 d = norm(b - a), x = norm(cross(d, std::fabs(d.z) > .9f ? V3{1, 0, 0} : V3{0, 0, 1})), y = cross(d, x); const float L = len(b - a); const int n = std::max(6, int(L / 14)); for (int e = 0; e < 3; ++e) { const float w = kPi * float(e) / 3; const V3 u = x * std::cos(w) + y * std::sin(w), nn = cross(d, u); const uint32_t k = uint32_t(M.v.size());
		for (int j = 0; j <= n; ++j) for (int i = 0; i < 2; ++i) { const float t = float(j) / float(n), s = i ? 1.f : -1.f; Col f = c; f.a = mix(a0, a1, t) * smooth(0, .06f, t) * smooth(1, .86f, t); M.add({mix(a, b, t) + u * (s * mix(r0, r1, t)), nn, float(art) * 4 + s, art == 13 ? .8f * (2 * t - 1) : t * L * .25f, f}); } for (uint32_t j = 0; j < uint32_t(n); ++j) { const uint32_t q = k + j * 2; M.quad(q, q + 1, q + 3, q + 2); } }
}
} // namespace aether::gel
