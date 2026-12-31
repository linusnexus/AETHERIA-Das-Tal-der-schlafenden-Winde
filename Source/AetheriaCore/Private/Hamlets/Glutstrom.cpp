#include "Glutstrom.h"
#include "Aether/Hamlet.h"
#include "Aether/World.h"
#include <algorithm>
#include <cstring>

namespace aether {
using namespace carve;
namespace { constexpr V3 kUp{0, 0, 1}; }
namespace ork {
const std::vector<V3>& strom() { static const std::vector<V3> s{{-17.0f, -30.9f, 1.25f}, {-11.f, -31.6f, 1.05f}, {-3.f, -31.9f, .95f}, {5.f, -32.6f, .85f}, {11.5f, -36.f, .72f}, {15.6f, -40.4f, .62f}, {18.9f, -46.3f, .48f}, {20.6f, -50.2f, .34f}}; return s; }
std::vector<V3> stromlinie(const std::vector<V3>& pts) { std::vector<V3> P; for (size_t i = 0; i + 1 < pts.size(); ++i) { const int n = std::max(1, int(dist(pts[i], pts[i + 1]) / .8f)); for (int j = 0; j < n; ++j) P.push_back(spline(pts, (float(i) + float(j) / float(n)) / float(pts.size() - 1))); } P.push_back(pts.back()); return P; }
const Xf& nadelhalter() { static const Xf x{{13.9f, -36.0f, 0}, qYaw(-2.39f)}; return x; }

V3 schlotwand(float u, float v) { // Aussenhaut des Schlots
	const float w = u * kTau, z = 19.5f * v, n = fbm(std::cos(w) * 1.9f + 7, std::sin(w) * 1.9f + z * .32f, 3, 91), stufe = .16f * std::floor(z / 2.4f + n), r = (1.55f + 3.0f * std::pow(1 - sat(z / 19.f), 1.9f)) * (1 + .24f * (n - .5f)) - .10f * (stufe - .16f * z / 2.4f) + .10f * std::sin(w * 9 + z);
	return yawDir(w) * r + kUp * (z - .2f) + V3{.35f * std::sin(z * .16f), .25f * std::sin(z * .21f + 1), 0};
}
void schlotrisse(Kit& k, bool kalt) { // gluehende Risse, unten breit, oben fein. Kalt: verkrustet, nur am Fuss glimmt es noch
	Rng r(4711); for (int i = 0; i < 11; ++i) {
		float u = (float(i) + .5f) / 11 + r.range(-.02f, .02f), v = r.range(.05f, .12f); const int n = 6 + int(r.f() * 6), ab = kalt ? 1 + i % 3 : 0; Mesh& M = k.g[kalt ? Mat::Stone : Mat::Glow]; const uint32_t b = uint32_t(M.v.size());
		for (int j = 0; j <= n; ++j) { const float t = float(j) / float(n), w = (.17f * (1 - t) + .02f) * (j ? 1.f : .3f) * r.range(.7f, 1.2f) * (kalt ? 1.5f : 1.f) + (kalt ? .03f : 0.f); const V3 q = schlotwand(u, v), e = norm(schlotwand(u + .01f, v) - q), h = norm(cross(e, kUp)); for (const float s : {-1.f, 1.f}) M.add({k.xf.at(q + e * (s * w) + h * (kalt ? .085f : .05f)), k.xf.dir(h), q.x, q.z, kalt ? mix(kSchlacke * .9f, kRuss * 1.6f, vnoise3(q * 3.f, 44)) : mix(hex(0xffa040), hex(0xff4a14), t) * mix(.95f, .35f, t)}); u += r.range(-.022f, .022f); v += r.range(.022f, .042f); }
		for (uint32_t j = uint32_t(ab); j < uint32_t(n); ++j) { const uint32_t q = b + j * 2; M.quad(q, q + 1, q + 3, q + 2); } }
}
void halter(Kit& k) { // Block aus Basalt am Ufer, zwei Stosszaehne greifen ueber den Strom und halten einen Eisenring
	saeule(k, {0, 0, -.2f}, .40f, 1.05f, .3f, kBasalt * 1.2f); saeule(k, {-.42f, .34f, -.2f}, .34f, .72f, .8f, kBasalt); saeule(k, {-.40f, -.38f, -.2f}, .34f, .86f, .1f, kBasalt * 1.1f); k.colBox({-.2f, 0, .55f}, {.62f, .70f, .55f}, Mat::Stone);
	const Dry dry(k); k.box(Mat::Iron, {.02f, 0, .90f}, {.34f, .52f, .07f}, kEisen * 1.2f, .012f); for (const float s : {-1.f, 1.f}) { hauer(k, {{.05f, s * .44f, .72f}, {.42f, s * .50f, 1.30f}, {1.02f, s * .40f, 1.72f}, {1.52f, s * .17f, 1.70f}}, .095f, 7, 3); band(k, {.12f, s * .455f, .98f}, .125f, .06f, 10); kette(k, {1.50f, s * .17f, 1.70f}, {1.55f, s * .10f, 1.52f}, .02f, .03f); }
	std::vector<V3> r; for (int i = 0; i <= 12; ++i) { const float w = kTau * float(i) / 12; r.push_back({1.55f, std::cos(w) * .12f, 1.50f + std::sin(w) * .12f}); } k.path(Mat::Iron, r, .022f, 6, kEisen * 1.5f);
	for (int i = 0; i < 3; ++i) { const float y = -.30f + .26f * float(i); k.tube(Mat::Iron, {-.40f, y * 1.3f, .80f}, {.05f, y, 1.02f}, .016f, .016f, 5, kRost); } k.tube(Mat::Log, {-.75f, -.86f, 0}, {-.62f, -.78f, 1.35f}, .03f, .025f, 6, kPfahl); k.box(Mat::Iron, {-.62f, -.78f, 1.38f}, {.13f, .07f, .07f}, kEisen * 1.4f, .012f, qYaw(.5f)); // Zangen und Hammer liegen bereit
}
void nadelGeo(Kit& q, bool heiss) { // haengt im Eisenring, die Spitze steht im Strom
	const Dry dry(q); const Mat m = heiss ? Mat::Glow : Mat::Iron; const Col c = heiss ? hex(0xffb060) * .95f : hex(0xd6dbe0); q.lathe(m, {1.55f, 0, .60f}, {{0, 0}, {.008f, .05f}, {.024f, .30f}, {.028f, .62f}, {.022f, .74f}}, 10, c); std::vector<V3> o; for (int i = 0; i <= 10; ++i) { const float a = kTau * float(i) / 10 - kPi / 2; o.push_back({1.55f, std::cos(a) * .035f, 1.41f + std::sin(a) * .075f}); } q.path(m, o, .014f, 6, c);
}
void kruste(Kit& k) { // erstarrter Strom, Rahmen des Dorfs
	const Dry dry(k);
	const std::vector<V3> P = stromlinie(strom()); const int N = int(P.size()) - 1; const auto quer = [&](int i) { const V3 d = flat(P[size_t(std::min(i + 1, N))] - P[size_t(std::max(i - 1, 0))]); return norm(V3{-d.y, d.x, 0}); };
	{ Mesh& M = k.g[Mat::Stone]; const int nv = 8; const uint32_t b = uint32_t(M.v.size()); const auto hoch = [](V3 q) { return .055f + .05f * vnoise3(V3{q.x * 1.9f, q.y * 1.9f, 0}, 63) + .03f * vnoise3(V3{q.x * 5.f, q.y * 5.f, 0}, 64); }; for (int i = 0; i <= N; ++i) for (int j = 0; j <= nv; ++j) { V3 q = P[size_t(i)] + quer(i) * ((float(j) / float(nv) - .5f) * (kStromBreit + .36f)); const bool rand = j == 0 || j == nv; /* der Rand taucht in die Schlacke ein */ const float e = .12f; const V3 n = norm(V3{hoch(q - V3{e, 0, 0}) - hoch(q + V3{e, 0, 0}), hoch(q - V3{0, e, 0}) - hoch(q + V3{0, e, 0}), 2 * e}); M.add({k.xf.at(q + kUp * (rand ? -.12f : hoch(q))), k.xf.dir(n), q.x, q.y, mix(kRuss * 1.7f, kSchlacke * 1.25f, vnoise3(V3{q.x * 2.3f, q.y * 2.3f, 0}, 65))}); } for (uint32_t i = 0; i < uint32_t(N); ++i) for (uint32_t j = 0; j < uint32_t(nv); ++j) { const uint32_t a = b + i * uint32_t(nv + 1) + j; M.quad(a, a + uint32_t(nv) + 1, a + uint32_t(nv) + 2, a + 1); } }
	for (int i = 1; i < N; ++i) { const float mitte = .5f * std::sin(float(i) * 1.7f); if (vnoise3(V3{float(i) * .31f, 0, 0}, 66) > .52f) { std::vector<V3> r; for (int j = 0; j <= 4; ++j) { const float t = float(j) / 4; r.push_back(mix(P[size_t(i)], P[size_t(i + 1)], t) + quer(i) * (mitte + .14f * std::sin(t * 7 + float(i))) + kUp * .125f); } for (int j = 0; j < 4; ++j) { const V3 q = quer(i) * (.022f + .016f * float(j % 2)); k.quad(Mat::Glow, r[size_t(j)] - q, r[size_t(j + 1)] - q, r[size_t(j + 1)] + q, r[size_t(j)] + q, hex(0xff5a1c) * (.30f + .22f * float((i + j) % 3))); } }
		if (i % 3 == 1) schlackenblock(k, P[size_t(i)] + quer(i) * (-mitte * .8f) + kUp * .10f, V3{.34f, .26f, .07f} * k.rng.range(.8f, 1.5f), uint32_t(i + 900), kSchlacke * k.rng.range(.8f, 1.3f), false); }
	kreis(k, Mat::Stone, kTeich + kUp * .30f, 2.55f, 14, [](float, float, V3 q) { return mix(kRuss * 1.6f, kSchlacke * 1.2f, vnoise3(q * 1.7f, 67)); }, false);
	{ Kit s = k.sub({kSchlot.x, kSchlot.y, 0}, rad(kSchlotDeg)); schlotrisse(s, true); flaeche(s, Mat::Stone, 8, 6, [](float u, float v) { const float y = (u - .5f) * 2.7f; return V3{4.42f - .5f * std::pow(std::fabs(u * 2 - 1), 4.f) + 1.05f * v * v + .06f * std::sin(y * 7), y, 2.85f - 1.50f * v + .05f * std::sin(y * 9 + v * 6)}; }, [](float, float, V3 q) { return mix(kRuss * 1.6f, kSchlacke * 1.3f, vnoise3(q * 2.1f, 68)); }, 0); for (int i = 0; i < 3; ++i) s.quad(Mat::Glow, {4.60f, -.6f + .5f * float(i), 2.35f}, {4.60f, -.56f + .5f * float(i), 2.35f}, {4.95f, -.50f + .5f * float(i), 1.95f}, {4.95f, -.54f + .5f * float(i), 1.95f}, hex(0xff5a1c) * .4f, true); }
}
} // namespace ork

bool stromKalt(const Facts& f) { return f.has("boss.vharok.siege") && !f.has("gabe.orks"); }
int stromZustand(const Facts& f) { return int(stromKalt(f)) + 2 * std::clamp(int(f.get("orks.nadel")), 0, 2); }
float orkKlang(const Facts& f, const char* site, const HamletKlang& q) { return q.p.y < -26 && q.r > 32 && !std::strcmp(site, "dorf.orks") && stromKalt(f) ? .22f : 1.f; }
bool orkFunke(const Facts& f, V3 cam, float u, float v, V3& p) {
	using namespace ork; static const std::vector<V3> W = [] { std::vector<V3> o; for (size_t h = 0; h < hamlets().size(); ++h) if (!std::strcmp(hamlets()[h].site, "dorf.orks")) { const Xf D = hamletPlan(h).at; for (const V3 q : {V3{0, 0, 1.1f}, V3{-1.8f, -28.2f, 1.1f}}) o.push_back(D.at(q)); for (const V3& q : stromlinie(strom())) o.push_back(D.at(q)); } return o; }();
	if (W.size() < 4 || dist(cam, W[0]) > 95) return false; const bool kalt = stromKalt(f); if (u < .22f || kalt) { p = W[u < .11f || (kalt && u < .5f) ? 0 : 1] + V3{std::cos(v * 40) * .5f, std::sin(v * 40) * .5f, 0}; return u < .22f; } const float s = (u - .22f) / .78f * float(W.size() - 3); const size_t i = std::min(W.size() - 2, size_t(2) + size_t(s)); const V3 d = norm(flat(W[i + 1] - W[i])); p = mix(W[i], W[i + 1], s - std::floor(s)) + V3{-d.y, d.x, 0} * ((v - .5f) * 1.4f) + kUp * .08f; return dist(cam, p) < 60;
}
void orkWorks(World& w, const Facts& f, Kit& k0) {
	using namespace ork; const bool kalt = stromKalt(f); const int nadel = std::clamp(int(f.get("orks.nadel")), 0, 2); if (!kalt && !nadel) return; size_t h = 0; while (h < hamlets().size() && std::strcmp(hamlets()[h].site, "dorf.orks")) ++h; if (h == hamlets().size()) return; const Xf D = hamletPlan(h).at; const Asche asche({&k0.g}); Kit k(k0.g, D, 1207); k.collide = false;
	if (nadel) { Kit q(k0.g, D * nadelhalter(), 1208); nadelGeo(q, nadel == 2); if (nadel == 2) w.lights.push_back({q.xf.at({1.55f, 0, 1.1f}), hex(0xffa050), 5.f, 1.1f, false, false}); }
	if (!kalt) return; kruste(k); const std::vector<V3> P = stromlinie(strom()); std::vector<V3> an; for (const V3& q : P) an.push_back(D.at(q)); an.push_back(D.at(kTeich)); const V3 mund = D.at(V3{kSchlot.x, kSchlot.y, 2} + yawDir(rad(kSchlotDeg)) * 5.f); for (Light& l : w.lights) { bool nah = dist(l.p, mund) < 2.5f; if (!nah && dist(l.p, D.p) < 70) for (const V3& q : an) nah = nah || dist(l.p, q) < 1.6f; if (nah) { l.power *= .16f; l.radius *= .6f; } } // der Strom leuchtet nicht mehr
}
} // namespace aether
