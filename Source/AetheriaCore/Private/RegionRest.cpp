// Rastlichter, Reise, Entdecken, Karte: Regeln und Haken im Spiel. Fakten siehe Region.h.
#include "Aether/Berg.h"
#include "Aether/Turm.h"
#include "Aether/Fernwelt.h"
#include "Aether/Sturm.h"
#include "Aether/Archiv.h"
#include "Aether/Gerippe.h"
#include "Aether/Mond.h"
#include "Regions/Regions.h"
#include "Aether/Warden.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Tale.h"

namespace aether {
using namespace layout;
constexpr float kGateWake = 70.f; // so nah muss jemand sein, damit die Wand reisst
static const char* dahinter(int r) { static const char* const t[kLands] = {"liegt das Tal", "liegt der Nebelwald", "liegt die Versunkene Küste", "liegt das Grasmeer", "liegt der Dornenwald", "liegt der Glasgrat", "liegen die Frostgipfel", "liegen die Aschelande", "liegt die Wüste der Uhren"}; return t[size_t(std::clamp(r, 0, int(kLands) - 1))]; }
static const SiteName* siteName(const std::string& id) { static const std::map<std::string, const SiteName*> m = [] { std::map<std::string, const SiteName*> o; for (int r = 0; r < kRegions; ++r) for (const SiteName& s : regionBook(r).sites) o[s.id] = &s; return o; }(); const auto i = m.find(id); return i == m.end() ? nullptr : i->second; }

// ------------------------------------------------------------------ Rastlichter
const std::vector<RestDef>& rests() {
	static const std::vector<RestDef> v = [] {
		std::vector<RestDef> o; auto add = [&](const char* id, int region, V3 p, float yaw) { const SiteName* s = siteName(id); o.push_back({id, s ? s->name : std::string("Rastlicht, ") + regionBook(region).def.name, region, p, yaw}); };
		// im alten Tal und in den anderen Welten von Hand gesetzt: freie, ebene Stellen am Weg, wo nichts waechst
		add("tal.dorf", int(Land::Tal), {12.f, 10.f, 21.9f}, kPi * .5f); add("tal.see", int(Land::Tal), {150.f, 62.f, 73.f}, 0); add("tal.bach", int(Land::Tal), {-60.f, 60.f, 24.f}, 0); add("elysara.dorf", kRegElysara, {206.f, 60.f, 302.f}, 0); add("elysara.krone", kRegElysara, kCrownFore + V3{-4.f, 3.f, 0}, 0); add("umbrael.dorf", kRegUmbrael, {129.f, 40.f, -396.f}, 0); add("umbrael.halle", kRegUmbrael, kThroneFore + V3{4.f, -2.f, 0}, 0);
		for (const LandSite& s : landSites()) if (std::string(s.kind) == "rast") add(s.id, int(s.land), {s.p.x, s.p.y, landHeight(s.p.x, s.p.y)}, s.yaw);
		add("sturm.tor", kRegSturm, kSturmAn + V3{-9.5f, 3.f, 0}, 0); // Orte hinter den Portalen immer am Ende: Spielstaende merken sich die Nummer
		add("kristall.tor", kRegKristall, {512.f, 70.f, -440.f}, -kPi * .25f);
		add("stadt.tor", kRegStadt, {-241.f, 48.f, -440.f}, kPi * .75f);
		add("spiegel.tor", kRegSpiegel, {41.f, 4.f, -1253.9f}, -1.f);
		add("leere.tor", kRegLeere, {7.f, 7.f, -2100.f}, -2.3f);
		// Reihenfolge fest: wer eine dieser Welten baut, verschiebt nur Orte in ihrer Kopfdatei, nie Zeilen hier
		add("gerippe.tor", kRegGerippe, kGerippeRast, -kPi * .5f); add("gerippe.mitte", kRegGerippe, kGerippeRast2, -kPi * .5f);
		add("archiv.tor", kRegArchiv, kArchivRast, -kPi * .5f); add("archiv.mitte", kRegArchiv, kArchivRast2, -kPi * .5f);
		add("mond.tor", kRegMond, kMondRast, -kPi * .5f); add("mond.mitte", kRegMond, kMondRast2, -kPi * .5f);
		return o; }();
	return v;
}
int restNo(const std::string& id) { const auto& v = rests(); for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return int(i); return -1; }
int restNear(V3 p, float r) { int b = -1; const auto& v = rests(); for (size_t i = 0; i < v.size(); ++i) if (const float d = dist(p, v[i].p); d < r) { r = d; b = int(i); } return b; }
bool restLit(const Facts& f, int i) { return i >= 0 && i < int(rests().size()) && f.has("rast." + rests()[size_t(i)].id); }
Xf restStand(int i) { const auto& v = rests(); const RestDef& r = v[size_t(std::clamp(i, 0, int(v.size()) - 1))]; return {r.p + yawDir(r.yaw) * 1.75f, qYaw(wrapPi(r.yaw + kPi))}; } // vor der offenen Seite, Blick zur Laterne
static std::string homeKey(const Game& g, int pl) { return "p." + g.players[size_t(pl)].id + ".rast"; }
int restHome(const Game& g, int pl) { if (pl < 0 || pl >= int(g.players.size())) return -1; const int i = int(g.f.get(homeKey(g, pl))) - 1; return restLit(g.f, i) ? i : -1; }
bool Game::imKampf(int pl) const {
	const V3 p = players[size_t(pl)].m.p; for (const Mob& b : mobs) if (b.target == pl && dist(b.p, p) < 16) return true;
	if ((nyx.fighting() && dist(p, nyx.p) < 60) || (aur.fighting() && dist(p, aur.p) < 60)) return true;
	for (const auto& w : mod.hueter.fights) if (w.st != WSt::Sleep && w.st != WSt::Down && dist(p, w.p) < 70) return true;
	return false;
}
static bool busy(const Game& g, int pl) { return g.players[size_t(pl)].fight.down > 0 || g.imKampf(pl); }
const char* restTravelWhy(const Game& g, int pl, int to) {
	if (pl < 0 || pl >= int(g.players.size())) return "Niemand da."; const int here = restNear(g.players[size_t(pl)].m.p); if (here < 0 || !restLit(g.f, here)) return "Reisen kann man nur von einem Rastlicht aus, das brennt."; if (!restLit(g.f, to)) return "Dort brennt noch kein Licht."; if (to == here) return "Hier bist du schon.";
	if (!regionOpen(g.f, rests()[size_t(to)].region)) return "Dort steht der Sturm."; return busy(g, pl) ? "Nicht, solange dir jemand nachstellt." : nullptr;
}

// ------------------------------------------------------------------ Haken im Spiel
void Game::regionInteracts(int pl, const AddFn& add) const {
	const V3 pp = players[size_t(pl)].m.p; if (const int i = restNear(pp, 5.f); i >= 0) {
		const RestDef& r = rests()[size_t(i)]; const V3 q = r.p + V3{0, 0, 1.15f}; const std::string id = "rast." + r.id; int lit = 0; for (int k = 0; k < int(rests().size()); ++k) lit += restLit(f, k);
		if (!restLit(f, i)) add(id.c_str(), "Rastlicht entzünden", q, 2.5f, false, .6f, nullptr); else { add(id.c_str(), "Rasten", q, 2.5f, false, .35f, busy(*this, pl) ? "Nicht, solange dir jemand nachstellt." : nullptr); if (lit > 1) add(("weiter." + r.id).c_str(), "Zu einem anderen Rastlicht reisen", q + V3{0, 0, .55f}, 2.5f, false, .1f, nullptr); } }
	for (const GateDef& g : gates()) if (dist(pp, g.stone) < 5) add(("wegstein." + g.id).c_str(), "Wegstein lesen", g.stone + V3{0, 0, 1.1f}, 2.2f, false, .2f, nullptr);
	for (const PortalDef& p : portals()) if (dist(pp, p.p) < 7) add((std::string("portal.") + p.id).c_str(), regionOpen(f, p.region) && !portalZu(int(&p - portals().data())) ? "Durch das Portal gehen" : "Das Portal ansehen", p.p + V3{0, 0, 1.3f}, 2.8f, false, .3f, nullptr);
	for (size_t i = 0; i < portals().size(); ++i) { const PortalDef& p = portals()[i]; if (portalBuilt(int(i)) && dist(pp, p.back) < 7) add((std::string("zurueck.") + p.id).c_str(), "Zurück durch das Portal", p.back + V3{0, 0, 1.3f}, 2.8f, false, .3f, nullptr); }
}
bool Game::regionTravel(int pl, int to) { // Reise am Licht: nur der Gastgeber versetzt fremde Figuren, das Ereignis traegt den Ort
	if (restTravelWhy(*this, pl, to)) return false; Player& P = players[size_t(pl)]; const Xf s = restStand(to); const V3 off = rot(s.q, V3{0, .9f * (float(pl % 4) - 1.5f) * (pl ? 1.f : 0.f), 0}); V3 at = s.p + off; const RayHit h = world.col.ray(at + V3{0, 0, 2.2f}, {0, 0, -1}, 6, true); at.z = (h.hit ? h.p.z : std::max(at.z, bodenBei(world, at + V3{0, 0, 2}))) + .05f;
	f.set(homeKey(*this, pl), float(to + 1)); emit(EvKind::Effect, -1, at, "rast.reise", std::to_string(pl), yawOf(rot(s.q, V3{1, 0, 0})), P.m.p); P.m.teleport(at, yawOf(rot(s.q, V3{1, 0, 0}))); taleFeel(events.back()); emit(EvKind::Toast, pl, at, rests()[size_t(to)].name + "."); return true;
}
bool Game::regionUse(int pl, const std::string& id, V3 at, bool& ok) {
	auto starts = [&](const char* p) { return id.rfind(p, 0) == 0; }; Player& P = players[size_t(pl)];
	if (starts("rast.")) { const int i = restNo(id.substr(5)); if (i < 0) return true; const RestDef& r = rests()[size_t(i)]; const bool first = !restLit(f, i); if (!first && busy(*this, pl)) return true; ok = true; P.emote = 1;
		f.set(homeKey(*this, pl), float(i + 1)); f.set("ort." + r.id, 2);
		if (first) { f.set("rast." + r.id, 1); emit(EvKind::Effect, -1, r.p, "rast.an", r.id, float(i)); emit(EvKind::Step, pl, r.p, r.name, "Es brennt. Wer fällt, kommt hierher zurück."); }
		else { f.add("rast.nr", 1); P.m.stamina = P.m.breath = 1; P.fight.light = maxLight(); P.fight.safe = std::max(P.fight.safe, 1.5f); P.fight.calm = 9; emit(EvKind::Effect, -1, r.p, "rast", std::to_string(pl), float(i)); emit(EvKind::Toast, pl, r.p, "Du rastest. Ringsum richtet sich alles wieder ein, auch die anderen."); }
		return true; }
	if (starts("weiter.")) { const int i = restNo(id.substr(7)); if (!restLit(f, i)) return true; ok = true; emit(EvKind::Effect, pl, at, "rast.karte", rests()[size_t(i)].id, float(i)); return true; } // die Oberflaeche oeffnet die Karte und schickt reise.<id>
	if (starts("reise.")) { const int to = restNo(id.substr(6)); if (const char* w = restTravelWhy(*this, pl, to)) { emit(EvKind::Toast, pl, at, w); return true; } ok = regionTravel(pl, to); return true; }
	if (starts("wegstein.")) { for (const GateDef& g : gates()) if (g.id == id.substr(9)) { ok = true; f.set("ort.tor." + g.id, std::max(1.f, f.get("ort.tor." + g.id))); const RegionDef& d = regionBook(g.region).def; const uint32_t shut = shutLands(f); const bool lane = g.region == int(Land::Asche) && (shut >> g.region & 1) && !(shut >> int(Land::Glas) & 1);
			const char* w = regionWhy(*this, g.region); const LandDef& L = landDef(Land(g.region)); const int far_ = int(std::round(len(L.mid - g.p.xy()) / 10.f)) * 10; std::string t = std::string(d.name) + ". ";
			if (lane) t = "Nach Norden ist eine Gasse frei: zum Glasgrat. Links und rechts bleibt der Sturm, solange die Aschelande nicht zur Ruhe kommen."; else if (w) t += w; else if (shut >> g.region & 1) t += "Der Sturm hat schon Risse. Geh näher heran."; else t += std::string("Nach ") + L.village + ", " + std::to_string(far_) + " Schritte, grosse. Darunter hat jemand geritzt: «Es stimmt nicht, aber es stimmt ungefähr.»";
			emit(EvKind::Dialog, pl, at, "Wegstein", t); } return true; }
	if (starts("portal.")) { const auto& v = portals(); for (size_t i = 0; i < v.size(); ++i) if (id.substr(7) == v[i].id) { ok = true; f.set("ort.portal." + std::string(v[i].id), 1); const char* w = regionWhy(*this, v[i].region); if (!w) w = portalZu(int(i)); if (w || !portalBuilt(int(i))) { emit(EvKind::Effect, -1, v[i].p, "portal.stumm", v[i].id, float(i)); emit(EvKind::Dialog, pl, at, "", w ? w : "Der Rahmen summt. Dahinter ordnet sich noch etwas, man hört Möbelrücken."); return true; }
			if (P.reise < 0) { P.reise = int(i); P.reiseT = 0; } /* weiter in FernBau.cpp */ } return true; }
	if (starts("zurueck.")) { for (size_t i = 0; i < portals().size(); ++i) if (id.substr(8) == portals()[i].id) { ok = true; if (P.reise < 0) { P.reise = 100 + int(i); P.reiseT = 0; } } return true; }
	return false;
}

void Game::regionHold(int pl, V3 from, float dt) { // nur fuer Figuren, die auf diesem Rechner gehen
	Player& P = players[size_t(pl)]; Mover& m = P.m; if (regionWalk.size() < players.size()) regionWalk.resize(players.size()); RegionWalk& W = regionWalk[size_t(pl)]; if (dist(from, m.p) > 4) { W.stormT = 0; return; }
	const uint32_t shut = shutLands(f); V3 q = m.p, v = m.v; const float k = gateWind(shut, from, q, v, dt); W.push = damp(W.push, k, 6, dt); if (k <= 0) { W.stormT = 0; return; } if (m.mode == Move::Sit || m.mode == Move::Chute || P.fight.down > 0) return;
	if (m.mode == Move::Climb || m.mode == Move::Mantle) { const V3 back = q - m.p; if (dot(flat(m.p - from), back) < 0) m.p += clampLen(back, len(flat(m.p - from))); } else { m.p = q; m.v = v; } // in der Wand haelt der Griff, es geht nur nicht weiter
	V2 in; const float deep = stormAt(shut, m.p.x, m.p.y, &in); W.stormT = deep > .9f ? W.stormT + dt : 0; if (W.stormT < 4) return; W.stormT = 0; // mitten im Sturm gelandet: er setzt einen vor dem naechsten Tor ab
	const GateDef* b = nullptr; for (const GateDef& g : gates()) if (stormAt(shut, g.stone.x, g.stone.y) < .2f && (!b || dist(g.p, m.p) < dist(b->p, m.p))) b = &g; if (!b) return; const V3 d = yawDir(b->yaw); V3 to = b->p - d * 7.f; const float gz = world.ground(to + V3{0, 0, 30}); to.z = (gz > -1e8f ? gz : b->p.z) + .1f; m.teleport(to, wrapPi(b->yaw + kPi)); emit(EvKind::Effect, -1, to, "sturm.ablage", std::to_string(pl)); emit(EvKind::Toast, pl, to, "Der Sturm setzt dich vor dem Tor ab. Er meint es nicht persönlich.");
}
void Game::tickRegions(float dt) {
	if (regionWalk.size() != players.size()) regionWalk.assign(players.size(), {}); if (!authority) return; regionT -= dt; if (regionT > 0) return; const float step = .25f; regionT = step; const uint32_t shut = shutLands(f);
	for (size_t i = 0; i < players.size(); ++i) { const Player& P = players[i]; if (!P.used) continue; tickMap(int(i)); const V3 p = P.m.p; RegionWalk& W = regionWalk[i];
		// Tor: Die Bedingung haelt, und jemand steht davor. Erst dann reisst die Wand, damit den Moment auch jemand sieht.
		if (realmAt(p) == Realm::Valley && sqr(p.x) + sqr(p.y) > sqr(225.f)) for (const GateDef& g : gates()) { if (dist(p, g.p) > kGateWake) continue; int r = g.region; if (!(shut >> r & 1)) continue; if (!regionOpen(f, r)) { if (r == int(Land::Asche) && (shut >> int(Land::Glas) & 1) && regionOpen(f, int(Land::Glas))) r = int(Land::Glas); else continue; }
			f.set(std::string("tor.") + regionBook(r).def.id, 1); emit(EvKind::Effect, -1, g.p, "tor.auf", regionBook(r).def.id, g.yaw); emit(EvKind::Step, -1, g.p, "Der Sturm reisst auf", std::string("Dahinter ") + dahinter(r) + "."); break; }
		// Gebiet: wer eine Weile drin ist, hat es entdeckt
		const int r = regionAt(p); if (r != W.at) { W.at = r; W.inT = 0; } W.inT += step; const std::string id = regionBook(r).def.id, key = "gebiet." + id; if (W.inT > 1.1f && !f.has(key) && (r >= int(kLands) || !(shut >> r & 1) || stormAt(shut, p.x, p.y) < kStormEdge)) { f.set(key, 1); if (r != int(Land::Tal) && r != kRegElysara && r != kRegUmbrael) { emit(EvKind::Step, int(i), p, regionBook(r).def.name, regionBook(r).def.line); emit(EvKind::Effect, int(i), p, "gebiet", id, float(r)); } } // Elysara und Umbrael stellt die Geschichte selbst vor
		// Orte: von weitem gesehen, dann besucht
		if (realmAt(p) != Realm::Valley || sqr(p.x) + sqr(p.y) < sqr(200.f)) continue; if (const float d = distXY(p, rissFuss()), have = f.get("ort.riss"); d < 90 && have < 2) { if (d < kRissPlatz + 6) { f.set("ort.riss", 2); emit(EvKind::Step, int(i), p, "Der Nahtrahmen", "Jemand hat hier die Luft zusammengenäht. Schlecht. An der Naht zieht es, und es riecht nach fremden Räumen."); emit(EvKind::Effect, -1, rissFuss() + V3{0, 0, 3}, "ort"); } else if (have < 1) f.set("ort.riss", 1); }
		if (const float d = distXY(p, turmFuss()), have = f.get("ort.turm"); d < 260 && have < 2) { if (d < kTurmPlatz + 9) { f.set("ort.turm", 2); emit(EvKind::Step, int(i), p, "Turm der Winde", "Hundert Stockwerke, sagt man. Gezählt hat sie von unten noch niemand."); emit(EvKind::Effect, int(i), turmFuss(), "ort", "turm"); } else if (have < 1) f.set("ort.turm", 1); } /* er ist von weitem zu sehen */ for (const LandSite& s : landSites()) { const float d = len(V2{p.x - s.p.x, p.y - s.p.y}); const std::string k = s.kind; if (d > s.r + 130 || k == "wasser" || k == "stein") continue; const std::string o = std::string("ort.") + s.id; const float have = f.get(o); if (have >= 2) continue; const bool big = k == "arena" || k == "dorf" || k == "riss";
			if (d < (big ? s.r * .8f + 3 : s.r + 5)) { f.set(o, 2); const SiteName* n = siteName(s.id); if (!n || k == "tor" || k == "dorf") continue; if (*n->line) { emit(EvKind::Step, int(i), p, n->name, n->line); emit(EvKind::Effect, int(i), {s.p.x, s.p.y, s.z}, "ort", s.id); } else if (k == "lager") emit(EvKind::Toast, int(i), p, std::string("Entdeckt: ") + n->name + "."); } else if (have < 1 && d < (big ? s.r + 110 : s.r + 45)) f.set(o, 1); } }
}

// ------------------------------------------------------------------ Karte
MapData mapData(const Game& g, int pl) {
	MapData m; const Facts& f = g.f; const uint32_t shut = shutLands(f); const bool ok = pl >= 0 && pl < int(g.players.size()); const V3 pp = ok ? g.players[size_t(pl)].m.p : V3{}; m.here = regionAt(pp); m.rest = ok ? restNear(pp) : -1; if (!restLit(f, m.rest)) m.rest = -1; const int home = restHome(g, pl);
	auto known = [&](const std::string& id) { const float k = f.get("ort." + id); return k >= 2 ? Known::Been : k >= 1 ? Known::Seen : Known::No; }; auto put = [&](const std::string& id, const std::string& name, const char* kind, V3 p, int region, int level, Known k) -> MapPlace& { MapPlace q; q.id = id; q.name = name; q.kind = kind; q.p = p; q.region = region; q.level = level; q.known = k; q.open = regionOpen(f, region); m.places.push_back(std::move(q)); return m.places.back(); };
	for (int r = 0; r < kRegions; ++r) { MapRegion q; q.region = r; const std::string id = regionBook(r).def.id; q.open = regionOpen(f, r); q.why = regionWhy(g, r); q.mid = r < int(kLands) ? landDef(Land(r)).mid : r == kRegElysara ? V2{250, 40} : r == kRegUmbrael ? V2{150, 60} : portals()[size_t(r - kRegSturm)].p.xy(); q.known = r == int(Land::Tal) || f.has("gebiet." + id) || (r == kRegElysara && f.has("himmel.betreten")) || (r == kRegUmbrael && f.has("umbrael.betreten")) ? Known::Been : f.has("tor." + id) ? Known::Seen : Known::No; m.regions.push_back(q); }
	for (const LandSite& s : landSites()) { const std::string k = s.kind; if (k == "stein" || k == "wasser" || k == "rast" || k == "tor" || k == "tal") continue; const SiteName* n = siteName(s.id); MapPlace& q = put(s.id, n ? n->name : s.id, k == "arena" ? "hueter" : s.kind, {s.p.x, s.p.y, s.z}, int(s.land), n && n->level ? n->level : regionBook(int(s.land)).def.lo, known(s.id)); if (k == "arena") q.done = wardenBeaten(f, s.id); }
	{ put("dorf.tal", "Lärchenfall", "dorf", kSquare, 0, 0, Known::Been); for (size_t i = 0; i < villages().size(); ++i) { const VillageDef& V = villages()[i]; const V3 c = villageMid(i); if (realmAt(c) == Realm::Valley && sqr(c.x) + sqr(c.y) > sqr(kValleyR)) continue; put(std::string("dorf.") + V.id, V.name, "dorf", c, regionAt(c), 0, f.has(std::string("dorf.") + V.id) ? Known::Been : Known::No); } } // die Doerfer draussen stehen schon unter ihren Plaetzen
	for (const GateDef& t : gates()) { MapPlace& q = put("tor." + t.id, std::string("Tor, ") + regionBook(t.region).def.name, "tor", t.p, t.region, 0, known("tor." + t.id)); q.open = !(shut >> t.region & 1); if (const float have = f.get("ort.tor." + t.id); have < 1 && f.has(std::string("tor.") + regionBook(t.region).def.id)) q.known = Known::Seen; }
	for (size_t i = 0; i < rests().size(); ++i) { const RestDef& r = rests()[i]; MapPlace& q = put("rast." + r.id, r.name, "rast", r.p, r.region, 0, restLit(f, int(i)) ? Known::Been : known(r.id)); q.lit = restLit(f, int(i)); q.home = int(i) == home; }
	for (size_t i = 0; i < portals().size(); ++i) { const PortalDef& p = portals()[i]; put(std::string("portal.") + p.id, regionBook(p.region).def.name, "portal", p.p, regionAt(p.p), regionBook(p.region).def.lo, f.has(std::string("ort.portal.") + p.id) ? Known::Seen : Known::No).open = regionOpen(f, p.region) && portalBuilt(int(i)) && !portalZu(int(i)); }
	{ MapPlace& q = put("riss", "Der Nahtrahmen", "riss", rissFuss(), int(Land::Tal), 1, known("riss")); q.done = pl >= 0 && pl < int(g.players.size()) && g.mod.riss.best(g, pl) > 0; }
	{ MapPlace& q = put("turm", "Turm der Winde", "turm", turmFuss(), int(Land::Kueste), 5, known("turm")); q.done = pl >= 0 && pl < int(g.players.size()) && g.mod.turm.best(g, pl) >= kTurmStock; }
	for (size_t i = 0; i < lots().size(); ++i) { const LotDef& l = lots()[i]; const bool own = g.mod.grund.of(int(i)); const std::string id = regionBook(l.region).def.id; const bool been = l.region == int(Land::Tal) || f.has("gebiet." + id) || (l.region == kRegElysara && f.has("himmel.betreten")) || (l.region == kRegUmbrael && f.has("umbrael.betreten")); MapPlace& q = put(std::string("grund.") + l.id, l.name, "land", lotFrame(g.world, l).p, l.region, l.level, own ? Known::Been : been ? Known::Seen : Known::No); q.done = own; q.open = own || (q.open && g.mod.grund.open(f, int(i))); } // Grundstuecke: done heisst gekauft
	for (const LandWay& w : landWays()) { MapWay q; q.pts = w.pts; q.w = w.w; if (w.pts.empty()) continue; const V2 mid = w.pts[w.pts.size() / 2]; q.region = int(landAt(mid.x, mid.y)); int got = 0; for (const MapPlace& p : m.places) if (p.known == Known::Been) for (const V2 e : {w.pts.front(), mid, w.pts.back()}) if (len(p.p.xy() - e) < 40) { ++got; break; } q.known = got > 1 ? Known::Been : got ? Known::Seen : Known::No; m.ways.push_back(std::move(q)); }
	for (const MapPlace& p : m.places) if (p.kind != "land" && p.region >= 0 && p.region < int(m.regions.size())) { ++m.regions[size_t(p.region)].total; m.regions[size_t(p.region)].found += p.known == Known::Been; } return m;
}
} // namespace aether
