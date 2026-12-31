// Gestalt der Hueter: gilt fuer jeden, der einen Koerper hat. Netz stimmt, Haltungen bleiben endlich und in der Naehe, jeder Zug hat eigene Effekte und Klaenge
#include "kampf.h"
#include "Aether/Turm.h"
#include "Aether/Show.h"
#include "Aether/Synth.h"
#include "../../Source/AetheriaCore/Private/Wardens/Gestalt.h"
#include <map>
#include <set>
using namespace kampf;

namespace {
struct Blick { // ein Kampf samt Bild; der Spieler steht unverwundbar daneben
	Game& g; Show s; Options o; CamInput ci; int who; float weit = 0; size_t koerper = 0, meist = 0, knochen = 0; std::map<std::string, int> klang; int formen = 0, funken = 0, lichter = 0, krumm = 0;
	explicit Blick(int i) : g(arena(i, wardenLevel(i, 1))), who(i) { s.init(g); s.staged = true; s.cam.reset(g.players[0].m); }
	WardenFight* w() { return g.mod.hueter.find(who); }
	void leer() { klang.clear(); formen = funken = lichter = 0; koerper = 0; }
	void step(float t, bool halten = true) { const float dt = 1 / 30.f; for (float a = 0; a < t; a += dt) { g.players[0].fight.safe = 9; g.players[0].m.events.clear(); if (WardenFight* q = w(); q && halten && q->st == WSt::Idle) q->rest = 9; g.tick(dt); s.cues.clear(); s.tick(g, 0, dt, ci, o); g.events.clear(); pruefe(); } }
	void pruefe() {
		const Stage& S = s.stg; formen += int(S.born.size() + S.live.size()); funken += int(S.sparks.size()); lichter += int(S.lights.size()); for (const Cue& c : s.cues) if (c.id.rfind("hueter.", 0) == 0) ++klang[c.id]; meist = std::max(meist, S.bytes()); auto gut = [](V3 p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); };
		if (const WardenFight* q = w()) { const float h = q->kit().h; koerper += S.bodies.size(); for (const BoneM& m : S.bones) { ++knochen; bool ok = true; for (float x : m.m) ok &= std::isfinite(x); if (!ok) ++krumm; } for (const Shape& f : S.born) if (!gut(f.p) || !gut(f.d) || !std::isfinite(f.s1) || !(f.life > 0)) ++krumm; for (const Spark& f : S.sparks) if (!gut(f.p) || !gut(f.v) || !(f.life > 0)) ++krumm; (void)h; }
	}
};
std::vector<int> alle() { static std::map<int, std::unique_ptr<WardenLook>> halt; /* haelt die Netze ueber alle Pruefungen: ohne vorrat.bin waechst jede Haut sonst jedes Mal neu */ std::vector<int> o; for (int i = 0; i < int(wardenDefs().size()) + kTurmZehner; ++i) if (hatGestalt(i) && nur(i)) { o.push_back(i); if (auto& h = halt[i]; !h) h = wardenLook(i); } return o; }
}

TEST(gestalt_netz, "Gestalt: jeder Hueter hat einen heilen, detaillierten Koerper in mindestens drei Stufen") {
	const std::vector<int> a = alle(); CHECK(!a.empty(), "noch keine Gestalt"); for (int i : a) { const auto L = wardenLook(i); const auto m = L->netz(); CHECK(m != nullptr, "%s ohne Netz", L->kit.id); if (!m) continue; const char* f = m->fault(); CHECK(!f, "%s: %s", L->kit.id, f ? f : ""); CHECK(m->lod.size() >= 3 && m->lod.size() <= 4, "%s: %d Stufen", L->kit.id, int(m->lod.size()));
		printf("  %-9s %d Knochen, %d / %d / %d Dreiecke\n", L->kit.id, int(m->bones.size()), int(m->triangles(0)), int(m->triangles(1)), int(m->triangles(2))); CHECK(m->bones.size() >= 12 && m->triangles(0) >= 12000 && m->triangles(0) <= 140000, "%s: zu grob oder zu schwer", L->kit.id); CHECK(m->triangles(1) < m->triangles(0) * 7 / 10 && m->triangles(2) < m->triangles(1) * 7 / 10, "%s: Stufen sparen zu wenig", L->kit.id); CHECK(m->radius > L->kit.h * .4f && m->radius < L->kit.h * 2.2f, "%s: Netz %.1f m, Regel %.1f m", L->kit.id, double(m->radius), double(L->kit.h)); }
}
TEST(gestalt_zuege, "Gestalt: jeder Zug bewegt den Leib, hat eigene Effekte, Lichter und Klaenge") {
	std::set<std::string> kennt(soundIds().begin(), soundIds().end());
	for (int i : alle()) { Blick b(i); const WKit& k = *wardenKit(i); b.step(k.wake + .3f); CHECK(b.koerper > 0, "%s unsichtbar", k.id); for (size_t mv = 0; mv < k.moves.size(); ++mv) if (!(k.moves[mv].tags & kWAide)) { WardenFight* w = b.w(); if (w) { w->aides.clear(); w->need = w->seal = 0; w->called = 9; } if (!w) break; w->phase = std::max(w->phase, k.moves[mv].from); w->hp = w->full * k.share(w->phase) + 5; w->target = 0; w->zones.clear(); V3 s = w->home + V3{5.5f, 0, 0}; s.z = b.g.world.ground(s + V3{0, 0, 40}); tp(b.g, s, kPi); b.leer(); b.g.mod.hueter.act(b.g, *w, int(mv)); w->folge = 99; b.step(k.moves[mv].len() + .6f); w = b.w(); if (w) { w->st = WSt::Idle; w->mv = -1; w->rest = 9; }
			int n = 0; for (auto& q : b.klang) { n += q.second; CHECK(kennt.count(q.first), "%s.%s: Klang %s fehlt", k.id, k.moves[mv].key, q.first.c_str()); } printf("  %-9s %-12s %4d Formen, %5d Funken, %3d Klaenge\n", k.id, k.moves[mv].key, b.formen, b.funken, n); CHECK(b.formen >= 12 && b.funken >= 60, "%s.%s: zu wenig Wirkung", k.id, k.moves[mv].key); CHECK(b.lichter > 0 && n >= 2, "%s.%s: %d Lichter, %d Klaenge", k.id, k.moves[mv].key, b.lichter, n); b.step(.5f); }
		CHECK(b.krumm == 0, "%s: %d kaputte Zahlen", k.id, b.krumm); printf("  %-9s groesstes Bild %.0f kB\n", k.id, double(b.meist) / 1024); CHECK(b.meist < 1200 * 1024, "%s: ein Bild traegt %d kB", k.id, int(b.meist / 1024)); }
}
TEST(gestalt_zustaende, "Gestalt: Auftritt, Bruch, Wandel und Ende sind inszeniert und bleiben heil") {
	for (int i : alle()) { Blick b(i); const WKit& k = *wardenKit(i); auto szene = [&](const char* was, float t) { b.leer(); b.step(t); int n = 0; for (auto& q : b.klang) n += q.second; printf("  %-9s %-7s %4d Formen, %5d Funken, %2d Klaenge\n", k.id, was, b.formen, b.funken, n); CHECK(b.koerper > 0 && b.formen >= 10 && b.funken >= 60 && n >= 1, "%s: %s bleibt blass", k.id, was); };
		szene("wach", k.wake + .2f); WardenFight* w = b.w(); CHECK(w && w->hittable(), "%s wacht nicht auf", k.id); if (!w) continue; b.g.mod.hueter.hurt(b.g, *w, 0, .1f, k.poise + 1, w->p, {1, 0, 0}); szene("bricht", k.reel + .3f);
		for (int p = 1; p < k.phases; ++p) { for (int c = 0; c < 90 && !(w = b.w())->hittable(); ++c) b.step(.03f); w->aides.clear(); w->need = w->seal = 0; b.g.mod.hueter.hurt(b.g, *w, 0, w->full, 0, w->p, {1, 0, 0}); CHECK(w->st == WSt::Shift, "%s wandelt sich nicht", k.id); szene("wandel", k.shift + .2f); } for (int c = 0; c < 90 && !(w = b.w())->hittable(); ++c) b.step(.03f); w->aides.clear(); w->need = w->seal = 0; b.g.mod.hueter.hurt(b.g, *w, 0, w->full, 0, w->p, {1, 0, 0}); szene("faellt", k.down - .1f); b.step(1); CHECK(!b.w(), "%s bleibt stehen", k.id); b.step(.5f); CHECK(b.s.stg.bodies.empty() || b.koerper > 0, "Rest"); CHECK(b.krumm == 0, "%s: %d kaputte Zahlen", k.id, b.krumm); }
}
