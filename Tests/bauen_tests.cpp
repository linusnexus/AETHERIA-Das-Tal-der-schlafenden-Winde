// Baumodus und Musterwahl fuer die HTML-Oberflaeche (Private/ViewBauen.cpp): die Zahlen sind die der Regeln, und der Kern malt die Leiste nicht doppelt
// UI_AUS=<ordner> schreibt bauen.json (Bilder fuer Web/ui/probe.html?daten=…) und muster.json
#include "desk.h"
#include "json_check.h"
#include "Aether/Layout.h"
#include "Aether/HudData.h"
#include <cstdlib>
using namespace aether::layout;
static JVal lies(const std::string& t, const char* wo) { JRead r(t); JVal v; CHECK(r.all(v), "%s: %s", wo, r.bad.c_str()); return v; }
static void schreib(const char* name, const std::string& t) { if (const char* dir = std::getenv("UI_AUS")) if (std::FILE* f = std::fopen((std::string(dir) + "/" + name).c_str(), "wb")) { std::fwrite(t.data(), 1, t.size(), f); std::fclose(f); } }
static void vorPlatz(Desk& d) { const float x = kPlot.x - 6, y = kPlot.y - 8; d.play({x, y, d.g().world.terrain.height(x, y)}, 1.2f, 11); d.hud().build = true; d.step(2); }

TEST(bauen_sicht, "Bauleiste: Auswahl, Preise und Vorrat stimmen mit den Regeln, der Kern malt sie nicht auch noch") {
	Desk d; vorPlatz(d); Game& g = d.g(); g.f.set("bretter", 5); g.f.set("garn", 0); g.f.set("lager.bank", 2); d.step(30); JVal v = lies(uiBild(*d.S), "ohne Anmeldung"); CHECK(v["alt"].s == "bauen" && !v.has("bauen")); CHECK(d.text("Vorrat: 5"), "ohne die Seite zeichnet der Kern");
	CHECK(uiBefehl(*d.S, "aussen", "spiel bauen")); d.step(30); std::string bilder = "{\"fest\":" + uiFest(*d.S) + ",\"bilder\":["; std::string t = uiBild(*d.S); v = lies(t, "Bauleiste"); CHECK(v["alt"].s.empty() && v.has("bauen")); CHECK(d.hud().ui.cmd.empty(), "der Kern malt noch %zu Dinge", d.hud().ui.cmd.size()); CHECK(!d.text("Vorrat"));
	const auto& F = furnDefs(); const JVal& b = v["bauen"]; CHECK(b["liste"].size() == size_t(kAnnexKinds) + F.size()); CHECK(b["v"][0].i() == 5 && b["v"][1].i() == 0 && b["haus"].b && b["w"].i() == d.hud().pick);
	for (int i = 0; i < int(b["liste"].size()); ++i) { const JVal& q = b["liste"][size_t(i)]; const bool a = i < kAnnexKinds; const std::string cost = a ? annexCost(i) : F[size_t(i - kAnnexKinds)].cost; const bool lager = !a && std::string(F[size_t(i - kAnnexKinds)].kind) == "bank"; Facts c = g.f; CHECK(q["n"].s == (a ? annexName(i) : F[size_t(i - kAnnexKinds)].name)); CHECK(q["k"].b == (lager || payCost(c, cost, true, nullptr)), "%s", q["n"].s.c_str()); CHECK(q.has("l") == lager && (!lager || q["l"].i() == 2)); CHECK(q["p"].s == (cost.empty() ? "kostet nichts" : costText(cost))); }
	bilder += t; CHECK(uiBefehl(*d.S, "bauen.wahl", "8")); CHECK(!uiBefehl(*d.S, "bauen.wahl", "99") && !uiBefehl(*d.S, "bauen.wahl", "") && !uiBefehl(*d.S, "bauen.wahl", "-1") && !uiBefehl(*d.S, "bauen.wahl", "99999999999")); d.step(3); t = uiBild(*d.S); v = lies(t, "Moebel"); CHECK(v["bauen"]["w"].i() == 8 && !v["bauen"]["haus"].b && !v["bauen"]["s"].s.empty()); bilder += "," + t;
	d.tap("Q"); d.step(2); CHECK(lies(uiBild(*d.S), "weiter")["bauen"]["w"].i() == 9, "die Taste blättert weiter"); schreib("bauen.json", bilder + "]}"); d.tap("B"); d.step(2); v = lies(uiBild(*d.S), "fertig"); CHECK(!v.has("bauen") && v["an"].i() == 1); CHECK(!uiBefehl(*d.S, "bauen.wahl", "1"), "ausserhalb des Baumodus wählt man nichts");
}
TEST(bauen_setzen, "Bauleiste: Setzen und Abbauen gehen, auch wenn die Leiste aussen gezeichnet wird, und eine Absage wird gemeldet") {
	Desk d; vorPlatz(d); Game& g = d.g(); g.f.set("bretter", 40); g.f.set("garn", 10); CHECK(uiBefehl(*d.S, "aussen", "spiel bauen")); CHECK(uiBefehl(*d.S, "bauen.wahl", "8")); /* Bank */ d.S->s.cam.pitch = -.5f; bool da = false; for (int i = 0; i < 60 && !da; ++i) { d.S->s.cam.yaw = 1.2f + float(i) * .3f; d.step(4); da = lies(uiBild(*d.S), "suchen")["bauen"]["ok"].b; } CHECK(da, "kein Platz für eine Bank: %s", d.hud().planText.c_str());
	const size_t vor = g.furn.size(); d.tap("E"); d.step(4); CHECK(g.furn.size() == vor + 1, "%zu Möbel", g.furn.size()); JVal v = lies(uiBild(*d.S), "danach"); CHECK(v["bauen"]["weg"].s == "Bank ins Lager", "weg: %s", v["bauen"]["weg"].s.c_str()); CHECK(v["bauen"]["v"][0].i() == 39, "%d Bretter", v["bauen"]["v"][0].i());
	CHECK(!v["bauen"]["ok"].b); const std::string grund = v["bauen"]["s"].s; d.tap("E"); v = lies(uiBild(*d.S), "Absage"); bool gemeldet = false; for (const JVal& q : v["ereignis"].a) gemeldet |= q["e"].s == "meldung" && !q["t"].s.empty(); CHECK(gemeldet, "die Absage kommt nicht an: %s", grund.c_str()); CHECK(g.furn.size() == vor + 1);
	d.tap("X"); d.step(4); CHECK(g.furn.size() == vor && g.f.get("lager.bank") == 1, "Bank im Lager: %d", int(g.f.get("lager.bank")));
}
TEST(muster_sicht, "Musterwahl: vier Namen aus dem Kern, und der Auftrag der Seite webt das gewählte") {
	Desk d; d.play(kHome, 0, 10); Game& g = d.g(); const std::string t = uiSeite(*d.S, "muster"); JVal v = lies(t, "muster"); CHECK(v["liste"].size() == size_t(kPatterns) && v["jetzt"].i() == int(g.f.get("muster")) - 1); for (int i = 0; i < kPatterns; ++i) CHECK(v["liste"][size_t(i)].s == patternName(i)); schreib("muster.json", "{\"muster\":" + t + "}");
	g.f.set("garn.rot", 1); g.f.set("schuetz", 1); g.f.set("schuetz.zu", 1); for (int i = 0; i < 80 * 60 && !g.water.running(); ++i) g.tick(1.f / 60.f); CHECK(g.water.running()); d.to(kMill + V3{.8f, -1.1f, kMillF2}, 1.57f); d.step(10);
	d.tap("E"); d.step(3); CHECK(d.hud().page == Page::Pattern, "am Webstuhl öffnet sich die Wahl: %s", d.hud().useId.c_str()); CHECK(lies(uiBild(*d.S), "Seite")["seite"].s == "muster"); CHECK(uiAuftrag(*d.S, "0 2 0 0 0 0 bespannung.weben")); CHECK(uiBefehl(*d.S, "seite", "")); d.step(5); CHECK(g.f.has("bespannung.gewebt") && int(g.f.get("muster")) == 3, "Muster %d", int(g.f.get("muster"))); CHECK(lies(uiSeite(*d.S, "muster"), "danach")["jetzt"].i() == 2);
}

TEST(bauen_neu, "Bauleiste: die Anmeldung der Oberflaeche ueberlebt ein neues Spiel") { // im Browser meldet sie sich einmal beim Laden an, danach beginnt oder laedt man ein Spiel
	Desk d; CHECK(uiBefehl(*d.S, "aussen", "spiel bauen")); vorPlatz(d); d.step(30); const JVal v = lies(uiBild(*d.S), "nach neuem Spiel"); CHECK(v["alt"].s.empty() && v.has("bauen"), "der Kern malt die Leiste wieder selbst");
}
