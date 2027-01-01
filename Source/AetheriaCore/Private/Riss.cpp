// Regeln der Risse, siehe Aether/Riss.h. Die Raeume stehen in RissBau.cpp und RissStuben.cpp, der Rahmen draussen in RissTor.cpp, Effekte und Klang in RissFx.cpp
#include "Aether/Riss.h"
#include "Aether/Game.h"
#include "Aether/Turm.h"
#include "Wire.h"
#include "Zeile.h"

#include <bit>
namespace aether {
// ------------------------------------------------------------------ Plan: reine Rechnung aus Saat und Stufe
const char* rissRegelName(int i) { static const char* n[] = {"Dunkelheit", "Geteiltes Leben", "Schnelle Gegner", "Zehrende Luft", "Nachhall", "Alles aus Glas"}; return n[size_t(i) % size_t(kRissRegeln)]; }
const char* rissRegelRat(int i) { static const char* n[] = {"Hier brennt fast nichts. Ihre Augen siehst du.", "Ein Faden verbindet sie. Jeder Schlag verteilt sich auf alle.", "Alles hier hat es eilig.", "Kein Licht kehrt von selbst zurück. Wer fällt, gibt welches her.", "Was fällt, platzt einen Atemzug später noch einmal.", "Du triffst doppelt. Sie auch."}; return n[size_t(i) % size_t(kRissRegeln)]; }
const char* rissTeilName(RissTeil t) { static const char* n[] = {"Der Anker", "Halbe Stube", "Wurzelhain", "Geborstene Druse", "Loser Lesesaal", "Kalte Schmelze", "Gefrorener Fall", "Stehendes Uhrwerk", "Wo die Drachen landen", "Beinkammer", "Zisterne ohne Boden", "Die letzte Naht"}; return n[size_t(t) % size_t(RissTeil::Count)]; }
std::string rissRegelText(uint8_t r) { std::string o; for (int i = 0; i < kRissRegeln; ++i) if (r >> i & 1) o += (o.empty() ? "" : ", ") + std::string(rissRegelName(i)); return o; }
float RissPlan::kraft() const { return std::pow(1.045f, float(std::max(0, stufe - kRissDeckel))); }
uint32_t rissSaat(uint32_t welt, uint32_t faden) { uint32_t h = welt * 2654435761u ^ (faden * 40503u + 977u); h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return h ? h : 1; }
const RissTon& rissTon(int k) { static const RissTon t[kRissToene] = {
	{{.055f, .030f, .13f, 1}, {.42f, .20f, .44f, 1}, {1.25f, .92f, 1.5f, 1}, 1.0f, .16f, {.44f, .26f, .52f, 1}, 1.06f, 1.6f, hex(0xc58cff), hex(0xffb070)}, {{.020f, .060f, .085f, 1}, {.14f, .38f, .40f, 1}, {.85f, 1.35f, 1.3f, 1}, 1.1f, .18f, {.20f, .46f, .46f, 1}, 1.04f, 1.4f, hex(0x7ff0dc), hex(0xffd68a)},
	{{.095f, .035f, .030f, 1}, {.58f, .24f, .12f, 1}, {1.8f, 1.05f, .62f, 1}, 1.1f, .16f, {.60f, .30f, .18f, 1}, 1.06f, .9f, hex(0xffa050), hex(0x86c8ff)}, {{.030f, .042f, .090f, 1}, {.34f, .42f, .58f, 1}, {1.1f, 1.3f, 1.7f, 1}, 1.0f, .15f, {.46f, .54f, .70f, 1}, 1.0f, 2.2f, hex(0xa8d0ff), hex(0xffe0b0)}}; return t[size_t(std::clamp(k, 0, kRissToene - 1))]; }
static RissPlan plane(uint32_t saat, int stufe) {
	RissPlan P; P.saat = saat; P.stufe = std::max(1, stufe); Rng r(saat); for (int i = 0; i < 4; ++i) r.next(); P.ton = int(r.next() >> 8) % kRissToene; P.waechter = int(r.next() >> 8) % kTurmZehner;
	std::array<int, kRissRegeln> bit{0, 1, 2, 3, 4, 5}; for (size_t i = bit.size() - 1; i > 0; --i) std::swap(bit[i], bit[(r.next() >> 8) % uint32_t(i + 1)]); const int wie = P.stufe < 4 ? 0 : P.stufe < 20 ? 1 : P.stufe < 40 ? 2 : 3; for (int i = 0; i < wie; ++i) P.regeln = uint8_t(P.regeln | 1u << bit[size_t(i)]);
	std::vector<RissTeil> t; for (int i = int(RissTeil::Stube); i < int(RissTeil::Halle); ++i) t.push_back(RissTeil(i)); for (size_t i = t.size() - 1; i > 0; --i) std::swap(t[i], t[(r.next() >> 8) % uint32_t(i + 1)]); const int n = 4 + int(r.next() >> 8) % 2 + (P.stufe >= 30) + (P.stufe >= 60), gross = 1 + int(r.next() >> 8) % (n - 1), schatz = (gross + 1 + int(r.next() >> 8) % (n - 1)) % n;
	for (int versuch = 0; versuch < 60; ++versuch) { // ein Weg, der sich nie selbst kreuzt
		P.raum.clear(); RissRaum A; A.r = 11; P.raum.push_back(A); float dir = r.range(-.5f, .5f); bool gut = true; for (int i = 1; i <= n + 1 && gut; ++i) { RissRaum R; R.saat = saat * 31u + 7919u * uint32_t(i); if (i > n) { R.teil = RissTeil::Halle; R.auf = RissAuftrag::Waechter; R.r = kRissHalle; } else { R.teil = t[size_t(i - 1)]; R.r = r.range(14.5f, 17.f); R.auf = i - 1 == gross ? RissAuftrag::Gezeichnet : i - 1 == schatz ? RissAuftrag::Schatz : RissAuftrag::Wellen;
				R.wellen = R.auf == RissAuftrag::Wellen ? 2 + (P.stufe >= 45 && i > 2) : 1; R.punkte = R.auf == RissAuftrag::Gezeichnet ? 1 + P.stufe / 24 : 3 + std::min(P.stufe, 130) / 30 + (i > 2); R.lohn = (R.auf == RissAuftrag::Gezeichnet ? 1.6f : 1.2f) * (1 + .12f * float(wie)); }
			RissRaum& V = P.raum.back(); gut = false; for (int k = 0; k < 24 && !gut; ++k) { const float a = dir + r.range(-1.05f, 1.05f), d = V.r + R.r + r.range(8.5f, 11.5f); R.p = V.p + yawDir(a) * d; R.p.z = V.p.z + r.range(-1.7f, 1.7f); if (len(R.p.xy()) > 235 - R.r) continue; gut = true; for (size_t q = 0; q + 1 < P.raum.size() && gut; ++q) gut = distXY(P.raum[q].p, R.p) > P.raum[q].r + R.r + 9; if (gut) { V.raus = wrapPi(a); R.rein = wrapPi(a + kPi); dir = a; } } if (gut) P.raum.push_back(R); }
		if (!gut) continue; V3 lo{1e9f, 1e9f, 0}, hi{-1e9f, -1e9f, 0}; for (const RissRaum& q : P.raum) { lo.x = std::min(lo.x, q.p.x - q.r); lo.y = std::min(lo.y, q.p.y - q.r); hi.x = std::max(hi.x, q.p.x + q.r); hi.y = std::max(hi.y, q.p.y + q.r); } const V3 m = (lo + hi) * .5f; for (RissRaum& q : P.raum) q.p = kRissMid + V3{q.p.x - m.x, q.p.y - m.y, q.p.z}; break; }
	P.raum[0].rein = wrapPi(P.raum[0].raus + kPi); P.raum.back().raus = wrapPi(P.raum.back().rein + kPi); return P;
}
std::shared_ptr<const RissPlan> rissPlan(uint32_t saat, int stufe) { static std::vector<std::shared_ptr<const RissPlan>> v; for (const auto& p : v) if (p->saat == saat && p->stufe == std::max(1, stufe)) return p; if (v.size() > 7) v.erase(v.begin()); v.push_back(std::make_shared<const RissPlan>(plane(saat, stufe))); return v.back(); }
float rissRand(const RissRaum& R, float a) { // ausgefranst, nur an den Stegen ganz
	float f = R.teil == RissTeil::Halle ? 1.f - .035f * vnoise(std::cos(a) * 3 + 9, std::sin(a) * 3 + 9, R.saat) : .90f + .12f * vnoise(std::cos(a) * 2.2f + 7, std::sin(a) * 2.2f + 7, R.saat) - .05f * vnoise(std::cos(a) * 7 + 9, std::sin(a) * 7 + 9, R.saat + 3); const float t = std::min(std::fabs(wrapPi(a - R.rein)), std::fabs(wrapPi(a - R.raus))), b = 3.4f / R.r; return R.r * mix(1.f, std::min(1.f, f), smooth(b, b * 1.8f, t));
}
void rissSteg(const RissPlan& P, int i, V3& a, V3& b) { const RissRaum &V = P.raum[size_t(i - 1)], &R = P.raum[size_t(i)]; a = V.p + yawDir(V.raus) * (V.r - .5f); b = R.p + yawDir(R.rein) * (R.r - .5f); }
int rissRaumBei(const RissPlan& P, V3 p, float saum) { for (size_t i = 0; i < P.raum.size(); ++i) { const RissRaum& R = P.raum[i]; const V2 d = p.xy() - R.p.xy(); if (const float l = len(d); l < R.r + saum && l < rissRand(R, std::atan2(d.y, d.x)) + saum) return int(i); } return -1; }

// ------------------------------------------------------------------ Lauf
static bool innen(const Player& P) { return P.used && fernAt(P.m.p) == Fern::Riss; }
static std::string fakt(const Game& g, int pl, const char* k) { return "p." + g.players[size_t(pl)].id + "." + k; }
static bool echt(const Game& g, int pl) { return pl >= 0 && pl < int(g.players.size()); }
static bool meins(const Mob& b) { return (b.mal & kMalRiss) && b.st != MobSt::Fade; }
const RissPlan& Riss::plan() const { if (!halt || halt->saat != saat || halt->stufe != jetzt) halt = rissPlan(saat, jetzt); return *halt; }
int Riss::bauNr() const { return da() ? int((saat * 2654435761u ^ uint32_t(jetzt) * 977u) >> 1 | 1u) : 0; }
int Riss::best(const Game& g, int pl) const { return echt(g, pl) ? std::max(0, int(g.f.get(fakt(g, pl, "riss")))) : 0; }
int Riss::hoechste(const Game& g, int pl) const { return std::max(g.mod.rpg.level(g, pl), best(g, pl)) + 10; } // wer zu tief greift, merkt es von selbst; nach jedem Erfolg geht es weiter hinunter
int Riss::wahl(const Game& g, int pl) const { const int L = std::max(1, g.mod.rpg.level(g, pl)); return stufe > 0 ? std::clamp(stufe, 1, std::max(stufe, 1)) : L; }
std::shared_ptr<const RissPlan> Riss::wartend(const Game& g, int pl) const { return rissPlan(rissSaat(g.seed, faden), std::min(wahl(g, pl), std::max(1, hoechste(g, pl)))); }
int Riss::drin(const Game& g) const { int n = 0; for (const Player& P : g.players) n += innen(P) || (P.used && P.reise == kReiseRiss); return n; }
float Riss::atem() const { return da() && plan().regel(kRissZehrend) ? (frei() ? 1.5f : 0.f) : kampf ? .12f : 1.5f; }
void Riss::sage(Game& g, const std::string& a, const std::string& b) const { for (size_t i = 0; i < g.players.size(); ++i) if (innen(g.players[i]) || g.players[i].reise == kReiseRiss) g.emit(EvKind::Step, int(i), g.players[i].m.p, a, b); }
void Riss::leeren(Game& g) { std::erase_if(g.mobs, [](const Mob& b) { return b.mal & kMalRiss; }); std::erase_if(g.mod.hueter.fights, [](const WardenFight& w) { return fernAt(w.home) == Fern::Riss; }); reserve.clear(); knalle.clear(); }
void Riss::setze(Game& g, uint32_t s, int st) { leeren(g); std::erase_if(g.loot, [](const Loot& l) { return fernAt(l.p) == Fern::Riss; }); saat = s; jetzt = std::max(1, st); lage = Lage::Lauf; raum = 1; kampf = false; faeden = kRissFaeden; welle = rest = 0; t = offen = pause = leer = 0; unten = 0; ++versuch; g.touchBoxes(); }
void Riss::ziel(const Game& g, int pl, bool hinein, V3& to, float& yaw) const {
	const float q = 1.15f * (float(pl % 4) - 1.5f); if (hinein) { const RissPlan& P = plan(); const RissRaum& R = P.raum[size_t(std::clamp(frei() ? P.schritte() : raum - 1, 0, P.schritte()))]; yaw = frei() ? R.rein : R.raus; const V3 d = yawDir(yaw), s{-d.y, d.x, 0}; to = R.p + d * (frei() || raum > 1 ? R.r - 5.f : -R.r * .42f) + s * q + V3{0, 0, .1f}; return; }
	yaw = rissTorYaw(); const V3 d = yawDir(yaw), s{-d.y, d.x, 0}; to = rissFuss() + d * 3.4f + s * q; if (const RayHit h = g.world.col.ray(to + V3{0, 0, 2.5f}, {0, 0, -1}, 6); h.hit) to.z = h.p.z + .08f; else to.z = g.world.ground(to + V3{0, 0, 2}) + .1f;
}
bool Riss::rein(Game& g, int pl) { if (!g.authority || !echt(g, pl)) return false; Player& P = g.players[size_t(pl)]; if (P.reise >= 0 || P.fight.down > 0) return false; if (!da()) { const auto w = wartend(g, pl); setze(g, w->saat, w->stufe); } P.reise = kReiseRiss; P.reiseT = 0; return true; }
void Riss::raus(Game& g, int pl) { if (!g.authority || !echt(g, pl)) return; Player& P = g.players[size_t(pl)]; if (!innen(P)) return; P.reise = kReiseRissAb; P.reiseT = 0; }
void Riss::tiefer(Game& g) { if (!g.authority || !frei()) return; const int st = plan().stufe + 2; g.emit(EvKind::Effect, -1, plan().raum.back().p, "riss.tiefer", std::to_string(st), float(st)); stufe = st; setze(g, rissSaat(g.seed, faden), st); for (Player& P : g.players) if (innen(P)) { P.reise = kReiseRiss; P.reiseT = 0; P.holdUse = false; } }
void Riss::sturz(Game& g, int pl) { // alle Lichter aus: ein Faden reisst. Haelt noch einer, geht es vor demselben Raum weiter
	if (!g.authority || !echt(g, pl)) return; Player& P = g.players[size_t(pl)]; g.emit(EvKind::Effect, -1, P.m.p + V3{0, 0, 1}, "riss.sturz", std::to_string(pl)); if (!da()) { raus(g, pl); return; } if (frei()) { P.reise = kReiseRiss; P.reiseT = 0; return; }
	bool andere = false; for (size_t i = 0; i < g.players.size(); ++i) andere |= int(i) != pl && innen(g.players[i]) && g.players[i].fight.down <= 0 && g.players[i].reise < 0;
	if (--faeden <= 0) { sage(g, "Der letzte Faden reisst", "Du liegst wieder vor dem Rahmen. Was du gefunden hast, bleibt dir. Derselbe Riss wartet noch."); leeren(g); kampf = false; for (Player& q : g.players) if (innen(q)) { q.reise = kReiseRissAb; q.reiseT = 0; q.fight.down = 0; q.fight.home = false; q.fight.light = g.maxLight(); } lage = Lage::Leer; g.touchBoxes(); return; }
	P.reise = kReiseRiss; P.reiseT = 0; if (!andere) { leeren(g); kampf = false; welle = rest = 0; ++versuch; } sage(g, faeden == 1 ? "Ein Faden hält noch" : "Ein Faden reisst", faeden == 1 ? "Reisst auch er, stehst du wieder draussen." : "Zwei halten noch. Der Raum hat sich wieder gefüllt.");
}

// ------------------------------------------------------------------ Wesen: jeder Raum hat seine Schar, nach Kampfweise
namespace { struct Schar { MobKind nah, springt, fliegt, wirft, schwer; }; }
static const Schar& schar(RissTeil t) { using M = MobKind; static const Schar s[] = {{M::Dorn, M::Unruh, M::Irrschein, M::Schlund, M::Schlurfer}, {M::Raeuber, M::Halm, M::Irrschein, M::Spore, M::Schlurfer}, {M::Dorn, M::Unruh, M::Irrschein, M::Ranke, M::Schlurfer}, {M::Scherbe, M::Reif, M::Splitter, M::Glasreiher, M::Huene}, {M::Raeuber, M::Letterling, M::Loseblatt, M::Buecherwurm, M::Zeiger}, {M::Scherbe, M::Schlacke, M::Splitter, M::Glut, M::Huene}, {M::Kraterkrebs, M::Reif, M::Sichel, M::Glasreiher, M::Huene}, {M::Scherbe, M::Unruh, M::Splitter, M::Glut, M::Zeiger}, {M::Greifer, M::Halm, M::Sichel, M::Ranke, M::Huene}, {M::Rippenlaeufer, M::Unruh, M::Aasmotte, M::Magenegel, M::Versteinerter}, {M::Greifer, M::Letterling, M::Zehrer, M::Gischt, M::Schlurfer}, {M::Raeuber, M::Halm, M::Zehrer, M::Schlund, M::Zeiger}}; static_assert(std::size(s) == size_t(RissTeil::Count)); return s[size_t(t) % size_t(RissTeil::Count)]; }
void Riss::neueWelle(Game& g) {
	const RissPlan& P = plan(); const RissRaum& R = P.raum[size_t(raum)]; const Schar& S = schar(R.teil); Rng r(R.saat + 131u * uint32_t(welle) + 17u); const int leute = std::max(1, drin(g)); float p = float(R.punkte) * (1 + .55f * float(leute - 1)) * (R.auf == RissAuftrag::Schatz ? 1.35f : 1.f); reserve.clear(); const auto dazu = [&](MobKind k, bool gross) { if (reserve.size() < 24) reserve.push_back(uint8_t(int(k) | (gross ? 128 : 0))); };
	if (R.auf == RissAuftrag::Gezeichnet) { const int w = int(r.next() >> 8) % 3; dazu(w == 0 ? S.nah : w == 1 ? S.schwer : S.springt, true); if (leute > 2) dazu(S.nah, true); } int schwer = 0;
	while (p >= 1) { const float w = r.f(); if (w < .15f && p >= 3.5f && schwer < 1 + P.stufe / 50 && P.stufe > 8) { dazu(S.schwer, false); ++schwer; p -= 2.6f; } else if (w < .42f) { dazu(S.springt, false); p -= .9f; } else if (w < .68f) { dazu(S.nah, false); p -= 1; } else if (w < .86f) { dazu(S.fliegt, false); p -= 1; } else { dazu(S.wirft, false); p -= 1.3f; } }
	++welle; for (size_t i = 0; i < g.players.size(); ++i) if (innen(g.players[i])) g.emit(EvKind::Effect, int(i), R.p, "riss.welle", std::to_string(welle), R.r);
}
static V3 geburt(const Game& g, const RissRaum& R, Rng& r) { V3 b = R.p; float bd = -1; for (int i = 0; i < 12; ++i) { const float a = r.range(0, kTau); const V3 q = R.p + yawDir(a) * (rissRand(R, a) * r.range(.25f, .72f)) + V3{0, 0, .1f}; float d = 9; for (const Player& P : g.players) if (innen(P)) d = std::min(d, distXY(P.m.p, q)); for (const Mob& m : g.mobs) d = std::min(d, 2 + distXY(m.p, q)); if (const RayHit h = g.world.col.ray(q + V3{0, 0, 3}, {0, 0, -1}, 5); !h.hit || h.p.z > R.p.z + .3f) d -= 6; if (d > bd) { bd = d; b = q; } } return b; }
void Riss::halten(Mob& b) const { // niemand laeuft ueber den Rand, auch nicht hinter jemandem her
	if (!da() || b.flies()) return; const RissPlan& P = plan(); for (const RissRaum& R : P.raum) if (distXY(R.p, b.home) < R.r) { const V2 d = b.p.xy() - R.p.xy(); const float l = len(d), m = rissRand(R, std::atan2(d.y, d.x)) - .8f - b.r(); if (l > m && l > .01f) { b.p.x = R.p.x + d.x / l * m; b.p.y = R.p.y + d.y / l * m; const float vn = dot(b.v, V3{d.x / l, d.y / l, 0}); if (vn > 0) b.v -= V3{d.x / l, d.y / l, 0} * vn; } return; }
}
void Riss::getroffen(Game& g, Mob& b, float k) { // geteiltes Leben: der Schlag geht zu gleichen Teilen an alle
	if (teilt || k <= 0 || !da() || !plan().regel(kRissGeteilt)) return; int n = 0; for (const Mob& o : g.mobs) n += meins(o); if (n < 2) return; const float s = k / float(n); b.hp += k - s; teilt = true; for (size_t i = 0; i < g.mobs.size(); ++i) { Mob& o = g.mobs[i]; if (!meins(o) || o.id == b.id) continue; o.hp -= s; o.flash = 0; g.emit(EvKind::Effect, -1, o.mid(), "riss.teilt", "", 1, b.mid() - o.mid()); if (o.hp <= 0) g.strikeMob(o, -1, 0, {0, 0, 1}, 0); } teilt = false;
}
void Riss::gefallen(Game& g, const Mob& b) {
	const RissPlan& P = plan(); const bool gross = b.gross(); g.mod.rpg.felled(g, b.p, P.gegner(), (gross ? 3.2f : b.heavy() ? 1.6f : .65f) * std::sqrt(P.kraft())); g.mod.tasche.spoils(g, {gross || b.heavy() ? Source::Marked : Source::Foe, mobDef(b.kind).key, P.beute(), 1, b.p, -1});
	if (P.regel(kRissZehrend)) { for (Player& q : g.players) if (innen(q) && q.fight.down <= 0) q.fight.light = std::min(g.maxLight(), q.fight.light + (gross ? 1.5f : b.heavy() ? .8f : .35f)); } else g.dropLoot(b); if (P.regel(kRissNachhall) && knalle.size() < 16) { knalle.push_back({b.mid(), 1.15f}); g.emit(EvKind::Effect, -1, b.mid(), "riss.glimmt", "", gross ? 1.6f : 1.f); }
}
void Riss::raumFrei(Game& g) {
	const RissPlan& P = plan(); const RissRaum& R = P.raum[size_t(raum)]; kampf = false; welle = rest = 0; reserve.clear(); for (Mob& b : g.mobs) if (meins(b)) { b.st = MobSt::Fade; b.t = 0; } if (R.lohn > 0) g.mod.rpg.felled(g, R.p, P.gegner(), R.lohn * std::sqrt(P.kraft())); if (R.auf == RissAuftrag::Schatz) g.mod.tasche.spoils(g, {Source::Chest, "naht", P.beute(), 1 + std::min(4, P.stufe / 40), R.p + V3{0, 0, .9f}, -1});
	g.emit(EvKind::Effect, -1, R.p, "riss.frei", std::to_string(raum), R.r); if (raum >= P.schritte()) { geschlossen(g); return; } ++raum; offen = 0; V3 a, b; rissSteg(P, raum, a, b); g.emit(EvKind::Effect, -1, a, "riss.steg", std::to_string(raum), 1, b - a); g.touchBoxes();
}
void Riss::geschlossen(Game& g) {
	const RissPlan& P = plan(); lage = Lage::Frei; offen = 0; const V3 m = P.raum.back().p; const int regeln = std::popcount(unsigned(P.regeln)); g.emit(EvKind::Effect, -1, m, "riss.zu", std::to_string(P.stufe), float(P.stufe)); g.mod.tasche.spoils(g, {Source::Chest, "naht", P.beute(), std::clamp(1 + regeln + std::max(0, P.stufe - kRissDeckel) / 15, 1, 5), m + V3{0, 0, .8f}, -1});
	for (size_t i = 0; i < g.players.size(); ++i) { if (!innen(g.players[i])) continue; const int pl = int(i); const bool neu = P.stufe > best(g, pl); if (neu) g.f.set(fakt(g, pl, "riss"), float(P.stufe)); g.f.add(fakt(g, pl, "riss.zahl"), 1); const int s = int(t); g.emit(EvKind::Step, pl, g.players[i].m.p, "Riss geschlossen, Stufe " + std::to_string(P.stufe), "In " + std::to_string(s / 60) + (s % 60 < 10 ? ":0" : ":") + std::to_string(s % 60) + " Minuten, mit " + (faeden == 1 ? "einem Faden" : faeden == 2 ? "zwei Fäden" : "drei Fäden") + " übrig." + (neu ? " So tief warst du noch nie." : "")); } ++faden; g.touchBoxes();
}
void Riss::lauf(Game& g, float dt) {
	const RissPlan& P = plan(); const RissRaum& R = P.raum[size_t(raum)]; for (size_t i = 0; i < g.players.size(); ++i) { const Player& q = g.players[i]; if (!innen(q) || q.reise >= 0) continue; const uint8_t bit = uint8_t(1u << (i & 7)); if (q.m.p.z < kRissMid.z - 14) { if (!(unten & bit)) { unten |= bit; g.wound(int(i), 1.f, {0, 0, 1}, 0, false); } } else if (rissRaumBei(P, q.m.p) >= 0) unten &= uint8_t(~bit); } // danebengetreten
	for (size_t i = 0; i < knalle.size();) if ((knalle[i].t -= dt) <= 0) { const V3 p = knalle[i].p; knalle.erase(knalle.begin() + std::ptrdiff_t(i)); g.emit(EvKind::Effect, -1, p, "riss.knall"); for (size_t k = 0; k < g.players.size(); ++k) if (const Player& q = g.players[k]; innen(q) && q.fight.down <= 0 && distXY(q.m.p, p) < 3.1f && std::fabs(q.m.p.z + 1 - p.z) < 3) g.maul(p, P.gegner(), int(k), .9f * P.kraft(), norm(flat(q.m.p - p), {1, 0, 0}), 7); } else ++i;
	if (!kampf) { if (R.auf == RissAuftrag::Schatz) return; bool los = false; for (const Player& q : g.players) los |= innen(q) && q.reise < 0 && q.fight.down <= 0 && rissRaumBei(P, q.m.p, -2.6f) == raum; if (!los) return; kampf = true; welle = 0; pause = .7f; if (R.auf != RissAuftrag::Waechter) neueWelle(g); std::string x = R.auf == RissAuftrag::Gezeichnet ? "Einer hier ist gross geworden von allen, die vor dir hier waren." : R.auf == RissAuftrag::Waechter ? "Hier hält jemand den Riss offen." : "Sie kommen in Wellen. Dahinter wartet der nächste Steg."; sage(g, rissTeilName(R.teil), x); return; }
	if (R.auf == RissAuftrag::Waechter) { const int who = int(wardenDefs().size()) + P.waechter; WardenFight* w = g.mod.hueter.find(who); if (w && w->st == WSt::Down) { raumFrei(g); return; } if (!w) { w = g.mod.hueter.start(g, who, 1, R.p + yawDir(R.raus) * 5.f, kRissFeld); if (w) { const bool glas = P.regel(kRissGlas); w->stufe = uint16_t(std::min(P.stufe, 60000)); w->biss = P.kraft() * (glas ? 1.5f : 1.f); w->full *= P.kraft() * (glas ? .55f : 1.f) * .8f; w->hp = w->full; } } rest = 1; return; }
	int lebend = 0; for (const Mob& b : g.mobs) lebend += meins(b);
	if (pause > 0) pause -= dt; else if (!reserve.empty() && lebend < 6 + 2 * drin(g)) { Rng r(R.saat + 977u * uint32_t(reserve.size()) + 31u * uint32_t(welle) + versuch); const uint8_t k = reserve.back(); reserve.pop_back(); const MobKind kind = MobKind(k & 127); if (Mob* b = g.spawnMob(kind, geburt(g, R, r))) { const bool glas = P.regel(kRissGlas); b->lvl = uint8_t(P.gegner()); b->mal = uint8_t(kMalRiss | (k & 128 ? kMalGross : 0) | (P.regel(kRissFlink) ? kMalFlink : 0)); b->kraft = P.kraft() * (glas ? .5f : 1.f); b->biss = P.kraft() * (glas ? 1.8f : 1.f); b->hp = b->full(); b->home = R.p; g.emit(EvKind::Effect, -1, b->p, "riss.erscheint", mobDef(kind).key, b->gross() ? 2.f : 1.f); ++lebend; pause = b->gross() ? .8f : .35f; } else reserve.push_back(k); }
	rest = lebend + int(reserve.size()); if (rest > 0) return; if (welle < R.wellen) { neueWelle(g); pause = 1.5f; } else raumFrei(g);
}
void Riss::tick(Game& g, float dt) {
	bool drinnen = false; for (const Player& P : g.players) drinnen |= innen(P) && P.reise < 0; if (da() && drinnen) { if (!frei()) t += dt; const float v = offen; offen += dt; if (v < .5f && offen >= .5f) g.touchBoxes(); }
	if (!g.authority) return; const int n = drin(g); if (!da()) { for (size_t i = 0; i < g.players.size(); ++i) if (innen(g.players[i]) && g.players[i].reise < 0) { g.players[i].reise = kReiseRissAb; g.players[i].reiseT = 0; } return; }
	if (!n) { leer += dt; if (leer > 1.5f) { leeren(g); lage = Lage::Leer; kampf = false; t = 0; g.touchBoxes(); } return; } leer = 0; if (lage == Lage::Lauf && drinnen) lauf(g, dt);
}
void Riss::druck(Game& g, int pl, float) { // wer ins Leere tritt, steht gleich wieder am Rand des naechsten Raums
	Player& q = g.players[size_t(pl)]; if (!da() || !innen(q) || q.reise >= 0 || q.m.p.z > kRissMid.z - 18) return; const RissPlan& P = plan(); size_t b = 0; float bd = 1e9f; for (size_t i = 0; i < P.raum.size() && int(i) <= raum; ++i) if (const float d = distXY(P.raum[i].p, q.m.p) - P.raum[i].r; d < bd) { bd = d; b = i; } const RissRaum& R = P.raum[b]; q.m.teleport(R.p + yawDir(R.rein) * (b ? R.r - 4.5f : 2.f) + V3{0, 0, .9f}, wrapPi(R.rein + kPi)); q.fight.safe = std::max(q.fight.safe, 1.5f);
}
void Riss::boxes(const Game&, std::vector<DynBox>& out) const { // Stege: Bretter aus Tuch, jedes auf seiner Hoehe
	if (!da()) return; const RissPlan& P = plan(); for (int i = 1; i <= raum && i <= P.schritte(); ++i) { if (i == raum && offen < .5f && !frei()) continue; V3 a, b; rissSteg(P, i, a, b); const V3 d = flat(b - a); const float L = len(d); const int n = std::max(2, int(std::ceil(L / .8f))); const Quat q = qYaw(yawOf(d)); for (int k = 0; k < n; ++k) { DynBox x; const float u = (float(k) + .5f) / float(n); x.c = mix(a, b, u) - V3{0, 0, .11f}; x.h = {L / float(n) * .5f + .03f, 1.75f, .11f}; x.q = q; x.mat = uint8_t(Mat::Planks); out.push_back(x); } }
}

// ------------------------------------------------------------------ Angebote
static int schritt(int st) { return st < 20 ? 1 : st < 60 ? 2 : 5; } // so weit dreht eine Spindel auf einmal
static V3 truhe(const RissRaum& R) { return R.p; }
void Riss::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Player& q = g.players[size_t(pl)]; const V3 at = q.m.p; if (innen(q)) { if (!da() || q.reise >= 0) return; const RissPlan& P = plan(); const RissRaum &A = P.raum[0], &H = P.raum.back(), &R = P.raum[size_t(raum)];
		if (dist(at, A.p) < A.r + 4) add("riss.raus", "Zurück durch den Rahmen", A.p + yawDir(A.rein) * (A.r * .62f) + V3{0, 0, 1.1f}, 2.6f, false, .3f, nullptr);
		if (!kampf && !frei() && R.auf == RissAuftrag::Schatz && dist(at, R.p) < 6) add("riss.truhe", "Truhe öffnen", truhe(R) + V3{0, 0, .7f}, 2.4f, false, .9f, nullptr);
		if (frei() && dist(at, H.p) < H.r) { const V3 o = H.p + yawDir(H.raus) * 9.f + V3{0, 0, 1.1f}; add("riss.weiter", "Weiter hinunter: Stufe " + std::to_string(P.stufe + 2), o, 3.4f, false, .9f, nullptr); add("riss.raus", "Den Riss hinter dir schliessen", H.p + yawDir(H.raus) * 3.f + V3{0, 0, 1.f}, 3.2f, false, .6f, nullptr); } return; }
	if (std::fabs(at.x - kRissOrt.x) > 20 || std::fabs(at.y - kRissOrt.y) > 20 || fernAt(at) != Fern::Kein) return; const V3 F = rissFuss(); const auto w = wartend(g, pl); if (dist(at, F) < 6) { std::string s = da() ? "Zu den anderen, Stufe " + std::to_string(plan().stufe) : "Durch den Riss: Stufe " + std::to_string(w->stufe); const uint8_t r = da() ? plan().regeln : w->regeln; if (r) s += ", " + rissRegelText(r); add("riss.rein", s, F + V3{0, 0, 1.2f}, 2.7f, false, .8f, nullptr); }
	if (da()) return; const int st = w->stufe; for (int k = 0; k < 2; ++k) if (const V3 p = rissKurbel(k); dist(at, p) < 5) { const bool geht = k ? st < hoechste(g, pl) : st > 1; add(k ? "riss.auf" : "riss.ab", k ? "Tiefer: Stufe " + std::to_string(std::min(hoechste(g, pl), st + schritt(st))) : "Flacher: Stufe " + std::to_string(std::max(1, st - schritt(st))), p + V3{0, 0, 1.f}, 1.8f, false, .7f, geht ? nullptr : k ? "Weiter reicht der Faden nicht. Er wird länger mit jedem Riss, den du schliesst." : "Flacher geht es nicht."); }
	if (const V3 p = rissSchiff(); dist(at, p) < 5) add("riss.neu", "Einen anderen Riss suchen", p + V3{0, 0, 1.f}, 1.7f, false, .5f, nullptr);
}
bool Riss::use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok) {
	if (id.rfind("riss.", 0) != 0) return false; ok = false; if (!echt(g, pl)) return true; const Player& q = g.players[size_t(pl)]; const std::string w = id.substr(5);
	if (w == "rein") ok = !innen(q) && dist(q.m.p, rissFuss()) < 8 && rein(g, pl); else if (w == "raus") { if (innen(q)) { ok = true; raus(g, pl); } } else if (w == "weiter") { if (innen(q) && frei()) { ok = true; tiefer(g); } }
	else if (w == "truhe") { if (!innen(q) || !da() || frei() || kampf) return true; const RissRaum& R = plan().raum[size_t(raum)]; if (R.auf != RissAuftrag::Schatz || dist(q.m.p, truhe(R)) > 5) return true; ok = true; kampf = true; welle = 0; pause = .5f; neueWelle(g); g.emit(EvKind::Effect, -1, truhe(R), "riss.truhe"); sage(g, "Nicht allein", "Der Deckel klemmt. Hinter dir geht etwas auf."); }
	else if (w == "auf" || w == "ab") { if (da() || dist(q.m.p, rissFuss()) > 12) return true; const int st = wartend(g, pl)->stufe, neu = std::clamp(w == "auf" && arg > 0 ? arg : w == "auf" ? st + schritt(st) : st - schritt(st), 1, hoechste(g, pl)); if (neu == st) return true; ok = true; stufe = neu; const auto p = wartend(g, pl); g.emit(EvKind::Effect, -1, rissKurbel(w == "ab" ? 0 : 1), "riss.kurbel", std::to_string(neu), float(neu)); g.emit(EvKind::Toast, pl, at, "Stufe " + std::to_string(neu) + (p->regeln ? ": " + rissRegelText(p->regeln) : std::string(", ohne eigene Regeln")) + "."); }
	else if (w == "neu") { if (da() || dist(q.m.p, rissFuss()) > 14) return true; ok = true; ++faden; const auto p = wartend(g, pl); g.emit(EvKind::Effect, -1, rissSchiff(), "riss.kurbel", "", 1); std::string s = std::to_string(p->schritte()) + " Räume"; if (p->regeln) s += ", " + rissRegelText(p->regeln); g.emit(EvKind::Toast, pl, at, "Ein anderer Riss: " + s + "."); }
	return true;
}

// ------------------------------------------------------------------ Spielstand und Netz. Ein laufender Riss behaelt Raum und Faeden, der Kampf beginnt nach dem Laden neu
void Riss::save(ModLines& l, bool) const { std::string o; if (faden != 1 || stufe) { LineOut{o}.s("saat").n(faden).n(stufe); l.push_back(o); } if (da()) { o.clear(); LineOut{o}.s("lauf").n(saat >> 16).n(saat & 0xffffu).n(jetzt).n(raum).n(faeden).n(frei()).n(double(t)); l.push_back(o); } }
bool Riss::read(const ModLines& l, int) {
	for (const std::string& q : l) { LineIn r{q}; const std::string w = r.word(); if (w == "saat") { faden = uint32_t(r.whole(1, 1000000000)); stufe = r.whole(0, 1000000); if (!r.ok) return false; } else if (w == "lauf") { const uint32_t a = uint32_t(r.whole(0, 65535)), b = uint32_t(r.whole(0, 65535)); jetzt = r.whole(1, 1000000); raum = r.whole(1, 40); faeden = r.whole(1, kRissFaeden); const int fr = r.whole(0, 1); const double z = r.n(); if (!r.ok || !(z >= 0) || z > 1e7) return false; saat = a << 16 | b; t = float(z); lage = fr ? Lage::Frei : Lage::Lauf; if (raum > plan().schritte()) return false; offen = 9; } else return false; } return true;
}
void Riss::loaded(Game& g, bool withPlayers) { if (withPlayers) { kampf = false; g.touchBoxes(); } }
void Riss::take(Riss& neu) { const bool gleich = neu.bauNr() == bauNr(); if (gleich) { neu.kampf = kampf; neu.welle = welle; neu.rest = rest; neu.offen = neu.raum == raum ? offen : 0.f; neu.t = t; } neu.versuch = versuch; *this = std::move(neu); }
bool Riss::put(const Game& g, int pl, int part, std::string& out) const {
	const Player& P = g.players[size_t(pl)]; if (part > 0 || !(innen(P) || P.reise == kReiseRiss || (fernAt(P.m.p) == Fern::Kein && distXY(P.m.p, rissFuss()) < 60))) return false;
	wire::Out o; o.u8(int(lage)).u16(int(saat >> 16)).u16(int(saat & 0xffffu)).u16(std::min(jetzt, 65535)).u8(raum).u8(int(kampf) | faeden << 1).u8(std::min(welle, 255)).u8(std::min(rest, 255)).f(std::min(t, 1e6f)).q8(std::min(offen, 9.f), 10).u8(versuch).u16(int(faden >> 16)).u16(int(faden & 0xffffu)).u16(std::min(stufe, 65535)); out = std::move(o.b); return true;
}
bool Riss::get(Game& g, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; const int la = r.u8(); const uint32_t s1 = uint32_t(r.u16()), s2 = uint32_t(r.u16()); const int j = r.u16(), ra = r.u8(), kf = r.u8(), w = r.u8(), re = r.u8(); const float z = r.f(), of = r.q8(10); const int v = r.u8(); const uint32_t f1 = uint32_t(r.u16()), f2 = uint32_t(r.u16()); const int wst = r.u16(); if (!r.end() || la >= int(Lage::Count) || j < 1 || (kf >> 1) > kRissFaeden || z < 0 || of < 0) return false; const uint32_t s = s1 << 16 | s2; if (la && ra > rissPlan(s, j)->schritte()) return false;
	const bool neu = la != int(lage) || s != saat || j != jetzt || ra != raum; saat = s; jetzt = j; lage = Lage(la); raum = ra; kampf = kf & 1; faeden = kf >> 1; welle = w; rest = re; versuch = uint8_t(v); faden = std::max(1u, f1 << 16 | f2); stufe = wst; if (std::fabs(z - t) > .4f) t = z; if (neu) { offen = of; g.touchBoxes(); } return true;
}
} // namespace aether
