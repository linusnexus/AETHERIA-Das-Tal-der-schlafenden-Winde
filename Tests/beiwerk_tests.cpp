// Beiwerk: das neue Gruen im Tal, auf Elysara und in Umbrael. Heile Netze mit mittlerer Fassung, eigene Liste, auf dem Boden, frei von Wegen, Beeten, Haeusern und Plaetzen.
#include "test.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Grund.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Realm.h"
#include "Aether/Samen.h"
#include <cmath>
#include <map>
#include <set>
using namespace aether;

static bool neu(const World& w, const Inst& i) { return w.protos[i.proto].id.rfind("neu.", 0) == 0; }

TEST(beiwerk_netze, "Beiwerk: jede neue Vorlage ist heil, hat eine leichtere mittlere Fassung und kommt vor") {
	const World& w = protoGame().world; std::map<int, int> n; for (const Inst& i : w.beiwerk) ++n[i.proto]; int arten = 0;
	for (size_t p = 0; p < w.protos.size(); ++p) { const Geo& g = w.protos[p]; if (g.id.rfind("neu.", 0) != 0) continue; ++arten; const bool halme = g.id.find("gras") != std::string::npos; /* die duennt der Zeichner selbst aus */ CHECK(p < w.mittel.size() && (halme ? w.mittel[p].id.empty() : w.mittel[p].id == g.id + "~mittel"), "%s ohne mittlere Fassung", g.id.c_str()); const Geo& m = w.mittel[p]; CHECK(n[int(p)] > 0, "%s steht nirgends", g.id.c_str());
		CHECK(g.triangles() > 20 && g.triangles() <= 7000, "%s: %zu Dreiecke", g.id.c_str(), g.triangles()); if (!halme) CHECK(m.triangles() > 0 && m.triangles() * 10 <= g.triangles() * 7, "%s mittel: %zu von %zu", g.id.c_str(), m.triangles(), g.triangles());
		for (const Geo* q : {&g, &m}) for (const Mesh& M : q->m) { bool ok = M.i.size() % 3 == 0; for (uint32_t x : M.i) ok = ok && x < M.v.size(); for (const Vertex& v : M.v) ok = ok && std::isfinite(v.p.x + v.p.y + v.p.z + v.n.x + v.n.y + v.n.z + v.u + v.v + v.c.r + v.c.g + v.c.b + v.c.a) && std::fabs(len(v.n) - 1) < .05f; CHECK(ok, "%s: kaputte Zahlen", q->id.c_str()); } }
	CHECK(arten >= 30, "%d neue Vorlagen", arten); printf("  %d Vorlagen, %zu Standorte\n", arten, w.beiwerk.size());
}

TEST(beiwerk_liste, "Beiwerk: neue Pflanzen stehen nur in ihrer eigenen Liste") {
	const World& w = protoGame().world; for (const Inst& i : w.inst) CHECK(!neu(w, i), "%s in inst", w.protos[i.proto].id.c_str()); for (const Inst& i : w.grass) CHECK(!neu(w, i), "%s in grass", w.protos[i.proto].id.c_str()); for (const Inst& i : w.beiwerk) CHECK(neu(w, i) && &w.orte(i.proto) == &w.beiwerk, "%s im Beiwerk", w.protos[i.proto].id.c_str());
}

TEST(beiwerk_boden, "Beiwerk: nichts schwebt, nichts steht auf Wegen, Beeten, Bauplaetzen oder in Arenen") {
	const World& w = protoGame().world; const Terrain& t = w.terrain; size_t je[3] = {}; for (const Inst& i : w.beiwerk) { const V3 p = i.x.p; const std::string& id = w.protos[i.proto].id; const Realm r = realmAt(p); const bool nass = id.find("seerose") != std::string::npos; CHECK(i.scale > .3f && i.scale < 2, "%s: Groesse %.2f", id.c_str(), i.scale);
		if (id.rfind("neu.tal.", 0) == 0) { ++je[0]; CHECK(r == Realm::Valley, "%s steht nicht im Tal", id.c_str()); const float h = t.height(p.x, p.y); if (nass) CHECK(p.z > h + .2f, "Seerose auf dem Trockenen bei %.1f %.1f", p.x, p.y); else CHECK(p.z < h + .1f && p.z > h - .8f, "%s bei %.1f %.1f: %.2f ueber dem Boden", id.c_str(), p.x, p.y, p.z - h);
			CHECK(!beetSite(p.x, p.y, 0), "%s im Beet einer Sternblume", id.c_str()); CHECK(!lotBare(Realm::Valley, p.x, p.y), "%s auf einem Bauplatz", id.c_str()); for (const Polyline& l : t.trails) if (const PolyHit q = Terrain::nearest(l, p.x, p.y); q.d < q.w - .35f && id != "neu.tal.wurzel" /* die laufen flach quer darueber, ohne Kollision */) CHECK(false, "%s auf einem Weg bei %.1f %.1f", id.c_str(), p.x, p.y); if (id == "neu.tal.weide" || id == "neu.tal.eiche" || id == "neu.tal.stamm") CHECK(!arenaSite(t, p.x, p.y, .4f), "%s in einer Arena", id.c_str()); }
		else if (id.rfind("neu.himmel.", 0) == 0) { ++je[1]; CHECK(r == Realm::Sky && !samenSite(p.x, p.y, 0) && !lotBare(Realm::Sky, p.x, p.y), "%s bei %.1f %.1f", id.c_str(), p.x, p.y); } else { ++je[2]; CHECK(r == Realm::Deep && std::fabs(hollowField(p + V3{0, 0, .05f})) < .6f, "%s haengt in der Luft bei %.1f %.1f", id.c_str(), p.x, p.y); } }
	int schilf = 0; for (const Inst& i : w.beiwerk) if (w.protos[i.proto].id == "neu.tal.rohrkolben") { ++schilf; for (const char* s : {"steg", "seesteg"}) for (const Geo& g : w.geos) if (g.id.rfind(s, 0) == 0) for (const Tri& q : g.col) CHECK(len((q.a - i.x.p).xy()) > .9f || std::fabs(q.a.z - i.x.p.z) > 4, "Schilf am Steg bei %.1f %.1f", i.x.p.x, i.x.p.y); CHECK(len(i.x.p.xy() - V2{26.7f, -14.7f}) > 1.8f && len(i.x.p.xy() - V2{27.4f, -18.6f}) > 1.8f, "Schilf vor dem Steg am Weiher bei %.1f %.1f", i.x.p.x, i.x.p.y); } CHECK(schilf >= 12 && schilf < 140, "%d Schilfbueschel", schilf);
	for (const Geo& g : w.protos) if (g.id == "neu.tal.wurzel") { float hoch = 0; for (const Mesh& M : g.m) for (const Vertex& v : M.v) hoch = std::max(hoch, v.p.z); CHECK(hoch < .11f && g.col.empty(), "Wurzeln ueber dem Weg stehen im Weg: %.2f m", hoch); }
	CHECK(je[0] > 2500 && je[1] > 20000 && je[2] > 800, "Tal %zu, Elysara %zu, Umbrael %zu", je[0], je[1], je[2]); printf("  Tal %zu, Elysara %zu, Umbrael %zu\n", je[0], je[1], je[2]);
}
