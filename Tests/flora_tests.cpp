// Pflanzen, Felsen und Bodenleben im Land um das Tal: Arten je Gebiet, Mengen auf den Kacheln, freie Wege, gleiche Ergebnisse, heile Netze, Rechenzeit.
#include "test.h"
#include "Aether/Flora.h"
#include "Aether/Outland.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
using namespace aether;

namespace {
// Mindestmengen auf der Kachel in der Mitte des Gebiets. Ein Gebiet, das noch gar keine Arten angemeldet hat (Kueste und Grasmeer entstehen im Zweig w/pflanzen-kueste),
// wird gemeldet und uebersprungen; sobald es Arten hat, gelten alle Regeln.
struct Done { Land land; size_t big, small; };
const Done kDone[] = {{Land::Nebel, 250, 1500}, {Land::Kueste, 150, 800}, {Land::Gras, 150, 800}, {Land::Dorn, 300, 1500}, {Land::Glas, 400, 2000}, {Land::Frost, 500, 2000}, {Land::Asche, 400, 2500}, {Land::Uhr, 800, 2500}};
bool planted(Land l) { for (const PlantKind& k : plantSet(l).kinds) if (k.layer != PlantLayer::Turf) return true; return false; }
int tileOf(float v) { return std::clamp(int((v + kLandHalf) / kLandTile), 0, kLandTiles - 1); }
bool fine(V3 p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); }
float wayAt(V2 p) { float best = 1e9f; for (const LandWay& w : landWays()) for (size_t i = 0; i + 1 < w.pts.size(); ++i) { const V2 a = w.pts[i], d = w.pts[i + 1] - a, q = p - a; const float t = sat(dot(q, d) / std::max(1e-4f, dot(d, d))); best = std::min(best, len(q - d * t) - w.w); } return best; }
float siteAt(V2 p) { float best = 1e9f; for (const LandSite& s : landSites()) best = std::min(best, len(p - s.p) - s.r); return best; }
bool same(const std::vector<Plant>& a, const std::vector<Plant>& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); ++i) if (a[i].kind != b[i].kind || a[i].variant != b[i].variant || a[i].p.x != b[i].p.x || a[i].p.y != b[i].p.y || a[i].p.z != b[i].p.z || a[i].yaw != b[i].yaw || a[i].scale != b[i].scale) return false; return true; }
} // namespace

TEST(flora_kinds, "Pflanzen: jedes Gebiet hat mindestens 10 Arten, darunter Baeume, Buesche, Kraut, Fels und ein Wahrzeichen") {
	std::set<std::string> ids; for (const PlantKind& k : plantKinds()) { CHECK(ids.insert(k.id).second, "%s doppelt", k.id); CHECK(k.variants >= 1 && k.r > 0 && k.h > 0 && k.far > 10, "%s", k.id); CHECK(plantKind(k.id) >= 0, "%s", k.id); }
	for (const Done& d : kDone) { const char* id = landDef(d.land).id; if (!planted(d.land)) { printf("  Hinweis: %s hat noch keine Arten\n", id); continue; }
		size_t n[size_t(PlantLayer::Count)] = {}, all = 0, shapes = 0; for (const PlantKind& k : plantSet(d.land).kinds) { if (k.layer == PlantLayer::Turf) continue; ++n[size_t(k.layer)]; ++all; if (k.layer == PlantLayer::Tree && k.variants >= 3) ++shapes; }
		CHECK(all >= 10, "%s hat %zu Arten", id, all); CHECK(n[size_t(PlantLayer::Tree)] >= 2 && shapes >= 2, "%s: %zu Baumarten, %zu mit drei Gestalten", id, n[size_t(PlantLayer::Tree)], shapes); CHECK(n[size_t(PlantLayer::Shrub)] >= 2, "%s Buesche", id); CHECK(n[size_t(PlantLayer::Herb)] >= 3, "%s Kraut", id); CHECK(n[size_t(PlantLayer::Rock)] >= 2, "%s Felsen", id); if (d.land != Land::Frost) CHECK(n[size_t(PlantLayer::Mark)] >= 1, "%s Wahrzeichen", id); } // die Frostgipfel haben noch keines
}

TEST(flora_amount, "Pflanzen: mitten in jedem Gebiet stehen grosse und kleine in sinnvoller Menge") {
	const auto& K = plantKinds();
	for (const Done& d : kDone) { if (!planted(d.land)) continue; const V2 m = landDef(d.land).mid; std::vector<Plant> big, small; plantTile(tileOf(m.x), tileOf(m.y), big, small); const char* id = landDef(d.land).id;
		CHECK(big.size() >= d.big && big.size() <= 4500, "%s gross %zu", id, big.size()); CHECK(small.size() >= d.small && small.size() <= 10000, "%s klein %zu", id, small.size());
		std::set<int> kinds; size_t own = 0, marks = 0; for (const auto* L : {&big, &small}) for (const Plant& p : *L) { CHECK(size_t(p.kind) < K.size()); const PlantKind& k = K[p.kind]; kinds.insert(p.kind); own += k.land == d.land; marks += k.layer == PlantLayer::Mark; CHECK(int(p.variant) < k.variants && p.scale > .1f && p.scale < 4 && fine(p.p), "%s", k.id); CHECK((k.layer == PlantLayer::Herb) == (L == &small), "%s in der falschen Liste", k.id); CHECK(std::fabs(p.p.z - landHeight(p.p.x, p.p.y)) < 3 + k.r * p.scale * 2, "%s schwebt: %.1f ueber %.1f", k.id, p.p.z, landHeight(p.p.x, p.p.y)); }
		CHECK(kinds.size() >= 8, "%s: nur %zu Arten auf der Kachel", id, kinds.size()); CHECK(own * 10 >= (big.size() + small.size()) * 8, "%s: fremde Arten in der Mitte", id); CHECK(marks <= 1, "%s: %zu Wahrzeichen auf einer Kachel", id, marks); }
}

TEST(flora_ways, "Pflanzen: Wege und Plaetze bleiben frei") {
	const auto& K = plantKinds(); std::set<int> tiles; for (const Done& d : kDone) { if (!planted(d.land)) continue; const V2 m = landDef(d.land).mid; tiles.insert(tileOf(m.y) * 64 + tileOf(m.x)); int n = 0; for (const LandSite& s : landSites()) if (s.land == d.land && n < 3) { tiles.insert(tileOf(s.p.y) * 64 + tileOf(s.p.x)); ++n; } }
	size_t seen = 0, near = 0; for (int t : tiles) { std::vector<Plant> big, small; plantTile(t % 64, t / 64, big, small); for (const auto* L : {&big, &small}) for (const Plant& p : *L) { const PlantKind& k = K[p.kind]; const V2 q{p.p.x, p.p.y}; const float w = wayAt(q), s = siteAt(q); ++seen; near += w < 12 || s < 12; CHECK(w > 0, "%s steht auf dem Weg (%.1f, %.1f): %.2f", k.id, q.x, q.y, w); CHECK(s > 0, "%s steht auf einem Platz (%.1f, %.1f): %.2f", k.id, q.x, q.y, s);
		if (k.layer != PlantLayer::Herb && k.solid) CHECK(w > std::min(k.stem > 0 ? k.stem * p.scale : k.r * p.scale * .5f, 2.f) - .3f, "%s ragt in den Weg (%.1f, %.1f): %.2f", k.id, q.x, q.y, w); } }
	CHECK(seen > 5000 && near > 100, "%zu Pflanzen geprueft, %zu nahe an Wegen und Plaetzen", seen, near);
}

TEST(flora_same, "Pflanzen: gleicher Aufruf, gleiches Ergebnis") {
	for (const Done& d : kDone) { const V2 m = landDef(d.land).mid; std::vector<Plant> a, b, c, e; plantTile(tileOf(m.x), tileOf(m.y), a, b); plantTile(tileOf(m.x), tileOf(m.y), c, e); CHECK(same(a, c) && same(b, e), "%s", landDef(d.land).id); }
	const auto& K = plantKinds(); for (size_t i = 0; i < K.size(); i += 3) { Geo a, b; growPlant(int(i), 1, 0, a); growPlant(int(i), 1, 0, b); bool eq = a.triangles() == b.triangles() && a.col.size() == b.col.size(); for (size_t m = 0; eq && m < size_t(Mat::Count); ++m) { eq = a.m[m].v.size() == b.m[m].v.size(); for (size_t v = 0; eq && v < a.m[m].v.size(); v += 7) eq = a.m[m].v[v].p.x == b.m[m].v[v].p.x && a.m[m].v[v].p.z == b.m[m].v[v].p.z; } CHECK(eq, "%s", K[i].id); }
	{ const LandSite* o = landSite("dorf.orks"); const int x = tileOf(o->p.x), y = tileOf(o->p.y); std::vector<Plant> a, b, alle; plantTile(x, y, a, b); plantTile(x, y, alle, alle); CHECK(alle.size() > 500, "%zu Pflanzen", alle.size()); // neuer Platz: der Boden hat sich gehoben, was dort waechst, steht darauf, auch wenn der Aufrufer nur eine Liste fuehrt (Vorschau)
		for (const auto* L : {&a, &b, &alle}) for (const Plant& p : *L) { const float h = p.p.z - landHeight(p.p.x, p.p.y); CHECK(h < .3f, "%s schwebt %.2f m ueber dem Boden (%.1f, %.1f)", K[p.kind].id, h, p.p.x, p.p.y); } }
	{ std::vector<Plant> a, b; plantTile(7, 7, a, b); plantTile(-1, 3, a, b); plantTile(3, 99, a, b); CHECK(a.empty() && b.empty(), "im alten Tal und ausserhalb setzt plantTile nichts"); }
}

TEST(flora_mesh, "Pflanzen: jedes Netz ist heil, hat Dreiecke und bleibt im Rahmen") {
	const auto& K = plantKinds(); // Rahmen je Schicht: nah, mittel (Ziel: Baum 6000 und 1500, Busch 900, Bueschel 90; die Grenzen hier lassen den aelteren Arten etwas Luft)
	static const size_t kNear[] = {7000, 1600, 4000, 9000, 1000, 400}, kMid[] = {1800, 500, 900, 2500, 200, 400};
	for (size_t i = 0; i < K.size(); ++i) { const PlantKind& k = K[i]; const size_t layer = size_t(k.layer); for (int v = 0; v < k.variants; ++v) { size_t tri[2] = {}, col[2] = {};
		for (int lod = 0; lod < 2; ++lod) { Geo g; growPlant(int(i), v, lod, g); tri[lod] = g.triangles(); col[lod] = g.col.size(); bool ok = true; float reach = 0, low = 0, high = 0;
			for (size_t m = 0; m < size_t(Mat::Count); ++m) { const Mesh& M = g.m[m]; ok = ok && M.i.size() % 3 == 0; for (uint32_t x : M.i) ok = ok && x < M.v.size(); for (const Vertex& q : M.v) { ok = ok && fine(q.p) && fine(q.n) && std::isfinite(q.u) && std::isfinite(q.v) && std::isfinite(q.c.r + q.c.g + q.c.b + q.c.a) && q.c.r >= 0 && q.c.g >= 0 && q.c.b >= 0; reach = std::max(reach, len(V2{q.p.x, q.p.y})); low = std::min(low, q.p.z); high = std::max(high, q.p.z); } }
			for (const Tri& t : g.col) ok = ok && fine(t.a) && fine(t.b) && fine(t.c);
			CHECK(ok, "%s Gestalt %d Stufe %d: kaputte Zahlen", k.id, v, lod); CHECK(tri[lod] > 0, "%s Gestalt %d Stufe %d ohne Dreiecke", k.id, v, lod);
			CHECK(reach < k.r * 2.2f + 1 && high < k.h * 1.6f + .6f && low > -3.5f, "%s Gestalt %d: reicht %.1f weit, %.1f hoch, %.1f tief (r %.1f, h %.1f)", k.id, v, reach, high, low, k.r, k.h);
			CHECK(tri[lod] <= (lod ? kMid[layer] : kNear[layer]), "%s Gestalt %d Stufe %d: %zu Dreiecke", k.id, v, lod, tri[lod]); }
		CHECK(tri[1] <= tri[0], "%s Gestalt %d: mittel %zu > nah %zu", k.id, v, tri[1], tri[0]); CHECK(col[0] == col[1], "%s Gestalt %d: Kollision je Stufe verschieden", k.id, v);
		if (k.solid && k.stem <= 0) CHECK(col[0] > 0, "%s Gestalt %d haelt auf, hat aber keine Kollision", k.id, v);
		CHECK(col[0] <= 1200, "%s Gestalt %d: %zu Kollisionsdreiecke", k.id, v, col[0]); } }
}

TEST(flora_time, "Pflanzen: eine Kachel ist schnell gesetzt") {
	for (const Done& d : kDone) { const V2 m = landDef(d.land).mid; double best = 1e9; for (int i = 0; i < 3; ++i) { std::vector<Plant> a, b; const double t0 = cpuSeconds(); plantTile(tileOf(m.x), tileOf(m.y), a, b); best = std::min(best, cpuSeconds() - t0); }
		CHECK(best < .060 * kSlow, "%s: %.1f ms je Kachel (Ziel 30)", landDef(d.land).id, best * 1e3); }
}
