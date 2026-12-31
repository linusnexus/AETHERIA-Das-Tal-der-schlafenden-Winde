// Doerfer im Westen und Sueden (Aschbrunn, Stundenbrunn, Siebenwimpel, Winterruh): Bau, Leute, Wege, Handel und ein ganzer Tag.
#include "spiel.h"
#include "Aether/Hamlet.h"
#include "Aether/Market.h"
#include <map>
#include <set>
extern World& theWorld(); extern bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run);
namespace {
struct Dorf { const char* id; std::vector<const char*> hueter; }; // Hueter des Gebiets: jeder im Dorf weiss etwas ueber mindestens einen
const std::vector<Dorf> kDoerfer = {{"aschbrunn", {"boss.schlacke.siege", "boss.aschenbraut.siege", "boss.vharok.siege"}},
	{"stundenbrunn", {"boss.zeigerstich.siege", "boss.sandmann.siege", "boss.orun.siege"}},
	{"winterruh", {"boss.reif.siege", "boss.frostine.siege", "boss.firnvater.siege"}},
	{"siebenwimpel", {"boss.trommler.siege", "boss.siebenschnur.siege", "boss.skerrin.siege"}}};
int nummer(const char* id) { for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == id) return int(h); return -1; }
size_t ort(int h) { return villages().size() - hamlets().size() + size_t(h); } // Nummer in villages()
size_t dreiecke(const Geo& g) { size_t n = 0; for (const Mesh& m : g.m) n += m.i.size() / 3; return n; }
bool volkshaus(const std::string& haus) { return haus == "stammhaus" || haus == "hauerhalle" || haus == "steinhalle"; } // Haeuser der Zugezogenen kommen zu den sechs bis acht dazu (voelker_tests.cpp)
std::vector<const FolkDef*> leute(int h) { std::vector<const FolkDef*> o; for (const FolkDef& f : folkDefs()) if (f.village == int(ort(h))) o.push_back(&f); return o; }
void offen(Game& g) { for (size_t k = 1; k < kLands; ++k) g.f.set(std::string("tor.") + landDef(Land(k)).id, 1); } // sonst wirft die Sturmwand hinaus

void tag(const char* id, const char* nur = nullptr /* nur die Leute dieses Hauses */) {
	const int h = nummer(id); CHECK(h >= 0, "%s steht nicht", id); if (h < 0) return; const size_t v = ort(h); Game& g = fresh(); offen(g); g.peaceful = true; const V3 at = hamletPlan(size_t(h)).at.at({14, 3.5f, .3f}); tp(g, at); g.hour = 5.f; g.hoursPerSec = 1 / 40.f; for (Npc& n : g.npcs) if (n.folk() >= 0 && !n.day.empty()) g.npcPlace(n);
	std::map<std::string, std::set<int>> acts, spots; std::map<std::string, V3> last; std::map<std::string, std::set<int>> soll; /* Plaetze, an denen man ankommt und bleibt; beim Spielen laeuft man herum */ int jumps = 0; std::string js;
	for (float t = 0; t < 40 * 19.3f; t += .05f) { g.tick(.05f); g.events.clear(); g.weatherT = 1e6f; g.weather = Weather::Clear; if (int(t * 20) % 40 == 0) tp(g, at);
		for (const Npc& n : g.npcs) if (const int i = n.folk(); i >= 0 && folkDefs()[size_t(i)].village == int(v) && (!nur || std::string(folkDefs()[size_t(i)].home) == nur)) { acts[n.name].insert(int(n.act)); if (soll[n.name].empty()) for (size_t k = 0; k < n.day.size(); ++k) if (n.day[k].act != Act::Play) soll[n.name].insert(int(k)); if (n.arrived && n.seated) spots[n.name].insert(n.spot); const auto it = last.find(n.name); if (it != last.end() && dist(it->second, n.m.p) > 1.4f) { ++jumps; if (js.size() < 700) { char b[160]; snprintf(b, sizeof b, "%s %.1fh nach (%.1f %.1f %.1f) Platz %d; ", n.name.c_str(), double(g.hour), double(n.m.p.x), double(n.m.p.y), double(n.m.p.z), n.spot); js += b; } } last[n.name] = n.m.p; } }
	CHECK(jumps == 0, "%s: %d Spruenge: %s", id, jumps, js.c_str()); size_t soviel = 0; for (const FolkDef* f : leute(h)) soviel += !nur || std::string(f->home) == nur; CHECK(acts.size() == soviel, "%zu Leute unterwegs", acts.size());
	for (const auto& a : acts) { std::string fehlt; for (int i : soll[a.first]) if (!spots[a.first].count(i)) fehlt += std::to_string(i) + " "; CHECK(a.second.size() >= 3 && fehlt.empty() && soll[a.first].size() >= 7, "%s: %zu Taetigkeiten, von %zu Plaetzen fehlen %s", a.first.c_str(), a.second.size(), soll[a.first].size(), fehlt.c_str()); }
	CHECK(g.f.has(std::string("dorf.") + id), "Ankunft in %s nicht gemeldet", id);
}
}

TEST(dorfw_bau, "Westdoerfer: sechs bis acht Haeuser mit Tuer und Stube, Laden, Schmiede und Rasthaus, Lampen, Rauch, Dreiecke im Rahmen") {
	const World& w = theWorld(); std::vector<Light> L; hamletLights(L);
	for (const Dorf& D : kDoerfer) { const int h = nummer(D.id); CHECK(h >= 0, "%s steht nicht", D.id); if (h < 0) continue; const HamletDef& H = hamlets()[size_t(h)]; const HamletPlan& P = hamletPlan(size_t(h));
		size_t alt = 0; for (const HamletHouse& x : H.houses) alt += !volkshaus(x.id); CHECK(alt >= 6 && alt <= 8 && H.houses.size() - alt <= 1, "%s: %zu Haeuser, davon %zu alte", D.id, H.houses.size(), alt); std::set<std::string> arten;
		for (const HamletHouse& x : H.houses) { arten.insert(x.kind); for (const char* n : {".vor", ".innen"}) CHECK(w.nav.find(std::string(D.id) + "." + x.id + n) >= 0, "%s.%s%s fehlt", D.id, x.id, n); int betten = 0, plaetze = 0; for (const HamletSpot& s : P.spots) if (s.id.rfind(std::string(x.id) + ".", 0) == 0) { ++plaetze; betten += s.act == Act::Sleep; } CHECK(plaetze >= 4 && betten >= 1, "%s.%s: %d Plaetze, %d Betten", D.id, x.id, plaetze, betten); }
		CHECK(arten.size() >= 5, "%s: nur %zu Hausarten", D.id, arten.size());
		int n[3] = {0, 0, 0}; for (const HamletTrade& t : P.trades) { const int k = t.kind == Trade::Shop ? 0 : t.kind == Trade::Smith ? 1 : 2; ++n[k]; CHECK(t.keeper >= 0 && folkDefs()[size_t(std::max(0, t.keeper))].village == int(ort(h)), "%s ohne Mensch dahinter", t.id.c_str()); CHECK(tradePost(t.id) >= 0, "%s ist kein Handelsplatz", t.id.c_str()); } CHECK(n[0] == 1 && n[1] == 1 && n[2] == 1, "%s: %d Laeden, %d Schmieden, %d Rasthaeuser", D.id, n[0], n[1], n[2]);
		int nah = 0, innen = 0; for (const Light& l : L) if (dist(l.p, P.at.p) < 75) { ++nah; innen += l.indoor; } CHECK(nah >= int(H.houses.size()) * 2 + 4 && innen >= int(H.houses.size()), "%s: %d Lampen, %d in Stuben", D.id, nah, innen); CHECK(P.smokes.size() >= H.houses.size(), "%s: %zu Rauchstellen", D.id, P.smokes.size());
		Geo a, b, c; hamletGeo(w, ort(h), 0, a); hamletGeo(w, ort(h), 1, c); hamletGeo(w, ort(h), 2, b); size_t dazu = 0; for (const BlockSet& s : w.sets) if (s.village == int(ort(h))) { const Block& q = w.blocks[size_t(s.block)]; for (const char* k : {"sw.hauer", "wr.stein"}) if (q.id.find(k) != std::string::npos) dazu += dreiecke(q.full) + dreiecke(q.room); } printf("  %s: %zu Dreiecke nah, davon %zu im Haus der Zugezogenen, %zu Huelle, %zu fern, %d Lampen, %zu Plaetze\n", D.id, dreiecke(a), dazu, dreiecke(c), dreiecke(b), nah, P.spots.size()); CHECK((dazu > 0) == (H.houses.size() > alt), "%s: Haus der Zugezogenen nicht gefunden", D.id); CHECK(dreiecke(c) <= kHamletNear, "%s: %zu Dreiecke Huelle", D.id, dreiecke(c)); // gezeichnet wird die ganze Huelle und die Stube, in deren Naehe man steht
		 CHECK(dreiecke(a) - dazu <= kHamletNear && dreiecke(a) > 30000, "%s: %zu Dreiecke nah", D.id, dreiecke(a) - dazu); CHECK(dreiecke(b) <= kHamletAway && dreiecke(b) > 200, "%s: %zu Dreiecke fern", D.id, dreiecke(b)); }
}
TEST(dorfw_leute, "Westdoerfer: acht bis zehn Leute mit Haus, Bett, Tagesplan auf echten Plaetzen, trockenem Regenplatz und Worten zum Hueter") {
	for (const Dorf& D : kDoerfer) { const int h = nummer(D.id); if (h < 0) continue; const HamletDef& H = hamlets()[size_t(h)]; const HamletPlan& P = hamletPlan(size_t(h)); const auto F = leute(h); size_t alt = 0; for (const FolkDef* f : F) alt += !volkshaus(f->home); CHECK(alt >= 8 && alt <= 10, "%s: %zu Leute, die schon immer hier wohnen", D.id, alt); std::set<std::string> betten, namen;
		for (const FolkDef* f : F) { CHECK(namen.insert(f->name).second, "%s doppelt", f->name); bool heim = false; for (const HamletHouse& x : H.houses) heim |= std::string(x.id) == f->home; CHECK(heim, "%s wohnt in «%s», das gibt es nicht", f->name, f->home);
			CHECK(f->meet.size() >= 2 && f->talk.size() >= 3 && f->talk.size() <= 5 && f->nights.size() >= 2 && f->rains.size() >= 2 && f->age > 0 && *f->job && *f->trait && *f->garb && f->bonds.size() >= 1, "%s: Worte oder Angaben fehlen", f->name);
			bool hueter = false; for (const FolkWord& n : f->news) for (const char* k : D.hueter) hueter |= std::string(n.fact) == k; CHECK(hueter, "%s weiss nichts vom Hueter", f->name);
			CHECK(f->steps.size() >= 8, "%s: nur %zu Schritte am Tag", f->name, f->steps.size()); float vor = -1; std::set<std::string> orte; for (const FolkStep& s : f->steps) { const HamletSpot* q = P.spot(s.spot); CHECK(q != nullptr, "%s: Platz «%s» gibt es nicht", f->name, s.spot); CHECK(s.hour > vor, "%s: Zeiten nicht aufsteigend bei «%s»", f->name, s.spot); vor = s.hour; orte.insert(s.spot); } CHECK(orte.size() >= 5, "%s: nur %zu verschiedene Plaetze", f->name, orte.size());
			const HamletSpot* bett = P.spot(f->steps.back().spot); CHECK(bett && bett->act == Act::Sleep && bett->id.rfind(std::string(f->home) + ".", 0) == 0, "%s: der Tag endet nicht im eigenen Bett", f->name); CHECK(betten.insert(f->steps.back().spot).second, "%s: Bett doppelt belegt", f->name);
			const HamletSpot* nass = P.spot(f->wet); CHECK(nass && nass->dry, "%s: Regenplatz «%s» fehlt oder ist nicht ueberdacht", f->name, f->wet); }
		for (size_t i = 0; i < F.size(); ++i) for (size_t j = i + 1; j < F.size(); ++j) for (float t = 0; t < 24; t += .1f) { const auto wo = [&](const FolkDef* f) { const char* s = f->steps.back().spot; for (const FolkStep& q : f->steps) if (q.hour <= t) s = q.spot; return std::string(s); }; if (wo(F[i]) == wo(F[j])) { CHECK(false, "%s und %s um %.1f Uhr beide auf «%s»", F[i]->name, F[j]->name, double(t), wo(F[i]).c_str()); break; } } }
}
TEST(dorfw_wege, "Westdoerfer: vom Platz zu Fuss in jedes Haus, an jeden Platz und zurueck; jede Stube hat einen Boden") {
	World& w = theWorld(); for (DynBox& b : w.col.boxes) b.on = false;
	for (const Dorf& D : kDoerfer) { const int h = nummer(D.id); if (h < 0) continue; const HamletDef& H = hamlets()[size_t(h)]; const HamletPlan& P = hamletPlan(size_t(h)); const std::string id = D.id, platz = id + ".platz"; CHECK(w.nav.find(platz) >= 0 && w.nav.find(id + ".zugang") >= 0, "%s: Platz oder Zugang fehlt", D.id); if (w.nav.find(platz) < 0) continue;
		{ Mover m; m.teleport(w.nav.n[size_t(w.nav.find(id + ".zugang"))].p + V3{0, 0, .1f}, 0); CHECK(walkTo(w, m, platz, 90, false), "%s: vom Zugang nicht zum Platz", D.id); }
		for (const HamletHouse& x : H.houses) { const std::string in = id + "." + x.id + ".innen"; Mover m; m.teleport(w.nav.n[size_t(w.nav.find(platz))].p + V3{0, 0, .1f}, 0); if (!walkTo(w, m, in, 80, false)) continue; const V3 q = w.nav.n[size_t(w.nav.find(in))].p; CHECK(std::fabs(m.p.z - q.z) < .4f, "%s falsche Ebene", in.c_str());
			const RayHit r = w.col.ray(q + V3{0, 0, 1.f}, {0, 0, -1}, 1.6f); CHECK(r.hit && r.mat != uint8_t(Mat::Terrain), "%s: kein Boden in der Stube", in.c_str()); const RayHit up = w.col.ray(q + V3{0, 0, 1.f}, {0, 0, 1}, 9.f); CHECK(up.hit, "%s: kein Dach ueber der Stube", in.c_str());
			for (const HamletSpot& s : P.spots) if (s.id.rfind(std::string(x.id) + ".", 0) == 0) { CHECK(walkTo(w, m, s.node, 40, false), "%s nicht erreichbar", s.id.c_str()); const V3 n = w.nav.n[size_t(std::max(0, w.nav.find(s.node)))].p; CHECK(std::hypot(s.p.x - n.x, s.p.y - n.y) < 2.9f && std::fabs(s.p.z - n.z) < 1.3f, "%s liegt %.1f m vom Wegpunkt", s.id.c_str(), double(dist(s.p, n))); }
			CHECK(walkTo(w, m, platz, 80, false), "%s: kein Weg zurueck zum Platz", in.c_str()); }
		{ Mover m; m.teleport(w.nav.n[size_t(w.nav.find(platz))].p + V3{0, 0, .1f}, 0); for (const HamletSpot& s : P.spots) if (s.id.find('.') == std::string::npos) CHECK(walkTo(w, m, s.node, 90, false), "%s: Platz %s nicht erreichbar", D.id, s.id.c_str()); } }
	for (DynBox& b : w.col.boxes) b.on = true;
}
TEST(dorfw_platz, "Doerfer der Gebiete: der Platz ist eben, kein Weg liegt hoeher als die Platten") {
	const World& w = protoGame().world; int n = 0; for (size_t h = 0; h < hamlets().size(); ++h) { const V3 m = villageMid(ort(int(h))); if (m.z < -100) continue; ++n; float lo = 9, hi = -9; for (int r = 0; r <= 12; ++r) for (int k = 0; k < 36; ++k) { const V3 q = m + yawDir(kTau * float(k) / 36) * float(r); const float d = w.terrain.height(q.x, q.y) - m.z; lo = std::min(lo, d); hi = std::max(hi, d); }
		if (std::string(hamlets()[h].id) == "hallgrund") { CHECK(hi < .02f, "hallgrund: der Fels steht %.2f m durch den Hallenboden", double(hi)); continue; } /* eine Halle im Berg: der gebaute Boden liegt ueber dem Fels */ CHECK(hi - lo < .06f, "%s: der Boden am Platz liegt %.2f bis %.2f m neben den Platten", hamlets()[h].id, double(lo), double(hi)); }
	CHECK(n >= 8, "nur %d Doerfer gemessen", n);
}
TEST(dorfw_handel, "Westdoerfer: Laden, Schmiede und Rasthaus bieten sich an, wenn man davorsteht") {
	for (const Dorf& D : kDoerfer) { const int h = nummer(D.id); if (h < 0) continue; Game& g = fresh(); offen(g); for (const HamletTrade& t : hamletPlan(size_t(h)).trades) { tp(g, t.p + V3{.9f, 0, -1.f}); std::vector<Interact> b; g.interacts(0, b); bool da = false; std::string s; for (const Interact& i : b) { da |= i.id == "handel." + t.id; s += i.id + " "; } CHECK(da, "%s wird nicht angeboten (%s)", t.id.c_str(), s.c_str()); } }
}
TEST(dorfw_tag_aschbrunn, "Aschbrunn: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { tag("aschbrunn"); }
TEST(dorfw_tag_stundenbrunn, "Stundenbrunn: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { tag("stundenbrunn"); }
TEST(dorfw_tag_winterruh, "Winterruh: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { tag("winterruh"); }
TEST(dorfw_tag_siebenwimpel, "Siebenwimpel: ein ganzer Tag, alle erreichen ihre Plaetze zu Fuss") { tag("siebenwimpel"); }
TEST(dorfw_tag_heimholz, "Heimholz: ein ganzer Tag, die Elfen erreichen alle ihre Plaetze zu Fuss") { tag("heimholz", "stammhaus"); }
