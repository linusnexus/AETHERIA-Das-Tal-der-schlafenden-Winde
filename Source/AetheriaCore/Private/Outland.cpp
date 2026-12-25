#include "Aether/Outland.h"
#include "Aether/Layout.h"

namespace aether {
// ------------------------------------------------------------------ Gebiete
const LandDef& landDef(Land l) {
	static const LandDef d[kLands] = {
		{"tal", "Lärchenfall", {0, 0}, 22, 1, 10, "Lärchenfall"},
		{"nebel", "Nebelwald", {-640, 560}, 44, 6, 14, "Heimholz"},
		{"kueste", "Versunkene Küste", {-820, -20}, 13, 10, 20, "Ebbe"},
		{"gras", "Grasmeer", {-600, -620}, 30, 14, 24, "Windhalm"},
		{"dorn", "Dornenwald", {20, -820}, 40, 20, 30, "Rosenried"},
		{"glas", "Glasgrat", {600, 640}, 120, 30, 40, "Siebenwimpel"},
		{"frost", "Frostgipfel", {-40, 820}, 100, 36, 46, "Winterruh"},
		{"asche", "Aschelande", {760, 40}, 78, 44, 54, "Aschbrunn"},
		{"uhr", "Wüste der Uhren", {640, -600}, 60, 50, 62, "Stundenbrunn"},
	};
	return d[std::min(size_t(l), kLands - 1)];
}
static float passR(float ang) { return 340.f + 62.f * std::exp(-sqr(wrapPi(ang - rad(140.f)) / rad(13.f))); } // am Nordwestpass gehoert der Kessel des Muehlsteins noch zum Tal
float landEdge(float a) { return 1186.f + 14.f * std::sin(a * 5 + 2) + 9.f * std::sin(a * 9 + .7f) + 5.f * std::sin(a * 17 + 1.3f); }
void landMix(float x, float y, float w[kLands]) {
	const float r = std::sqrt(x * x + y * y), wx = x + 40.f * fbm(x * .0052f, y * .0052f, 2, 301), wy = y + 40.f * fbm(x * .0052f + 9.f, y * .0052f, 2, 302); float d[kLands], a = 1e9f, b = 1e9f;
	for (size_t k = 1; k < kLands; ++k) { const V2 m = landDef(Land(k)).mid; d[k] = len(V2{wx - m.x, wy - m.y}); if (d[k] < a) { b = a; a = d[k]; } else b = std::min(b, d[k]); }
	const float pr = passR(std::atan2(y, x)); w[0] = 1.f - smooth(pr - 40.f, pr + 40.f, r); float s = 0;
	for (size_t k = 1; k < kLands; ++k) { w[k] = smooth(-38.f, 38.f, ((d[k] > a ? a : b) - d[k]) * .5f); s += w[k]; }
	for (size_t k = 1; k < kLands; ++k) w[k] *= (1.f - w[0]) / s;
}
Land landAt(float x, float y) { float w[kLands]; landMix(x, y, w); size_t b = 0; for (size_t k = 1; k < kLands; ++k) if (w[k] > w[b]) b = k; return Land(b); }

// ------------------------------------------------------------------ Vorlaeufige Form: Grundhoehen und Wellen, die eigenen Formen je Gebiet folgen
static float shore(float x, float y) { // Meter landeinwaerts, negativ im Meer
	const float s = x + 862.f - 110.f * std::exp(-sqr((y - 285.f) / 75.f)) + 70.f * std::exp(-sqr((y + 205.f) / 60.f)) + 260.f * smooth(430, 640, y) + 240.f * smooth(-440, -640, y) + 30.f * std::sin(y / 95.f + 1.f) + 18.f * fbm(x * .02f, y * .02f, 2, 311); return s;
}
static float rawLand(float x, float y) {
	float w[kLands]; landMix(x, y, w); const float r = std::sqrt(x * x + y * y), a = std::atan2(y, x);
	static const float amp[kLands] = {0, 8, 3, 7, 9, 22, 26, 12, 9}; float base = 0, am = 0; for (size_t k = 1; k < kLands; ++k) { base += w[k] * landDef(Land(k)).base; am += w[k] * amp[k]; } const float s = std::max(1e-3f, 1.f - w[0]); base /= s; am /= s;
	static const float ring[18] = {80, 83, 98, 101, 107, 110, 83, 64, 34, 6, 18, 73, 93, 92, 100, 118, 105, 80}; // natuerliche Hoehe des Tals bei r = 300, je 20 Grad
	const float g = (a < 0 ? a + kTau : a) / kTau * 18.f; const int i = int(g) % 18; const float R = mix(ring[i], ring[(i + 1) % 18], g - std::floor(g));
	float H = mix(R, base + 2.f * am * fbm(x * .006f, y * .006f, 4, 303) + 1.2f * fbm(x * .05f, y * .05f, 2, 305), smooth(300, 450, r)); H = std::max(H, 11.f + .9f * fbm(x * .03f, y * .03f, 2, 306));
	const float sh = shore(x, y); if (sh < 70.f) H = mix(std::max(-4.f, kSeaZ + sh * .05f), H, smooth(-4.f, 70.f, sh));
	return H;
}

// ------------------------------------------------------------------ Plaetze
struct Spot0 { const char* id; const char* kind; float x, y, r; Land land; };
static const Spot0 kSpots[] = {
	{"mahlgast", "arena", -270, 226, 26, Land::Tal}, {"tal.rast1", "rast", -300, 192, 4, Land::Tal},
	{"tor.nebel", "tor", -310, 260, 9, Land::Nebel}, {"tor.kueste", "tor", -302, 53, 9, Land::Kueste}, {"tor.kueste.sued", "tor", -290, -106, 9, Land::Kueste}, {"tor.gras", "tor", -412, -180, 9, Land::Gras}, {"tor.dorn", "tor", 0, -318, 9, Land::Dorn}, {"tor.frost", "tor", 0, 318, 9, Land::Frost}, {"tor.asche", "tor", 308, -83, 9, Land::Asche}, {"tor.glas", "tor", 500, 232, 9, Land::Glas}, {"tor.uhr", "tor", 560, -235, 9, Land::Uhr},
	{"dorf.nebel", "dorf", -435, 352, 55, Land::Nebel}, {"saeumer", "arena", -367, 524, 24, Land::Nebel}, {"eldorn", "arena", -596, 518, 36, Land::Nebel}, {"velune", "arena", -883, 490, 32, Land::Nebel}, {"heimweh", "arena", -511, 679, 40, Land::Nebel},
	{"nebel.lager1", "lager", -264, 364, 14, Land::Nebel}, {"nebel.lager2", "lager", -609, 324, 14, Land::Nebel}, {"nebel.lager3", "lager", -740, 643, 14, Land::Nebel}, {"nebel.lager4", "lager", -546, 873, 14, Land::Nebel}, {"nebel.riss", "riss", -743, 797, 12, Land::Nebel},
	{"nebel.rast1", "rast", -405, 455, 4, Land::Nebel}, {"nebel.rast2", "rast", -600, 440, 4, Land::Nebel}, {"nebel.rast3", "rast", -815, 528, 4, Land::Nebel}, {"nebel.rast4", "rast", -550, 607, 4, Land::Nebel},
	{"dorf.kueste", "dorf", -760, -13, 55, Land::Kueste}, {"ormund", "arena", -941, 132, 40, Land::Kueste}, {"glimmrachen", "arena", -752, 274, 40, Land::Kueste}, {"thalassa", "arena", -935, -216, 44, Land::Kueste},
	{"kueste.lager1", "lager", -419, 97, 14, Land::Kueste}, {"kueste.lager2", "lager", -427, -106, 14, Land::Kueste}, {"kueste.lager3", "lager", -589, 41, 14, Land::Kueste}, {"kueste.lager4", "lager", -643, -148, 14, Land::Kueste}, {"kueste.riss", "riss", -742, -300, 12, Land::Kueste},
	{"kueste.rast1", "rast", -858, 118, 4, Land::Kueste}, {"kueste.rast2", "rast", -690, 232, 4, Land::Kueste}, {"kueste.rast3", "rast", -862, -190, 4, Land::Kueste},
	{"dorf.gras", "dorf", -453, -453, 55, Land::Gras}, {"halmar", "arena", -678, -424, 44, Land::Gras}, {"hortulan", "arena", -345, -598, 28, Land::Gras}, {"strohkoenig", "arena", -762, -663, 36, Land::Gras},
	{"gras.lager1", "lager", -386, -232, 14, Land::Gras}, {"gras.lager2", "lager", -270, -385, 14, Land::Gras}, {"gras.lager3", "lager", -541, -668, 14, Land::Gras}, {"gras.lager4", "lager", -495, -857, 14, Land::Gras}, {"gras.riss", "riss", -866, -480, 12, Land::Gras},
	{"gras.rast1", "rast", -372, -535, 4, Land::Gras}, {"gras.rast2", "rast", -600, -436, 4, Land::Gras}, {"gras.rast3", "rast", -700, -630, 4, Land::Gras},
	{"dorf.dorn", "dorf", 29, -559, 55, Land::Dorn}, {"unk", "arena", -160, -640, 36, Land::Dorn}, {"hecke", "arena", 189, -705, 32, Land::Dorn}, {"ysra", "arena", 152, -958, 44, Land::Dorn},
	{"dorn.lager1", "lager", -94, -440, 14, Land::Dorn}, {"dorn.lager2", "lager", 169, -492, 14, Land::Dorn}, {"dorn.lager3", "lager", 0, -790, 14, Land::Dorn}, {"dorn.lager4", "lager", -141, -1000, 14, Land::Dorn}, {"dorn.riss", "riss", -266, -818, 12, Land::Dorn},
	{"dorn.rast1", "rast", -100, -608, 4, Land::Dorn}, {"dorn.rast2", "rast", 150, -640, 4, Land::Dorn}, {"dorn.rast3", "rast", 112, -888, 4, Land::Dorn},
	{"dorf.glas", "dorf", 468, 436, 55, Land::Glas}, {"trommler", "arena", 665, 368, 40, Land::Glas}, {"siebenschnur", "arena", 546, 651, 46, Land::Glas}, {"skerrin", "arena", 777, 676, 38, Land::Glas},
	{"glas.lager1", "lager", 403, 261, 14, Land::Glas}, {"glas.lager2", "lager", 254, 477, 14, Land::Glas}, {"glas.lager3", "lager", 772, 501, 14, Land::Glas}, {"glas.lager4", "lager", 352, 662, 14, Land::Glas}, {"glas.riss", "riss", 535, 857, 12, Land::Glas},
	{"glas.rast1", "rast", 598, 392, 4, Land::Glas}, {"glas.rast2", "rast", 520, 575, 4, Land::Glas}, {"glas.rast3", "rast", 742, 604, 4, Land::Glas},
	{"dorf.frost", "dorf", 31, 589, 55, Land::Frost}, {"reif", "arena", -157, 682, 44, Land::Frost}, {"frostine", "arena", 132, 748, 28, Land::Frost}, {"firnvater", "arena", -103, 985, 48, Land::Frost},
	{"frost.lager1", "lager", -61, 436, 14, Land::Frost}, {"frost.lager2", "lager", 98, 460, 14, Land::Frost}, {"frost.lager3", "lager", -15, 850, 14, Land::Frost}, {"frost.lager4", "lager", -308, 803, 14, Land::Frost}, {"frost.riss", "riss", 187, 962, 12, Land::Frost},
	{"frost.rast1", "rast", -100, 628, 4, Land::Frost}, {"frost.rast2", "rast", 98, 690, 4, Land::Frost}, {"frost.rast3", "rast", -68, 914, 4, Land::Frost},
	{"dorf.asche", "dorf", 594, 84, 55, Land::Asche}, {"schlacke", "arena", 794, -97, 48, Land::Asche}, {"aschenbraut", "arena", 708, 216, 28, Land::Asche}, {"vharok", "arena", 978, 68, 48, Land::Asche},
	{"asche.lager1", "lager", 448, -47, 14, Land::Asche}, {"asche.lager2", "lager", 618, -166, 14, Land::Asche}, {"asche.lager3", "lager", 782, 110, 14, Land::Asche}, {"asche.lager4", "lager", 980, -244, 14, Land::Asche}, {"asche.riss", "riss", 908, 278, 12, Land::Asche},
	{"asche.rast1", "rast", 722, -72, 4, Land::Asche}, {"asche.rast2", "rast", 672, 158, 4, Land::Asche}, {"asche.rast3", "rast", 898, 78, 4, Land::Asche},
	{"dorf.uhr", "dorf", 567, -443, 55, Land::Uhr}, {"zeigerstich", "arena", 373, -495, 45, Land::Uhr}, {"sandmann", "arena", 787, -436, 36, Land::Uhr}, {"orun", "arena", 812, -681, 46, Land::Uhr},
	{"uhr.lager1", "lager", 390, -263, 14, Land::Uhr}, {"uhr.lager2", "lager", 629, -307, 14, Land::Uhr}, {"uhr.lager3", "lager", 569, -632, 14, Land::Uhr}, {"uhr.lager4", "lager", 574, -819, 14, Land::Uhr}, {"uhr.riss", "riss", 363, -713, 12, Land::Uhr},
	{"uhr.rast1", "rast", 445, -470, 4, Land::Uhr}, {"uhr.rast2", "rast", 714, -452, 4, Land::Uhr}, {"uhr.rast3", "rast", 752, -628, 4, Land::Uhr},
	{"stein.nebel", "stein", -300, 262, 2, Land::Nebel}, {"stein.kueste", "stein", -300, 64, 2, Land::Kueste}, {"stein.kueste.sued", "stein", -288, -118, 2, Land::Kueste}, {"stein.gras", "stein", -414, -168, 2, Land::Gras}, {"stein.dorn", "stein", 10, -314, 2, Land::Dorn}, {"stein.frost", "stein", 10, 314, 2, Land::Frost}, {"stein.asche", "stein", 304, -72, 2, Land::Asche}, {"stein.glas", "stein", 492, 224, 2, Land::Glas}, {"stein.uhr", "stein", 566, -224, 2, Land::Uhr},
};
struct Road { std::initializer_list<const char*> via; float w; };
static const Road kRoads[] = {
	{{"mahlgast", "tor.nebel", "dorf.nebel", "nebel.rast1", "saeumer"}, 1.8f}, {{"tor.nebel", "nebel.lager1"}, 1.3f}, {{"dorf.nebel", "nebel.lager2", "nebel.rast2", "eldorn", "nebel.rast4", "heimweh", "nebel.lager4"}, 1.6f}, {{"eldorn", "nebel.lager3", "nebel.rast3", "velune"}, 1.4f}, {{"nebel.lager3", "nebel.riss"}, 1.2f},
	{{"tor.kueste", "kueste.lager1", "kueste.lager3", "dorf.kueste", "kueste.rast1", "ormund"}, 1.8f}, {{"tor.kueste.sued", "kueste.lager2", "kueste.lager4", "dorf.kueste"}, 1.6f}, {{"kueste.lager3", "kueste.rast2", "glimmrachen"}, 1.4f}, {{"dorf.kueste", "kueste.rast3", "thalassa"}, 1.6f}, {{"kueste.lager4", "kueste.riss"}, 1.2f}, {{"nebel.lager2", "glimmrachen"}, 1.4f},
	{{"kueste.lager2", "tor.gras", "gras.lager1", "dorf.gras", "gras.rast2", "halmar", "gras.riss"}, 1.7f}, {{"dorf.gras", "gras.rast1", "hortulan"}, 1.5f}, {{"dorf.gras", "gras.lager3", "gras.rast3", "strohkoenig"}, 1.5f}, {{"gras.lager3", "gras.lager4"}, 1.2f}, {{"dorf.gras", "gras.lager2", "dorn.lager1"}, 1.5f}, {{"kueste.riss", "halmar"}, 1.2f},
	{{"tor.dorn", "dorn.lager1", "dorf.dorn", "dorn.rast1", "unk", "dorn.riss", "gras.lager4"}, 1.7f}, {{"dorf.dorn", "dorn.lager2", "dorn.rast2", "hecke"}, 1.5f}, {{"dorf.dorn", "dorn.lager3", "dorn.rast3", "ysra"}, 1.5f}, {{"dorn.lager3", "dorn.lager4"}, 1.2f}, {{"hecke", "uhr.riss"}, 1.3f},
	{{"tor.asche", "asche.lager1", "dorf.asche", "asche.rast1", "schlacke", "asche.lager4"}, 1.8f}, {{"dorf.asche", "asche.rast2", "aschenbraut", "asche.riss"}, 1.5f}, {{"dorf.asche", "asche.lager3", "asche.rast3", "vharok"}, 1.6f},
	{{"dorf.asche", "tor.glas", "glas.lager1", "dorf.glas", "glas.rast1", "trommler", "glas.lager3", "glas.rast3", "skerrin"}, 1.6f}, {{"dorf.glas", "glas.rast2", "siebenschnur", "glas.riss"}, 1.4f}, {{"dorf.glas", "glas.lager2", "glas.lager4"}, 1.3f}, {{"glas.lager2", "frost.lager2"}, 1.4f},
	{{"tor.frost", "frost.lager1", "dorf.frost", "frost.rast1", "reif", "frost.lager4", "nebel.lager4"}, 1.7f}, {{"frost.lager2", "dorf.frost", "frost.rast2", "frostine", "frost.riss"}, 1.5f}, {{"dorf.frost", "frost.lager3", "frost.rast3", "firnvater"}, 1.5f},
	{{"dorf.asche", "asche.lager2", "tor.uhr", "uhr.lager2", "dorf.uhr", "uhr.rast1", "zeigerstich", "uhr.lager1"}, 1.7f}, {{"dorf.uhr", "uhr.rast2", "sandmann"}, 1.5f}, {{"dorf.uhr", "uhr.lager3", "uhr.rast3", "orun"}, 1.5f}, {{"uhr.lager3", "uhr.lager4"}, 1.2f}, {{"zeigerstich", "uhr.riss"}, 1.2f},
};
const std::vector<LandSite>& landSites() {
	static const std::vector<LandSite> v = [] {
		std::vector<LandSite> o; for (const Spot0& s : kSpots) { float z = 0; for (int i = 0; i < 9; ++i) z += rawLand(s.x + float(i % 3 - 1) * s.r * .6f, s.y + float(i / 3 - 1) * s.r * .6f) / 9.f; o.push_back({s.id, s.kind, {s.x, s.y}, s.r, std::max(z, kSeaZ + .8f), s.land, 0}); }
		for (LandSite& s : o) for (const Road& r : kRoads) { const std::vector<const char*> c(r.via); for (size_t k = 1; k < c.size(); ++k) if (std::string(c[k]) == s.id && s.yaw == 0) for (const Spot0& q : kSpots) if (std::string(q.id) == c[k - 1]) s.yaw = std::atan2(q.y - s.p.y, q.x - s.p.x); }
		return o; }();
	return v;
}
const LandSite* landSite(const std::string& id) { for (const LandSite& s : landSites()) if (id == s.id) return &s; return nullptr; }
const std::vector<LandWay>& landWays() {
	static const std::vector<LandWay> v = [] { std::vector<LandWay> o; for (const Road& r : kRoads) { LandWay w; w.w = r.w; for (const char* id : r.via) if (const LandSite* s = landSite(id)) w.pts.push_back(s->p); o.push_back(std::move(w)); } return o; }();
	return v;
}
const std::vector<LandRiver>& landRivers() {
	static const std::vector<LandRiver> v = [] {
		std::vector<LandRiver> o = {{"eisach", {{-205, 640, 96}, {-290, 610, 84}, {-420, 600, 62}, {-500, 560, 50}, {-560, 440, 42}, {-650, 400, 34}, {-720, 330, 18}, {-790, 285, kSeaZ}}, {}}, {"halmbach", {{-200, -660, 46}, {-300, -690, 40}, {-420, -560, 33}, {-560, -520, 26}, {-640, -340, 19}, {-760, -360, 13}, {-880, -330, kSeaZ}}, {}}};
		for (LandRiver& r : o) for (size_t i = 0; i < r.pts.size(); ++i) r.w.push_back(2.5f + 3.f * float(i) / float(r.pts.size() - 1));
		return o; }();
	return v;
}
struct RiverHit { float d = 1e9f, z = -1e9f, w = 1; };
static RiverHit riverAt(float x, float y) {
	RiverHit h; for (const LandRiver& r : landRivers()) for (size_t k = 0; k + 1 < r.pts.size(); ++k) { const V3 a = r.pts[k], b = r.pts[k + 1]; const float ux = b.x - a.x, uy = b.y - a.y, t = sat(((x - a.x) * ux + (y - a.y) * uy) / std::max(1e-6f, ux * ux + uy * uy)), d = std::sqrt(sqr(x - a.x - ux * t) + sqr(y - a.y - uy * t)); if (d < h.d) h = {d, mix(a.z, b.z, t), mix(r.w[k], r.w[k + 1], t)}; }
	return h;
}

// ------------------------------------------------------------------ Hoehe
float outland(float x, float y) {
	const float r = std::sqrt(x * x + y * y), e = landEdge(std::atan2(y, x)); if (r > e + 60.f) return -75.f;
	float H = rawLand(x, y); { const RiverHit q = riverAt(x, y); if (q.d < q.w + 40.f) H = mix(H, std::min(H, q.z + (q.d < q.w ? -.4f - .9f * (1 - sqr(q.d / q.w)) : .5f + .12f * (q.d - q.w))), 1.f - smooth(q.w + 6.f, q.w + 40.f, q.d)); }
	for (const LandSite& s : landSites()) { const float d = len(V2{x - s.p.x, y - s.p.y}); if (d < s.r * 2.2f + 8.f) H = mix(H, s.z, 1.f - smooth(s.r, s.r * 1.9f + 6.f, d)); }
	{ const float d = std::sqrt(sqr((x + 338.f) / 74.f) + sqr((y + 18.f) / 34.f)); H = mix(-75.f, H, smooth(.92f, 1.3f, d)); } // Wolkenschlund: hier stuerzt der Muehlbach hinab
	return mix(H, -75.f, smooth(e - 6.f, e + 34.f, r));
}
void landGrid(int ix, int iy, float* h) { const int n = int(kLandTile / kLandCell); for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) h[j * (n + 1) + i] = outland(float(ix * n + i) * kLandCell - kLandHalf, float(iy * n + j) * kLandCell - kLandHalf); }
float landHeight(float x, float y) {
	const float gx = (x + kLandHalf) / kLandCell, gy = (y + kLandHalf) / kLandCell, fx = std::floor(gx), fy = std::floor(gy), u = gx - fx, v = gy - fy; auto h = [&](float i, float j) { return outland((fx + i) * kLandCell - kLandHalf, (fy + j) * kLandCell - kLandHalf); };
	const float a = h(0, 0), c = h(1, 1); if (u > v) { const float b = h(1, 0); return a + (b - a) * u + (c - b) * v; } const float d = h(0, 1); return a + (c - d) * u + (d - a) * v;
}
float seaAt(float x, float y) {
	const float r = std::sqrt(x * x + y * y); if (r > landEdge(std::atan2(y, x)) + 4.f) return -1e9f; if (shore(x, y) < 0) return kSeaZ;
	const RiverHit q = riverAt(x, y); return q.d < q.w + .5f ? q.z : -1e9f;
}
float lavaAt(float, float) { return -1e9f; }
float landWet(float x, float y) { const RiverHit q = riverAt(x, y); return std::max(1.f - smooth(q.w, q.w + 3.f, q.d), 1.f - smooth(0.f, 6.f, shore(x, y))); }
Col landTint(float x, float y, float z, V3 n) {
	static const Col soil[kLands] = {hex(0x7d9458), hex(0x56714a), hex(0xd8c79a), hex(0xb9b266), hex(0x6d7f45), hex(0xa9b7bf), hex(0xe6eef4), hex(0x5a534e), hex(0xd9b377)}, rock[kLands] = {hex(0x8a8f98), hex(0x5f6a62), hex(0x8f9a94), hex(0x9a9484), hex(0x7a6f62), hex(0x9fc4cf), hex(0x7e90a6), hex(0x3a3634), hex(0xb07a4e)};
	float w[kLands]; landMix(x, y, w); Col s{0, 0, 0, 0}, k{0, 0, 0, 1}; for (size_t i = 0; i < kLands; ++i) { s.r += soil[i].r * w[i]; s.g += soil[i].g * w[i]; s.b += soil[i].b * w[i]; k.r += rock[i].r * w[i]; k.g += rock[i].g * w[i]; k.b += rock[i].b * w[i]; }
	(void)z; return mix(s, k, 1.f - smooth(.64f, .80f, n.z));
}
void landTile(int ix, int iy, int lod, Geo& out) {
	const int step = lod <= 0 ? 1 : lod == 1 ? 2 : lod == 2 ? 4 : 16, n = int(kLandTile / kLandCell) / step; const float c = kLandCell * float(step), x0 = float(ix) * kLandTile - kLandHalf, y0 = float(iy) * kLandTile - kLandHalf; Mesh& M = out[Mat::Terrain]; const uint32_t base = uint32_t(M.v.size()), W = uint32_t(n + 1);
	std::vector<float> h(size_t((n + 3) * (n + 3))); auto H = [&](int i, int j) -> float& { return h[size_t((j + 1) * (n + 3) + i + 1)]; }; for (int j = -1; j <= n + 1; ++j) for (int i = -1; i <= n + 1; ++i) H(i, j) = outland(x0 + float(i) * c, y0 + float(j) * c);
	for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) { const V3 p{x0 + float(i) * c, y0 + float(j) * c, H(i, j)}, q = norm({H(i - 1, j) - H(i + 1, j), H(i, j - 1) - H(i, j + 1), 2 * c}); M.add({p, q, p.x, p.y, landTint(p.x, p.y, p.z, q)}); }
	for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { const uint32_t s = base + uint32_t(j) * W + uint32_t(i); M.tri(s, s + 1, s + W + 1); M.tri(s, s + W + 1, s + W); }
	auto skirt = [&](uint32_t a, uint32_t b) { const float drop = 1.5f + c; Vertex p = M.v[a], q = M.v[b]; p.p.z -= drop; q.p.z -= drop; const uint32_t s = M.add(p); M.add(q); M.quad(a, s, s + 1, b); };
	for (int i = 0; i < n; ++i) { const uint32_t k = uint32_t(i), t = base + uint32_t(n) * W; skirt(base + k, base + k + 1); skirt(t + k + 1, t + k); skirt(base + (k + 1) * W, base + k * W); skirt(base + k * W + uint32_t(n), base + (k + 1) * W + uint32_t(n)); }
}
} // namespace aether
