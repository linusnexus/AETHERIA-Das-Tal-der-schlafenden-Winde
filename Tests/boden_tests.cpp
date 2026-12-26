// Rauer Boden der Gebiete: Gletscherspalten der Frostgipfel, Muster im Bild gleich dem im Gelaende, begehbar trotz allem
#include "spiel.h"
#include "Aether/Outland.h"

static bool offen(V3& at) { // die naechste breite Spalte noerdlich von Winterruh
	for (float r = 20; r < 420; r += 2.5f) for (int i = 0; i < 90; ++i) { const V3 d = yawDir(kTau * float(i) / 90); const float x = 31 + d.x * r, y = 660 + d.y * r; if (spaltAt(x, y) > .95f) { at = {x, y, landHeight(x, y) + .02f}; return true; } } return false;
}
TEST(frost_frei, "Frostgipfel: Wege, Winterruh, Rastlichter, Lager und Kampfplaetze sind frei von Spalten") {
	int bad = 0, n = 0; for (const LandWay& w : landWays()) for (size_t i = 0; i + 1 < w.pts.size(); ++i) for (int k = 0; k < 6; ++k) { const V2 p = mix(w.pts[i], w.pts[i + 1], float(k) / 6); for (float s : {-1.f, 0.f, 1.f}) { const V2 d = w.pts[i + 1] - w.pts[i]; const float l = std::max(1e-3f, len(d)); ++n; bad += spaltAt(p.x - d.y / l * s * (w.w + 1), p.y + d.x / l * s * (w.w + 1)) > 0; } }
	CHECK(n > 5000 && bad == 0, "%d von %d Wegpunkten liegen ueber einer Spalte", bad, n);
	for (const LandSite& s : landSites()) for (float r = 0; r <= s.r + 2; r += 1.5f) for (int i = 0; i < 40; ++i) { const V3 d = yawDir(kTau * float(i) / 40); if (spaltAt(s.p.x + d.x * r, s.p.y + d.y * r) > 0) { CHECK(false, "%s: Spalte %.0f m neben der Mitte", s.id, double(r)); r = 1e9f; break; } }
	int tief = 0, all = 0, fremd = 0; for (float x = -1150; x < 1150; x += 7) for (float y = -1150; y < 1150; y += 7) if (const float g = spaltAt(x, y); landAt(x, y) == Land::Frost) { ++all; tief += g > .5f; } else fremd += g > 0; const float a = float(tief) / float(std::max(1, all)); printf("  %.2f %% der Frostgipfel sind offene Spalte\n", double(a * 100)); CHECK(a > .002f && a < .04f, "Anteil %.4f", double(a)); CHECK(fremd == 0, "Spalte ausserhalb der Frostgipfel");
}
TEST(frost_einbruch, "Frostgipfel: ueber einer Spalte bricht man ein, verliert Licht und kommt am Rand wieder heraus") {
	Game& g = fresh(); g.peaceful = true; V3 at; CHECK(offen(at), "keine offene Spalte bei Winterruh"); Player& P = g.players[0]; g.hoursPerSec = 0; g.hour = 12;
	tp(g, at); P.fight.safe = 0; const float l = P.fight.light; int hits = 0; bool raus = false; for (int i = 0; i < 150; ++i) { g.events.clear(); g.tick(1 / 60.f); for (const GameEvent& e : g.events) hits += e.kind == EvKind::Effect && e.a == "spalte.bricht"; raus = raus || spaltAt(P.m.p.x, P.m.p.y) < .05f; } CHECK(hits >= 1 && hits <= 3, "%d Treffer in 2.5 s", hits); CHECK(P.fight.light < l - .3f, "Licht %.2f von %.2f", double(P.fight.light), double(l)); CHECK(raus, "bleibt in der Spalte stecken");
}
static void steigung(Land l, V2 von, V2 bis, float lo, float hi) {
	int steil = 0, n = 0; double hub = 0; for (float x = von.x; x < bis.x; x += 5) for (float y = von.y; y < bis.y; y += 5) { if (landAt(x, y) != l) continue; const float a = landHeight(x, y), s = std::sqrt(sqr(landHeight(x + 2.5f, y) - a) + sqr(landHeight(x, y + 2.5f) - a)) / 2.5f; ++n; hub += s; steil += s > 1.2f; } printf("  %s: mittlere Steigung %.2f, %.1f %% steiler als 50 Grad\n", landDef(l).id, hub / n, 100. * steil / n); CHECK(hub / n > lo, "%s zu glatt", landDef(l).id); CHECK(float(steil) < float(n) * hi, "%s zu steil: %d von %d", landDef(l).id, steil, n);
}
TEST(boden_steigung, "Raue Boeden: gegliedert, aber zu Fuss zu durchqueren") {
	steigung(Land::Frost, {-300, 420}, {260, 800}, .2f, .20f); steigung(Land::Nebel, {-900, 330}, {-400, 820}, .22f, .06f);
}
TEST(nebel_tuempel, "Nebelwald: schwarze Tuempel liegen abseits der Wege und tragen einen ebenen Spiegel") {
	int n = 0; const Game& g = fresh(); for (const auto& m : g.world.sheets) if (m.id == "land.tuempel") for (const Vertex& v : m.m.v) { ++n; if (v.c.g > .9f) for (const LandWay& w : landWays()) for (const V2& p : w.pts) if (sqr(p.x - v.p.x) + sqr(p.y - v.p.y) < 9) CHECK(false, "Weg bei %.0f, %.0f fuehrt durch einen Tuempel", double(p.x), double(p.y)); if (v.c.g > .15f) continue; /* der Rand steckt im Ufer */ const float d = landHeight(v.p.x, v.p.y) - v.p.z; if (d > .1f) { CHECK(false, "Spiegel bei %.0f, %.0f liegt %.1f m unter dem Boden", double(v.p.x), double(v.p.y), double(d)); break; } } printf("  %d Ecken in Tuempeln\n", n); CHECK(n > 600, "zu wenige Tuempel");
}
