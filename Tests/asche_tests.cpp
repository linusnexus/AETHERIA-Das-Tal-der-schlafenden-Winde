// Aschelande: die gluehenden Spalten im Boden. Wo sie sind, was sie tun, wo sie nie sein duerfen.
#include "spiel.h"
#include "Aether/Flora.h"
#include "Aether/Outland.h"
#include "Aether/Region.h"

static bool hot(V3& at) { // die naechste breite Spalte beim Glutufer
	for (float r = 20; r < 260; r += 3) for (int i = 0; i < 90; ++i) { const V3 d = yawDir(kTau * float(i) / 90); const float x = 742 + d.x * r, y = 58 + d.y * r; if (glutAt(x, y) > .95f) { at = {x, y, landHeight(x, y) + .02f}; return true; } } return false;
}
TEST(asche_frei, "Aschelande: Wege, Doerfer, Rastlichter, Lager und Kampfplaetze sind frei von Glut") {
	int bad = 0, n = 0; for (const LandWay& w : landWays()) for (size_t i = 0; i + 1 < w.pts.size(); ++i) for (int k = 0; k < 6; ++k) { const V2 p = mix(w.pts[i], w.pts[i + 1], float(k) / 6); for (float s : {-1.f, 0.f, 1.f}) { const V2 d = w.pts[i + 1] - w.pts[i]; const float l = std::max(1e-3f, len(d)); ++n; bad += glutAt(p.x - d.y / l * s * (w.w + 1), p.y + d.x / l * s * (w.w + 1)) > 0; } }
	CHECK(n > 5000 && bad == 0, "%d von %d Wegpunkten gluehen", bad, n);
	for (const LandSite& s : landSites()) for (float r = 0; r <= s.r + 2; r += 1.5f) for (int i = 0; i < 40; ++i) { const V3 d = yawDir(kTau * float(i) / 40); if (glutAt(s.p.x + d.x * r, s.p.y + d.y * r) > 0) { CHECK(false, "%s: Glut %.0f m neben der Mitte", s.id, double(r)); r = 1e9f; break; } }
	int glut = 0, all = 0, fremd = 0; for (float x = -1150; x < 1150; x += 7) for (float y = -1150; y < 1150; y += 7) if (const float g = glutAt(x, y); landAt(x, y) == Land::Asche) { ++all; glut += g > .5f; } else fremd += g > 0; const float a = float(glut) / float(std::max(1, all)); printf("  %.2f %% der Aschelande gluehen\n", double(a * 100)); CHECK(a > .003f && a < .06f, "Anteil der Glut %.4f", double(a)); CHECK(fremd == 0, "Glut ausserhalb der Aschelande");
}
TEST(asche_glut, "Aschelande: wer in der Glut steht, verliert Licht und wird hinausgeworfen, daneben geschieht nichts") {
	Game& g = fresh(); g.peaceful = true; for (const char* k : {"skerrin", "firnvater"}) g.f.set(std::string("hueter.") + k + ".besiegt", 1); V3 at; CHECK(hot(at), "keine heisse Spalte beim Glutufer"); Player& P = g.players[0]; g.hoursPerSec = 0; g.hour = 12;
	tp(g, at); P.fight.safe = 0; const float l = P.fight.light; int hits = 0; bool raus = false; for (int i = 0; i < 150; ++i) { g.events.clear(); g.tick(1 / 60.f); for (const GameEvent& e : g.events) hits += e.kind == EvKind::Effect && e.a == "glut.brennt"; raus = raus || glutAt(P.m.p.x, P.m.p.y) < .05f; } CHECK(hits >= 1 && hits <= 3, "%d Treffer in 2.5 s", hits); CHECK(P.fight.light < l - .3f, "Licht %.2f von %.2f", double(P.fight.light), double(l)); CHECK(raus, "bleibt in der Glut stecken");
	tp(g, at); P.fight.safe = 0; P.fight.light = .4f; P.fight.calm = 0; run(g, .5f); CHECK(P.fight.down > 0, "ohne Licht steht man noch");
	const LandSite* r = landSite("asche.rast1"); Game& h = fresh(); h.peaceful = true; Player& Q = h.players[0]; tp(h, {r->p.x + 3, r->p.y, landHeight(r->p.x + 3, r->p.y) + .02f}); Q.fight.safe = 0; const float m = Q.fight.light; run(h, 2); CHECK(Q.fight.light >= m, "am Rastlicht verliert man Licht");
}
TEST(asche_steigung, "Aschelande: rau, aber zu Fuss zu durchqueren") {
	int steil = 0, n = 0; double hub = 0; for (float x = 560; x < 940; x += 5) for (float y = -150; y < 260; y += 5) { if (landAt(x, y) != Land::Asche || distXY(V3{x, y, 0}, V3{978, 68, 0}) < 210) continue; const float a = landHeight(x, y), b = landHeight(x + 2.5f, y), c = landHeight(x, y + 2.5f), s = std::sqrt(sqr(b - a) + sqr(c - a)) / 2.5f; ++n; hub += s; steil += s > 1.2f; } printf("  mittlere Steigung %.2f, %.1f %% steiler als 50 Grad\n", hub / n, 100. * steil / n); CHECK(hub / n > .18, "zu glatt"); CHECK(steil < n / 12, "zu steil: %d von %d", steil, n);
}
// Gleiche Formel wie bewuchs in Web/bild/pflanzen/programme.js: 0 kein Moos, 1 Moos wie immer
static float bewuchs(Col c) { const float hell = .25f * c.r + .60f * c.g + .15f * c.b, hoch = std::max(c.r, std::max(c.g, c.b)), satt = (hoch - std::min(c.r, std::min(c.g, c.b))) / std::max(hoch, .001f); return std::max(smooth(.19f, .24f, satt), smooth(.045f, .060f, hell)); }
TEST(asche_rinde, "Aschelande: am Fuss verkohlter Staemme waechst kein Moos, an den Baeumen aller anderen Gebiete schon") {
	int asche = 0, andere = 0; for (size_t k = 0; k < plantKinds().size(); ++k) { const PlantKind& K = plantKinds()[k]; if (K.layer != PlantLayer::Tree || K.h < 2) continue; double sum = 0; int n = 0; for (int v = 0; v < K.variants; ++v) { Geo G; growPlant(int(k), v, 0, G); for (const Vertex& q : G[Mat::Bark].v) if (q.p.z > 0 && q.p.z < 1.6f) { sum += bewuchs(q.c); ++n; } } if (n < 20) continue; const double b = sum / n;
		if (K.land == Land::Asche) { ++asche; CHECK(b < .06, "%s: Moos %.2f", K.id, b); } else { ++andere; CHECK(b > .90, "%s: Moos nur noch %.2f", K.id, b); } }
	CHECK(asche >= 3 && andere >= 20, "%d und %d Arten geprueft", asche, andere);
}
