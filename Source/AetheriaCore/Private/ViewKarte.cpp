// Seite «karte»: Orte, Hueter, Rastlichter, Mitspielende, Ziel und Marke auf Blaettern. Nur Anzeige, die Regeln stehen in Karte.h und Region.h. Was niemand kennt, schickt der Kern gar nicht erst.
// «kartenwege» Pfade im Tal und draussen, «kartenplan.<blatt>» Hoehen eines Orts hinter einem Portal: beides aendert sich nie und wird einmal gelesen. Gezeichnet wird in Web/ui/karte.js und MapPaint.cpp
// Auftraege der Seite: reise.<rastlicht>, marke mit Blatt und Ort, marke.weg, alle als Order
#include "Aether/Turm.h"
#include "Aether/Riss.h"
#include "Aether/Arena.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Errand.h"
#include "Aether/Fernwelt.h"
#include "Aether/Karte.h"
#include "Aether/Region.h"
#include "Aether/Samen.h"
#include "Aether/Session.h"
#include "Aether/Sturm.h"
#include "Aether/Warden.h"
#include "Aether/Wegweiser.h"
#include "Regions/Regions.h"
#include "ViewJson.h"

namespace aether {
static void at(Json& j, V3 p) { if (fernAt(p) == Fern::Turm) p = turmFuss(); else if (fernAt(p) == Fern::Riss) p = rissFuss(); /* wer im Turm ist, steht auf der Karte am Turm */ j.put("x", double(p.x)).put("y", double(p.y)); }
static int regionOf(int sheet) { return sheet == 1 ? kRegElysara : sheet == 2 ? kRegUmbrael : kRegSturm + sheet - 3; }

bool viewMap(Session& s, Json& j) {
	const Game& g = s.g; const int pl = s.local; if (s.title || pl < 0 || pl >= int(g.players.size())) return false; const Facts& f = g.f; const Player& P = g.players[size_t(pl)]; const MapData m = mapData(g, pl); const int here = mapSheet(P.m.p);
	j.open('{').put("hier", here); j.key("ich").open('{'); at(j, P.m.p); j.put("w", double(P.m.yaw), 2).close('}');
	j.key("leute").open('['); for (size_t i = 0; i < g.players.size(); ++i) { const Player& Q = g.players[i]; if (int(i) == pl || !Q.used) continue; j.open('{').put("n", Q.name).put("b", mapSheet(Q.m.p)); at(j, Q.m.p); j.put("w", double(Q.m.yaw), 2).close('}'); } j.close(']');
	{ const QuestStep q = questStep(f, P.m.p), away = questStep(f); const V3 to = q.far ? away.target : q.target; j.key("ziel").open('{').put("t", q.title).put("s", q.text).put("b", mapSheet(q.target)); at(j, q.target); if (q.far && mapSheet(to) != mapSheet(q.target)) { j.key("vor").open('{').put("b", mapSheet(to)); at(j, to); j.close('}'); } j.close('}'); }
	if (const V3 b = g.errandGoal(pl); b.z > -900) { const int i = int(f.get("bitte.folgen")) - 1; j.key("bitte").open('{').put("t", i >= 0 && i < int(errands().size()) ? errands()[size_t(i)].title : "Eine Bitte").put("b", mapSheet(b)); at(j, b); j.close('}'); }
	if (!g.mod.kopfgeld.alle.empty()) { j.key("kopf").open('['); for (const Auftrag& q : g.mod.kopfgeld.alle) { const KopfZiel z = g.mod.kopfgeld.ziel(g, q); if (z.p.z < -900) continue; j.open('{').put("id", q.id).put("t", kopfTitel(q.z)).put("s", z.text).put("b", mapSheet(z.p)).put("r", double(z.r)); if (z.fertig) j.put("fertig", true); if (g.mod.kopfgeld.folgt(g) == q.id) j.put("folgt", true); at(j, z.p); j.close('}'); } j.close(']'); }
	if (const MapMark k = mapMark(g, pl); k.on) { j.key("marke").open('{').put("b", k.sheet); at(j, k.p); j.close('}'); }
	j.key("blaetter").open('['); for (int b = 0; b < kMapSheets; ++b) if (sheetOpen(f, b) || b == here) { const MapRegion* r = nullptr; for (const MapRegion& q : m.regions) if (b && q.region == regionOf(b)) r = &q; const RegionDef& d = regionBook(b ? regionOf(b) : 0).def; j.open('{').put("nr", b).put("n", sheetName(b)); if (r) j.put("von", d.lo).put("bis", d.hi).put("fund", r->found).put("alle", r->total); j.close('}'); } j.close(']');
	j.key("gebiete").open('['); for (const MapRegion& q : m.regions) if (q.region < int(kLands)) { const RegionDef& d = regionBook(q.region).def; j.open('{').put("n", d.name).put("x", double(q.mid.x)).put("y", double(q.mid.y)).put("k", int(q.known)).put("von", d.lo).put("bis", d.hi).put("offen", q.open); if (q.why) j.put("warum", q.why); if (q.known == Known::Been) j.put("fund", q.found).put("alle", q.total); j.close('}'); } j.close(']');
	const bool travel = m.rest >= 0; if (travel) j.put("rast", rests()[size_t(m.rest)].id).put("rastn", rests()[size_t(m.rest)].name);
	const auto warden = [&](const std::string& id, bool been) { const int i = wardenIndex(id); if (i < 0) return; const bool down = wardenBeaten(f, id); j.put("st", wardenDefs()[size_t(i)].level).put("wer", been || down ? wardenDefs()[size_t(i)].name : "Hier wacht jemand"); if (down) j.put("fertig", true); };
	j.key("orte").open('['); for (const MapPlace& p : m.places) { const bool light = p.kind == "rast"; if (p.known == Known::No && !(p.kind == "tor" && regionOpen(f, p.region))) continue;
		j.open('{').put("id", p.id).put("t", p.kind).put("n", p.name).put("b", mapSheet(p.p)); at(j, p.p); j.put("k", int(p.known)); if (!p.open) j.put("zu", true); if (p.kind == "hueter") warden(p.id, p.known == Known::Been); else if (p.level) j.put("st", p.level); if (p.kind == "land" && p.done) { j.put("fertig", true); if (g.mod.grund.ready(lotNo(p.id.substr(6)))) j.put("bereit", true); }
		if (light) { if (p.lit) j.put("an", true); if (p.home) j.put("heim", true); if (p.lit && travel) { const char* why = restTravelWhy(g, pl, restNo(p.id.substr(5))); if (why) j.put("nein", why); else j.put("reise", true); } } j.close('}'); }
	// Kampfplaetze, die nicht im Verzeichnis der Laender stehen: im alten Tal, ueber und unter ihm und hinter den Portalen
	for (const ArenaDef& a : arenas()) { bool there = false; for (const LandSite& q : landSites()) there |= q.id == std::string(a.warden); if (there) continue; const V3 p{a.p.x, a.p.y, a.z}; const int b = mapSheet(p); if (!sheetOpen(f, b)) continue; const bool been = wardenBeaten(f, a.warden) || trailAt(f, b, a.p) || (b == here && dist(P.m.p, p) < a.r + 60); if (!been && b < 3) continue; const SiteName* n = nullptr; for (int r = 0; r < kRegions; ++r) for (const SiteName& q : regionBook(r).sites) if (std::string(q.id) == a.warden || std::string(q.id) == a.place) n = &q; const int i = wardenIndex(a.warden);
		j.open('{').put("id", a.warden).put("t", "hueter").put("n", n ? n->name : i >= 0 ? wardenDefs()[size_t(i)].place : "Kampfplatz").put("b", b); at(j, p); j.put("k", been ? 2 : 1); warden(a.warden, been); j.close('}'); }
	for (const auto& [id, p] : {std::pair<const char*, V3>{"aurelion", kCrown}, {"nyxar", kThrone}}) { const int b = mapSheet(p); if (!sheetOpen(f, b) || !(wardenBeaten(f, id) || trailAt(f, b, p.xy()))) continue; j.open('{').put("id", id).put("t", "hueter").put("n", wardenDefs()[size_t(wardenIndex(id))].place).put("b", b); at(j, p); j.put("k", 2); warden(id, true); j.close('}'); } // diese zwei haben ihre eigenen Regeln und stehen nicht unter den Kampfplaetzen
	for (const FernStelle& q : fernStellen()) { const int b = mapSheet(q.p); if (!sheetOpen(f, b)) continue; if (std::string(q.art) == "Kampfplatz") { const std::string full = q.id, id = full.substr(full.find('.') + 1), n = q.name; if (arenaOf(id)) continue; j.open('{').put("id", id).put("t", "hueter").put("n", n.substr(0, n.rfind(": "))).put("b", b); at(j, q.p); j.put("k", 1); warden(id, false); j.close('}'); continue; } if ((std::string(q.art) != "Tor" && std::string(q.art) != "Wahrzeichen")) continue; j.open('{').put("id", std::string("stelle.") + q.id).put("t", std::string(q.art) == "Tor" ? "portal" : "stelle").put("n", q.name).put("b", b); at(j, q.p); j.put("k", 2).close('}'); }
	for (int b = 0; b < kSterne; ++b) { const int q = beetSamen(f, b); if (q < 0 && !f.has("samen.fund." + std::to_string(b))) continue; const float w = beetWuchs(f, b); const V3 p = beetP(g.world, b); j.open('{').put("id", "stern." + std::to_string(b)).put("t", "stern").put("n", q >= 0 && w >= 3 ? sternDef(q).name : "Altes Beet").put("b", mapSheet(p)); at(j, p); j.put("k", 2).put("w", w >= 3 ? 4 : q < 0 ? 0 : 1 + int(w)); if (w >= 3) j.put("fertig", true); j.close('}'); } // Beete der Gaertner, sobald man davor stand
	j.close(']');
	j.key("kennt").open('{'); for (int b = 0; b < 3; ++b) if (sheetOpen(f, b)) { const MapKnown k = mapKnown(g, pl, b); std::string t(k.cell.size(), '0'); for (size_t i = 0; i < t.size(); ++i) t[i] = char('0' + k.cell[i]); j.put(std::to_string(b).c_str(), t); } j.close('}').close('}'); return true;
}
bool viewMapWays(Session& s, Json& j) {
	j.open('{').key("tal").open('['); const auto line = [&](float w, size_t n, auto&& pt) { if (n < 2) return; j.open('[').num(double(w), 1); for (size_t i = 0; i < n; ++i) { const V2 p = pt(i); j.num(double(p.x)).num(double(p.y)); } j.close(']'); };
	for (const Polyline& l : s.g.world.terrain.trails) line(l.pts.empty() ? 1.f : l.pts[l.pts.size() / 2].w, l.pts.size(), [&](size_t i) { return l.pts[i].p.xy(); }); for (const LandWay& l : landWays()) line(l.w, l.pts.size(), [&](size_t i) { return l.pts[i]; }); j.close(']');
	for (int b = 3; b < kMapSheets; ++b) { const std::vector<V3>& w = fernWeg(sheetFern(b)); j.key(std::to_string(b).c_str()).open('['); line(1.2f, w.size(), [&](size_t i) { return w[i].xy(); }); j.close(']'); } j.close('}'); return true;
}
bool viewWegweiser(Session& s, Json& j) { // «wegweiser»: was die Minikarte oben rechts jede Sekunde wissen will. Leicht: das Bekannte und die Orte liest sie seltener aus «karte»
	const Game& g = s.g; const int pl = s.local; if (s.title || pl < 0 || pl >= int(g.players.size())) return false; const V3 p = g.players[size_t(pl)].m.p; Wohin z; const Wegzug& w = wegJetzt(g, pl, &z); const int b = mapSheet(p); j.open('{').put("b", b); const auto fach = [&](const char* n, V3 q) { j.key(n).open('{').put("x", double(q.x)).put("y", double(q.y)).close('}'); };
	if (*z.art) { j.put("art", z.art).put("n", z.name).put("m", double(w.an() ? w.lang : distXY(p, z.p))); fach("ziel", z.p); } if (std::string(z.art) != "ziel") { const QuestStep q = questStep(g.f, p); if (mapSheet(q.target) == b) fach("geschichte", q.target); } if (const V3 e = g.errandGoal(pl); e.z > -900 && mapSheet(e) == b) fach("bitte", e);
	j.key("p").open('['); for (V2 q : w.p) j.num(double(q.x), 1).num(double(q.y), 1); j.close(']'); j.key("quer").open('['); for (size_t i = 0; i < w.quer.size(); ++i) if (w.quer[i]) j.num(double(i)); j.close(']');
	bool any = false; for (size_t i = 0; i < g.players.size(); ++i) any |= int(i) != pl && g.players[i].used && mapSheet(g.players[i].m.p) == b; if (any) { j.key("leute").open('['); for (size_t i = 0; i < g.players.size(); ++i) if (const Player& Q = g.players[i]; int(i) != pl && Q.used && mapSheet(Q.m.p) == b) j.open('{').put("x", double(Q.m.p.x)).put("y", double(Q.m.p.y)).close('}'); j.close(']'); } j.close('}'); return true;
}
bool viewMapPlan(int sheet, Json& j) {
	if (sheet < 3 || sheet >= kMapSheets) return false; const MapField m = mapField(sheetFern(sheet)); if (m.h.empty()) return false; float lo = 1e9f; for (float h : m.h) if (h > -1e8f) lo = std::min(lo, h);
	j.open('{').put("nr", sheet).put("x", double(m.lo.x), 1).put("y", double(m.lo.y), 1).put("zelle", double(m.cell), 1).put("nx", m.nx).put("ny", m.ny); if (m.lake > -1e8f) j.put("see", double(m.lake - lo), 1); j.key("h").open('['); for (float h : m.h) j.num(h > -1e8f ? double(std::round((h - lo) * 5)) : -1); j.close(']').close('}'); return true; // Fuenftelmeter ueber dem tiefsten Punkt, -1: kein Boden
}
} // namespace aether
