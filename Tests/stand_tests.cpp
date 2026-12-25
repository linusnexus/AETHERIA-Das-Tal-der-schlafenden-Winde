// Spielstaende im Menue: Karte, Weitergabe, fremde und kaputte Dateien.
#include "spiel.h"
#include "desk.h"
#include "Aether/Layout.h"
#include "Aether/Quest.h"
#include <filesystem>
#include <fstream>
using namespace aether::layout;

static std::string read_(const std::filesystem::path& p) { std::ifstream f(p, std::ios::binary); return std::string((std::istreambuf_iterator<char>(f)), {}); }
static std::vector<std::filesystem::path> olds() { std::vector<std::filesystem::path> v; for (const auto& f : std::filesystem::directory_iterator(kSavesDir)) if (f.path().extension() == ".txt") v.push_back(f.path()); std::sort(v.begin(), v.end()); return v; }
static std::string seal(std::string s) { const size_t h = s.rfind("\nh "); if (h != std::string::npos) s.resize(h + 1); uint32_t q = 2166136261u; for (char c : s) { q ^= uint8_t(c); q *= 16777619u; } return s + "h " + std::to_string(q) + "\n"; } // wie jemand, der die Pruefsumme selbst nachrechnet
static std::string swap_(std::string s, const std::string& a, const std::string& b) { const size_t i = s.find(a); return i == std::string::npos ? s : s.replace(i, a.size(), b); }

TEST(st_card, "Spielstand: die Karte nennt Tag, Ort, Schritt, Spielzeit und Klinge, auch bei allen alten Fassungen") {
	for (const auto& path : olds()) { const std::string s = read_(path), n = path.filename().string(); SaveCard c; std::string e; CHECK(Game::card(s, "7f3a91c2", c, &e), "%s: %s", n.c_str(), e.c_str()); CHECK(c.hasMe && c.day == 12 && std::fabs(c.hour - 16.7667f) < .01f && std::fabs(c.played - 47) < .01, "%s: Tag %d, %.2f Uhr, %.1f s", n.c_str(), c.day, double(c.hour), c.played); CHECK(!c.place.empty() && !c.title.empty() && c.homes >= 3 && c.guests == 1 && c.name == "Yara", "%s: Ort «%s», Schritt «%s», %d Haeuser, %d Gaeste, Klinge %d", n.c_str(), c.place.c_str(), c.title.c_str(), c.homes, c.guests, c.blade); }
	Game& g = fresh(); struct Case_ { V3 p; const char* place; Realm r; }; const Case_ q[] = {{kMill, "Weberei", Realm::Valley}, {kTower + V3{0, 0, 12.3f}, "Erster Glockenturm", Realm::Valley}, {kSquare, "Lärchenfall", Realm::Valley}, {{163, -5, 74}, "Valdoria", Realm::Valley}, {{-99, 9, 15}, "Dreistegen", Realm::Valley}, {{322, 79, 330}, "Seraphina", Realm::Sky}, {{157, 45, -399}, "Nocthollow", Realm::Deep}, {{536, 142, 352}, "Sonnenrad", Realm::Sky}, {{152, 284, -404}, "Versunkene Krone", Realm::Deep}, {{-150, 90, 40}, "Unterwegs im Tal", Realm::Valley}};
	for (const Case_& k : q) { g.players[0].m.lastSafe = k.p; g.players[0].m.mode = Move::Air; SaveCard c; CHECK(Game::card(g.save(), "tester", c) && c.place == k.place && c.realm == k.r, "«%s» statt «%s»", c.place.c_str(), k.place); }
	g.f.set("nyxar.besiegt", 1); g.f.set("boss.nyxar.siege", 3); g.f.set("boss.mahlgast.siege", 1); g.mod.rpg.grant(g, 0, 17); g.f.set("p.tester.klinge", 1); g.f.set("a.schliff", 1); g.players[0].name = "Mara vom See"; SaveCard c; CHECK(Game::card(g.save(), "tester", c) && c.bosses == 2 && c.level == 17 && c.blade == 2 && c.name == "Mara vom See", "%d Hueter, Stufe %d, Klinge %d, «%s»", c.bosses, c.level, c.blade, c.name.c_str());
	CHECK(Game::card(g.save(), "spieler", c) && !c.hasMe && c.guests == 1 && c.name.empty(), "fremde Figur gilt als eigene");
	std::string t; CHECK(Game::summary(g.save(), t) && t.rfind("Tag ", 0) == 0, "Kurztext «%s»", t.c_str());
}

TEST(st_strip, "Spielstand: beim Weitergeben fehlen alle Mitspielenden, das eigene Tal bleibt ganz") {
	Game& g = fresh(); g.f.set("p.tester.klinge", 1); g.f.set("p.gast.1a2b3c4d5e6f7788.klinge", 1); g.f.set("p.anna.klinge", 1); g.addPlayer("gast.1a2b3c4d5e6f7788", "Nora"); g.addPlayer("anna", "Anna"); g.later = {"u gast.1a2b3c4d5e6f7788 helm 3", "u tester helm 4", "u anna helm 5"}; g.mod.rpg.grant(g, 0, 5); g.mod.rpg.grant(g, 2, 9); g.mod.tasche.grant(g, 2); g.f.set("bretter", 7);
	const std::string full = g.save(), s = Game::strip(full, "tester"); CHECK(full.find("Nora") != std::string::npos, "Vorbedingung"); for (const char* w : {"gast.", "Nora", "Anna", "anna"}) CHECK(s.find(w) == std::string::npos, "«%s» steht noch in der Datei", w);
	CHECK(s.find("u tester helm 4\n") != std::string::npos && s.find("f p.tester.klinge 1\n") != std::string::npos, "eigene Zeilen fehlen"); SaveCard c; std::string e; CHECK(Game::card(s, "tester", c, &e) && c.guests == 0 && c.hasMe, "%s", e.c_str()); CHECK(Game::strip(s, "tester") == s, "zweites Mal anders"); Game& h = fresh(); CHECK(h.load(s, &e) && h.f.get("bretter") == 7 && h.hasBlade(0), "%s", e.c_str());
	CHECK(Game::strip("Unsinn", "tester").empty(), "Unsinn angenommen"); for (const auto& p : olds()) CHECK(!Game::strip(read_(p), "tester").empty(), "%s", p.filename().string().c_str());
}

TEST(st_later, "Spielstand: Zeilen einer neueren Fassung ueberstehen Laden und Speichern, aber nicht den Weg zum Gast") {
	Game& g = fresh(); g.later = {"u tester ruestung.sturm 3 0.5", "zz9 frei erfunden 1e3"}; const std::string s = g.save(); Game& h = fresh(); std::string e; CHECK(h.load(s, &e), "%s", e.c_str()); CHECK(h.later == g.later || h.later.size() == 2, "%zu Zeilen", h.later.size()); const std::string t = h.save(); CHECK(t.find("\nu tester ruestung.sturm 3 0.5\n") != std::string::npos && t.find("\nzz9 frei erfunden 1e3\n") != std::string::npos, "Zeilen verloren"); CHECK(h.snapshot().find("ruestung.sturm") == std::string::npos, "Zeile geht ins Netz"); Game& k = fresh(); const std::string plain = k.save(); CHECK(h.load(plain) && h.later.empty(), "Zeilen aus dem vorigen Stand kleben");
}

TEST(st_foreign, "Spielstand: gebastelte und kaputte Dateien werden mit Grund abgelehnt und aendern nichts") {
	Game& g = fresh(); const std::string s = g.save(), before = g.save(); std::string e; SaveCard c;
	const std::pair<std::string, const char*> bad[] = {{"", "kein Spielstand"}, {"<html>hallo</html>", "kein Spielstand"}, {s.substr(0, s.size() / 2), "unvoll"}, {swap_(s, "AETHERIA 1", "AETHERIA 2"), "neueren"}, {swap_(s, "\nc ", "\nc 9"), "beschädigt"},
		{seal(swap_(s, "\nc ", "\nq ")), "unlesbar"}, {seal(swap_(s, "\nw ", "\nw 1e300 ")), "unlesbar"}, {seal(swap_(s, "\ng ", "\ng nan ")), "unlesbar"}, {seal(swap_(s, "\nb ", "\nz rpg 1 tester 500 0 0 0 0 0 0\nb ")), "unlesbar"}, {seal(swap_(s, "\nb ", "\nz rpg 999 tester 5\nb ")), "unlesbar"}, {seal(swap_(s, "\nb ", "\nm 1e18 bett 0 0 0 0\nb ")), "unlesbar"}, {seal(swap_(s, "\nb ", "\nm 1 bett 1e9 0 0 0\nb ")), "unlesbar"}, {seal(swap_(s, " 96 ", " -4 ")), "unlesbar"}, {seal(swap_(s, " 96 ", " 99999999 ")), "unlesbar"}};
	int i = 0; for (const auto& b : bad) { ++i; e.clear(); CHECK(!Game::card(b.first, "tester", c, &e) && e.find(b.second) != std::string::npos, "Fall %d: «%s» statt «%s»", i, e.c_str(), b.second); std::string t; CHECK(!Game::summary(b.first, t), "Fall %d: Kurztext trotzdem", i); CHECK(!g.load(b.first, &e), "Fall %d geladen", i); }
	std::string many = s.substr(0, s.rfind("\nh ") + 1); for (int k = 0; k < 1200; ++k) many += "a 1 0 0 0 0 0 0 0 0\n"; CHECK(!Game::card(seal(many + "h 0\n"), "tester", c, &e), "1200 Anbauten angenommen"); CHECK(g.save() == before, "ein abgelehnter Stand hat das Spiel veraendert");
	uint32_t r = 7; int taken = 0; for (int k = 0; k < 400; ++k) { std::string q = s; for (int m = 0; m < 3; ++m) { r = r * 1664525u + 1013904223u; q[11 + (r >> 8) % (q.size() - 40)] = "0123456789.- \nabcdef"[(r >> 3) % 20]; } taken += Game::card(seal(q), "tester", c); } CHECK(taken < 400, "alles angenommen"); // Zufallsfehler mit passender Pruefsumme: darf angenommen werden, aber nie abstuerzen
}

TEST(st_canal, "Spielstand: ein Stand mit anders geteilter Rinne laedt trotzdem") {
	Game& g = fresh(); g.f.set("schuetz", 1); for (int i = 0; i < 600; ++i) g.tick(1 / 30.f); g.events.clear(); std::string s = g.save(); const size_t a = s.find("\nw "), b = s.find('\n', a + 1); std::vector<std::string> w; { std::string l = s.substr(a + 1, b - a - 1); size_t i = 0; while (i < l.size()) { size_t e = l.find(' ', i); if (e == std::string::npos) e = l.size(); w.push_back(l.substr(i, e - i)); i = e + 1; } } CHECK(w.size() == 6 + 96, "%zu Werte", w.size());
	std::string l = w[0] + " " + w[1] + " " + w[2] + " " + w[3] + " " + w[4] + " 48"; for (size_t i = 0; i < 48; ++i) l += " " + w[6 + i * 2]; s.replace(a + 1, b - a - 1, l); Game& h = fresh(); std::string e; CHECK(h.load(seal(s), &e), "%s", e.c_str()); CHECK(h.water.lvl.size() == 96 && std::fabs(h.water.lvl[40] - std::strtof(w[6 + 40].c_str(), nullptr)) < .2f, "Pegel %.2f", double(h.water.lvl[40]));
}
