// Angeln und Kochen: auswerfen, anhauen, drillen, Korb, Speise, Spielstand, zu zweit
#include "spiel.h"
#include "lan.h"
#include "Aether/Angeln.h"
#include "Aether/Chute.h"
#include "Aether/Market.h"
#include "Aether/Rpg.h"
#include "Aether/Toss.h"
#include <cstdio>

namespace {
Angeln& an(Game& g) { return g.mod.angeln; }
void amWeiher(Game& g, int stufe = 5, int pl = 0) { g.f.set("nacht.hinweis", 1); g.peaceful = true; g.hour = 12; g.hoursPerSec = 0; if (stufe) g.mod.rpg.grant(g, pl, stufe); const V3 p = throwStand(); tp(g, p, yawOf(kPond - p), pl); Player& P = g.players[size_t(pl)]; P.aim = norm(kPond - p); P.fight = {}; run(g, .5f); }
// Ein Spieler, der auf die Zeichen achtet: haut beim Biss an, haelt in der Ruhe, gibt bei Flucht nach. art 1: haelt immer, 2: haelt nie
Angelzug spiel(Game& g, int pl, int art, float& zeit, int fisch = -1) {
	zeit = 0; if (!g.use(pl, "angeln.wurf")) return Angelzug::Keine; if (fisch >= 0) { Leine& L = an(g).leinen[size_t(pl)]; L.art = fisch; L.cm = mix(fische()[size_t(fisch)].cm0, fische()[size_t(fisch)].cm1, .4f); } const float dt = 1 / 60.f; float sah = 0;
	for (; zeit < 150; zeit += dt) { const Leine* L = an(g).leine(pl); if (!L) return Angelzug::Keine; if (L->z == Angelzug::Fang || L->z == Angelzug::Weg) return L->z; Player& P = g.players[size_t(pl)]; sah = L->z == Angelzug::Biss ? sah + dt : 0; if (L->z == Angelzug::Biss && sah > .3f) g.use(pl, "angeln.zug"); if (L->z == Angelzug::Drill) { const bool will = art == 1 || (art == 0 && !L->flieht() && !(L->warnt() && L->ruhe < .3f)); if (will && !P.holdUse) g.use(pl, "angeln.zug"); if (!will) P.holdUse = false; } g.tick(dt); g.events.clear(); } return Angelzug::Count;
}
}

TEST(angeln_weiher, "Angeln: am Weiher auswerfen, anhauen, drillen und den Fisch in den Korb legen") {
	Game& g = fresh(); amWeiher(g); const Wurfstelle s = an(g).suche(g, 0); CHECK(s.da && s.wo == Gewaesser::Weiher && std::fabs(s.ziel.z - kPond.z) < .01f, "keine Wurfstelle am Steg"); std::vector<Interact> b; g.interacts(0, b); int n = 0; for (const Interact& i : b) n += i.id == "angeln.wurf"; CHECK(n == 1, "Auswerfen wird %d mal angeboten", n);
	for (size_t f = 0; f < fische().size(); ++f) { int fang = 0; float sum = 0, lang = 0; const int N = 12; for (int k = 0; k < N; ++k) { amWeiher(g); float t; const Angelzug z = spiel(g, 0, 0, t, int(f)); fang += z == Angelzug::Fang; sum += t; lang = std::max(lang, t); run(g, 5); } std::printf("  %s: %d von %d gefangen, im Schnitt %.0f s, laengstens %.0f s\n", fische()[f].name, fang, N, double(sum) / N, double(lang)); CHECK(fang >= N - 1, "%s: mit gutem Spiel nur %d von %d gefangen", fische()[f].name, fang, N); CHECK(lang < 75, "%s: %.0f s sind zu lang", fische()[f].name, double(lang)); }
	const Angler* a = an(g).buch(g, 0); CHECK(a && a->buch.size() == 3 && an(g).fischZahl(g, 0) >= 33); if (a) for (const auto& [id, q] : a->buch) CHECK(q.rekord > 0 && q.funken > 0 && q.korb == q.gefangen, "%s", id.c_str());
}
TEST(angeln_fehler, "Angeln: wer immer haelt, dem reisst die Schnur, wer nie haelt, verliert ihn, zu frueh und zu spaet beisst nichts") {
	Game& g = fresh(); amWeiher(g); int fang[2] = {}; for (int art : {1, 2}) for (int k = 0; k < 8; ++k) { amWeiher(g); float t; fang[art - 1] += spiel(g, 0, art, t, 1 + k % 2) == Angelzug::Fang; run(g, 3); } CHECK(fang[0] == 0 && fang[1] == 0, "immer halten faengt %d, nie halten %d von 8", fang[0], fang[1]);
	amWeiher(g); CHECK(g.use(0, "angeln.wurf")); run(g, 2); const float vorher = an(g).leinen[0].dauer; an(g).leinen[0].t = std::min(an(g).leinen[0].t, vorher - 1.f); g.use(0, "angeln.zug"); CHECK(an(g).leine(0) && an(g).leine(0)->z == Angelzug::Warten, "zu frueh angehauen, und er haengt"); float t = 0; while (an(g).leine(0) && an(g).leine(0)->z != Angelzug::Biss && t < 20) { run(g, .1f); t += .1f; } run(g, 1.4f); CHECK(!an(g).leine(0) || an(g).leine(0)->z == Angelzug::Weg, "zu spaet, und er haengt noch"); run(g, 2); CHECK(!an(g).leine(0));
	amWeiher(g); CHECK(g.use(0, "angeln.wurf")); run(g, 2); g.players[0].m.teleport(g.players[0].m.p + V3{0, 3, 0}, 0); run(g, 1.5f); CHECK(!an(g).leine(0), "die Schnur bleibt draussen, wenn man geht"); tp(g, kSquare); CHECK(!an(g).suche(g, 0).da, "Auswerfen auf dem Dorfplatz");
}
TEST(angeln_kochen, "Kochen: ein Fisch am Feuer wird zur Speise, sie ersetzt das Essen aus dem Rasthaus, ohne Fisch oder Feuer geht nichts") {
	Game& g = fresh(); amWeiher(g); const int s = speiseNo("steckfisch"); CHECK(s >= 0 && an(g).kochWhy(g, 0, s)); Fischbuch& b = an(g).eintrag(g, 0).buch["weiherploetz"]; b.korb = b.gefangen = 2; b.funken = 20; b.rekord = 20; CHECK(an(g).kochWhy(g, 0, s) && !an(g).koche(g, 0, s), "Kochen ohne Feuer"); tp(g, kLure + V3{1.6f, 0, 0}); run(g, .3f); CHECK(!an(g).kochWhy(g, 0, s), "%s", an(g).kochWhy(g, 0, s) ? an(g).kochWhy(g, 0, s) : "");
	g.mod.handel.tonic({g.players[0].id, "Suppe", 0, Boon::Might, .08f, 600}); Order o; o.k = Ord::Mod; o.s = "angeln.koche.steckfisch"; CHECK(g.order(0, o)); CHECK(an(g).fischZahl(g, 0) == 1 && std::fabs(an(g).eintrag(g, 0).buch["weiherploetz"].funken - 10) < .01); CHECK(!g.order(0, o), "zweimal zugleich gekocht"); run(g, kKochZeit + .3f); CHECK(g.mod.handel.boon(g, 0, Boon::Life) > .09f && g.mod.handel.boon(g, 0, Boon::Might) == 0, "Speise wirkt nicht oder beide wirken"); run(g, 481, .25f); CHECK(g.mod.handel.boon(g, 0, Boon::Life) == 0, "die Speise hoert nie auf");
	for (const Speise& q : speisen()) CHECK(q.dauer <= kMealTime && q.k > 0 && q.k <= .15f && !q.aus.empty(), "%s", q.id);
}
TEST(angeln_stand, "Angeln: Korb, Rekorde und Rezepte ueberstehen Speichern und Laden, Unsinn wird abgelehnt") {
	Game& g = fresh(); amWeiher(g); Angler& a = an(g).eintrag(g, 0); a.buch["weiherploetz"] = {3, 7, 31.5f, 44}; a.buch["zukunftsfisch"] = {1, 1, 9, 2}; a.kraut["minze"] = 4; a.rezepte.insert("suppe"); const std::string s = g.save(); std::string e; Game& h = fresh(); CHECK(h.load(s, &e), "%s", e.c_str()); const Angler* b = an(h).buch(h, 0); CHECK(b && b->buch.size() == 2 && b->kraut.size() == 1 && b->rezepte.size() == 1); if (b) { const Fischbuch q = b->buch.at("weiherploetz"); CHECK(q.korb == 3 && q.gefangen == 7 && std::fabs(q.rekord - 31.5f) < .01f && std::fabs(q.funken - 44) < .01); } CHECK(h.save() == s, "zweites Speichern weicht ab");
	Angeln leer; ModLines l; leer.save(l, true); CHECK(l.empty(), "leeres Modul schreibt"); for (const char* z : {"f", "f a b", "f a b 1 0 3 1", "f a b 1 1 x 1", "k a b -1", "r a"}) { Angeln q; CHECK(!q.read({z}, 1), "«%s» angenommen", z); }
}
