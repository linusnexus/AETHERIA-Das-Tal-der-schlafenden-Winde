// Netz des wandernden Hauses. Der Rumpf ist ein aufgerissenes Fachwerkhaus als Buckel: Pfosten wie Rippen, darin der Herd. Die Giebelfront ist abgebrochen und haengt als Schaedel an einem Hals aus Wurzeln:
// Fenster als Augenhoehlen, Tuer als Maul, die Schwelle als Kiefer, Flickenteppich als Zunge. Vorn zwei Arme aus Balken, hinten fuenf ungleiche Wurzeln.
#pragma once
#include "Gestalt.h"

namespace aether {
namespace heimweh {
constexpr float kOberL = 5.0f, kUnterL = 7.9f; // Armlaengen
constexpr int kBeine = 5, kZunge = 10, kSchindel = 16, kBohlen = 4;
enum Bein : int { bRumpf, bHerd, bKamin, bKamm0, bSchind0 = bKamm0 + 3 /* rechts vier Reihen zu zwei, dann links */, bKopf = bSchind0 + kSchindel, bKiefer, bLid0 /* rechts oben, rechts unten, links oben, links unten */, bAuge0 = bLid0 + 4, bBohle0 = bAuge0 + 2, bZunge0 = bBohle0 + kBohlen, bArm0 = bZunge0 + kZunge /* je Seite: Schulter, Ober, Unter, Hand, vier Finger zu zwei */, bBein0 = bArm0 + 24 /* je Bein: oben, unten, Fuss */, bSeil0 = bBein0 + kBeine * 3 /* vier Straenge zu drei */, bAnzahl = bSeil0 + 12 };
enum Haut : uint8_t { hHolz = 1, hPutz, hSchindel, hWurzel, hEisen, hHerd /* Glut */, hAuge, hTeppich, hZahn, hStein, hInnen, hTuch, hKohle };
struct Arm { V3 wurzel, hand; }; // im Mass des Leibs
inline const V3 kRumpfRuh{-1.6f, 0, 7.2f}, kKopfRuh{4.0f, 0, 4.9f}, kKieferAb{-.35f, 0, -.75f}; // Ruhelagen, Gelenk des Kiefers im Kopf
inline V3 schulter(float s) { return {2.3f, s * 3.35f, 1.1f}; }          // im Rumpf
inline const V3 kBeinAn[kBeine] = {{-1.2f, -2.5f, -2.2f}, {-.9f, 2.5f, -2.2f}, {-3.0f, -2.1f, -2.0f}, {-3.2f, 1.9f, -2.1f}, {-3.6f, .1f, -1.7f}}; // im Rumpf
inline const V3 kBeinFuss[kBeine] = {{-1.4f, -6.4f, 0}, {-1.2f, 6.1f, 0}, {-5.6f, -5.1f, 0}, {-6.2f, 4.5f, 0}, {-8.2f, .5f, 0}}; // im Mass des Leibs
constexpr float kBeinA[kBeine] = {4.6f, 4.4f, 4.7f, 4.5f, 4.9f}, kBeinB[kBeine] = {5.0f, 5.2f, 5.2f, 5.6f, 5.4f}, kBeinDick[kBeine] = {.50f, .44f, .56f, .42f, .60f};
inline V3 auge(float s) { return {.62f, s * 1.20f, .98f}; }                 // im Kopf
const Col kEiche = hex(0x4b3a2b), kAlt = hex(0x3a2f27), kKalk = hex(0xa9a08c), kRinde = hex(0x3b3026), kEisen = hex(0x3c3a3b), kSplitter = hex(0xa88b62), kFels = hex(0x6a675f), kSchind = hex(0x4a423b);

// ------------------------------------------------------------------ Bausteine
inline V3 entlang(const std::vector<V3>& p, float t) { const int n = int(p.size()) - 1; const float x = sat(t) * float(n); const int i = std::min(int(x), n - 1); auto at = [&](int k) { return p[size_t(std::clamp(k, 0, n))]; }; return catmull(at(i - 1), at(i), at(i + 1), at(i + 2), x - float(i)); }
inline void ast(Mesh& M, const std::vector<V3>& p, float r0, float r1, int seg, int ringe, Col c, uint32_t saat, float knorr = .30f) { // knorrige Wurzel
	const uint32_t o = uint32_t(M.v.size()); V3 u = kUp, vor = p[0]; float lang = 0; for (int i = 0; i <= ringe; ++i) { const float t = float(i) / float(ringe); const V3 q = entlang(p, t), d = norm(entlang(p, std::min(1.f, t + .02f)) - entlang(p, std::max(0.f, t - .02f)), {1, 0, 0}); lang += dist(q, vor); vor = q; u = norm(u - d * dot(u, d), std::fabs(d.x) < .8f ? norm(cross(d, {1, 0, 0})) : norm(cross(d, {0, 1, 0}))); const V3 s = cross(d, u); const float r = mix(r0, r1, std::pow(t, .8f)) * (1 + knorr * smooth(.10f, 0, t));
		for (int k = 0; k <= seg; ++k) { const int kk = k % seg; const float a = kTau * float(kk) / float(seg); const V3 n = u * std::cos(a) + s * std::sin(a); const float wulst = 1 + knorr * ((vnoise(float(kk) * 1.7f + float(saat % 61), lang * 1.6f / std::max(.15f, r0), saat) - .5f) * 1.5f + .42f * std::sin(a * 3 + lang * 2.2f)); M.add({q + n * (r * wulst), n, kTau * r0 * float(k) / float(seg), lang, c}); if (i && k) { const uint32_t e = o + uint32_t(i) * uint32_t(seg + 1) + uint32_t(k), f = e - uint32_t(seg + 1); M.quad(f - 1, f, e, e - 1); } } }
	const V3 d = norm(p.back() - p[p.size() - 2]); const uint32_t z = M.add({p.back() + d * (r1 * 1.6f), d, 0, lang, c}); for (int k = 0; k < seg; ++k) M.tri(o + uint32_t(ringe) * uint32_t(seg + 1) + uint32_t(k), o + uint32_t(ringe) * uint32_t(seg + 1) + uint32_t(k) + 1, z);
}
inline void wurzel(Kit& k, std::vector<V3> p, float r0, float r1, int seg, int ringe, uint32_t saat, float knorr = .30f, Col c = kRinde) { for (V3& q : p) q = k.xf.at(q); ast(k.g[Mat::Bark], p, r0, r1, seg, ringe, k.vary(c, .10f), saat, knorr); }
inline void flach(Mesh& m, V3 a, V3 b, V3 c, V3 d, V3 aus, Col f, V2 ua = {0, 0}, V2 ub = {1, 0}, V2 uc = {1, 1}, V2 ud = {0, 1}) { V3 n = norm(cross(b - a, c - a) + cross(c - a, d - a), aus); const bool um = dot(n, aus) < 0; if (um) n = n * -1.f; const uint32_t i = m.add({a, n, ua.x, ua.y, f}), j = m.add({b, n, ub.x, ub.y, f}), k = m.add({c, n, uc.x, uc.y, f}), l = m.add({d, n, ud.x, ud.y, f}); if (um) m.quad(l, k, j, i); else m.quad(i, j, k, l); }
// Brett mit freiem Umriss (sternfoermig um die Mitte): bei x 0 die Rueckseite, bei dick die Schauseite. biege verschiebt nach vorn, uv.y laeuft laengs 0..1
inline void brett(Kit& k, Mat mat, const Xf& lage, const std::vector<V2>& um, float dick, Col c, float v0, float v1, const std::function<float(V2)>& biege = nullptr) {
	Mesh& m = k.g[mat]; const Xf X = k.xf * lage; V2 mi{0, 0}; for (V2 q : um) { mi.x += q.x; mi.y += q.y; } mi.x /= float(um.size()); mi.y /= float(um.size()); auto P = [&](V2 q, float x) { return X.at({x + (biege ? biege(q) : 0.f), q.x, q.y}); }; auto T = [&](V2 q) { return V2{q.x, (q.y - v0) / (v1 - v0 + 1e-6f)}; }; const V3 vor = rot(X.q, {1, 0, 0}); const size_t n = um.size();
	for (int s = 0; s < 2; ++s) { const float x = s ? dick : 0.f; const V3 nn = s ? vor : vor * -1.f; const uint32_t z = m.add({P(mi, x), nn, T(mi).x, T(mi).y, c}); const uint32_t o = uint32_t(m.v.size()); for (V2 q : um) m.add({P(q, x), nn, T(q).x, T(q).y, c}); for (size_t i = 0; i < n; ++i) { const uint32_t a = o + uint32_t(i), b = o + uint32_t((i + 1) % n); const bool dreh = (dot(cross(m.v[a].p - m.v[z].p, m.v[b].p - m.v[z].p), nn) < 0); if (dreh) m.tri(z, b, a); else m.tri(z, a, b); } }
	for (size_t i = 0; i < n; ++i) { const V2 a = um[i], b = um[(i + 1) % n]; const V2 q{(a.x + b.x) * .5f - mi.x, (a.y + b.y) * .5f - mi.y}; flach(m, P(a, 0), P(b, 0), P(b, dick), P(a, dick), rot(X.q, V3{0, q.x, q.y}), c, T(a), T(b), T(b), T(a)); }
}
inline void splitter(Kit& k, const Xf& lage, float L, float B, float D, Col c, uint32_t saat, float krumm = 0, int zacken = 4) { // geborstene Bohle: Fuss breit, vorn zersplittert. Laeuft von der Lage nach +z. Zaehne, Sparrenstuempfe
	Rng z(saat); const float u0 = z.range(.25f, .75f); std::vector<V2> um{{-B * .5f, 0}, {B * .5f, 0}}; const int n = zacken * 2; std::vector<V2> oben; for (int i = 0; i <= n; ++i) { const float u = float(i) / float(n), nah = 1 - std::fabs(u - u0) * 1.25f; const float h = L * clampf(nah * (i & 1 ? .74f : 1.f) + z.range(-.07f, .07f), .22f, 1.f); oben.push_back({(u - .5f) * B * mix(1.f, .74f, h / L), h}); } for (int i = n; i >= 0; --i) um.push_back(oben[size_t(i)]);
	Xf x = lage; brett(k, Mat::Timber, x, um, D, c, 0, L, [=](V2 q) { const float t = q.y / L; return krumm * t * t; });
}
inline void nagel(Kit& k, V3 p, float r, V3 d = {1, 0, 0}) { k.tube(Mat::Iron, p, p + d * (r * .9f), r, r * .62f, 7, k.vary(kEisen, .15f)); }
// Flaeche mit Loechern und Dicke: Putz, Gesicht. ort liefert den Punkt, da ob er steht
inline void putz(Mesh& m, int nu, int nv, float dick, const std::function<V3(float, float)>& ort, const std::function<bool(float, float)>& da, V3 aus, const std::function<Col(float, float)>& farbe) {
	auto z = [&](int i, int j) { return i >= 0 && j >= 0 && i < nu && j < nv && da((float(i) + .5f) / float(nu), (float(j) + .5f) / float(nv)); }; auto P = [&](int i, int j) { return ort(float(i) / float(nu), float(j) / float(nv)); };
	std::vector<V3> N(size_t((nu + 1) * (nv + 1))); auto id = [&](int i, int j) { return size_t(i * (nv + 1) + j); }; for (int i = 0; i <= nu; ++i) for (int j = 0; j <= nv; ++j) { const V3 a = P(std::min(i + 1, nu), j) - P(std::max(i - 1, 0), j), b = P(i, std::min(j + 1, nv)) - P(i, std::max(j - 1, 0)); V3 n = norm(cross(a, b), aus); N[id(i, j)] = dot(n, aus) < 0 ? n * -1.f : n; }
	std::vector<uint32_t> A(N.size(), ~0u), B(N.size(), ~0u); auto V = [&](int i, int j, bool hinten) { uint32_t& q = (hinten ? B : A)[id(i, j)]; if (q == ~0u) { const V3 n = N[id(i, j)]; q = m.add({P(i, j) - (hinten ? n * dick : V3{}), hinten ? n * -1.f : n, float(i) / float(nu), float(j) / float(nv), farbe(float(i) / float(nu), float(j) / float(nv))}); } return q; };
	const bool um = dot(cross(P(1, 0) - P(0, 0), P(0, 1) - P(0, 0)), aus) < 0; auto F = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t d, bool r) { if (r) m.quad(d, c, b, a); else m.quad(a, b, c, d); };
	for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) if (z(i, j)) { F(V(i, j, false), V(i + 1, j, false), V(i + 1, j + 1, false), V(i, j + 1, false), um); F(V(i, j, true), V(i + 1, j, true), V(i + 1, j + 1, true), V(i, j + 1, true), !um); auto R = [&](int i0, int j0, int i1, int j1, V3 weg) { const V3 a = P(i0, j0), b = P(i1, j1); flach(m, a, b, b - N[id(i1, j1)] * dick, a - N[id(i0, j0)] * dick, weg, farbe((float(i) + .5f) / float(nu), (float(j) + .5f) / float(nv))); }; const V3 mi = P(i, j) * .5f + P(i + 1, j + 1) * .5f;
			if (!z(i - 1, j)) R(i, j, i, j + 1, (P(i, j) + P(i, j + 1)) * .5f - mi); if (!z(i + 1, j)) R(i + 1, j, i + 1, j + 1, (P(i + 1, j) + P(i + 1, j + 1)) * .5f - mi); if (!z(i, j - 1)) R(i, j, i + 1, j, (P(i, j) + P(i + 1, j)) * .5f - mi); if (!z(i, j + 1)) R(i, j + 1, i + 1, j + 1, (P(i, j + 1) + P(i + 1, j + 1)) * .5f - mi); }
}
// ------------------------------------------------------------------ Schaedel: die Giebelfront. y quer, z hoch, x nach vorn
inline float giebel(float y) { return 4.3f - 1.18f * std::fabs(y); } // Dachlinie des Kopfs
inline float braue(float y) { return .98f + .46f * (std::fabs(y) - .45f); } // Balken ueber den Augen: innen tief, aussen hoch
inline float stirn(float y, float z) { const float a = std::fabs(y); auto g = [](float d, float b) { return std::exp(-d * d / (b * b)); };
	return 1.05f - .115f * y * y + .42f * g(z - braue(y) - .28f, .34f) * smooth(2.7f, 1.9f, a) + .46f * g(a - 1.62f, .55f) * g(z + .02f, .34f) + .55f * smooth(.35f, -.55f, z) * smooth(2.1f, .8f, a) - .34f * g(a - 1.2f, .60f) * g(z - .72f, .36f) + .20f * g(y, .22f) * smooth(.3f, 1.4f, z) - .10f * std::max(0.f, z - 1.8f) + .05f * std::sin(y * 3.1f + z * 2.3f); }
inline bool augeLoch(float y, float z) { const float a = std::fabs(y); return a > .44f && a < 2.02f && z < braue(y) - .02f && z > .36f + .30f * std::fabs(a - 1.0f) * std::fabs(a - 1.0f); }
inline bool nasenLoch(float y, float z) { const float s = y > 0 ? .05f : -.03f; return z > -.42f && z < .46f && std::fabs(y - .03f) < .36f * (1 - (z + .42f) / .92f) + s && std::fabs(y - .02f) > .035f; }
inline float dachZ(float y) { return 6.0f - 1.24f * std::fabs(y); } // Rumpfdach

std::shared_ptr<const SkinMesh> netz(); std::shared_ptr<const SkinMesh> geist(); // Herdgeist: becken brust kopf kiefer, je Arm ober unter hand (4, 7), je Bein ober unter (10, 12)
const std::shared_ptr<const PropMesh>& schindelstueck(); const std::shared_ptr<const PropMesh>& kohlestueck(); const std::shared_ptr<const PropMesh>& sparrenstueck(); const std::shared_ptr<const PropMesh>& krallenstueck();
} // namespace heimweh
} // namespace aether
