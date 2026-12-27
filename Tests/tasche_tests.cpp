// Seiten «tasche», «werte» und «fertigkeiten»: was dort steht, stimmt mit den Regeln ueberein, und was sie anbieten, nimmt der Kern an.
// Mit TASCHE_AUS=<datei> schreiben die Tests Beispiele fuer Web/ui/probe.html?seite=tasche&dazu=<datei>, je Seite unter ihrem Namen
#include "Aether/HudData.h"
#include "desk.h"
#include "json_check.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
namespace {
struct Beutel : Desk {
	Beutel(int level, double funken) { play(layout::kSquare, 0, 11); f().set("nacht.hinweis", 1); g().peaceful = true; g().mobs.clear(); g().mobT = 1e6f; g().mod.rpg.grant(g(), 0, level); g().mod.tasche.grant(g(), 0); for (Gear& q : pack().all) q.level = level; g().mod.rpg.credit(g(), 0, funken); S->command("aussen", "spiel tagebuch land tasche werte fertigkeiten"); m().p = {60, -60, 0}; step(4); }
	Pack& pack() { return g().mod.tasche.grant(g(), 0); }
	int gear(const char* def, int level, Rarity r, int plus = 0, Elem e = Elem::None, int salt = 0) { Gear q; q.def = def; q.level = level; q.rar = r; q.plus = plus; q.elem = e; for (int i = 0; i < int(r); ++i) q.perks.push_back({Boon((i * 3 + level + salt) % kBoons), .55f + .09f * float(i)}); return g().mod.tasche.put(g(), 0, q); }
	bool ask(const std::string& t) { const size_t n = hud().orders.size(); if (!uiAuftrag(*S, t) || hud().orders.size() != n + 1) return false; const Order o = hud().orders.back(); hud().orders.pop_back(); return g().order(0, o); }
	JVal page(const std::string& name) { const std::string t = uiSeite(*S, name); JRead r(t); JVal v; CHECK(r.all(v), "%s: kein gueltiges JSON: %s", name.c_str(), r.bad.c_str()); return v; }
	void voll() { // eine Tasche nach ein paar Abenden
		for (int L : {1, 20, 40}) pack().mats[matFor(L)] = 9 + L / 4; pack().mats["rest"] = 2; const int L = g().mod.rpg.level(g(), 0);
		ask("tasche.anlegen.kopf " + std::to_string(gear("satz.loden.kopf", L, Rarity::Rare, 2))); ask("tasche.anlegen.brust " + std::to_string(gear("satz.loden.brust", L - 1, Rarity::Fine, 3))); ask("tasche.anlegen.waffe2 " + std::to_string(gear("arm.bow", L - 2, Rarity::Rare, 1, Elem::Frost))); ask("tasche.anlegen.talisman1 " + std::to_string(gear("talisman.funken", L - 1, Rarity::Rare)));
		const std::string relic = std::string("eigen.") + relicDefs()[0].boss; gear(relic.c_str(), L + 1, Rarity::Fabled, 0, Elem::Storm); static const char* def[] = {"arm.hammer", "satz.loden.haende", "talisman.schaden", "arm.spear", "satz.loden.beine", "arm.twin", "satz.loden.kopf", "talisman.glueck", "arm.staff", "arm.scythe", "arm.great", "satz.loden.brust"};
		for (int i = 0; i < 26; ++i) gear(def[i % 12], std::max(1, L - 6 + i * 5 % 11), Rarity(i * 7 % 11 < 4 ? 0 : i * 7 % 11 < 7 ? 1 : i * 7 % 11 < 9 ? 2 : i * 7 % 11 < 10 ? 3 : 5), i % 5 == 0 ? i % 4 : 0, i % 3 ? Elem::None : Elem(1 + i % 6), i); pack().all.back().keep = true;
	}
};
double zahl(const JVal& v, const char* k) { return v[k].n; }
const JVal* stueck(const JVal& v, int nr) { for (const JVal& q : v["stuecke"].a) if (int(q["nr"].n) == nr) return &q; return nullptr; }
void schreib(const std::string& zeile) { const char* n = std::getenv("TASCHE_AUS"); static std::string all; if (!n) return; all += (all.empty() ? "{" : ",") + zeile; std::ofstream(n) << all << "}"; }
}
TEST(tasche_auf, "Tasche: Taste I schlaegt sie auf, im Buch wird geblaettert, die Welt laeuft weiter") {
	Beutel d(12, 900); d.tap("I"); d.step(2); CHECK(d.hud().page == Page::Bag, "I oeffnet sie nicht"); CHECK(!d.S->paused(), "haelt die Welt an"); CHECK(uiBefehl(*d.S, "seite", "werte") && d.hud().page == Page::Traits && uiBefehl(*d.S, "seite", "fertigkeiten") && d.hud().page == Page::Skills && uiBefehl(*d.S, "seite", "tagebuch") && uiBefehl(*d.S, "seite", "tasche") && d.hud().page == Page::Bag, "blaettern"); d.hud().close(); CHECK(d.hud().page == Page::None, "Schliessen fuehrt ins Spiel");
	d.hud().open(Page::Menu); CHECK(uiBefehl(*d.S, "seite", "tasche")); d.hud().close(); CHECK(d.hud().page == Page::Menu, "aus der Pause geoeffnet, dorthin zurueck"); d.hud().close(); d.S->command("aussen", "spiel"); d.tap("I"); d.step(2); CHECK(d.hud().page == Page::None, "ohne Oberflaeche ginge eine leere Seite auf");
}
TEST(tasche_vergleich, "Tasche: Vergleich und Gesamtzahlen stimmen mit dem ueberein, was nach dem Anlegen gilt") {
	Beutel d(12, 900); d.voll(); JVal v = d.page("tasche"); schreib("\"tasche\":" + uiSeite(*d.S, "tasche")); CHECK(v["stuecke"].size() == d.pack().all.size() && v["plaetze"].size() == size_t(kSlots), "unvollstaendig"); Game& g = d.g(); Bite b; b.level = 12; const std::string start = g.save(); int geprueft = 0, besser = 0;
	CHECK(std::fabs(zahl(v, "a") - double(shownHarm(10 * g.mod.rpg.deal(g, 0, 12), 12))) <= 1, "Angriff %.1f", zahl(v, "a")); CHECK(std::fabs(zahl(v, "w") - double(shownHarm(10 / g.mod.rpg.take(g, 0, b), 12))) <= 1, "Abwehr %.1f", zahl(v, "w"));
	std::vector<int> ids; for (const Gear& q : d.pack().all) ids.push_back(q.id);
	for (int id : ids) { const JVal* q = stueck(v, id); CHECK(q); if (!q || !q->has("kann")) continue; for (const JVal& k : (*q)["kann"].a) {
		const int i = int(k["i"].n); if (q->has("schwer")) { CHECK(!d.ask(std::string("tasche.anlegen.") + slotKey(GearSlot(i)) + " " + std::to_string(id)), "zu schwer und doch angelegt"); continue; }
		const Pack alt = d.pack(); if (i < 2 && d.pack().at(GearSlot(i))) d.pack().hand = i; const JVal vor = d.page("tasche"); CHECK(d.ask(std::string("tasche.anlegen.") + slotKey(GearSlot(i)) + " " + std::to_string(id)), "%s laesst sich nicht anlegen", (*q)["n"].s.c_str()); if (i < 2) d.pack().hand = i; const JVal nach = d.page("tasche");
		CHECK(zahl(nach, "a") - zahl(vor, "a") == k["a"].n && zahl(nach, "w") - zahl(vor, "w") == k["w"].n, "%s auf Platz %d: versprochen %+.0f %+.0f, gebracht %+.0f %+.0f", (*q)["n"].s.c_str(), i, k["a"].n, k["w"].n, zahl(nach, "a") - zahl(vor, "a"), zahl(nach, "w") - zahl(vor, "w")); if (k["u"].n > 0) { ++besser; CHECK(k["a"].n * 1.0 + k["w"].n > 0 || k["e"].size(), "besser ohne Grund"); } ++geprueft; d.pack() = alt; } }
	CHECK(geprueft > 20 && besser > 2, "%d geprueft, %d besser", geprueft, besser); (void)start;
}
TEST(tasche_taten, "Tasche: gesperrt bleibt gesperrt, Zerlegen gibt, was dasteht, eine Waffe bleibt immer, Haerten geht im Feld bis +3") {
	Beutel d(12, 90000); d.voll(); d.pack().mats[matFor(12)] = 400; Game& g = d.g(); const int id = d.gear("arm.hammer", 12, Rarity::Fine), zu = d.gear("arm.spear", 3, Rarity::Plain), schwer = d.gear("arm.sword", 16, Rarity::Fine); JVal v = d.page("tasche"); const std::string n = " " + std::to_string(id);
	CHECK((*stueck(v, schwer)).has("schwer") && !stueck(v, id)->has("schwer"), "Stufe"); bool weak = false; for (const JVal& q : v["schwach"].a) { weak |= int(q.n) == zu; const Gear* w = d.pack().find(int(q.n)); CHECK(w && !w->keep && w->rar <= Rarity::Solid && d.pack().worn(w->id) < 0, "zu Unrecht als schwach gelistet"); } CHECK(weak, "der alte Speer fehlt unter den schwachen");
	CHECK(d.ask("tasche.sperren" + n) && !d.ask("tasche.zerlegen" + n) && stueck(d.page("tasche"), id)->has("zu") && d.ask("tasche.sperren" + n), "Schloss");
	for (int i = 0; i < 3; ++i) { CHECK(!(*stueck(d.page("tasche"), id))["haerten"].has("nein") && d.ask("tasche.verstaerken" + n), "Haerten %d", i); } v = d.page("tasche"); CHECK((*stueck(v, id))["haerten"]["nein"].s.find("Werkbank") != std::string::npos && !d.ask("tasche.verstaerken" + n), "ab +4 braucht es die Werkbank");
	const JVal e = (*stueck(v, id))["erloes"]; const double f0 = g.mod.rpg.stats(g, 0)->funken; const int m0 = d.pack().mats[matFor(12)]; CHECK(d.ask("tasche.zerlegen" + n)); CHECK(g.mod.rpg.stats(g, 0)->funken - f0 == e["p"].n && d.pack().mats[matFor(12)] - m0 == int(e["m"].n), "versprochen %.0f und %.0f, bekommen %.0f und %d", e["p"].n, e["m"].n, g.mod.rpg.stats(g, 0)->funken - f0, d.pack().mats[matFor(12)] - m0);
	CHECK(d.ask("tasche.hand 0") && d.page("tasche")["hand"].n == 1 && d.ask("tasche.ablegen.waffe1 0"), "Hand"); v = d.page("tasche"); CHECK((*stueck(v, d.pack().on[1])).has("bleibt") && !d.ask("tasche.ablegen.waffe2 0"), "die letzte Waffe abgelegt"); CHECK(d.ask("tasche.ablegen.kopf 0") && d.page("tasche")["plaetze"][2]["nr"].n == 0, "ablegen");
}
TEST(tasche_werte, "Werte: die Vorschau der Punkte trifft ein, neu verteilen kostet, was dasteht") {
	Beutel d(12, 90000); d.voll(); Game& g = d.g(); CHECK(d.ask("rpg.punkt.kraft 4") && d.ask("rpg.punkt.glueck 2")); JVal v = d.page("werte"); schreib("\"werte\":" + uiSeite(*d.S, "werte")); CHECK(v["offen"].n == 27 && v["werte"].size() == size_t(kTraits) && v["werte"][0]["p"].n == 4 && v["vor"].n == 0, "Punkte"); const JVal w = d.page("werte 5 3 2 1"); schreib("\"werte 5 3 2 1\":" + uiSeite(*d.S, "werte 5 3 2 1")); CHECK(w["vor"].n == 11 && w["werte"][0]["dann"].s != w["werte"][0]["jetzt"].s, "Vorschau");
	CHECK(d.page("werte 99 9 9 9")["vor"].n == 27 && d.page("werte -4 x")["vor"].n == 0, "mehr vorgemerkt als offen"); CHECK(d.ask("rpg.punkt.kraft 5") && d.ask("rpg.punkt.licht 3") && d.ask("rpg.punkt.ausdauer 2") && d.ask("rpg.punkt.glueck 1")); const JVal n = d.page("werte"); for (int i = 0; i < kTraits; ++i) CHECK(std::fabs(std::atof(n["werte"][size_t(i)]["jetzt"].s.c_str()) - std::atof(w["werte"][size_t(i)]["dann"].s.c_str())) <= 1, "%s: %s statt %s", n["werte"][size_t(i)]["n"].s.c_str(), n["werte"][size_t(i)]["jetzt"].s.c_str(), w["werte"][size_t(i)]["dann"].s.c_str());
	CHECK(std::fabs(std::atof(n["werte"][0]["jetzt"].s.c_str()) - zahl(d.page("tasche"), "a")) <= 1, "Angriff heisst auf beiden Seiten dasselbe"); CHECK(!d.ask("rpg.punkt.kraft 99"), "mehr als offen"); const double f0 = g.mod.rpg.stats(g, 0)->funken; CHECK(d.ask("rpg.punkte.neu 0") && f0 - g.mod.rpg.stats(g, 0)->funken == n["neu"]["p"].n && d.page("werte")["neu"].has("nein"), "neu verteilen");
}
TEST(tasche_fertigkeiten, "Fertigkeiten: jede Waffenart hat drei mit Text, die Boss-Waffe zeigt ihre Signatur") {
	Beutel d(5, 0); std::string erste; for (int a = 0; a < int(Arm::Count); ++a) { const int id = d.gear((std::string("arm.") + armKey(Arm(a))).c_str(), 5, Rarity::Rare); CHECK(d.ask("tasche.anlegen.waffe1 " + std::to_string(id))); const JVal v = d.page("fertigkeiten"), &w = v["waffen"][0]; CHECK(w["vorn"].b && w["kunst"].size() == 3, "%s", armKey(Arm(a))); for (const JVal& k : w["kunst"].a) CHECK(!k["n"].s.empty() && k["t"].s.size() > 20 && k["glanz"].n > 0 && !k["taste"].s.empty(), "%s: leer", armKey(Arm(a))); CHECK(w["kunst"][1]["ab"].n == 6 && (w["kunst"][2].has("ab") == (Arm(a) != Arm::Sword)), "%s: Stufe", armKey(Arm(a))); }
	for (const RelicDef& r : relicDefs()) if (r.sig) { const int id = d.gear((std::string("eigen.") + r.boss).c_str(), 5, Rarity::Fine); CHECK(d.ask("tasche.anlegen.waffe1 " + std::to_string(id)), "%s", r.boss); const JVal v = d.page("fertigkeiten"), &k = v["waffen"][0]["kunst"][2]; CHECK(k["sig"].b && k["n"].s == r.sig && k["t"].s == r.text, "%s: Signatur fehlt", r.boss); d.ask("tasche.anlegen.waffe1 1"); d.ask("tasche.zerlegen " + std::to_string(id)); }
	Beutel e(9, 400); e.voll(); const std::string relic = std::string("eigen.") + relicDefs()[0].boss; e.ask("tasche.anlegen.waffe1 " + std::to_string(e.gear(relic.c_str(), 10, Rarity::Fabled))); e.pack().hand = 0; schreib("\"fertigkeiten\":" + uiSeite(*e.S, "fertigkeiten"));
}
