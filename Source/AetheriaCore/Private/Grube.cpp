#include "Aether/Grube.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Kopfgeld.h"
#include "Aether/Rpg.h"
#include "Wire.h"

namespace aether {
namespace { constexpr V3 kUp{0, 0, 1}; std::string tagFakt(int i) { return "grube.tag." + std::to_string(i); } bool wach(const Player& P) { return P.used && P.fight.down <= 0; } }
const GrubeGegner& grubeGegner(int i) {
	static const GrubeGegner d[kGrubeGegner] = {
		{"Skarri", "zum Warmwerden", Arm::Twin, 15, .55f, .72f, 1.5f, 0, 0, 3, "Endlich! Ich nehme die Schlegel. Also die scharfen. Bereit? Ich zähle ein!", "Au! Gut! Au! Noch einmal! … Nein, morgen. Der Takt war deiner.", "Zwei gegen eins, meine Hände gegen dich! Du musst auf die Pause warten, da ist immer eine Pause!", "Skarri schlägt schnell und oft. Heb die Waffe, lass die Folge durch, dann bist du dran."},
		{"Vokk", "ehrlich", Arm::Shield, 22, .62f, .74f, 1.7f, .55f, 1, 5, "Halt, wer da? … Ach so, du. Ich nehme den Schild. Nicht böse gemeint.", "Uff. Durch den Schild! Das muss ich Onkel erzählen. Dem Schädel, meine ich.", "Du bist am Schild hängen geblieben. Macht nichts, da hängen alle einmal. Komm, auf.", "Vokk steht hinter seinem Schild. Schwere Hiebe reissen ihn auf, oder du wartest, bis er selbst schlägt."},
		{"Tharga", "hart", Arm::Hammer, 28, .75f, .70f, 1.9f, .12f, 2, 8, "Ich mache nur kurz Pause vom Amboss. Halt still, das mag ich am Eisen.", "Ha! Du klingst wie guter Stahl. Und ich brauche jetzt ein kaltes Bier und einen warmen Stein.", "Weich geworden? Zurück in die Esse mit dir. Morgen bist du härter.", "Thargas Hammer kommt langsam und trifft wie ein Haus. Nicht abfangen, ausweichen, und dann in ihre Seite."},
		{"Brammok", "Meister", Arm::Axe, 36, .62f, .82f, 1.25f, .3f, 3, 12, "Drei Regeln. Eins: Wer liegt, liegt. Zwei: Wer steht, hilft auf. Drei fällt mir gleich wieder ein. Fang an.", "… Drei! Drei war: Verbeug dich vor dem, der besser war. Hier. Das ist mein Ring. Jetzt ist es deiner.", "Du liegst. Ich stehe. Also helfe ich dir auf. So geht das hier. Und über das linke Knie reden wir noch.", "Brammok mischt schnelle und schwere Hiebe. Schau auf seine Füsse: Geht er zurück, kommt der Sprung."}};
	return d[size_t(std::clamp(i, 0, kGrubeGegner - 1))];
}
const GrubeOrt& grubeOrt() {
	static GrubeOrt o; if (o.da) return o; for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].site) == "dorf.orks") { const HamletPlan& P = hamletPlan(h); const HamletSpot *a = P.spot("grube.kampf1"), *b = P.spot("grube.kampf2"), *m = P.spot("grube.meister"); if (!a || !b || !m) continue;
		o.mitte = (a->p + b->p) * .5f; for (const HamletItem& q : hamlets()[h].items) if (std::string(q.id) == "grube") { const Xf X = P.at * Xf{q.at, qYaw(rad(q.deg))}; o.yaw = yawOf(X.dir({1, 0, 0})); o.gang = X.at({5.4f, 0, .05f}); o.vor = X.at({12.6f, 0, 0}); o.gong = X.at({12.7f, -3.5f, 1.1f}); o.wahl = X.at({12.6f, 2.9f, 1.f}); o.da = true; } } return o;
}
int Grube::waehlbar(const Facts& f) const { return std::min(kGrubeGegner - 1, int(f.get("grube.sieg"))); }
int Grube::gewaehlt(const Facts& f) const { const int w = int(f.get("grube.wahl")) - 1; return w >= 0 && w <= waehlbar(f) ? w : waehlbar(f); }
const char* Grube::warum(const Game& g, int who) const { if (st != Ruhe) return "In der Grube wird gerade gekämpft."; if (g.hour < 5.5f || g.hour > 22) return "Nachts wird nicht gekämpft. Der Sand ist gekämmt."; if (who < 0 || who >= int(g.players.size()) || !wach(g.players[size_t(who)])) return "Dafür solltest du stehen können."; return g.npcIndex(grubeGegner(gewaehlt(g.f)).wer) < 0 ? "Es ist niemand da, der antreten könnte." : nullptr; }
bool Grube::haelt(const std::string& n) const { return st != Ruhe && n == grubeGegner(gegner).wer; }
const FightState* Grube::kampf(const std::string& n, Arm& a) const { if (!haelt(n)) return nullptr; a = grubeGegner(gegner).arm; return &zug; }
float Grube::funken(const Game& g, int i, int L) const { const bool heute = int(g.f.get(tagFakt(i))) == g.day + 1; return std::floor(4 * grubeGegner(i).wert * growth(float(std::max(1, L))) * (heute ? 0.f : 1.f)); }

bool Grube::beginne(Game& g, int who) {
	if (!g.authority || warum(g, who) || !grubeOrt().da) return false; gegner = gewaehlt(g.f); pl = who; const GrubeGegner& G = grubeGegner(gegner); const GrubeOrt& O = grubeOrt(); mit = 1u << who; for (size_t i = 0; i < g.players.size() && i < 32; ++i) if (wach(g.players[i]) && distXY(g.players[i].m.p, O.mitte) < kGrubeR) mit |= 1u << i;
	int kopf = 0; for (uint32_t b = mit; b; b &= b - 1) ++kopf; const int L = g.mod.rpg.level(g, who); stufe = L > 0 ? L + G.ueber : 0; voll = hp = G.leben * (1 + .6f * float(kopf - 1)); st = Auftritt; t = 0; wank = wehrt = haltung = 0; pause = 1; zug = {}; folge.clear(); traf = 0;
	Npc& N = g.npcs[size_t(g.npcIndex(G.wer))]; N.arrived = N.hasSeat = N.seated = N.leaving = false; N.act = Act::Stand; N.talk = 0; N.in = {}; N.w.start({}); if (distXY(N.m.p, O.mitte) > 15) N.m.teleport(O.vor + kUp * .06f, wrapPi(O.yaw + kPi)); // kommt den Gang herunter; wer nahe steht, geht zu Fuss
	g.f.add("grube.kaempfe", 1); g.emit(EvKind::Effect, -1, O.gong, "grube.gong", "", 1); g.emit(EvKind::Dialog, who, N.m.p + kUp * 1.6f, G.wer, G.auftritt); return true;
}
void Grube::frei(Game& g) { if (const int n = g.npcIndex(grubeGegner(gegner).wer); n >= 0) { Npc& N = g.npcs[size_t(n)]; N.spot = -1; N.arrived = N.hasSeat = N.seated = false; N.act = Act::Walk; N.in = {}; N.wait = -1; } st = Ruhe; aus = 2; t = 0; zug = {}; folge.clear(); mit = 0; pl = -1; }
void Grube::ende(Game& g, bool sieg) {
	const GrubeGegner& G = grubeGegner(gegner); const GrubeOrt& O = grubeOrt(); zug.cur = Strike::None; zug.guard = -1; folge.clear(); wehrt = 0; st = sieg ? Sieg : Niederlage; t = 0; for (size_t i = 0; i < g.players.size() && i < 32; ++i) if (mit >> i & 1 && g.players[i].used) { Player& P = g.players[i]; P.fight.light = std::max(P.fight.light, g.maxLight()); P.fight.calm = 99; }
	const int n = g.npcIndex(G.wer); const V3 at = n >= 0 ? g.npcs[size_t(n)].m.p + kUp * 1.6f : O.mitte; g.emit(EvKind::Dialog, pl, at, G.wer, sieg ? G.sieg : G.niederlage); g.emit(EvKind::Effect, -1, at, sieg ? "grube.sieg" : "grube.niederlage", G.wer, float(gegner)); if (n >= 0) g.npcs[size_t(n)].emote = 1;
	if (!sieg) { g.emit(EvKind::Toast, pl, at, G.rat); return; }
	const bool heute = int(g.f.get(tagFakt(gegner))) == g.day + 1, erstes = int(g.f.get("grube.sieg")) <= gegner;
	for (int i = 0; i < int(g.players.size()) && i < 32; ++i) if (mit >> i & 1 && g.players[size_t(i)].used) { const int L = g.mod.rpg.level(g, i); if (L > 0) g.mod.rpg.gain(g, i, foeXp(stufe) * G.wert * (heute ? .12f : .5f), funken(g, gegner, L), g.players[size_t(i)].m.p); if (erstes && gegner == kGrubeGegner - 1) { Spoils s; s.pl = i; s.from = Source::Marked; s.id = "grube"; s.level = std::clamp(L, 1, kMaxLevel); s.rank = 2; s.at = O.mitte + kUp * .4f; g.mod.tasche.spoils(g, s); } }
	g.f.set(tagFakt(gegner), float(g.day + 1)); if (!erstes) { if (heute) g.emit(EvKind::Toast, pl, at, "Für heute ist der Lohn bezahlt. Die Übung bleibt dir."); return; }
	g.f.set("grube.sieg", float(gegner + 1)); g.f.set("grube.wahl", 0); g.emit(EvKind::Effect, -1, O.vor + kUp * 4, "grube.ring", "", float(gegner + 1)); static const char* was[] = {"Ein Eisenring hängt jetzt für dich am Bogen. Als Nächster nimmt es Vokk mit dir auf.", "Dein zweiter Ring. Tharga hat schon den Hammer in der Hand.", "Dein dritter Ring. Brammok legt den Kamm weg und dehnt die Schultern.", "Der vierte Ring ist sein eigener. In Glutzahn nennt man dich von heute an Freund der Grube."};
	g.emit(EvKind::Step, -1, at, gegner == kGrubeGegner - 1 ? "Meister der Grube" : std::string("Gewonnen gegen ") + G.wer, was[gegner]);
}
int Grube::ziel(const Game& g, V3 p) const { int o = -1; float b = 1e9f; for (size_t i = 0; i < g.players.size() && i < 32; ++i) if (mit >> i & 1 && wach(g.players[i])) if (const float d = distXY(g.players[i].m.p, p); d < b) { b = d; o = int(i); } return o; }
void Grube::schlag(Game& g, Npc& n) { // sein Hieb trifft, solange die Waffe schwingt; dieselben Masse wie bei der Figur
	const StrikeDef& D = strikeDef(zug.cur); const GrubeGegner& G = grubeGegner(gegner); const float w = D.kind == Reach::Shot ? 2.2f : D.reach * std::max(1.f, n.height) + .30f;
	for (size_t i = 0; i < g.players.size() && i < 32; ++i) { Player& P = g.players[i]; if (!(mit >> i & 1) || traf >> i & 1 || !wach(P)) continue; const V3 m = n.m.p + zug.dir * D.off, d = P.m.p - m; if (std::fabs(d.z) > 1.7f || len(flat(d)) > w) continue; if (D.kind != Reach::Slam && len(flat(d)) > .7f && std::fabs(wrapPi(yawOf(d) - yawOf(zug.dir))) > std::max(.45f, D.arc)) continue;
		Bite q; q.level = stufe; q.kind = FoeKind::Puppet; q.from = uint16_t(kGrubeFoe); q.at = n.m.p; q.dir = norm(flat(P.m.p - n.m.p), zug.dir); q.push = std::min(8.f, 2.5f + D.push * .6f); q.n = G.biss * clampf(D.dmg, .7f, 1.9f); const float f = std::max(.05f, g.mod.rpg.take(g, int(i), q)), rest = P.fight.light - .35f; const bool letzter = q.n * f >= rest; if (letzter) q.n = std::max(.05f, rest / f); // niemand wird hier zerstreut
		const Took k = g.bite(int(i), q); if (k == Took::None) continue; traf |= 1u << i; if (k == Took::Parried) { wank = 1.6f; zug.cur = Strike::None; zug.hurt = 0; folge.clear(); g.emit(EvKind::Effect, -1, n.m.p + kUp, "grube.wankt", "", float(gegner)); return; } if (letzter && (k == Took::Hurt || k == Took::Down)) { mit &= ~(1u << i); if (!mit) { mit = 1u << i; ende(g, false); return; } } }
}
void Grube::fuehre(Game& g, Npc& n, float dt) {
	const GrubeGegner& G = grubeGegner(gegner); const GrubeOrt& O = grubeOrt(); n.in = {}; const int z = ziel(g, n.m.p); if (z < 0) { ende(g, false); return; } const V3 zu = flat(g.players[size_t(z)].m.p - n.m.p); const float d = len(zu); const V3 hin = norm(zu, yawDir(n.m.yaw)); n.in.face = hin; zug.idle = 0; zug.hurt += dt; wehrt = std::max(0.f, wehrt - dt); if (wehrt <= 0) zug.guard = -1; else zug.guard += dt;
	if (wank > 0) { wank -= dt; zug.cur = Strike::None; n.in.face = {}; return; }
	const auto los = [&](Blow b) { const Strike s = blowOf(G.arm, b); if (s == Strike::None) return false; zug.last = zug.cur; zug.cur = s; zug.t = 0; zug.dir = hin; ++zug.count; traf = 0; wehrt = 0; zug.guard = -1; g.emit(EvKind::Effect, -1, n.m.p + kUp, "grube.ausholen", "", float(gegner), hin); return true; };
	if (zug.cur != Strike::None) { const StrikeDef& D = strikeDef(zug.cur); const bool vor = zug.t < D.windup; const float alt = zug.t; zug.t += dt * G.tempo * (vor ? std::min(1.f, D.windup / .42f) : 1.f); /* kurzes Ausholen wird gestreckt, damit man es sieht */ if (alt < D.windup && zug.t >= D.windup) g.emit(EvKind::Effect, -1, n.m.p + kUp, "grube.schwung", D.dmg > 1.4f ? "schwer" : "", float(gegner), zug.dir);
		if (vor) { const float dreh = 5 * dt; const float y = yawOf(zug.dir); zug.dir = yawDir(y + clampf(wrapPi(yawOf(hin) - y), -dreh, dreh)); n.in.face = zug.dir; if (d > D.reach * .75f + .3f) { n.in.wish = zug.dir; n.in.sprint = D.lunge > 3 || d > 4; } } else { n.in.face = zug.dir; if (zug.swinging()) { if (d > 1.1f) n.in.wish = zug.dir * .8f; schlag(g, n); if (st != Kampf || wank > 0) return; } }
		if (zug.t >= D.windup + D.active + D.recover) { zug.cur = Strike::None; if (!folge.empty() && d < strikeDef(blowOf(G.arm, folge.front())).reach + 1.8f) { const Blow b = folge.front(); folge.erase(folge.begin()); if (!los(b)) pause = G.pause; } else { folge.clear(); pause = G.pause * rng.range(.7f, 1.3f); } } return; }
	pause -= dt; const float nah = strikeDef(blowOf(G.arm, Blow::L1)).reach * .8f + .4f; const Player& P = g.players[size_t(z)]; if (G.wehr > 0 && wehrt <= 0 && P.fight.cur != Strike::None && P.fight.t < .12f && d < 4.5f && rng.f() < G.wehr * dt * 14) { wehrt = .85f; zug.guard = 0; g.emit(EvKind::Effect, -1, n.m.p + kUp, "grube.wehrt", "", float(gegner)); }
	if (pause <= 0 && wehrt <= 0) { const float w = rng.f(); if (d < nah + .9f) { if (w < .45f) folge = {Blow::L2}; else if (w < .72f) folge = {Blow::L2, Blow::L3}; else folge.clear(); if (los(w < .72f ? Blow::L1 : Blow::Heavy)) return; } else if (d < 6.5f && w < .5f && (los(w < .25f ? Blow::Leap : Blow::Sprint) || los(Blow::Sprint))) return; else if (d < nah + 2.2f && los(Blow::L1)) return; }
	const V3 seit = V3{-hin.y, hin.x, 0} * (std::sin(float(g.time) * .55f + float(gegner)) > 0 ? 1.f : -1.f); V3 w = hin * clampf((d - (pause > .5f ? nah + 1.3f : nah)) * 1.2f, -.8f, 1.f) + seit * .45f; const V3 raus = flat(n.m.p - O.mitte); if (len(raus) > kGrubeR - 1.4f && dot(w, raus) > 0) w = w - norm(raus) * dot(w, norm(raus)); n.in.wish = clampLen(w, 1); n.in.walk = d < 4.5f; // umkreisen, nie an die Pfaehle
}
void Grube::tick(Game& g, float dt) {
	if (st == Ruhe) { aus = std::max(0.f, aus - dt); return; } t += dt; if (!g.authority) { if (zug.cur != Strike::None) zug.t += dt * grubeGegner(gegner).tempo; zug.hurt += dt; return; }
	const GrubeOrt& O = grubeOrt(); const int i = g.npcIndex(grubeGegner(gegner).wer); if (i < 0 || !O.da) { st = Ruhe; return; } Npc& n = g.npcs[size_t(i)]; for (size_t k = 0; k < 32; ++k) if (mit >> k & 1 && (k >= g.players.size() || !g.players[k].used || distXY(g.players[k].m.p, O.mitte) > (st == Kampf ? kGrubeR + 3.2f : 20.f))) mit &= ~(1u << k);
	const auto geh = [&](V3 q) { n.in = {}; const V3 d = flat(q - n.m.p); if (len(d) > .25f) { n.in.wish = norm(d) * clampf(len(d), .4f, 1.f); n.in.walk = len(d) < 2; } else { const int z = ziel(g, n.m.p); if (z >= 0) n.in.face = norm(flat(g.players[size_t(z)].m.p - n.m.p), {1, 0, 0}); } };
	if (st == Auftritt || st == Kampf) n.talk = 0;
	switch (st) {
	case Auftritt: { if (!mit) { frei(g); return; } zug.idle = 0; const V3 ein = flat(n.m.p - O.mitte); geh(len(ein) > kGrubeR + .6f ? O.gang : O.mitte - yawDir(O.yaw) * 1.6f); const int z = ziel(g, O.mitte); const bool drin = z >= 0 && distXY(g.players[size_t(z)].m.p, O.mitte) < kGrubeR - .3f; if (t > 45) { frei(g); return; } if (t > 3.2f && drin && len(flat(n.m.p - O.mitte)) < kGrubeR - 1) { st = Kampf; t = 0; for (size_t k = 0; k < g.players.size() && k < 32; ++k) if (wach(g.players[k]) && distXY(g.players[k].m.p, O.mitte) < kGrubeR) mit |= 1u << k; g.emit(EvKind::Effect, -1, O.gong, "grube.gong", "", 2); } break; }
	case Kampf: if (!mit) { g.emit(EvKind::Toast, pl, O.mitte, "Du hast die Grube verlassen. Der Kampf ist abgebrochen."); frei(g); return; } fuehre(g, n, dt); break;
	default: { n.in = {}; const int z = ziel(g, n.m.p); if (z >= 0) { n.looking = true; n.lookAt = g.players[size_t(z)].m.p + kUp * 1.5f; n.in.face = norm(flat(g.players[size_t(z)].m.p - n.m.p), {1, 0, 0}); } zug.idle = 99; if (t > 5.5f) frei(g); } }
}
void Grube::interacts(const Game& g, int who, const ModAdd& add) const {
	const GrubeOrt& O = grubeOrt(); if (!O.da || st != Ruhe || who < 0 || who >= int(g.players.size()) || distXY(g.players[size_t(who)].m.p, O.vor) > 12) return; const int i = gewaehlt(g.f), L = g.mod.rpg.level(g, who); const GrubeGegner& G = grubeGegner(i); const int f = int(funken(g, i, L));
	add("grube.gong", std::string("Gegen ") + G.wer + " antreten (" + G.rang + (f > 0 ? ", Lohn " + std::to_string(f) + " Funken)" : ", heute ohne Lohn)"), O.gong, 1.9f, false, .3f, warum(g, who)); if (waehlbar(g.f) > 0) add("grube.wahl", std::string("Gegner wählen: ") + G.wer, O.wahl, 1.9f, false, .2f, nullptr);
}
bool Grube::use(Game& g, int who, const std::string& id, int, V3, bool& ok) {
	if (id == "grube.gong") { ok = beginne(g, who); return true; } if (id != "grube.wahl") return false; if (!g.authority || st != Ruhe) { ok = false; return true; } const int w = (gewaehlt(g.f) + 1) % (waehlbar(g.f) + 1); g.f.set("grube.wahl", float(w + 1)); const GrubeGegner& G = grubeGegner(w); g.emit(EvKind::Toast, who, grubeOrt().wahl, std::string(G.wer) + " (" + G.rang + "). " + G.rat); ok = true; return true;
}
void Grube::foes(const Game& g, std::vector<Foe>& out) const { if (st != Kampf) return; const int i = g.npcIndex(grubeGegner(gegner).wer); if (i < 0) return; const Npc& n = g.npcs[size_t(i)]; Foe f; f.kind = FoeKind::Puppet; f.id = uint16_t(kGrubeFoe); f.idx = kGrubeFoe; f.r = .42f * n.height; f.a = n.m.p + kUp * f.r; f.b = n.m.p + kUp * (1.72f * n.height - f.r); f.level = stufe; out.push_back(f); }
float Grube::soft(const Foe& f) const { return f.kind == FoeKind::Puppet && f.idx == kGrubeFoe ? wank > 0 ? 1.35f : wehrt > 0 ? .22f : 1.f : 1.f; }
bool Grube::struck(Game& g, const Foe& f, const Hit& h, float dmg) {
	if (f.kind != FoeKind::Puppet || f.idx != kGrubeFoe || st != Kampf) return false; const GrubeGegner& G = grubeGegner(gegner); hp -= dmg * soft(f); /* hinter dem Schild kommt wenig durch, wer wankt, spuert mehr */ zug.hurt = 0; haltung += dmg * h.stagger * (wehrt > 0 ? 3.f : 1.f); g.emit(EvKind::Effect, -1, h.at, "klinge.treffer", wehrt > 0 ? "puppe" : "ork", dmg, h.dir); if (hp <= 0) { hp = 0; ende(g, true); return true; }
	if (haltung > G.leben * .22f && wank <= 0) { haltung = 0; wank = 1.4f; wehrt = 0; zug.guard = -1; zug.cur = Strike::None; folge.clear(); g.emit(EvKind::Effect, -1, h.at, "grube.wankt", "", float(gegner)); } return true;
}
void Grube::loaded(Game& g, bool withPlayers) { if (withPlayers) frei(g); }
bool Grube::put(const Game& g, int who, int part, std::string& out) const { if (part > 0 || (st == Ruhe && aus <= 0) || !grubeOrt().da || dist(g.players[size_t(who)].m.p, grubeOrt().mitte) > 90) return false; wire::Out o; o.u8(int(st)).u8(gegner).u8(pl + 1).u8(stufe).q(hp / std::max(.01f, voll), 1).u8(int(zug.cur)).q(zug.t, 8).q8(yawOf(zug.dir), kPi).u8((wank > 0 ? 1 : 0) | (wehrt > 0 ? 2 : 0) | (zug.hurt < .3f ? 4 : 0)); out = std::move(o.b); return true; }
bool Grube::get(Game& g, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; const int s = r.u8(), ge = r.u8(), p = r.u8(), l = r.u8(); const float h = r.q(1); const int c = r.u8(); const float zt = r.q(8), y = r.q8(kPi); const int m = r.u8(); if (!r.ok || !r.end() || s > Niederlage || ge >= kGrubeGegner || (c && !strikeValid(c)) || h < 0 || zt < 0) return false;
	if (s == Ruhe) { silent(g); return true; } // Ende des Kampfs: kommt zwei Sekunden lang, verlorene Pakete schaden nicht. Bleibt alles aus, raeumt das Netz nach 2.5 s selbst auf
	st = St(s); gegner = ge; pl = p - 1; stufe = l; voll = 1; hp = h; if (int(zug.cur) != c || std::fabs(zug.t - zt) > .12f) zug.t = zt; zug.cur = Strike(c); zug.dir = yawDir(y); wank = m & 1 ? .3f : 0; wehrt = m & 2 ? .3f : 0; if (m & 4) zug.hurt = std::min(zug.hurt, .1f); zug.guard = wehrt > 0 ? std::max(0.f, zug.guard) : -1; zug.idle = st == Kampf ? 0.f : 99.f; return true;
}
void Grube::silent(Game&) { st = Ruhe; zug = {}; }
} // namespace aether
