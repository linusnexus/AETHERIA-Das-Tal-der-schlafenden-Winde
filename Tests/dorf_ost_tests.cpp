// Doerfer im Osten und Sueden (Ebbe, Windhalm, Rosenried): Haeuser, Leute, Tagesplaene, Dreiecke, Wege.
// Jedes Dorf wird nur geprueft, wenn es schon Haeuser hat. Die Regeln gelten fuer alle neuen Doerfer, die Liste laesst sich erweitern.
#include "spiel.h"
#include "Aether/Hamlet.h"
#include <map>
#include <set>
bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run);
World& theWorld();
namespace {
const char* const kMine[] = {"ebbe", "windhalm", "rosenried"};
std::vector<size_t> mine() { std::vector<size_t> o; for (size_t h = 0; h < hamlets().size(); ++h) for (const char* id : kMine) if (std::string(hamlets()[h].id) == id) o.push_back(h); return o; }
int villageOf(size_t h) { for (size_t v = 0; v < villages().size(); ++v) if (hamletOf(v) == int(h)) return int(v); return -1; }
std::vector<int> folkOf(size_t h) { std::vector<int> o; for (size_t i = 0; i < folkDefs().size(); ++i) if (folkDefs()[i].village >= 0 && hamletOf(size_t(folkDefs()[i].village)) == int(h)) o.push_back(int(i)); return o; }
const FolkStep& stepAt(const FolkDef& d, float hour) { const FolkStep* q = &d.steps.back(); for (const FolkStep& s : d.steps) if (s.hour <= hour) q = &s; return *q; } // vor dem ersten Schritt gilt der letzte vom Vorabend
}

TEST(dorfost_plan, "Doerfer Ost: sechs bis acht Haeuser, Laden, Schmiede und Rasthaus mit Wirt, acht bis zehn Leute mit Bett, Tagesplan und Worten") {
	protoGame(); CHECK(!mine().empty(), "kein Dorf gebaut"); for (size_t h : mine()) {
		const HamletDef& H = hamlets()[h]; const HamletPlan& P = hamletPlan(h); const char* id = H.id; CHECK(H.houses.size() >= 6 && H.houses.size() <= 8, "%s: %zu Haeuser", id, H.houses.size()); CHECK(std::string(H.hello).size() > 20 && std::string(H.name).size() > 2, "%s: Name oder Gruss fehlt", id);
		std::set<std::string> houses, kinds; for (const HamletHouse& q : H.houses) { CHECK(houses.insert(q.id).second, "%s: Haus %s doppelt", id, q.id); kinds.insert(q.kind); CHECK(P.spot(std::string(q.id) + ".bett") || P.spot(std::string(q.id) + ".bett1") || P.spot(std::string(q.id) + ".bettwirt"), "%s.%s: kein Bett", id, q.id); } CHECK(kinds.size() >= 5, "%s: nur %zu Hausarten", id, kinds.size());
		int kindOf[4] = {}; for (const HamletTrade& t : P.trades) { ++kindOf[size_t(t.kind) % 4]; CHECK(t.keeper >= 0, "%s: niemand steht hinter %s", id, t.id.c_str()); } CHECK(kindOf[size_t(Trade::Shop)] == 1 && kindOf[size_t(Trade::Smith)] == 1 && kindOf[size_t(Trade::Rest)] == 1, "%s: Laden %d, Werkbank %d, Rasthaus %d", id, kindOf[size_t(Trade::Shop)], kindOf[size_t(Trade::Smith)], kindOf[size_t(Trade::Rest)]);
		CHECK(P.smokes.size() >= 4 && P.hearths.size() >= 4, "%s: %zu Kamine, %zu Feuer", id, P.smokes.size(), P.hearths.size());
		const std::vector<int> F = folkOf(h); CHECK(F.size() >= 8 && F.size() <= 10, "%s: %zu Leute", id, F.size()); std::set<std::string> beds, names, coats; std::set<std::string> homes;
		for (int f : F) { const FolkDef& d = folkDefs()[size_t(f)]; const char* n = d.name; CHECK(names.insert(n).second, "%s doppelt", n); CHECK(d.age > 3 && *d.job && *d.trait && *d.garb && d.bonds.size() >= 2, "%s: Alter, Beruf, Eigenheit, Kleidung oder Verhaeltnis fehlt", n); CHECK(houses.count(d.home), "%s wohnt in «%s», das gibt es nicht", n, d.home); homes.insert(d.home);
			CHECK(d.talk.size() >= 3 && d.talk.size() <= 5 && d.meet.size() >= 2 && !d.nights.empty() && !d.rains.empty(), "%s: %zu Worte, %zu Begruessungen, %zu nachts, %zu bei Regen", n, d.talk.size(), d.meet.size(), d.nights.size(), d.rains.size());
			bool warden = false; for (const FolkWord& q : d.news) warden |= std::string(q.fact).rfind("boss.", 0) == 0 && std::string(q.fact).find(".siege") != std::string::npos; CHECK(warden, "%s weiss nichts von den Huetern des Gebiets", n);
			for (const FolkBond& b : d.bonds) { bool there = false; for (int g : F) there |= std::string(folkDefs()[size_t(g)].name) == b.who; CHECK(there && std::string(b.who) != n, "%s kennt «%s», der nicht im Dorf wohnt", n, b.who); }
			char key[64]; snprintf(key, sizeof key, "%06x %06x %06x", d.wear.coat, d.wear.shirt, d.wear.pants); CHECK(coats.insert(key).second, "%s traegt dasselbe wie jemand anderes", n);
			CHECK(d.steps.size() >= 6, "%s: nur %zu Schritte am Tag", n, d.steps.size()); float last = -1; const HamletSpot* bed = nullptr; for (const FolkStep& s : d.steps) { CHECK(s.hour > last && s.hour < 24, "%s: Stunden nicht aufsteigend bei %s", n, s.spot); last = s.hour; const HamletSpot* q = P.spot(s.spot); CHECK(q, "%s: Platz «%s» gibt es nicht", n, s.spot); if (q && q->act == Act::Sleep) { bed = q; CHECK(beds.insert(s.spot).second, "%s: im Bett %s liegt schon jemand", n, s.spot); CHECK(std::string(s.spot).rfind(std::string(d.home) + ".", 0) == 0, "%s schlaeft nicht daheim, sondern in %s", n, s.spot); } }
			CHECK(bed, "%s hat kein Bett", n); const HamletSpot* wet = P.spot(d.wet); CHECK(wet, "%s: Regenplatz «%s» gibt es nicht", n, d.wet); if (d.trade != Trade::None) { bool behind = false; for (const FolkStep& s : d.steps) if (const HamletSpot* q = P.spot(s.spot)) for (const HamletTrade& t : P.trades) behind |= t.kind == d.trade && dist(q->p, t.p) < 2.6f; CHECK(behind, "%s steht nie am eigenen Handelsplatz", n); } }
		for (const HamletHouse& q : H.houses) CHECK(homes.count(q.id), "%s.%s: hier wohnt niemand", id, q.id);
		for (float hour = 0; hour < 24; hour += .25f) { std::map<std::string, const char*> at; for (int f : F) { const FolkDef& d = folkDefs()[size_t(f)]; if (d.steps.empty()) continue; const char* s = stepAt(d, hour).spot; const auto r = at.insert({s, d.name}); CHECK(r.second, "%s: um %.2f Uhr stehen %s und %s beide auf %s", id, double(hour), r.first->second, d.name, s); } }
	}
}

TEST(dorfost_dreiecke, "Doerfer Ost: aus der Naehe und aus der Ferne im Rahmen, jedes Haus hat Einrichtung, Fernstufe und Lampen fuer die Nacht") {
	const World& w = protoGame().world; std::vector<Light> L; hamletLights(L); for (size_t h : mine()) {
		const HamletDef& H = hamlets()[h]; const HamletPlan& P = hamletPlan(h); const int v = villageOf(h); CHECK(v >= 0, "%s steht nicht in villages()", H.id); if (v < 0) continue; Geo nah, shell, away; hamletGeo(w, size_t(v), 0, nah); hamletGeo(w, size_t(v), 1, shell); hamletGeo(w, size_t(v), 2, away);
		printf("  %s: nah %zu, Huelle %zu, fern %zu Dreiecke\n", H.id, nah.triangles(), shell.triangles(), away.triangles()); if (shell.triangles() > kHamletNear || nah.triangles() > 2 * kHamletNear || away.triangles() > kHamletAway) { std::map<int, int> cnt; for (const BlockSet& b : w.sets) if (b.village == v) ++cnt[b.block]; for (const auto& c : cnt) { const Block& b = w.blocks[size_t(c.first)]; printf("    %-22s x%d  Huelle %6zu  Einrichtung %6zu  fern %5zu\n", b.id.c_str(), c.second, b.full.triangles(), b.room.triangles(), b.away.triangles()); } } CHECK(shell.triangles() <= kHamletNear && shell.triangles() > 20000, "%s: %zu Dreiecke Huelle", H.id, shell.triangles()); CHECK(nah.triangles() <= 2 * kHamletNear, "%s: %zu Dreiecke mit aller Einrichtung", H.id, nah.triangles()); /* Massstab Heimholz: Huelle 81533, mit Einrichtung 165338 */ CHECK(away.triangles() <= kHamletAway && away.triangles() > 200, "%s: %zu Dreiecke aus der Ferne", H.id, away.triangles());
		CHECK(nah.triangles() > shell.triangles() + 800 * H.houses.size(), "%s: Einrichtung zu duenn (%zu Dreiecke fuer %zu Haeuser)", H.id, nah.triangles() - shell.triangles(), H.houses.size());
		for (size_t i = 0; i < H.houses.size(); ++i) { const HouseKind* K = houseKind(H.houses[i].kind); CHECK(K, "%s: Hausart %s fehlt", H.id, H.houses[i].kind); if (!K) continue; int in = 0, out = 0; const float r = std::max(K->size.x, K->size.y) + 3; for (const Light& l : L) if (distXY(l.p, P.houses[i].p) < r && std::fabs(l.p.z - P.houses[i].p.z) < 12) (l.indoor ? in : out) += l.nightOnly; CHECK(in >= 1 && out >= 1, "%s.%s: nachts %d Lampen innen, %d aussen", H.id, H.houses[i].id, in, out); }
	}
}

TEST(dorfost_wege, "Doerfer Ost: vom Zugang zu Fuss an jeden Platz jedes Hauses und zurueck, kein Bett haengt in der Luft") {
	World& w = theWorld(); std::vector<bool> was; for (DynBox& b : w.col.boxes) { was.push_back(b.on); b.on = false; }
	for (size_t h : mine()) {
		const HamletDef& H = hamlets()[h]; const HamletPlan& P = hamletPlan(h); int start = -1; for (const Place& q : w.places) if (q.id == H.id) start = q.nav; CHECK(start >= 0, "%s: kein Zugang", H.id); if (start < 0) continue; const std::string access = w.nav.n[size_t(start)].id;
		Mover m; m.teleport(w.nav.n[size_t(start)].p + V3{0, 0, .1f}, 0); std::set<std::string> seen; int walked = 0; bool ok = true;
		for (const HamletHouse& q : H.houses) { const std::string in = std::string(H.id) + "." + q.id + ".innen"; CHECK(w.nav.find(in) >= 0, "%s: Wegpunkt fehlt", in.c_str()); if (w.nav.find(in) >= 0 && ok) { ok = walkTo(w, m, in, 240, true); ++walked; } }
		for (const HamletSpot& s : P.spots) { const int n = w.nav.find(s.node); CHECK(n >= 0, "%s: Platz %s haengt an «%s», den gibt es nicht", H.id, s.id.c_str(), s.node.c_str()); if (n < 0) continue; const V3 np = w.nav.n[size_t(n)].p; CHECK(distXY(np, s.p) < 3.4f && std::fabs(np.z - s.p.z) < 1.3f, "%s: Platz %s liegt %.1f m vom Wegpunkt %s", H.id, s.id.c_str(), double(dist(np, s.p)), s.node.c_str());
			const RayHit d = w.col.ray(s.p + V3{0, 0, .3f}, {0, 0, -1}, 1.6f); const float z = d.hit ? d.p.z : w.ground(s.p); CHECK(s.p.z - z < 1.25f && s.p.z - z > -.3f, "%s: Platz %s schwebt %.2f m ueber dem Boden", H.id, s.id.c_str(), double(s.p.z - z));
			if (!seen.insert(s.node).second || !ok) continue; ok = walkTo(w, m, s.node, 240, true); ++walked; CHECK(!ok || dist(m.p, np) < 1.4f, "%s: bei %s angekommen, aber %.1f m daneben", H.id, s.node.c_str(), double(dist(m.p, np))); }
		if (ok) ok = walkTo(w, m, access, 300, true); CHECK(ok && walked >= int(H.houses.size()) * 3, "%s: nur %d Wege gegangen", H.id, walked);
	}
	size_t i = 0; for (DynBox& b : w.col.boxes) b.on = was[i++];
}
TEST(dorf_kein_moosfels, "Doerfer und Plaetze: Kohle, Schlacke, Herde und lose Steine tragen ihre eigene Farbe. Mat::Rock liest die Farbe als Maske (r Fels, g Pfad, b Schnee) und macht aus jeder dunklen Gras") {
	Game& g = fresh(); auto gras = [](const Geo& q) { size_t n = 0; for (const Vertex& v : q[Mat::Rock].v) n += v.u <= 900 && v.c.r < .42f && v.c.g < .35f && v.c.b < .35f; return n; };
	for (size_t v = 0; v < villages().size(); ++v) if (hamletOf(v) >= 0) { Geo n; hamletGeo(g.world, v, 0, n); const size_t k = gras(n); CHECK(k == 0, "%s: %zu Ecken werden gruen", villages()[v].id, k); }
	for (const Geo& q : g.world.geos) for (const char* id : {"untere.muehle", "wechselstation", "bauplatz", "tore", "himmel.portal", "tiefe.portal"}) if (q.id == id) { const size_t k = gras(q); CHECK(k == 0, "%s: %zu Ecken werden gruen", id, k); }
}

// Auf alten Plaetzen stehen jetzt Oefen, Masten und Tresen. Wer dort gespeichert hat, wacht darin auf und muss herauskommen
namespace aether { void platzFrei(const Game& g, Mover& m); } // Save.cpp, laeuft bei jedem Laden
TEST(dorf_platz_heraus, "Doerfer: wer an irgendeiner Stelle eines Dorfplatzes aufwacht, kommt gehend oder springend weg") {
	Game& g = fresh(); g.rebuild(); const MoveEnv e = g.env(); for (size_t h = 0; h < hamlets().size(); ++h) { const V3 c = hamletPlan(h).at.p; int punkte = 0, fest = 0, versetzt = 0; V3 wo{}; for (int gx = -5; gx <= 5; ++gx) for (int gy = -5; gy <= 5; ++gy) { V3 p{c.x + 1.8f * float(gx), c.y + 1.8f * float(gy), 0}; if (distXY(p, c) > 9.2f) continue; p.z = g.world.terrain.height(p.x, p.y) + .05f; ++punkte; Mover auf; auf.teleport(p, 0); platzFrei(g, auf); if (distXY(auf.p, p) > .1f) { ++versetzt; CHECK(distXY(auf.p, p) < 7, "%s: %.1f m weit versetzt", hamlets()[h].id, double(distXY(auf.p, p))); } bool raus = false; for (int r = 0; r < 8 && !raus; ++r) { Mover m; m.teleport(auf.p, 0); for (int i = 0; i < 30 * 5 && !raus; ++i) { MoveInput in; in.wish = yawDir(kTau * float(r) / 8); in.jump = i % 20 == 10; in.jumpHeld = i % 20 >= 10 && i % 20 < 16; m.tick(1 / 30.f, in, e); raus = distXY(m.p, auf.p) > 3; } } if (!raus) { ++fest; wo = p; } }
		printf("  %-12s %d Stellen, %d beim Laden versetzt, %d ohne Ausweg\n", hamlets()[h].id, punkte, versetzt, fest); CHECK(fest == 0, "%s: %d von %d Stellen ohne Ausweg, zuletzt %.1f %.1f %.1f", hamlets()[h].id, fest, punkte, double(wo.x), double(wo.y), double(wo.z)); }
}
TEST(dorf_platz_laden, "Doerfer: ein Spielstand mitten auf einem zugebauten Dorfplatz laesst sich laden, und die Figur kann gehen") {
	Game& g = fresh(); int nr = -1; for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == "aschbrunn") nr = int(h); CHECK(nr >= 0, "Aschbrunn fehlt"); if (nr < 0) return; const V3 c = hamletPlan(size_t(nr)).at.p; tp(g, {c.x, c.y, g.world.terrain.height(c.x, c.y) + .05f}); g.players[0].m.lastSafe = g.players[0].m.p; const std::string s = g.save(); CHECK(g.load(s), "laedt nicht"); const V3 p = g.players[0].m.p; CHECK(distXY(p, c) > .5f && distXY(p, c) < 7, "steht %.1f m neben der Mitte", double(distXY(p, c))); bool raus = false; for (int r = 0; r < 8 && !raus; ++r) { tp(g, p); for (int i = 0; i < 30 * 4 && !raus; ++i) { Player& P = g.players[0]; P.in = {}; P.in.wish = yawDir(kTau * float(r) / 8); g.tick(1 / 30.f); g.events.clear(); raus = distXY(P.m.p, p) > 3; } } CHECK(raus, "kommt nicht weg");
}
