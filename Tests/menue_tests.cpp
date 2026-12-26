// Menueseiten: gueltiges JSON mit allem, was die Seiten zeigen, und ein Stand, der den Rechner wechselt.
#include "spiel.h"
#include "json_check.h"
#include "Aether/ViewMenu.h"
#include "Aether/HudData.h"
#include <filesystem>
#include <fstream>
#include <set>
using namespace aether;

static JVal json(const std::string& t) { JVal v; JRead r(t); CHECK(r.all(v), "%s", r.bad.c_str()); return v; }

TEST(me_options, "Menü: jede Einstellung hat Gruppe, Satz und Vorgabe, der Wert liegt im Bereich") {
	Options o; o.fov = 90; o.guide = false; o.name = "Mara \"vom\" See"; const JVal v = json(viewOptions(o)); CHECK(v["regler"].size() == Options::sliders().size() + Options::extraSliders().size() && v["schalter"].size() == Options::toggles().size() + Options::extraToggles().size(), "%zu, %zu", v["regler"].size(), v["schalter"].size()); for (const JVal& q : v["regler"].a) if (q["mass"].s == "wahl") CHECK(float(q["werte"].size()) == float(q["bis"].n) + 1, "%s hat %zu Namen", q["id"].s.c_str(), q["werte"].size());
	const std::set<std::string> groups{"bild", "klang", "steuerung", "spiel", "zugang"}; for (const char* k : {"regler", "schalter"}) for (const JVal& q : v[k].a) CHECK(groups.count(q["gruppe"].s) && q["satz"].s.size() > 10 && !q["name"].s.empty() && q.has("vorgabe"), "%s", q["id"].s.c_str());
	for (const JVal& q : v["regler"].a) { CHECK(q["wert"].n >= q["von"].n && q["wert"].n <= q["bis"].n && q["schritt"].n > 0, "%s", q["id"].s.c_str()); if (q["id"].s == "sichtfeld") CHECK(q["wert"].n == 90 && q["vorgabe"].n == 78 && q["mass"].s == "grad", "Sichtfeld"); } for (const JVal& q : v["schalter"].a) if (q["id"].s == "zielhilfe") CHECK(!q["an"].b && q["vorgabe"].b, "Zielhilfe"); CHECK(v["name"].s == o.name, "%s", v["name"].s.c_str());
	Options p; CHECK(p.load(o.save()) && !p.guide, "Zielhilfe nicht gespeichert");
}

TEST(me_keys, "Menü: jede Handlung steht genau einmal in einer Gruppe, mit Taste, Zweittaste und Controller") {
	Options o; const JVal v = json(viewKeys(o)); std::set<std::string> seen; CHECK(v["vorgaben"].b, "Vorgaben nicht erkannt"); for (const JVal& g : v["gruppen"].a) { CHECK(!g["name"].s.empty() && g["tasten"].size() > 0, "%s", g["id"].s.c_str()); for (const JVal& t : g["tasten"].a) { CHECK(seen.insert(t["id"].s).second, "%s doppelt", t["id"].s.c_str()); for (const char* k : {"a", "b", "pad"}) CHECK(!t[k]["t"].s.empty(), "%s ohne Anzeige", t["id"].s.c_str()); CHECK(t["wann"].i() > 0, "%s gilt nie", t["id"].s.c_str()); } }
	CHECK(seen.size() == o.keys.size(), "%zu von %zu", seen.size(), o.keys.size()); o.rebind(Do::Jump, 0, "Enter"); const JVal w = json(viewKeys(o)); CHECK(!w["vorgaben"].b, "Änderung nicht erkannt"); bool found = false; for (const JVal& g : w["gruppen"].a) for (const JVal& t : g["tasten"].a) { if (t["id"].s == "springen") found = t["a"]["k"].s == "Enter" && t["a"]["t"].s == "Eingabe" && t["eigen"].b; if (t["id"].s == "benutzen" || t["id"].s == "pause") CHECK(t["muss"].b, "%s darf leer werden", t["id"].s.c_str()); } CHECK(found, "neue Taste fehlt");
}

TEST(me_streit, "Menü: beim Umbelegen bleibt jede Taste eindeutig, Pause und Benutzen verlieren ihre letzte nie") {
	Session s; s.start(false, &fresh()); auto rein = [&](const char* wo) { for (const Binding& a : s.o.keys) for (const Binding& b : s.o.keys) if (&a < &b && (a.when & b.when)) for (const std::string* x : {&a.a, &a.b, &a.pad}) for (const std::string* y : {&b.a, &b.b, &b.pad}) CHECK(x->empty() || *x != *y, "%s: %s liegt auf %s und %s", wo, x->c_str(), a.key, b.key); }; rein("Vorgabe");
	CHECK(uiBefehl(s, "taste", "springen 0 C"), "C für Springen"); rein("Springen auf C"); CHECK(s.o.bind(Do::Jump).a == "C" && s.o.bind(Do::Dash).a == "SpaceBar", "Tausch mit Ausweichen: %s", s.o.bind(Do::Dash).a.c_str()); uiBefehl(s, "tasten.neu", ""); CHECK(uiBefehl(s, "taste", "windsprung 0 Q"), "Q"); rein("Ausweichen auf Q"); CHECK(s.o.bind(Do::Dash).a == "Q", "Q");
	uiBefehl(s, "tasten.neu", ""); CHECK(!uiBefehl(s, "taste", "gleiter 1 E") && s.o.bind(Do::Use).a == "E" && s.o.bind(Do::Glide).b.empty(), "Benutzen verlor seine einzige Taste"); CHECK(!uiBefehl(s, "taste", "benutzen 0 -") && uiBefehl(s, "taste", "sprint 0 -") && s.o.bind(Do::Sprint).a.empty(), "Leeren"); CHECK(!uiBefehl(s, "taste", "gehen 2 Gamepad_FaceButton_Top") && uiBefehl(s, "taste", "gleiter 0 E") && s.o.bind(Do::Use).a == "F", "Tausch mit Benutzen");
	uint32_t z = 7; for (int i = 0; i < 400; ++i) { z = z * 1664525u + 1013904223u; const size_t n = (z >> 8) % s.o.keys.size(); const int sl = int(z >> 16) % 3; const Binding& q = s.o.keys[(z >> 20) % s.o.keys.size()]; const std::string k = sl == 2 ? q.pad : (z & 64) ? q.a : q.b; uiBefehl(s, "taste", std::string(s.o.keys[n].key) + " " + std::to_string(sl) + " " + (k.empty() ? "-" : k)); } rein("400 zufällige Wechsel"); CHECK(!s.o.bind(Do::Use).a.empty() || !s.o.bind(Do::Use).b.empty(), "Benutzen ohne Taste"); CHECK(!s.o.bind(Do::Pause).pad.empty(), "Pause ohne Knopf");
}

// Karten, wie der Kern sie wirklich schreibt, fuer die Browserproben: Ort, Tag, Stufe und der Auftrag, der bei diesen Merkmalen ansteht
static std::string cards() {
	struct K { V3 p; int day; float hour; double played; int level; const char* facts; const char* name; }; const char *tal = "glocke.1 drachen.gestiegen ", *band = "glocke.1 drachen.gestiegen segel.erstes glocke.2 glocke.3 himmelsband "; std::string o = "[";
	const K k[] = {{{163, -5, 74}, 40, 18.3f, 68400, 34, tal, "Nora"}, {kMill, 11, 11.2f, 21000, 14, "drachen.geloest drachen.kaputt schuetz garn.rot ", "Nora"}, {{322, 79, 330}, 57, 13, 104000, 46, band, "Nora"}, {{157, 45, -399}, 62, 2, 131000, 52, band, "Nora"}, {kTower, 65, 17.1f, 139500, 55, band, "Nora"}, {kSquare, 65, 16.2f, 138000, 55, band, "Nora"}, {kMill, 65, 17.6f, 141200, 55, band, "Nora"}};
	for (const K& q : k) { Game& g = fresh(); std::string w; for (const char* c = q.facts; *c; ++c) if (*c == ' ') { g.f.set(w, 1); w.clear(); } else w += *c; g.day = q.day; g.hour = q.hour; g.time = q.played; g.mod.rpg.grant(g, 0, q.level); g.f.set("p.tester.klinge", 1); g.f.set("a.schliff", 1); for (const char* h : {"boss.mahlgast.siege", "boss.nyxar.siege"}) if (q.level > 40) g.f.set(h, 1); if (q.level > 50) g.f.set("nyxar.besiegt", 1); if (q.p.z > 300) g.addPlayer("gast.0011223344556677", "Mara"); g.players[0].name = q.name; g.players[0].m.mode = Move::Air; g.players[0].m.lastSafe = q.p; o += (o.size() > 1 ? ",\n\t" : "") + viewCard(g.save(), "tester"); } return o + "]";
}

TEST(me_pages, "Menü: Pause, Koop und Standkarte sind gültiges JSON, auch auf dem Titelbild und bei Unsinn") {
	struct Browser { bool was = Options::browser; Browser() { Options::browser = true; } ~Browser() { Options::browser = was; } } browser; Session s; std::map<std::string, std::string> files; s.files.read = [&](const std::string& n, std::string& t) { const auto i = files.find(n); if (i == files.end()) return false; t = i->second; return true; }; s.files.write = [&](const std::string& n, const std::string& t) { files[n] = t; return true; }; s.start(false, &fresh());
	for (const char* n : {"pause", "einstellungen", "tasten", "koop"}) CHECK(json(uiSeite(s, n)).a.size() + json(uiSeite(s, n)).o.size() > 0, "Seite %s fehlt", n); CHECK(json(viewPause(s))["titelbild"].b && json(viewCoop(s))["spieler"].size() == 0, "Titelbild"); s.newGame(); s.g.mod.rpg.grant(s.g, s.local, 7); JVal p = json(viewPause(s)); CHECK(!p["titelbild"].b && p["ort"].s == "Weberei" && p["tag"].i() == 1 && p["stufe"].i() == 7 && !p["schritt"].s.empty() && p["sichern"].b, "Pause: %s", viewPause(s).c_str());
	s.o.name = "Nora"; const JVal c = json(viewCoop(s)); CHECK(c["spieler"].size() == 1 && c["spieler"][0]["ich"].b && c["spieler"][0]["name"].s == "Nora" && c["plaetze"].i() == kNetPlayers, "Koop: %s", viewCoop(s).c_str());
	const JVal k = json(viewCard(s.g.save(), s.userId)); CHECK(k["karte"]["stufe"].i() == 7 && k["karte"]["ich"].b, "Karte"); CHECK(json(viewCard("<html>", "x"))["grund"].s.size() > 10, "Grund fehlt");
	// Beispiele fuer die Browserproben: MENUE_DATEN=Tests/web/menue_daten.json schreibt sie neu. Was darin steht, muss der Kern noch kennen
	if (const char* out = std::getenv("MENUE_DATEN")) std::ofstream(out, std::ios::binary) << "{\n\"pause\": " << viewPause(s) << ",\n\"einstellungen\": " << viewOptions(Options()) << ",\n\"tasten\": " << viewKeys(Options()) << ",\n\"koop\": " << viewCoop(s) << ",\n\"karten\": " << cards() << "\n}\n";
	std::ifstream in(std::filesystem::path(kSavesDir) / "../web/menue_daten.json", std::ios::binary); const JVal d = json(std::string((std::istreambuf_iterator<char>(in)), {})), o = json(viewOptions(s.o)), t = json(viewKeys(s.o)); std::set<std::string> have; for (const char* n : {"regler", "schalter"}) for (const JVal& q : o[n].a) have.insert(q["id"].s); for (const JVal& q : t["gruppen"].a) for (const JVal& r : q["tasten"].a) have.insert(r["id"].s);
	size_t n = 0; for (const char* w : {"regler", "schalter"}) for (const JVal& q : d["einstellungen"][w].a) { ++n; CHECK(have.count(q["id"].s), "Beispiel kennt %s, der Kern nicht mehr", q["id"].s.c_str()); } for (const JVal& q : d["tasten"]["gruppen"].a) for (const JVal& r : q["tasten"].a) { ++n; CHECK(have.count(r["id"].s), "Beispiel kennt %s, der Kern nicht mehr", r["id"].s.c_str()); } CHECK(n > 30, "Beispiele fehlen (%zu)", n);
	for (const char* id : {"guete", "bildrate", "stimmen", "oberflaeche"}) { size_t da = 0; for (const char* w : {"regler", "schalter"}) for (const JVal& q : d["einstellungen"][w].a) da += q["id"].s == id; CHECK(da == 1, "Beispiel ohne «%s»: mit MENUE_DATEN neu schreiben", id); }
	const JVal real = json(cards()); CHECK(d["karten"].size() == real.size() && real.size() == 7, "%zu Karten", d["karten"].size()); for (size_t i = 0; i < real.size(); ++i) { const JVal &x = d["karten"].a[i]["karte"], &y = real.a[i]["karte"]; for (const auto& f : y.o) CHECK(x.o.count(f.first) == 1, "Karte %zu ohne «%s»", i, f.first.c_str()); CHECK(x["schritt"].s == y["schritt"].s && x["titel"].s == y["titel"].s && x["titel"].s.find(' ') != std::string::npos && x["schritt"].s.find(' ') == std::string::npos, "Karte %zu: Kennung «%s», Auftrag «%s»", i, x["schritt"].s.c_str(), x["titel"].s.c_str()); }
}

TEST(me_claim, "Spielstand: ein Stand vom anderen Rechner gehört der eigenen Figur, samt Klinge, Tasche und Stufe") {
	int seen = 0; for (const auto& f : std::filesystem::directory_iterator(kSavesDir)) if (f.path().extension() == ".txt") { std::ifstream in(f.path(), std::ios::binary); const std::string s((std::istreambuf_iterator<char>(in)), {}), t = Game::claim(s, "spieler"); SaveCard x, y; std::string e; CHECK(Game::card(s, "7f3a91c2", x) && Game::card(t, "spieler", y, &e) && y.hasMe && y.guests == x.guests && y.place == x.place && y.blade == x.blade, "%s: %s", f.path().filename().string().c_str(), e.c_str()); CHECK(t.find("7f3a91c2") == std::string::npos, "alte Kennung steht noch da"); CHECK(Game::claim(t, "spieler") == t, "zweites Mal anders"); ++seen; } CHECK(seen >= 5, "alte Staende fehlen");
	Game& g = fresh(); g.mod.rpg.grant(g, 0, 23); g.mod.tasche.grant(g, 0); g.addPlayer("gast.0011223344556677", "Nora"); const std::string t = Game::claim(g.save(), "spieler"); Game& h = fresh(); h.players.clear(); std::string e; CHECK(h.load(t, &e), "%s", e.c_str()); const int me = h.addPlayer("spieler", "Du"); CHECK(h.mod.rpg.level(h, me) == 23 && h.mod.tasche.pack(h, me), "Stufe %d", h.mod.rpg.level(h, me));
	g.addPlayer("anna", "Anna"); const std::string two = g.save(); { SaveCard c; CHECK(Game::card(Game::claim(two, "spieler"), "spieler", c) && c.level == 23 && c.guests == 2, "Stufe %d, %d Gaeste", c.level, c.guests); CHECK(Game::claim(two, "anna") == two, "die eigene Figur war schon da"); } CHECK(Game::claim("Unsinn", "spieler") == "Unsinn", "Unsinn verändert");
}

TEST(me_guide, "Zielhilfe: ohne sie geht der Hieb dorthin, wohin man zielt") {
	for (const bool on : {true, false}) { Game& g = fresh(); g.f.set("p.tester.klinge", 1); Player& P = g.players[0]; g.mobs.clear(); Mob m; m.p = P.m.p + V3{1.6f, 1.2f, 0}; m.st = MobSt::Chase; g.mobs.push_back(m); P.guide = on; P.in.wish = {}; CHECK(g.beginStrike(0, Strike::Cut1, V3{1, 0, 0}, true), "kein Hieb"); const float side = P.fight.dir.y; CHECK(on ? side > .3f : std::fabs(side) < .01f, "Hilfe %d: %.2f", int(on), double(side)); }
}

TEST(me_name, "Menü: Namen zählen Zeichen, nicht Bytes, auf jedem Weg gleich") {
	const std::string lang = "Ä" "öüéßÄöüéßÄöüéßÄöüéßÄöüéß", soll = "ÄöüéßÄöüéßÄöüéßÄöüéßÄöüé"; CHECK(letters(soll) == 24 && firstLetters(lang, 24) == soll && firstLetters("Mara\n vom\x7f See", 24) == "Mara vom See", "«%s»", firstLetters(lang, 24).c_str());
	CHECK(firstLetters("雪の谷🌬", 4) == "雪の谷🌬" && firstLetters("雪の谷🌬", 3) == "雪の谷" && firstLetters("ab\xC3", 9) == "ab" && firstLetters("\xBC""ab", 9) == "ab" && firstLetters("a\xE9""b", 9) == "ab", "angebrochene Zeichen");
	Session s; s.start(false, &fresh()); CHECK(uiBefehl(s, "name", lang) && s.o.name == soll, "Befehl: «%s»", s.o.name.c_str()); Options p; CHECK(p.load(s.o.save()) && p.name == soll, "Datei: «%s»", p.name.c_str()); s.o.name.clear(); CHECK(s.command("name", lang) && s.o.name == soll, "Session: «%s»", s.o.name.c_str());
	std::string alt = s.o.save(); const size_t i = alt.find(soll); CHECK(i != std::string::npos, "Name fehlt in der Datei"); alt.replace(i, soll.size(), lang); CHECK(p.load(alt) && p.name == soll, "zu langer Name in der Datei: «%s»", p.name.c_str());
}

TEST(me_ruf, "Menü: jeder Befehl an die Sitzung geht auch über den Ausgang der Oberfläche") {
	Session s; s.start(false, &fresh()); CHECK(uiBefehl(s, "aussen", "spiel titel menue") && s.hud.outside == (1u | 1u << int(Page::Title) | 1u << int(Page::Menu)), "aussen %u", s.hud.outside); CHECK(uiBefehl(s, "schalter", "reduziert 1") && s.o.reduced, "Schalter"); CHECK(!uiBefehl(s, "gibtesnicht", "1") && !uiBefehl(s, "aussen", "nirgends"), "Unsinn angenommen");
}
