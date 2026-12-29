// Der Sonnengreif: Zutrauen in drei Schritten, Rufen, Aufsitzen und wohin er nicht mitkommt.
// Fakten: greif.gesehen, greif.feder (1 in der Hand, 2 im Horst), greif.nah, greif.zahm. Alles Laufende bleibt fluechtig: nach dem Laden steht er im Horst.
#include "Aether/Greif.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Region.h"
#include "Aether/Sturm.h"
#include "Wire.h"

namespace aether {
constexpr size_t kInselH = 6, kInselF = 10; // Daemmerinsel, Abendgarten
constexpr float kAnflug = 24.f, kRufWeit = 95.f, kWolke = kDeckZ + 7.f;
V3 horstP() { static const V3 p{kHorstAt.x, kHorstAt.y, isleTop(kInselH, kHorstAt.x, kHorstAt.y) + .24f}; return p; }
V3 federP() { static const V3 p{kHorstFeder.x, kHorstFeder.y, isleTop(kInselF, kHorstFeder.x, kHorstFeder.y)}; return p; }
bool horstSite(float x, float y, float m) { return len(V2{x, y} - kHorstAt) < kHorstR + 3.6f + m || len(V2{x, y} - kHorstFeder) < 1.6f + m; }

bool Greif::zahm(const Game& g) { return g.f.has("greif.zahm"); }
int Greif::stufe(const Game& g) const { return zahm(g) ? 4 : g.f.has("greif.nah") ? 3 : g.f.get("greif.feder") >= 2 ? 2 : g.f.has("greif.feder") ? 1 : 0; }
bool Greif::sichtbar(const Game&) const { return !(st == GrSt::Heim && t > 7.f); }
Greif::Lage Greif::lage(const Game& g) const {
	Lage l; l.p = p; l.v = v; l.yaw = yaw; l.bank = bank; l.pitch = pitch; l.flug = flug; l.luft = luft; const int k = who; if (st != GrSt::Getragen || k < 0 || k >= int(g.players.size()) || !g.players[size_t(k)].used || g.players[size_t(k)].m.mode != Move::Ride) return l;
	const Mover& m = g.players[size_t(k)].m; l.p = m.p; l.v = m.v; l.yaw = m.yaw; l.bank = m.bank; l.pitch = m.pitch; l.flug = m.rideFlap; l.luft = m.rideAir; l.reiter = k; l.wild = m.rideWild; l.bal = m.rideBal; return l;
}
void Greif::init(Game&) { *this = Greif{}; p = horstP(); }
void Greif::loaded(Game& g, bool) { if (st == GrSt::Getragen && who >= 0 && who < int(g.players.size()) && g.players[size_t(who)].m.mode == Move::Ride) return; if (len2(p) < 1) p = horstP(); }

// ------------------------------------------------------------------ Wohin er nicht kommt
struct Sperre { V3 p; float r, zu, zo; };
static const std::vector<Sperre>& sperren() { // Kampfplaetze der Hueter und das Sonnenrad: dort geht es zu Fuss weiter
	static const std::vector<Sperre> v = [] { std::vector<Sperre> o; for (const ArenaDef& a : arenas()) if (const V3 c{a.p.x, a.p.y, a.z}; fernAt(c) == Fern::Kein && realmAt(c) != Realm::Deep) o.push_back({c, a.r + 7.f, a.z - 14.f, a.z + 42.f}); o.push_back({kCrown, 54.f, kCrown.z - 70.f, kCrown.z + 80.f}); return o; }(); return v;
}
static const Sperre* sperreAn(V3 p, float m = 0) { for (const Sperre& s : sperren()) if (p.z > s.zu && p.z < s.zo && distXY(p, s.p) < s.r + m) return &s; return nullptr; }
const char* Greif::zuFuss(const Game& g, V3 q) const {
	if (fernAt(q) != Fern::Kein) return "Hinter die Portale reicht kein Ruf."; if (realmAt(q) == Realm::Deep || q.z < -16.f) return "Unter dem Fels gibt es für ihn keinen Himmel.";
	if (sperreAn(q, 3.f) || g.nyx.on() || (g.aur.on() && distXY(q, kCrown) < 110)) return "Auf einen Kampfplatz folgt er dir nicht."; if (const WardenFight* w = g.mod.hueter.near(q); w && w->st != WSt::Sleep && w->st != WSt::Down) return "Nicht mitten im Kampf.";
	if (realmAt(q) == Realm::Valley && stormAt(shutLands(g.f), q.x, q.y) > kStormEdge) return "Im Sturm hört er dich nicht."; if (g.world.shelter(q + V3{0, 0, .4f}) > .5f) return "Unter einem Dach kann er nicht landen. Geh ins Freie."; return nullptr;
}
bool Greif::platz(const Game& g, V3 um, float y, V3& at) const { // eben, trocken und oben offen
	const auto& c = g.world.col; for (float r : {4.4f, 6.5f, 9.f}) for (int i = 0; i < 9; ++i) { const float a = y + (i & 1 ? 1.f : -1.f) * (.55f + .62f * float(i / 2)); const V3 q = um + yawDir(a) * r; const RayHit h = c.ray(q + V3{0, 0, 4.f}, {0, 0, -1}, 9.f, true); if (!h.hit || h.n.z < .82f || std::fabs(h.p.z - um.z) > 2.6f) continue;
		if (const WaterHit w = g.world.waterAt(h.p + V3{0, 0, .1f}); w.in && w.z > h.p.z + .5f) continue; std::vector<Contact> stoss; c.capsule(h.p + V3{0, 0, 1.35f}, h.p + V3{0, 0, 2.7f}, 1.05f, stoss); if (!stoss.empty() || c.ray(h.p + V3{0, 0, 1.f}, {0, 0, 1}, 16.f, true).hit || sperreAn(h.p)) continue; at = h.p; return true; } return false;
}

// ------------------------------------------------------------------ Bewegung ohne Reiter
void Greif::flieg(V3 to, float tempo, float dt, bool landen) {
	const V3 d = to - p; const float l = len(d); const V3 want = landen ? d * std::min(1.f, 1.35f / std::max(.4f, l)) * std::min(tempo, 1.2f + l * .75f) * (1 / 1.35f) * std::min(1.f, std::max(l, .4f)) : norm(d) * tempo; v = damp(v, clampLen(want, tempo), landen && l < 12 ? 3.4f : 1.8f, dt); p += v * dt; const float s = len(flat(v)), y0 = yaw;
	if (s > 1.2f) yaw = wrapPi(yaw + clampf(wrapPi(yawOf(v) - yaw), -2.6f * dt, 2.6f * dt)); bank = damp(bank, clampf(wrapPi(yaw - y0) / std::max(dt, 1e-3f) * .55f, -1, 1), 3, dt); pitch = damp(pitch, std::atan2(v.z, std::max(3.f, s)), 3, dt); flug = damp(flug, v.z > 1.f || s < 8.f ? 1.f : .2f, 3, dt); luft = true;
}
void Greif::auf(Game& g, int pl) { // wer sitzt, bestimmt der Gastgeber; hinsetzen muss sich jeder auf seinem Rechner selbst
	Player& P = g.players[size_t(pl)]; const bool wild = !zahm(g); who = pl; ruf = hinten = -1; aufT = 0; sass = false; set(GrSt::Getragen); const V3 d = yawDir(yaw); if (P.ready) { P.cast.st = Cast::Idle; P.m.mount(p, yaw, luft, wild, kraft); } else g.emit(EvKind::Effect, pl, p, luft ? "greif.auf.luft" : "greif.auf", std::to_string(pl), wild ? -1.f : kraft, d);
	if (wild) g.emit(EvKind::Toast, pl, p, "Kippt er nach rechts, lenke nach links. Bleib oben!");
}
void Greif::feel(Game& g, const GameEvent& e, int local) {
	if (e.kind == EvKind::Effect && e.a == "greif.mit" && local >= 0 && e.b == std::to_string(local)) { Player& P = g.players[size_t(local)]; if (P.m.mode == Move::Ride) return; P.cast.st = Cast::Idle; P.m.mount(p, yaw, false, false, kraft); P.m.rideHinten = true; st = GrSt::Getragen; who = e.k >= 0 && e.k < float(g.players.size()) ? int(e.k + .1f) : -1; hinten = local; return; }
	if (e.kind != EvKind::Effect || e.a.rfind("greif.auf", 0) != 0 || local < 0 || e.b != std::to_string(local)) return; Player& P = g.players[size_t(local)]; P.cast.st = Cast::Idle; P.m.mount(e.p, yawOf(e.d), e.a.size() > 9, e.k < 0, e.k < 0 ? 1.f : sat(e.k)); }
bool Greif::absitzen(Game& g, int pl) { Mover& m = g.players[size_t(pl)].m; return m.mode == Move::Ride && m.dismount(g.world); }

const char* Greif::rufen(Game& g, int pl) { // laeuft beim Gastgeber (order) und fuer das Absitzen auch beim Reiter selbst
	Player& P = g.players[size_t(pl)]; if (P.m.mode == Move::Ride) return P.m.rideWild >= 0 ? "Jetzt heisst es oben bleiben." : P.m.rideAir ? "Erst landen. Wer nicht warten mag, springt mit dem Gleiter ab." : P.ready && !absitzen(g, pl) ? "" : nullptr;
	if (!zahm(g)) return stufe(g) || g.f.has("greif.gesehen") ? "Noch hört er nicht auf dich." : ""; if (P.fight.down > 0) return ""; if (who >= 0 && who != pl && st == GrSt::Getragen) return "Er trägt gerade jemand anderen."; if (g.parcel.who == pl) return "Deine Hände sind voll."; if (const char* w = zuFuss(g, P.m.p)) return w;
	const Move m = P.m.mode; const bool fall = (m == Move::Glide || m == Move::Air) && !g.world.col.ray(P.m.p + V3{0, 0, .3f}, {0, 0, -1}, 11.f).hit; if (!fall) { if (m == Move::Climb || m == Move::Swim || m == Move::Swing || m == Move::Chute || m == Move::Mantle || m == Move::Sit) return "Dafür brauchst du festen Boden oder freien Himmel."; if (!platz(g, P.m.p, P.m.yaw, ziel)) return "Hier ist kein Platz zum Landen."; }
	if (st == GrSt::Wartet && dist(p, P.m.p) < 9.f) return "Er steht neben dir."; if (dist(p, P.m.p) > kRufWeit + 30 || (st == GrSt::Heim && t > 5)) { const float a = P.m.yaw + kPi + 1.1f, weit = m == Move::Air && P.m.v.z < -8.f ? .4f : 1.f; /* wer faellt, hat keine Zeit */ p = P.m.p + yawDir(a) * (kRufWeit * weit) + V3{0, 0, 46.f * weit}; if (realmAt(P.m.p) == Realm::Valley) p.z = std::min(p.z, std::max(P.m.p.z + 12.f, kDeckZ - 20.f)); v = norm(P.m.p - p) * kAnflug; yaw = yawOf(v); }
	ruf = pl; set(GrSt::Ruf); luft = true; g.emit(EvKind::Effect, -1, p, "greif.schrei", {}, 1); return nullptr;
}
bool Greif::order(Game& g, int pl, const std::string& cmd, int, V3, float) { if (cmd != "rufen") return false; if (const char* w = rufen(g, pl)) { if (*w) g.emit(EvKind::Toast, pl, g.players[size_t(pl)].m.p, w); return false; } return true; }

// ------------------------------------------------------------------ Handgriffe
void Greif::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Player& P = g.players[size_t(pl)]; if (P.m.mode == Move::Ride) { if (!P.m.rideAir && P.m.rideWild < 0 && P.m.rideV < .6f) add("greif.ab", "Absitzen", P.m.p + V3{0, 0, 1.2f}, 3.f, false, 0, nullptr); return; } if (realmAt(P.m.p) != Realm::Sky && !zahm(g)) return;
	const int s = stufe(g); const V3 H = horstP(); if (!s && !g.f.has("greif.feder")) add("greif.feder", "Goldene Feder aufheben", federP() + V3{0, 0, .6f}, 1.9f, false, .8f, nullptr); if (s == 1) add("greif.nest", "Feder in den Horst legen", H + V3{0, 0, .5f}, 2.4f, false, .8f, nullptr);
	if (st == GrSt::Getragen && zahm(g) && who >= 0 && who < int(g.players.size()) && who != pl && hinten < 0) if (const Mover& L = g.players[size_t(who)].m; L.mode == Move::Ride && !L.rideAir && L.rideV < .6f) add("greif.mit", "Hinten aufsitzen", L.p + V3{0, 0, 1.2f}, 3.3f, false, .6f, g.parcel.who == pl ? "Deine Hände sind voll." : P.fight.down > 0 ? "" : nullptr);
	const bool da = (st == GrSt::Horst || st == GrSt::Wartet) && !luft; if (!da) return; const V3 hals = p + yawDir(yaw) * .75f + V3{0, 0, 1.3f};
	if (s == 2) { if (trau >= 1) add("greif.hand", "Die Hand an seinen Hals legen", hals, 2.7f, false, 1.f, nullptr); } else if (s >= 3) add("greif.auf", s == 3 ? "Auf seinen Rücken steigen" : "Aufsitzen", p + V3{0, 0, 1.2f}, 3.3f, false, .6f, g.parcel.who == pl ? "Deine Hände sind voll." : P.fight.down > 0 ? "" : nullptr);
}
bool Greif::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id.rfind("greif.", 0) != 0) return false; ok = true; Player& P = g.players[size_t(pl)]; const std::string w = id.substr(6);
	if (w == "ab") { if (P.ready) ok = absitzen(g, pl); }
	else if (w == "feder") { g.f.set("greif.feder", 1); g.emit(EvKind::Sound, -1, at, "greif.feder"); g.emit(EvKind::Step, -1, at, "Eine Feder aus Sonne", "Sie ist so lang wie dein Arm und noch warm. Drüben auf der Dämmerinsel fehlt sie jemandem."); }
	else if (w == "nest") { g.f.set("greif.feder", 2); set(GrSt::Flucht); ruhe = 0; g.emit(EvKind::Sound, -1, at, "greif.feder"); g.emit(EvKind::Step, -1, at, "Zurückgebracht", "Über dir verstummt der Flügelschlag. Tritt vom Horst zurück und lass ihn landen."); }
	else if (w == "hand") { g.f.set("greif.nah", 1); g.emit(EvKind::Effect, -1, at, "greif.trau", {}, 1); g.emit(EvKind::Step, -1, at, "Er hält still", "Unter den Federn schlägt ein ruhiges, grosses Herz. Jetzt fehlt nur noch der Mut."); }
	else if (w == "mit") { hinten = pl; mitT = 0; sassH = false; if (P.ready) { P.cast.st = Cast::Idle; P.m.mount(p, yaw, false, false, kraft); P.m.rideHinten = true; } else g.emit(EvKind::Effect, pl, p, "greif.mit", std::to_string(pl), float(who)); }
	else if (w == "auf") auf(g, pl); else ok = false; return true;
}

// ------------------------------------------------------------------ Takt
void Greif::horst(Game& g, float dt) { // noch nicht gezaehmt: wie nah kommt jemand, und wie schnell
	const V3 H = horstP(); const int s = stufe(g); float d = 1e9f, tempo = 0; V3 wo; for (const Player& P : g.players) if (P.used) if (const float l = dist(P.m.p, H); l < d) { d = l; tempo = len(P.m.v); wo = P.m.p; }
	if (st == GrSt::Horst) { luft = false; p = H; v = {}; flug = damp(flug, 0, 4, dt); bank = damp(bank, 0, 4, dt); pitch = damp(pitch, 0, 4, dt); if (d < 60) yaw = wrapPi(yaw + clampf(wrapPi(yawOf(wo - H) - yaw), -.8f * dt, .8f * dt));
		auto scheu = [&](const char* text) { set(GrSt::Flucht); luft = true; v = {0, 0, 7.f}; ruhe = 0; trau = std::max(0.f, trau - .5f); starr = 0; g.emit(EvKind::Effect, -1, p, "greif.scheu", {}, 1); if (text) g.emit(EvKind::Toast, -1, p, text); };
		if (s < 2) { if (d < kScheu) { const bool neu1 = !g.f.has("greif.gesehen"); scheu(nullptr); if (neu1) { g.f.set("greif.gesehen", 1); g.emit(EvKind::Step, -1, H, "Ein Schatten aus Gold", g.f.has("greif.feder") ? "Er flieht vor dir. Vielleicht erkennt er seine Feder." : "Ein Greif, scheu wie das Licht selbst. In seinem Gefieder klafft eine Lücke, und der Wind steht nach Norden, zum Abendgarten hinüber."); } } return; }
		if (s >= 3) { trau = 1; starr = 0; return; }
		// ruhig naehern: gehen darf man, solange er schaut; hebt er den Kopf, heisst es stillstehen
		if (d > kScheuNah) { trau = std::max(0.f, trau - .03f * dt); starr = 0; scharr = 3; return; }
		if (tempo > 5.8f) { scheu("Zu schnell. Er kommt wieder, wenn es ruhig wird."); return; } if (starr > 0) { starr -= dt; if (starr < 1.25f && tempo > .5f) { trau -= dt * (.35f + .16f * tempo); if (trau <= 0) { scheu("Er hatte den Kopf gehoben. Dann heisst es stillstehen."); return; } } if (starr <= 0) scharr = rng.range(3.2f, 5.f); }
		else { if ((scharr -= dt) <= 0) { starr = 2.f; g.emit(EvKind::Effect, -1, p + V3{0, 0, 3.f}, "greif.lauscht", {}, 1); } if (tempo > 2.6f) trau = std::max(0.f, trau - .22f * dt); else trau = std::min(1.f, trau + dt * mix(.12f, .03f, smooth(4.f, kScheuNah, d))); }
		if (d < 2.2f && trau < .35f) scheu("Zu nah, zu früh."); return; }
	if (st == GrSt::Flucht) { const float a = t * .42f + 1.f, R = 30.f; ruhe = d > (s < 2 ? 44.f : 7.5f) ? ruhe + dt : 0; if (ruhe > (s < 2 ? 5.f : 1.6f) && t > 4) { if (dist(p, H) < 1.f && len(v) < 2.5f) { p = H; v = {}; set(GrSt::Horst); luft = false; scharr = 3; g.emit(EvKind::Effect, -1, p, "greif.landet", {}, .5f); } else flieg(distXY(p, H) > 6 ? H + V3{0, 0, 5.f} : H, 13.f, dt, true); } else flieg(H + yawDir(a) * R + V3{0, 0, 24.f + 3 * std::sin(t * .6f)}, 14.f, dt, false); return; }
	set(GrSt::Flucht);
}
void Greif::tick(Game& g, float dt) {
	t += dt; sagT = std::max(0.f, sagT - dt); if (g.authority) mit = false; if (!g.authority) { // Gast: der Meldung folgen
		alter += dt; if (st == GrSt::Getragen && who >= 0) { const Lage l = lage(g); if (l.reiter >= 0) { p = l.p; v = l.v; yaw = l.yaw; } return; } if (neu) { V3 to = np + nv * std::min(alter, .3f); float ty = nyaw; mit = nmit; if (const Fahrt& F = g.world.col.fahrt; nmit && F.on()) { to = F.aussen(np); ty += yawOf(F.jetzt.x.dir({1, 0, 0})); } if (dist(p, to) > 25) p = to; p = damp(p, to, 9, dt); v = nv; yaw = wrapPi(yaw + wrapPi(ty - yaw) * (1 - std::exp(-8 * dt))); } return; }
	if (st == GrSt::Getragen) { // wohin der Reiter ihn traegt, steht in dessen Mover
		aufT += dt; mitT += dt; const auto reitet = [&](int k) { return k >= 0 && k < int(g.players.size()) && g.players[size_t(k)].used && g.players[size_t(k)].m.mode == Move::Ride; }; if (hinten >= 0) { if (reitet(hinten)) sassH = true; else if (sassH || mitT > 2.f || !g.players[size_t(hinten)].used) hinten = -1; }
		const bool da = who >= 0 && who < int(g.players.size()) && g.players[size_t(who)].used; const Mover* m = da ? &g.players[size_t(who)].m : nullptr; if (m && m->mode == Move::Ride) { p = m->p; v = m->v; yaw = m->yaw; bank = m->bank; pitch = m->pitch; flug = m->rideFlap; luft = m->rideAir; kraft = m->rideKraft; sass = true;
			if (!zahm(g) && m->rideWild < 0 && aufT > kWildLen - 1.5f) { g.f.set("greif.zahm", 1); kraft = 1; g.emit(EvKind::Effect, -1, p, "greif.zahm", {}, 1); g.emit(EvKind::Step, -1, p, "Der Sonnengreif trägt dich", "Von heute an kommt er, wenn du rufst, überall unter freiem Himmel."); } return; }
		if (m && !sass && aufT < 2.f) return; const int war = who; if (hinten >= 0 && hinten != who && reitet(hinten)) { who = hinten; hinten = -1; sass = true; return; } // der Lenker ist weg: wer hinten sitzt, rutscht nach vorn
		who = hinten = -1; if (zahm(g)) { if (luft) { set(GrSt::Heim); ruf = war; } else { set(GrSt::Wartet); v = {}; mit = m && m->mit; } } else { set(GrSt::Flucht); luft = true; ruhe = 0; if (sass) g.emit(EvKind::Toast, war, p, "Abgeworfen. Er kreist und schaut, ob du wiederkommst."); } return; }
	kraft = std::min(1.f, kraft + dt * .085f); if (!zahm(g)) { horst(g, dt); return; }
	if (st == GrSt::Ruf) { if (ruf < 0 || ruf >= int(g.players.size()) || !g.players[size_t(ruf)].used || t > 25) { set(GrSt::Heim); return; } Player& P = g.players[size_t(ruf)]; const Move md = P.m.mode; const bool fall = md == Move::Glide || md == Move::Air, frei = fall && !g.world.col.ray(P.m.p + V3{0, 0, .3f}, {0, 0, -1}, 5.f).hit;
		if (frei) { const V3 to = P.m.p + P.m.v * .25f - V3{0, 0, 1.5f}; if (dist(p, to) < 3.4f && !zuFuss(g, P.m.p)) { p = P.m.p - V3{0, 0, 1.2f}; yaw = P.m.yaw; luft = true; auf(g, ruf); return; } flieg(to, std::max(kAnflug + 14.f, len(P.m.v) + 26.f), dt, false); return; } // unter dem Gleiter aufnehmen
		if (md == Move::Ride) { set(GrSt::Heim); return; } if (t < .1f || (len2(ziel) > 0 && distXY(ziel, P.m.p) > 14.f)) { V3 z; if (platz(g, P.m.p, P.m.yaw, z)) ziel = z; else if (distXY(ziel, P.m.p) > 40) { set(GrSt::Heim); return; } }
		const float h = distXY(p, ziel); if (h < .8f && p.z - ziel.z < .5f) { p = ziel; v = {}; luft = false; set(GrSt::Wartet); ruf = -1; g.emit(EvKind::Effect, -1, p, "greif.landet", {}, .6f); return; } flieg(h > 9 ? ziel + V3{0, 0, std::min(16.f, h * .45f)} : ziel, h > 30 ? kAnflug : 12.f, dt, true); if (p.z < ziel.z) p.z = ziel.z; return; }
	if (st == GrSt::Wartet) { luft = false; flug = damp(flug, 0, 4, dt); bank = damp(bank, 0, 5, dt); pitch = damp(pitch, 0, 5, dt); v = {}; if (const RayHit h = g.world.col.ray(p + V3{0, 0, 1.2f}, {0, 0, -1}, 6.f); h.hit) { p.z = damp(p.z, h.p.z, 10, dt); mit = h.flags & kTriFahrt; } float d = 1e9f; V3 wo; for (const Player& P : g.players) if (P.used) if (const float l = dist(P.m.p, p); l < d) { d = l; wo = P.m.p; } if (d > 5 && d < 40 && std::fabs(wrapPi(yawOf(wo - p) - yaw)) > 1.2f) yaw = wrapPi(yaw + clampf(wrapPi(yawOf(wo - p) - yaw), -.9f * dt, .9f * dt)); if (d > 75 || (t > 240 && d > 20)) { luft = true; set(GrSt::Heim); } return; }
	if (st == GrSt::Heim) { if (t < 7) { flieg(p + yawDir(yaw) * 30.f + V3{0, 0, 16.f}, 20.f, dt, false); return; } p = horstP(); v = {}; luft = false; yaw = 1.2f; bank = pitch = flug = 0; set(GrSt::Horst); return; }
	p = horstP(); luft = false; v = {}; flug = damp(flug, 0, 4, dt); if (st != GrSt::Horst) set(GrSt::Horst);
}

void Greif::trag(const Game& g, const Fahrt& a, const Fahrt& b) {
	if (!a.on() || !b.on()) return; const auto um = [&](V3 q) { return b.aussen(a.innen(q)); }; const float d = wrapPi(yawOf(b.jetzt.x.dir({1, 0, 0})) - yawOf(a.jetzt.x.dir({1, 0, 0})));
	if (st == GrSt::Wartet && mit) { const V3 r = len2(mitW - p) == 0 ? mitR : a.innen(p); p = b.aussen(r); mitR = r; mitW = p; yaw = wrapPi(yaw + d); return; }
	if (st == GrSt::Getragen && who >= 0 && who < int(g.players.size())) if (const Mover& m = g.players[size_t(who)].m; m.mode == Move::Ride && m.mit) { p = m.p; yaw = m.yaw; return; } // beim Absitzen bleibt er genau dort stehen
	if (st == GrSt::Ruf && ruf >= 0 && ruf < int(g.players.size()) && g.players[size_t(ruf)].m.mit) { if (dist(p, ziel) < 24.f) { p = um(p); yaw = wrapPi(yaw + d); } ziel = um(ziel); }
}

void Greif::mitreiter(Game& g, float dt) {
	for (int k = 0; k < int(g.players.size()); ++k) {
		Player& P = g.players[size_t(k)]; Mover& m = P.m; if (!P.used || m.mode != Move::Ride || !m.rideHinten) continue; const bool trk = st == GrSt::Getragen && who >= 0 && who < int(g.players.size()) && who != k; const Player* L = trk ? &g.players[size_t(who)] : nullptr;
		if (L && L->used && L->m.mode == Move::Ride && !L->m.rideHinten) { m.mitreiten(L->m); continue; } if (!P.ready) continue; // fremde Figur: ihr eigener Rechner entscheidet
		if (st == GrSt::Getragen && ((who == k && m.modeTime > 1.f) || (hinten == k && who != k))) { m.uebernehmen(); sagT = 6; sagen = "Jetzt lenkst du."; continue; }
		if (m.modeTime > 1.5f) { m.mode = Move::Air; m.modeTime = 0; m.rideAir = m.rideHinten = false; m.p.z += 1.6f; } else if (m.rideAir) m.p += m.v * dt; // der Greif ist ohne ihn fort
	}
}

// ------------------------------------------------------------------ Grenzen unter dem Reiter, auf seinem eigenen Rechner
void Greif::grenzen(Game& g, int pl, V3 from, float dt) {
	Player& P = g.players[size_t(pl)]; Mover& m = P.m;
	if (m.mode != Move::Ride) { // wer zu Fuss kommt, geht um ihn herum statt durch ihn hindurch
		if ((st != GrSt::Horst && st != GrSt::Wartet) || luft || !sichtbar(g) || std::fabs(m.p.z - p.z) > 1.7f || (m.mode != Move::Ground && m.mode != Move::Air)) return; const V3 f = yawDir(yaw), d = flat(m.p - p), n0{-f.y, f.x, 0}, w = d - f * clampf(dot(d, f), -.95f, .85f); const float D = len(w), tief = .92f - D; if (tief <= 0) return;
		const V3 n = D > .02f ? w * (1 / D) : n0, da = m.p + V3{0, 0, .9f}; const float weg = std::min(tief, 5.f * dt); if (!g.world.col.ray(da, n, weg + Mover::R).hit) m.p += n * weg; if (const float vn = dot(m.v, n); vn < 0) m.v -= n * vn; return; }
	auto sag = [&](const char* w) { if (sagT <= 0) { sagT = 6; sagen = w; } }; if (P.fight.down > 0) { m.mode = Move::Air; m.modeTime = 0; m.rideAir = m.rideHinten = false; m.rideWild = -1; m.p.z += 1.6f; return; } if (m.rideWild >= 0 || m.rideHinten) return;
	// ueber verschlossenen Laendern traegt nur der Himmel: durch die Wolken hinunter geht es dort nicht. Im Tal selbst haelt ihn derselbe Sturm auf wie jeden (Game::regionHold)
	if (realmAt(from) == Realm::Sky || realmAt(m.p) == Realm::Sky) if (m.p.z < kWolke && stormAt(shutLands(g.f), m.p.x, m.p.y) > kStormEdge) { m.p.z = std::max(m.p.z, std::max(from.z, kWolke - 6.f)); m.p.z = damp(m.p.z, kWolke, 3, dt); m.v.z = std::max(m.v.z, 0.f); m.pitch = std::max(m.pitch, .06f); sag("Unter den Wolken tobt noch der Sturm. Hier geht er nicht hinunter."); }
	if (const Sperre* s = sperreAn(m.p)) { const V3 n = norm(flat(m.p - s->p), {1, 0, 0}); const float rein = std::max(0.f, dot(from - m.p, n)), tief = s->r - distXY(m.p, s->p); m.p += n * std::min(tief, rein + 9.f * dt); const float vn = dot(m.v, n); if (vn < 0) { m.v -= n * vn; m.rideV = std::max(5.f, len(m.v)); if (m.rideAir) m.yaw = wrapPi(m.yaw + clampf(wrapPi(yawOf(m.v) - m.yaw), -3 * dt, 3 * dt)); } sag("Um den Kampfplatz macht er einen Bogen. Dorthin gehst du zu Fuss."); }
	if (const float tief = -14.f; realmAt(m.p) != Realm::Sky && m.p.z < tief && inChasm(m.p)) { m.p.z = std::max(from.z, m.p.z); m.v.z = std::max(0.f, m.v.z); m.pitch = std::max(m.pitch, .25f); sag("In den Schlund folgt er dir nicht. Spring ab, wenn du hinunter willst."); }
	dachT = !m.rideAir && g.world.shelter(m.p + V3{0, 0, .4f}) > .6f && g.world.col.ray(m.p + V3{0, 0, 1.f}, {0, 0, 1}, 9.f, true, true).hit ? dachT + dt : 0; if (dachT > .5f) { dachT = 0; if (m.dismount(g.world)) sag("Unter ein Dach kommt er nicht mit."); }
}

// ------------------------------------------------------------------ Netz
bool Greif::put(const Game& g, int pl, int part, std::string& out) const {
	if (part > 0) return false; const bool nah = dist(g.players[size_t(pl)].m.p, p) < 420; const Fahrt& F = g.world.col.fahrt; const bool m = mit && st == GrSt::Wartet && F.on(); const V3 q = m ? F.innen(p) : p; const float qy = m ? yaw - yawOf(F.jetzt.x.dir({1, 0, 0})) : yaw; wire::Out o; o.u8(int(st)).u8(who + 1).u8(hinten + 1).u8((luft ? 1 : 0) | (m ? 2 : 0)).u8(int(sat(kraft) * 255)); o.u8(nah ? 1 : 0); if (nah) o.qv(q, wire::kSpan).qv(v, 60).q(wrapPi(qy), kPi).q8(bank, 2).q8(pitch, 2).u8(int(sat(flug) * 255)).u8(int(sat(trau) * 255)).u8(int(clampf(starr * 100, 0, 255))); out = std::move(o.b); return true;
}
bool Greif::get(Game& g, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; const int s = r.u8(), w = r.u8() - 1, h = r.u8() - 1, l = r.u8(), k = r.u8(), nah = r.u8(); V3 q, qv; float y = 0, bk = 0, pt = 0; int fl = 0, tr = 0, sr = 0; if (nah) { q = r.qv(wire::kSpan); qv = r.qv(60); y = r.q(kPi); bk = r.q8(2); pt = r.q8(2); fl = r.u8(); tr = r.u8(); sr = r.u8(); }
	if (!r.end() || s >= int(GrSt::Count) || w >= int(g.players.size()) || h >= int(g.players.size()) || (nah && !wire::inWorld(q))) return false; set(GrSt(s)); who = w; hinten = h; luft = l & 1; kraft = float(k) / 255; if (!nah) { neu = false; alter = 99; return true; }
	np = q; nv = qv; nyaw = y; const Fahrt& F = g.world.col.fahrt; nmit = (l & 2) && F.on(); bank = bk; pitch = pt; flug = float(fl) / 255; trau = float(tr) / 255; starr = float(sr) / 100; alter = 0; if (!neu) { p = nmit ? F.aussen(np) : np; yaw = nmit ? wrapPi(nyaw + yawOf(F.jetzt.x.dir({1, 0, 0}))) : nyaw; } neu = true; return true;
}
} // namespace aether
