// Alte Spielstaende: jede Datei in saves/ stammt aus einer frueheren Fassung des Kerns und muss sich immer laden lassen.
// Dateien hier nie anpassen, damit ein Test gruen wird. Neue Staende kommen mit neuen Fassungen dazu, siehe saves/LIESMICH.md.
#include "spiel.h"
#include "Aether/Quest.h"
#include <filesystem>
#include <fstream>

static std::string slurp(const std::filesystem::path& p) { std::ifstream f(p, std::ios::binary); return std::string((std::istreambuf_iterator<char>(f)), {}); }
static std::vector<std::vector<std::string>> rows(const std::string& s, char kind) { std::vector<std::vector<std::string>> o; size_t i = 0; while (i < s.size()) { size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); if (s[i] == kind && i + 1 < s.size() && s[i + 1] == ' ') { std::vector<std::string> w; size_t a = i; while (a < e) { size_t b = s.find(' ', a); if (b == std::string::npos || b > e) b = e; if (b > a) w.push_back(s.substr(a, b - a)); a = b + 1; } o.push_back(w); } i = e + 1; } return o; }

TEST(s_old, "Alte Spielstaende: jede fruehere Fassung laedt vollstaendig, niemand steckt fest, das Tal laeuft weiter") {
	int files = 0; std::vector<std::filesystem::path> all; for (const auto& f : std::filesystem::directory_iterator(AETHER_SAVES)) if (f.path().extension() == ".txt") all.push_back(f.path()); std::sort(all.begin(), all.end());
	for (const auto& path : all) {
		++files; const std::string n = path.filename().string(), s = slurp(path); Game& g = fresh(); std::string err; CHECK(g.load(s, &err), "%s: %s", n.c_str(), err.c_str());
		// Fortschritt, Vorraete und Gebautes bleiben Zeile fuer Zeile erhalten
		for (const auto& r : rows(s, 'f')) if (r.size() == 3 && r[1] != "lockfeuer") { const float want = std::strtof(r[2].c_str(), nullptr); CHECK(std::fabs(g.f.get(r[1]) - want) <= 1e-4f * std::max(1.f, std::fabs(want)), "%s: %s war %s, ist %g", n.c_str(), r[1].c_str(), r[2].c_str(), double(g.f.get(r[1]))); }
		const auto a = rows(s, 'a'), m = rows(s, 'm'), p = rows(s, 'p'); CHECK(a.size() >= 1 && g.annexes.size() == a.size() && g.furn.size() == m.size(), "%s: %zu/%zu Anbauten, %zu/%zu Moebel", n.c_str(), g.annexes.size(), a.size(), g.furn.size(), m.size());
		for (size_t i = 0; i < a.size() && i < g.annexes.size(); ++i) { const V3 q{std::strtof(a[i][3].c_str(), nullptr), std::strtof(a[i][4].c_str(), nullptr), std::strtof(a[i][5].c_str(), nullptr)}; CHECK(dist(q, g.annexes[i].p) < .01f, "%s: Anbau %zu verschoben", n.c_str(), i); const int in = g.world.nav.find("anbau" + std::to_string(g.annexes[i].id) + ".innen"); CHECK(in >= 0 && !g.world.nav.route(g.world.nav.find("platz"), in).empty(), "%s: kein Weg zum Anbau %zu", n.c_str(), i); }
		CHECK(p.size() == 2, "%s: %zu Figuren gespeichert", n.c_str(), p.size()); for (const auto& r : p) { int k = -1; for (size_t i = 0; i < g.players.size(); ++i) if (g.players[i].id == r[1]) k = int(i); CHECK(k >= 0, "%s: Figur %s fehlt", n.c_str(), r[1].c_str()); if (k < 0) continue; const V3 q{std::strtof(r[3].c_str(), nullptr), std::strtof(r[4].c_str(), nullptr), std::strtof(r[5].c_str(), nullptr)}; CHECK(dist(g.players[size_t(k)].m.p, q) < .2f, "%s: Figur versetzt", n.c_str()); }
		CHECK(*questStep(g.f).id != 0, "%s: kein Schritt der Geschichte", n.c_str());
		// Speichern und nochmals laden aendert nichts mehr (Figuren ausgenommen: sie werden beim Laden zwei bis fuenf Zentimeter angehoben)
		const std::string s1 = g.save(); CHECK(g.load(s1, &err), "%s: zweites Laden: %s", n.c_str(), err.c_str()); CHECK(shared(g.save()) == shared(s1), "%s: Speichern nicht stabil", n.c_str());
		// Eine Minute weiterspielen: alle bleiben im Tal, niemand faellt durch Boden, der sich seither geaendert hat
		int back = 0; for (int i = 0; i < 60 * 20; ++i) { g.tick(1 / 20.f); for (Player& q : g.players) { for (const MoveEvent& e : q.m.events) back += e.e == Ev::Respawn; q.m.events.clear(); } g.events.clear(); }
		CHECK(back == 0, "%s: %d Rueckholungen", n.c_str(), back); for (const Player& q : g.players) if (q.id != "tester") CHECK(q.m.grounded() || q.m.mode == Move::Swim, "%s: %s steht nicht", n.c_str(), q.name.c_str()); for (const Npc& b : g.npcs) if (b.mirror() && !g.npcHere(b)) CHECK(!g.f.has("faden.ende") && b.m.p.z == -900, "%s: %s wartet nicht drüben", n.c_str(), b.name.c_str()); /* die Spiegelleute gibt es erst ab dem ersten Portal */ else if (g.npcHere(b) || b.folk() < 0) CHECK(std::isfinite(b.m.p.z) && (b.m.p.z > 10 || fernAt(b.m.p) != Fern::Kein /* wer in einer der neuen Welten wohnt */ || (b.folk() >= 0 && dist(b.m.p, villageMid(size_t(folkDefs()[size_t(b.folk())].village))) < 25)), "%s: %s ist verschwunden", n.c_str(), b.name.c_str());
	}
	printf("  %d Fassungen geladen\n", files); CHECK(files >= 5, "nur %d alte Staende gefunden", files);
}

TEST(s_future, "Spielstand: unbekannte Eintraege einer Erweiterung bleiben beim Laden und Speichern erhalten") {
	Game& g = fresh(); g.f.set("elysara.siegel", 3); g.f.set("umbrael.kristall", .5f); const std::string s = g.save(); Game& h = fresh(); std::string err; CHECK(h.load(s, &err), "%s", err.c_str()); CHECK(h.f.get("elysara.siegel") == 3 && h.f.get("umbrael.kristall") == .5f, "Eintraege verloren"); const std::string t = h.save(); CHECK(t.find("elysara.siegel 3") != std::string::npos, "nicht wieder gespeichert");
}
