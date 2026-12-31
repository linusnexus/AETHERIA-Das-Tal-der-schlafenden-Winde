// Elfen, Orks und Zwerge: auf den ersten Blick anders, in jeder Tracht heil, alte Texte laden weiter, und keine Gabe macht ein Volk zum besten
#include "Aether/Armor.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/HeroStage.h"
#include "Aether/Heroes.h"
#include "Aether/Layout.h"
#include "Aether/Options.h"
#include "Aether/Show.h"
#include "spiel.h"
#include "test.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
using namespace aether; using namespace aether::layout;
extern World& theWorld(); extern bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run);
namespace {
bool ready() { if (!bodyReady()) { std::ifstream f(std::string(kRootDir) + "/Source/AetheriaCore/Data/koerper.bin", std::ios::binary); std::stringstream s; s << f.rdbuf(); const std::string b = s.str(); loadBody(reinterpret_cast<const uint8_t*>(b.data()), b.size()); } return bodyReady(); }
constexpr Volk kNeu[] = {Volk::Elfen, Volk::Orks, Volk::Zwerge};
float quer(const BodyFit& f, BodyBone b) { return dist(f.bone(onSide(b, 0)).p, f.bone(onSide(b, 1)).p); }
float ohr(const BodyFit& f) { const BodySkin& S = bodySkin(); float far = 0; for (size_t k = 0; k < f.p.size(); ++k) if (S.zone[k] == Zone::Kopf && f.p[k].y < f.ear[0].y + .004f) far = std::max(far, dist(f.p[k], f.ear[0])); return far; }
float hand(const BodyFit& f) { return dist(f.bone(BodyBone::HandL).p, f.end[size_t(BodyBone::MiddleL3)]); }
}

TEST(volk_gestalt, "Völker: Elfen hoch und langohrig, Orks breit mit schwerem Kiefer, Zwerge klein, stämmig und mit grossen Händen, Frau wie Mann") {
	CHECK(ready()); for (float sex : {-1.f, 0.f, 1.f}) { std::shared_ptr<const BodyFit> f[size_t(Volk::Count)]; for (int v = 0; v < int(Volk::Count); ++v) f[v] = bodyFit(volkLook(v, sex)); const BodyFit &t = *f[0], &e = *f[size_t(Volk::Elfen)], &o = *f[size_t(Volk::Orks)], &z = *f[size_t(Volk::Zwerge)];
		CHECK(e.height > t.height + .05f && z.height < t.height - .20f && z.height > 1.28f, "Elfen %.2f, Talleute %.2f, Zwerge %.2f", double(e.height), double(t.height), double(z.height)); CHECK(ohr(e) > ohr(*f[1]) * 1.12f && ohr(e) > ohr(t) * 1.6f, "Ohren Elfen %.3f, Himmelsgeborene %.3f, Talleute %.3f", double(ohr(e)), double(ohr(*f[1])), double(ohr(t)));
		const auto breit = [&](const BodyFit& b) { return quer(b, BodyBone::UpperArmL) / b.height; }; for (int v = 0; v < int(Volk::Count); ++v) { if (v != int(Volk::Orks) && v != int(Volk::Zwerge)) CHECK(breit(o) > breit(*f[v]) * 1.06f && breit(z) > breit(*f[v]) * 1.06f, "Volk %d so breit wie Ork oder Zwerg", v); if (v != int(Volk::Elfen)) CHECK(breit(e) < breit(*f[v]), "Volk %d schmaler als Elfen", v); }
		CHECK(hand(z) / z.height > hand(t) / t.height * 1.05f && hand(o) > hand(t) * 1.05f, "Hände Zwerg %.3f, Ork %.3f, Tal %.3f", double(hand(z)), double(hand(o)), double(hand(t)));
		CHECK(o.chin.x - o.eye[0].x > t.chin.x - t.eye[0].x + .006f, "der Kiefer der Orks steht nicht vor"); }
	for (int v = 0; v < int(Volk::Count); ++v) for (float sex : {-1.f, 1.f}) { const auto m = bodyMesh(volkLook(v, sex)); size_t n = 0; for (const SkinPart& p : m->lod[0].parts) if (p.look == int(SkinLook::Hauer)) n += p.count; CHECK((n > 0) == (v == int(Volk::Orks)), "Volk %d: %zu Hauerecken", v, n); }
}
TEST(volk_mass, "Völker: die Grösse im Kern stimmt mit dem Körper überein, für jeden Regler und jedes Geschlecht") {
	CHECK(ready()); for (int v = 0; v < int(Volk::Count); ++v) for (float sex : {-1.f, 0.f, 1.f}) for (float g : {-1.f, -.5f, 0.f, .5f, 1.f}) { HeroLook l; l.body = volkLook(v, sex); l.body[Shape8::Groesse] = g; clampHero(l); const float h = bodyFit(l.body)->height; CHECK(std::fabs(h - heroTall(l.body)) < .035f, "Volk %d Geschlecht %.0f Regler %.1f: %.3f gerechnet, %.3f gebaut", v, double(sex), double(g), double(heroTall(l.body)), double(h)); CHECK(h < kHeroTall + .035f && h > 1.20f, "%.2f", double(h)); }
}
TEST(volk_text, "Völker: Aussehen geht verlustlos durch Fakten und Netz, Texte der alten vier bleiben Zeichen für Zeichen lesbar") {
	std::set<std::string> alle; for (uint32_t s = 1; s <= 210; ++s) { const HeroLook l = heroDice(s, int(s % uint32_t(Volk::Count))); const std::string t = packHero(l); CHECK(t.size() <= 190 && alle.insert(t).second, "%zu Zeichen", t.size()); HeroLook m; CHECK(readHero(t, m) && m.key() == l.key(), "Saat %u", s); Facts f; heroKeep(f, "x", l, {}); CHECK(heroOf(f, "x").key() == l.key()); }
	for (uint8_t h = 0; h <= kHeroes; ++h) for (int a = 0; a < int(Arm::Count); ++a) { HeroStart s; CHECK(readStart(packStart({h, Arm(a), {4, 3, 3, 2}}), s) && s.held == h && s.arm == Arm(a), "Held %d Waffe %d", h, a); }
	BodyLook k = volkLook(int(Volk::Orks), 1); k.tuck = true; const BodyLook o = volkLook(int(Volk::Orks), 1); HeroLook a, b; a.body = k; b.body = o; CHECK(packHero(a) == packHero(b), "angelegte Ohren gehören nicht in den Text");
}
TEST(volk_tracht, "Völker: jede Vorlage und je zwanzig gewürfelte Figuren tragen heile Kleider in den Grenzen, Haar und Bart sind da") {
	CHECK(ready()); std::map<int, std::set<std::string>> kleid, haar, bart; auto pruefe = [&](const HeroLook& l, const std::string& wer) { const auto f = bodyFit(l.body); const auto w = l.dressed(); const auto m = outfitMesh(w, f); CHECK(m && !m->fault(), "%s: %s", wer.c_str(), m ? m->fault() : "kein Kleid"); if (!m) return; const auto b = bodyMesh(l.body, m->hides);
		CHECK(b->triangles(0) + m->triangles(0) <= 28000 && b->triangles(1) + m->triangles(1) <= 13500 && b->triangles(2) + m->triangles(2) <= 4000, "%s: %zu / %zu / %zu Dreiecke", wer.c_str(), b->triangles(0) + m->triangles(0), b->triangles(1) + m->triangles(1), b->triangles(2) + m->triangles(2)); const auto h = hairMesh(std::max(0, hairIndex(hairDefs(), l.hair)), std::max(0, hairIndex(beardDefs(), l.beard)), std::max(0, hairIndex(browDefs(), l.brow)), *f, uint32_t(l.body.key())); CHECK(!h || !h->fault(), "%s Haar: %s", wer.c_str(), h ? h->fault() : ""); };
	for (const HeroDef& d : heroDefs()) { HeroLook l = d.look; clampHero(l); pruefe(l, d.name); }
	for (Volk v : kNeu) for (uint32_t s = 1; s <= 20; ++s) { const HeroLook l = heroDice(s * 31, int(v)); pruefe(l, std::string(volkDef(int(v)).id) + " " + std::to_string(s)); std::string alles; for (const HeroWear& w : l.wear) alles += w.id + " "; kleid[int(v)].insert(alles); haar[int(v)].insert(l.hair); bart[int(v)].insert(l.beard); }
	for (Volk v : kNeu) CHECK(kleid[int(v)].size() >= 3 && haar[int(v)].size() >= 5, "Volk %d: %zu Trachten, %zu Frisuren", int(v), kleid[int(v)].size(), haar[int(v)].size()); CHECK(bart[int(Volk::Zwerge)].size() >= 4);
}
TEST(volk_kleiner, "Völker: Leiter, Sitz, Gleiter und Kletterwand nehmen den kleinsten wie den grössten Helden") { // Der Leib der Regeln ist fuer alle gleich, die Figur muss ihm folgen
	CHECK(ready()); float lo = 9, hi = 0; auto mass = [&](int v, float g) { HeroLook l; l.body = volkLook(v, g < 0 ? -1.f : 1.f); l.body[Shape8::Groesse] = g; clampHero(l); return heroScale(*bodyFit(l.body)); }; for (int v = 0; v < 4; ++v) { lo = std::min(lo, mass(v, -1)); hi = std::max(hi, mass(v, 1)); } for (float g : {-1.f, 1.f}) for (Volk v : kNeu) { HeroLook l; l.body = volkLook(int(v), g < 0 ? -1.f : 1.f); l.body[Shape8::Groesse] = g; clampHero(l); const auto f = bodyFit(l.body); const float s = heroScale(*f); CHECK(s > lo * .84f && s < hi * 1.02f, "Volk %d Massstab %.2f, bisher %.2f bis %.2f", int(v), double(s), double(lo), double(hi)); }
}

// ------------------------------------------------------------------ Gaben
namespace {
int wer(Game& g, int volk) { HeroLook l; l.body = volkLook(volk, 1); const std::string id = "g." + std::to_string(volk); const int pl = g.addPlayer(id, "G"); heroKeep(g.f, id, l, {}); g.players[size_t(pl)].used = true; g.mod.rpg.grant(g, pl, 20); g.mod.tasche.grant(g, pl); return pl; }
struct Mass { double kampf = 0, wehr = 0, weg = 0, flug = 0, ruhe = 0, funken = 0, lehre = 0, erz = 0, haerten = 0, still = 0; };
Mass miss(int volk) {
	Mass m; Game g = protoGame(); g.peaceful = true; g.hour = 10; const int pl = wer(g, volk); Player& P = g.players[size_t(pl)]; g.f.set("wind.gleiter", 1); Bite b; b.level = 20; m.kampf = double(g.mod.rpg.deal(g, pl, 20)) / double(g.mod.rpg.take(g, pl, b)); m.wehr = 1 / double(gabe(g, pl).hold); m.still = 1 / double(gabe(g, pl).still);
	{ Mover o; MoveEnv e = g.env(pl); o.teleport({46, -13, g.world.terrain.height(46, -13) + .02f}, 0); MoveInput in; in.sprint = true; in.wish = {1, 0, 0}; for (int i = 0; i < 40; ++i) { if (i % 20 == 0) o.teleport({46, -13, g.world.terrain.height(46, -13) + .02f}, 0); o.tick(1 / 60.f, in, e); } m.weg = 1 / std::max(1e-6, 1. - double(o.stamina)); }
	{ Mover o; MoveEnv e = g.env(pl); e.wind = nullptr; e.updrafts = nullptr; o.teleport({46, -13, 400}, 0); MoveInput in; for (int i = 0; i < 90; ++i) { in.glide = i > 20 && i < 30; o.tick(1 / 60.f, in, e); } in.glide = false; const V3 a = o.p; for (int i = 0; i < 60 * 6; ++i) o.tick(1 / 60.f, in, e); m.flug = double(len(flat(o.p - a)) / std::max(.1f, a.z - o.p.z)); CHECK(o.mode == Move::Glide); }
	{ P.fight.light = .5f; P.fight.calm = 9; g.tickFight(.1f); m.ruhe = double(P.fight.light - .5f); }
	{ Stats& s = g.mod.rpg.grant(g, pl, 20); s.funken = s.xp = 0; g.mod.rpg.gain(g, pl, 100, 1000, {}); m.funken = s.funken; m.lehre = double(s.xp); }
	{ Pack& p = g.mod.tasche.grant(g, pl); const std::string stoff = matFor(20); p.mats.clear(); g.mod.tasche.dice = Rng(77); for (int i = 0; i < 4000; ++i) { Spoils s; s.level = 20; s.at = P.m.p; s.pl = pl; s.from = Source::Work; g.mod.tasche.spoils(g, s); if (int(p.all.size()) > 60) p.all.resize(10); g.mod.tasche.drops.clear(); } m.erz = double(p.mats[stoff]); Gear q; q.def = "arm.bow"; q.level = 40; m.haerten = 1 / forgeFor(g, pl, q).funken; }
	return m;
}
}
TEST(gabe_fair, "Gaben: im Kampf ist jedes Volk gleich stark, auf seinem Feld spürbar vorn, im Ganzen keines mehr als drei Prozent") {
	std::vector<Mass> M; for (int v = 0; v < int(Volk::Count); ++v) M.push_back(miss(v)); using F = double Mass::*; struct Feld { F f; double teil; const char* n; }; // teil: Anteil am Spiel, in dem das Feld etwas bewegt (Weg und Flug lang, Abwehr und Haerten kurz)
	const Feld felder[] = {{&Mass::kampf, .40, "Kampf"}, {&Mass::wehr, .06, "Abwehr"}, {&Mass::weg, .14, "Weg"}, {&Mass::flug, .08, "Flug"}, {&Mass::ruhe, .05, "Ruhe"}, {&Mass::funken, .10, "Funken"}, {&Mass::lehre, .10, "Lehre"}, {&Mass::erz, .03, "Rohstoffe"}, {&Mass::haerten, .02, "Härten"}, {&Mass::still, .02, "Stille"}};
	std::vector<double> ganz(M.size(), 0); std::set<int> vorn; for (const Feld& q : felder) { double lo = 1e9, hi = 0; int wer = 0; for (size_t v = 0; v < M.size(); ++v) { const double x = M[v].*q.f; if (x > hi) { hi = x; wer = int(v); } lo = std::min(lo, x); } CHECK(lo > 0, "%s misst nichts", q.n); printf("    %-10s bestes Volk %-16s +%.1f %%\n", q.n, volkDef(wer).id, (hi / lo - 1) * 100); if (q.f == &Mass::kampf) CHECK(hi / lo < 1.0001, "im Kampf muss es gleich sein: %.4f", hi / lo); else { CHECK(hi / lo > 1.04 && hi / lo < 1.45, "%s: %.3f", q.n, hi / lo); vorn.insert(wer); } for (size_t v = 0; v < M.size(); ++v) ganz[v] += q.teil * (M[v].*q.f) / lo; }
	CHECK(vorn.size() == M.size(), "nur %zu Völker sind irgendwo vorn", vorn.size()); const auto [a, z] = std::minmax_element(ganz.begin(), ganz.end()); printf("    im Ganzen zwischen %.3f und %.3f\n", *a, *z); CHECK(*z / *a < 1.03, "ein Volk ist im Ganzen %.1f %% vorn", (*z / *a - 1) * 100);
	for (int v = 0; v < int(Volk::Count); ++v) CHECK(*gabeDef(v).name && std::string(gabeDef(v).text).size() < 110, "%s", gabeDef(v).name); CHECK(!*gabeDef(-1).name && gabeDef(-1).ease == 1 && gabeDef(99).hold == 1);
}
TEST(gabe_alt, "Gaben: wer nie im Baukasten war, spielt genau wie früher, und niemand bekommt mehr Reichweite oder einen kleineren Leib") {
	Game g = protoGame(); const int pl = g.addPlayer("alt", "Alt"); CHECK(&gabe(g, pl) == &gabeDef(-1)); CHECK(g.env(pl).ease == g.env().ease && g.env(pl).sail == g.env().sail); std::vector<float> weit; for (int v = 0; v < int(Volk::Count); ++v) { const int q = wer(g, v); g.players[size_t(q)].m.teleport({46, -13, g.world.terrain.height(46, -13) + .02f}, 0); weit.push_back(len(g.players[size_t(q)].m.p)); } for (float x : weit) CHECK(x == weit[0]);
}

// ------------------------------------------------------------------ Bewohner und Haeuser
TEST(volk_heim, "Völker: je fünf Leute wohnen in einem eigenen Haus im Dorf, sehen aus wie ihr Volk, reden mit eigenen Worten und haben jeder ein Bett") {
	const struct { Volk v; const char *dorf, *haus; } H[] = {{Volk::Elfen, "heimholz", "stammhaus"}, {Volk::Orks, "siebenwimpel", "hauerhalle"}, {Volk::Zwerge, "winterruh", "steinhalle"}}; std::set<std::string> worte, namen; World& w = theWorld(); for (DynBox& b : w.col.boxes) b.on = false;
	for (const auto& q : H) { int h = -1; for (size_t i = 0; i < hamlets().size(); ++i) if (std::string(hamlets()[i].id) == q.dorf) h = int(i); CHECK(h >= 0, "%s fehlt", q.dorf); if (h < 0) continue; const HamletPlan& P = hamletPlan(size_t(h)); int leute = 0, frauen = 0; std::set<std::string> betten;
		for (size_t k = 0; k < folkDefs().size(); ++k) { const FolkDef& f = folkDefs()[k]; if (hamletOf(size_t(std::max(0, f.village))) != h || std::string(f.home) != q.haus) continue; ++leute; const HeroLook& l = folkHero(int(k) + kFolkStyle); CHECK(l.body.folk == uint8_t(q.v), "%s ist kein %s", f.name, volkDef(int(q.v)).name); frauen += l.body[Shape8::Geschlecht] < 0; CHECK(namen.insert(f.name).second, "%s doppelt", f.name);
			for (const auto* t : {&f.meet, &f.talk, &f.nights, &f.rains}) for (const auto& z : *t) CHECK(worte.insert(z).second, "%s sagt etwas, das schon jemand sagt: %s", f.name, std::string(z).c_str()); CHECK(f.steps.size() >= 8 && f.news.size() >= 2 && f.bonds.size() >= 2, "%s: zu wenig Leben", f.name); bool alt = false; for (const FolkBond& b : f.bonds) for (const FolkDef& g : folkDefs()) alt |= g.village == f.village && std::string(g.name) == b.who && std::string(g.home) != q.haus; CHECK(alt, "%s kennt niemanden im Dorf", f.name);
			std::set<std::string> draussen; for (const FolkStep& s : f.steps) { const HamletSpot* o = P.spot(s.spot); CHECK(o, "%s: Platz «%s» gibt es nicht", f.name, s.spot); if (o && o->act == Act::Sleep) betten.insert(s.spot); if (o && std::string(s.spot).rfind(q.haus, 0) != 0) draussen.insert(s.spot); } CHECK(!draussen.empty(), "%s kommt nie ins Dorf", f.name); }
		CHECK(leute == 5 && betten.size() == 5 && frauen >= 1 && frauen <= 4, "%s: %d Leute, %zu Betten, %d Frauen", q.haus, leute, betten.size(), frauen);
		const std::string id = std::string(q.dorf) + "." + q.haus; for (const char* von : {".zugang", ".platz"}) { Mover m; m.teleport(w.nav.n[size_t(std::max(0, w.nav.find(std::string(q.dorf) + von)))].p + V3{0, 0, .1f}, 0); CHECK(walkTo(w, m, id + ".innen", 90, false), "von %s nicht nach %s", von, id.c_str()); const RayHit up = w.col.ray(m.p + V3{0, 0, 1.f}, {0, 0, 1}, 9.f); CHECK(up.hit, "%s hat kein Dach", id.c_str()); int n = 0; for (const HamletSpot& s : P.spots) if (s.id.rfind(std::string(q.haus) + ".", 0) == 0) { ++n; CHECK(walkTo(w, m, s.node, 40, false), "%s nicht erreichbar", s.id.c_str()); } CHECK(n >= 12, "%s: %d Plätze", id.c_str(), n); } }
	for (DynBox& b : w.col.boxes) b.on = true;
}
TEST(volk_kopffrei, "Völker: im eigenen Haus steht man nirgends mit dem Kopf in einem Zweig, einer Lampe oder einem Tuch, auch nicht der grösste Held") {
	// Schmuck ohne Kollision zaehlt mit: geprueft werden die Netze, nicht der Koerper der Welt
	World& w = theWorld(); const struct { const char *dorf, *haus; } H[] = {{"heimholz", "stammhaus"}, {"siebenwimpel", "hauerhalle"}, {"winterruh", "steinhalle"}};
	for (const auto& q : H) { int h = -1; for (size_t i = 0; i < hamlets().size(); ++i) if (std::string(hamlets()[i].id) == q.dorf) h = int(i); if (h < 0) { CHECK(false, "%s fehlt", q.dorf); continue; } const std::string pre = std::string(q.dorf) + "." + q.haus + "."; std::vector<V3> orte; for (const auto& n : w.nav.n) if (n.id.rfind(pre, 0) == 0) orte.push_back(n.p); CHECK(orte.size() >= 6, "%s: %zu Wegpunkte", q.haus, orte.size());
		const V3 mitte = w.nav.n[size_t(std::max(0, w.nav.find(pre + "innen")))].p; Geo g; for (size_t v = 0; v < 64; ++v) if (hamletOf(v) == h) { hamletGeo(w, v, 0, g); break; } std::vector<Tri> T; for (const Mesh& m : g.m) for (size_t i = 0; i + 2 < m.i.size(); i += 3) { const V3 a = m.v[m.i[i]].p, b = m.v[m.i[i + 1]].p, c = m.v[m.i[i + 2]].p; if (dist(a, mitte) < 14) T.push_back({a, b, c, uint8_t(&m - &g.m[0]), 0}); } CHECK(T.size() > 10000, "%s: %zu Dreiecke", q.haus, T.size());
		int n = 0; for (const V3& o : orte) { if (distXY(o, mitte) > 9) continue; ++n; float tief = 9; V3 wo; int mat = -1; for (const Tri& t : T) for (float x : {-.13f, 0.f, .13f}) for (float y : {-.13f, 0.f, .13f}) { const V3 a = o + V3{x, y, 1.0f}; const float d = (t.b.x - t.a.x) * (t.c.y - t.a.y) - (t.c.x - t.a.x) * (t.b.y - t.a.y); if (std::fabs(d) < 1e-9f) continue; const float q1 = ((a.x - t.a.x) * (t.c.y - t.a.y) - (t.c.x - t.a.x) * (a.y - t.a.y)) / d, q2 = ((t.b.x - t.a.x) * (a.y - t.a.y) - (a.x - t.a.x) * (t.b.y - t.a.y)) / d; if (q1 < 0 || q2 < 0 || q1 + q2 > 1) continue; const float s = t.a.z + (t.b.z - t.a.z) * q1 + (t.c.z - t.a.z) * q2 - a.z; if (s > 0 && s + 1.0f < tief) { tief = s + 1.0f; wo = a; mat = t.mat; } } CHECK(tief > kHeroTall + .02f, "%s: bei %.1f %.1f haengt etwas %.2f m ueber dem Boden, Stoff %d", q.haus, double(wo.x), double(wo.y), double(tief), mat); } CHECK(n >= 5, "%s: nur %d Orte geprueft", q.haus, n); }
}
TEST(volk_kamera, "Völker: im eigenen Haus steht die Kamera nie in einem Ast, einem Tuch oder einer Lampe, wohin man auch schaut") {
	// Laub und hohe Rinde weichen dem Blick aus (AeSight), alles andere muss der Kamera Platz lassen
	auto g = std::make_unique<Game>(protoGame()); g->addPlayer("a", "A"); g->hoursPerSec = 0; g->hour = 10; g->peaceful = true; auto s = std::make_unique<Show>(); s->init(*g); Options o; o.autoCam = false; CamInput ci; const World& w = g->world;
	for (const auto& [dorf, haus] : {std::pair<const char*, const char*>{"heimholz", "stammhaus"}, std::pair<const char*, const char*>{"siebenwimpel", "hauerhalle"}, std::pair<const char*, const char*>{"winterruh", "steinhalle"}}) { int h = -1; for (size_t i = 0; i < hamlets().size(); ++i) if (std::string(hamlets()[i].id) == dorf) h = int(i); const std::string pre = std::string(dorf) + "." + haus + "."; const V3 mitte = w.nav.n[size_t(std::max(0, w.nav.find(pre + "innen")))].p; Geo G; for (size_t v = 0; v < 64; ++v) if (hamletOf(v) == h) { hamletGeo(w, v, 0, G); break; }
		std::vector<Tri> T; for (const Mesh& m : G.m) if (const Mat mt = Mat(&m - &G.m[0]); mt != Mat::Foliage) for (size_t i = 0; i + 2 < m.i.size(); i += 3) { const V3 a = m.v[m.i[i]].p, b = m.v[m.i[i + 1]].p, c = m.v[m.i[i + 2]].p; if (dist(a, mitte) < 11) T.push_back({a, b, c, uint8_t(mt), 0}); }
		int n = 0, zahl = 0; for (const auto& q : w.nav.n) if (q.id.rfind(pre, 0) == 0 && distXY(q.p, mitte) < 9) for (int k = 0; k < 8; ++k) { g->players[0].m.teleport(q.p + V3{0, 0, .05f}, 0); s->cam.yaw = float(k) * kTau / 8 - kPi; s->cam.pitch = k & 1 ? -.45f : -.12f; for (int i = 0; i < 45; ++i) { g->events.clear(); s->tick(*g, 0, 1 / 30.f, ci, o); } if (s->cam.hideLocal) continue; const V3 c = s->cam.out.p; ++n; float d = 9; V3 wo; int mat = -1;
			for (const Tri& t : T) { if (t.mat == uint8_t(Mat::Bark) && c.z > g->players[0].m.p.z + 2.4f) continue; V3 lo = vmin(vmin(t.a, t.b), t.c), hi = vmax(vmax(t.a, t.b), t.c); if (c.x < lo.x - .1f || c.y < lo.y - .1f || c.z < lo.z - .1f || c.x > hi.x + .1f || c.y > hi.y + .1f || c.z > hi.z + .1f) continue; for (int i = 0; i <= 8; ++i) for (int j = 0; j <= 8 - i; ++j) { const V3 p = t.a + (t.b - t.a) * (float(i) / 8) + (t.c - t.a) * (float(j) / 8); if (const float e = dist(p, c); e < d) { d = e; wo = p; mat = t.mat; } } }
			if (d < .05f) { ++zahl; const HamletPlan& P = hamletPlan(size_t(h)); Xf X; for (size_t i = 0; i < P.houses.size(); ++i) if (std::string(hamlets()[size_t(h)].houses[i].id) == haus) X = P.houses[i]; const V3 l = X.toLocal(wo); printf("    %s ab %s, Blick %d: %.3f m, Stoff %d bei %.2f %.2f %.2f\n", haus, q.id.c_str(), k, double(d), mat, double(l.x), double(l.y), double(l.z)); } }
		CHECK(n >= 24 && zahl == 0, "%s: %d Blicke geprüft, %d Mal steckt die Kamera in etwas", haus, n, zahl); }
}
TEST(volk_beine, "Völker: zu jedem Beinkleid passt jeder Schuh, zwischen Saum und Schaft fehlt nie ein Stück Bein") {
	CHECK(ready(), "Koerperdaten fehlen"); if (!ready()) return; const BodySkin& S = bodySkin(); const uint32_t bein = 1u << uint32_t(Zone::OberschenkelL) | 1u << uint32_t(Zone::OberschenkelR) | 1u << uint32_t(Zone::UnterschenkelL) | 1u << uint32_t(Zone::UnterschenkelR);
	for (const Volk volk : {Volk::Talleute, Volk::Elfen, Volk::Orks, Volk::Zwerge}) { const auto f = bodyFit(volkLook(int(volk), 1, 7)); for (const WearDef& h : wearDefs()) if (h.slot == WearSlot::Beine && h.hides) for (const WearDef& u : wearDefs()) if (u.slot == WearSlot::Fuesse && u.hides) {
		std::vector<Wearing> w(2); w[0].id = h.id; w[0].a = h.base; w[1].id = u.id; w[1].a = u.base; const auto m = outfitMesh(w, f); if (!m) { CHECK(false, "%s mit %s: kein Netz", h.id, u.id); continue; } const SkinLod& L = m->lod[0]; int n = 0, bloss = 0; V3 wo; float tief = 9, hoch = 0;
		for (size_t v = 0; v < f->p.size(); v += 3) { const uint32_t z = uint32_t(S.zone[v]); if (!(bein >> z & 1u) || !(m->hides >> z & 1u)) continue; const int s = f->p[v].y > 0; const V3 p = f->p[v], a = f->bone(onSide(BodyBone::ThighL, s)).p, b = f->bone(onSide(BodyBone::FootL, s)).p, ax = norm(b - a); const V3 c = a + ax * dot(p - a, ax), d = norm(p - c); if (std::fabs(d.y) > .6f && (d.y > 0) != (s > 0)) continue; ++n; bool zu = false; /* von der Beinachse nach aussen: irgendwo muss Stoff kommen */
			for (size_t i = 0; i + 2 < L.i.size() && !zu; i += 3) { const V3 A = L.v[L.i[i]].p, e1 = L.v[L.i[i + 1]].p - A, e2 = L.v[L.i[i + 2]].p - A, q = cross(d, e2); const float det = dot(e1, q); if (std::fabs(det) < 1e-9f) continue; const V3 t = c - A; const float x = dot(t, q) / det; if (x < -.01f || x > 1.01f) continue; const V3 r = cross(t, e1); const float y = dot(d, r) / det; if (y < -.01f || x + y > 1.01f) continue; zu = dot(e2, r) / det > .01f; }
			if (!zu) { ++bloss; wo = p; tief = std::min(tief, p.z); hoch = std::max(hoch, p.z); } }
		CHECK(n > 40 && bloss * 100 <= n, "Volk %d, %s mit %s: %d von %d Stellen am Bein ohne Haut und ohne Stoff, Höhe %.2f bis %.2f", int(volk), h.id, u.id, bloss, n, double(tief), double(hoch)); } }
}
