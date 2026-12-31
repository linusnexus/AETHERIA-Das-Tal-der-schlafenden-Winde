// Land um das Tal: erst die Sicherung des alten Bestands, dann Form, Plaetze und Wege des neuen Landes.
#include "test.h"
#include "Aether/Kopfgeld.h"
#include "Aether/Outland.h"
#include "Aether/Grund.h"
#include "Aether/Game.h"
#include "Aether/Greif.h"
#include "Aether/Samen.h"
#include <algorithm>
#include <cmath>
#include <map>
#include "Aether/Flora.h"
using namespace aether;

// ------------------------------------------------------------------ Alter Bestand, aufgenommen vor der ersten Aenderung an Terrain::heightFn
// Die exakten Summen gelten fuer x86-64 mit glibc (g++ und clang liefern dieselben Bits). Andere Mathematikbibliotheken weichen in der letzten Stelle ab: dort zaehlen Mittel und Einzelpunkte.
#if defined(__x86_64__) && defined(__GLIBC__)
static constexpr bool kBits = true;
#else
static constexpr bool kBits = false;
#endif
static constexpr float kOldR = 254; // innerhalb gilt fuer immer das alte Tal, samt Normalen (1 Zelle) und Verdeckung (4 Zellen)
// Nachgefuehrt am 25.12.2026: Das Tal der Unteren Muehle (x -200 bis -80, y -40 bis 80) hat neues Gelaende, sonst ist alles wie vorher.
static constexpr uint64_t kOldGround = 0x19036f4703db82b4ull; // 129753 Ecken: Hoehe, Normale, Maske
static const int kOldMean[256] = { // Mittel je Block von 40 m in mm, 0: ausserhalb
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 97045, 98732, 98535, 98057, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 92370, 95514, 92391, 97237, 98017, 100017, 103179, 102095, 0, 0, 0, 0,
	0, 0, 0, 80875, 91325, 91644, 86325, 87649, 92925, 94967, 103098, 108663, 108476, 0, 0, 0,
	0, 0, 52347, 60421, 65737, 64791, 72931, 75561, 81660, 79666, 86933, 104945, 111903, 83104, 0, 0,
	0, 0, 25414, 35468, 43355, 51415, 61310, 55490, 59005, 60142, 68846, 91491, 104486, 79064, 77878, 0,
	0, 3409, 7768, 14828, 21939, 24749, 32367, 34463, 39792, 40167, 55923, 73402, 78472, 76979, 79114, 0,
	0, -2967, -202, 4862, 9576, 13381, 17907, 20495, 23648, 24246, 47341, 72518, 75373, 76719, 78765, 0,
	0, -190, 3486, 7763, 10322, 15127, 17837, 20579, 21546, 23726, 50900, 72021, 71773, 80838, 92919, 0,
	0, 11005, 17610, 20172, 22528, 26742, 27323, 28798, 29337, 32625, 58290, 73134, 83714, 114543, 111497, 0,
	0, 0, 41803, 39951, 44884, 45475, 48101, 47333, 43382, 49309, 60085, 83508, 114453, 137304, 125313, 0,
	0, 0, 60557, 61272, 61970, 69385, 64969, 67579, 63362, 68817, 72808, 73638, 92201, 105758, 0, 0,
	0, 0, 0, 73993, 78886, 87472, 93999, 88298, 86441, 100171, 97004, 96474, 91857, 0, 0, 0,
	0, 0, 0, 0, 82389, 92572, 96834, 96340, 103510, 113807, 102394, 98524, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 94598, 96670, 107821, 109695, 106490, 108438, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static const int kOldSpot[] = { // jede 16. Ecke in mm, zeilenweise nach +y
	99887, 90172, 106003, 99143, 98006, 107292, 94730, 100307, 113672, 91284, 92949, 94652, 95791, 89539, 103178, 98373, 95637, 97405, 99840, 108471, 100697, 98119, 88155, 93609, 89444, 97617, 85578, 89828,
	85460, 91609, 97811, 89437, 100031, 100968, 96857, 99619, 106589, 88476, 95875, 100362, 96249, 98294, 86627, 83644, 90645, 88789, 97732, 96432, 97753, 93580, 107448, 109370, 116335, 108733, 71467, 71774,
	90827, 78994, 76661, 83699, 78761, 72450, 79804, 79732, 89348, 87025, 87261, 86138, 106830, 103939, 108641, 102016, 110090, 57612, 62981, 62210, 66361, 62646, 61971, 73805, 67063, 74284, 75978, 84131,
	85433, 83128, 81619, 80204, 87025, 88073, 98877, 118128, 109773, 90410, 34923, 44859, 43429, 49204, 50671, 53342, 58234, 64471, 77745, 67014, 61458, 69095, 67341, 71989, 68049, 72373, 69870, 91229,
	108059, 126000, 116118, 85758, 74899, 24076, 28006, 35612, 36731, 39990, 53443, 54089, 53420, 63519, 62881, 52481, 55447, 60601, 60057, 54994, 63279, 69544, 74469, 94454, 104888, 107995, 93191, 76190,
	11836, 14917, 20681, 26499, 31107, 35310, 34539, 35347, 43478, 44811, 45423, 43719, 44834, 47423, 54536, 51137, 52351, 67979, 71113, 76710, 80394, 93726, 78865, 77328, 77944, 5354, 6285, 10190,
	13754, 18514, 20919, 21510, 23687, 27382, 32541, 32726, 34672, 37000, 37860, 41151, 37811, 43633, 57991, 72673, 74072, 75234, 77559, 75599, 76970, 78526, -455, 1856, 4169, 7263, 10777, 12514,
	14947, 16526, 20299, 23339, 23465, 25259, 28240, 28322, 29369, 29346, 28333, 69628, 72001, 73072, 75781, 76387, 75934, 77144, 80011, -4060, -2143, 118, 4147, 7754, 9581, 10825, 12942, 15352,
	17369, 19189, 19583, 21952, 21860, 22409, 23217, 23765, 27594, 71596, 71870, 73302, 75353, 76632, 76550, 78235, -1484, 719, 2708, 6008, 8515, 9450, 11794, 13576, 14954, 14933, 16916, 19317,
	17811, 20762, 20291, 22714, 20343, 56868, 70678, 72803, 73693, 75399, 74380, 75420, 77816, 313, 3343, 4873, 7919, 8999, 8996, 12743, 14909, 16118, 17383, 20600, 21095, 21732, 22235, 22804,
	24379, 24807, 51420, 72419, 71581, 73337, 70154, 72897, 77935, 91775, 5593, 9319, 11350, 12292, 10302, 14008, 17418, 19392, 19456, 19961, 21947, 23595, 21994, 23700, 24181, 25991, 26834, 70566,
	70888, 71579, 73271, 65951, 69854, 96947, 109716, 15459, 17880, 18590, 19859, 19267, 22255, 25000, 26788, 27249, 26870, 28281, 28470, 25550, 29436, 30516, 33344, 32290, 72000, 70726, 72507, 72756,
	83101, 107602, 117855, 117572, 26285, 27236, 29159, 27302, 28471, 35825, 35632, 37067, 36406, 36033, 40432, 36886, 37983, 36740, 38562, 44723, 41009, 53687, 71411, 83407, 100539, 113055, 118132, 139072,
	123927, 45039, 43241, 39814, 37297, 45336, 43232, 45543, 46595, 45118, 54683, 46030, 42884, 41512, 46382, 49964, 50350, 53271, 70106, 79676, 98231, 120178, 132204, 146614, 58339, 56491, 62741, 51056,
	63435, 56381, 55191, 52641, 53080, 65061, 54335, 51526, 50882, 53818, 56615, 66236, 59822, 66885, 70984, 89804, 106616, 120099, 127876, 60341, 55913, 55817, 64023, 64972, 73972, 65032, 65124, 68694,
	70415, 67820, 65236, 61708, 69924, 71810, 69798, 67083, 70555, 82148, 91568, 92167, 69799, 74712, 70371, 67602, 80732, 82280, 77524, 75290, 81742, 70248, 70744, 84749, 82210, 89720, 89008, 80705,
	78498, 81931, 79505, 77266, 86129, 81957, 89677, 100698, 101873, 90814, 100788, 81915, 79921, 90849, 99983, 98575, 98880, 93146, 96819, 100151, 79120, 80591, 84323, 103417, 103831, 88816, 89056, 98091,
	97513, 115375, 111281, 116312, 100104, 99640, 106520, 88434, 90547, 92932, 91380, 93632, 93878, 98385, 97426, 117467, 117016, 117271, 95562, 95743, 92582, 100818, 99043, 107265, 108218, 107790, 112657, 107639,
	108108,
};
struct OldPlants { size_t n; uint64_t bits; double x, y, z; };
static const OldPlants kOldInst = {4096, 0xffdfd65d147e5ab6ull, 234604, 10573, -31217}, kOldGrass = {261453, 0x12e4627967642c4aull, 16559259, 7377746, 8606308}; // Zahl, Pruefsumme, Summen der Orte (z nur innerhalb kOldR). Vor dem Landkauf 4120 und 264473: Auf den Grundstuecken (lotSite, lotBare) ist geraeumt. Beides ausgeschaltet kommen am 27. Dezember die alten Pruefsummen 0x715fb03c7511a7dc und 0x64dd1292bc2506b4 wieder heraus, sonst fehlt also nichts
static uint64_t mixIn(uint64_t h, const void* p, size_t n) { const uint8_t* b = static_cast<const uint8_t*>(p); for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull; return h; }
static constexpr uint64_t kSeed0 = 1469598103934665603ull;

TEST(outland_old_ground, "Gelaende: das alte Tal bleibt auf den Millimeter gleich") {
	const Terrain& t = protoGame().world.terrain; auto P = [](int i) { return float(i) * Terrain::kCell - Terrain::kHalf; }; auto in = [&](int x, int y) { return P(x) * P(x) + P(y) * P(y) < kOldR * kOldR; }; auto at = [](int x, int y) { return size_t(y) * 513 + size_t(x); };
	uint64_t bits = kSeed0; for (int y = 0; y <= 512; ++y) for (int x = 0; x <= 512; ++x) if (in(x, y)) { const size_t k = at(x, y); bits = mixIn(bits, &t.h[k], 4); bits = mixIn(bits, &t.nrm[k], 12); bits = mixIn(bits, &t.mask[k], 16); }
	if (kBits) CHECK(bits == kOldGround, "0x%016llx", static_cast<unsigned long long>(bits));
	for (int j = 0; j < 16; ++j) for (int i = 0; i < 16; ++i) { double s = 0; int c = 0; for (int y = j * 32; y < j * 32 + 32; ++y) for (int x = i * 32; x < i * 32 + 32; ++x) if (in(x, y)) { s += double(t.h[at(x, y)]); ++c; } if (c) CHECK(std::fabs(s / c * 1000 - kOldMean[j * 16 + i]) < 1, "Block %d %d: %.2f statt %d mm", i, j, s / c * 1000, kOldMean[j * 16 + i]); }
	size_t n = 0; for (int y = 0; y <= 512; y += 16) for (int x = 0; x <= 512; x += 16) if (in(x, y)) { const double mm = double(t.h[at(x, y)]) * 1000; CHECK(n < std::size(kOldSpot) && std::fabs(mm - kOldSpot[n]) < 1.5, "Ecke %d %d: %.2f mm", x, y, mm); ++n; } CHECK(n == std::size(kOldSpot), "%zu Punkte", n);
}

TEST(outland_old_plants, "Gelaende: jeder alte Baum, Stein und Halm steht noch da, geraeumt sind nur die Grundstuecke") {
	auto same = [](const std::vector<Inst>& a, const OldPlants& o, const char* name) {
		uint64_t q = kSeed0; double sx = 0, sy = 0, sz = 0; for (const Inst& i : a) { q = mixIn(q, &i.proto, 2); q = mixIn(q, &i.x.p.x, 8); q = mixIn(q, &i.x.q, 16); q = mixIn(q, &i.scale, 4); q = mixIn(q, &i.tint, 16); sx += double(i.x.p.x); sy += double(i.x.p.y); if (i.x.p.x * i.x.p.x + i.x.p.y * i.x.p.y < kOldR * kOldR) { q = mixIn(q, &i.x.p.z, 4); sz += double(i.x.p.z); } }
		if (kBits) { CHECK(a.size() == o.n && q == o.bits, "%s: %zu statt %zu, 0x%016llx", name, a.size(), o.n, static_cast<unsigned long long>(q)); CHECK(std::fabs(sx - o.x) < 1 && std::fabs(sy - o.y) < 1 && std::fabs(sz - o.z) < 1, "%s: Summen %.0f %.0f %.0f", name, sx, sy, sz); }
		else CHECK(std::fabs(double(a.size()) / double(o.n) - 1) < .02, "%s: %zu statt %zu", name, a.size(), o.n); };
	same(protoGame().world.inst, kOldInst, "Baeume"); std::vector<Inst> wiese; wiese.reserve(protoGame().world.grass.size() + 4096); { const auto& weg = protoGame().world.gemaeht; size_t g = 0; for (const Inst& i : protoGame().world.grass) { while (g < weg.size() && weg[g].first == wiese.size()) wiese.push_back(weg[g++].second); wiese.push_back(i); } while (g < weg.size()) wiese.push_back(weg[g++].second); for (const auto& q : weg) CHECK(brettSite(protoGame().world, q.second.x.p, 0) || realmAt(q.second.x.p) == Realm::Valley ? brettSite(protoGame().world, q.second.x.p, 0) || beetSite(q.second.x.p.x, q.second.x.p.y, 0) : samenSite(q.second.x.p.x, q.second.x.p.y, 0) || len(q.second.x.p.xy() - horstP().xy()) < kHorstR + .6f, "gemaeht abseits von Sternblumen, Horst und Dorfbrettern bei %.1f %.1f", double(q.second.x.p.x), double(q.second.x.p.y)); }
	same(wiese, kOldGrass, "Wiese"); // die Beete der Sternblumen und der Horst sind erst nachtraeglich gemaeht: mit ihren Halmen ist es wieder die alte Wiese
	 for (const Inst& i : protoGame().world.grass) if (realmAt(i.x.p) == Realm::Valley) CHECK(!lotBare(Realm::Valley, i.x.p.x, i.x.p.y), "Gras auf einem Bauplatz bei %.1f %.1f", double(i.x.p.x), double(i.x.p.y));
}

TEST(outland_naht, "Gelaende: am Rand des Tals laufen Boden, Weg und Gras ohne Naht ins naechste Land") {
	const Terrain& t = protoGame().world.terrain; struct Ecke { Vertex v; bool tal, land; }; std::map<std::pair<int, int>, Ecke> E; auto key = [](V3 p) { return std::pair{int(std::lround(p.x * 100)), int(std::lround(p.y * 100))}; }; auto rand = [](V3 p) { return std::fabs(std::max(std::fabs(p.x), std::fabs(p.y)) - 320.f) < .01f; };
	auto lies = [&](const Mesh& M, bool tal) { for (uint32_t i : M.i) if (const Vertex& v = M.v[i]; rand(v.p)) { Ecke& e = E[key(v.p)]; if (tal) { e.v = v; e.tal = true; } else if (!e.land && e.tal) { e.land = true; const Vertex& a = e.v; if (v.c.a > .99f) continue; /* hier ist beides noch altes Tal */
		CHECK(a.u >= 900, "%.0f %.0f: das Tal zeichnet noch seine Wiese", double(v.p.x), double(v.p.y)); CHECK(std::fabs(a.u - v.u) < .3f && std::fabs(a.v - v.v) < .3f && std::fabs(a.c.r - v.c.r) + std::fabs(a.c.g - v.c.g) + std::fabs(a.c.b - v.c.b) < .12f && std::fabs(a.c.a - v.c.a) < .02f, "%.1f %.1f: Art %.2f/%.2f, Wegrand %.2f/%.2f, Farbe %.3f/%.3f, Anteil %.2f/%.2f", double(v.p.x), double(v.p.y), double(a.u), double(v.u), double(a.v), double(v.v), double(a.c.g), double(v.c.g), double(a.c.a), double(v.c.a)); } } };
	const int n = Terrain::N / 32; for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) if (x == 0 || y == 0 || x == n - 1 || y == n - 1) { Mesh M; t.chunk(x, y, 32, M); lies(M, true); }
	for (int y = 5; y <= 10; ++y) for (int x = 5; x <= 10; ++x) if (x == 5 || y == 5 || x == 10 || y == 10) { Geo g; landTile(x, y, 0, g); lies(g[Mat::Terrain], false); }
	size_t beide = 0; for (const auto& [k, e] : E) beide += e.tal && e.land; CHECK(beide > 900, "%zu gemeinsame Ecken", beide);
	// der Weg durchs Nebeltor liegt auf beiden Seiten im Bild, und das Gras steht in den Ecken des alten Quadrats so dicht wie gleich dahinter
	size_t in = 0, aus = 0; const float zg = kLandHalf / kTurfTile; for (int i = -12; i < 12; ++i) for (int j = -12; j < 12; ++j) { const float mx = (float(i) + .5f) * kTurfTile, my = (float(j) + .5f) * kTurfTile; if (std::hypot(mx, my) < 380) continue; const bool drin = std::max(std::fabs(mx), std::fabs(my)) < 320; if (!drin && std::max(std::fabs(mx), std::fabs(my)) > 360) continue; std::vector<Plant> P; turfTile(int(zg) + i, int(zg) + j, P); for (const Plant& p : P) if (std::fabs(p.p.z - t.height(p.p.x, p.p.y)) > .12f) { CHECK(false, "Halm schwebt bei %.1f %.1f: %.2f statt %.2f", double(p.p.x), double(p.p.y), double(p.p.z), double(t.height(p.p.x, p.p.y))); break; } (drin ? in : aus) += P.size() > 200; }
	CHECK(in >= 12, "nur %zu Kacheln Gras in den Ecken, dahinter %zu", in, aus);
}
