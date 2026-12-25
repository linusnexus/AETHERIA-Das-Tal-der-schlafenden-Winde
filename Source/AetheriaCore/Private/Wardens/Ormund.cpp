// Ormund, der Gloeckner der Ebbe (Stufe 16, Glockenbank). Ein Einsiedlerkrebs, der einen ertrunkenen Glockenturm als Schale traegt, fuenfzehn Meter bis zur Turmspitze.
// 1 Der Turm steht. 2 Er haelt Tor und Mauer vor sich, hinten quillt der weiche Leib aus der Bresche (Back). Wer dort trifft, bekommt den Hinterleib zu spueren.
// 3 Vier Gloecknerkrebse laeuten Ton fuer Ton (Order). Verstummt einer, antwortet die grosse Glocke. 4 Der Turm zerspringt: der nackte Leib kaempft weiter, die Glocke am Schwanz.
#include "Wardens.h"

namespace aether {
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push, int flags = 0) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; h.flags = flags; return h; }
void tick(Game& g, WardenFight& w, const WKit& k, float dt) { // x[0] Verfall 0..3, x[1] Risse oder Toene beim letzten Blick, x[2] der wievielte Ton gerade verstummt ist
	w.x[0] = damp(w.x[0], float(std::min(w.phase, 4) - 1), 2.4f, dt); if (w.phase >= 4 && w.st == WSt::Idle) w.rest = std::min(w.rest, .75f); // nackt kennt er keine Pause
	const float jetzt = !w.warded() ? 0.f : w.art() == WSeal::Back ? float(w.need) : w.art() == WSeal::Order ? float(w.guards()) : 0.f; if (jetzt >= w.x[1] || jetzt <= 0) { w.x[1] = jetzt; return; }
	const WMove* m = w.move(); if (w.st == WSt::Idle || (m && w.t > m->windup + m->active)) { w.x[1] = jetzt; w.x[2] = float(4 - int(jetzt)); g.mod.hueter.act(g, w, k.move(w.art() == WSeal::Back ? "heck" : "antwort")); } // sobald er frei ist, kommt die Antwort
}
bool pick(const Game& g, const WardenFight& w, const WMove& m, float& weight) { // ohne Turm rammt keiner; der Hinterleib trifft nur, wer hinten steht
	const std::string z = m.key; if (w.phase >= 4 && (z == "ramme" || z == "kippt" || z == "gelaeut" || z == "stelzen")) return false; if (w.art() == WSeal::Back && w.warded() && z == "wuehlt") return false; if (w.phase >= 4 && z == "hieb") weight *= 1.4f;
	if (w.target < 0 || w.target >= int(g.players.size())) return true; const float a = std::fabs(wrapPi(yawOf(flat(g.players[size_t(w.target)].m.p - w.p)) - w.yaw));
	if (z == "heck") { if (a < 1.8f) return false; weight *= 6; } else if ((z == "zange" || z == "schnapp") && a > .8f) return false; return true;
}
WKit make() {
	WKit k; k.id = "ormund"; k.hp = 250; k.poise = 34; k.r = 3.0f; k.h = 13; k.phases = 4; k.speed = 3.4f; k.turn = 1.7f; k.stand = 7.0f; k.rest = 1.15f; k.wake = 7.2f; k.reel = 5.4f; k.shift = 5.0f; k.down = 9.5f; k.arena = 28; k.tick = tick; k.pick = pick; k.call = "Die alte Glocke anschlagen";
	k.parts = {{{-1.6f, 0, 2.4f}, {1.3f, 0, 2.4f}, 1.9f, 1.f}, {{2.5f, 0, 2.9f}, {3.3f, 0, 2.7f}, 1.0f, 1.45f /* Maul und Augen */}, {{-3.2f, 0, 1.9f}, {-4.4f, 0, 1.6f}, 1.2f, 1.35f /* weicher Leib */}, {{3.0f, -3.4f, 1.6f}, {5.0f, -2.6f, 1.6f}, 1.2f, .7f}, {{2.8f, 2.6f, 1.6f}, {5.0f, 2.4f, 1.4f}, .6f, .8f}, {{-1.f, 0, 5.5f}, {-2.6f, 0, 11.f}, 2.2f, .7f}};
	{ WMove m{"hieb", "Torhieb", 1.15f, .30f, .95f, 0, 10, 1, 1.2f}; m.run = 5.5f; m.stop = 6.f; m.next = "rueckhand"; m.chain = .55f; WHit h = hit(WArea::Sector, 1.15f, .95f, 1.2f, 11, kWOnBody); h.dur = .24f; h.r1 = 9.4f; h.half = 1.15f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rueckhand", "Rückhand", .75f, .28f, 1.15f, 0, 11, 1, .3f, kWChain}; m.run = 4; m.stop = 5.6f; m.next = "ramme"; m.chain = .3f; WHit h = hit(WArea::Sector, .75f, .70f, 1.1f, 11, kWOnBody); h.dur = .24f; h.r1 = 9.4f; h.half = 1.2f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"zange", "Zangenstiche", .95f, .75f, .8f, 0, 13, 1, 1.f}; m.run = 5; m.stop = 6.5f; m.turn = 4; m.next = "hieb"; m.chain = .35f; WHit h = hit(WArea::Strip, .95f, .70f, .75f, 6, 0); h.dur = .14f; h.half = .95f; h.len = 11.5f; h.n = 3; h.step = .30f; h.spread = {.20f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"schnapp", "Zuschnappen", 1.75f, .20f, 1.45f, 0, 12, 1, .9f, kWGap}; m.run = 3.5f; m.stop = 6.2f; m.turn = 2.6f; WHit h = hit(WArea::Strip, 1.75f, 1.05f, 1.9f, 14, kWNoBlock | kWOnBody); h.dur = .18f; h.half = 1.7f; h.len = 10.4f; m.hits = {h}; k.moves.push_back(m); } // die Schere steht lange offen, dann geht das Tor zu
	{ WMove m{"stelzen", "Stelzenhagel", .85f, 1.65f, .9f, 0, 7.5f, 1, .8f, kWNear}; WHit h = hit(WArea::Disc, .85f, .70f, .85f, 7, 0); h.r1 = 2.5f; h.n = 5; h.step = .36f; h.flags = kWAim | kWNoParry; h.spread = {0, 2.2f}; WHit q = hit(WArea::Disc, 2.45f, .95f, 1.1f, 12, kWOnBody | kWNoBlock); q.r1 = 6.0f; m.hits = {h, q}; k.moves.push_back(m); }
	{ WMove m{"ramme", "Turm rammt", 1.55f, .25f, 1.7f, 4, 17, 1, 1.f, kWGap}; m.run = 3; m.stop = 9; m.turn = 2.2f; WHit h = hit(WArea::Strip, 1.55f, 1.05f, 1.6f, 12, kWNoBlock); h.dur = .2f; h.half = 2.3f; h.len = 16.5f; WHit s = hit(WArea::Wave, 1.60f, .5f, .8f, 6, kWNoBlock); s.off = {12.5f, 0}; s.r0 = 2.2f; s.r1 = 13; s.speed = 10; s.lift = .55f; m.hits = {h, s}; k.moves.push_back(m); }
	{ WMove m{"glocke", "Glockenschlag", 1.35f, 2.3f, 1.2f, 0, 24, 1, 1.f}; WHit h = hit(WArea::Wave, 1.35f, .85f, .95f, 7, kWNoBlock); h.r0 = 2.6f; h.r1 = 25; h.speed = 10.5f; h.lift = .55f; h.n = 3; h.step = .95f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"wuehlt", "Unter der Ebbe", 2.6f, .30f, 1.35f, 8, 45, 1, 1.1f, kWFar}; m.turn = 5; m.leap = .01f; WHit h = hit(WArea::Disc, 2.6f, 1.0f, 1.7f, 13, kWAim | kWNoBlock); h.dur = .22f; h.r1 = 4.6f; WHit s = hit(WArea::Ring, 2.95f, .8f, .8f, 7, kWLast | kWNoBlock); s.r0 = 4.6f; s.r1 = 9.5f; s.lift = .55f; m.hits = {h, s}; k.moves.push_back(m); }
	{ WMove m{"blasen", "Ertrunkener Atem", 1.0f, 1.7f, .9f, 7, 45, 1, .9f, kWFar}; WHit h = hit(WArea::Shot, 1.0f, .3f, .65f, 4, kWChase); h.n = 10; h.step = .16f; h.speed = 12.5f; h.dur = 3.0f; h.r1 = .55f; h.spread = {.15f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"heck", "Hinterleib", .70f, .22f, .85f, 0, 9, 2, .9f, kWNear}; m.turn = .3f; WHit h = hit(WArea::Sector, .70f, .65f, 1.0f, 12, kWOnBody); h.r1 = 8.0f; h.half = .95f; h.turn = kPi; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"flut", "Springflut", 2.4f, .5f, 1.5f, 0, 40, 2, 1.f, kWOpen}; WHit h = hit(WArea::Safe, 2.4f, 2.2f, 1.6f, 9, kWAim | kWNoBlock); h.dur = .34f; h.r0 = 3.4f; h.r1 = 24; h.lift = 3.4f; h.spread = {0, 6.6f}; m.hits = {h}; k.moves.push_back(m); } // nur die Sandbank bleibt trocken
	{ WMove m{"kippt", "Turm kippt", 1.5f, 2.0f, 1.8f, 0, 18, 3, 1.1f, kWOpen | kWGap}; m.turn = 2; m.run = 4; m.stop = 5; WHit a = hit(WArea::Strip, 1.5f, 1.05f, 1.6f, 11, kWNoBlock); a.dur = .18f; a.half = 2.4f; a.len = 15.5f; a.turn = 1.05f; WHit b = a; b.at = 2.35f; b.warn = .95f; b.turn = -1.05f; WHit c = a; c.at = 3.25f; c.warn = 1.0f; c.turn = 0; m.hits = {a, b, c}; k.moves.push_back(m); }
	{ WMove m{"gelaeut", "Totengeläut", 1.6f, 2.9f, 1.3f, 0, 26, 3, 1.f}; m.turn = .8f; WHit h = hit(WArea::Sector, 1.6f, 1.05f, 1.0f, 8, kWNoBlock); h.dur = .2f; h.r0 = 1.f; h.r1 = 22; h.half = .27f; h.n = 6; h.step = .52f; h.spread = {kTau / 6, 0}; WHit q = h; q.turn = kPi / 6; q.at = 3.05f - .52f * 0; q.n = 3; q.spread = {kTau / 3, 0}; q.step = .52f; m.hits = {h, q}; k.moves.push_back(m); }
	{ WMove m{"antwort", "Antwort der Glocke", .95f, .5f, .7f, 0, 30, 3, .5f, kWChain}; WHit h = hit(WArea::Wave, .95f, .75f, .9f, 7, kWNoBlock); h.r0 = 2.6f; h.r1 = 24; h.speed = 11; h.lift = .55f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"flegel", "Glockenflegel", 1.05f, 1.75f, 1.1f, 3, 20, 4, 1.4f, kWOpen}; m.run = 6; m.stop = 7; m.turn = 5; WHit h = hit(WArea::Disc, 1.05f, .80f, 1.45f, 11, kWAim | kWNoBlock); h.r1 = 3.4f; h.n = 3; h.step = .78f; WHit s = hit(WArea::Wave, 2.68f, .6f, .8f, 6, kWLast | kWNoBlock); s.r0 = 3; s.r1 = 13; s.speed = 10; s.lift = .55f; m.hits = {h, s}; k.moves.push_back(m); }
	{ WMove m{"kreisel", "Mahlstrom", 1.15f, 2.2f, 1.4f, 0, 11, 4, 1.f, kWNear | kWGap}; m.run = 5; m.stop = 4; WHit h = hit(WArea::Disc, 1.15f, .95f, 1.0f, 12, kWOnBody | kWNoBlock | kWAgain); h.dur = 2.1f; h.r1 = 7.6f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"raserei", "Raserei", .95f, 1.15f, .95f, 6, 45, 4, 1.2f, kWFar}; m.turn = 6; m.rush = 20; m.next = "hieb"; m.chain = .5f; WHit h = hit(WArea::Strip, .95f, .75f, 0, 0); h.dur = 1.1f; h.half = 2.7f; h.len = 25; WHit b = hit(WArea::Disc, .98f, .05f, 1.4f, 13, kWOnBody | kWNoBlock); b.dur = 1.1f; b.r1 = 2.8f; b.off = {1.8f, 0}; m.hits = {h, b}; k.moves.push_back(m); }
	{ WMove m{"bimmel", "Handglocke", 1.05f, .25f, .95f, 0, 6.5f, 1, 0, kWAide}; m.run = 4.5f; m.stop = 2.6f; m.turn = 7; WHit h = hit(WArea::Disc, 1.05f, .80f, .75f, 7, kWOnBody); h.r1 = 3.3f; m.hits = {h}; k.moves.push_back(m); } // Zug der Gloecknerkrebse
	k.aides = {{"Glöcknerkrebs", "bimmel", 8, .95f, 2.3f, 4.4f, 4.2f, 2.1f}};
	k.guard = {{2, -1, 3, 1, "Ormund zieht das Tor zu und hält den Turm vor sich. Hinten ist die Mauer geborsten.", WSeal::Back, 0, "Mauer, Tor und Muschel. Durch die Bresche im Rücken quillt etwas Weicheres."},
		{3, 0, 4, 0, "Vier Glöcknerkrebse steigen aus dem Schlick. Jeder hat einen Ton.", WSeal::Order, 0, "Nur wer gerade läutet, ist zu treffen. Hör hin."}};
	return k;
}
}
const WKit* ormundKit() { static const WKit k = make(); return &k; }
} // namespace aether
