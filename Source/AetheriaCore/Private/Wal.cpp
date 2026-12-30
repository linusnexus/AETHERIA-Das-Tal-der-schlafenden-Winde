#include "Aether/Wal.h"
#include "Aether/Game.h"
#include "Zeile.h"

namespace aether {
int Wal::weg(const Facts& f) { return int(f.get("wal.tal")); }
bool Wal::hoch(const Facts& f) { return f.get("wal.hoch") > 0 && f.get("wal.hoch") == f.get("wal.tal"); }
void Wal::stell(Game& g) {
	const Fahrt& G = walGrund(); const int t = weg(g.f); const bool h = hoch(g.f); if (!jetzt.on()) jetzt = G; jetzt.jetzt = walLage(g.time, t, h); jetzt.bald = walLage(g.time + double(jetzt.vor), t, h); g.world.col.fahrt = jetzt;
	Seat* s = nullptr; for (Seat& q : g.world.seats) if (q.id == "wal.bank") s = &q; if (!s) { g.world.seats.push_back({"wal.bank", {}, 0, {}, false}); s = &g.world.seats.back(); } s->p = jetzt.aussen(kWalBank); s->up = jetzt.aussen(kWalBank - V3{0, .75f, 0}); s->yaw = yawOf(jetzt.jetzt.x.dir({0, -1, 0})); // nach einem Umbau der Welt fehlt er kurz
}
void Wal::init(Game& g) { stell(g); }

void Wal::tick(Game& g, float) {
	if (g.authority) { // der Gastgeber entscheidet kurz vor der Gabelung: bei schoenem Wetter hinunter, dann erst wieder nach einer ganzen Runde am Himmel
		const double T = walRunde(), n = std::floor(g.time / T), rest = walAb() - (g.time - n * T); const int war = weg(g.f); const bool frei = war <= 0 || double(war) - 1 > n || g.time > double(war - 1) * T + walAb() + walTalzeit() + T * .5;
		if (rest > 3 && rest < 25 && frei && g.weather == Weather::Clear && g.weatherT > 200 && n < 1e6) { g.f.set("wal.tal", float(n + 1)); g.f.set("wal.hoch", g.f.has("himmel.offen") ? 0.f : float(n + 1)); }
	}
	const Fahrt alt = jetzt; stell(g); for (Player& P : g.players) P.m.trag(alt, jetzt); g.mod.greif.trag(g, alt, jetzt); // wer daraufsteht, faehrt mit, auch wer gerade nicht spielt
	if (const float k = walStoss(g.time); k > .05f) { const V3 a = jetzt.aussen({kWalBlasloch.x, kWalBlasloch.y, walOben(kWalBlasloch.x, 0)}); g.updrafts.push_back({"wal", a, a + jetzt.jetzt.x.dir({-.10f, 0, 1}) * 40.f, 7.f, 20.f * k, true}); }
	drauf.clear(); for (const Player& P : g.players) if (P.m.mit && !P.id.empty()) drauf.push_back({P.id, P.m.ruhe(jetzt), wrapPi(P.m.yaw - yawOf(jetzt.jetzt.x.dir({1, 0, 0})))});
	if (!g.authority) return;
	for (size_t i = 0; i < g.players.size(); ++i) if (const Player& P = g.players[i]; P.used) {
		if (!g.f.has("wal.gesehen") && dist(P.m.p, jetzt.jetzt.x.p) < 210 && realmAt(P.m.p) == Realm::Sky && g.world.shelter(P.m.p + V3{0, 0, .4f}) < .5f) { g.f.set("wal.gesehen", 1); g.emit(EvKind::Step, -1, P.m.p, "Der Himmelswal", "Er ist älter als die Inseln und singt, wenn er vorbeizieht. Auf seinem Rücken wächst Moos."); }
		if (!g.f.has("wal.betreten") && P.m.mit && P.m.grounded()) { g.f.set("wal.gesehen", 1); g.f.set("wal.betreten", 1); g.emit(EvKind::Step, -1, P.m.p, "Auf dem Rücken des Wals", "Er trägt dich, wohin er zieht. Die Gärtner haben hier einen Unterstand gelassen, mit Bank und Laterne."); }
	}
}

// ------------------------------------------------------------------ Handgriffe
bool Wal::perle(const Game& g, int pl) { const float t = g.f.get("p." + g.players[size_t(pl)].id + ".wal.perle"); return t <= 0 || g.day + 1 >= t + float(kWalFundTage) || g.day + 1 < t; }
static V3 muschel(const Fahrt& F) { return F.aussen({kWalMuschel.x, kWalMuschel.y, walOben(kWalMuschel.x, kWalMuschel.y) + .45f}); }
void Wal::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Player& P = g.players[size_t(pl)]; if (!jetzt.on() || !P.m.mit || P.m.mode == Move::Ride) return;
	add("wal.rast", g.hour > 5.5f && g.hour < 18.f ? "Rasten bis zum Abend" : "Rasten bis zum Morgen", jetzt.aussen(kWalLampe + V3{0, 0, .2f}), 1.7f, false, .1f, nullptr); add("wal.tafel", "Tafel der Gärtner lesen", jetzt.aussen({kWalTafel.x, kWalTafel.y, walOben(kWalTafel.x, kWalTafel.y) + .85f}), 1.6f, false, 0, nullptr);
	add("wal.perle", "Perle aus der Muschel nehmen", muschel(jetzt), 1.7f, false, .1f, perle(g, pl) ? nullptr : "Die Muschel ist noch zu. Eine Perle braucht ihre Tage.");
}
bool Wal::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id.rfind("wal.", 0) != 0) return false; ok = false; Player& P = g.players[size_t(pl)];
	if (id == "wal.tafel") { ok = true; g.emit(EvKind::Dialog, pl, at, "Tafel der Gärtner", "«Wir haben ihn nicht gezähmt. Er hat gewartet, bis wir oben waren.»"); g.emit(EvKind::Dialog, pl, at, "Tafel der Gärtner", "«Bei klarem Wetter taucht er unter die Wolken und zieht einmal über das Tal. Wer bleiben will, bleibt. Die Laterne brennt für alle.»"); return true; }
	if (id == "wal.rast") {
		if (!g.mod.hueter.fights.empty() || g.nyx.fighting() || g.aur.fighting()) { g.emit(EvKind::Toast, pl, at, "Jetzt schläft niemand. Irgendwo wird gerade gekämpft."); return true; } const bool abend = g.hour > 5.5f && g.hour < 18.f; g.skipTo(abend ? 19.6f : 6.6f); g.refresh(); g.f.set("wal.gerastet", 1);
		for (size_t k = 0; k < g.players.size(); ++k) { Player& Q = g.players[k]; if (!Q.used) continue; if (!Q.m.mit) { g.emit(EvKind::Toast, int(k), Q.m.p, abend ? "Es wird Abend." : "Ein neuer Morgen."); continue; } Q.m.stamina = Q.m.breath = 1; if (Q.fight.down <= 0) Q.fight.light = std::max(Q.fight.light, g.maxLight()); g.mod.handel.tonic({Q.id, "Ausgeruht", 1, Boon::Wind, kLotRest, kMealTime}); g.emit(EvKind::Toast, int(k), at, abend ? "Der Wal hat dich in den Abend getragen. Du bist ausgeruht." : "Der Wal hat dich in den Morgen getragen. Du bist ausgeruht."); }
		g.emit(EvKind::Effect, -1, jetzt.jetzt.x.p, "wal.ruf", {}, 1); ok = true; return true;
	}
	if (id == "wal.perle") {
		if (!perle(g, pl)) return true; const std::string merk = "p." + P.id + ".wal.perle"; const bool erst = !g.f.has(merk); g.f.set(merk, g.day + 1); const int L = std::max(1, g.mod.rpg.level(g, pl)); const std::string m = matFor(L); g.mod.tasche.grant(g, pl).mats[m] += 3; g.mod.rpg.gain(g, pl, 0, std::floor(60 * std::pow(1.05f, float(L - 1))), at); std::string t = "Dazu 3 × " + std::string(matName(m)) + ".";
		if (erst) { Gear q = g.mod.tasche.roll({Source::Chest, "wal", L, 2, at, pl}, .3f, "talisman.ausdauer"); t = "Sie passt an eine Schnur: " + q.name() + ". " + t; g.mod.tasche.put(g, pl, std::move(q)); }
		if (const std::string kette = "p." + P.id + ".wal.anker"; !g.f.has(kette)) { g.f.set(kette, 1); g.mod.tasche.gift(g, namedAt("wal"), L, at, pl); t += " Darunter lag etwas Schweres."; } // auch wer die Perle schon kennt, findet ihn noch
		g.emit(EvKind::Step, pl, at, "Eine Windperle", t + " In ein paar Tagen ist die nächste gewachsen."); g.emit(EvKind::Effect, -1, at, "wal.perle", {}, 1); ok = true; return true;
	}
	return true;
}

// ------------------------------------------------------------------ Spielstand: wer mitfaehrt, steht in Ruhelage darin
void Wal::setz(const Game& g, Mover& m, V3 r, float yaw) const {
	const Fahrt& F = g.world.col.fahrt; if (!F.on()) return; const auto passt = [&](V3& q) { const RayHit h = F.c->ray(q + V3{0, 0, 1.2f}, {0, 0, -1}, 8.f); if (!h.hit || h.n.z < .70f) return false; q.z = h.p.z + .03f; std::vector<Contact> c; F.c->capsule(q + V3{0, 0, .75f}, q + V3{0, 0, 1.45f}, .26f, c); return c.empty(); };
	if (V3 q = r; std::isfinite(r.x + r.y + r.z) && len(r) < 90 && passt(q)) r = q; else { r = kWalSteh; passt(r); } m.setz(F, r, yaw);
}
void Wal::save(ModLines& l, bool withPlayers) const { if (withPlayers) for (const Platz& q : drauf) { std::string o; LineOut{o}.s("m " + lineEsc(q.who)).v(q.r).n(q.yaw); l.push_back(std::move(o)); } }
bool Wal::read(const ModLines& l, int) { for (const std::string& q : l) { LineIn r{q}; if (r.word() != "m") return false; Platz p; p.who = r.word(); p.r = r.v(); p.yaw = r.f(); if (!r.ok || drauf.size() > 63) return false; drauf.push_back(std::move(p)); } return true; }
void Wal::loaded(Game& g, bool withPlayers) {
	if (!withPlayers) return; stell(g); const float y0 = yawOf(jetzt.jetzt.x.dir({1, 0, 0})); for (const Platz& q : drauf) for (Player& P : g.players) if (lineEsc(P.id) == q.who) setz(g, P.m, q.r, wrapPi(q.yaw + y0));
}
} // namespace aether
