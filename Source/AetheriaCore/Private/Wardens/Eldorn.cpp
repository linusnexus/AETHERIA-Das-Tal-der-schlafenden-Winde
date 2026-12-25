// Eldorn, der Waldtraeger (Stufe 11, Lichtung im Nebelwald). Ein verfaulter Waldgott, dreizehn Meter hoch: zwei Beine, tief gebueckt, die Arme bis zum Boden, ein gesprungener Schaedel, auf dessen Geweih ein toter Wald steht.
// Mit jedem Abschnitt wechselt sein Wald die Jahreszeit: Faeulnis, Brand, Winter. Lehrt Raum lesen: Geweih und Krallen vorn, der Handruecken hinten, Wurzeln unter den Fuessen. Wer ihn im Ansturm an den Waldrand lockt, dem verfaengt sich das Geweih.
// Schutz: im Herbst Reifgaenger, die man erschlaegt. Im Winter Wurzelstoecke, aus denen ihm der Wald neues Harz pumpt: keine Klinge schneidet sie, nur er selbst kann sie zerstampfen.
#include "Wardens.h"

namespace aether {
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push, int flags = 0) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; h.flags = flags; return h; }
void tick(Game& g, WardenFight& w, const WKit& k, float dt) { // x[0] Jahreszeit 0..2, x[1] schon verfangen
	w.x[0] = damp(w.x[0], float(std::min(w.phase, 3) - 1), .9f, dt); const WMove* m = w.move(); if (!m) { w.x[1] = 0; return; }
	if (m->rush > 0 && w.x[1] < 1 && w.t > m->windup + .3f && w.t < m->windup + m->active + .08f && len(flat(w.p - w.home)) > w.R - k.r - .4f) { w.x[1] = 1; w.poise = 0; g.mod.hueter.reel(g, w, yawDir(w.yaw) * -1.f); }
}
bool pick(const Game& g, const WardenFight& w, const WMove& m, float& weight) { // der Handruecken nur fuer den, der hinten steht, die Gabel nur nach vorn; solange die Wurzelstoecke stehen, tobt er, statt den Boden zu frieren
	const std::string z = m.key; if (w.warded() && w.art() == WSeal::Lure) { if (z == "frost") return false; if (z == "ansturm" || z == "kehre") weight *= 2.6f; if (z == "stampfer" || z == "baumfall" || z == "gabel") weight *= 1.8f; }
	if (w.target < 0 || w.target >= int(g.players.size())) return true; const float a = std::fabs(wrapPi(yawOf(flat(g.players[size_t(w.target)].m.p - w.p)) - w.yaw));
	if (z == "tritt") { if (a < 1.7f) return false; weight *= 6; } else if (z == "gabel" && a > .7f) return false; return true;
}
WKit make() {
	WKit k; k.id = "eldorn"; k.hp = 255; k.poise = 30; k.r = 2.2f; k.h = 11; k.phases = 3; k.speed = 4.1f; k.turn = 1.8f; k.stand = 8.6f; k.rest = 1.2f; k.wake = 7.4f; k.reel = 5.6f; k.shift = 5.4f; k.down = 9.5f; k.arena = 26; k.tick = tick; k.pick = pick; k.call = "Den moosigen Hügel berühren";
	k.parts = {{{-.7f, 0, 5.2f}, {1.3f, 0, 7.6f}, 1.5f, 1.f}, {{2.3f, 0, 5.2f}, {2.5f, 0, 6.2f}, .95f, 1.6f /* der Herzstein im offenen Brustkorb */}, {{3.6f, 0, 6.4f}, {5.5f, 0, 5.0f}, .8f, 1.25f}, {{1.6f, -2.3f, 7.2f}, {2.0f, -3.2f, 4.0f}, .6f, 1.f}, {{2.0f, -3.2f, 4.0f}, {3.1f, -2.7f, .3f}, .65f, 1.f}, {{1.6f, 2.3f, 7.2f}, {2.0f, 3.2f, 4.0f}, .6f, 1.f}, {{2.0f, 3.2f, 4.0f}, {3.1f, 2.7f, .3f}, .65f, 1.f}, {{-.9f, -1.0f, 4.8f}, {-1.0f, -1.5f, .3f}, .6f, 1.f}, {{-.9f, 1.0f, 4.8f}, {-1.0f, 1.5f, .3f}, .6f, 1.f}};
	{ WMove m{"hieb", "Geweihhieb", 1.05f, .28f, .85f, 0, 10.5f, 1, 1.2f}; m.run = 7; m.stop = 6.6f; m.next = "rueck"; m.chain = .6f; WHit h = hit(WArea::Sector, 1.05f, .8f, 1, 10, kWOnBody); h.dur = .24f; h.r1 = 9.4f; h.half = 1.15f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rueck", "Krallenhieb", .64f, .28f, 1.0f, 0, 11, 1, .3f, kWChain}; m.run = 5; m.stop = 6.2f; m.next = "gabel"; m.chain = .4f; WHit h = hit(WArea::Sector, .64f, .58f, 1, 10, kWOnBody); h.dur = .24f; h.r1 = 9.8f; h.half = 1.25f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"gabel", "Geweihgabel", .95f, .22f, 1.2f, 0, 10, 1, .8f}; m.run = 7; m.stop = 7.f; WHit h = hit(WArea::Strip, .95f, .7f, 1.35f, 8, kWOnBody); h.dur = .2f; h.half = 1.7f; h.len = 10.8f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"tritt", "Handrücken", .62f, .2f, .85f, 0, 8, 1, .8f, kWNear}; m.turn = .4f; WHit h = hit(WArea::Sector, .62f, .56f, 1, 14, kWOnBody); h.r1 = 8.0f; h.half = .95f; h.turn = kPi; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"stampfer", "Wurzelschlag", 1.65f, .2f, 1.3f, 0, 12, 1, 1.f, kWNear}; m.run = 3.4f; m.stop = 5.4f; WHit a = hit(WArea::Disc, 1.65f, .95f, 1.5f, 10, kWNoParry); a.off = {4.6f, 0}; a.r1 = 4.2f; WHit b = hit(WArea::Wave, 1.7f, .5f, 1, 6, kWNoBlock | kWSoft); b.off = {4.6f, 0}; b.r0 = 3.2f; b.r1 = 19; b.speed = 10.2f; b.lift = .55f; b.elem = Elem::Thorn; b.build = 12; m.hits = {a, b}; k.moves.push_back(m); }
	{ WMove m{"ansturm", "Ansturm", 1.35f, 1.3f, 1.3f, 9, 45, 1, 1.f, kWFar}; m.turn = 3.2f; m.rush = 20; m.next = "kehre"; m.chain = .3f; WHit h = hit(WArea::Strip, 1.35f, 1.0f, 0, 0); h.dur = 1.25f; h.half = 2.7f; h.len = 30; WHit b = hit(WArea::Disc, 1.38f, .05f, 1.5f, 14, kWOnBody | kWNoBlock); b.dur = 1.25f; b.r1 = 2.8f; b.off = {1.6f, 0}; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"kehre", "Kehrsturm", 1.0f, 1.05f, 1.35f, 7, 45, 2, .3f, kWChain}; m.turn = 6; m.rush = 22; m.next = "hieb"; m.chain = .4f; WHit h = hit(WArea::Strip, 1.0f, .75f, 0, 0); h.dur = 1.0f; h.half = 2.7f; h.len = 27; WHit b = hit(WArea::Disc, 1.03f, .05f, 1.4f, 14, kWOnBody | kWNoBlock); b.dur = 1.0f; b.r1 = 2.8f; b.off = {1.6f, 0}; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"wurzeln", "Wurzelgang", 1.1f, 2.6f, 1.0f, 5, 40, 1, 1.f, kWFar}; WHit h = hit(WArea::Disc, 1.1f, .85f, .9f, 4, kWAim | kWNoBlock); h.r1 = 2.1f; h.n = 6; h.step = .44f; h.spread = {0, .5f}; h.elem = Elem::Thorn; h.build = 14; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"zapfen", "Zapfenschauer", 1.0f, 1.5f, .8f, 9, 45, 1, .8f, kWFar}; WHit h = hit(WArea::Shot, 1.0f, .3f, .7f, 4, kWChase); h.n = 9; h.step = .16f; h.speed = 15; h.dur = 2.6f; h.r1 = .5f; h.spread = {.13f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"baumfall", "Baumfall", 1.1f, 2.2f, 1.1f, 4, 30, 1, 1.f}; WHit h = hit(WArea::Strip, 1.85f, 1.35f, 1.5f, 8, kWNoBlock); h.dur = .16f; h.half = 1.4f; h.len = 15; h.n = 3; h.step = .55f; h.spread = {.42f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"laub", "Faulatem", 1.35f, 2.5f, 1.2f, 0, 24, 2, 1.1f, kWOpen}; m.turn = 1; WHit h = hit(WArea::Sector, 1.35f, 1.0f, .85f, 6, kWNoBlock); h.dur = .22f; h.r0 = 2.2f; h.r1 = 17; h.half = .30f; h.turn = -1.45f; h.n = 7; h.step = .34f; h.spread = {.483f, 0}; WHit q = h; q.flags |= kWOnBody; m.hits = {q}; k.moves.push_back(m); }
	{ WMove m{"kaefig", "Wurzelkreis", 2.1f, .3f, 1.5f, 0, 30, 2, .9f}; WHit h = hit(WArea::Safe, 2.1f, 1.95f, 1.5f, 6, kWAim | kWNoBlock); h.dur = .28f; h.r0 = 3.4f; h.r1 = 19; h.lift = 3.2f; h.spread = {0, 7.6f}; h.elem = Elem::Thorn; h.build = 18; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rudel", "Nebeljagd", 1.6f, 3.0f, 1.2f, 4, 45, 3, 1.2f, kWOpen}; WHit h = hit(WArea::Strip, 1.8f, 1.2f, 1.1f, 9, kWNoBlock | kWSoft); h.dur = .7f; h.half = 1.4f; h.len = 34; h.n = 5; h.step = .55f; h.spread = {.30f, 0}; h.elem = Elem::Frost; h.build = 16; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"frost", "Wintergang", 1.4f, 3.0f, 1.5f, 0, 16, 3, 1.f}; WHit a = hit(WArea::Wave, 1.4f, 1.1f, 1, 6, kWNoBlock | kWSoft); a.off = {4.4f, 0}; a.r0 = 2.2f; a.r1 = 21; a.speed = 11; a.lift = .55f; a.n = 3; a.step = 1.25f; a.elem = Elem::Frost; a.build = 22; m.hits = {a}; k.moves.push_back(m); }
	{ WMove m{"biss", "Reifbiss", .95f, .26f, .85f, 0, 8.5f, 1, 0, kWAide}; m.run = 7.5f; m.stop = 3.4f; m.turn = 8; m.rush = 15; WHit h = hit(WArea::Strip, .95f, .6f, .8f, 6); h.dur = .24f; h.half = .8f; h.len = 4.9f; h.elem = Elem::Frost; h.build = 12; m.hits = {h}; k.moves.push_back(m); } // Zug der Reifgaenger
	{ WMove m{"peitsche", "Wurzelpeitsche", 1.1f, .2f, 1.4f, 0, 5, 1, 0, kWAide}; WHit h = hit(WArea::Ring, 1.1f, .9f, .5f, 7); h.r0 = 1.3f; h.r1 = 3.6f; h.lift = .8f; h.elem = Elem::Thorn; h.build = 8; m.hits = {h}; k.moves.push_back(m); } // Zug der Wurzelstoecke: wer davor stehen bleibt, muss springen
	k.aides = {{"Reifgänger", "biss", 9, .7f, 1.8f, 5.6f, 5.4f, 1.7f}, {"Wurzelstock", "peitsche", 1, 1.1f, 3.0f, 0, 0, 3.4f}};
	k.guard = {{2, 0, 2, 1, "Zwei Reifgänger kriechen aus dem Dunst. Solange sie leben, schützt der Wald seinen Träger."}, {3, 1, 3, 0, "Drei Wurzelstöcke pumpen ihm neues Harz ins Herz. Keine Klinge schneidet sie.", WSeal::Lure, 0, "Alles prallt ab. Die Wurzelstöcke halten nur einem nicht stand: ihm selbst."}};
	return k;
}
}
const WKit* eldornKit() { static WKit k = make(); /* die Pruefung der Schutzarten wechselt hier die Art aus */ return &k; }
} // namespace aether
