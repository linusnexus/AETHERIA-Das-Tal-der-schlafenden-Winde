// Heimweh, das wandernde Haus (Stufe 14, Moor hinter Heimholz). Das neunte Haus eines Weilers, sechzehn Meter hoch, vorn auf zwei Riesenarmen aus Balken, hinten auf fuenf Wurzeln. Es sucht seine Leute und frisst, wen es findet.
// Lehrt Verausgabung lesen: Hinsetzen, Rennen und Einsaugen kosten es Atem, danach steht die Tuer offen und man sieht den Herd. Ab dem dritten Abschnitt ist es verrammelt,
// vier Bohlen vor der Tuer, und nur in diesen Atempausen springt eine.
#include "Wardens.h"

namespace aether {
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push, int flags = 0) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; h.flags = flags; return h; }
void tick(Game&, WardenFight& w, const WKit&, float dt) { // x[0] wie weit das Dach fort ist 0..2, x[1] ausser Atem 0..1, x[2] Tuer offen 0..1
	w.x[0] = damp(w.x[0], float(std::min(w.phase, 3) - 1), 1.1f, dt); const WMove* m = w.move(); const bool aus = m && (m->tags & kWGap) && w.t > m->windup + m->active; w.x[1] = damp(w.x[1], aus || w.st == WSt::Reel ? 1.f : 0.f, aus ? 6.f : 2.f, dt); w.x[2] = w.x[1];
}
bool pick(const Game& g, const WardenFight& w, const WMove& m, float& weight) { // hinter ihm fegen die Beine, die Zunge nur nach vorn. Verrammelt waehlt es oefter, was es ausser Atem bringt
	if (w.target < 0 || w.target >= int(g.players.size())) return true; const float a = std::fabs(wrapPi(yawOf(flat(g.players[size_t(w.target)].m.p - w.p)) - w.yaw)); const std::string z = m.key;
	if (z == "feger") { if (a < 1.5f) return false; weight *= 6; } else if (z == "zunge" && a > .8f) return false; if (w.need > 0 && (m.tags & kWGap)) weight *= 3.2f; return true;
}
WKit make() {
	WKit k; k.id = "heimweh"; k.hp = 620; k.poise = 40; k.r = 3.3f; k.h = 14.5f; k.phases = 3; k.speed = 4.4f; k.turn = 1.7f; k.stand = 9.5f; k.rest = 1.15f; k.wake = 7.6f; k.reel = 5.6f; k.shift = 5.4f; k.down = 9.8f; k.arena = 28; k.tick = tick; k.pick = pick; k.call = "An die Tür klopfen";
	k.parts = {{{4.6f, -1.5f, 2.4f}, {4.6f, 1.5f, 2.4f}, 1.35f, 1.15f /* der Kiefer, haengt bis Mannshoehe */}, {{3.4f, 0, 4.2f}, {4.2f, 0, 5.6f}, 1.9f, 1.f /* Giebelschaedel */}, {{-3.6f, 0, 6.6f}, {1.2f, 0, 6.9f}, 2.9f, 1.f /* Rumpf */}};
	for (float s : {-1.f, 1.f}) { k.parts.push_back({{6.9f, s * 5.0f, .3f}, {5.9f, s * 5.4f, 3.4f}, .95f, .9f}); k.parts.push_back({{5.9f, s * 5.4f, 3.4f}, {2.9f, s * 6.6f, 8.2f}, .8f, .8f}); } // Arme
	for (const V3 f : {V3{-1.4f, -6.2f, 0}, V3{-1.2f, 5.9f, 0}, V3{-5.6f, -4.9f, 0}, V3{-6.1f, 4.4f, 0}, V3{-8.0f, .5f, 0}}) k.parts.push_back({f + V3{0, 0, .2f}, f * .86f + V3{0, 0, 3.4f}, .6f, .8f}); // Wurzelbeine
	{ WMove m{"stampf", "Pfostenschlag", 1.0f, 1.35f, .9f, 0, 14, 1, 1.2f}; m.run = 4; m.stop = 7.5f; WHit h = hit(WArea::Disc, 1.0f, .8f, 1, 8, kWAim); h.dur = .14f; h.r1 = 2.5f; h.n = 3; h.step = .55f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"zunge", "Dielenzunge", 1.05f, .34f, .95f, 0, 15, 1, 1.2f}; m.run = 4; m.stop = 9; m.next = "peitsche"; m.chain = .55f; WHit h = hit(WArea::Strip, 1.05f, .75f, 1.1f, 8, kWOnBody); h.dur = .24f; h.half = 1.35f; h.len = 16; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"peitsche", "Zungenschlag", 1.15f, .30f, 1.0f, 0, 14, 1, .3f, kWChain}; m.next = "stampf"; m.chain = .35f; WHit h = hit(WArea::Sector, 1.15f, .7f, 1.1f, 11, kWOnBody); h.dur = .24f; h.r0 = 2.5f; h.r1 = 12.5f; h.half = 1.25f; m.hits = {h}; k.moves.push_back(m); } // verzoegert: die Zunge haengt einen Augenblick in der Luft
	{ WMove m{"schindeln", "Schindelhagel", 1.1f, 1.5f, .9f, 7, 45, 1, .9f, kWFar}; WHit h = hit(WArea::Shot, 1.1f, .4f, .65f, 4); h.n = 15; h.step = .095f; h.speed = 17; h.dur = 2.4f; h.r1 = .5f; h.spread = {.17f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"glut", "Kaminglut", 1.2f, 2.5f, 1.0f, 4, 45, 1, 1.f, kWFar}; WHit h = hit(WArea::Disc, 1.5f, 1.1f, .95f, 5, kWAim | kWNoBlock); h.dur = .16f; h.r1 = 2.3f; h.n = 7; h.step = .33f; h.spread = {0, 1.2f}; h.elem = Elem::Ember; h.build = 14; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"setzen", "Hinsetzen", 1.75f, .35f, 1.9f, 0, 22, 1, 1.f, kWNear | kWGap}; m.leap = 7.5f; WHit a = hit(WArea::Disc, 1.75f, 1.15f, 1.7f, 13, kWNoBlock | kWNoParry); a.r1 = 5.8f; a.flags |= kWAim; WHit b = hit(WArea::Wave, 1.8f, .6f, 1, 6, kWNoBlock | kWLast); b.r0 = 5.0f; b.r1 = 19; b.speed = 11; b.lift = .55f; m.hits = {a, b}; k.moves.push_back(m); }
	{ WMove m{"rennen", "Heimlauf", 1.35f, 1.5f, 1.8f, 9, 60, 1, 1.f, kWFar | kWGap}; m.turn = 3; m.rush = 17; m.next = "kehrt"; m.chain = .25f; WHit h = hit(WArea::Strip, 1.35f, 1.0f, 0, 0); h.dur = 1.45f; h.half = 3.6f; h.len = 31; WHit b = hit(WArea::Disc, 1.38f, .05f, 1.5f, 14, kWOnBody | kWNoBlock); b.dur = 1.45f; b.r1 = 3.7f; b.off = {1.f, 0}; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"feger", "Beinfeger", .75f, .24f, .85f, 0, 9.5f, 1, .8f, kWNear}; m.turn = .3f; WHit h = hit(WArea::Sector, .75f, .65f, 1, 12, kWOnBody); h.dur = .2f; h.r1 = 9.4f; h.half = 1.1f; h.turn = kPi; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"sog", "Einsaugen", 1.25f, 2.3f, 2.1f, 3, 30, 2, 1.2f, kWOpen | kWGap | kWFar}; m.turn = 2.2f; WHit s = hit(WArea::Sector, 1.25f, .7f, 0, 0, kWOnBody | kWPull); s.dur = 1.95f; s.r1 = 15; s.half = .62f; s.speed = 27; WHit b = hit(WArea::Sector, 3.3f, 1.0f, 1.8f, 12, kWOnBody | kWNoBlock); b.dur = .22f; b.r1 = 7.8f; b.half = .85f; m.hits = {s, b}; k.moves.push_back(m); }
	{ WMove m{"kehrt", "Kehrtwende", 1.0f, 1.25f, 1.7f, 6, 60, 2, .3f, kWChain | kWGap}; m.turn = 6; m.rush = 19; WHit h = hit(WArea::Strip, 1.0f, .75f, 0, 0); h.dur = 1.2f; h.half = 3.6f; h.len = 29; WHit b = hit(WArea::Disc, 1.03f, .05f, 1.4f, 14, kWOnBody | kWNoBlock); b.dur = 1.2f; b.r1 = 3.7f; b.off = {1.f, 0}; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"krallen", "Wurzelgriff", 1.45f, .9f, 1.2f, 0, 26, 2, 1.f}; WHit h = hit(WArea::Strip, 1.45f, 1.2f, 1.3f, 7, kWNoBlock); h.dur = .2f; h.half = .85f; h.len = 21; h.n = 11; h.spread = {kTau / 11, 0}; h.elem = Elem::Thorn; h.build = 18; h.step = .05f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"matte", "Fussmatte", 2.2f, .35f, 1.4f, 0, 34, 2, .9f}; WHit h = hit(WArea::Safe, 2.2f, 2.05f, 1.6f, 7, kWAim | kWNoBlock); h.dur = .3f; h.r0 = 3.2f; h.r1 = 20; h.lift = 4; h.spread = {0, 7.f}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"odem", "Herdodem", 1.3f, 2.5f, 1.3f, 0, 22, 3, 1.3f, kWOpen}; m.turn = 1; WHit h = hit(WArea::Sector, 1.3f, 1.0f, .95f, 6, kWNoBlock | kWOnBody); h.dur = .24f; h.r0 = 2.8f; h.r1 = 17; h.half = .27f; h.turn = 1.25f; h.n = 7; h.step = .33f; h.spread = {-.417f, 0}; h.elem = Elem::Ember; h.build = 16; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"dachstuhl", "Dachstuhlbrand", 1.5f, 3.2f, 1.4f, 0, 30, 3, 1.f}; WHit a = hit(WArea::Wave, 1.5f, 1.1f, 1, 6, kWNoBlock); a.r0 = 3.4f; a.r1 = 22; a.speed = 10; a.lift = .55f; a.n = 3; a.step = 1.3f; a.elem = Elem::Ember; a.build = 18; WHit b = hit(WArea::Disc, 2.5f, 1.15f, 1.1f, 6, kWAim | kWNoBlock); b.dur = .16f; b.r1 = 2.2f; b.n = 3; b.step = 1.3f; m.hits = {a, b}; k.moves.push_back(m); } // brennende Sparren fallen zwischen die Ringe
	{ WMove m{"schuerhaken", "Schürhaken", .95f, .26f, .9f, 0, 7, 1, 0, kWAide}; m.run = 6; m.stop = 2.8f; m.turn = 8; m.rush = 11; WHit h = hit(WArea::Strip, .95f, .6f, .8f, 6); h.dur = .24f; h.half = .8f; h.len = 4.6f; h.elem = Elem::Ember; h.build = 12; m.hits = {h}; k.moves.push_back(m); } // Zug der Herdgeister
	k.aides = {{"Herdgeist", "schuerhaken", 9, .75f, 2.3f, 4.6f, 5.f, 1.7f}}; k.guard = {{2, 0, 3, 1, "Die Tür speit Herdgeister aus. Solange sie glühen, heizen sie das Haus, und keine Klinge kommt durch.", WSeal::All}, {3, -1, 4, 0, "Es hat sich verrammelt. Aber ein Haus muss atmen: Nach dem Hinsetzen, Rennen und Einsaugen steht die Tür offen.", WSeal::Gap, 0, "Vier Bohlen vor der Tür. Warte, bis es ausser Atem ist."}};
	return k;
}
}
const WKit* heimwehKit() { static const WKit k = make(); return &k; }
} // namespace aether
