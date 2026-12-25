// Der letzte Saeumer (Stufe 9, alte Wechselstation im Nebelwald). Ein ausgezehrter Riese unter einem Raef voll toter Laternen, das ihn neun Meter hoch macht. Lehrt Parieren: Haken, Pendel und
// die Stille lassen sich abwehren, Schlingen und Lasten nicht.
// Schutz: 1. Nebelleib. Er hat keinen Leib mehr, bis man seine drei toten Laternen anzuendet (danebenstehen) und ihn in ihr Licht lockt; jede Laterne reisst ihm ein Stueck Nebel ab. 2. Seilharnisch, er springt nur bei Abwehr.
// Zustand: x[0] so lange ist er im Nebelschritt fort (0..1), x[1..3] die Laternen: 0 steht nicht, bis 1 dunkel und wird warm, ab 2 brennt sie (Rest = x - 2), < 0 zerbrochen
#include "Saeumer.h"

namespace aether {
V3 saeumerLampe(const WardenFight& w, int i) { return w.home + yawDir(.55f + kTau * float(i) / 3) * (w.R * .46f); }
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push, int flags = 0) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; h.flags = flags; return h; }
void lampen(Game& g, WardenFight& w, float dt) {
	if (!w.warded() || w.art() != WSeal::Own) { for (int i = 1; i < 4; ++i) w.x[i] = 0; return; }
	if (w.x[1] == 0 && w.x[2] == 0 && w.x[3] == 0) for (int i = 1; i < 4; ++i) w.x[i] = .02f;
	int nah = -1; float bd = 1e9f; bool hell = false; for (int i = 0; i < 3; ++i) if (float& x = w.x[i + 1]; x >= 0) { const V3 l = saeumerLampe(w, i); if (x >= 2) { hell = true; x -= dt; if (x < 2) { x = .02f; g.emit(EvKind::Effect, -1, l, "hueter.dampf", std::string("saeumer.aus.") + std::to_string(i)); } }
		else { float n = 1e9f; for (const Player& P : g.players) if (P.used && P.fight.down <= 0) n = std::min(n, distXY(P.m.p, l)); if (n < bd) { bd = n; nah = i; } x = clampf(x + (n < kLampeNah ? dt / kLampeWarm : -dt * .3f), .02f, 1); if (x >= 1) { x = 2 + kLampeBrennt; hell = true; g.emit(EvKind::Effect, -1, l, "hueter.dampf", std::string("saeumer.an.") + std::to_string(i)); } }
		if (x > 2.4f && x < 2 + kLampeBrennt - .5f && w.ruhe > 1.6f && w.hittable() && w.x[0] <= 0 && distXY(w.p, l) < kLampeLicht) { x = -1; const V3 d = norm(flat(w.p - l), {1, 0, 0}); g.emit(EvKind::Effect, -1, l, "hueter.dampf", std::string("saeumer.reisst.") + std::to_string(i), 1, d); g.mod.hueter.crack(g, w, -1, w.p + V3{0, 0, 3} - d * 1.4f, d); return; } }
	if (w.ruhe > 30 && !hell && nah >= 0) { w.x[nah + 1] = 2 + kLampeBrennt; g.emit(EvKind::Effect, -1, saeumerLampe(w, nah), "hueter.dampf", std::string("saeumer.an.") + std::to_string(nah)); } // niemand haengt fuer immer fest
}
void tick(Game& g, WardenFight& w, const WKit& k, float dt) {
	lampen(g, w, dt); const WMove* m = w.move(); if (!m || std::string(m->key) != "nebel") { w.x[0] = 0; return; }
	const float a = kNebelWeg, b = kNebelDa; const float t = w.t; if (t > a && t < b && w.target >= 0) { // er ist fort: jetzt entsteht er hinter dem Ziel
		const Player& T = g.players[size_t(w.target)]; if (w.x[0] <= 0) { const V3 r = norm(flat(T.m.p - w.p), yawDir(w.yaw)); V3 p = T.m.p + r * 4.2f; if (const V3 e = flat(p - w.home); len(e) > w.R - k.r - .5f) p = T.m.p + yawDir(yawOf(r) + 1.9f) * 4.2f; p.z = w.p.z; w.p = p; w.yaw = yawOf(flat(T.m.p - p)); w.aim = T.m.p; } }
	w.x[0] = t > a && t < b ? (t - a) / (b - a) + .001f : 0;
}
bool pick(const Game& g, const WardenFight& w, const WMove& m, float& weight) {
	const std::string z = m.key; if (w.target >= 0 && w.target < int(g.players.size())) { const Player& T = g.players[size_t(w.target)]; if (T.fight.down <= 0 && T.fight.calm < .6f && z == "haken") weight *= 1.2f; if (T.m.dashT < .6f && z == "stille") weight *= 2; } // wer dauernd ausweicht, bekommt den verzoegerten Schlag
	if (w.warded() && w.art() == WSeal::Parry) { bool ab = false; for (const WHit& h : m.hits) ab |= h.bite > 0 && !(h.flags & (kWNoBlock | kWNoParry)); weight *= ab ? 2.6f : .5f; } // der Seilharnisch braucht Schlaege, die man abwehren kann
	return true;
}
bool weg(const Game& g, const WardenFight& w, V3& hin) { // Weg durch den Nebelleib: zur naechsten Laterne, dann stehen bleiben, bis er im Licht ist
	if (!w.warded() || w.art() != WSeal::Own) return false; const V3 me = g.players[0].m.p; float bd = 1e9f; for (int i = 0; i < 3; ++i) if (w.x[i + 1] > 0) { const V3 l = saeumerLampe(w, i), r = norm(flat(l - w.p), {1, 0, 0}); const float d = dist(l, me) - (w.x[i + 1] >= 2 ? 40.f : 0.f); if (d < bd) { bd = d; hin = w.x[i + 1] >= 2 ? l + r * 1.6f : l - r * .6f; } } return bd < 1e8f;
}
WKit make() {
	WKit k; k.id = "saeumer"; k.hp = 235; k.poise = 24; k.r = 1.35f; k.h = 6.6f; k.phases = 3; k.speed = 3.3f; k.turn = 2.3f; k.stand = 5.4f; k.rest = 1.15f; k.wake = 7.2f; k.reel = 5; k.shift = 5.2f; k.down = 9; k.arena = 24; k.tick = tick; k.pick = pick; k.weg = weg; k.call = "Den Strick vom zwölften Haken nehmen";
	k.parts = {{{-.2f, 0, 2.6f}, {.9f, 0, 5.0f}, .85f, 1.f}, {{1.75f, 0, 5.1f}, {1.95f, 0, 5.3f}, .55f, 1.5f /* die Leere unter dem Hut */}, {{.1f, -.6f, .2f}, {0, -.5f, 2.6f}, .42f, .85f}, {{.1f, .6f, .2f}, {0, .5f, 2.6f}, .42f, .85f}};
	// Abschnitt 1: Haken, Laterne, Schlinge
	{ WMove m{"haken", "Hakenwurf", 1.05f, .95f, .95f, 5, 19, 1, 1.25f, kWFar}; m.turn = 4; m.next = "laterne"; m.chain = .45f; WHit a = hit(WArea::Strip, 1.05f, .7f, .8f, 2); a.dur = .16f; a.half = .75f; a.len = 18; WHit b = hit(WArea::Strip, 1.85f, .6f, 1, -11); b.dur = .18f; b.half = 1.1f; b.len = 17; b.off = {1.2f, 0}; m.hits = {a, b}; k.moves.push_back(m); } // der Haken kommt zurueck
	{ WMove m{"pendel", "Laternenpendel", .95f, .30f, .85f, 0, 7.5f, 1, 1.2f}; m.run = 5; m.stop = 4.4f; m.next = "rueck"; m.chain = .6f; WHit h = hit(WArea::Sector, .95f, .7f, 1, 8, kWOnBody); h.dur = .24f; h.r1 = 7.0f; h.half = 1.15f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"rueck", "Rückpendel", .62f, .28f, .95f, 0, 8, 1, .3f, kWChain}; m.run = 4; m.stop = 4.2f; m.next = "laterne"; m.chain = .45f; WHit h = hit(WArea::Sector, .62f, .56f, 1, 8, kWOnBody); h.dur = .22f; h.r1 = 7.3f; h.half = 1.25f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"laterne", "Laternenschlag", 1.15f, .22f, 1.15f, 0, 8, 1, 1.f}; m.run = 5; m.stop = 4.6f; WHit h = hit(WArea::Disc, 1.15f, .75f, 1.5f, 9, kWNoParry); h.off = {4.4f, 0}; h.r1 = 2.7f; h.elem = Elem::Ember; h.build = 14; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"peitsche", "Seilkreis", 1.05f, .95f, 1.0f, 0, 9, 1, .9f, kWNear}; m.turn = 1; WHit a = hit(WArea::Ring, 1.05f, .8f, 1, 6, kWOnBody | kWNoBlock); a.r0 = 1.2f; a.r1 = 8.6f; a.lift = .6f; a.dur = .14f; a.n = 2; a.step = .80f; m.hits = {a}; k.moves.push_back(m); }
	{ WMove m{"schlinge", "Bodenschlinge", 1.1f, 1.6f, .95f, 3, 22, 1, 1.f}; WHit h = hit(WArea::Disc, 1.2f, 1.05f, 1.1f, -4, kWAim | kWNoBlock | kWPull); h.r1 = 2.7f; h.n = 3; h.step = .62f; h.dur = .22f; h.spread = {0, 1.2f}; h.speed = 12; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"last", "Last abwerfen", 1.25f, .25f, 1.35f, 0, 6, 1, .7f, kWNear}; m.turn = 1.2f; WHit a = hit(WArea::Disc, 1.25f, .9f, 1.5f, 11, kWNoBlock); a.off = {.6f, 0}; a.r1 = 4.6f; WHit b = hit(WArea::Wave, 1.3f, .5f, .8f, 5, kWNoBlock); b.r0 = 4.2f; b.r1 = 15; b.speed = 10; b.lift = .55f; m.hits = {a, b}; k.moves.push_back(m); }
	{ WMove m{"nebel", "Nebelschritt", 1.85f, .26f, .95f, 6, 45, 1, .9f, kWFar}; m.turn = 6; m.next = "pendel"; m.chain = .35f; WHit h = hit(WArea::Sector, 1.85f, .68f, 1.2f, 9, kWOnBody); h.dur = .22f; h.r1 = 7.2f; h.half = 1.0f; m.hits = {h}; k.moves.push_back(m); }
	// Abschnitt 2: die Toten gehen mit
	{ WMove m{"stille", "Stille", 2.05f, .22f, 1.2f, 0, 8, 2, 1.f}; m.run = 3.4f; m.stop = 4.4f; m.turn = 2.4f; WHit h = hit(WArea::Sector, 2.05f, .58f, 1.6f, 11, kWOnBody); h.dur = .2f; h.r1 = 7.4f; h.half = .8f; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"saumzug", "Der Saumzug", 1.5f, 2.6f, 1.1f, 4, 45, 2, 1.1f, kWOpen}; m.turn = 2; WHit h = hit(WArea::Strip, 1.6f, 1.25f, 1.2f, 10, kWNoBlock); h.off = {-3, 0}; h.dur = 1.1f; h.half = 1.5f; h.len = 40; h.n = 2; h.step = 1.25f; h.spread = {.7f, 0}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"totenlicht", "Totenlicht", 1.35f, 2.0f, 1.0f, 3, 26, 2, .9f}; m.turn = 1.2f; WHit h = hit(WArea::Disc, 1.35f, .95f, 1, 5, kWAim | kWNoParry); h.r1 = 2.0f; h.n = 6; h.step = .34f; h.spread = {0, 2.2f}; h.elem = Elem::Ember; h.build = 10; m.hits = {h}; k.moves.push_back(m); }
	// Abschnitt 3: der Galgen
	{ WMove m{"zwoelf", "Zwölf Haken", 1.4f, 2.7f, 1.2f, 0, 40, 3, 1.2f, kWOpen}; WHit h = hit(WArea::Disc, 1.4f, 1.0f, 1.1f, 3, kWAim | kWNoBlock); h.r1 = 1.7f; h.n = 12; h.step = .21f; h.spread = {0, 4.6f}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"galgen", "Die grosse Schlinge", 2.1f, .3f, 1.4f, 0, 30, 3, .9f}; WHit h = hit(WArea::Safe, 2.1f, 1.95f, 1.5f, 6, kWAim | kWNoBlock); h.dur = .28f; h.r0 = 3.1f; h.r1 = 18; h.lift = 3.2f; h.spread = {0, 6}; m.hits = {h}; k.moves.push_back(m); }
	{ WMove m{"seilsturm", "Seilsturm", 1.0f, 1.5f, 1.2f, 0, 10, 3, 1.f, kWNear}; m.turn = 2; m.next = "laterne"; m.chain = .5f; WHit h = hit(WArea::Sector, 1.0f, .62f, .8f, 6, kWOnBody); h.dur = .18f; h.r1 = 8.4f; h.half = .62f; h.turn = -.62f; h.n = 3; h.step = .62f; h.spread = {.62f, 0}; m.hits = {h}; k.moves.push_back(m); } // drei Peitschenhiebe von rechts nach links, jeder laesst sich abwehren
	k.guard = {{2, -1, 3, 0, "Er wird zu Nebel. Seine toten Laternen stehen noch da. Zünd sie an und lock ihn ins Licht.", WSeal::Own, 0, "Nebel lässt sich nicht schneiden. Stell dich zu einer toten Laterne, bis sie brennt, und lock ihn ins Licht."}, {3, -1, 2, 0, "Das Seil zieht sich um ihn zusammen. Es reisst nur, wenn man seinen Schlag abwehrt.", WSeal::Parry, 0, "Der Strick hält jede Klinge auf. Er reisst nur, wenn man seinen Schlag abwehrt."}};
	return k;
}
}
const WKit* saeumerKit() { static const WKit k = make(); return &k; }
} // namespace aether
