// Mahlgast, der vergessene Muehlstein (Stufe 5, Nordwestpass). Ein Laeuferstein mit Armen aus Balken und Seil, im Auge des Steins brennt eine Laterne.
// Lehrt Ausweichen: jeder Zug hat ein breites Zeichen und genau eine gute Antwort. Wer ihn rollend an die Felswand lockt, bricht seine Haltung.
#include "Wardens.h"

namespace aether {
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; return h; }
void tick(Game& g, WardenFight& w, const WKit& k, float dt) {
	w.x[0] = damp(w.x[0], w.phase >= 2 ? 1.f : 0.f, 1.5f, dt); // Glut im Stein
	if (w.act("rollen") && w.x[1] < 1 && w.t > k.moves[size_t(w.mv)].windup + k.moves[size_t(w.mv)].active && w.t < k.moves[size_t(w.mv)].windup + k.moves[size_t(w.mv)].active + .05f && len(flat(w.p - w.home)) > w.R - k.r - .3f) { w.x[1] = 1; w.poise = 0; g.mod.hueter.reel(g, w, yawDir(w.yaw) * -1.f); } if (w.st != WSt::Act) w.x[1] = 0;
}
WKit make() {
	WKit k; k.id = "mahlgast"; k.hp = 255; k.poise = 24; k.r = 1.55f; k.h = 4.1f; k.phases = 3; k.speed = 2.7f; k.turn = 2.f; k.stand = 4.6f; k.rest = 1.35f; k.wake = 5.2f; k.reel = 5.4f; k.shift = 3.8f; k.down = 7.5f; k.arena = 22; k.tick = tick; k.call = "Den vergessenen Mühlstein berühren";
	k.parts = {{{0, 0, 1.5f}, {0, 0, 2.7f}, 1.55f, 1.f}, {{1.35f, 0, 2.05f}, {1.5f, 0, 2.05f}, .5f, 1.5f /* das Auge mit der Laterne */}};
	{ WMove m{"wisch", "Balkenhieb", .95f, .22f, .95f, 0, 6.5f, 1, 1.2f}; m.run = 5; m.stop = 3.6f; m.next = "rueck"; m.chain = .7f; WHit h = hit(WArea::Sector, .95f, .7f, 1, 8); h.dur = .2f; h.r1 = 5.4f; h.half = 1.25f; h.flags = kWOnBody; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rueck", "Rückhieb", .62f, .22f, 1.05f, 0, 7, 1, .3f, kWChain}; m.run = 4; m.stop = 3.4f; m.next = "stampf"; m.chain = .45f; WHit h = hit(WArea::Sector, .62f, .55f, 1, 8); h.dur = .2f; h.r1 = 5.7f; h.half = 1.45f; h.flags = kWOnBody; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"stampf", "Steinfall", 1.25f, .2f, 1.3f, 3, 15, 1, 1.f, kWFar}; m.leap = 5.5f; m.next = "wisch"; m.chain = .3f; WHit a = hit(WArea::Disc, 1.25f, .8f, 1.5f, 9); a.r1 = 3.5f; a.flags = kWAim | kWNoParry; WHit b = hit(WArea::Wave, 1.3f, .5f, 1, 6); b.r0 = 2.5f; b.r1 = 15; b.speed = 10.5f; b.lift = .55f; b.flags = kWAim | kWNoBlock; m.hits = {a, b}; k.moves.push_back(m); }
	{ WMove m{"rollen", "Rollender Stein", 1.15f, 1.7f, 1.3f, 5, 40, 1, 1.f, kWFar}; m.turn = 3.4f; m.rush = 15.5f; WHit h = hit(WArea::Strip, 1.15f, .85f, 0, 0); h.dur = 1.6f; h.half = 2.05f; h.len = 28; WHit b = hit(WArea::Disc, 1.2f, .05f, 1.5f, 12); b.dur = 1.65f; b.r1 = 1.85f; b.flags = kWOnBody | kWNoBlock; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"koerner", "Kornsäcke", .85f, 1.f, .8f, 6, 40, 1, .8f}; WHit h = hit(WArea::Shot, .85f, .3f, .8f, 5); h.n = 4; h.step = .26f; h.speed = 15; h.dur = 2.4f; h.r1 = .5f; h.spread = {.09f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"stoss", "Staubstoss", .6f, .15f, .8f, 0, 4.5f, 1, .8f, kWNear}; WHit h = hit(WArea::Disc, .6f, .55f, .6f, 13); h.r1 = 4.3f; h.flags = kWOnBody | kWNoParry; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"mahlen", "Mahlwerk", 1.3f, 2.5f, 1.4f, 0, 9, 2, 1.1f, kWOpen}; WHit h = hit(WArea::Disc, 1.3f, 1.1f, 1, 9); h.dur = 2.4f; h.r1 = 4.5f; h.speed = 11; h.flags = kWOnBody | kWNoBlock | kWAgain | kWPull; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"mahlgang", "Grosser Mahlgang", 1.75f, .3f, 1.5f, 0, 14, 2, .9f}; WHit h = hit(WArea::Safe, 1.75f, 1.5f, 1.5f, 6); h.dur = .25f; h.r0 = 4.2f; h.r1 = 17; h.lift = 3.2f; h.flags = kWNoBlock; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"steinschlag", "Steinschlag", .9f, 2.9f, .9f, 4, 40, 2, 1.f}; WHit h = hit(WArea::Disc, 1.7f, .95f, 1, 7); h.r1 = 2.3f; h.n = 5; h.step = .46f; h.spread = {0, 1.2f}; h.flags = kWAim | kWNoBlock; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"kehre", "Kehrtrolle", .85f, 1.1f, 1.2f, 5, 40, 3, 1.3f, kWOpen}; m.turn = 6; m.rush = 17; m.next = "kehre2"; m.chain = 1; WHit h = hit(WArea::Strip, .85f, .65f, 0, 0); h.dur = 1.05f; h.half = 2.05f; h.len = 21; WHit b = hit(WArea::Disc, .9f, .05f, 1.2f, 12); b.dur = 1.05f; b.r1 = 1.85f; b.flags = kWOnBody | kWNoBlock; m.hits = {h, b}; k.moves.push_back(m); m.key = "kehre2"; m.tags = kWChain; m.next = "stampf"; m.chain = .8f; k.moves.push_back(m); }
	{ WMove m{"glutgang", "Glühender Mahlgang", 1.5f, 2.6f, 1.5f, 0, 14, 3, 1.f}; WHit a = hit(WArea::Wave, 1.5f, 1.2f, 1, 6); a.r0 = 1.5f; a.r1 = 18; a.speed = 9.5f; a.lift = .55f; a.n = 3; a.step = .85f; a.flags = kWNoBlock; a.elem = Elem::Ember; a.build = 20; m.hits = {a}; k.moves.push_back(m); }
	return k;
}
}
const WKit* mahlgastKit() { static const WKit k = make(); return &k; }
} // namespace aether
