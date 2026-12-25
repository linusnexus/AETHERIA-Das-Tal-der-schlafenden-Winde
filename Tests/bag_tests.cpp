// Tasche, Werte, Fertigkeiten, Sammlung, Schnellwahl: was der Browser zu lesen bekommt und was er zurueckschicken darf.
#include "test.h"
#include "bag_sample.h"
#include "json_check.h"
#include "Aether/Game.h"
#include <cmath>
#include <set>

using namespace aether; using namespace aether::view;

static JVal parse(const std::string& j, const char* what) { JVal v; JRead r(j); const bool ok = r.all(v); CHECK(ok, "%s: %s", what, r.bad.c_str()); return v; }
static const JVal& byId(const JVal& list, uint32_t id) { static const JVal none; for (const JVal& p : list.a) if (uint32_t(p["id"].n) == id) return p; return none; }

TEST(bag_json, "Tasche: jede Seite ist gültiges JSON, mit 0, 12 und 160 Stücken") {
	for (int n : {0, 12, 160}) {
		const Bag b = sample::bag(n); const JVal v = parse(bagJson(b), "tasche"); CHECK(v["seite"].s == "tasche" && int(v["stuecke"].size()) == n && v["getragen"].size() == size_t(kGears) && v["plaetze"].size() == size_t(kGears) && v["seltenheiten"].size() == size_t(kRarities), "n %d", n);
		std::set<double> ids; for (const JVal& p : v["stuecke"].a) { ids.insert(p["id"].n); CHECK(!p["name"].s.empty() && v["arten"].has(p["art"].s) && p["mit"].size() >= 1 && p["wert"].n > 0, "Stück %g", p["id"].n); const int an = p["an"].i(); CHECK(an < 0 || uint32_t(v["getragen"][size_t(an)].n) == uint32_t(p["id"].n)); }
		CHECK(int(ids.size()) == n); parse(collectionJson(sample::collection(b)), "sammlung"); parse(quickJson(sample::quick(b)), "schnellwahl");
	}
	for (int p : {0, 1, 6, 40}) parse(statsJson(sample::stats(p)), "werte"); for (int l : {0, 1, 6, 12}) parse(skillsJson(sample::skills(l, l)), "fertigkeiten");
}
TEST(bag_nasty, "Tasche: böse Namen und kaputte Zahlen richten nichts an") {
	Bag b = sample::bag(12); const float bad = std::sqrt(-1.f); b.name = "\"><img src=x onerror=alert(1)>\n\t\\"; b.pieces[8].name = "Zeile\neins \"zwei\" \\ drei\x01"; b.pieces[8].traits = {std::string("\0a", 2)}; b.pieces[9].with[0] = {bad, 1.f / 0.f, -bad}; b.now[0].life = bad; b.xp = bad; b.why[0].push_back({"?", "?", bad}); b.worn[3] = 999999;
	const JVal v = parse(bagJson(b), "tasche"); CHECK(v["name"].s == b.name && byId(v["stuecke"], b.pieces[8].id)["name"].s == b.pieces[8].name);
	Stats s = sample::stats(3); s.stats[0].gains[0].v[1] = bad; s.xp = bad; parse(statsJson(s), "werte"); Skills k = sample::skills(6, 2); k.crafts[0].nodes[4].from = {-3, 99}; k.crafts[0].nodes[4].x = bad; parse(skillsJson(k), "fertigkeiten");
}
TEST(bag_delta, "Tasche: vorher plus Unterschied ist nachher, auch nach dem Runden") {
	Rng r(3); int up = 0, down = 0; for (int i = 0; i < 4000; ++i) { const Total a{r.range(1, 900), r.range(50, 4000), r.range(0, .7f)}, b{r.range(1, 900), r.range(50, 4000), r.range(0, .7f)}; const Delta d = delta(a, b); CHECK(int(std::lround(a.harm)) + d.harm == int(std::lround(b.harm)) && int(std::lround(a.life)) + d.life == int(std::lround(b.life)) && int(std::lround(a.guard * 100)) + d.guard == int(std::lround(b.guard * 100))); if (d.harm >= 0 && d.life >= 0 && d.guard >= 0 && (d.harm || d.life || d.guard)) CHECK(d.verdict >= 0); if (d.harm <= 0 && d.life <= 0 && d.guard <= 0) CHECK(d.verdict <= 0); up += d.verdict > 0; down += d.verdict < 0; }
	CHECK(up > 1000 && down > 1000); CHECK(delta({100, 500, .3f}, {150, 510, .3f}).most == 0 && delta({100, 500, .3f}, {100, 900, .31f}).most == 1 && delta({100, 500, .3f}, {101, 505, .5f}).most == 2); const Total t{100, 500, .3f}; const Delta z = delta(t, t); CHECK(!z.harm && !z.life && !z.guard && !z.verdict); CHECK(delta(t, {100.2f, 500.1f, .301f}).verdict == 0); // was man nicht sieht, ist auch kein Pfeil
}
TEST(bag_seats, "Tasche: verglichen wird mit dem Platz, an den das Stück kommt") {
	const Bag b = sample::bag(12); const JVal v = parse(bagJson(b), "tasche"); int two = 0;
	for (const JVal& p : v["stuecke"].a) { const Gear home = kindDef(p["art"].s)->seat; const bool pair = home == Gear::Arm1 || home == Gear::Charm1; CHECK(p["mit"].size() == (pair ? 2u : 1u)); two += pair; for (const JVal& m : p["mit"].a) if (m["platz"].n == p["an"].n) CHECK(m["d"][0].n == 0 && m["d"][1].n == 0 && m["d"][2].n == 0 && m["u"].n == 0, "%s am eigenen Platz", p["name"].s.c_str()); }
	CHECK(two >= 4); CHECK(fits("sword", Gear::Arm2) && !fits("sword", Gear::Head) && fits("talisman", Gear::Charm2) && !fits("brust", Gear::Legs) && !fits("nichts", Gear::Arm1));
	const Piece& w = b.pieces[0]; Piece strong = w; strong.id = 7777; strong.with[0].harm = b.now[0].harm + 50; strong.with[0].life = b.now[0].life; strong.with[0].guard = b.now[0].guard; const Swap s = swapped(b, strong, Gear::Arm1); CHECK(s.d.harm == int(std::lround(b.now[0].harm + 50)) - int(std::lround(b.now[0].harm)) && s.d.verdict == 1);
}
TEST(bag_suits, "Tasche: Satzwirkungen kommen dazu und gehen verloren") {
	Bag b = sample::bag(12); for (int i = 2; i < 6; ++i) b.pieces[size_t(i)].suit = i < 5 ? "nachtstahl" : ""; CHECK(suitCount(b, "nachtstahl") == 3); Piece legs = b.pieces[5]; legs.id = 900; legs.suit = "nachtstahl"; const Swap g = swapped(b, legs, Gear::Legs); CHECK(g.gain.size() == 1 && g.lose.empty() && g.gain[0].rfind("Nachtstahl, 4 Teile: ", 0) == 0, "%zu", g.gain.size());
	Piece hat = b.pieces[2]; hat.id = 901; hat.suit = "tangpanzer"; b.pieces[4].suit = ""; const Swap l = swapped(b, hat, Gear::Head); CHECK(l.lose.size() == 1 && l.gain.empty()); const JVal v = parse(bagJson(b), "tasche"); CHECK(v["saetze"]["nachtstahl"]["hat"].n == 2 && v["saetze"]["nachtstahl"]["wirkung"][0][2].b && !v["saetze"]["nachtstahl"]["wirkung"][1][2].b);
}
TEST(bag_strong, "Tasche: zu starke Stücke sagen, was fehlt") {
	Bag b = sample::bag(12); b.pieces[8].need = b.level + 1; b.pieces[9].need = b.level + 4; b.pieces[10].need = b.level; const JVal v = parse(bagJson(b), "tasche"); const JVal &one = byId(v["stuecke"], b.pieces[8].id), &four = byId(v["stuecke"], b.pieces[9].id), &ok = byId(v["stuecke"], b.pieces[10].id);
	CHECK(one["grund"].s == "Noch zu stark für dich. Tragbar ab Stufe 35, dir fehlt noch eine." && four["grund"].s == "Noch zu stark für dich. Tragbar ab Stufe 38, dir fehlen noch 4." && !ok.has("grund") && !ok.has("ab"), "%s", one["grund"].s.c_str()); b.level = 0; CHECK(!byId(parse(bagJson(b), "tasche")["stuecke"], b.pieces[9].id).has("grund")); // ohne Stufen keine Sperre
}
TEST(bag_skills, "Fertigkeiten: Faden, Punkte und Rang entscheiden, und jeder Riegel hat einen Grund") {
	const JVal v = parse(skillsJson(sample::skills(6, 2)), "fertigkeiten"); CHECK(v["arten"].size() == 8 && v["hand"].s == "sword"); for (const JVal& c : v["arten"].a) for (const JVal& n : c["knoten"].a) { const bool full = n["rang"].n >= n["raenge"].n; CHECK(full || n["geht"].b || !n["grund"].s.empty(), "%s", n["id"].s.c_str()); CHECK(!(n["geht"].b && (!n["nah"].b || full || !c["offen"].b))); for (const JVal& f : n["von"].a) CHECK(f.n >= 0 && f.n < double(c["knoten"].size()) && c["knoten"][size_t(f.n)]["y"].n < n["y"].n, "Fäden laufen nach unten"); CHECK(n["x"].n >= 0 && n["x"].n <= 1 && n["y"].n >= 0 && n["y"].n <= 1); }
	const JVal& s = v["arten"][0]["knoten"]; CHECK(s[1]["geht"].b /* zweiter Rang */ && s[6]["geht"].b && s[8]["geht"].b && !s[11]["geht"].b && s[11]["grund"].s == "Erst ab Übung 12 mit dieser Waffe."); const JVal poor = parse(skillsJson(sample::skills(6, 1)), "fertigkeiten"); CHECK(poor["arten"][0]["knoten"][6]["grund"].s == "Dir fehlt ein Punkt."); const JVal shut = v["arten"][7]; CHECK(!shut["offen"].b && !shut["knoten"][0]["geht"].b && shut["knoten"][0]["grund"].s == shut["grund"].s);
}
TEST(bag_finds, "Sammlung: Unbekanntes verrät nur, wo es zu suchen ist") {
	const JVal v = parse(collectionJson(sample::collection(sample::bag(12))), "sammlung"); int has = 0, not_ = 0; for (const JVal& f : v["funde"].a) { if (f["hat"].b) { ++has; CHECK(!f["name"].s.empty()); } else { ++not_; CHECK(!f.has("name") && !f.has("satz") && !f["wo"].s.empty()); } } CHECK(has > 6 && not_ > 20, "%d %d", has, not_); int all = 0; for (const auto& z : v["zahl"].o) { all += z.second[1].i(); CHECK(z.second[0].n <= z.second[1].n); } CHECK(all == has + not_);
}
TEST(bag_deed, "Tasche: Aufträge aus dem Browser werden geprüft") {
	const char* good[] = {"anlegen 104 3", "ablegen 7", "sperren 104 1", "zerlegen 104 105 106", "gesehen 0", "gesehen 104 105", "hand 1", "wert kraft 2 glueck 1", "umlernen", "lernen sword.4", "taste 2 sword.4", "taste 0 -", "aussehen 3 brust.sonnenplatte.4", "aussehen 3 -", "wahl kraft 2", "wahl trank glutwasser"};
	for (const char* t : good) { DeedAsk a; CHECK(readDeed(t, a) && deedText(a) == t, "%s -> %s", t, deedText(a).c_str()); }
	const char* bad[] = {"", " ", "anlegen", "anlegen 0 3", "anlegen 104 8", "anlegen 104 -1", "anlegen 99999999999 1", "anlegen 104 3 4", "zerlegen", "zerlegen 0", "zerlegen 1 0", "gesehen 1 0", "sperren 104 2", "hand 2", "wert kraft", "wert kraft 0", "wert kraft 9999", "wert kraft 1 kraft 1", "wert <b> 1", "umlernen 1", "lernen", "lernen a b", "lernen ../x", "taste 4 a", "aussehen 9 a", "wahl kraft", "Anlegen 104 3", "loeschen 1", "anlegen 1e3 2", "wahl kraft \"x\""}; for (const char* t : bad) { DeedAsk a; CHECK(!readDeed(t, a) && a.k == Deed::Count, "%s", t); }
	std::string many = "zerlegen"; for (int i = 1; i <= kDeedMany; ++i) many += " " + std::to_string(i); DeedAsk a; CHECK(readDeed(many, a) && a.id.size() == size_t(kDeedMany)); CHECK(!readDeed(many + " 5000", a)); CHECK(readDeed("zerlegen 5 5 5 6", a) && a.id.size() == 2); CHECK(!readDeed(std::string(100000, '7'), a));
}
TEST(bag_live, "Tasche: das laufende Spiel füllt alle fünf Seiten") {
	Game g = protoGame(); const int pl = g.addPlayer("spieler", "Linnea"); CHECK(pl == 0); auto page = [&](const char* n) { std::string j; CHECK(bagPage(g, pl, n, j), "%s", n); return parse(j, n); };
	JVal v = page("tasche"); CHECK(v["name"].s == "Linnea" && v["getragen"][0].n == 0 && v["jetzt"][0][0].n == 0 && v["jetzt"][0][1].n == 150, "%g", v["jetzt"][0][1].n); CHECK(!page("fertigkeiten")["arten"][0]["offen"].b && !page("fertigkeiten")["arten"][0]["grund"].s.empty());
	g.f.set("p.spieler.klinge", 1); g.f.set("a.schliff", 1); g.f.set("a.daemmerfutter", 1); g.f.set("nachteisen", 3); v = page("tasche"); CHECK(g.hasBlade(pl)); CHECK(v["getragen"][0].n > 0 && v["jetzt"][0][0].n == 15 && v["jetzt"][0][1].n == 210, "%g %g", v["jetzt"][0][0].n, v["jetzt"][0][1].n); bool iron = false; for (const JVal& s : v["vorrat"].a) iron = iron || (s["id"].s == "nachteisen" && s["zahl"].n == 3 && !s["text"].s.empty()); CHECK(iron);
	int sum = 0; for (const JVal& r : v["warum"][1].a) sum += std::atoi(r[1].s.c_str() + 2); CHECK(sum == 210, "%d", sum); // die Aufschluesselung geht auf
	CHECK(page("sammlung")["funde"].size() == 7 && page("werte")["jetzt"][1].n == 210); const JVal q = page("schnellwahl"); int kraft = 0; for (const JVal& e : q["wahl"].a) kraft += e["gruppe"].s == "kraft"; CHECK(kraft == int(Power::Count)); std::string j; CHECK(!bagPage(g, pl, "karte", j) && bagPage(g, 99, "tasche", j)); parse(j, "ohne Figur");
	DeedAsk a; Order o; std::string why; CHECK(readDeed("wahl kraft 5", a)); const bool can = deedOrder(g, pl, a, o, why); CHECK(can == g.hasPower(pl, Power(5)) && (can || !why.empty())); CHECK(readDeed("wahl kraft 99", a) && !deedOrder(g, pl, a, o, why));
}
TEST(bag_time, "Tasche: 160 Stücke in wenigen Millisekunden") {
	const Bag b = sample::bag(160); size_t n = 0; const double t = cpuSeconds(); for (int i = 0; i < 20; ++i) n = bagJson(b).size(); const double ms = (cpuSeconds() - t) * 1000 / 20; CHECK(ms < 12 * kSlow && n < 200000, "%.2f ms, %zu Bytes", ms, n); printf("  %.2f ms, %zu Bytes\n", ms, n);
}
