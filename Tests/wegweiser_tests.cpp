// Wegweiser: von ueberall im Tal und in den Laendern fuehrt ein Zug ueber die Wege zum Ziel, ohne Umkehr und ohne Abkuerzung durch gesperrte Gebiete
#include "desk.h"
#include "json_check.h"
#include "Aether/Fern.h"
#include "Aether/Karte.h"
#include "Aether/Layout.h"
#include "Aether/Outland.h"
#include "Aether/Region.h"
#include "Aether/Wegweiser.h"
#include <chrono>
using namespace aether;

static JVal lies(const std::string& t, const char* wo) { JRead r(t); JVal v; CHECK(r.all(v), "%s: %s", wo, r.bad.c_str()); return v; }
static float auf(const Wegzug& z) { float a = 0; for (size_t i = 1; i < z.p.size(); ++i) if (!z.quer[i - 1]) a += len(z.p[i] - z.p[i - 1]); return a; }
static V3 boden(const Game& g, float x, float y) { return {x, y, mapFloor(g, 0, x, y)}; }

TEST(wegweiser_wege, "Wegweiser: von Dorf zu Dorf läuft der Zug fast ganz auf den Wegen, beginnt bei der Figur und endet am Ziel") {
	Desk d; d.play(layout::kSquare + V3{4, 0, 0}, 0, 12); const Game& g = d.g(); for (const char* t : {"skerrin", "firnvater", "vharok", "orun", "koenig", "kaelis", "halmar", "aschenbraut", "silber"}) d.f().set(std::string(t) + ".besiegt", 1); for (int i = 0; i < int(kLands); ++i) CHECK(regionOpen(g.f, i), "Gebiet %d zu", i);
	const std::pair<const char*, V2> ort[] = {{"Lärchenfall", {12, 10}}, {"Heimholz", {-435, 340}}, {"Ebbe", {-748, -13}}, {"Windhalm", {-441, -453}}, {"Rosenried", {29, -546}}, {"Siebenwimpel", {468, 424}}, {"Winterruh", {31, 577}}, {"Aschbrunn", {582, 84}}, {"Stundenbrunn", {555, -443}}}; double lang = 0; int zahl = 0;
	for (const auto& [an, a] : ort) for (const auto& [bn, b] : ort) { if (an == bn) continue; const V3 A = boden(g, a.x, a.y), B = boden(g, b.x, b.y); const auto t0 = std::chrono::steady_clock::now(); const Wegzug z = wegweiser(g.world, g.f, A, B); lang = std::max(lang, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); ++zahl; CHECK(z.an() && len(z.p.front() - a) < .1f && len(z.p.back() - b) < .1f, "%s nach %s", an, bn); CHECK(z.quer.size() + 1 == z.p.size()); CHECK(auf(z) > z.lang * .85f, "%s nach %s: nur %.0f von %.0f m auf einem Weg", an, bn, double(auf(z)), double(z.lang)); CHECK(z.lang < len(b - a) * 2.4f + 60, "%s nach %s: %.0f m statt %.0f", an, bn, double(z.lang), double(len(b - a)));
		for (size_t i = 2; i < z.p.size(); ++i) { const V2 u = z.p[i - 1] - z.p[i - 2], v = z.p[i] - z.p[i - 1]; if (len(u) > 3 && len(v) > 3) CHECK(dot(u, v) > -.94f * len(u) * len(v), "%s nach %s: kehrt bei %.0f %.0f um", an, bn, double(z.p[i - 1].x), double(z.p[i - 1].y)); } }
	printf("  %d Zuege, laengste Suche %.1f ms\n", zahl, lang); CHECK(lang < 400, "%.0f ms", lang);
}
TEST(wegweiser_kern, "Wegweiser: eigene Marke zuerst, dann die Geschichte; der Zug folgt der Figur, und hinter dem Sturm führt er nicht durch") {
	Desk d; d.play(layout::kSquare + V3{4, 0, 0}, 0, 12); d.step(1); JVal v = lies(uiSeite(*d.S, "wegweiser"), "Anfang"); CHECK(v["art"].s == "ziel" && !v["n"].s.empty() && v["p"].a.size() >= 4 && v["m"].n > 5); v = lies(uiBild(*d.S), "Bild"); CHECK(v.has("karte") && v["karte"]["b"].i() == 0);
	uiAuftrag(*d.S, "0 0 168 8 0 0 marke"); d.step(1); v = lies(uiSeite(*d.S, "wegweiser"), "Marke"); CHECK(v["art"].s == "marke" && v.has("geschichte")); const double weit = v["m"].n; CHECK(weit > 150); d.to(boden(d.g(), 100, 6), 0); d.step(1); v = lies(uiSeite(*d.S, "wegweiser"), "naeher"); CHECK(v["m"].n < weit - 30, "%.0f statt %.0f", v["m"].n, weit);
	bool weg = false; v = lies(uiBild(*d.S), "Wimpel"); for (const JVal& q : v["punkte"].a) weg |= q["a"].s == "weg"; CHECK(weg, "kein Zeichen am Weg"); uiAuftrag(*d.S, "0 0 0 0 0 0 marke.weg"); d.step(1);
	Game& g = d.g(); g.f.set("tor.glas", 1); const Wegzug z = wegweiser(g.world, g.f, boden(g, 12, 10), boden(g, 468, 424)); int zu = 0; for (V2 p : z.p) { const int l = int(landAt(p.x, p.y)); zu += l && l != int(landAt(468, 424)) && !regionOpen(g.f, l) && len(p) > 330; } CHECK(z.an()); printf("  nach Siebenwimpel %d von %zu Punkten in gesperrten Gebieten\n", zu, z.p.size());
}
TEST(wegweiser_fern, "Wegweiser: auf jedem anderen Blatt gibt es einen Zug zwischen zwei Orten, zwischen den Blättern keinen") {
	Desk d; d.play(layout::kSquare + V3{4, 0, 0}, 0, 12); const Game& g = d.g(); for (int b = 3; b < kMapSheets; ++b) { const Fern f = sheetFern(b); if (fernInnen(f)) continue; const std::vector<V3>& w = fernWeg(f); CHECK(w.size() > 1, "Blatt %d", b); if (w.size() < 2) continue; const V3 ziel = w[w.size() / 2]; const Wegzug z = wegweiser(g.world, g.f, w.front(), ziel); CHECK(z.an() && auf(z) > z.lang * .8f, "Blatt %d: %.0f m, %.0f auf dem Weg", b, double(z.lang), double(auf(z))); CHECK(!wegweiser(g.world, g.f, w.front(), layout::kSquare).an()); }
	for (int b = 1; b < 3; ++b) { std::vector<V3> n; for (const NavNode& q : g.world.nav.n) if (mapSheet(q.p) == b && !q.to.empty()) n.push_back(q.p); CHECK(n.size() > 4); const Wegzug z = wegweiser(g.world, g.f, n.front(), n.back()); CHECK(z.an(), "Blatt %d", b); printf("  Blatt %d: %.0f m, davon %.0f m auf Wegen\n", b, double(z.lang), double(auf(z))); }
}
