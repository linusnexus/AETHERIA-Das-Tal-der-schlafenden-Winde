#include "spiel.h"
#include "desk.h"
#include "Aether/Arena.h"
#include "Aether/Region.h"
#include "Aether/Saga.h"
#include "Aether/Layout.h"
using namespace aether;
static void beat(Facts& f, const std::string& id) { f.set(id == "nyxar" ? "nyxar.besiegt" : id == "aurelion" ? "aurelion.befreit" : "boss." + id + ".siege", 1); }
static const char* const kFirst[] = {"mahlgast", "glimmrachen", "thalassa", "halmar", "hortulan", "strohkoenig", "unk", "hecke", "ysra", "nyxar", "aurelion"};
static void half(Facts& f) { for (const auto& m : milestones()) f.set(m.first, 1); f.set("garten.linse", 2); f.set("garten.blueht", 1); f.set("faden.ende", 1); for (const char* w : kFirst) beat(f, w); }
static void did(Facts& f, const SagaStep& s) { const std::string d = s.done; if (d.rfind("szene.", 0) == 0) { if (const SagaScene* q = sagaScene(d.substr(6))) sagaClose(f, *q, 0); } else beat(f, d.substr(5, d.size() - 11)); }
static void upTo(Facts& f, const std::string& step) { for (const SagaStep& s : sagaSteps()) { if (s.id == step) return; did(f, s); } }
TEST(zz_blick, "Zzblick") { Desk d; for (const SagaScene& s : sagaScenes()) { const SagaPlace& p = *sagaPlace(s.place); d.play(layout::kSquare + V3{0,0,.3f}, 0, 11); d.g().hoursPerSec = 0; half(d.f()); upTo(d.f(), s.id); d.g().rebuild(); const V3 m = sagaSpot(d.g(), p); d.to(m, 0); d.step(200);
	for (int k = 0; k < 6; ++k) { const V3 w = yawDir(kTau * float(k) / 6 + .3f); const RayHit wand = d.g().world.col.ray(m + V3{0,0,1}, w, 2.5f); const float r = wand.hit ? wand.t - .5f : 2.f; if (r < .5f) { printf("%s %d zu eng\n", s.id, k); continue; } d.to(m + w * r + V3{0,0,.1f}, yawOf(w * -1.f)); d.step(20); if (!d.g().use(0, "saga.szene")) { printf("%s %d: bietet sich nicht an\n", s.id, k); continue; } d.step(120);
		const char* wer = ""; for (const SagaLine& l : s.lines) if (*l.who && sagaHolds(d.f(), l.when)) { wer = l.who; break; } const int n = d.g().npcIndex(wer); if (n < 0) { printf("%s: %s?\n", s.id, wer); continue; } const Npc& N = d.g().npcs[size_t(n)]; const V3 c = d.S->s.cam.out.p, h = N.m.p + V3{0,0,1.45f * N.height}; const V3 v = h - c; const RayHit a = d.g().world.col.ray(c, norm(v), len(v) - .15f); const float zum = dist(c, d.m().p + V3{0,0,1.4f});
		int zu = 0, alle = 0; for (const SagaCast& q : s.cast) if (sagaHolds(d.f(), q.when)) { const Npc& M = d.g().npcs[size_t(d.g().npcIndex(q.who))]; const V3 x = M.m.p + V3{0,0,1.45f * M.height} - c; ++alle; zu += d.g().world.col.ray(c, norm(x), len(x) - .15f).hit; }
		printf("%s %d: %s %s mat %d  Kamera %.1f m  verdeckt %d/%d  ich %.1f/%.1f\n", s.id, k, wer, a.hit ? "VERDECKT" : "frei", a.hit ? int(a.mat) : -1, double(zum), zu, alle, double(d.m().p.x), double(d.m().p.y)); } } }
