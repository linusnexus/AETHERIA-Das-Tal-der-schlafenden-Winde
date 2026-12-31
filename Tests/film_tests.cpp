// Filmszenen: jede Szene der Geschichte ergibt einen Film, man sieht, wer spricht, und danach geht es weiter wie nach dem Gespraech
#include "desk.h"
#include "spiel.h"
#include "Aether/Fernwelt.h"
#include "Aether/Film.h"
#include "Aether/Region.h"
#include "Aether/Saga.h"
#include "Aether/Show.h"

namespace {
void erledigt(Facts& f, const SagaStep& s) { const std::string d = s.done; if (d.rfind("szene.", 0) == 0) sagaClose(f, *sagaScene(d.substr(6)), 0); else f.set(d == "boss.nyxar.siege" ? "nyxar.besiegt" : d == "boss.aurelion.siege" ? "aurelion.befreit" : d, 1); }
void erste(Facts& f) { // die erste Haelfte ist erzaehlt
	for (const char* k : {"drachen.geloest", "drachen.repariert", "drachen", "drachen.gestiegen", "glocke.1", "glocke.2", "glocke.3", "himmelsband", "glocke.4", "glocke.5", "yuna.getroffen", "himmel.offen", "himmel.betreten", "umbrael.offen", "umbrael.betreten"}) f.set(k, 1); f.set("faden.ende", 1);
	for (const char* w : {"mahlgast", "glimmrachen", "thalassa", "halmar", "hortulan", "strohkoenig", "unk", "hecke", "ysra"}) f.set(std::string("boss.") + w + ".siege", 1); f.set("nyxar.besiegt", 1); f.set("aurelion.befreit", 1); for (int r = 0; r < int(kLands); ++r) f.set(std::string("tor.") + regions()[size_t(r)].id, 1);
}
const SagaScene* bis(Game& g, const char* id) { // alles davor ist erledigt, die Figur steht in der Szene
	erste(g.f); for (const SagaStep& s : sagaSteps()) { if (std::string(s.done) == std::string("szene.") + id) break; erledigt(g.f, s); } const SagaScene* s = sagaNow(g.f); if (!s) return nullptr; tp(g, sagaSpot(g, *sagaPlace(s->place))); run(g, 3); return s;
}
}

TEST(film_alle, "Film: jede Szene im Tal und in den drei neuen Welten wird ein Film, die Kamera steckt nie in der Wand und zeigt das Gesicht, von dem die Rede ist") {
	Game& g = fresh(); erste(g.f); int filme = 0, bilder = 0, zu = 0, verstellt = 0; float laenge = 0; for (const SagaStep& st : sagaSteps()) {
		const std::string d = st.done; const SagaPlace& p = *sagaPlace(st.place); const Fern ort = *p.portal ? fernAt(p.there) : Fern::Kein; if (d.rfind("szene.", 0) != 0 || (*p.portal && ort != Fern::Gerippe && ort != Fern::Archiv && ort != Fern::Mond)) { erledigt(g.f, st); continue; } const SagaScene* s = sagaScene(d.substr(6)); if (*p.portal) { tp(g, fernwelt(ort)->an + V3{0, 0, .2f}); run(g, 1); } tp(g, sagaSpot(g, p)); run(g, 3);
		for (int k = -1; k < int(s->answers.size()); ++k) { const std::string id = "szene." + d.substr(6) + (k < 0 ? "" : ":" + std::to_string(k)); const FilmDef f = filmOf(g, id); if (k >= 0 && !f.gibt()) continue; CHECK(f.gibt(), "%s", id.c_str()); if (!f.gibt()) continue; ++filme; const float l = filmDauer(f); laenge += l; CHECK(l > 2 && l < 240, "%s dauert %.0f s", id.c_str(), double(l)); size_t worte = 0; for (const FilmShot& q : f.shots) worte += q.worte.size(); size_t soll = 0; if (k < 0) for (const SagaLine& q : s->lines) soll += sagaHolds(g.f, q.when); CHECK(k >= 0 || worte >= soll, "%s: %zu von %zu Zeilen", id.c_str(), worte, soll);
			for (const FilmRolle& r : f.rollen) if (r.who == "held") { tp(g, r.p, r.yaw); CHECK(std::fabs(r.p.z - f.mitte.z) < 1.3f, "%s: die eigene Figur steht %.1f m hoeher", id.c_str(), double(r.p.z - f.mitte.z)); for (const FilmRolle& o : f.rollen) if (&o != &r) CHECK(distXY(o.p, r.p) > .6f, "%s: Figur steht in %s", id.c_str(), o.who.c_str()); }
			for (size_t i = 0; i < f.shots.size(); ++i) { const FilmShot& q = f.shots[i]; ++bilder; const float seite = filmSeite(g, f, int(i), 0); for (float u : {.02f, .5f, .98f}) { const CamState c = filmBlick(g, f, int(i), filmShotDauer(q) * u, 0, seite, true); const V3 z = q.ziel + q.zug * u; const V3 kopf = q.art == Shot::Weit && dist(q.ziel, f.mitte) > 1.6f ? c.p + (z - c.p) * std::min(1.f, 4.f / std::max(.1f, dist(z, c.p))) : q.a.empty() ? f.mitte + V3{0, 0, 1.4f} : filmKopf(g, q.a, 0); const V3 v = kopf - c.p; const float w = len(v); const RayHit h = g.world.col.ray(c.p, v * (1 / w), w - .12f, true); if (h.hit) { ++zu; printf("  %s Bild %zu Art %d: Wand vor %s\n", id.c_str(), i, int(q.art), q.a.c_str()); break; } if (w < .55f) { ++verstellt; printf("  %s Bild %zu Art %d: %.2f m vor %s\n", id.c_str(), i, int(q.art), double(w), q.a.c_str()); break; }
				if (!q.a.empty()) { const V3 b = rot(c.q.inv(), v * (1 / w)); CHECK(b.x > std::cos(c.fov * kPi / 360), "%s Bild %zu Art %d: %s ist nicht im Bild", id.c_str(), i, int(q.art), q.a.c_str()); }
				if (q.art == Shot::Nah || q.art == Shot::Schulter || q.art == Shot::Paar) CHECK(c.tief > .5f && std::fabs(c.scharf - w) < .45f * w + .1f, "%s Bild %zu Art %d: scharf bei %.2f, Gesicht bei %.2f", id.c_str(), i, int(q.art), double(c.scharf), double(w)); else CHECK(c.tief == 0); } } }
		erledigt(g.f, st); }
	printf("  %d Filme, %d Einstellungen, im Mittel %.0f s; %d verdeckt, %d zu nah\n", filme, bilder, double(laenge / float(std::max(1, filme))), zu, verstellt); CHECK(filme >= 15 && zu == 0 && verstellt == 0);
}

TEST(film_ablauf, "Film: abspielen, Antwort geben, danach stehen dieselben Fakten wie nach dem Gespräch, und die Leute gehen wieder") {
	std::string wie[2]; std::string szene; for (const SagaStep& st : sagaSteps()) if (std::string(st.done).rfind("szene.", 0) == 0 && !*sagaPlace(st.place)->portal && *sagaScene(std::string(st.done).substr(6))->ask) { szene = std::string(st.done).substr(6); break; } CHECK(!szene.empty());
	for (int film = 0; film < 2; ++film) { Game& g = fresh(); const SagaScene* s = bis(g, szene.c_str()); CHECK(s); if (!s) return; g.mod.film.will = film; const int no = int(s - sagaScenes().data()); g.events.clear(); CHECK(g.use(0, "saga.szene")); if (film) { CHECK(g.mod.film.an && g.mod.saga.heard < 0); int rede = 0; for (const GameEvent& e : g.events) rede += e.kind == EvKind::Dialog; CHECK(rede == 0, "%d Zeilen als Gespraech", rede); const float l = filmDauer(g.mod.film.def); run(g, 1); CHECK(g.mod.film.steht && g.mod.film.shot == 0); CHECK(!g.use(0, "saga.szene"), "zweimal gestartet"); run(g, l + .5f); CHECK(!g.mod.film.an); }
		CHECK(g.mod.saga.heard == no); bool frage = false; for (const GameEvent& e : g.events) frage |= e.kind == EvKind::Pattern && e.a == "saga." + szene; CHECK(frage); CHECK(g.mod.saga.order(g, 0, "antwort", no * 4 + 1, {}, 0)); if (film && g.mod.film.an) { CHECK(g.f.has("szene." + szene)); run(g, .2f); CHECK(g.mod.film.order(g, 0, "ende", 0, {}, 0)); run(g, 1); CHECK(!g.mod.film.an); }
		CHECK(g.f.has("szene." + szene) && g.f.get(std::string("wahl.") + s->ask) == 2); run(g, .6f); for (const auto& [k, v] : g.f.v) if (k.rfind("szene.", 0) == 0 || k.rfind("wahl.", 0) == 0 || k.rfind("film.", 0) == 0) wie[film] += k + "=" + std::to_string(v) + " "; tp(g, {0, 0, g.world.terrain.height(0, 0)}); run(g, 2); for (const SagaCast& c : s->cast) CHECK(!g.mod.film.spielt(c.who), "%s", c.who); }
	CHECK(wie[0] == wie[1], "%s\ngegen\n%s", wie[0].c_str(), wie[1].c_str());
}

TEST(film_tasten, "Film: am Rechner sind Anzeige und Tasten aus, Tippen bringt den nächsten Satz, Halten überspringt, danach ist der Blick zurück") {
	Desk d; d.play({0, 0, 40}); Game& g = d.g(); erste(g.f); for (const SagaStep& s : sagaSteps()) { if (std::string(s.done).rfind("szene.", 0) == 0) break; erledigt(g.f, s); } const SagaScene* s = sagaNow(g.f); CHECK(s); if (!s) return; const V3 at = sagaSpot(g, *sagaPlace(s->place)); d.to(at, 0); d.step(200); CHECK(d.S->o.filme); CHECK(g.use(0, "saga.szene") && g.mod.film.an); d.step(60);
	CHECK(g.zuschaut() && g.mod.film.sicht && !d.S->s.cam.hideLocal); const V3 auge = d.S->s.cam.out.p; const CamState c = filmBlick(g, g.mod.film.def, g.mod.film.shot, g.mod.film.shotT(), 0, g.mod.film.seite, false); CHECK(dist(auge, c.p) < .1f, "%.2f", double(dist(auge, c.p))); CHECK(!d.text("Auftrag")); const V3 steht = d.m().p; d.hold("W"); d.step(20); CHECK(dist(d.m().p, steht) < .15f, "laeuft im Film"); d.let("W");
	for (int k = 0; k < 400 && !g.mod.film.wort(); ++k) d.step(); const FilmWort* w = g.mod.film.wort(); CHECK(w); if (!w) return; d.step(12); CHECK(d.text(w->text.substr(0, w->text.find(' '))), "Untertitel fehlt"); const std::string alt = w->text; const float t = g.mod.film.t; d.tap("SpaceBar"); d.step(3); CHECK(g.mod.film.t > t + .3f, "Tippen tut nichts"); for (int k = 0; k < 90 && !g.mod.film.wort(); ++k) d.step(); CHECK(!g.mod.film.wort() || g.mod.film.wort()->text != alt);
	d.hold("E"); d.step(70); d.let("E"); d.step(50); CHECK(!g.mod.film.an && !g.zuschaut(), "laesst sich nicht ueberspringen"); d.step(30); CHECK(dist(d.S->s.cam.out.p, d.m().p) < 7, "%.1f m", double(dist(d.S->s.cam.out.p, d.m().p))); if (*s->ask) { d.step(30); CHECK(d.hud().page == Page::Talk, "keine Frage"); }
}
