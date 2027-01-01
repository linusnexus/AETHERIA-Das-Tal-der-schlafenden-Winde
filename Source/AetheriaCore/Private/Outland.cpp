#include "Land/Land.h"
#include "Aether/Layout.h"
#include "Aether/Berg.h"
#include <memory>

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

// ------------------------------------------------------------------ Plaetze
struct Spot0 { const char* id; const char* kind; float x, y, r; Land land; float yaw = 0 /* 0: zum Weg */, saum = 0, hang = 0; };
static const Spot0 kSpots[] = {
	{"tal.muehle", "tal", -176, 27, 0, Land::Tal}, {"tal.nord", "tal", -70, 187, 0, Land::Tal}, {"tal.sued", "tal", -88, -181, 0, Land::Tal}, {"tal.see", "tal", 168, 8, 0, Land::Tal}, // Enden der alten Talwege: hier beginnen die neuen
	{"tal.rast1", "rast", -268, 224, 4, Land::Tal},
	{"tor.nebel", "tor", -310, 260, 9, Land::Nebel}, {"tor.kueste", "tor", -302, 53, 9, Land::Kueste}, {"tor.kueste.sued", "tor", -290, -106, 9, Land::Kueste}, {"tor.gras", "tor", -412, -180, 9, Land::Gras}, {"tor.dorn", "tor", 0, -318, 9, Land::Dorn}, {"tor.frost", "tor", 0, 318, 9, Land::Frost}, {"tor.asche", "tor", 308, -83, 9, Land::Asche}, {"tor.glas", "tor", 500, 232, 9, Land::Glas}, {"tor.uhr", "tor", 560, -235, 9, Land::Uhr},
	{"dorf.nebel", "dorf", -435, 352, 55, Land::Nebel}, {"saeumer", "arena", -367, 524, 36, Land::Nebel}, {"eldorn", "arena", -596, 518, 36, Land::Nebel}, {"velune", "arena", -883, 490, 32, Land::Nebel}, {"heimweh", "arena", -511, 679, 40, Land::Nebel},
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
	{"dorf.elfen", "dorf", -655, 725, 55, Land::Nebel}, {"dorf.orks", "dorf", 410, 95, 55, Land::Asche, 0, 0, .16f}, {"dorf.zwerge", "dorf", -312, 1034, 16, Land::Frost, kPi, 10, 2.6f}, // Doerfer der Voelker, hinten: nur der Vorplatz der Zwerge ist eben, der Berg im Osten bleibt, wie er ist
};
struct Road { std::initializer_list<const char*> via; float w; };
static const Road kRoads[] = {
	{{"tal.muehle", "tal.rast1", "tor.nebel", "dorf.nebel", "nebel.rast1", "saeumer"}, 1.8f}, {{"tor.nebel", "nebel.lager1"}, 1.3f}, {{"dorf.nebel", "nebel.lager2", "nebel.rast2", "eldorn", "nebel.rast4", "heimweh", "nebel.lager4"}, 1.6f}, {{"eldorn", "nebel.lager3", "nebel.rast3", "velune"}, 1.4f}, {{"nebel.lager3", "nebel.riss"}, 1.2f},
	{{"tal.muehle", "tor.kueste", "kueste.lager1", "kueste.lager3", "dorf.kueste", "kueste.rast1", "ormund"}, 1.8f}, {{"tal.muehle", "tor.kueste.sued", "kueste.lager2", "kueste.lager4", "dorf.kueste"}, 1.6f}, {{"kueste.lager3", "kueste.rast2", "glimmrachen"}, 1.4f}, {{"dorf.kueste", "kueste.rast3", "thalassa"}, 1.6f}, {{"kueste.lager4", "kueste.riss"}, 1.2f}, {{"nebel.lager2", "glimmrachen"}, 1.4f},
	{{"kueste.lager2", "tor.gras", "gras.lager1", "dorf.gras", "gras.rast2", "halmar", "gras.riss"}, 1.7f}, {{"dorf.gras", "gras.rast1", "hortulan"}, 1.5f}, {{"dorf.gras", "gras.lager3", "gras.rast3", "strohkoenig"}, 1.5f}, {{"gras.lager3", "gras.lager4"}, 1.2f}, {{"dorf.gras", "gras.lager2", "dorn.lager1"}, 1.5f}, {{"kueste.riss", "halmar"}, 1.2f},
	{{"tal.sued", "tor.dorn", "dorn.lager1", "dorf.dorn", "dorn.rast1", "unk", "dorn.riss", "gras.lager4"}, 1.7f}, {{"dorf.dorn", "dorn.lager2", "dorn.rast2", "hecke"}, 1.5f}, {{"dorf.dorn", "dorn.lager3", "dorn.rast3", "ysra"}, 1.5f}, {{"dorn.lager3", "dorn.lager4"}, 1.2f}, {{"hecke", "uhr.riss"}, 1.3f},
	{{"tal.see", "tor.asche", "asche.lager1", "dorf.asche", "asche.rast1", "schlacke", "asche.lager4"}, 1.8f}, {{"dorf.asche", "asche.rast2", "aschenbraut", "asche.riss"}, 1.5f}, {{"dorf.asche", "asche.lager3", "asche.rast3", "vharok"}, 1.6f},
	{{"dorf.asche", "tor.glas", "glas.lager1", "dorf.glas", "glas.rast1", "trommler", "glas.lager3", "glas.rast3", "skerrin"}, 1.6f}, {{"dorf.glas", "glas.rast2", "siebenschnur", "glas.riss"}, 1.4f}, {{"dorf.glas", "glas.lager2", "glas.lager4"}, 1.3f}, {{"glas.lager2", "frost.lager2"}, 1.4f},
	{{"tal.nord", "tor.frost", "frost.lager1", "dorf.frost", "frost.rast1", "reif", "frost.lager4", "nebel.lager4"}, 1.7f}, {{"frost.lager2", "dorf.frost", "frost.rast2", "frostine", "frost.riss"}, 1.5f}, {{"dorf.frost", "frost.lager3", "frost.rast3", "firnvater"}, 1.5f},
	{{"dorf.asche", "asche.lager2", "tor.uhr", "uhr.lager2", "dorf.uhr", "uhr.rast1", "zeigerstich", "uhr.lager1"}, 1.7f}, {{"dorf.uhr", "uhr.rast2", "sandmann"}, 1.5f}, {{"dorf.uhr", "uhr.lager3", "uhr.rast3", "orun"}, 1.5f}, {{"uhr.lager3", "uhr.lager4"}, 1.2f}, {{"zeigerstich", "uhr.riss"}, 1.2f},
	{{"nebel.rast4", "dorf.elfen"}, 1.5f}, {{"asche.lager1", "dorf.orks"}, 1.6f}, {{"frost.lager4", "dorf.zwerge"}, 1.5f}, // Doerfer der Voelker: neue Wege nur hinten, die Linien legt aether_landkarte --dazu
};
// ------------------------------------------------------------------ Seen: Spiegel dort, wo das Ufer am tiefsten liegt
namespace land {
static thread_local int gOhne = 0; OhneNeu::OhneNeu() { ++gOhne; } OhneNeu::~OhneNeu() { --gOhne; } bool ohneNeu() { return gOhne > 0; }
const std::vector<Lake>& lakes() {
	static const std::vector<Lake> v = [] { std::unique_ptr<OhneNeu> frueher = std::make_unique<OhneNeu>();
		std::vector<Lake> o = {{"schwarzwasser", {-478, 866}, 40, 25, .5f, 0, 3.f}, {"moorauge1", {-442, 712}, 17, 13, .2f, 0, 1.6f}, {"moorauge2", {-566, 736}, 23, 14, 1.1f, 0, 1.6f}, {"moorauge3", {-474, 628}, 14, 18, 0, 0, 1.4f}, {"farnteich", {-690, 498}, 19, 15, .7f, 0, 1.8f}, {"lichtung", {-655, 560}, 16, 12, 2.f, 0, 1.4f},
			{"windteich", {-516, -396}, 20, 14, .3f, 0, 1.6f}, {"schilfteich", {-640, -752}, 26, 17, 1.4f, 0, 1.8f}, {"laternenteich", {-196, -690}, 27, 19, .8f, 0, 2.f}, {"rosenteich", {92, -530}, 15, 12, 0, 0, 1.5f}, {"gratauge", {412, 494}, 26, 18, 1.f, 0, 4.f}, {"spiegelsee", {640, 520}, 21, 30, .4f, 0, 5.f}, {"schmelzsee", {82, 640}, 24, 16, 1.9f, 0, 2.6f}, {"oase", {824, -396}, 24, 17, .9f, 0, 2.2f}};
		for (Lake& l : o) { float lo = 1e9f, s = 0; for (int i = 0; i < 24; ++i) { const float a = kTau * float(i) / 24, x = std::cos(a) * l.rx * 1.2f, y = std::sin(a) * l.ry * 1.2f, h = form(l.p.x + x * std::cos(l.yaw) - y * std::sin(l.yaw), l.p.y + x * std::sin(l.yaw) + y * std::cos(l.yaw)); lo = std::min(lo, h); s += h / 24; } l.z = mix(lo, s, .3f) - .5f; }
		for (int j = 0; j < 17; ++j) for (int i = 0; i < 17; ++i) { // schwarze Tuempel im Nebelwald: dort, wo der Boden ohnehin fast eben liegt, weg von Wegen, Plaetzen und den grossen Seen
			const V2 p{-1080.f + 52.f * (float(i) + .15f + .7f * hash2(i, j, 181)), 180.f + 52.f * (float(j) + .15f + .7f * hash2(i, j, 182))}; const float rx = 6.5f + 5.4f * hash2(i, j, 183), ry = rx * (.66f + .28f * hash2(i, j, 184)); if (hash2(i, j, 185) < .30f) continue; float w[kLands]; landMix(p.x, p.y, w); if (w[size_t(Land::Nebel)] < .99f || len(p) < 400) continue;
			bool frei = freiland(p.x, p.y) > .99f; float lo = 1e9f, hi = -1e9f; for (int k = 0; k < 8 && frei; ++k) { const V3 d = yawDir(kTau * float(k) / 8); frei = freiland(p.x + d.x * rx * 1.5f, p.y + d.y * rx * 1.5f) > .9f; const float h = form(p.x + d.x * rx * 1.2f, p.y + d.y * rx * 1.2f); lo = std::min(lo, h); hi = std::max(hi, h); } if (!frei || lo < kSeaZ + 4.f || shore(p.x, p.y) < 60.f || hi - lo > 1.1f + .10f * rx) continue;
			for (const Lake& l : o) frei = frei && len(l.p - p) > std::max(l.rx, l.ry) * 1.5f + rx * 2.f; if (frei) o.push_back({"tuempel", p, rx, ry, kTau * hash2(i, j, 186), lo - .35f, 1.0f}); }
		frueher.reset(); for (Lake& l : o) { if (std::string(l.id) != "tuempel") continue; bool fort = freiland(l.p.x, l.p.y) <= .99f; for (int k = 0; k < 8 && !fort; ++k) { const V3 d = yawDir(kTau * float(k) / 8); fort = freiland(l.p.x + d.x * l.rx * 1.5f, l.p.y + d.y * l.rx * 1.5f) <= .9f; } l.wann = fort ? 1 : 0; }
		if (const LandSite* s = landSite("dorf.elfen")) { const V2 m{-16.6f, -14.f}; const float c = std::cos(s->yaw), q = std::sin(s->yaw); o.push_back({"elfenweiher", {s->p.x + c * m.x - q * m.y, s->p.y + q * m.x + c * m.y}, 6.4f, 5.2f, s->yaw, s->z - .45f, 1.25f, 2}); } // Weiher in Hochlaub: Lage wie kWeiher in Hamlets/ElfenBau.cpp
		return o; }();
	return v;
}
float lakeAt(const Lake& l, float x, float y) { if ((l.wann && (l.wann == 1) != ohneNeu()) || sqr(x - l.p.x) + sqr(y - l.p.y) > sqr(4.f * std::max(l.rx, l.ry))) return 9.f; const float c = std::cos(l.yaw), s = std::sin(l.yaw), dx = x - l.p.x, dy = y - l.p.y, u = (c * dx + s * dy) / l.rx, v = (-s * dx + c * dy) / l.ry, r = std::sqrt(u * u + v * v); return r > 4.f ? r : r * (1.f + .16f * fbm(x * .055f, y * .055f, 2, 331)); }

// ------------------------------------------------------------------ Einschnitte: jeder Platz und jeder Weg erlaubt dem Gelaende nur so viel Hoehe, wie die Boeschung bis dorthin hergibt
struct Seg { V3 a, b; float wa, wb; int line; };
struct SegMap { // welche Stuecke in welcher 40-m-Zelle mitreden
	static constexpr int n = 64; static constexpr float cell = kLandHalf * 2 / float(n); std::vector<Seg> s; std::vector<std::vector<uint16_t>> at = std::vector<std::vector<uint16_t>>(size_t(n * n));
	void add(const Seg& q, float reach) { const uint16_t k = uint16_t(s.size()); s.push_back(q); auto c = [](float v) { return std::clamp(int((v + kLandHalf) / cell), 0, n - 1); }; for (int j = c(std::min(q.a.y, q.b.y) - reach); j <= c(std::max(q.a.y, q.b.y) + reach); ++j) for (int i = c(std::min(q.a.x, q.b.x) - reach); i <= c(std::max(q.a.x, q.b.x) + reach); ++i) at[size_t(j * n + i)].push_back(k); }
	template <class F> void near(float x, float y, F&& f) const { const int i = int(std::floor((x + kLandHalf) / cell)), j = int(std::floor((y + kLandHalf) / cell)); if (i < 0 || j < 0 || i >= n || j >= n) return; for (uint16_t k : at[size_t(j * n + i)]) { const Seg& q = s[k]; const float ux = q.b.x - q.a.x, uy = q.b.y - q.a.y, t = sat(((x - q.a.x) * ux + (y - q.a.y) * uy) / std::max(1e-6f, ux * ux + uy * uy)); f(q, std::sqrt(sqr(x - q.a.x - ux * t) + sqr(y - q.a.y - uy * t)), mix(q.a.z, q.b.z, t), mix(q.wa, q.wb, t)); } }
};
#include "Land/Ways.inl"
constexpr float kReachWay = 58.f, kReachRiver = 46.f;
struct Lines { std::vector<int> rn{std::begin(kRiverLen), std::end(kRiverLen)}, wn{std::begin(kWayLen), std::end(kWayLen)}; std::vector<float> rp{std::begin(kRiverPts), std::end(kRiverPts)}, wp{std::begin(kWayPts), std::end(kWayPts)}; std::unique_ptr<SegMap> r, w; };
static void link(Lines& o) {
	o.r = std::make_unique<SegMap>(); o.w = std::make_unique<SegMap>(); int line = 0; const float* p = o.rp.data(); for (int n : o.rn) { for (int i = 0; i + 1 < n; ++i) o.r->add({{p[i * 4], p[i * 4 + 1], p[i * 4 + 2]}, {p[i * 4 + 4], p[i * 4 + 5], p[i * 4 + 6]}, p[i * 4 + 3], p[i * 4 + 7], line}, kReachRiver); p += n * 4; ++line; }
	{ float* q = o.wp.data(); for (int n : o.wn) { // die Linien sind vorab gerechnet; hat sich das Land seither veraendert, gilt auf einem Dorfplatz trotzdem dessen Hoehe, der Weg gleicht sich bis 60 m davor an
		for (const LandSite& s : landSites()) if (s.kind[0] == 'd') { float best = 14.f, dz = 0; for (int i = 0; i < n; ++i) if (const float d = len(V2{q[i * 3] - s.p.x, q[i * 3 + 1] - s.p.y}); d < best) { best = d; dz = s.z - q[i * 3 + 2]; }
			if (best < 14.f) for (int i = 0; i < n; ++i) q[i * 3 + 2] += dz * (1 - smooth(14.f, 60.f, len(V2{q[i * 3] - s.p.x, q[i * 3 + 1] - s.p.y}))); }
		q += n * 3; } }
	line = 0; p = o.wp.data(); for (int n : o.wn) { const float w = line < int(std::size(kRoads)) ? kRoads[line].w : 1.4f; for (int i = 0; i + 1 < n; ++i) o.w->add({{p[i * 3], p[i * 3 + 1], p[i * 3 + 2]}, {p[i * 3 + 3], p[i * 3 + 4], p[i * 3 + 5]}, w, w, line}, kReachWay); p += n * 3; ++line; }
}
static Lines& lines() { static const std::unique_ptr<Lines> l = [] { auto o = std::make_unique<Lines>(); link(*o); return o; }(); return *l; }
void lay(std::vector<int> rn, std::vector<float> rp, std::vector<int> wn, std::vector<float> wp) { Lines& l = lines(); l.rn = std::move(rn); l.rp = std::move(rp); l.wn = std::move(wn); l.wp = std::move(wp); link(l); }
static const SegMap& rivers() { return *lines().r; }
static const SegMap& ways() { return *lines().w; }
WayHit wayAt(float x, float y) { WayHit h; const bool ohne = ohneNeu(); ways().near(x, y, [&](const Seg& q, float d, float z, float w) { if (ohne && q.line >= int(std::size(kRoads) - kNeuWege)) return; if (d - w < h.d - h.w) h = {d, z, w}; }); return h; }
float cutRiver(float H, float d, float z, float w) { // Bett, Ufer und, wo das Land tiefer liegt, ein Damm
	const float t = d - w; Band b; if (t > 0) { b.lo = z + .45f - .34f * std::max(0.f, t - 2.f) - 60.f * sqr(sqr(t / 46.f)); b.hi = z + .55f + .62f * t + 60.f * sqr(sqr(t / 46.f)); } const float bank = b.in(H), bed = z - .45f - .9f * (1.f - sqr(std::min(1.f, d / w))); return mix(bed, bank, smooth(-.3f, 1.3f, t));
}
static float relief(float x, float y, const float w[kLands]) { // was je Gebiet auf die weite Form obendrauf kommt: das Raue
	const float fern = smooth(306, 380, std::sqrt(x * x + y * y)); if (fern <= 0) return 0; float H = 0;
	if (const float k = w[size_t(Land::Asche)] * fern * (.35f + .65f * smooth(90, 170, len(V2{x - kKrater.x, y - kKrater.y}))); k > .003f) H += k * ascheRelief(x, y, glutnetz(x, y)); // am Kegel selbst nur wenig, dort formt schon der Berg
	if (const float k = w[size_t(Land::Frost)] * fern; k > .003f) H += k * (1 - .85f * glacierAt(x, y)) * frostRelief(x, y, freiland(x, y));
	if (const float k = w[size_t(Land::Nebel)] * fern; k > .003f) H += k * nebelRelief(x, y, freiland(x, y));
	if (const float k = w[size_t(Land::Dorn)] * fern; k > .003f) H += k * dornRelief(x, y, freiland(x, y));
	if (const float k = w[size_t(Land::Glas)] * fern; k > .003f) H += k * glasRelief(x, y, freiland(x, y));
	if (const float k = w[size_t(Land::Kueste)] * fern; k > .003f) H += k * kuesteRelief(x, y, freiland(x, y));
	if (const float k = w[size_t(Land::Uhr)] * fern; k > .003f) H += k * uhrRelief(x, y, freiland(x, y));
	if (const float k = w[size_t(Land::Gras)] * fern; k > .003f) H += k * grasRelief(x, y, freiland(x, y)); return H;
}
float shaped(float x, float y, bool withWays) {
	float mixW[kLands]; landMix(x, y, mixW); float H = form(x, y, mixW); if (const float b = feuerberg(x, y); b > H - 8.f) { const float t = sat((b - H) / 16.f + .5f); H = mix(H, b, t) + 8.f * t * (1 - t); } H += relief(x, y, mixW); if (const float e = 1 - smooth(18.f, 36.f, len(V2{x - kSims.x, y - kSims.y})); e > 0) H = mix(H, kSimsZ + .3f * fbm(x * .1f, y * .1f, 2, 515), e); { float d = 1e9f, z = 0, w = 1; rivers().near(x, y, [&](const Seg&, float e, float q, float b) { if (e - b < d - w) { d = e; z = q; w = b; } }); if (d < 1e8f) H = cutRiver(H, d, z, w); }
	for (const Lake& l : lakes()) { const float t = lakeAt(l, x, y); if (t < 2.4f) { const float R = std::min(l.rx, l.ry), q = (t - 1.f) * R; if (q < 0) H = l.z - .35f - l.deep * (1.f - t * t); else { const float bank = clampf(H, l.z + .35f - .3f * std::max(0.f, q - 3.f), l.z + .4f + .7f * q); H = mix(l.z - .35f, mix(bank, H, smooth(1.7f, 2.4f, t)), smooth(0, 1.4f, q)); } } }
	Band b; float innen = 1, platz = 0; const float x0 = x, y0 = y; const auto& orte = landSites(); const size_t nOrte = orte.size() - (gOhne ? kNeuOrte : 0); for (const LandSite& s : orte) if (s.r > 0 && s.kind[0] == 'a') if (const float d = len(V2{x0 - s.p.x, y0 - s.p.y}) - s.r; d < 0) { innen = smooth(-7.f, 0.f, d); platz = s.z; }
	for (size_t i = 0; i < nOrte; ++i) if (const LandSite& s = orte[i]; s.r > 0) { const float d = len(V2{x0 - s.p.x, y0 - s.p.y}) - s.r; if (d < 96.f) b.cone(std::max(0.f, d) * (1.f + .42f * fbm(x * .026f, y * .026f, 3, 341)), mix(platz, s.z, d < 0 && s.kind[0] == 'a' ? 1.f : innen), s.hang > 0 ? s.hang : s.kind[0] == 'a' ? .50f : .40f, 82.f); }
	const int alt = int(std::size(kRoads)) - int(kNeuWege); if (withWays) ways().near(x, y, [&](const Seg& q, float d, float z, float w) { if (!gOhne || q.line < alt) b.cone(std::max(0.f, d - w - .9f), mix(platz, z, innen), .80f, 48.f); }); // im Kampfplatz selbst gilt dessen Hoehe, der Weg steigt erst am Rand
	H = b.in(H); if (const Lake& l = lakes().back(); l.wann == 2) if (const float t = lakeAt(l, x, y); t < 1.4f) { const float q = (t - 1.f) * std::min(l.rx, l.ry); H = q < 0 ? l.z - .35f - l.deep * (1.f - t * t) : mix(l.z - .35f, H, smooth(0, 1.4f, q)); } // Weiher auf dem ebenen Platz eines Dorfs
	{ const float d = std::sqrt(sqr((x + 338.f) / 74.f) + sqr((y + 18.f) / 34.f)); if (d < 1.3f) H = mix(-75.f, H, smooth(.92f, 1.3f, d)); } return H; // Wolkenschlund: hier stuerzt der Muehlbach hinab
}
} // namespace land

const std::vector<LandSite>& landSites() {
	static const std::vector<LandSite> v = [] {
		std::vector<LandSite> o; for (const Spot0& s : kSpots) { float z = 0; const float r = std::max(3.f, s.r); for (int i = 0; i < 25; ++i) z += land::form(s.x + float(i % 5 - 2) * r * .4f, s.y + float(i / 5 - 2) * r * .4f) / 25.f; const float floor_ = s.land == Land::Tal ? -50.f : kSeaZ + 1.4f; const float d = len(V2{s.x - land::kKrater.x, s.y - land::kKrater.y}); o.push_back({s.id, s.kind, {s.x, s.y}, s.r, d < 20 ? land::kKraterFloor : std::max(z, floor_), s.land, s.yaw, s.saum, s.hang}); }
		for (LandSite& s : o) for (const Road& r : kRoads) { const std::vector<const char*> c(r.via); for (size_t k = 1; k < c.size(); ++k) if (std::string(c[k]) == s.id && s.yaw == 0) for (const Spot0& q : kSpots) if (std::string(q.id) == c[k - 1]) s.yaw = std::atan2(q.y - s.p.y, q.x - s.p.x); }
		return o; }();
	return v;
}
const LandSite* landSite(const std::string& id) { for (const LandSite& s : landSites()) if (id == s.id) return &s; return nullptr; }
const std::vector<std::vector<const char*>>& land::roads() { static const std::vector<std::vector<const char*>> v = [] { std::vector<std::vector<const char*>> o; for (const Road& r : kRoads) o.push_back(std::vector<const char*>(r.via)); return o; }(); return v; }
const std::vector<LandWay>& landWays() {
	static const std::vector<LandWay> v = [] { std::vector<LandWay> o; const float* p = land::lines().wp.data(); size_t k = 0; for (int n : land::lines().wn) { if (n > 1) { LandWay w; w.w = k < std::size(kRoads) ? kRoads[k].w : 1.4f; for (int i = 0; i < n; ++i) w.pts.push_back({p[i * 3], p[i * 3 + 1]}); o.push_back(std::move(w)); } p += n * 3; ++k; } return o; }();
	return v;
}
const std::vector<LandRiver>& landRivers() {
	static const std::vector<LandRiver> v = [] { static const char* const id[] = {"eisach", "halmbach", "dornbach", "gratbach"}; std::vector<LandRiver> o; const float* p = land::lines().rp.data(); size_t k = 0; for (int n : land::lines().rn) { if (n > 1) { LandRiver r; r.id = id[k % 4]; for (int i = 0; i < n; ++i) { r.pts.push_back({p[i * 4], p[i * 4 + 1], p[i * 4 + 2]}); r.w.push_back(p[i * 4 + 3]); } o.push_back(std::move(r)); } p += n * 4; ++k; } return o; }();
	return v;
}
struct RiverHit { float d = 1e9f, z = -1e9f, w = 1; };
static RiverHit riverAt(float x, float y) { RiverHit h; land::rivers().near(x, y, [&](const land::Seg&, float d, float z, float w) { if (d - w < h.d - h.w) h = {d, z, w}; }); return h; }

bool land::neuNah(float x, float y, float r) {
	const auto& S = landSites(); for (size_t i = S.size() - kNeuOrte; i < S.size(); ++i) if (len(V2{x - S[i].p.x, y - S[i].p.y}) < r + S[i].r + 100.f) return true;
	const auto& W = landWays(); for (size_t i = W.size() - std::min(W.size(), kNeuWege); i < W.size(); ++i) for (const V2 p : W[i].pts) if (len(V2{x - p.x, y - p.y}) < r + 56.f) return true; return false;
}

// ------------------------------------------------------------------ Hoehe
float outland(float x, float y) {
	const float r = std::sqrt(x * x + y * y), e = landEdge(std::atan2(y, x)); if (r > e + 60.f) return -75.f; const float H = land::shaped(x, y, true); return r < e - 6.f ? H : mix(H, -75.f, smooth(e - 6.f, e + 34.f, r));
}
float landNode(int i, int j); // Outer.cpp: Ecke des 2.5-m-Netzes, gemerkt
void landGrid(int ix, int iy, float* h) { const int n = int(kLandTile / kLandCell); for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) h[j * (n + 1) + i] = landNode(ix * n + i, iy * n + j); }
float landHeight(float x, float y) {
	const float gx = (x + kLandHalf) / kLandCell, gy = (y + kLandHalf) / kLandCell, fx = std::floor(gx), fy = std::floor(gy), u = gx - fx, v = gy - fy; auto h = [&](float i, float j) { return outland((fx + i) * kLandCell - kLandHalf, (fy + j) * kLandCell - kLandHalf); };
	const float a = h(0, 0), c = h(1, 1); if (u > v) { const float b = h(1, 0); return a + (b - a) * u + (c - b) * v; } const float d = h(0, 1); return a + (c - d) * u + (d - a) * v;
}
float seaAt(float x, float y) {
	const float r = std::sqrt(x * x + y * y); if (r > landEdge(std::atan2(y, x)) + 4.f) return -1e9f; if (land::shore(x, y) < 4.f) return kSeaZ; for (const land::Lake& l : land::lakes()) if (land::lakeAt(l, x, y) < 1.f + 1.f / std::min(l.rx, l.ry)) return l.z;
	const RiverHit q = riverAt(x, y); return q.d < q.w + .8f ? q.z : -1e9f;
}
float lavaAt(float x, float y) { // Glutsee um den Kampfplatz des Schlackenwurms
	static const LandSite* const s = landSite("schlacke"); const float d = len(V2{x - s->p.x, y - s->p.y}); return d > s->r + 2.f && d < s->r + 46.f ? s->z - 1.5f : -1e9f;
}
float glutAt(float x, float y) { // 1 mitten in einer gluehenden Spalte der Aschelande .. 0 daneben. Wege, Doerfer, Rastlichter und Kampfplaetze sind frei
	if (x < 250 || std::fabs(y - 40.f) > 560) return 0; const land::Ader a = land::ader(x, y); if (a.heiss < .2f || a.d > a.halb) return 0; float w[kLands]; landMix(x, y, w); return smooth(.9f, 1.f, w[size_t(Land::Asche)]) * smooth(.2f, .55f, a.heiss * land::glutnetz(x, y)) * smooth(a.halb, a.halb - .35f, a.d);
}
float spaltAt(float x, float y) { // 1 ueber einer offenen Gletscherspalte der Frostgipfel .. 0 daneben, frei wie glutAt
	if (y < 300) return 0; const land::Ader a = land::spalte(x, y); if (a.heiss < .2f || a.d > a.halb) return 0; float w[kLands]; landMix(x, y, w); return smooth(.9f, 1.f, w[size_t(Land::Frost)]) * smooth(.25f, .6f, a.heiss * land::freiland(x, y) * (1 - land::glacierAt(x, y))) * smooth(a.halb, a.halb - .35f, a.d);
}
float dornAt(float x, float y) { // 1 mitten im Dornicht des Dornenwalds .. 0 daneben, frei wie glutAt
	if (y > -250) return 0; const float d = land::dornranke(x, y); if (d < .3f) return 0; float w[kLands]; landMix(x, y, w); return smooth(.9f, 1.f, w[size_t(Land::Dorn)]) * smooth(.55f, .85f, land::freiland(x, y)) * smooth(.35f, .70f, d);
}
float scherbAt(float x, float y) { // 1 auf einem Kamm aus stehenden Scherben im Glasgrat .. 0 daneben, frei wie glutAt
	if (x < 200 || y < 200) return 0; const land::Ader a = land::scherben(x, y); if (a.heiss < .2f || a.d > a.halb) return 0; float w[kLands]; landMix(x, y, w); return smooth(.9f, 1.f, w[size_t(Land::Glas)]) * smooth(.25f, .6f, a.heiss * land::freiland(x, y)) * smooth(a.halb, a.halb - .30f, a.d);
}
float landWet(float x, float y) { const RiverHit q = riverAt(x, y); float w = std::max(1.f - smooth(q.w, q.w + 3.f, q.d), 1.f - smooth(0.f, 6.f, land::shore(x, y))); for (const land::Lake& l : land::lakes()) if (const float t = land::lakeAt(l, x, y); t < 1.5f) w = std::max(w, 1.f - smooth(1.f, 1.f + 4.f / std::min(l.rx, l.ry), t)); return w; }
Col landTint(float x, float y, float z, V3 n) {
	static const Col soil[kLands] = {hex(0x7d9458), hex(0x4f6a42), hex(0xdcc99c), hex(0xb4a85a), hex(0x4e3d2d), hex(0x61787b), hex(0xc2d0de), hex(0x47413d), hex(0xd8ae70)}, rock[kLands] = {hex(0x8a8f98), hex(0x616c62), hex(0x93a09a), hex(0x9c9484), hex(0x54443a), hex(0x4d5c66), hex(0x5d6b80), hex(0x2f2b2b), hex(0xb27b50)};
	float w[kLands]; landMix(x, y, w); const float big = .5f + .5f * fbm(x * .011f, y * .011f, 3, 351), mid = .5f + .5f * fbm(x * .043f, y * .043f, 2, 352); Col own[kLands]; for (size_t i = 0; i < kLands; ++i) own[i] = soil[i]; auto toward = [&](Land l, Col c, float k) { Col& o = own[size_t(l)]; o = mix(o, c, k); };
	toward(Land::Nebel, hex(0x6b5a3e), .6f * smooth(.52f, .72f, mid)); /* Nadelstreu */ toward(Land::Nebel, hex(0x7f8a4a), .5f * smooth(.55f, .8f, big));
	if (w[size_t(Land::Nebel)] > .5f) if (static const LandSite* const hl = landSite("dorf.elfen"); hl) if (const float r = len(V2{x, y} - hl->p); r < 62) { const float k = smooth(62.f, 42.f, r); toward(Land::Nebel, hex(0x5f8a45), .85f * k); toward(Land::Nebel, hex(0x93ab58), .55f * k * smooth(.45f, .75f, mid)); } // Lichtung von Hochlaub: Moos und Klee statt Nadelstreu
	if (w[size_t(Land::Kueste)] > .01f) { const float s = land::shore(x, y); toward(Land::Kueste, hex(0x8f9a5c), .85f * smooth(26.f, 70.f, s + 30.f * (mid - .5f))); toward(Land::Kueste, hex(0x9c8a66), smooth(6.f, 0.f, s)); } // Strandhafer, nasser Sand
	toward(Land::Gras, hex(0xcfa94e), .6f * smooth(.45f, .75f, big)); toward(Land::Gras, hex(0x8a9a4e), .6f * smooth(.5f, .25f, mid)); toward(Land::Dorn, hex(0x6a3a30), .35f * smooth(.6f, .8f, mid)); toward(Land::Glas, hex(0x4f7f7e), .6f * smooth(.45f, .7f, big));
	toward(Land::Frost, hex(0xa3bcd4), .5f * smooth(.5f, .75f, big)); if (w[size_t(Land::Asche)] > .01f) { toward(Land::Asche, hex(0x7a726b), .8f * land::ascheDecke(x, y)); toward(Land::Asche, hex(0x272223), .6f * smooth(.55f, .75f, mid)); } toward(Land::Uhr, hex(0xc88f56), .6f * smooth(.5f, .75f, big));
	Col s{0, 0, 0, 0}, k{0, 0, 0, 1}; for (size_t i = 0; i < kLands; ++i) { s.r += own[i].r * w[i]; s.g += own[i].g * w[i]; s.b += own[i].b * w[i]; k.r += rock[i].r * w[i]; k.g += rock[i].g * w[i]; k.b += rock[i].b * w[i]; }
	(void)z; const float wet = 1.f - .42f * landWet(x, y); s.r *= wet; s.g *= wet; s.b *= wet; return mix(s, k, 1.f - smooth(.64f, .80f, n.z));
}
// Ecken fuer AetherSurface (Stoff 0, uv.x ueber 900 heisst Land): u 1000 + Art des Bodens (0 Erde und Gras, 1 Sand, Schnee, Salz, 2 Asche und Kruste, bis 3 wo dort Spalten gluehen duerfen; im Nebelwald 0 .. 1 Schlamm am Wasser), v bis 2.2 der Abstand zum Wegrand in m (negativ auf dem Weg), darueber 2.2 + 10 mal land::freiland: 0 an Wegen, auf Plaetzen und in Doerfern, 1 im offenen Land, Farbe Grundton, a Anteil des alten Tals
float land::wayEdge(float x, float y) {
	const WayHit h = wayAt(x, y); const float e = std::min(h.d - h.w, 12.f); if (e >= 12) return e; static const std::vector<V2> dorf = [] { std::vector<V2> d; for (const LandSite& s : landSites()) if (std::string(s.kind) == "dorf") d.push_back(s.p); return d; }(); for (const V2& q : dorf) if (const float r = len(V2{x, y} - q); r < 48) return mix(12.f, e, smooth(34.f, 48.f, r)); return e;
}
static void landSkin(Vertex& v); void land::skin(Vertex& v) { landSkin(v); }
V3 land::netzNormale(float x, float y) { // wie sie landTile in voller Teilung zeichnet, dazwischen gemischt
	const float gx = (x + kLandHalf) / kLandCell, gy = (y + kLandHalf) / kLandCell; const int i = int(std::floor(gx)), j = int(std::floor(gy)); const float u = gx - float(i), v = gy - float(j);
	auto n = [](int a, int b) { return norm({landNode(a - 1, b) - landNode(a + 1, b), landNode(a, b - 1) - landNode(a, b + 1), 2 * kLandCell}); }; V3 o = n(i, j); if (u > .01f || v > .01f) o = mix(mix(o, n(i + 1, j), u), mix(n(i, j + 1), n(i + 1, j + 1), u), v); return norm(o);
}
static void landSkin(Vertex& v) {
	static const float art[kLands] = {0, 0, 1, 0, 0, .55f, 1, 2, 1}; float w[kLands]; landMix(v.p.x, v.p.y, w); float k = 0; for (size_t i = 0; i < kLands; ++i) k += art[i] * w[i]; if (w[size_t(Land::Kueste)] > .01f) k -= w[size_t(Land::Kueste)] * smooth(30.f, 70.f, land::shore(v.p.x, v.p.y));
	v.c = landTint(v.p.x, v.p.y, v.p.z, v.n); v.c.a = w[0]; if (const float g = smooth(.9f, 1.f, w[size_t(Land::Asche)]); g > 0) k += g * land::glutnetz(v.p.x, v.p.y); if (const float m = w[size_t(Land::Nebel)]; m > .3f) { float t = landWet(v.p.x, v.p.y) * .7f; for (const land::Lake& l : land::lakes()) if (const float q = land::lakeAt(l, v.p.x, v.p.y); q < 4) { const float R = std::min(l.rx, l.ry); t = std::max(t, 1.f - smooth(1.f, 1.f + 5.5f / R, q)); } k += m * t; } /* Nebelwald: Art heisst hier Schlamm am Wasser */ if (static const LandSite* const hl = landSite("dorf.elfen"); hl) if (const float r = len(v.p.xy() - hl->p); r < 64) k = mix(k, -.45f, smooth(64.f, 48.f, r)); /* unter 0: die Lichtung von Hochlaub, siehe AeNebelGround */ v.u = 1000.f + k; v.v = land::wayEdge(v.p.x, v.p.y); if (v.v > 2.2f) v.v = 2.2f + 10.f * land::freiland(v.p.x, v.p.y) * (1.f - w[size_t(Land::Frost)] * land::glacierAt(v.p.x, v.p.y));
}
// Zelle an der Oeffnung im Berg: auch die groben Stufen zeigen sie in voller Teilung, sonst deckt ein 40-m-Dreieck das Tor zu. false: gewoehnliche Zelle
static bool lochZelle(Mesh& M, int i, int j, int step) {
	if (i >= kLochI + kLochNI || i + step <= kLochI || j >= kLochJ + kLochNJ || j + step <= kLochJ) return false; if (step == 1) return true;
	const uint32_t b = uint32_t(M.v.size()), W = uint32_t(step + 1); for (int q = 0; q <= step; ++q) for (int p = 0; p <= step; ++p) { Vertex v{{float(i + p) * kLandCell - kLandHalf, float(j + q) * kLandCell - kLandHalf, landNode(i + p, j + q)}, norm({landNode(i + p - 1, j + q) - landNode(i + p + 1, j + q), landNode(i + p, j + q - 1) - landNode(i + p, j + q + 1), 2 * kLandCell}), 0, 0, {}}; landSkin(v); M.add(v); }
	for (int q = 0; q < step; ++q) for (int p = 0; p < step; ++p) if (!bergLoch(i + p, j + q)) { const uint32_t s = b + uint32_t(q) * W + uint32_t(p); M.tri(s, s + 1, s + W + 1); M.tri(s, s + W + 1, s + W); }
	const auto rand = [&](uint32_t a, uint32_t c) { Vertex p = M.v[a], q = M.v[c]; p.p.z -= 1.5f + kLandCell * float(step); q.p.z -= 1.5f + kLandCell * float(step); const uint32_t s = M.add(p); M.add(q); M.quad(a, s, s + 1, c); };
	for (uint32_t k = 0; k < uint32_t(step); ++k) { const uint32_t t = b + uint32_t(step) * W; rand(b + k, b + k + 1); rand(t + k + 1, t + k); rand(b + (k + 1) * W, b + k * W); rand(b + k * W + uint32_t(step), b + (k + 1) * W + uint32_t(step)); } return true;
}
void landTile(int ix, int iy, int lod, Geo& out) {
	const int step = lod <= 0 ? 1 : lod == 1 ? 2 : lod == 2 ? 4 : 16, n = int(kLandTile / kLandCell) / step; const float c = kLandCell * float(step), x0 = float(ix) * kLandTile - kLandHalf, y0 = float(iy) * kLandTile - kLandHalf; Mesh& M = out[Mat::Terrain]; const uint32_t base = uint32_t(M.v.size()), W = uint32_t(n + 1);
	std::vector<float> h(size_t((n + 3) * (n + 3))); auto H = [&](int i, int j) -> float& { return h[size_t((j + 1) * (n + 3) + i + 1)]; }; for (int j = -1; j <= n + 1; ++j) for (int i = -1; i <= n + 1; ++i) H(i, j) = landNode(ix * n * step + i * step, iy * n * step + j * step); // dieselben Ecken wie Boden und Pflanzen, jede nur einmal gerechnet
	for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) { const V3 p{x0 + float(i) * c, y0 + float(j) * c, H(i, j)}, q = norm({H(i - 1, j) - H(i + 1, j), H(i, j - 1) - H(i, j + 1), 2 * c}); Vertex v{p, q, 0, 0, {}}; landSkin(v); M.add(v); }
	const int fi = ix * n * step, fj = iy * n * step; const bool loch = fi < kLochI + kLochNI && fi + n * step > kLochI && fj < kLochJ + kLochNJ && fj + n * step > kLochJ; // hier steht das Tor im Berg
	for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { if (loch && lochZelle(M, fi + i * step, fj + j * step, step)) continue; const uint32_t s = base + uint32_t(j) * W + uint32_t(i); M.tri(s, s + 1, s + W + 1); M.tri(s, s + W + 1, s + W); }
	auto skirt = [&](uint32_t a, uint32_t b) { const float drop = 1.5f + c; Vertex p = M.v[a], q = M.v[b]; p.p.z -= drop; q.p.z -= drop; const uint32_t s = M.add(p); M.add(q); M.quad(a, s, s + 1, b); };
	for (int i = 0; i < n; ++i) { const uint32_t k = uint32_t(i), t = base + uint32_t(n) * W; skirt(base + k, base + k + 1); skirt(t + k + 1, t + k); skirt(base + (k + 1) * W, base + k * W); skirt(base + k * W + uint32_t(n), base + (k + 1) * W + uint32_t(n)); }
}
} // namespace aether
