// Karte: Spur, eigene Marke, Seite «karte», Kacheln.
// UI_AUS=<ordner> schreibt karte.json: Beispiele fuer Web/ui/probe.html?seite=karte&dazu=…
#include "desk.h"
#include "json_check.h"
#include "Aether/Aurelion.h"
#include "Aether/Fernwelt.h"
#include "Aether/Karte.h"
#include "Aether/Layout.h"
#include "Aether/Region.h"
#include "Aether/Warden.h"
#include <cstdio>
#include <set>

static JVal seite(Desk& d, const char* name) { const std::string t = uiSeite(*d.S, name); JRead r(t); JVal v; CHECK(r.all(v), "%s: %s", name, r.bad.c_str()); CHECK(t.find("nan") == std::string::npos && t.find("ß") == std::string::npos, "%s", name); return v; }
static const JVal* ort(const JVal& v, const std::string& id) { for (const JVal& o : v["orte"].a) if (o["id"].s == id) return &o; return nullptr; }

TEST(karte_spur, "Karte: wo man geht, ist sie gestickt, sonst nicht; Zellen passen heil in den Spielstand") {
	Facts f; CHECK(trailMark(f, {100, 200, 30}) && !trailMark(f, {100, 200, 30})); CHECK(trailAt(f, 0, {100, 200}) && !trailAt(f, 0, {500, 200}) && !trailAt(f, 1, {100, 200}) && !trailAt(f, 2, {100, 200})); Facts e; for (float x = -1275; x < 1280; x += 40) for (float y = -1275; y < 1280; y += 40) trailMark(e, {x, y, 20}); size_t n = 0; for (const auto& [k, v] : e.v) { CHECK(v == 65535.f, "%s %f", k.c_str(), double(v)); ++n; } CHECK(n == 64, "%zu Fakten fuer das ganze Land", n);
	CHECK(!trailMark(e, kKristallMitte) && mapSheet(kKristallMitte) == 4 && mapSheet({0, 0, 920}) == 3 && mapSheet({0, 0, 20}) == 0 && mapSheet({200, 0, 300}) == 1 && mapSheet({130, 40, -396}) == 2 && mapSheet({0, 0, -1250}) == 6 && mapSheet({0, 0, -2100}) == 7);
	Desk d; d.play(layout::kHome, 0, 10); Game& g = d.g(); g.f.set("spur.0.3.1", 54321); const std::string t = g.save(); Game h = protoGame(); CHECK(h.load(t)); CHECK(h.f.get("spur.0.3.1") == 54321.f && h.f == g.f);
	d.to({300, 20, 60}, 0); d.step(40); CHECK(trailAt(d.f(), 0, d.m().p.xy()), "im Spiel waechst die Spur"); const MapKnown k = mapKnown(g, 0, 0); CHECK(k.cell[size_t(mapCellAt(d.m().p.xy()))] == 2 && k.cell[size_t(mapCellAt({-900, 0}))] == 0 && k.cell[size_t(mapCellAt(layout::kSquare.xy()))] == 2);
}

TEST(karte_marke, "Karte: eigene Marke steht im Kompass, reist im Spielstand mit, gehört nur einem selbst und löst sich beim Ankommen") {
	Desk d; d.play(layout::kHome, 0, 10); Game& g = d.g(); CHECK(!mapMark(g, 0).on); CHECK(!g.order(0, {Ord::Use, "marke", 1, {200, 60, 0}, 0}) && !g.order(0, {Ord::Use, "marke", 0, {1900, 60, 0}, 0}) && !g.order(0, {Ord::Use, "marke", 99, {0, 0, 0}, 0}), "unbetretenes Blatt oder daneben");
	CHECK(uiAuftrag(*d.S, "0 0 120 -80 0 0 marke")); d.step(3); const MapMark m = mapMark(g, 0); CHECK(m.on && m.sheet == 0 && m.p.x == 120 && m.p.y == -80 && std::fabs(m.p.z - g.world.ground({120, -80, 200})) < 3.f, "Boden %.1f statt %.1f", double(m.p.z), double(g.world.ground({120, -80, 200})));
	uiBefehl(*d.S, "kompass", "1"); d.step(3); { JRead r(uiBild(*d.S)); JVal v; CHECK(r.all(v)); CHECK(v["marke"].has("w") && v["marke"].has("m")); bool there = false; for (const JVal& p : v["punkte"].a) there |= p["a"].s == "marke"; CHECK(there, "kein Zeichen in der Welt"); }
	Game h = protoGame(); CHECK(h.load(g.save())); CHECK(mapMark(h, 0).on && mapMark(h, 0).p.x == 120); const int two = g.addPlayer("k2", "Gast"); CHECK(two > 0 && !mapMark(g, two).on); CHECK(g.order(two, {Ord::Use, "marke", 0, {10, 40, 0}, 0}) && mapMark(g, two).p.x == 10 && mapMark(g, 0).p.x == 120);
	d.to({120, -80, m.p.z}, 0); d.step(30); CHECK(!mapMark(g, 0).on && mapMark(g, two).on, "angekommen"); CHECK(g.order(two, {Ord::Use, "marke.weg", 0, {}, 0}) && !mapMark(g, two).on); for (const auto& [k, v] : g.f.v) CHECK(k.find(".marke") == std::string::npos, "%s bleibt liegen", k.c_str());
}

TEST(karte_seite, "Karte als Seite: gültig von Anfang bis Ende, verrät nichts Unbekanntes, reist nur von einem brennenden Licht aus") {
	Desk d; d.play(layout::kHome, 0, 10); Session& s = *d.S; Game& g = d.g(); Facts& f = d.f(); std::string aus = "{"; const auto keep = [&](const char* n, const char* p) { aus += (aus.size() > 1 ? ",\"" : "\"") + std::string(n) + "\":" + uiSeite(s, p); };
	JVal v = seite(d, "karte"); CHECK(v["hier"].i() == 0 && v["blaetter"].size() == 1 && v["kennt"]["0"].s.size() == size_t(kMapCells * kMapCells) && !v.has("rast") && ort(v, "dorf.tal")); for (const JVal& o : v["orte"].a) CHECK(o["k"].i() > 0 || o["t"].s == "tor", "%s", o["id"].s.c_str()); for (const JVal& q : v["gebiete"].a) CHECK(q["n"].s.size() && (q["offen"].b || q.has("warum")), "%s", q["n"].s.c_str()); CHECK(!ort(v, "aurelion") && !ort(v, "kaelis")); keep("anfang", "karte");
	CHECK(uiBefehl(s, "aussen", "spiel tagebuch karte land")); d.tap("M"); CHECK(d.hud().page == Page::Map); { JRead r(uiBild(s)); JVal b; CHECK(r.all(b) && b["seite"].s == "karte"); } CHECK(!s.paused()); uiBefehl(s, "seite", "tagebuch"); CHECK(d.hud().page == Page::Journal); uiBefehl(s, "seite", "karte"); d.tap("M"); CHECK(d.hud().page == Page::None, "dieselbe Taste schliesst, auch nach dem Blaettern");
	// Rastlicht: Reise nur, wo es brennt
	const int a = restNo("tal.dorf"), b = restNo("tal.see"); f.set("rast.tal.dorf", 1); f.set("rast.tal.see", 1); v = seite(d, "karte"); CHECK(!v.has("rast") && !(*ort(v, "rast.tal.see")).has("reise")); d.to(restStand(a).p, 0); v = seite(d, "karte"); CHECK(v["rast"].s == "tal.dorf" && ort(v, "rast.tal.see") && (*ort(v, "rast.tal.see"))["reise"].b && ort(v, "rast.tal.dorf")->has("nein")); const JVal* bach = ort(v, "rast.tal.bach"); CHECK(!bach || !bach->has("reise"));
	d.S->hud.event(g, {EvKind::Effect, 0, d.m().p, "rast.karte", "tal.dorf", 0, {}}, 0); CHECK(d.hud().page == Page::Map, "das Rastlicht schlaegt die Karte auf"); CHECK(uiAuftrag(s, "0 0 0 0 0 0 reise.tal.see")); d.step(4); CHECK(dist(d.m().p, rests()[size_t(b)].p) < 6, "Reise am Licht"); d.hud().close();
	// mittendrin und am Schluss: Doerfer, Laender, Hueter, andere Welten, Orte hinter den Portalen
	for (const char* k : {"himmel.betreten", "umbrael.betreten", "gebiet.gras", "gebiet.nebel", "tor.gras", "tor.nebel", "gebiet.sturmreich"}) f.set(k, 1); for (const LandSite& q : landSites()) if (q.land == Land::Gras) f.set(std::string("ort.") + q.id, q.r > 20 ? 2 : 1); for (float t = 0; t < 1; t += .02f) { trailMark(f, {-250.f * t, 30 + 350 * t, 30}); trailMark(f, {200 + 300 * t, 60 * t, 300}); trailMark(f, {130, 40 + 200 * t, -396}); } f.set("boss.mahlgast.siege", 1); trailMark(f, kCrown);
	g.order(0, {Ord::Use, "marke", 0, {-300, 380, 0}, 0}); const int two = g.addPlayer("k3", "Linde"); g.players[size_t(two)].m.p = d.m().p + V3{12, 30, 0}; v = seite(d, "karte"); CHECK(v["blaetter"].size() == 4 && v["marke"]["b"].i() == 0 && v["leute"].size() == 1 && ort(v, "kaelis") && ort(v, "aurelion")); { const JVal* m = ort(v, "mahlgast"); CHECK(m && (*m)["fertig"].b && (*m)["wer"].s.find("Mahl") != std::string::npos && (*m)["st"].i() > 0); } keep("mitte", "karte");
	for (const auto& m : milestones()) f.set(m.first, 1); f.set("faden.ende", 1); for (int r = 0; r < kRegions; ++r) { f.set(std::string("gebiet.") + regions()[size_t(r)].id, 1); f.set(std::string("tor.") + regions()[size_t(r)].id, 1); } for (const LandSite& q : landSites()) f.set(std::string("ort.") + q.id, 2); for (const RestDef& r : rests()) f.set("rast." + r.id, 1); for (const PortalDef& p : portals()) f.set(std::string("ort.portal.") + p.id, 1); for (const WardenDef& w : wardenDefs()) f.set(std::string("boss.") + w.id + ".siege", 1); for (float x = -1240; x < 1240; x += 40) for (float y = -1240; y < 1240; y += 40) trailMark(f, {x, y, 20});
	v = seite(d, "karte"); CHECK(v["blaetter"].size() == size_t(kMapSheets)); std::set<std::string> ids; for (const JVal& o : v["orte"].a) CHECK(ids.insert(o["id"].s).second && o["n"].s.size() && o["b"].i() >= 0 && o["b"].i() < kMapSheets, "%s", o["id"].s.c_str()); for (const WardenDef& w : wardenDefs()) { const JVal* o = ort(v, w.id); CHECK(o && (*o)["t"].s == "hueter", "%s fehlt auf der Karte", w.id); } CHECK(uiSeite(s, "karte").size() < 90000, "%zu", uiSeite(s, "karte").size()); keep("alles", "karte");
	keep("kartenwege", "kartenwege"); for (int q = 3; q < kMapSheets; ++q) { const std::string n = "kartenplan." + std::to_string(q); const JVal p = seite(d, n.c_str()); CHECK(p["h"].size() == size_t(p["nx"].i() * p["ny"].i()) && p["h"].size() > 900 && p["h"].size() < 60000, "%s: %zu", n.c_str(), p["h"].size()); keep(n.c_str(), n.c_str()); } CHECK(uiSeite(s, "kartenplan.2") == "null" && uiSeite(s, "kartenplan.9") == "null");
	const JVal w = seite(d, "kartenwege"); CHECK(w["tal"].size() > 20); for (int q = 3; q < kMapSheets; ++q) CHECK(w[std::to_string(q).c_str()].size() == 1, "kein Weg auf Blatt %d", q); if (const char* dir = std::getenv("UI_AUS")) if (FILE* o = std::fopen((std::string(dir) + "/karte.json").c_str(), "wb")) { aus += "}"; std::fwrite(aus.data(), 1, aus.size(), o); std::fclose(o); }
}

TEST(karte_kacheln, "Karte: jedes Blatt hat Bild, Nachbarn schliessen ohne Naht an, Unbekanntes bleibt Tuch") {
	std::vector<uint8_t> a(size_t(kMapPx * kMapPx * 4)), b = a, c = a; const auto full = [&](const std::vector<uint8_t>& t) { size_t n = 0; for (size_t i = 3; i < t.size(); i += 4) n += t[i] > 40; return float(n) / float(kMapPx * kMapPx); };
	mapTile(MapLeaf::Land, 2, 2, 2, nullptr, a.data()); mapTile(MapLeaf::Land, 2, 2, 2, nullptr, b.data()); CHECK(a == b && full(a) > .95f); MapKnown none; none.cell.assign(size_t(kMapCells * kMapCells), 0); mapTile(MapLeaf::Land, 2, 2, 2, &none, c.data()); CHECK(full(c) < .2f, "%.2f unbekannt und doch bestickt", double(full(c)));
	mapTile(MapLeaf::Land, 2, 1, 2, nullptr, b.data()); float d = 0, e = 0; for (int y = 0; y < kMapPx; ++y) for (int q = 0; q < 3; ++q) { const auto at = [&](const std::vector<uint8_t>& t, int x) { return float(t[size_t((y * kMapPx + x) * 4 + q)]); }; d += std::fabs(at(b, kMapPx - 1) - at(a, 0)); e += std::fabs(at(a, 0) - at(a, 1)); } CHECK(d < e * 1.8f + 600, "Naht %.0f, daneben %.0f", double(d), double(e));
	for (int i = 1; i <= int(Fern::Count) - 1; ++i) { const MapField m = mapField(Fern(i)); const MapLeaf s = MapLeaf(i + 2); mapPlan(s, m.lo, m.cell, m.nx, m.ny, m.lake, m.h); float best = 0; const V2 mid = mapUv(fernDef(Fern(i)).mid); for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) { mapTile(s, 4, int(mid.x / 160.f) + x, int(mid.y / 160.f) + y, nullptr, a.data()); best = std::max(best, full(a)); } CHECK(best > .3f, "Plan %d fast leer (%.2f)", i, double(best)); }
}
