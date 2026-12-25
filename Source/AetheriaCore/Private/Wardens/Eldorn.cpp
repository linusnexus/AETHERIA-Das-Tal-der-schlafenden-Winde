// Eldorn, der Waldtraeger (Stufe 11, Lichtung im Nebelwald). Ein sechs Meter hoher Hirsch, auf dessen Geweih Laerchen wachsen. Mit jedem Abschnitt wechselt sein Wald die Jahreszeit:
// Sommer, Herbst, Winter. Lehrt Raum lesen: Geweih vorn, Hufe hinten, Wurzeln unter den Fuessen. Wer ihn im Ansturm an den Waldrand lockt, dem verfaengt sich das Geweih.
#include "Wardens.h"

namespace aether {
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push, int flags = 0) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; h.flags = flags; return h; }
void tick(Game& g, WardenFight& w, const WKit& k, float dt) { // x[0] Jahreszeit 0..2, x[1] schon verfangen
	w.x[0] = damp(w.x[0], float(std::min(w.phase, 3) - 1), .9f, dt); const WMove* m = w.move(); if (!m) { w.x[1] = 0; return; }
	if (m->rush > 0 && w.x[1] < 1 && w.t > m->windup + .3f && w.t < m->windup + m->active + .08f && len(flat(w.p - w.home)) > w.R - k.r - .4f) { w.x[1] = 1; w.poise = 0; g.mod.hueter.reel(g, w, yawDir(w.yaw) * -1.f); }
}
bool pick(const Game& g, const WardenFight& w, const WMove& m, float& weight) { // Hinterhufe nur fuer den, der hinten steht, das Geweih nur nach vorn
	if (w.target < 0 || w.target >= int(g.players.size())) return true; const float a = std::fabs(wrapPi(yawOf(flat(g.players[size_t(w.target)].m.p - w.p)) - w.yaw)); const std::string z = m.key;
	if (z == "tritt") { if (a < 1.7f) return false; weight *= 6; } else if (z == "gabel" && a > .7f) return false; return true;
}
WKit make() {
	WKit k; k.id = "eldorn"; k.hp = 330; k.poise = 30; k.r = 1.45f; k.h = 5.2f; k.phases = 3; k.speed = 3.7f; k.turn = 1.9f; k.stand = 6.4f; k.rest = 1.2f; k.wake = 6.4f; k.reel = 5.2f; k.shift = 4.6f; k.down = 9.5f; k.arena = 26; k.tick = tick; k.pick = pick; k.call = "Den moosigen Hügel berühren";
	k.parts = {{{-1.7f, 0, 2.55f}, {.9f, 0, 2.5f}, .95f, 1.f}, {{1.5f, 0, 2.2f}, {1.55f, 0, 2.2f}, .55f, 1.6f /* das Harzherz zwischen den Schultern */}, {{1.7f, 0, 3.3f}, {2.6f, 0, 4.0f}, .55f, 1.15f}, {{1.0f, -.45f, .2f}, {1.1f, -.45f, 1.7f}, .3f, .8f}, {{1.0f, .45f, .2f}, {1.1f, .45f, 1.7f}, .3f, .8f}, {{-1.6f, -.4f, .2f}, {-1.4f, -.4f, 1.7f}, .32f, .8f}, {{-1.6f, .4f, .2f}, {-1.4f, .4f, 1.7f}, .32f, .8f}};
	{ WMove m{"hieb", "Geweihhieb", 1.0f, .26f, .85f, 0, 7.5f, 1, 1.2f}; m.run = 5.5f; m.stop = 4.6f; m.next = "rueck"; m.chain = .6f; WHit h = hit(WArea::Sector, 1.0f, .75f, 1, 9, kWOnBody); h.dur = .22f; h.r1 = 6.8f; h.half = 1.15f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rueck", "Gegenhieb", .60f, .26f, 1.0f, 0, 8, 1, .3f, kWChain}; m.run = 4; m.stop = 4.4f; m.next = "gabel"; m.chain = .4f; WHit h = hit(WArea::Sector, .60f, .55f, 1, 9, kWOnBody); h.dur = .22f; h.r1 = 7.0f; h.half = 1.25f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"gabel", "Geweihgabel", .90f, .22f, 1.15f, 0, 7, 1, .8f}; m.run = 6; m.stop = 4.8f; WHit h = hit(WArea::Strip, .90f, .65f, 1.35f, 7, kWOnBody); h.dur = .18f; h.half = 1.25f; h.len = 7.4f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"tritt", "Hinterhufe", .55f, .18f, .75f, 0, 5, 1, .8f, kWNear}; m.turn = .4f; WHit h = hit(WArea::Sector, .55f, .5f, 1, 13, kWOnBody); h.r1 = 5.0f; h.half = .85f; h.turn = kPi; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"stampfer", "Wurzelschlag", 1.2f, .2f, 1.2f, 0, 9, 1, 1.f, kWNear}; m.run = 3; m.stop = 3.6f; WHit a = hit(WArea::Disc, 1.2f, .85f, 1.5f, 9, kWNoParry); a.off = {2.6f, 0}; a.r1 = 3.3f; WHit b = hit(WArea::Wave, 1.25f, .5f, 1, 6, kWNoBlock); b.off = {2.6f, 0}; b.r0 = 2.4f; b.r1 = 16; b.speed = 9.8f; b.lift = .55f; b.elem = Elem::Thorn; b.build = 12; m.hits = {a, b}; k.moves.push_back(m); }
	{ WMove m{"ansturm", "Ansturm", 1.3f, 1.35f, 1.25f, 7, 45, 1, 1.f, kWFar}; m.turn = 3.2f; m.rush = 19; m.next = "kehre"; m.chain = .3f; WHit h = hit(WArea::Strip, 1.3f, .95f, 0, 0); h.dur = 1.3f; h.half = 1.9f; h.len = 28; WHit b = hit(WArea::Disc, 1.33f, .05f, 1.5f, 13, kWOnBody | kWNoBlock); b.dur = 1.3f; b.r1 = 2.0f; b.off = {.8f, 0}; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"kehre", "Kehrsturm", .95f, 1.1f, 1.3f, 5, 45, 2, .3f, kWChain}; m.turn = 6; m.rush = 21; m.next = "hieb"; m.chain = .4f; WHit h = hit(WArea::Strip, .95f, .7f, 0, 0); h.dur = 1.05f; h.half = 1.9f; h.len = 25; WHit b = hit(WArea::Disc, .98f, .05f, 1.4f, 13, kWOnBody | kWNoBlock); b.dur = 1.05f; b.r1 = 2.0f; b.off = {.8f, 0}; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"wurzeln", "Wurzelgang", 1.0f, 2.3f, .9f, 4, 40, 1, 1.f, kWFar}; WHit h = hit(WArea::Disc, 1.0f, .85f, .9f, 4, kWAim | kWNoBlock); h.r1 = 1.8f; h.n = 6; h.step = .40f; h.spread = {0, .5f}; h.elem = Elem::Thorn; h.build = 14; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"zapfen", "Zapfenschauer", .9f, 1.35f, .8f, 7, 45, 1, .8f, kWFar}; WHit h = hit(WArea::Shot, .9f, .3f, .7f, 4, kWChase); h.n = 8; h.step = .16f; h.speed = 14; h.dur = 2.6f; h.r1 = .42f; h.spread = {.13f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"baumfall", "Baumfall", 1.0f, 2.2f, 1.1f, 3, 30, 1, 1.f}; WHit h = hit(WArea::Strip, 1.75f, 1.35f, 1.5f, 8, kWNoBlock); h.dur = .16f; h.half = 1.25f; h.len = 13; h.n = 3; h.step = .55f; h.spread = {.42f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"laub", "Laubsturm", 1.2f, 2.5f, 1.1f, 0, 24, 2, 1.1f, kWOpen}; m.turn = 1; WHit h = hit(WArea::Sector, 1.2f, .9f, .85f, 6, kWNoBlock); h.dur = .22f; h.r0 = 1.5f; h.r1 = 15; h.half = .30f; h.turn = -1.45f; h.n = 7; h.step = .34f; h.spread = {.483f, 0}; WHit q = h; q.flags |= kWOnBody; m.hits = {q}; k.moves.push_back(m); }
	{ WMove m{"kaefig", "Wurzelkreis", 2.0f, .3f, 1.4f, 0, 30, 2, .9f}; WHit h = hit(WArea::Safe, 2.0f, 1.9f, 1.5f, 6, kWAim | kWNoBlock); h.dur = .28f; h.r0 = 3.2f; h.r1 = 18; h.lift = 3.2f; h.spread = {0, 6.4f}; h.elem = Elem::Thorn; h.build = 18; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rudel", "Nebelrudel", 1.5f, 3.0f, 1.2f, 4, 45, 3, 1.2f, kWOpen}; WHit h = hit(WArea::Strip, 1.7f, 1.2f, 1.1f, 9, kWNoBlock); h.dur = .7f; h.half = 1.15f; h.len = 34; h.n = 5; h.step = .55f; h.spread = {.30f, 0}; h.elem = Elem::Frost; h.build = 16; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"frost", "Wintergang", 1.3f, 3.0f, 1.4f, 0, 14, 3, 1.f}; WHit a = hit(WArea::Wave, 1.3f, 1.0f, 1, 6, kWNoBlock); a.off = {2.6f, 0}; a.r0 = 1.8f; a.r1 = 19; a.speed = 10.5f; a.lift = .55f; a.n = 3; a.step = 1.25f; a.elem = Elem::Frost; a.build = 22; m.hits = {a}; k.moves.push_back(m); }
	{ WMove m{"biss", "Reifbiss", .95f, .26f, .85f, 0, 8.5f, 1, 0, kWAide}; m.run = 7.5f; m.stop = 3.4f; m.turn = 8; m.rush = 15; WHit h = hit(WArea::Strip, .95f, .6f, .8f, 6); h.dur = .24f; h.half = .75f; h.len = 4.9f; h.elem = Elem::Frost; h.build = 12; m.hits = {h}; k.moves.push_back(m); } // Zug der Reifwoelfe
	k.aides = {{"Reifwolf", "biss", 9, .55f, 1.35f, 5.6f, 5.4f, 1.7f}}; k.guard = {{2, 0, 2, 1, "Zwei Reifwölfe treten aus dem Dunst. Solange sie leben, schützt der Wald seinen Träger."}, {3, 0, 3, 1, "Der Winter ruft sein Rudel."}};
	return k;
}
}
const WKit* eldornKit() { static WKit k = make(); /* die Pruefung der Schutzarten wechselt hier die Art aus */ return &k; }
} // namespace aether
