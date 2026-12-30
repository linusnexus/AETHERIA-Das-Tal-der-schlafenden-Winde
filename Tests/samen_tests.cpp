// Sternsamen: Orte, Handgriffe, Vorsingen, drei Naechte, Schutz und Aufwind der Blumen, Spielstand und Koop.
#include "spiel.h"
#include "lan.h"
#include "Aether/Arena.h"
#include "Aether/Greif.h"
#include "Aether/Grund.h"
#include "Aether/Isles.h"
#include "Aether/Net.h"
#include "Aether/Samen.h"

static Samen& sa(Game& g) { return g.mod.samen; }
static std::string nr(const char* k, int i) { return std::string("samen.") + k + std::to_string(i); }
static Game& garten() { Game& g = fresh(); sa(g) = Samen{}; g.f.set("himmel.offen", 1); g.f.set("himmel.betreten", 1); g.f.set("garten.blueht", 1); g.hoursPerSec = 0; g.hour = 12; return g; }
static std::string warum(const Game& g, const std::string& id) { std::vector<Interact> b; g.interacts(0, b); for (const Interact& i : b) if (i.id == id) return i.enabled ? "ja" : i.why; return "-"; } // «ja», der Grund oder «-»
static V3 neben(const Game& g, int b, float a = 0, float r = 2.75f) { const V3 p = beetP(g.world, b) + yawDir(a) * r; return {p.x, p.y, g.world.terrain.height(p.x, p.y)}; }
static void pflanze(Game& g, int samen, int b) { g.f.set(nr("", samen), 1); g.f.set(nr("beet.", b), float(samen + 1)); }
enum class Wie { Durch, Takt, Daneben };
static float singe(Game& g, int b, Wie w, float hoechstens = 60.f) { // -> Sekunden bis das Lied sitzt, -1: nie
	const std::string id = nr("sing.", b); const float vor = g.f.get(nr("soll.", b)); const float dt = 1 / 30.f; for (float t = 0; t < hoechstens; t += dt) { const bool steigt = sa(g).uhr < kWelleAuf, will = w == Wie::Durch || (w == Wie::Takt) == steigt; Player& P = g.players[0]; if (will && !P.holdUse) g.use(0, id); if (!will) P.holdUse = false; g.tick(dt); if (g.f.get(nr("soll.", b)) > vor) { g.players[0].holdUse = false; return t; } } g.players[0].holdUse = false; return -1;
}
static void nachtWeiter(Game& g) { g.skipTo(6.6f); g.hour = 22; } // schlafen bis zum Morgen, dann wieder Abend

TEST(samen_orte, "Sternsamen: Beete und Samen liegen frei, trocken und begehbar") {
	Game& g = garten(); for (int b = 0; b < kSterne; ++b) { const V3 p = beetP(g.world, b); CHECK(g.world.terrain.normal(p.x, p.y).z > .90f, "Beet %d liegt schraeg: %.2f", b, double(g.world.terrain.normal(p.x, p.y).z)); for (int i = 0; i < 12; ++i) { const V3 q = neben(g, b, kTau * float(i) / 12, 2.4f); CHECK(!g.world.waterAt(q + V3{0, 0, .1f}).in, "Beet %d steht im Wasser", b); CHECK(std::fabs(q.z - p.z) < .75f, "Beet %d: Rand %.2f m neben der Mitte", b, double(q.z - p.z)); }
		for (const Inst& q : g.world.inst) CHECK(realmAt(q.x.p) != Realm::Valley || distXY(q.x.p, p) > kBeetFrei, "Beet %d: etwas steht bei %.1f m (%.1f %.1f, Art %d)", b, double(distXY(q.x.p, p)), double(q.x.p.x), double(q.x.p.y), int(q.proto)); for (const Inst& q : g.world.grass) if (distXY(q.x.p, p) < 2.2f && realmAt(q.x.p) == Realm::Valley) { CHECK(false, "Gras auf Beet %d", b); break; }
		for (size_t i = 0; i < g.world.nav.n.size(); ++i) for (int j : g.world.nav.n[i].to) { const V3 u = g.world.nav.n[i].p, v = g.world.nav.n[size_t(j)].p; if (std::min(distXY(u, p), distXY(v, p)) > 60) continue; const V2 d = v.xy() - u.xy(); const float t = sat(dot(p.xy() - u.xy(), d) / std::max(.01f, dot(d, d))), l = len(u.xy() + d * t - p.xy()); if (std::fabs(mix(u.z, v.z, t) - p.z) < 3) CHECK(l > 2.5f, "Beet %d liegt %.1f m neben dem Weg %s", b, double(l), g.world.nav.n[i].id.c_str()); }
		CHECK(!arenaSite(g.world.terrain, p.x, p.y, 2) && !lotSite(Realm::Valley, p.x, p.y, 2), "Beet %d auf vergebenem Grund", b); CHECK(g.world.shelter(p + V3{0, 0, .4f}) < .1f, "Beet %d unter Dach", b); for (const Door& d : g.world.doors) CHECK(dist(d.center, p) > 4, "Beet %d vor der Tuer %s", b, d.id.c_str());
		for (int i = 0; i < 6; ++i) { tp(g, neben(g, b, kTau * float(i) / 6, 3.1f)); const V3 q = g.players[0].m.p; CHECK(std::fabs(q.z - p.z) < 1.2f, "neben Beet %d steht man nicht", b); } tp(g, p + V3{0, 0, .2f}); CHECK(std::fabs(g.players[0].m.p.z - p.z) < .45f, "auf Beet %d", b); }
	for (int i = 0; i < kSterne; ++i) { const V3 p = samenP(i), t = tafelP(i); const size_t I = size_t(sternDef(i).isle); CHECK(isleRim(I, p.x, p.y) < .86f && isleRim(I, t.x, t.y) < .90f, "Samen %d am Rand: %.2f %.2f", i, double(isleRim(I, p.x, p.y)), double(isleRim(I, t.x, t.y))); CHECK(std::fabs(p.z - t.z) < .6f, "Samen %d: Tafel %.2f hoeher", i, double(t.z - p.z)); CHECK(distXY(p, horstP()) > 9 && distXY(p, federP()) > 6, "Samen %d beim Greif", i);
		for (const Inst& q : g.world.inst) CHECK(realmAt(q.x.p) != Realm::Sky || (distXY(q.x.p, p) > 1.8f && distXY(q.x.p, t) > 1.7f), "Samen %d: etwas steht bei %.1f/%.1f (Art %d)", i, double(q.x.p.x), double(q.x.p.y), int(q.proto)); tp(g, p); CHECK(std::fabs(g.players[0].m.p.z - p.z) < .4f, "Samen %d: man steht bei %.2f statt %.2f", i, double(g.players[0].m.p.z), double(p.z)); CHECK(g.world.shelter(p + V3{0, 0, .4f}) < .7f, "Samen %d unter Fels", i); }
}

TEST(samen_lauf, "Sternsamen: aufheben, Tafel, pflanzen, drei Nächte vorsingen, dann steht die Blume") {
	Game& g = garten(); g.f.set("garten.blueht", 0); tp(g, samenP(0)); CHECK(warum(g, "samen.nimm.0") == "-" && warum(g, "samen.tafel.0") == "ja", "vor der Bluete"); tp(g, neben(g, 0)); CHECK(warum(g, "samen.leer.0") == "ja" && warum(g, "samen.pflanz.0") == "-"); g.f.set("garten.blueht", 1);
	CHECK(step(g, samenP(0), "samen.nimm.0") && samenDabei(g.f, 0) && warum(g, "samen.nimm.0") == "-", "nicht aufgehoben"); g.events.clear(); CHECK(g.use(0, "samen.tafel.0")); int d = 0; for (const GameEvent& e : g.events) if (e.kind == EvKind::Dialog) { ++d; if (d == 1) CHECK(e.b == sternDef(0).tafel, "andere Tafel"); } CHECK(d == 2 && g.f.has("samen.tafel.0"), "%d Seiten", d);
	CHECK(step(g, neben(g, 0), "samen.pflanz.0") && beetSamen(g.f, 0) == 0 && !samenDabei(g.f, 0) && samenBeet(g.f, 0) == 0); CHECK(warum(g, "samen.sing.0").find("Sterne") != std::string::npos, "am Tag: %s", warum(g, "samen.sing.0").c_str()); CHECK(!g.use(0, "samen.sing.0"), "singt am Tag"); g.hour = 22;
	for (int n = 1; n <= 3; ++n) { tp(g, neben(g, 0, .4f * float(n))); CHECK(beetWuchs(g.f, 0) == float(n - 1), "vor Nacht %d: %.2f", n, double(beetWuchs(g.f, 0))); const float t = singe(g, 0, Wie::Takt); CHECK(t > 9 && t < 18, "Nacht %d: Lied dauert %.1f s", n, double(t)); if (n < 3) { CHECK(warum(g, "samen.sing.0").find("genug") != std::string::npos, "zweimal in einer Nacht: %s", warum(g, "samen.sing.0").c_str()); run(g, 6); CHECK(beetWuchs(g.f, 0) > float(n) - .7f && beetWuchs(g.f, 0) < float(n), "man sieht nichts wachsen"); g.hour = 2; run(g, .2f); CHECK(warum(g, "samen.sing.0").find("genug") != std::string::npos, "nach Mitternacht ist noch dieselbe Nacht"); g.hour = 22; nachtWeiter(g); } }
	g.events.clear(); bool auf = false; for (int k = 0; k < 300 && !auf; ++k) { g.tick(1 / 30.f); for (const GameEvent& e : g.events) auf = auf || (e.kind == EvKind::Effect && e.a == "samen.auf"); g.events.clear(); } CHECK(auf && beetWuchs(g.f, 0) == 3 && sternBlumen(g.f) == 1, "sie geht nicht auf: %.2f", double(beetWuchs(g.f, 0))); CHECK(warum(g, "samen.lausch.0") == "ja" && warum(g, "samen.sing.0") == "-");
}

TEST(samen_takt, "Sternsamen: wer mit der Welle atmet, ist doppelt so schnell; daneben singen schadet nie") {
	Game& g = garten(); g.hour = 22; pflanze(g, 2, 3); tp(g, neben(g, 3)); const float takt = singe(g, 3, Wie::Takt); g.f.set("samen.nacht.3", 0); g.f.set("samen.soll.3", 0); const float durch = singe(g, 3, Wie::Durch); CHECK(takt > 0 && durch > takt * 1.5f && durch < 34, "im Takt %.1f s, durchgehalten %.1f s", double(takt), double(durch));
	g.f.set("samen.nacht.3", 0); g.f.set("samen.soll.3", 0); CHECK(singe(g, 3, Wie::Durch, 8) < 0); const float da = sa(g).lied[3].t; CHECK(da > .15f, "nach 8 s nur %.2f", double(da)); run(g, 20); CHECK(sa(g).lied[3].t >= da, "das Lied geht zurueck"); CHECK(sa(g).heldShare(g, "samen.sing.3") >= da); float vor = sa(g).lied[3].t; CHECK(singe(g, 3, Wie::Daneben, 10) < 0 && sa(g).lied[3].t >= vor, "daneben singen kostet etwas"); CHECK(singe(g, 3, Wie::Takt) > 0, "danach geht es nicht weiter");
	g.f.set("samen.nacht.3", 0); g.f.set("samen.soll.3", 0); tp(g, neben(g, 3)); g.use(0, "samen.sing.3"); run(g, .5f); CHECK(g.players[0].holdUse); tp(g, neben(g, 3, 0, 9)); run(g, .2f); CHECK(!g.players[0].holdUse, "man singt aus der Ferne");
}

TEST(samen_frei, "Sternsamen: jeder Samen wächst in jedem Beet, keiner geht verloren, alle sieben ändern das Tal") {
	Game& g = garten(); const float sail = g.env().sail; for (int i = 0; i < kSterne; ++i) CHECK(step(g, samenP(i), nr("nimm.", i).c_str())); for (int k = 0; k < kSterne; ++k) { const int b = (k * 3 + 2) % kSterne; int da = 0; for (int i = 0; i < kSterne; ++i) da += samenDabei(g.f, i) || samenBeet(g.f, i) >= 0; CHECK(da == kSterne, "nur %d von 7", da); const bool eigen = samenDabei(g.f, b); CHECK(step(g, neben(g, b), nr("pflanz.", b).c_str())); if (eigen) CHECK(beetSamen(g.f, b) == b, "die Tafel nennt %d, gepflanzt wird %d", b, beetSamen(g.f, b)); }
	bool drin[kSterne] = {}; for (int b = 0; b < kSterne; ++b) { CHECK(beetSamen(g.f, b) >= 0 && !drin[beetSamen(g.f, b)]); drin[beetSamen(g.f, b)] = true; } CHECK(!g.f.has("samen.alle")); for (int b = 0; b < kSterne; ++b) { g.f.set(nr("wuchs.", b), 2); g.f.set(nr("soll.", b), 3); } run(g, 8); CHECK(sternBlumen(g.f) == kSterne && g.f.has("samen.alle"), "%d Blumen", sternBlumen(g.f)); CHECK(g.env().sail > sail + .5f, "kein Sternensegel");
	{ Game& h = garten(); pflanze(h, 5, 0); pflanze(h, 0, 4); h.f.set("samen.3", 1); CHECK(samenDabei(h.f, 3) && !samenDabei(h.f, 5) && samenBeet(h.f, 5) == 0 && samenBeet(h.f, 0) == 4); }
}

TEST(samen_schutz, "Sternblume: Nachtwesen bleiben fern, der Gleiter steigt über ihr, zu Fuss trägt sie nicht") {
	Game& g = garten(); g.hour = 23; const int b = 3; const V3 p = beetP(g.world, b); auto refuge = [&](float r) { float k = 1; for (int i = 0; i < 8; ++i) { const V3 q = neben(g, b, kTau * float(i) / 8, r); k = std::min(k, g.refuge(q)); } return k; }; const float vorher = refuge(6); pflanze(g, 1, b); run(g, .5f); CHECK(refuge(2.8f) > .95f && refuge(9) < .3f, "am Samen %.2f, weit weg %.2f", double(refuge(2.8f)), double(refuge(9))); g.f.set(nr("soll.", b), 3); g.f.set(nr("wuchs.", b), 3); run(g, .5f); CHECK(refuge(6) > .95f && refuge(9) > .9f && vorher < .9f, "Schutz %.2f, vorher %.2f", double(refuge(6)), double(vorher));
	Mover& m = g.players[0].m; auto gleite = [&](bool mit) { tp(g, p + V3{0, 0, 9}); m.teleport(p + V3{1.5f, 0, 7}, 0); m.mode = Move::Glide; float z = m.p.z; for (int i = 0; i < 60 * 5; ++i) { MoveInput in; g.players[0].in = in; g.tick(1 / 60.f); z = std::max(z, m.p.z); if (!mit && m.mode != Move::Glide) break; } return z - p.z; }; const float hoch = gleite(true); CHECK(hoch > 15 && hoch < kSternWind + 6, "der Gleiter kommt auf %.1f m", double(hoch));
	tp(g, neben(g, b, 1, 2.6f)); for (int i = 0; i < 40; ++i) { MoveInput in; in.jump = i == 3; g.players[0].in = in; g.tick(1 / 60.f); } run(g, 1.5f); CHECK(m.p.z - p.z < 1.2f, "zu Fuss traegt sie einen %.1f m hoch", double(m.p.z - p.z)); g.players[0].in = {};
	for (int i = 0; i < 12; ++i) { const float a = kTau * float(i) / 12; tp(g, neben(g, b, a, 4)); for (int k = 0; k < 240; ++k) { MoveInput in; in.wish = norm(flat(p - m.p)); if (distXY(m.p, p) < .7f) break; g.players[0].in = in; g.tick(1 / 60.f); } CHECK(distXY(m.p, p) < 1.1f, "von %d kommt man nur auf %.1f m unter sie", i, double(distXY(m.p, p))); g.players[0].in = {}; }
}

TEST(samen_stand, "Sternsamen: Spielstand, Wachsen im Schlaf und ein Anbau auf dem Beet") {
	Game& g = garten(); g.hour = 21; pflanze(g, 4, 2); g.f.set("samen.0", 1); tp(g, neben(g, 2)); CHECK(singe(g, 2, Wie::Takt) > 0); run(g, 3); const float w = beetWuchs(g.f, 2); const std::string s = g.save(); std::string e; Game h = g; CHECK(h.load(s, &e), "%s", e.c_str()); CHECK(beetSamen(h.f, 2) == 4 && std::fabs(beetWuchs(h.f, 2) - w) < .02f && samenDabei(h.f, 0), "nach dem Laden anders"); h.skipTo(6.6f); CHECK(beetWuchs(h.f, 2) == 1, "waechst im Schlaf nicht: %.2f", double(beetWuchs(h.f, 2)));
	Annex a; a.id = 1; a.variant = 0; a.p = beetP(g.world, 3); g.annexes.push_back(a); tp(g, neben(g, 3)); CHECK(beetVerbaut(g.annexes, 3, g.world) && !beetVerbaut(g.annexes, 1, g.world)); g.annexes.clear(); std::vector<BuildProblem> out; g.checkAnnex(0, beetP(g.world, 3), 0, out, 0); CHECK(!out.empty() && out[0].text.find("Beet") != std::string::npos, "man darf auf dem Beet bauen: %s", out.empty() ? "" : out[0].text.c_str());
}

TEST(samen_koop, "Koop: ein Gast findet, pflanzt und singt, alle sehen dieselbe Blume") {
	Lan L(2); L.joinAll(); if (!L.all()) { CHECK(false, "nicht angekommen"); return; } for (const char* k : {"himmel.offen", "himmel.betreten", "garten.blueht"}) L.g(0).f.set(k, 1); L.g(0).f.set("samen.6", 1); L.g(0).hour = 22; L.g(0).hoursPerSec = 0; L.step(60); const V3 p = beetP(L.g(0).world, 6);
	L.to(1, neben(L.g(1), 6, 1.f), 1.f + kPi); CHECK(L.look(1, "samen.pflanz.6"), "der Gast sieht: %s", L.s(1).hud.useId.c_str()); L.tap(1, "E"); L.step(60); CHECK(beetSamen(L.g(0).f, 6) == 6 && beetSamen(L.g(2).f, 6) == 6, "nicht gepflanzt"); (void)p;
	CHECK(L.look(1, "samen.sing.6"), "der Gast sieht: %s", L.s(1).hud.useId.c_str()); L.hold(1, "E"); L.step(60 * 9); const float a = sa(L.g(0)).lied[6].t, b = sa(L.g(1)).lied[6].t, c = sa(L.g(2)).lied[6].t; CHECK(a > .2f && std::fabs(a - b) < .12f && std::fabs(a - c) < .12f, "Fortschritt %.2f, Gast %.2f, zweiter Gast %.2f", double(a), double(b), double(c)); float d = std::fabs(sa(L.g(0)).uhr - sa(L.g(1)).uhr); d = std::min(d, kWelle - d); CHECK(d < .35f, "die Welle laeuft %.2f s auseinander", double(d));
	for (int k = 0; k < 60 * 40 && L.g(0).f.get("samen.soll.6") < 1; ++k) L.step(); L.let(1, "E"); L.step(60); CHECK(L.g(0).f.get("samen.soll.6") == 1 && L.g(2).f.get("samen.soll.6") == 1, "das Lied sitzt nicht"); L.step(60 * 5); CHECK(beetWuchs(L.g(1).f, 6) > .2f, "beim Gast waechst nichts");
}
