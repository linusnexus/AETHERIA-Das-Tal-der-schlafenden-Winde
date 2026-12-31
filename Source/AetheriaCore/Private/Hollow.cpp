#include "Aether/Folk.h"
#include "Aether/Grund.h"
#include "Aether/Hollow.h"
#include "Aether/Boss.h"
#include "Aether/Game.h"
#include "Arch.h"
#include "Nets.h"
#include "Spalten.h"
#include "Wegstuecke.h"

namespace aether {
using namespace layout;

static float smin(float a, float b, float k) { const float q = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - q * q * k * .25f; }
static float smax(float a, float b, float k) { return -smin(-a, -b, k); }

const std::vector<std::vector<V2>>& hollowPaths() {
	static const std::vector<std::vector<V2>> P = {
		{{121, 29.5f}, {136, 33}, {149, 42}, {158, 55}, {163, 70}, {168, 83}},                                            // Landeplatz zum Schwarzen See
		{{149, 42}, {166, 35}, {186, 30}, {206, 30}, {226, 38}, {242, 52}},                                               // am Suedufer nach Osten
		{{158, 55}, {146, 68}, {134, 82}, {124, 98}, {120, 116}, {130, 134}, {146, 146}},                                  // durch den Leuchtwald nach Norden
		{{121, 29.5f}, {106, 34}, {90, 44}, {76, 56}, {62, 62}, {55, 69}},                                                // zu den Kristallfeldern im Westen
		{{120, 116}, {104, 112}, {88, 98}, {76, 80}, {76, 56}} };
	return P;
}
static float pathDist(V2 q) { static const Wegstuecke W(hollowPaths()); return W.dist(q); }
static float lakeRim(float x, float y) { const float a = std::atan2(y - kBlackLake.y, x - kBlackLake.x); return len(V2{x - kBlackLake.x, y - kBlackLake.y}) / (kBlackLakeR * (1 + .10f * std::sin(a * 3 + 2) + .07f * std::sin(a * 5 + 1))); }
float hollowRim(float x, float y) { const float u = (x - kDeepCore.x) / kDeepRX, v = (y - kDeepCore.y) / kDeepRY, a = std::atan2(v, u); return std::sqrt(u * u + v * v) / (1.f + .07f * std::sin(a * 3 + .6f) + .05f * std::sin(a * 7 + 2) + .14f * fbm(x * .02f, y * .02f, 2, 501)); }
bool inChasm(V3 p) { return distXY(p, kChasm) < 34.f && p.z < 27.f; }

static float floorAt(float x, float y, float t, float pd) { // t: hollowRim, pd: pathDist an derselben Stelle
	const float dl = len(V2{x - kLanding.x, y - kLanding.y}); float h = kDeepCore.z + 13.f * fbm(x * .013f, y * .013f, 3, 502) + 2.6f * fbm(x * .06f, y * .06f, 2, 503); h += 46.f * std::pow(smooth(.55f, 1.05f, t), 1.6f);
	const float ter = 5.5f, q = h / ter, fl = std::floor(q); h = mix(h, (fl + smooth(.62f, .98f, q - fl)) * ter, .75f * smooth(8, 20, pd) * smooth(.80f, .62f, t)); // Stufen abseits der Wege
	h = mix(kLanding.z, h, smooth(13, 32, dl)); const float l = lakeRim(x, y); h = mix(kBlackLake.z + .7f, h, smooth(1.10f, 1.75f, l)); h -= 9.f * smooth(1.07f, .35f, l); return h;
}
float hollowFloor(float x, float y) { return floorAt(x, y, hollowRim(x, y), pathDist({x, y})); }
static float roofAt(float x, float y, float t) { float z = -214.f - 70.f * t * t + 16.f * fbm(x * .016f, y * .016f, 3, 504); const float n = vnoise(x * .055f, y * .055f, 505), m = vnoise(x * .14f, y * .14f, 506); z -= 30.f * sqr(std::max(0.f, n - .48f) / .52f) + 9.f * sqr(std::max(0.f, m - .5f) * 2.f); return z; }
float hollowRoof(float x, float y) { return roofAt(x, y, hollowRim(x, y)); }
struct Column { uint32_t art = 0; float x = 1e9f, y = 0, t = 0, fl = 0, ro = 0, way = 0, pd = 0; }; // was nur am Grundriss haengt: der Weltbau fragt viele Hoehen uebereinander
static const Column& column(float x, float y) { thread_local Spalten<Column> T; return T.at(x, y, 0, [&](Column& C) { C.t = hollowRim(x, y); if (C.t <= 1.5f) { C.pd = pathDist({x, y}); C.fl = floorAt(x, y, C.t, C.pd); C.ro = roofAt(x, y, C.t); C.way = smooth(2.f, 9.f, C.pd); } }); }

// Saeulen, Tropfsteine, Boegen und schwebende Brocken. r bei z0 und z1, dazwischen tailliert
struct Spire { V2 c; float z0, z1, r0, r1, waist; }; struct Floater { V3 c, r; uint32_t seed; };
struct Bones { std::vector<Spire> s; std::vector<Floater> f; std::vector<uint16_t> grid[32 * 32]; static int cell(float v, float lo) { return std::clamp(int((v - lo) / 10.f), 0, 31); } };
static const Bones& bones() {
	static const Bones B = [] { Bones b; Rng r(5201); std::vector<std::pair<V2, float>> used; auto spot = [&](float rad, float edge, V2& o) { for (int k = 0; k < 400; ++k) { const V2 q{kDeepCore.x + r.range(-kDeepRX, kDeepRX), kDeepCore.y + r.range(-kDeepRY, kDeepRY)}; if (hollowRim(q.x, q.y) > edge || pathDist(q) < rad + 4.f || len(q - V2{kLanding.x, kLanding.y}) < rad + 20 || lakeRim(q.x, q.y) < 1.2f + rad / kBlackLakeR) continue; bool ok = true; for (auto& u : used) ok &= len(q - u.first) > rad + u.second + 5; if (!ok) continue; used.push_back({q, rad}); o = q; return true; } return false; };
		V2 q; for (int i = 0; i < 9; ++i) { const float R = r.range(7.f, 12.f); if (spot(R * 1.5f, .86f, q)) b.s.push_back({q, hollowFloor(q.x, q.y) - 4, hollowRoof(q.x, q.y) + 6, R * 1.75f, R * 2.3f, R * .72f}); } // Riesensaeulen vom Boden bis zur Decke
		for (int i = 0; i < 46; ++i) { const float R = r.range(2.f, 5.5f); if (spot(R, .95f, q)) { const float z = hollowFloor(q.x, q.y); b.s.push_back({q, z - 3, z + R * r.range(2.6f, 5.6f), R, .35f, R * .55f}); } }
		for (int i = 0; i < 90; ++i) { const V2 c{kDeepCore.x + r.range(-kDeepRX, kDeepRX), kDeepCore.y + r.range(-kDeepRY, kDeepRY)}; if (hollowRim(c.x, c.y) > .92f || len(c - V2{kChasm.x, kChasm.y}) < 34) continue; const float R = r.range(2.6f, 8.f), z = hollowRoof(c.x, c.y); b.s.push_back({c, z - R * r.range(3.f, 8.f), z + 5, .3f, R, R * .45f}); }
		for (int i = 0; i < 16; ++i) { const float R = r.range(3.5f, 9.f); const V2 c{kDeepCore.x + r.range(-.75f, .75f) * kDeepRX, kDeepCore.y + r.range(-.75f, .75f) * kDeepRY}; if (len(c - V2{kChasm.x, kChasm.y}) < 26 + R || hollowRim(c.x, c.y) > .8f) continue; const float z = hollowFloor(c.x, c.y) + r.range(26, 96); bool ok = true; for (const Spire& s : b.s) if (len(c - s.c) < R + std::max(s.r0, s.r1) + 4) ok = false; for (const Floater& f : b.f) if (len(c - f.c.xy()) < R + f.r.x + 3) ok = false; if (ok) b.f.push_back({{c.x, c.y, z}, {R, R * r.range(.7f, 1.f), R * r.range(.45f, .7f)}, 600u + uint32_t(i)}); } // schwebende Felsen
		for (size_t i = 0; i < b.s.size(); ++i) { const Spire& s = b.s[i]; const float R = std::max(s.r0, s.r1) + 9; for (int y = Bones::cell(s.c.y - R, -90); y <= Bones::cell(s.c.y + R, -90); ++y) for (int x = Bones::cell(s.c.x - R, -10); x <= Bones::cell(s.c.x + R, -10); ++x) b.grid[y * 32 + x].push_back(uint16_t(i)); }
		for (size_t i = 0; i < b.f.size(); ++i) { const Floater& s = b.f[i]; const float R = s.r.x + 9; for (int y = Bones::cell(s.c.y - R, -90); y <= Bones::cell(s.c.y + R, -90); ++y) for (int x = Bones::cell(s.c.x - R, -10); x <= Bones::cell(s.c.x + R, -10); ++x) b.grid[y * 32 + x].push_back(uint16_t(i + 1000)); } return b; }();
	return B;
}
static float spireField(const Spire& s, V3 p) { const float t = sat((p.z - s.z0) / (s.z1 - s.z0)), r = mix(s.r0, s.r1, t), w = std::min(r, s.waist), k = s.r0 > 1 && s.r1 > 1 ? sqr(2 * t - 1) : 1.f; const float R = mix(w, r, k); return std::max((len(p.xy() - s.c) - R) * .9f, std::max(s.z0 - p.z, p.z - s.z1)); }
constexpr V3 kArchA{163.f, 70.f, 0}, kArchB{90.f, 44.f, 0}; // Felsboegen ueber zwei Wegen
static float archField(V3 p, V3 c, float base, V2 along, float R, float r) { const V3 q = p - V3{c.x, c.y, base}; const float s = q.x * -along.y + q.y * along.x, a = q.x * along.x + q.y * along.y, m = std::sqrt(s * s + q.z * q.z) - R; return (std::sqrt(m * m + a * a * .7f) - r * (1.25f - .35f * sat(q.z / R))) * .85f; }

static float cavern(V3 p) { // < 0 Hohlraum
	if (p.z > -150) return 60.f; const Column& C = column(p.x, p.y); const float t = C.t; if (t > 1.5f) return 60.f; const float fl = C.fl, ro = C.ro;
	float air = std::min((p.z - fl) * .82f, (ro - p.z) * .55f); air = -smax(-air, (t - 1.f) * 74.f, 14.f); if (air < -14) return -air;
	const float bump = 2.6f * (vnoise3(p * .075f, 507) - .5f) + 1.3f * (vnoise3(p * .21f, 508) - .5f), away = C.way, low = smooth(6.f, 1.f, p.z - fl); air += bump * mix(1.f, away, low);
	const Bones& B = bones(); for (uint16_t i : B.grid[Bones::cell(p.y, -90) * 32 + Bones::cell(p.x, -10)]) { if (i < 1000) { const Spire& s = B.s[i]; air = smin(air, spireField(s, p) + bump * .5f, std::min(4.f, .5f * std::max(s.r0, s.r1))); } else { const Floater& f = B.f[size_t(i - 1000)]; const V3 e = (p - f.c) * V3{1 / f.r.x, 1 / f.r.y, 1 / f.r.z}; const float d = (len(e) - 1) * f.r.z; air = std::min(air, std::max(d, (p.z - f.c.z - f.r.z * .35f) * .9f) + bump * .4f); } }
	static const float fA = hollowFloor(kArchA.x, kArchA.y) - 3.f, fB = hollowFloor(kArchB.x, kArchB.y) - 3.f; if (len(p.xy() - kArchA.xy()) < 30) air = smin(air, archField(p, kArchA, fA, V2{.36f, .93f}, 11.f, 2.6f) + bump * .4f, 2.f); if (len(p.xy() - kArchB.xy()) < 30) air = smin(air, archField(p, kArchB, fB, V2{-.79f, .62f}, 12.f, 3.f) + bump * .4f, 2.f); return -air;
}
static float mouth(V3 p) { // Kammer, Zugang und Schlund, < 0 Hohlraum
	if (p.z < -262) return 60.f; const float d2 = distXY(p, kChasm); if (d2 > 60) return 60.f; const float nz = .9f * (vnoise3(p * .42f, 509) - .5f), big = vnoise3(p * .09f, 510) - .5f; float d = 60.f;
	if (p.z > 12.f) {
		const V3 e{(p.x - kChasm.x) / 10.f, (p.y - kChasm.y) / 9.2f, (p.z - 30.5f) / 9.f}; d = (len(e) - 1.f) * 9.f + nz; auto cap = [&](V3 a, V3 b, float r) { const V3 ab = b - a; return len(p - (a + ab * sat(dot(p - a, ab) / dot(ab, ab)))) - r; };
		d = smin(d, std::min(cap({126.6f, 9.5f, 29.8f}, {127.6f, 15.4f, 29.8f}, 2.15f), cap({127.6f, 15.4f, 29.8f}, {125.2f, 23.f, 29.8f}, 2.15f)) + nz * .4f, 1.4f); d = std::max(d, kChasm.z - p.z); }
	const float R = p.z > 26 ? kChasmHole : mix(kChasmHole, 7.f, smooth(26, 10, p.z)) + (kChasmR - 7.f) * smooth(10.f, -22.f, p.z) + 16.f * smooth(-184.f, -236.f, p.z); const float amp = smooth(26, 4, p.z); const float sh = std::max((d2 - R) * .92f + amp * (5.f * big + 1.6f * nz), p.z - 30.f); return std::min(d, sh);
}
float hollowField(V3 p) { const float m = mouth(p); if (p.z > -150) return -m; const float c = smin(m, cavern(p), 6.f); return -(p.y > 138 ? smin(c, throneField(p), 1.5f) : c); }

static Col rockMask(V3 p, V3 n) {
	const Column K = column(p.x, p.y); const bool innen = K.t <= 1.5f; const float fl = innen ? K.fl : hollowFloor(p.x, p.y), up = p.z - fl; Col m; m.r = 1.f - smooth(.58f, .80f, n.z); if (up > 14) m.r = std::max(m.r, smooth(.35f, .6f, vnoise(p.x * .2f, p.y * .2f, 511))); if (p.z > -190) m.r = 1; m.r = std::max(m.r, smooth(.74f, .90f, K.t + .12f * fbm(p.x * .05f, p.y * .05f, 2, 518))); m.g = up < 4 ? 1.f - smooth(1.f, 1.9f, (innen ? K.pd : pathDist(p.xy())) + .5f * fbm(p.x * .3f, p.y * .3f, 2, 512)) : 0.f; m.g = std::max(m.g, smooth(9.5f, 7.5f, distXY(p, kLanding)) * smooth(4, 2, up)); m.r *= 1 - m.g;
	m.r = std::max(m.r, up < 6 ? smooth(1.16f, 1.02f, lakeRim(p.x, p.y)) : 0.f); m.b = smooth(.38f, .60f, vnoise3(p * .035f, 513)) * smooth(-1.f, 6.f, up + (n.z < .5f ? 6 : 0)); float occ = 0; for (int k = 1; k <= 4; ++k) { const float q = float(k) * 1.6f; occ += std::max(0.f, q - std::max(0.f, hollowField(p + n * q))) / q; } m.a = clampf(1.f - occ * .2f, .22f, 1.f); return m;
}

// Leuchtpilz: Stiel, Hut mit hellem Rand und leuchtenden Lamellen
static void shroom(Kit& k, V3 at, float H, float R, Col cap, Col glow, bool col) {
	const float a = k.rng.range(0, kTau), lean = H * k.rng.range(.03f, .14f); const V3 top = at + V3{std::cos(a) * lean, std::sin(a) * lean, H}; const bool c0 = k.collide; k.collide = col; std::vector<V3> p; for (int i = 0; i <= 8; ++i) { const float t = float(i) / 8; p.push_back(mix(at - V3{0, 0, .3f + H * .02f}, top, t) - V3{std::cos(a), std::sin(a), 0} * (lean * .8f * t * (1 - t))); } const int S = R > 1 ? 28 : 9; Col stem = mix(cap, hex(0xd8d2e6), .55f);
	k.path(Mat::Plaster, p, R * .17f, R > 1 ? 14 : 6, stem, R * .10f); k.lathe(Mat::Plaster, top, {{R * .10f, -.02f * R}, {R * .97f, -.14f * R}, {R, -.08f * R}, {R * .92f, .08f * R}, {R * .72f, .24f * R}, {R * .42f, .36f * R}, {R * .15f, .41f * R}, {0, .42f * R}}, S, cap, {}, R > 1 ? 14 : 0); /* auf grossen Hueten kann man stehen */ k.collide = false;
	Col g = glow; g.a = 1; k.lathe(Mat::Crystal, top, {{R * .97f, -.145f * R}, {R * .55f, -.10f * R}, {R * .11f, -.04f * R}}, S, g); if (R > 1) { for (int i = 0; i < 26; ++i) { const float b = kTau * float(i) / 26; const V3 d{std::cos(b), std::sin(b), 0}; k.path(Mat::Crystal, {top + d * (R * .12f) - V3{0, 0, .07f * R}, top + d * (R * .55f) - V3{0, 0, .15f * R}, top + d * (R * .95f) - V3{0, 0, .16f * R}}, .018f * R, 4, g, .008f * R); } for (int i = 0; i < 12; ++i) { const float b = k.rng.range(0, kTau), q = R * k.rng.range(.2f, .8f), h = R * .42f * std::sqrt(std::max(0.f, 1 - sqr(q / R))) - .03f * R; k.sphere(Mat::Glow, top + V3{std::cos(b) * q, std::sin(b) * q, h}, V3{1, 1, .45f} * (R * k.rng.range(.025f, .06f)), 8, mix(glow, hex(0xffffff), .3f)); } } k.collide = c0;
}
static const Col kCyan = hex(0x4fe0e8), kViolet = hex(0x9a5cff), kRose = hex(0xff5c9a), kIndigo = hex(0x3c4a8c), kNight = hex(0x2c2744);

// Platz fuer neues Gruen in Umbrael: abseits der Wege, Haeuser, des Schwarzen Sees und der Ankunft. boden: Fels unter dem Punkt, false wo keiner ist oder die Decke zu tief haengt
bool tiefeFrei(float x, float y, float m) { return !(folkSite(Realm::Deep, x, y, m) || hollowRim(x, y) > .93f || (y > 138 && throneWayDist({x, y}) < 1.4f + m) || pathDist({x, y}) < 1.35f + m || lakeRim(x, y) < 1.05f + m * .03f || distXY({x, y, 0}, kLanding) < 8.7f + m); }
bool tiefeBoden(float x, float y, float& z) { V3 q{x, y, hollowFloor(x, y)}; const float z0 = q.z; for (int k = 0; k < 4; ++k) q.z -= hollowField(q) * 1.15f; z = q.z; return !(std::fabs(q.z - z0) > 2.4f || std::fabs(hollowField(q)) > .12f || hollowField(q + V3{0, 0, 1.6f}) < .9f); }

static void hollowPlants(World& w) {
	const uint16_t P0 = uint16_t(w.protos.size()); auto proto = [&](Geo g, const char* id) { g.id = id; w.protos.push_back(std::move(g)); };
	auto cluster = [](uint32_t seed, Col cap, Col glow, int n, float h) { Geo g; Kit k(g, {}, seed); k.collide = false; for (int i = 0; i < n; ++i) { const float a = k.rng.range(0, kTau), d = i ? k.rng.range(.10f, .34f) : 0.f, s = h * k.rng.range(.45f, 1.f); shroom(k, {std::cos(a) * d, std::sin(a) * d, 0}, s, s * k.rng.range(.28f, .42f), k.vary(cap, .1f), glow, false); } return g; };
	auto fern = [](uint32_t seed, Col lo, Col hi, Col tip) { Geo g; Kit k(g, {}, seed); k.collide = false; Mesh& M = g[Mat::Grass]; for (int i = 0; i < 11; ++i) { const float a = kTau * float(i) / 11 + k.rng.range(-.25f, .25f), L = k.rng.range(.55f, 1.05f), lift = k.rng.range(.8f, 1.5f), wd = L * .075f; const V3 d{std::cos(a), std::sin(a), 0}, sd{-d.y, d.x, 0}; const uint32_t b = uint32_t(M.v.size()); V3 q; const int N = 7; for (int j = 0; j <= N; ++j) { const float t = float(j) / N; q = d * (L * (.12f + .88f * t)) + V3{0, 0, L * lift * (t - .82f * t * t) - .03f}; Col c = mix(lo, hi, t * t); c.a = t * .5f; const float x = wd * std::sin(kPi * mix(.14f, .97f, std::pow(t, .8f))); const V3 n = norm(V3{0, 0, 1} - d * .35f); for (float e : {-1.f, 0.f, 1.f}) M.add({q + sd * (e * x) + V3{0, 0, std::fabs(e) * x * .35f}, n + sd * (e * -.4f), e * .5f + .5f, t, e == 0 ? c * .7f : c}); } for (uint32_t j = 0; j < uint32_t(N); ++j) for (uint32_t e = 0; e < 2; ++e) { const uint32_t o = b + j * 3 + e; M.quad(o, o + 1, o + 4, o + 3); } k.sphere(Mat::Glow, q, V3{1, 1, 1} * .02f, 6, tip); } return g; }; // breite, gebogene Blaetter mit leuchtender Spitze
	auto reed = [](uint32_t seed, Col lo, Col hi, Col tip) { Geo g = tuft(seed, 9, .85f, lo, hi, {}, 0); Kit k(g, {}, seed); k.collide = false; for (int i = 0; i < 4; ++i) { const float a = k.rng.range(0, kTau), d = k.rng.range(.04f, .22f), h = k.rng.range(.55f, 1.05f); const V3 b{std::cos(a) * d, std::sin(a) * d, 0}, t = b + V3{std::cos(a) * h * .22f, std::sin(a) * h * .22f, h}; k.path(Mat::Glow, {b, mix(b, t, .55f) + V3{0, 0, .05f}, t}, .005f, 4, mix(tip, kNight, .55f), .003f); k.sphere(Mat::Glow, t, {.022f, .022f, .05f}, 6, tip); } return g; };
	proto(cluster(521, hex(0x34406e), kCyan, 6, .5f), "tiefe.pilz1"); proto(cluster(522, hex(0x5a3270), kViolet, 5, .72f), "tiefe.pilz2"); proto(cluster(523, hex(0x6e2f4e), kRose, 4, .38f), "tiefe.pilz3"); proto(fern(524, hex(0x15242e), hex(0x2f6a70), kCyan), "tiefe.farn1"); proto(fern(525, hex(0x1c1830), hex(0x584a8c), kViolet), "tiefe.farn2");
	proto(tuft(526, 13, .42f, hex(0x101b26), hex(0x2f5a66), {}, 0), "tiefe.gras1"); proto(tuft(527, 11, .55f, hex(0x14142a), hex(0x4a4a86), {}, 0), "tiefe.gras2"); proto(reed(528, hex(0x101b26), hex(0x2f5a66), kCyan), "tiefe.gras3"); proto(reed(529, hex(0x14142a), hex(0x4a4a86), kViolet), "tiefe.gras4");
	Rng r(5301); auto flatAt = [&](float x, float y, float e, float lim) { return std::fabs(hollowFloor(x + e, y) - hollowFloor(x - e, y)) + std::fabs(hollowFloor(x, y + e) - hollowFloor(x, y - e)) < e * lim; };
	auto put = [&](std::vector<Inst>& to, uint16_t p, float x, float y, float s, float sink) { V3 q{x, y, hollowFloor(x, y)}; const float z = q.z; for (int k = 0; k < 4; ++k) q.z -= hollowField(q) * 1.15f; if (std::fabs(q.z - z) > 2.4f || std::fabs(hollowField(q)) > .12f || hollowField(q + V3{0, 0, 1.6f}) < .9f) return false; to.push_back({uint16_t(P0 + p), {q - V3{0, 0, sink}, qYaw(r.range(0, kTau))}, s, {}}); return true; }; // auf den Fels setzen, nicht auf die gedachte Bodenlinie
	for (int n = 0; n < 5200; ++n) { const float x = kDeepCore.x + r.range(-1, 1) * kDeepRX, y = kDeepCore.y + r.range(-1, 1) * kDeepRY; if (folkSite(Realm::Deep, x, y, .3f) || hollowRim(x, y) > .96f || pathDist({x, y}) < 1.7f || lakeRim(x, y) < 1.06f || distXY({x, y, 0}, kLanding) < 9.5f || !flatAt(x, y, .8f, 1.3f)) continue; const float f = fbm(x * .03f, y * .03f, 2, 514), g = fbm(x * .025f, y * .025f, 2, 515), q = r.f(); if (f < -.05f && q < .7f) continue; put(w.inst, uint16_t(q < .30f ? 3 : q < .5f ? 4 : g > .05f ? 1 : g > -.12f ? 0 : 2), x, y, r.range(.8f, 1.9f), .04f); }
	for (int n = 0; n < 46000; ++n) { const float x = kDeepCore.x + r.range(-1, 1) * kDeepRX, y = kDeepCore.y + r.range(-1, 1) * kDeepRY; if (folkSite(Realm::Deep, x, y, 0) || hollowRim(x, y) > .92f || (y > 138 && throneWayDist({x, y}) < 1.4f) || pathDist({x, y}) < 1.25f || lakeRim(x, y) < 1.04f || distXY({x, y, 0}, kLanding) < 8.5f) continue; const float f = fbm(x * .045f, y * .045f, 2, 516), g = fbm(x * .02f, y * .02f, 2, 517); if (f < -.12f || !flatAt(x, y, .6f, 1.4f)) continue; const float q = r.f(); if (put(w.grass, uint16_t(g > .02f ? (q < .72f ? 5 : 7) : (q < .72f ? 6 : 8)), x, y, r.range(.8f, 1.5f), .03f)) { const float t = r.range(.85f, 1.15f); w.grass.back().tint = {t, t, t, 1}; } }
	const auto clear = [](const Inst& q) { return realmAt(q.x.p) == Realm::Deep && lotSite(Realm::Deep, q.x.p.x, q.x.p.y, .4f); }; std::erase_if(w.inst, clear); std::erase_if(w.grass, [](const Inst& q) { return realmAt(q.x.p) == Realm::Deep && lotBare(Realm::Deep, q.x.p.x, q.x.p.y); }); // Grundstueck: erst zuletzt, das uebrige Gruen bleibt gleich
}

void buildHollow(World& w) {
	{ Geo& g = w.geo("tiefe.fels"); NetSpec s; s.lo = {-12, -92, -436}; s.hi = {312, 212, -150}; s.cell = 2.f; s.lip = 1.9f; nets(g, Mat::Rock, s, hollowField, rockMask); }
	{ Geo& g = w.geo("tiefe.schlund"); NetSpec s; s.lo = {kChasm.x - 26, kChasm.y - 26, -154.f}; s.hi = {kChasm.x + 26, kChasm.y + 26, 13.2f}; s.cell = 1.1f; s.lip = 1.9f; nets(g, Mat::Rock, s, hollowField, rockMask); }
	Geo& g = w.geo("tiefe.beiwerk"); Kit k(g, {}, 541); auto glow = [](Col c, float a) { c.a = a; return c; }; auto floorAt = [&](float x, float y) { return V3{x, y, hollowFloor(x, y)}; };
	// Kristallkammer: Gruppen an den Waenden, Rand des Schlunds
	{ static const float as[] = {.35f, 1.15f, 1.9f, 2.75f, 3.5f, 5.9f}; for (float a : as) { const V3 d{std::cos(a), std::sin(a), 0}; crystals(k, kChasm + d * V3{8.4f, 7.7f, 0} - V3{0, 0, .15f}, norm(V3{0, 0, 1} - d * .45f), k.rng.range(1.4f, 2.6f), 7, glow(k.vary(kViolet, .12f), .9f)); } for (int i = 0; i < 9; ++i) { const float a = kTau * float(i) / 9 + .2f; const V3 d{std::cos(a), std::sin(a), 0}; crystals(k, kChasm + d * V3{5.f, 4.6f, 0} + V3{0, 0, 8.f - .3f * float(i % 3)}, {d.x * -.2f, d.y * -.2f, -1}, k.rng.range(.9f, 1.8f), 5, glow(kViolet, .7f)); } w.lights.push_back({kChasm + V3{5.6f, 3.4f, 2.2f}, hex(0xa070ff), 12, .9f, false}); w.lights.push_back({kChasm + V3{-5.8f, -2.f, 2.2f}, hex(0xa070ff), 12, .9f, false}); }
	// Kristalle im Schlund: sie zeigen im Fallen den Weg
	for (int i = 0; i < 44; ++i) { const float z = 6.f - 4.7f * float(i), a = float(i) * 2.4f; const V3 d{std::cos(a), std::sin(a), 0}; V3 p{kChasm.x, kChasm.y, z}; int n = 0; while (hollowField(p) > .1f && n++ < 200) p += d * std::max(.1f, hollowField(p) * .5f); if (n > 199) continue; crystals(k, p + d * .3f, norm(-d + V3{0, 0, .5f}), k.rng.range(1.6f, 3.6f), 6, glow(i % 3 ? kViolet : kCyan, 1.f)); if (i % 4 == 1) w.lights.push_back({p - d * 2.6f, i % 3 ? hex(0x9a62ff) : hex(0x58d8f0), 18, 1.f, false}); }
	// Kristallfelder, Leuchtwald, Ufer
	Rng& r = k.rng; auto field = [&](V2 c, float R, int n, Col col, float lo, float hi) { for (int i = 0; i < n; ++i) { const float a = r.range(0, kTau), d = R * std::sqrt(r.f()); const V2 q{c.x + std::cos(a) * d, c.y + std::sin(a) * d}; const float s = r.range(lo, hi) * (i % 7 == 0 ? 1.9f : 1.f); if (folkSite(Realm::Deep, q.x, q.y, .4f + s * .3f) || pathDist(q) < 2.2f + s * .5f || hollowRim(q.x, q.y) > .98f || lakeRim(q.x, q.y) < 1.06f) continue; const V3 lean{r.range(-.35f, .35f), r.range(-.35f, .35f), 1}; Geo away; Kit spare(away, {}, 1); const bool shut = q.y > 138 && throneWayDist(q) < 3.4f + s * .6f; if (shut) spare.rng = k.rng; Kit& to = shut ? spare : k; /* am Weg zur Halle bleibt es frei, der Wuerfel rollt trotzdem weiter */ crystals(to, floorAt(q.x, q.y) - V3{0, 0, .4f}, norm(lean), s, 6, glow(to.vary(col, .1f), 1.f)); if (shut) { k.rng = spare.rng; continue; } if (i % 5 == 0) w.lights.push_back({floorAt(q.x, q.y) + V3{0, 0, s * .7f + 1.4f}, mix(col, hex(0xffffff), .15f), 9.f + 3.4f * s, .5f + .13f * s, false}); } };
	field({52, 66}, 30, 40, kViolet, 1.6f, 4.6f); field({84, 40}, 14, 12, kViolet, 1.f, 2.6f); field({236, 46}, 22, 20, kCyan, 1.2f, 3.4f); field({146, 150}, 20, 16, kRose, 1.f, 3.f); field({121, 29.5f}, 26, 16, kViolet, .8f, 2.f);
	{ std::vector<V2> at; for (int n = 0; n < 4000 && at.size() < 38; ++n) { const V2 q{124 + r.range(-34, 34), 100 + r.range(-34, 34)}; const float H = r.range(3.2f, 10.f); if (folkSite(Realm::Deep, q.x, q.y, 1.5f) || pathDist(q) < 2.4f || lakeRim(q.x, q.y) < 1.15f || hollowRim(q.x, q.y) > .86f || std::fabs(hollowFloor(q.x + 1, q.y) - hollowFloor(q.x - 1, q.y)) > 1.6f) continue; bool ok = true; for (V2 e : at) ok &= len(e - q) > 5.6f; if (!ok || hollowField(floorAt(q.x, q.y) + V3{0, 0, 3.f}) < 2.f) continue; const Col gl = at.size() % 3 == 0 ? kViolet : kCyan; shroom(k, floorAt(q.x, q.y), H, H * r.range(.34f, .50f), k.vary(at.size() % 3 == 0 ? hex(0x5c3478) : hex(0x32507c), .1f), gl, true); if (at.size() % 3 == 0) w.lights.push_back({floorAt(q.x, q.y) + V3{0, 0, H * .72f}, mix(gl, hex(0xffffff), .1f), 15, .9f, false}); at.push_back(q); } }
	for (const Floater& f : bones().f) { crystals(k, f.c - V3{0, 0, f.r.z * .9f}, {0, 0, -1}, f.r.z * .9f, 7, glow(kCyan, 1.f)); w.lights.push_back({f.c - V3{0, 0, f.r.z * 1.9f}, hex(0x58d8f0), 24, .8f, false}); }
	for (const auto& l : hollowPaths()) for (size_t i = 0; i + 1 < l.size(); ++i) { const V2 a = l[i], b = l[i + 1], d = (b - a) * (1 / len(b - a)), s{-d.y, d.x}; const float L = len(b - a); for (float t = 4; t < L; t += 9.5f) { const float e = (int(t) & 1) ? 1.9f : -1.9f; const V2 q = a + d * t + s * e; if (distXY({q.x, q.y, 0}, kLanding) < 9 || lakeRim(q.x, q.y) < 1.03f || folkSite(Realm::Deep, q.x, q.y, 0)) continue; crystals(k, floorAt(q.x, q.y) - V3{0, 0, .1f}, {0, 0, 1}, .55f, 4, glow(kCyan, .9f)); } } // kleine Wegzeichen aus Kristall
	{ Mesh& W = w.sheet("tiefe.wasser", false); const int S = 72, N = 10; for (int j = 0; j <= N; ++j) for (int i = 0; i <= S; ++i) { const float a = kTau * float(i) / S, t = float(j) / N, R = kBlackLakeR * 1.13f * (1 + .10f * std::sin(a * 3 + 2) + .07f * std::sin(a * 5 + 1)) * t; W.add({kBlackLake + V3{std::cos(a) * R, std::sin(a) * R, 0}, {0, 0, 1}, std::cos(a) * R, std::sin(a) * R, {0, t, 1, 1}}); } for (uint32_t j = 0; j < uint32_t(N); ++j) for (uint32_t i = 0; i < uint32_t(S); ++i) { const uint32_t q = j * uint32_t(S + 1) + i; W.quad(q, q + uint32_t(S) + 1, q + uint32_t(S) + 2, q + 1); } }
	hollowPlants(w); buildThrone(w);
}

void deepWorks(World& w, const Facts& f, Kit& k) { // die Sperre in der Grotte: stumpf, seit der fuenften Glocke gluehend, zuletzt offen
	const bool open = f.has("umbrael.offen"), lit = f.has("glocke.5"); const float gl = open ? 1.f : lit ? .95f : .16f; Rng r(551); Col c = mix(kViolet, hex(0x4a4660), lit || open ? 0.f : .55f); c.a = gl; const V3 along = norm(V3{-.12f, 1, 0}), side{-along.y, along.x, 0};
	for (int i = 0; i < 26; ++i) { const float u = r.range(-1, 1), h = r.f(); if (open && std::fabs(u) < .78f) continue; const bool hang = i % 4 == 3; const V3 p = kCrystalGate + side * (u * 1.9f) + along * r.range(-.45f, .45f) + V3{0, 0, hang ? 4.0f : -.15f}; crystal(k, p, norm(V3{0, 0, hang ? -1.f : 1.f} + side * (u * -.12f + r.range(-.2f, .2f)) + along * r.range(-.25f, .25f)), (open ? .8f : 2.6f + 1.5f * h) * (hang ? .7f : 1.f), .20f + .16f * h, c); }
	if (!open) { k.colBox(kCrystalGate + V3{0, 0, 2.f}, {2.6f, .45f, 2.4f}, Mat::Crystal, qYaw(yawOf(side))); if (lit) w.lights.push_back({kCrystalGate + V3{0, 0, 1.6f} - along * 1.6f, hex(0xa070ff), 10, .50f, false}); }
}
void deepWater(V3 p, WaterHit& o) { if (p.z > kBlackLake.z - 12 && p.z < kBlackLake.z + .3f && lakeRim(p.x, p.y) < 1.13f) { o.z = kBlackLake.z; o.in = p.z < o.z; o.id = "schwarzersee"; } }
void deepDrafts(const Facts& f, std::vector<Updraft>& out) {
	if (!f.has("umbrael.offen")) return; Updraft up{"schlundwind", kLanding + V3{0, 0, .5f}, {kChasm.x, kChasm.y, 43.f}, 5.2f, 15.f, true, 1.9f}; up.who = 1; out.push_back(up); // traegt nur den offenen Gleiter
	Updraft soft{"schlundkissen", kLanding - V3{0, 0, 2.f}, kLanding + V3{0, 0, 46.f}, 26.f, 14.f, true, 0}; soft.who = 2; out.push_back(soft); // faengt den freien Fall ab
}
} // namespace aether
