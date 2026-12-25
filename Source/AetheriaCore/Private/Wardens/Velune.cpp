// Velune, die Nachtschwaermerin (Stufe 13, erloschener Leuchtturm im Nebelwald). Ein Nachtdaemon von zwoelf Metern: vier Arme, ein augenloser Schaedel, der senkrecht aufreisst, offene Rippen voll gestohlener Lichter
// und ein Leichenmantel aus Schwingen, auf denen zwei Augen aufgehen. Sie schwebt und beruehrt den Boden nur, wenn man sie herunterholt.
// Abschnitt 1: Schwingen und Krallen. 2: Die Augen gehen auf, sie hat drei Laternen geloescht und umsponnen; wer sie in der Folge ihres Glimmens wieder anzuendet, dem stuerzt sie ins Licht.
// 3: Die Schwingen brennen. Jetzt trinkt sie aus den Laternen, und keine Klinge loescht sie: man stellt sich dahinter und laesst sie selbst hineinschlagen. Lehrt: Licht ist erst Ziel, dann Koeder.
#include "Wardens.h"

namespace aether {
namespace {
WHit hit(WArea f, float at, float warn, float bite, float push, int flags = 0) { WHit h; h.form = f; h.at = at; h.warn = warn; h.bite = bite; h.push = push; h.flags = flags; return h; }
void tick(Game& g, WardenFight& w, const WKit&, float dt) { // x[0] Abschnitt 0..2 gleitend, x[1] so sehr ist sie verbrannt, x[2] x[3] Ort der letzten Laterne vom Mittelpunkt aus: dort stuerzt sie ins Licht
	(void)g; w.x[0] = damp(w.x[0], float(std::min(w.phase, 3) - 1), 1.1f, dt); w.x[1] = damp(w.x[1], w.phase >= 3 ? 1.f : 0.f, .8f, dt);
	if (w.warded() && w.art() == WSeal::Order && w.guards() > 0) { for (const WAide& a : w.aides) if (a.st != WSt::Down) { w.x[2] = a.p.x - w.home.x; w.x[3] = a.p.y - w.home.y; } }
	else if (w.st == WSt::Reel && (w.x[2] != 0 || w.x[3] != 0)) { const float T = .62f; if (w.t < T) { const V3 ziel = w.home + V3{w.x[2], w.x[3], 0}, d = flat(ziel - w.p); const float l = len(d), weg = l - 1.2f; if (weg > 0) w.p += d * (1 / std::max(l, .1f)) * (weg * std::min(1.f, dt / std::max(dt, T - w.t))); if (l > 1) w.yaw = yawOf(d); const float s = sat(w.t / T); w.air = 9.f * s * (1 - s) * (1.4f - .6f * s); } else { w.air = 0; w.x[2] = w.x[3] = 0; } }
	else if (w.st != WSt::Reel) w.x[2] = w.x[3] = 0;
	if (const WMove* m = w.move(); m && w.act("kreisen")) { // steigt auf, zieht zwei Runden um den Platz und kommt wieder herunter
		const float hoch = smooth(m->windup * .45f, m->windup, w.t) * (1 - smooth(m->windup + m->active, m->windup + m->active + m->recover * .33f, w.t)); w.air = 5.5f * hoch;
		if (hoch > .05f) { const V3 e = flat(w.p - w.home); const float r = std::max(1.f, len(e)), v = 13.f * hoch, soll = w.R * .56f; const V3 n = e * (1 / r), q{-n.y, n.x, 0}; if (w.t < m->windup + m->active) { w.p += (q * v + n * ((soll - r) * 1.6f * hoch)) * dt; w.yaw = wrapPi(w.yaw + wrapPi(yawOf(q) - w.yaw) * std::min(1.f, 5 * dt)); } } }
}
bool pick(const Game& g, const WardenFight& w, const WMove& m, float& weight) { // Krallen und Sichel nur nach vorn, das Kreisen nicht, solange ihre Laternen stehen
	const std::string z = m.key; if (z == "kreisen" && w.warded()) return false; if (z == "sturz" && w.art() == WSeal::Lure && w.warded()) weight *= 2.2f;
	if (w.target < 0 || w.target >= int(g.players.size())) return true; const float a = std::fabs(wrapPi(yawOf(flat(g.players[size_t(w.target)].m.p - w.p)) - w.yaw)); return !(z == "krallen" && a > .8f);
}
WKit make() {
	WKit k; k.id = "velune"; k.hp = 165; k.poise = 32; k.r = 1.9f; k.h = 12.f; k.phases = 3; k.speed = 4.2f; k.turn = 2.0f; k.stand = 7.2f; k.rest = 1.15f; k.wake = 7.4f; k.reel = 5.6f; k.shift = 5.2f; k.down = 9.2f; k.arena = 27; k.tick = tick; k.pick = pick; k.call = "Die tote Laterne anzünden";
	k.parts = {{{.2f, 0, 7.0f}, {.3f, 0, 8.2f}, 1.05f, 1.5f /* die offenen Rippen mit den gestohlenen Lichtern */}, {{-.1f, 0, 5.4f}, {-.1f, 0, 7.0f}, .55f, 1.f}, {{.8f, 0, 9.8f}, {1.1f, 0, 11.4f}, .8f, 1.4f /* der Schaedel */}, {{.1f, -.5f, .4f}, {0, -.45f, 5.4f}, .42f, .9f}, {{.1f, .5f, .4f}, {0, .45f, 5.4f}, .42f, .9f}, {{1.9f, -1.7f, 3.4f}, {.2f, -1.2f, 8.3f}, .4f, .8f}, {{1.9f, 1.7f, 3.4f}, {.2f, 1.2f, 8.3f}, .4f, .8f}, {{-1.0f, 0, 1.6f}, {-.7f, 0, 8.f}, .7f, .7f /* der Mantel */}};
	auto add = [&](WMove m, std::vector<WHit> h) { m.hits = std::move(h); k.moves.push_back(std::move(m)); };
	{ WMove m{"sichel", "Schwingensichel", 1.05f, .30f, .85f, 0, 10, 1, 1.2f}; m.run = 6; m.stop = 5.2f; m.next = "kehr"; m.chain = .6f; WHit h = hit(WArea::Sector, 1.05f, .80f, 1, 10, kWOnBody); h.dur = .24f; h.r1 = 9.0f; h.half = 1.2f; add(m, {h}); }
	{ WMove m{"kehr", "Gegensichel", .65f, .30f, 1.05f, 0, 10, 1, .3f, kWChain}; m.run = 4; m.stop = 5; m.next = "krallen"; m.chain = .4f; WHit h = hit(WArea::Sector, .65f, .60f, 1, 10, kWOnBody); h.dur = .24f; h.r1 = 9.4f; h.half = 1.3f; add(m, {h}); }
	{ WMove m{"krallen", "Krallenfang", 1.10f, 1.05f, 1.05f, 0, 9, 1, 1.f}; m.run = 6; m.stop = 5; m.turn = 3.4f; WHit a = hit(WArea::Strip, 1.10f, .75f, 1.1f, 6, kWOnBody); a.dur = .16f; a.half = 1.35f; a.len = 9; WHit b = hit(WArea::Disc, 2.00f, .85f, 1.5f, 9, kWNoParry | kWNoBlock); b.off = {5.4f, 0}; b.r1 = 3.2f; b.dur = .14f; add(m, {a, b}); } // das zweite Armpaar bleibt laenger oben, als man denkt
	{ WMove m{"schrei", "Der gespaltene Schrei", 1.10f, .25f, 1.0f, 0, 8, 1, .9f, kWNear}; m.turn = 1; WHit a = hit(WArea::Disc, 1.10f, .80f, 1.1f, 15, kWOnBody | kWNoParry); a.r1 = 5.6f; a.dur = .16f; WHit b = hit(WArea::Wave, 1.16f, .5f, .8f, 7, kWNoBlock); b.r0 = 5; b.r1 = 20; b.speed = 11; b.lift = .55f; add(m, {a, b}); }
	{ WMove m{"sturz", "Sturzstoss", 1.65f, .25f, 1.45f, 7, 45, 1, 1.1f, kWFar}; m.leap = 11; m.turn = 5; m.next = "krallen"; m.chain = .3f; WHit a = hit(WArea::Disc, 1.65f, .90f, 1.6f, 10, kWAim | kWNoBlock); a.r1 = 3.5f; a.dur = .16f; WHit b = hit(WArea::Wave, 1.72f, .4f, .8f, 6, kWNoBlock | kWLast); b.r0 = 3; b.r1 = 11; b.speed = 9.5f; b.lift = .5f; add(m, {a, b}); }
	{ WMove m{"staub", "Aschenstaub", 1.10f, 2.1f, .9f, 2, 40, 1, .9f}; WHit h = hit(WArea::Disc, 1.10f, .95f, .55f, 2, kWAim | kWAgain | kWNoBlock); h.r1 = 2.7f; h.dur = 3.4f; h.n = 5; h.step = .42f; h.spread = {0, 6}; add(m, {h}); }
	{ WMove m{"faden", "Fesselfäden", 1.10f, 1.05f, .95f, 5, 45, 1, 1.f, kWFar}; WHit a = hit(WArea::Strip, 1.10f, .90f, 1, 4); a.dur = .16f; a.half = .62f; a.len = 27; a.n = 5; a.spread = {.40f, 0}; WHit b = a; b.at = 2.0f; b.warn = .85f; b.n = 4; add(m, {a, b}); } // erst fuenf Bahnen, dann vier genau dazwischen
	{ WMove m{"schwarm", "Lichtfresser", 1.0f, 1.5f, .85f, 6, 45, 1, .9f, kWFar}; WHit h = hit(WArea::Shot, 1.0f, .3f, .65f, 3, kWChase); h.n = 9; h.step = .16f; h.speed = 11; h.dur = 3.0f; h.r1 = .42f; h.spread = {.16f, 0}; add(m, {h}); }
	{ WMove m{"blick", "Blendblick", 2.0f, .35f, 1.35f, 0, 13, 2, 1.f, kWOpen}; m.turn = .9f; WHit h = hit(WArea::Sector, 2.0f, 1.75f, 1.45f, 7, kWNoBlock); h.dur = .2f; h.r1 = 26; h.half = 1.05f; h.elem = Elem::Light; h.build = 22; add(m, {h}); }
	{ WMove m{"strahl", "Augenstrahlen", 1.15f, 3.1f, 1.1f, 4, 40, 2, 1.f}; m.turn = 1; WHit a = hit(WArea::Strip, 1.15f, .85f, 1, 5, kWNoBlock); a.dur = .22f; a.half = .85f; a.len = 28; a.n = 6; a.step = .26f; a.spread = {.24f, 0}; a.off = {0, 3.6f}; WHit b = a; b.at = 2.85f; b.off = {0, -3.6f}; b.spread = {-.24f, 0}; add(m, {a, b}); }
	{ WMove m{"kreisen", "Nachtkreis", 1.4f, 4.3f, 1.5f, 0, 45, 2, .8f}; m.turn = 1; m.next = "sturz"; m.chain = .7f; WHit h = hit(WArea::Disc, 1.7f, 1.0f, 1, 6, kWAim | kWNoBlock); h.r1 = 2.4f; h.n = 8; h.step = .52f; h.spread = {0, 1.2f}; h.dur = .14f; add(m, {h}); }
	{ WMove m{"brand", "Schwingenbrand", 1.25f, 2.8f, 1.35f, 0, 15, 3, 1.f, kWOpen | kWNear}; WHit a = hit(WArea::Wave, 1.25f, .95f, 1, 6, kWNoBlock); a.r0 = 2.6f; a.r1 = 21; a.speed = 10.5f; a.lift = .55f; a.n = 3; a.step = 1.2f; a.elem = Elem::Ember; a.build = 20; add(m, {a}); }
	{ WMove m{"nacht", "Lichtfrass", 2.5f, .35f, 1.5f, 0, 30, 3, 1.f}; m.turn = .6f; WHit h = hit(WArea::Safe, 2.5f, 2.3f, 1.6f, 6, kWAim | kWNoBlock); h.dur = .3f; h.r0 = 3.3f; h.r1 = 19; h.lift = 4; h.spread = {0, 6.6f}; add(m, {h}); } // sie frisst alles Licht, bis auf eine letzte Laterne
	{ WMove m{"funken", "Funkenwurf", 1.1f, .2f, .9f, 0, 3.4f, 1, 0, kWAide}; m.turn = 0; WHit h = hit(WArea::Disc, 1.1f, .95f, .5f, 5); h.r1 = 2.7f; h.dur = .12f; add(m, {h}); } // Zug der Laternen: das Gespinst zuckt, das Oel spritzt
	k.aides = {{"Umsponnene Laterne", "funken", 6, .95f, 3.4f, 0, 1.5f, 3.4f}, {"Brennende Laterne", "funken", 6, .85f, 3.4f, 0, 1.5f, 3.6f}};
	k.guard = {{2, 0, 3, 0, "Sie hat drei Laternen gelöscht und eingesponnen. Eine glimmt noch.", WSeal::Order, 0, "Alles verstaubt an ihr. Schlag das Gespinst von der Laterne, die noch glimmt."}, {3, 1, 2, 1, "Jetzt trinkt sie aus den Laternen. Keine Klinge löscht sie. Ihre eigene Schwinge schon.", WSeal::Lure, 0, "Sie trinkt aus den Laternen. Stell dich dahinter und lass sie selbst hineinschlagen."}};
	return k;
}
}
const WKit* veluneKit() { static const WKit k = make(); return &k; }
} // namespace aether
