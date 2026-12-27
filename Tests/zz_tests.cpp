#include "spiel.h"
#include "desk.h"
#include "Aether/Region.h"
#include "Aether/Saga.h"
#include "Aether/Layout.h"
using namespace aether;
static void beat(Facts& f, const std::string& id) { f.set(id == "nyxar" ? "nyxar.besiegt" : id == "aurelion" ? "aurelion.befreit" : "boss." + id + ".siege", 1); }
static const char* const kFirst[] = {"mahlgast", "glimmrachen", "thalassa", "halmar", "hortulan", "strohkoenig", "unk", "hecke", "ysra", "nyxar", "aurelion"};
static void half(Facts& f) { for (const auto& m : milestones()) f.set(m.first, 1); f.set("garten.linse", 2); f.set("garten.blueht", 1); f.set("faden.ende", 1); for (const char* w : kFirst) beat(f, w); }
static void did(Facts& f, const SagaStep& s) { const std::string d = s.done; if (d.rfind("szene.", 0) == 0) { if (const SagaScene* q = sagaScene(d.substr(6))) sagaClose(f, *q, 0); } else beat(f, d.substr(5, d.size() - 11)); }
static void upTo(Facts& f, const std::string& step) { for (const SagaStep& s : sagaSteps()) { if (s.id == step) return; did(f, s); } }
TEST(zz_nadel, "Zznadel") { Desk d; const SagaScene& s = *sagaScene("2.nadel"); const SagaPlace& p = *sagaPlace(s.place); d.play(layout::kSquare + V3{0,0,.3f}, 0, 11); d.g().hoursPerSec = 0; half(d.f()); upTo(d.f(), s.id); d.f().set("tor.asche", 1); d.g().rebuild(); const V3 m = sagaSpot(d.g(), p); d.to(m, 0); d.step(200);
 auto L = [&](V3 q) { const V3 r = rot(qYaw(-p.yaw), q - p.p); printf("(%.2f %.2f %.2f) ", r.x, r.y, r.z); };
 printf("Mitte "); L(m); printf("\n"); for (int k : {0, 1, 2, 3, 4, 5}) { const V3 w = yawDir(kTau * float(k) / 6 + .3f); d.to(m + w * 2.f + V3{0,0,.1f}, yawOf(w * -1.f)); d.step(20); d.hud().dialog.clear(); if (d.hud().page != Page::None) d.hud().close(); d.g().mod.saga.heard = -1; const int u = d.g().use(0, "saga.szene"); d.step(120); printf("use %d Zeilen %d erste %s Seite %d partner %d Abstand %.2f\n", u, d.hud().lines(), d.hud().lines() ? d.hud().dialog[0].who.c_str() : "-", int(d.hud().page), d.hud().partner(d.g(), 0), double(dist(d.S->s.cam.out.p, d.m().p + V3{0,0,1.45f}))); const V3 c = d.S->s.cam.out.p; printf("ich "); L(d.m().p); printf("Kamera "); L(c); printf("\n");
 for (const SagaCast& q : s.cast) if (sagaHolds(d.f(), q.when)) { const Npc& M = d.g().npcs[size_t(d.g().npcIndex(q.who))]; const V3 h = M.m.p + V3{0,0,1.45f * M.height}, v = h - c; const RayHit a = d.g().world.col.ray(c, norm(v), len(v) - .15f); printf("  %s ", q.who); L(M.m.p); if (a.hit) { printf("Treffer mat %d ", int(a.mat)); L(c + norm(v) * a.t); } printf("\n"); } } }
