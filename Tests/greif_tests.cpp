// Der Sonnengreif: Zutrauen, erster Ritt, Reiten und die Orte, an die er nicht mitkommt.
#include "spiel.h"
#include "lan.h"
#include "Aether/HudData.h"
#include "Aether/Arena.h"
#include "Aether/Greif.h"
#include "Aether/Isles.h"
#include "Aether/Net.h"
#include "Aether/Region.h"
#include <cctype>
#include <functional>

static Greif& gr(Game& g) { return g.mod.greif; }
static Mover& mv(Game& g) { return g.players[0].m; }
static Game& hain() { Game& g = fresh(); gr(g) = Greif{}; gr(g).init(g); g.f.set("himmel.offen", 1); g.f.set("himmel.betreten", 1); g.f.set("garten.blueht", 1); return g; }
static Game& zahm() { Game& g = hain(); g.f.set("greif.feder", 2); g.f.set("greif.nah", 1); g.f.set("greif.zahm", 1); return g; }
static bool bietet(const Game& g, const char* id) { std::vector<Interact> b; g.interacts(0, b); for (const Interact& i : b) if (i.id == id && i.enabled) return true; return false; }
static std::string angebot(const Game& g) { std::vector<Interact> b; g.interacts(0, b); std::string s; for (const Interact& i : b) s += i.id + " "; return s; }
static void lenk(Game& g, float s, const std::function<void(MoveInput&)>& f, float dt = 1 / 60.f) { for (float t = 0; t < s; t += dt) { MoveInput in; f(in); g.players[0].in = in; g.tick(dt); g.events.clear(); } g.players[0].in = {}; }
static void sitz(Game& g, V3 p, float yaw, bool luft, float kraft = 1) { mv(g).teleport(p, yaw); gr(g).st = GrSt::Getragen; gr(g).who = 0; mv(g).mount(p, yaw, luft, false, kraft); g.events.clear(); mv(g).events.clear(); }
static void auf(Game& g) { for (const RegionDef& r : regions()) { const std::string q = r.gate; for (size_t i = 0; i < q.size();) { size_t e = i; while (e < q.size() && (std::isalnum(uint8_t(q[e])) || q[e] == '.' || q[e] == '_')) ++e; if (e > i + 2) g.f.set(q.substr(i, e - i), 9); i = e + 1; } } } // alle Laender offen
static V3 fels(const Game& g, float x, float y, float von = 420.f) { const RayHit h = g.world.col.ray({x, y, von}, {0, 0, -1}, 480.f); return h.hit ? h.p : V3{x, y, g.world.ground({x, y, 100})}; }

static V3 beim(const Game& g, float dx, float dy) { const V3 H = horstP(); return fels(g, H.x + dx, H.y + dy) + V3{0, 0, .05f}; } // auf der Wiese neben dem Horst

TEST(greif_horst, "Greif: der Horst liegt frei und begehbar auf der Dämmerinsel, die Feder im Abendgarten") {
	Game& g = hain(); const V3 H = horstP(), F = federP(); CHECK(isleRim(6, H.x, H.y) < .75f && isleRim(10, F.x, F.y) < .85f, "am Rand: %.2f, %.2f", double(isleRim(6, H.x, H.y)), double(isleRim(10, F.x, F.y)));
	tp(g, H); CHECK(std::fabs(mv(g).p.z - H.z) < .25f, "Boden im Horst %.2f statt %.2f", double(mv(g).p.z), double(H.z)); tp(g, F); CHECK(std::fabs(mv(g).p.z - F.z) < .4f, "bei der Feder %.2f statt %.2f", double(mv(g).p.z), double(F.z));
	for (int i = 0; i < 8; ++i) { const float a = kTau * float(i) / 8; const V3 d = yawDir(a); const float x = H.x + d.x * 7.6f, y = H.y + d.y * 7.6f; if (isleRim(6, x, y) > .85f) continue; tp(g, {x, y, isleTop(6, x, y)}); lenk(g, 3.2f, [&](MoveInput& in) { in.wish = norm(flat(H - mv(g).p)); if (distXY(mv(g).p, H) < 1) in.wish = {}; }); CHECK(distXY(mv(g).p, H) < 1.6f, "von %d kommt man nur auf %.1f m heran", i, double(distXY(mv(g).p, H))); }
	for (const Inst& q : g.world.inst) if (realmAt(q.x.p) == Realm::Sky) CHECK(!horstSite(q.x.p.x, q.x.p.y, 0), "im Horst waechst etwas");
}

TEST(greif_zutrauen, "Greif: scheu, dann Feder, Ruhe und Hand; wer rennt, vertreibt ihn") {
	Game& g = hain(); const V3 H = horstP(); const V3 draussen = V3{272.4f, -36.6f, isleTop(6, 272.4f, -36.6f)}; auto gehen = [&](float ziel, float tempo, float s) { lenk(g, s, [&](MoveInput& in) { const V3 d = flat(H - mv(g).p); const bool halt = gr(g).starr > 0 || len(d) < ziel; in.wish = halt ? V3{} : norm(d) * tempo; in.walk = tempo <= 1; }); };
	tp(g, draussen); run(g, 1); CHECK(gr(g).st == GrSt::Horst, "zu frueh aufgeflogen"); CHECK(!bietet(g, "greif.auf") && gr(g).stufe(g) == 0);
	tp(g, beim(g, 10, 8)); run(g, 2); CHECK(gr(g).st == GrSt::Flucht && gr(g).luft && g.f.has("greif.gesehen"), "er flieht nicht"); run(g, 20); CHECK(gr(g).st == GrSt::Flucht && dist(gr(g).p, H) > 15, "er bleibt nicht fort"); CHECK(!g.mod.greif.order(g, 0, "rufen", 0, {}, 0), "laesst sich rufen");
	tp(g, draussen + V3{12, 14, 0}); mv(g).p = {330, 6, 341}; for (int i = 0; i < 40 && gr(g).st != GrSt::Horst; ++i) { tp(g, {330, 6, isleTop(19, 330, 6)}); run(g, 1); } CHECK(gr(g).st == GrSt::Horst && dist(gr(g).p, H) < .1f, "er kommt nicht zurueck");
	CHECK(step(g, federP(), "greif.feder") && gr(g).stufe(g) == 1 && !bietet(g, "greif.feder")); CHECK(step(g, H, "greif.nest") && gr(g).stufe(g) == 2);
	tp(g, beim(g, 9.5f, 7)); for (int i = 0; i < 40 && gr(g).st != GrSt::Horst; ++i) run(g, 1); CHECK(gr(g).st == GrSt::Horst, "landet nicht, obwohl der Horst frei ist"); CHECK(!bietet(g, "greif.hand"));
	// rennen
	lenk(g, 1.6f, [&](MoveInput& in) { in.wish = norm(flat(H - mv(g).p)); in.sprint = true; }); CHECK(gr(g).st == GrSt::Flucht, "Rennen stoert ihn nicht"); tp(g, beim(g, 9.5f, 7)); for (int i = 0; i < 40 && gr(g).st != GrSt::Horst; ++i) run(g, 1); CHECK(gr(g).st == GrSt::Horst);
	// ruhig, und stillstehen, wenn er lauscht
	float t = 0; for (; t < 60 && gr(g).trau < 1; t += 1) gehen(3.0f, 1, 1); CHECK(gr(g).trau >= 1 && t > 6 && t < 45, "Vertrauen %.2f nach %.0f s", double(gr(g).trau), double(t)); CHECK(gr(g).st == GrSt::Horst); gehen(2.6f, 1, 2); CHECK(bietet(g, "greif.hand"), "keine Hand am Hals: %s", angebot(g).c_str()); CHECK(g.use(0, "greif.hand", 0) && gr(g).stufe(g) == 3); CHECK(bietet(g, "greif.auf"));
}
TEST(greif_lauschen, "Greif: wer weitergeht, während er lauscht, verliert sein Vertrauen") {
	Game& g = hain(); g.f.set("greif.feder", 2); tp(g, beim(g, 9, 7)); run(g, .2f); gr(g).trau = .5f; gr(g).starr = 1.2f; const V3 q = norm(V3{-.3f, .4f, 0}); lenk(g, .9f, [&](MoveInput& in) { in.wish = q; in.walk = true; }); const float laut = gr(g).trau; tp(g, beim(g, 9, 7)); gr(g).trau = .5f; gr(g).starr = 1.2f; lenk(g, .9f, [&](MoveInput&) {}); CHECK(laut < .2f && gr(g).trau >= .5f, "bewegt %.2f, still %.2f", double(laut), double(gr(g).trau));
}

TEST(greif_wild, "Greif: beim ersten Ritt fällt, wer nicht dagegenhält; wer lenkt, bleibt oben und hat ihn gezähmt") {
	for (int k = 0; k < 4; ++k) { Game& g = hain(); g.f.set("greif.feder", 2); std::vector<float> spaet(18, 0.f); size_t takt = 0; /* k 3 reagiert erst 0,3 s spaeter */ g.f.set("greif.nah", 1); const V3 H = horstP(); tp(g, H + V3{1.9f, 0, 0}); run(g, .3f); CHECK(bietet(g, "greif.auf"), "%s", angebot(g).c_str()); CHECK(g.use(0, "greif.auf", 0)); CHECK(mv(g).mode == Move::Ride && mv(g).rideWild >= 0);
		float hoch = 0, weit = 0, oben = 0; lenk(g, 26, [&](MoveInput& in) { const Mover& m = mv(g); if (m.mode != Move::Ride) return; if (m.rideWild >= 0) { oben = m.rideWild; hoch = std::max(hoch, m.p.z - H.z); weit = std::max(weit, distXY(m.p, H)); } if (k == 1) in.stick.x = m.bank > .12f ? -1.f : m.bank < -.12f ? 1.f : 0.f; /* wie ein Mensch: gegen die Neigung */ if (k == 3) { float& q = spaet[takt++ % spaet.size()]; in.stick.x = q; q = m.bank > .12f ? -1.f : m.bank < -.12f ? 1.f : 0.f; } if (k == 2) in.stick.x = 1; });
		if (k == 1 || k == 3) { CHECK(g.f.has("greif.zahm") && mv(g).mode == Move::Ride && mv(g).rideWild < 0, "abgeworfen nach %.1f s", double(oben)); CHECK(!mv(g).rideAir && dist(mv(g).p, H) < 2, "landet nicht im Horst"); CHECK(hoch > 22 && weit > 22, "zahmer Ritt: %.0f m hoch, %.0f m weit", double(hoch), double(weit)); CHECK(bietet(g, "greif.ab")); CHECK(g.mod.greif.rufen(g, 0) == nullptr && mv(g).mode == Move::Ground); }
		else { CHECK(!g.f.has("greif.zahm") && mv(g).mode != Move::Ride && oben < 14, "%d bleibt oben: %.1f s", k, double(oben)); CHECK(gr(g).st != GrSt::Getragen && gr(g).who < 0, "Greif haelt den Reiter fest"); } }
}

TEST(greif_ruf, "Greif: kommt auf Ruf überall unter freiem Himmel, lässt aufsitzen und absitzen, fliegt danach heim") {
	Game& g = zahm(); int wo = 0; for (const V3 p : {V3{-40, 118, 0}, V3{60, -118, 0}, V3{300, 180, 0}, V3{120, 118, 338}}) { V3 q = p; q.z = p.z > 0 ? isleTop(7, p.x, p.y) : g.world.terrain.height(p.x, p.y); if (p.x == 300) q = {300, 226, isleTop(10, 300, 226)}; tp(g, q); run(g, .4f); const char* w = gr(g).zuFuss(g, mv(g).p); if (w) { CHECK(false, "%d: %s", wo, w); continue; }
		CHECK(gr(g).order(g, 0, "rufen", 0, {}, 0), "%d: Ruf verhallt", wo); float t = 0; for (; t < 20 && gr(g).st != GrSt::Wartet; t += .5f) run(g, .5f); CHECK(gr(g).st == GrSt::Wartet && t > 1 && t < 14 && dist(gr(g).p, mv(g).p) < 11, "%d: Zustand %d nach %.0f s, %.0f m weg", wo, int(gr(g).st), double(t), double(dist(gr(g).p, mv(g).p)));
		tp(g, gr(g).p + yawDir(gr(g).yaw + 1.57f) * 1.7f + V3{0, 0, .4f}); CHECK(g.use(0, "greif.auf", 0) && mv(g).mode == Move::Ride && !mv(g).rideAir, "%d: sitzt nicht auf, Angebot %s", wo, angebot(g).c_str()); run(g, .6f); CHECK(g.use(0, "greif.ab", 0) && mv(g).mode != Move::Ride); run(g, .5f); CHECK(gr(g).st == GrSt::Wartet && gr(g).who < 0 && mv(g).grounded(), "%d: nach dem Absitzen %d", wo, int(gr(g).st)); ++wo; } CHECK(wo == 4);
	tp(g, V3{-40, 118, g.world.terrain.height(-40, 118)}); run(g, 14); CHECK(gr(g).st == GrSt::Horst && dist(gr(g).p, horstP()) < 1, "bleibt allein zurueck: %d", int(gr(g).st));
	// im Fall: er faengt einen auf
	mv(g).teleport({-40, 118, 170}, 0); g.f.set("wind.gleiter", 1); CHECK(gr(g).rufen(g, 0) == nullptr, "in der Luft"); lenk(g, 7, [&](MoveInput& in) { in.wish = {1, 0, 0}; }); CHECK(mv(g).mode == Move::Ride && mv(g).rideAir, "faengt nicht auf: %d bei %.0f m", int(mv(g).mode), double(mv(g).p.z));
}

TEST(greif_reiten, "Greif: traben, abheben, steigen, stürzen, gleiten und von selbst landen") {
	Game& g = zahm(); const V3 a = fels(g, -40, 118); sitz(g, a, 0, false); /* talwaerts, weg vom Sturm am Rand */ lenk(g, 1.5f, [](MoveInput& in) { in.wish = yawDir(-1.2f); }); CHECK(mv(g).mode == Move::Ride && mv(g).rideV > 3 && dist(mv(g).p, a) > 3, "trabt nicht: %.1f", double(mv(g).rideV));
	lenk(g, .05f, [](MoveInput& in) { in.jump = in.jumpHeld = true; }); CHECK(mv(g).rideAir, "hebt nicht ab"); const float z0 = mv(g).p.z; lenk(g, 6, [](MoveInput& in) { in.jumpHeld = true; }); const float hoch = mv(g).p.z - z0; CHECK(hoch > 34 && hoch < 90, "steigt %.0f m in 6 s", double(hoch));
	const V3 b = mv(g).p; const float y = mv(g).yaw; lenk(g, 5, [&](MoveInput& in) { in.wish = yawDir(y + .4f); }); const float eben = distXY(mv(g).p, b) / 5; CHECK(eben > 12 && eben < 20, "Reisetempo %.1f", double(eben)); CHECK(std::fabs(mv(g).p.z - b.z) < 14, "haelt die Hoehe nicht: %.1f", double(mv(g).p.z - b.z));
	mv(g).p.z += 40; float schnell = 0; lenk(g, 2.6f, [&](MoveInput& in) { in.dive = true; in.wish = yawDir(y + .4f); schnell = std::max(schnell, mv(g).rideV); }); CHECK(schnell > 24, "Sturz nur %.1f", double(schnell)); float unten = mv(g).p.z; const float v0 = mv(g).rideV; lenk(g, 3.4f, [&](MoveInput& in) { in.jumpHeld = true; in.wish = yawDir(y + .4f); unten = std::min(unten, mv(g).p.z); }); /* vom Scheitel der Kehre an */ CHECK(mv(g).p.z - unten > 12, "Schwung traegt nicht: %.1f m aus %.1f m/s", double(mv(g).p.z - unten), double(v0));
	lenk(g, 3, [&](MoveInput& in) { in.dive = true; }); float t = 0; for (; t < 40 && mv(g).rideAir; t += .5f) lenk(g, .5f, [](MoveInput&) {}); CHECK(!mv(g).rideAir && mv(g).mode == Move::Ride && t < 40, "landet nicht in %.0f s, %.0f m hoch", double(t), double(mv(g).p.z));
	// abspringen
	sitz(g, a + V3{0, 0, 60}, 0, true); run(g, .7f); g.f.set("wind.gleiter", 1); lenk(g, .1f, [](MoveInput& in) { in.glide = true; }); if (g.env().gliderUnlocked) CHECK(mv(g).mode == Move::Glide, "springt nicht ab"); run(g, 1.5f); CHECK(mv(g).mode != Move::Ride || !g.env().gliderUnlocked);
}
TEST(greif_kraft, "Greif: Steigen und Eilen kosten Ausdauer, am Boden kommt sie wieder; matt gleitet er hinunter") {
	Game& g = zahm(); const V3 a = fels(g, -40, 118) + V3{0, 0, 40}; auto kost = [&](auto f, float s) { sitz(g, a, 1.2f, true, .8f); lenk(g, s, f); return (.8f - mv(g).rideKraft) / s; }; const float y = 1.2f; const float eben = kost([&](MoveInput& in) { in.wish = yawDir(y); }, 4), eile = kost([&](MoveInput& in) { in.wish = yawDir(y); in.sprint = true; }, 4), auf = kost([](MoveInput& in) { in.jumpHeld = true; }, 4); CHECK(eben > .004f && eile > eben * 2 && auf > eile, "eben %.3f, eilig %.3f, steigend %.3f je s", double(eben), double(eile), double(auf));
	CHECK(auf > .035f, "in einem Zug bis in den Himmel: %.0f s", double(1 / auf)); sitz(g, a + V3{0, 0, 40}, y, true, 0); const float z = mv(g).p.z; lenk(g, 4, [](MoveInput& in) { in.jumpHeld = true; }); CHECK(mv(g).p.z < z - 4, "matt steigt er noch"); sitz(g, fels(g, -40, 118), y, false, .2f); lenk(g, 5, [](MoveInput&) {}); CHECK(mv(g).rideKraft > .5f, "erholt sich nicht: %.2f", double(mv(g).rideKraft));
}

TEST(greif_verbot, "Greif: kommt nicht unter Dächer, nicht auf Kampfplätze, nicht in die Tiefe und nicht hinter Portale") {
	Game& g = zahm(); const Greif& G = gr(g); CHECK(G.zuFuss(g, {-40, 118, g.world.terrain.height(-40, 118)}) == nullptr); CHECK(G.zuFuss(g, {0, 0, -500}) != nullptr && G.zuFuss(g, kCrown) != nullptr); int n = 0; for (const ArenaDef& a : arenas()) { CHECK(G.zuFuss(g, {a.p.x, a.p.y, a.z + 1}) != nullptr, "Kampfplatz %d", n); ++n; } CHECK(n > 5);
	for (int k = 0; k < int(Fern::Count); ++k) if (Fern(k) != Fern::Kein) for (float x = -600; x <= 600; x += 100) for (float z : {-2100.f, -1250.f, 990.f, 1290.f}) if (const V3 p{x, 0, z}; fernAt(p) != Fern::Kein) CHECK(G.zuFuss(g, p) != nullptr);
	int dach = 0; for (const Npc& N : g.npcs) if (g.world.shelter(N.m.p + V3{0, 0, .4f}) > .6f) { CHECK(G.zuFuss(g, N.m.p) != nullptr); ++dach; } CHECK(dach > 0, "kein Dach geprueft"); 
	// mit vollem Tempo gegen jeden Kampfplatz im Freien: der Greif biegt ab
	n = 0; for (const ArenaDef& a : arenas()) { const V3 c{a.p.x, a.p.y, a.z}; if (fernAt(c) != Fern::Kein || realmAt(c) == Realm::Deep) continue; auf(g); for (int i = 0; i < 6; ++i) { const float w = kTau * float(i) / 6; const V3 p = c + yawDir(w) * (a.r + 60) + V3{0, 0, 22}; if (realmAt(p) != realmAt(c)) continue; sitz(g, p, w + kPi, true); float nah = 1e9f; lenk(g, 6, [&](MoveInput& in) { in.wish = norm(flat(c - mv(g).p)); in.sprint = true; if (mv(g).mode == Move::Ride && std::fabs(mv(g).p.z - c.z) < 38) nah = std::min(nah, distXY(mv(g).p, c)); }); CHECK(nah > a.r + 2, "%s: bis auf %.1f m", a.warden ? "Hueter" : "Platz", double(nah)); ++n; } } CHECK(n > 0);
}

// ------------------------------------------------------------------ Keine Abkuerzung
TEST(greif_grenzen, "Greif: über keine verschlossene Grenze, weder im Tiefflug noch am Himmelsdeckel noch durch die Wolken hinab") {
	Game& g = zahm(); g.f.set("region.probe", 0); const uint32_t zu = shutLands(g.f); CHECK(zu != 0, "alles offen, nichts zu pruefen"); int n = 0;
	for (float w = 0; w < kTau; w += kTau / 28) for (float h : {14.f, 60.f}) { V3 p = yawDir(w) * 268.f; p.z = std::max(g.world.terrain.height(p.x, p.y), 0.f) + h; const V3 aus = yawDir(w) * 460.f; if (stormAt(zu, aus.x, aus.y) < .9f) continue; sitz(g, p, w, true); float tief = 0; lenk(g, 11, [&](MoveInput& in) { in.wish = yawDir(w); in.sprint = true; in.dive = false; const Mover& m = mv(g); if (realmAt(m.p) == Realm::Valley) tief = std::max(tief, stormAt(zu, m.p.x, m.p.y)); }, 1 / 30.f); CHECK(tief < .97f && stormAt(zu, mv(g).p.x, mv(g).p.y) < .97f, "Richtung %.0f Grad, %.0f m hoch: im Sturm %.2f bei %.0f/%.0f/%.0f", double(w * 57.3f), double(h), double(tief), double(mv(g).p.x), double(mv(g).p.y), double(mv(g).p.z)); ++n; } CHECK(n > 10, "%d Richtungen", n);
	int m2 = 0; for (float w = .1f; w < kTau; w += kTau / 16) { const V3 p = yawDir(w) * 430.f + V3{0, 0, kDeckZ + 40}; if (stormAt(zu, p.x, p.y) < .9f || fernAt(p) != Fern::Kein) continue; sitz(g, p, w, true); float z = 1e9f; lenk(g, 8, [&](MoveInput& in) { in.dive = true; in.wish = yawDir(w + mv(g).p.x * .002f); z = std::min(z, mv(g).p.z); }, 1 / 30.f); CHECK(z > kDeckZ - 2.f && realmAt(mv(g).p) == Realm::Sky, "Richtung %.0f Grad: hinunter bis %.0f", double(w * 57.3f), double(z)); ++m2; } CHECK(m2 > 6, "%d Stellen", m2);
	{ sitz(g, {187, 0, 40}, 0, true); }
}
TEST(greif_schlund, "Greif: folgt nicht in den Schlund und nicht unter die Erde") {
	Game& g = zahm(); for (float x : {-20.f, 0.f, 20.f}) { sitz(g, {kChasm.x + x, kChasm.y, 60}, 0, true); float z = 1e9f; lenk(g, 9, [&](MoveInput& in) { in.dive = true; in.wish = norm(flat(kChasm - mv(g).p)); z = std::min(z, mv(g).p.z); }, 1 / 30.f); CHECK(z > -22.f, "bis %.0f hinunter", double(z)); }
}

TEST(greif_stand, "Greif: gezähmt bleibt gezähmt, der Greif steht nach dem Laden im Horst, im Flug gespeichert steht man wieder am Boden") {
	Game& g = zahm(); const V3 a = fels(g, -40, 118); sitz(g, a, 0, false); lenk(g, 2, [](MoveInput& in) { in.wish = yawDir(1.9f); }); lenk(g, 4, [](MoveInput& in) { in.jump = in.jumpHeld = true; }); CHECK(mv(g).rideAir); const std::string s = g.save(); static Game h; h = protoGame(); std::string e; CHECK(h.load(s, &e), "%s", e.c_str()); CHECK(Greif::zahm(h) && h.mod.greif.st == GrSt::Horst && dist(h.mod.greif.p, horstP()) < 1); h.authority = true; const int k = h.addPlayer("tester", "Tester"); const V3 p = h.players[size_t(k)].m.p; CHECK(h.players[size_t(k)].m.mode != Move::Ride && p.z - h.world.terrain.height(p.x, p.y) < 3, "steht %.0f m ueber dem Boden", double(p.z - h.world.terrain.height(p.x, p.y)));
}

TEST(greif_koop, "Greif: im Koop ruft ihn ein Gast, reitet und fliegt; alle sehen Reiter und Tier, ein zweiter muss warten") {
	Lan L(2); L.joinAll(); if (!L.all()) { CHECK(false, "nicht angekommen"); return; } for (const char* k : {"greif.feder", "greif.nah", "greif.zahm"}) L.g(0).f.set(k, 2); L.step(40); CHECK(Greif::zahm(L.g(1)) && Greif::zahm(L.g(2)), "Freundschaft gilt nicht fuer alle");
	const V3 a = fels(L.g(0), -40, 118); L.to(1, a + V3{0, 0, .1f}, -1.2f); L.to(2, fels(L.g(0), -33, 108) + V3{0, 0, .1f}, 0); L.to(0, fels(L.g(0), -52, 112) + V3{0, 0, .1f}, 0); L.step(20); L.tap(1, "H"); int t = 0; for (; t < 20 * 60 && L.g(1).mod.greif.st != GrSt::Wartet; ++t) L.step(); CHECK(t < 15 * 60, "kommt nicht zum Gast: Zustand %d", int(L.g(0).mod.greif.st)); for (int i = 1; i < 3; ++i) CHECK(dist(L.g(i).mod.greif.lage(L.g(i)).p, L.g(0).mod.greif.p) < .6f, "%d sieht ihn woanders", i);
	const Greif& G = L.g(0).mod.greif; L.to(1, G.p + yawDir(G.yaw + 1.57f) * 1.75f + V3{0, 0, .4f}, G.yaw - 1.57f); CHECK(L.look(1, "greif.auf"), "Angebot: %s", L.s(1).hud.useId.c_str()); L.tap(1, "E"); L.step(40); for (int i = 0; i < 3; ++i) CHECK(L.mv(i, 1).mode == Move::Ride && L.g(i).mod.greif.lage(L.g(i)).reiter == L.me(1), "%d sieht den Reiter nicht: Modus %d, Reiter %d", i, int(L.mv(i, 1).mode), L.g(i).mod.greif.lage(L.g(i)).reiter);
	L.tap(2, "H"); L.step(20); CHECK(L.mv(1, 1).mode == Move::Ride && L.g(0).mod.greif.who == L.me(1), "der Zweite nimmt ihn dem Ersten weg"); L.hold(1, "W"); L.step(40); L.hold(1, "SpaceBar"); L.step(150); L.let(1, "SpaceBar"); float weit = 0; for (int k = 0; k < 160; ++k) { L.step(); for (int i = 0; i < 3; i += 2) weit = std::max(weit, dist(L.mv(i, 1).p, L.mv(1, 1).p)); } CHECK(L.mv(1, 1).rideAir && L.mv(1, 1).p.z > a.z + 12, "fliegt nicht: %.1f m hoch", double(L.mv(1, 1).p.z - a.z)); CHECK(weit < 4.5f, "im Flug %.1f m daneben", double(weit)); for (int i = 0; i < 3; ++i) CHECK(L.mv(i, 1).rideAir && L.g(i).mod.greif.lage(L.g(i)).luft && std::fabs(wrapPi(L.mv(i, 1).yaw - L.mv(1, 1).yaw)) < .3f, "%d: Haltung", i);
	L.let(1, "W"); for (t = 0; t < 40 * 60 && L.mv(1, 1).rideAir; ++t) L.step(); L.step(30); CHECK(!L.mv(0, 1).rideAir && L.mv(0, 1).mode == Move::Ride, "Landung kommt nicht an"); L.tap(1, "H"); L.step(40); for (int i = 0; i < 3; ++i) CHECK(L.mv(i, 1).mode == Move::Ground && L.g(i).mod.greif.lage(L.g(i)).reiter < 0, "%d: sitzt noch, Modus %d", i, int(L.mv(i, 1).mode)); CHECK(G.st == GrSt::Wartet && G.who < 0);
}
TEST(greif_griffe, "Greif: Taste, Pad und Finger rufen ihn und lassen absitzen; am Pad öffnet derselbe Griff nicht zugleich den Bau") {
	for (const int art : {0, 1, 2}) { Desk d; d.play(kSquare, 0); Game& g = d.g(); for (const char* k : {"greif.feder", "greif.nah", "greif.zahm"}) g.f.set(k, 2); d.to(fels(g, -40, 118), -1.2f); d.in.touch = art == 2; d.step(60); auto rufen = [&](bool oben) { if (art == 1) { if (!oben) d.hold("Gamepad_LeftShoulder"); d.tap("Gamepad_DPad_Up"); if (!oben) d.let("Gamepad_LeftShoulder"); } else d.tap(d.S->o.bind(Do::Greif).a); d.step(2); };
		CHECK(gr(g).st == GrSt::Horst, "Art %d: steht nicht im Horst", art); rufen(false); CHECK(gr(g).st != GrSt::Horst && gr(g).who < 0 && !d.hud().build, "Art %d: kommt nicht, Zustand %d, Bau %d", art, int(gr(g).st), int(d.hud().build)); d.m().mount(d.m().p, 0, false, false, 1); gr(g).st = GrSt::Getragen; gr(g).who = d.S->local; d.step(50); CHECK(d.m().mode == Move::Ride, "Art %d: sitzt nicht", art); rufen(true); d.step(20); CHECK(d.m().mode == Move::Ground && gr(g).who < 0 && !d.hud().build, "Art %d: sitzt noch, Modus %d", art, int(d.m().mode)); }
}
TEST(greif_wege, "Greif: im Trab geht er um Stämme und über Steine, vor einer Hauswand bleibt er stehen") {
	struct Lauf { V2 von; float yaw; }; for (const Lauf& l : {Lauf{{-170, -34}, .1f}, Lauf{{-170, -34}, 4.f}, Lauf{{-144, -30}, .1f}, Lauf{{-40, 118}, 2.f}, Lauf{{-40, 118}, 4.f}, Lauf{{60, -20}, .1f}}) { Game& g = zahm(); const V3 a{l.von.x, l.von.y, g.world.terrain.height(l.von.x, l.von.y)}; sitz(g, a, l.yaw, false); lenk(g, 4, [&](MoveInput& in) { in.wish = yawDir(l.yaw); }); CHECK(mv(g).mode == Move::Ride && dot(mv(g).p - a, yawDir(l.yaw)) > 9, "von %.0f %.0f nach %.1f nur %.1f m", double(l.von.x), double(l.von.y), double(l.yaw), double(dot(mv(g).p - a, yawDir(l.yaw)))); }
	Game& g = zahm(); int wand = 0; for (int i = 0; i < 16; ++i) { const V3 d = yawDir(kTau * float(i) / 16), z = kSquare + V3{0, 0, 1.6f}; const RayHit h = g.world.col.ray(z, d, 40); if (!h.hit || h.t < 6 || std::fabs(h.n.z) > .1f || dot(h.n, d) > -.97f) continue; ++wand; sitz(g, fels(g, z.x + d.x * (h.t - 4), z.y + d.y * (h.t - 4), z.z + 1), yawOf(d), false); lenk(g, 3, [&](MoveInput& in) { in.wish = d; }); const float vor = dot(mv(g).p - z, d); CHECK(vor < h.t + .1f || distXY(mv(g).p, z + d * vor) > 1.5f, "durch die Wand in Richtung %d: %.1f von %.1f m", i, double(vor), double(h.t)); } printf("  %d Waende\n", wand); CHECK(wand > 0, "keine Wand am Platz");
}
TEST(greif_hinweis, "Greif: der Satz vom Abheben verschwindet, sobald er fliegt, und macht dem Satz vom Fliegen Platz") {
	Desk d; d.play(kSquare, 0); Game& g = d.g(); for (const char* k : {"greif.feder", "greif.nah", "greif.zahm"}) g.f.set(k, 2); d.S->o.seen += ",bewegen,windtritt,klettern,gleiter"; d.step(900); d.to(fels(g, -40, 118), -1.2f);
	d.m().mount(d.m().p, 0, false, false, 1); gr(g).st = GrSt::Getragen; gr(g).who = d.S->local; const auto sagt = [&](const char* was) { return uiBild(*d.S).find(was) != std::string::npos; };
	d.step(90); CHECK(d.m().mode == Move::Ride && !d.m().rideAir && sagt("hebt ab"), "am Boden fehlt der Satz"); d.hold("SpaceBar"); d.step(40); CHECK(d.m().rideAir, "hebt nicht ab"); CHECK(!sagt("hebt ab"), "der Satz vom Abheben steht noch da"); d.step(140); CHECK(sagt("kostet ihn Atem"), "der Satz vom Fliegen fehlt"); d.let("SpaceBar");
}
TEST(greif_leib, "Greif: wer auf ihn zuläuft, kommt nicht durch ihn hindurch und kann von jeder Seite aufsitzen") {
	Game& g = zahm(); const V3 a = fels(g, kSquare.x, kSquare.y); mv(g).teleport(a + V3{0, 0, .1f}, 0); lenk(g, .5f, [](MoveInput&) {}); Greif& G = gr(g); G.rufen(g, 0); for (int i = 0; i < 40 && G.st != GrSt::Wartet; ++i) lenk(g, 1, [](MoveInput&) {}); CHECK(G.st == GrSt::Wartet, "kommt nicht");
	const V3 f = yawDir(G.yaw); int da = 0; for (int k = 0; k < 8; ++k) { const V3 r = yawDir(G.yaw + kTau * float(k) / 8), von = fels(g, G.p.x + r.x * 4, G.p.y + r.y * 4) + V3{0, 0, .05f}; if (std::fabs(von.z - G.p.z) > 1.2f) continue; ++da; mv(g).teleport(von, yawOf(-r)); bool kam = false; float eng = 9;
		lenk(g, 1.6f, [&](MoveInput& in) { in.wish = r * -1; kam |= bietet(g, "greif.auf"); const V3 d = flat(mv(g).p - G.p); eng = std::min(eng, len(d - f * clampf(dot(d, f), -.95f, .85f))); }); CHECK(kam, "Seite %d: kein Aufsitzen", k); CHECK(eng > .55f, "Seite %d: steckt %.2f m vor der Mitte", k, double(eng)); }
	CHECK(da >= 5, "nur %d Seiten begehbar", da);
}
// Zwei auf einem Greif, drei Rechner, Verzoegerung und Verlust: Gast 1 lenkt, Gast 2 sitzt hinten
struct Zweier { Lan L{2}; V3 a; bool ok = false; const Greif& G(int i) { return L.g(i).mod.greif; }
	Zweier() { L.joinAll(); if (!L.all()) { CHECK(false, "nicht angekommen"); return; } for (const char* k : {"greif.feder", "greif.nah", "greif.zahm"}) L.g(0).f.set(k, 2); L.step(40); a = fels(L.g(0), -40, 118); L.to(1, a + V3{0, 0, .1f}, -1.2f); L.to(2, fels(L.g(0), -33, 108) + V3{0, 0, .1f}, 0); L.to(0, fels(L.g(0), -52, 112) + V3{0, 0, .1f}, 0); L.step(20); L.tap(1, "H");
		for (int t = 0; t < 20 * 60 && L.g(1).mod.greif.st != GrSt::Wartet; ++t) L.step(); neben(1, 1); CHECK(L.look(1, "greif.auf"), "Lenker: %s", L.s(1).hud.useId.c_str()); L.tap(1, "E"); L.step(40); neben(2, -1); CHECK(L.look(2, "greif.mit"), "Mitreiter: %s", L.s(2).hud.useId.c_str()); L.tap(2, "E"); L.step(60); ok = beide(); }
	void neben(int i, float s) { const Greif::Lage l = G(0).lage(L.g(0)); L.to(i, l.p + yawDir(l.yaw + 1.57f * s) * 1.75f + V3{0, 0, .4f}, l.yaw - 1.57f * s); }
	bool beide() { bool gut = true; for (int i = 0; i < 3; ++i) { const Mover &l = L.mv(i, 1), &h = L.mv(i, 2); const bool q = l.mode == Move::Ride && h.mode == Move::Ride && !l.rideHinten && h.rideHinten && G(i).who == L.me(1) && G(i).hinten == L.me(2); CHECK(q, "%d sieht Modus %d und %d, Lenker %d, hinten %d", i, int(l.mode), int(h.mode), G(i).who, G(i).hinten); gut &= q; } return gut; }
	void hoch() { L.hold(1, "W"); L.step(40); L.hold(1, "SpaceBar"); L.step(170); L.let(1, "SpaceBar"); L.step(30); CHECK(L.mv(1, 1).rideAir && L.mv(1, 1).p.z > a.z + 12, "fliegt nicht: %.1f m hoch", double(L.mv(1, 1).p.z - a.z)); } };
TEST(greif_zweit, "Greif: im Koop sitzt ein Zweiter hinten auf, sitzt auf jedem Rechner genau auf dem Tier, für einen Dritten ist kein Platz, und er springt mit dem Segel ab") {
	Zweier Z; if (!Z.ok) return; Lan& L = Z.L; Z.neben(0, 1); CHECK(!L.look(0, "greif.mit") && !L.look(0, "greif.auf"), "ein Dritter soll aufsitzen"); L.to(0, fels(L.g(0), -52, 112) + V3{0, 0, .1f}, 0);
	L.hold(2, "S"); L.hold(2, "SpaceBar"); L.step(60); CHECK(!L.mv(1, 1).rideAir && dist(L.mv(1, 1).p, L.mv(0, 1).p) < .3f && len(L.mv(1, 1).v) < .3f, "der Mitreiter lenkt"); L.let(2, "S"); L.let(2, "SpaceBar"); Z.hoch(); float neben = 0, ruck = 0, fern = 0; V3 alt = L.mv(2, 2).p; for (int k = 0; k < 240; ++k) { if (k == 90) L.hold(1, "A"); if (k == 170) L.let(1, "A"); L.step(); for (int i = 0; i < 3; ++i) neben = std::max(neben, dist(L.mv(i, 2).p, Z.G(i).lage(L.g(i)).p)); const V3 p = L.mv(2, 2).p; ruck = std::max(ruck, std::fabs(len(p - alt) * 60 - len(L.mv(2, 2).v))); alt = p; fern = std::max(fern, dist(p, L.mv(1, 1).p)); }
	printf("  neben dem Sattel %.3f m, Tempo je Bild bis %.2f m/s daneben, Lenker und Mitreiter sehen sich %.2f m versetzt\n", double(neben), double(ruck), double(fern)); CHECK(neben < .001f, "%.3f m neben dem Greif", double(neben)); CHECK(ruck < 6, "ruckelt um %.1f m/s", double(ruck)); CHECK(fern < 4.5f); Z.beide();
	L.tap(2, "F"); L.step(40); for (int i = 0; i < 3; ++i) CHECK(L.mv(i, 2).mode == Move::Glide && L.mv(i, 1).mode == Move::Ride && L.mv(i, 1).rideAir && Z.G(i).hinten < 0 && Z.G(i).who == L.me(1), "%d: nach dem Absprung Modus %d und %d, hinten %d", i, int(L.mv(i, 2).mode), int(L.mv(i, 1).mode), Z.G(i).hinten); L.let(1, "W");
}
TEST(greif_uebernahme, "Greif: springt der Lenker ab oder reisst seine Verbindung, übernimmt, wer hinten sitzt, landet und sitzt ab") {
	for (const bool weg : {false, true}) { Zweier Z; if (!Z.ok) return; Lan& L = Z.L; Z.hoch(); const int ich = L.me(2); if (weg) { L.cut[1] = true; L.s(0).net.dropped(L.s(0), 1); } else L.tap(1, "F"); float tief = 0, z = L.mv(2, 2).p.z; for (int k = 0; k < 90; ++k) { L.step(); tief = std::max(tief, z - L.mv(2, 2).p.z); z = L.mv(2, 2).p.z; CHECK(L.mv(2, 2).mode == Move::Ride, "Bild %d: Modus %d", k, int(L.mv(2, 2).mode)); if (L.mv(2, 2).mode != Move::Ride) return; } CHECK(tief < .5f, "sackt %.2f m in einem Bild", double(tief));
		for (int i = 0; i < 3; ++i) if (!L.cut[i]) CHECK(L.g(i).players[size_t(ich)].m.mode == Move::Ride && !L.g(i).players[size_t(ich)].m.rideHinten && Z.G(i).who == ich && Z.G(i).hinten < 0, "%d, Verbindung weg %d: Lenker %d, hinten %d", i, int(weg), Z.G(i).who, Z.G(i).hinten);
		const float y = L.mv(2, 2).yaw; L.hold(2, "W"); L.hold(2, "D"); L.step(80); CHECK(std::fabs(wrapPi(L.mv(2, 2).yaw - y)) > .3f, "lenkt nicht"); L.let(2, "D"); L.let(2, "W"); int t = 0; for (; t < 60 * 60 && L.mv(2, 2).rideAir; ++t) L.step(); L.step(40); CHECK(!L.mv(2, 2).rideAir, "landet nicht"); L.tap(2, "H"); L.step(40); CHECK(L.mv(2, 2).mode == Move::Ground && L.mv(0, 2).mode == Move::Ground && Z.G(0).who < 0 && Z.G(0).st == GrSt::Wartet, "sitzt noch: Modus %d, Zustand %d", int(L.mv(2, 2).mode), int(Z.G(0).st)); }
}
TEST(greif_hinten_ab, "Greif: hinten absitzen am Boden stellt neben das Tier, der Lenker bleibt sitzen, und der Platz ist wieder frei") {
	Zweier Z; if (!Z.ok) return; Lan& L = Z.L; L.tap(2, "H"); L.step(40); for (int i = 0; i < 3; ++i) CHECK(L.mv(i, 2).mode == Move::Ground && L.mv(i, 1).mode == Move::Ride && Z.G(i).who == L.me(1) && Z.G(i).hinten < 0, "%d: Modus %d und %d", i, int(L.mv(i, 2).mode), int(L.mv(i, 1).mode)); const Greif::Lage l = Z.G(0).lage(L.g(0)); const V3 p = L.mv(2, 2).p; CHECK(distXY(p, l.p) > 1 && distXY(p, l.p) < 3.2f && std::fabs(p.z - l.p.z) < 1.2f, "%.1f m daneben", double(distXY(p, l.p)));
	Z.neben(2, -1); CHECK(L.look(2, "greif.mit"), "kein Platz mehr: %s", L.s(2).hud.useId.c_str());
}
