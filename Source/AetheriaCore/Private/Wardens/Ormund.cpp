// Ormund, der Gloeckner der Ebbe (Stufe 16, Glockenbank). Ein ertrunkener Riese, durch dessen Ruecken und Schulter ein versunkener Glockenturm gewachsen ist, sechzehn Meter bis zur Turmspitze.
// Rechts eine Zange aus Wrack und Anker, links eine Kette mit einer zweiten Glocke. 1 Er schleppt sich, der Turm steht. 2 Zange und Turm decken ihn vorn, hinten liegt das Rueckgrat offen (Back). Wer dort trifft, bekommt die Glocke ueber die Schulter.
// 3 Vier ertrunkene Gloeckner laeuten Ton fuer Ton (Order). Verstummt einer, antwortet die grosse Glocke. 4 Der Turm zerbricht, er richtet sich zum ersten Mal ganz auf und kennt keine Pause mehr.
#include "Wardens.h"

namespace aether {
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push, int flags = 0) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; h.flags = flags; return h; }
void tick(Game& g, WardenFight& w, const WKit& k, float dt) { // x[0] Verfall 0..3, x[1] Risse oder Toene beim letzten Blick, x[2] der wievielte Ton gerade verstummt ist
	w.x[0] = damp(w.x[0], float(std::min(w.phase, 4) - 1), 2.4f, dt); if (w.phase >= 4 && w.st == WSt::Idle) w.rest = std::min(w.rest, .75f); // aufgerichtet kennt er keine Pause
	const float jetzt = !w.warded() ? 0.f : w.art() == WSeal::Back ? float(w.need) : w.art() == WSeal::Order ? float(w.guards()) : 0.f; if (jetzt >= w.x[1] || jetzt <= 0) { w.x[1] = jetzt; return; }
	const WMove* m = w.move(); if (w.st == WSt::Idle || (m && w.t > m->windup + m->active)) { w.x[1] = jetzt; w.x[2] = float(4 - int(jetzt)); g.mod.hueter.act(g, w, k.move(w.art() == WSeal::Back ? "peitsche" : "antwort")); } // sobald er frei ist, kommt die Antwort
}
bool pick(const Game& g, const WardenFight& w, const WMove& m, float& weight) { // ohne Turm rammt keiner; die Kette ueber die Schulter trifft nur, wer hinten steht
	const std::string z = m.key; if (w.phase >= 4 && (z == "ramme" || z == "kippt" || z == "gelaeut")) return false; if (w.art() == WSeal::Back && w.warded() && z == "wuehlt") return false; if (w.phase >= 4 && z == "hieb") weight *= 1.4f;
	if (w.target < 0 || w.target >= int(g.players.size())) return true; const float a = std::fabs(wrapPi(yawOf(flat(g.players[size_t(w.target)].m.p - w.p)) - w.yaw));
	if (z == "peitsche") { if (a < 1.8f) return false; weight *= 6; } else if (z == "schnapp" && a > .8f) return false; return true;
}
WKit make() {
	WKit k; k.id = "ormund"; k.hp = 250; k.poise = 34; k.r = 2.9f; k.h = 15; k.phases = 4; k.speed = 3.2f; k.turn = 1.7f; k.stand = 7.4f; k.rest = 1.15f; k.wake = 8.4f; k.reel = 5.6f; k.shift = 6.0f; k.down = 10.5f; k.arena = 28; k.tick = tick; k.pick = pick; k.call = "Die alte Glocke anschlagen";
	k.parts = {{{-.9f, 0, 4.4f}, {1.2f, 0, 7.2f}, 1.9f, 1.f}, {{3.2f, 0, 6.6f}, {4.2f, 0, 5.4f}, 1.1f, 1.4f /* Schaedel */}, {{-1.9f, 0, 4.2f}, {-1.6f, 0, 6.6f}, 1.0f, 1.4f /* offenes Rueckgrat */}, {{-1.0f, 1.3f, 0}, {-.9f, 1.2f, 3.6f}, .85f, .85f}, {{-1.0f, -1.3f, 0}, {-.9f, -1.2f, 3.6f}, .85f, .85f}, {{4.6f, 3.2f, 1.2f}, {2.2f, 3.6f, 5.0f}, 1.0f, .7f /* Zangenarm */}, {{-1.2f, .5f, 8.4f}, {-2.6f, 1.1f, 14.f}, 1.7f, .6f /* Turm */}};
	{ WMove m{"hieb", "Zangenhieb", 1.20f, .30f, .95f, 0, 10.5f, 1, 1.2f}; m.run = 5.5f; m.stop = 6.4f; m.next = "rueckhand"; m.chain = .55f; WHit h = hit(WArea::Sector, 1.20f, 1.0f, 1.2f, 11, kWOnBody); h.dur = .24f; h.r1 = 10.4f; h.half = 1.15f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rueckhand", "Rückhand", .80f, .28f, 1.15f, 0, 11.5f, 1, .3f, kWChain}; m.run = 4; m.stop = 6.0f; m.next = "ramme"; m.chain = .3f; WHit h = hit(WArea::Sector, .80f, .74f, 1.1f, 11, kWOnBody); h.dur = .24f; h.r1 = 10.4f; h.half = 1.2f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"schnapp", "Zuschnappen", 1.85f, .20f, 1.55f, 0, 12.5f, 1, .9f, kWGap}; m.run = 3.5f; m.stop = 6.8f; m.turn = 2.6f; WHit h = hit(WArea::Strip, 1.85f, 1.05f, 1.9f, 14, kWNoBlock | kWOnBody); h.dur = .18f; h.half = 1.8f; h.len = 11.2f; m.hits = {h}; k.moves.push_back(m); } // die Zange steht lange offen, dann beisst der Bug zu
	{ WMove m{"kreis", "Glockenflegel", 1.30f, 2.2f, 1.3f, 0, 9, 1, .9f, kWNear}; m.run = 3.5f; m.stop = 4.5f; WHit h = hit(WArea::Ring, 1.30f, .95f, .85f, 10, kWOnBody | kWNoBlock); h.r0 = 3.4f; h.r1 = 10.2f; h.lift = .55f; h.n = 3; h.step = .95f; h.dur = .12f; m.hits = {h}; k.moves.push_back(m); } // dreimal kommt die Kette herum: springen, oder dicht an den Leib
	{ WMove m{"ramme", "Turm rammt", 1.60f, .25f, 1.8f, 4, 17, 1, 1.f, kWGap}; m.run = 3; m.stop = 9; m.turn = 2.2f; WHit h = hit(WArea::Strip, 1.60f, 1.05f, 1.6f, 12, kWNoBlock); h.dur = .2f; h.half = 2.4f; h.len = 16.5f; WHit s = hit(WArea::Wave, 1.65f, .5f, .8f, 6, kWNoBlock); s.off = {12.5f, 0}; s.r0 = 2.2f; s.r1 = 13; s.speed = 10; s.lift = .55f; m.hits = {h, s}; k.moves.push_back(m); }
	{ WMove m{"glocke", "Glockenschlag", 1.40f, 2.3f, 1.2f, 0, 24, 1, 1.f}; WHit h = hit(WArea::Wave, 1.40f, .85f, .95f, 7, kWNoBlock); h.r0 = 2.6f; h.r1 = 25; h.speed = 10.5f; h.lift = .55f; h.n = 3; h.step = .95f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"wuehlt", "Unter der Ebbe", 2.7f, .30f, 1.45f, 8, 45, 1, 1.1f, kWFar}; m.turn = 5; m.leap = .01f; WHit h = hit(WArea::Disc, 2.7f, 1.0f, 1.7f, 13, kWAim | kWNoBlock); h.dur = .22f; h.r1 = 5.2f; WHit s = hit(WArea::Ring, 3.05f, .8f, .8f, 7, kWLast | kWNoBlock); s.r0 = 5.2f; s.r1 = 10.f; s.lift = .55f; m.hits = {h, s}; k.moves.push_back(m); }
	{ WMove m{"atem", "Ertrunkener Atem", 1.05f, 1.7f, .9f, 7, 45, 1, .9f, kWFar}; WHit h = hit(WArea::Shot, 1.05f, .3f, .65f, 4, kWChase); h.n = 9; h.step = .18f; h.speed = 12.5f; h.dur = 3.0f; h.r1 = .60f; h.spread = {.17f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"peitsche", "Glocke über die Schulter", .85f, .22f, 1.05f, 0, 11, 2, .9f, kWNear}; m.turn = .3f; WHit h = hit(WArea::Sector, .85f, .80f, 1.0f, 12, kWOnBody); h.r1 = 9.6f; h.half = .95f; h.turn = kPi; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"flut", "Springflut", 2.4f, .5f, 1.5f, 0, 40, 2, 1.f, kWOpen}; WHit h = hit(WArea::Safe, 2.4f, 2.2f, 1.6f, 9, kWAim | kWNoBlock); h.dur = .34f; h.r0 = 3.4f; h.r1 = 24; h.lift = 3.4f; h.spread = {0, 6.6f}; m.hits = {h}; k.moves.push_back(m); } // nur die Sandbank bleibt trocken
	{ WMove m{"kippt", "Turm kippt", 1.55f, 2.0f, 1.8f, 0, 18, 3, 1.1f, kWOpen | kWGap}; m.turn = 2; m.run = 4; m.stop = 5; WHit a = hit(WArea::Strip, 1.55f, 1.05f, 1.6f, 11, kWNoBlock); a.dur = .18f; a.half = 2.4f; a.len = 15.5f; a.turn = 1.05f; WHit b = a; b.at = 2.40f; b.warn = .95f; b.turn = -1.05f; WHit c = a; c.at = 3.30f; c.warn = 1.0f; c.turn = 0; m.hits = {a, b, c}; k.moves.push_back(m); }
	{ WMove m{"gelaeut", "Totengeläut", 1.6f, 2.9f, 1.3f, 0, 26, 3, 1.f}; m.turn = .8f; WHit h = hit(WArea::Sector, 1.6f, 1.05f, 1.0f, 8, kWNoBlock); h.dur = .2f; h.r0 = 1.f; h.r1 = 22; h.half = .27f; h.n = 6; h.step = .52f; h.spread = {kTau / 6, 0}; h.turn = kPi / 6; WHit q = h; q.turn = 0; q.at = 3.05f; q.n = 3; q.spread = {kTau / 3, 0}; m.hits = {h, q}; k.moves.push_back(m); }
	{ WMove m{"antwort", "Antwort der Glocke", .95f, .5f, .7f, 0, 30, 3, .5f, kWChain}; WHit h = hit(WArea::Wave, .95f, .75f, .9f, 7, kWNoBlock); h.r0 = 2.6f; h.r1 = 24; h.speed = 11; h.lift = .55f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"sturm", "Sturmgeläut", 1.10f, 1.80f, 1.1f, 3, 24, 4, 1.7f, kWOpen}; m.run = 6; m.stop = 7; m.turn = 5; m.next = "hieb"; m.chain = .45f; WHit h = hit(WArea::Disc, 1.10f, .85f, 1.45f, 11, kWAim | kWNoBlock); h.r1 = 3.6f; h.n = 3; h.step = .80f; WHit s = hit(WArea::Wave, 2.77f, .6f, .8f, 6, kWLast | kWNoBlock); s.r0 = 3; s.r1 = 13; s.speed = 10; s.lift = .55f; m.hits = {h, s}; k.moves.push_back(m); } // aufgerichtet schlaegt er dreimal mit der Glocke zu
	{ WMove m{"sprung", "Letzte Flut", 1.45f, .28f, 1.4f, 5, 26, 4, 1.3f, kWFar | kWGap}; m.leap = 8; m.turn = 5; WHit h = hit(WArea::Disc, 1.45f, 1.05f, 1.7f, 13, kWAim | kWNoBlock); h.dur = .2f; h.r1 = 5.6f; WHit s = hit(WArea::Wave, 1.62f, .6f, .85f, 7, kWLast | kWNoBlock); s.r0 = 5; s.r1 = 19; s.speed = 12; s.lift = .55f; m.hits = {h, s}; k.moves.push_back(m); }
	{ WMove m{"bimmel", "Handglocke", 1.05f, .25f, .95f, 0, 6.5f, 1, 0, kWAide}; m.run = 5.2f; m.stop = 2.4f; m.turn = 8; WHit h = hit(WArea::Disc, 1.05f, .80f, .75f, 7, kWOnBody); h.r1 = 3.4f; m.hits = {h}; k.moves.push_back(m); } // Zug der ertrunkenen Gloeckner
	k.aides = {{"Ertrunkener Glöckner", "bimmel", 8, .75f, 3.1f, 4.8f, 3.6f, 1.9f}};
	k.guard = {{2, -1, 3, 1, "Ormund schiebt Zange und Turm vor sich. In seinem Rücken klafft das Rückgrat.", WSeal::Back, 0, "Mauer, Anker und Muschel. Hinten steht er offen, dort leuchtet es zwischen den Wirbeln."},
		{3, 0, 4, 0, "Vier Glöckner, die mit ihm untergingen, steigen aus dem Schlick. Jeder hat einen Ton.", WSeal::Order, 0, "Nur wer gerade läutet, ist zu treffen. Hör hin."}};
	return k;
}
}
const WKit* ormundKit() { static const WKit k = make(); return &k; }
} // namespace aether
