// Regeln des Turms der Winde, siehe Aether/Turm.h. Der Raum steht in TurmBau.cpp, der Turm draussen in TurmAussen.cpp, die Waechter in Wardens/Turm*.cpp
#include "Aether/Turm.h"
#include "Aether/Game.h"
#include "Aether/Nightfolk.h"
#include "Wire.h"
#include "Zeile.h"

namespace aether {
// ------------------------------------------------------------------ Plan der hundert Stockwerke
const char* turmArtName(TurmArt a) { static const char* n[] = {"Wellen", "Ein Gezeichneter", "Schwindender Boden", "Aufstieg", "Drei Lichter", "Wächter"}; return n[size_t(a) % size_t(TurmArt::Count)]; }
const char* turmRegelName(TurmRegel r) { static const char* n[] = {"", "Gegenwind", "Dunkelheit", "Schnelle Gegner", "Zehrende Luft"}; return n[size_t(r) % size_t(TurmRegel::Count)]; }
const char* turmArtRat(TurmArt a) { static const char* n[] = {"Sie kommen in Wellen. Steh nicht, wo zwei zugleich hinwollen.", "Nur einer. Er ist gross geworden von allen, die vor dir hier waren.", "Der Boden bebt, bevor er fällt. Die Mitte hält.", "Oben ist eine Kante. Die Luft trägt, wenn du das Segel öffnest.", "Sie wollen nicht dich, sie wollen die drei Lichter. Eines muss brennen bleiben.", "Hier wartet jemand."}; return n[size_t(a) % size_t(TurmArt::Count)]; }
const char* turmStimmung(int k) { static const char* n[] = {"Wurzelgewölbe", "Uhrwerk", "Garten im Wind", "Sturmhalle", "Himmel"}; return n[size_t(std::clamp(k, 0, kTurmStimmungen - 1))]; }
static const char* rat(TurmRegel r) { static const char* n[] = {"", "Böen kommen aus wechselnder Richtung. Blätter fliegen voraus.", "Hier brennt fast nichts. Ihre Augen siehst du.", "Alles hier hat es eilig.", "Kein Licht kehrt von selbst zurück."}; return n[size_t(r) % size_t(TurmRegel::Count)]; }
static std::vector<TurmStock> plane() {
	std::vector<TurmStock> o(kTurmStock); using A = TurmArt; using R = TurmRegel;
	for (int z = 0; z < kTurmZehner; ++z) { Rng r(7100u + 97u * uint32_t(z)); std::array<A, 9> a{A::Wellen, A::Wellen, A::Wellen, A::Gezeichnet, A::Gezeichnet, A::Schwund, A::Aufstieg, A::Lichter, z & 1 ? A::Schwund : A::Lichter};
		// mischen, bis nie zwei gleiche aufeinander folgen. Das erste Stockwerk ueberhaupt sind Wellen, vor dem Waechter steht nie ein Gezeichneter
		for (int k = 0; k < 400; ++k) { for (size_t i = a.size() - 1; i > 0; --i) std::swap(a[i], a[r.next() % uint32_t(i + 1)]); bool gut = a.back() != A::Gezeichnet && (z > 0 || a[0] == A::Wellen); for (size_t i = 1; i < a.size(); ++i) gut = gut && a[i] != a[i - 1]; if (gut) break; }
		R vor = R::Keine; for (int i = 0; i < 10; ++i) { TurmStock& s = o[size_t(z * 10 + i)]; s.nr = z * 10 + i + 1; s.art = i == 9 ? A::Waechter : a[size_t(i)]; s.stimmung = std::min(kTurmStimmungen - 1, z / 2); s.saat = 40961u * uint32_t(s.nr) + 11u; s.stufe = 5 + int(std::lround(95.f * float(s.nr - 1) / float(kTurmStock - 1)));
			if (s.nr >= 4 && i != 9 && r.f() < .42f + .035f * float(z)) { static const std::array<std::array<R, 4>, 5> passt{{{R::Gegenwind, R::Dunkel, R::Flink, R::Zehrend}, {R::Gegenwind, R::Dunkel, R::Flink, R::Zehrend}, {R::Dunkel, R::Flink, R::Zehrend, R::Dunkel}, {R::Gegenwind, R::Dunkel, R::Gegenwind, R::Flink}, {R::Gegenwind, R::Dunkel, R::Flink, R::Zehrend}}}; s.regel = passt[size_t(s.art)][r.next() % 4]; if (s.regel == vor) s.regel = R::Keine; vor = s.regel; }
			s.wellen = s.art == A::Wellen ? 2 + s.nr / 30 : s.art == A::Lichter ? 3 + s.nr / 40 : s.art == A::Schwund ? 2 + s.nr / 50 : 1; s.punkte = s.art == A::Wellen ? 3 + s.nr / 18 : s.art == A::Lichter ? 3 + s.nr / 25 : s.art == A::Schwund ? 2 + s.nr / 30 : s.art == A::Gezeichnet ? s.nr / 24 : s.art == A::Aufstieg ? 1 + s.nr / 25 : 0;
			s.lohn = .7f * (s.art == A::Aufstieg ? 7.f : s.art == A::Schwund ? 4.5f : s.art == A::Lichter ? 4.f : s.art == A::Gezeichnet ? 3.5f : s.art == A::Waechter ? 0.f : 3.f) * (s.regel == R::Keine ? 1.f : 1.25f); } }
	return o;
}
const TurmStock& turmStock(int nr) { static const std::vector<TurmStock> v = plane(); return v[size_t(std::clamp(nr, 1, kTurmStock) - 1)]; }
std::string turmText(int nr) { const TurmStock& s = turmStock(nr); std::string o = "Stockwerk " + std::to_string(s.nr) + ", " + (s.art == TurmArt::Waechter ? std::string(turmWaechter()[size_t(s.nr / 10 - 1)].name) : std::string(turmArtName(s.art))); if (s.regel != TurmRegel::Keine) o += std::string(", ") + turmRegelName(s.regel); return o + ", Stufe " + std::to_string(s.art == TurmArt::Waechter ? turmWaechter()[size_t(s.nr / 10 - 1)].level : s.stufe); }
int turmEinstieg(int best) { return std::clamp(best / 10, 0, kTurmZehner - 1) * 10 + 1; }

// ------------------------------------------------------------------ Boden, Schacht, Lichter, Boeen: reine Rechnung aus Plan und Zeit
const TurmPlatte& turmPlatte(int i) { static const std::vector<TurmPlatte> v = [] { std::vector<TurmPlatte> o; const int n[] = {6, 10, 14}; const float r[] = {5.7f, 11.f, 16.4f, 21.8f}; for (int k = 0; k < 3; ++k) for (int j = 0; j < n[k]; ++j) o.push_back({r[k], r[k + 1] - .3f, kTau * (float(j) + .5f * float(k & 1)) / float(n[k]), kPi / float(n[k]) - .16f / (r[k] + 2)}); return o; }(); return v[size_t(std::clamp(i, 0, kTurmPlatten - 1))]; }
float turmPlatteDa(const TurmStock& s, int i, float t) {
	if (s.art != TurmArt::Schwund || t <= 0) return 1; const int schritt = 7 + 2 * int(s.saat % 6u) /* teilerfremd zu 30, ausser 15 */, j = (i * (schritt == 15 ? 19 : schritt) + int(s.saat >> 5)) % kTurmPlatten; const float takt = 2.7f - .008f * float(s.nr), erst = 7.f + takt * float(j), runde = takt * float(kTurmPlatten); constexpr float vor = 1.9f;
	if (t < erst - vor) return 1; const int k = std::max(0, int(std::floor((t - erst + vor) / runde))); float d = 1; for (int q = std::max(0, k - 1); q <= k; ++q) { const float f = erst + runde * float(q), weg = std::min(runde * .72f, 11.f + .16f * f); if (t >= f && t < f + weg) return 0; if (t < f && t > f - vor) d = std::min(d, (f - t) / vor * .98f + .01f); } return d; // je laenger der Kampf, desto laenger bleibt weg, was faellt: hoechstens rund zwei Drittel
}
const TurmSchacht& turmSchacht(int nr) {
	static const std::vector<TurmSchacht> v = [] { std::vector<TurmSchacht> o(kTurmStock); for (int n = 1; n <= kTurmStock; ++n) { const TurmStock& s = turmStock(n); if (s.art != TurmArt::Aufstieg) continue; TurmSchacht& S = o[size_t(n - 1)]; Rng r(s.saat + 5); S.hoch = 40.f + .16f * float(n); const int m = 5 + n / 30; float a = r.range(-.5f, .5f); const float dreh = r.f() < .5f ? 1.f : -1.f; V3 vor = kTurmMid + V3{kTurmAn.x + 5, 0, 0};
			for (int i = 0; i <= m; ++i) { const bool ziel = i == m; a += dreh * r.range(1.15f, 1.65f); const float z = S.hoch * float(i + 1) / float(m + 1), R = r.range(14.f, 18.f); const V3 p = kTurmMid + (ziel ? V3{0, 0, S.hoch} : V3{std::cos(a) * R, std::sin(a) * R, z}); const V3 mitte = ziel ? mix(vor, p, .45f) : [&] { const float b = a - dreh * .62f; return kTurmMid + V3{std::cos(b) * 13.f, std::sin(b) * 13.f, 0}; }(); // der Aufwind steht zwischen zwei Absaetzen
				S.wind.push_back({"turm.wind" + std::to_string(i), {mitte.x, mitte.y, std::max(kTurmMid.z - 1.5f, vor.z - 6.f) /* wer knapp vorbeifliegt, wird weiter unten noch gefangen */}, {mitte.x, mitte.y, p.z + 6.5f}, 5.6f, 7.4f - .012f * float(n), true, 2.1f /* der Wind nimmt den Gleiter auf eine Kreisbahn, nach aussen steuern fuehrt hinaus */, 1}); S.simse.push_back({p, ziel ? 6.f : r.range(3.9f, 4.6f) - .008f * float(n)}); vor = p; } } return o; }();
	return v[size_t(std::clamp(nr, 1, kTurmStock) - 1)];
}
V3 turmLicht(int i) { return kTurmMid + yawDir(kTau * float(i) / 3 + .5f) * 11.f; }
V3 turmSaeule(const TurmStock& s) { return s.art == TurmArt::Aufstieg ? kTurmMid + V3{0, 0, turmSchacht(s.nr).hoch} : kTurmMid; }
V2 turmBoe(const TurmStock& s, float t, float* droht) {
	if (droht) *droht = 0; if (s.regel != TurmRegel::Gegenwind || t <= 0) return {}; constexpr float T = 7.5f; const int k = int(t / T); const float q = t - T * float(k), a = kTau * hash2(k, s.nr, 77); const float b = smooth(3.4f, 4.1f, q) * smooth(6.6f, 5.9f, q); if (droht) *droht = smooth(1.9f, 3.2f, q) * smooth(4.2f, 3.6f, q); const float w = (2.6f + .018f * float(s.nr)) * b; return {std::cos(a) * w, std::sin(a) * w};
}

// ------------------------------------------------------------------ Lauf
static bool innen(const Player& P) { return P.used && fernAt(P.m.p) == Fern::Turm; }
static std::string fakt(const Game& g, int pl, const char* k) { return "p." + g.players[size_t(pl)].id + "." + k; }
int Turm::best(const Game& g, int pl) const { return pl >= 0 && pl < int(g.players.size()) ? std::clamp(int(g.f.get(fakt(g, pl, "turm"))), 0, kTurmStock) : 0; }
int Turm::einstieg(const Game& g, int pl) const { const int top = turmEinstieg(best(g, pl)); if (pl < 0 || pl >= int(g.players.size()) || !g.f.has(fakt(g, pl, "turm.ein"))) return top; return std::clamp((int(g.f.get(fakt(g, pl, "turm.ein"))) - 1) / 10 * 10 + 1, 1, top); }
int Turm::drin(const Game& g) const { int n = 0; for (const Player& P : g.players) n += innen(P) || (P.used && P.reise == kReiseTurm); return n; }
bool Turm::lebt(const Game& g) const { for (const Player& P : g.players) if (innen(P) && P.fight.down <= 0 && P.reise < 0) return true; return false; }
float Turm::atem() const { return !kaempft() ? 1.5f : plan().regel == TurmRegel::Zehrend ? 0.f : .12f; }
void Turm::sage(Game& g, const std::string& titel, const std::string& text) const { for (size_t i = 0; i < g.players.size(); ++i) if (innen(g.players[i]) || g.players[i].reise == kReiseTurm) g.emit(EvKind::Step, int(i), g.players[i].m.p, titel, text); }
void Turm::leeren(Game& g) { // was zum alten Stockwerk gehoerte, vergeht mit ihm
	std::erase_if(g.mobs, [](const Mob& b) { return b.mal & kMalTurm; }); std::erase_if(g.loot, [](const Loot& l) { return fernAt(l.p) == Fern::Turm; }); std::erase_if(g.mod.hueter.fights, [](const WardenFight& w) { return fernAt(w.home) == Fern::Turm; }); reserve.clear();
}
void Turm::setze(Game& g, int nr) { leeren(g); stock = std::clamp(nr, 1, kTurmStock); lage = Lage::Ansage; t = pause = leer = 0; welle = rest = 0; licht = {1, 1, 1}; unten = 0; ++versuch; g.touchBoxes(); }
void Turm::ziel(const Game& g, int pl, bool hinauf, V3& to, float& yaw) const {
	const float q = 1.15f * (float(pl % 4) - 1.5f); if (hinauf) { to = kTurmMid + kTurmAn + V3{0, q, .1f}; yaw = 0; return; }
	yaw = turmTuerYaw(); const V3 d = yawDir(yaw), s{-d.y, d.x, 0}; to = turmTuer() + d * 3.2f + s * q; const float z = g.world.ground(to + V3{0, 0, 2}); if (const RayHit h = g.world.col.ray(to + V3{0, 0, 2.5f}, {0, 0, -1}, 6); h.hit) to.z = h.p.z + .08f; else to.z = z + .1f;
}
bool Turm::rein(Game& g, int pl, int nr) {
	if (!g.authority || pl < 0 || pl >= int(g.players.size())) return false; Player& P = g.players[size_t(pl)]; if (P.reise >= 0 || P.fight.down > 0) return false; if (kaempft()) return false; if (stock <= 0) setze(g, std::min(nr, turmEinstieg(best(g, pl)))); P.reise = kReiseTurm; P.reiseT = 0; return true;
}
void Turm::hoch(Game& g) {
	if (!g.authority || !frei() || stock >= kTurmStock) return; const V3 s = turmSaeule(plan()); g.emit(EvKind::Effect, -1, s, "turm.hinauf", std::to_string(stock + 1), float(stock + 1)); setze(g, stock + 1); for (Player& P : g.players) if (innen(P)) { P.reise = kReiseTurm; P.reiseT = 0; P.holdUse = false; }
}
void Turm::raus(Game& g, int pl) { if (!g.authority || pl < 0 || pl >= int(g.players.size())) return; Player& P = g.players[size_t(pl)]; if (!innen(P)) return; P.reise = kReiseTurmAb; P.reiseT = 0; }
void Turm::verloren(Game& g) {
	const int zu = (stock - 1) / 10 * 10 + 1, war = stock; setze(g, zu); for (Player& P : g.players) if (innen(P)) { P.reise = kReiseTurm; P.reiseT = 0; P.fight.down = 0; P.fight.home = false; P.fight.light = g.maxLight(); P.fight.safe = std::max(P.fight.safe, 3.f); }
	sage(g, war == zu ? "Noch einmal" : "Zurück auf Stockwerk " + std::to_string(zu), war == zu ? "Der Turm gibt dich her. Verloren ist nichts als dieser Versuch." : "Der Wind hat dich beim letzten Zehner abgesetzt. Was du gefunden hast, bleibt dir.");
}
void Turm::sturz(Game& g, int pl) { // Lichter alle. Kaempfen die anderen noch, wartet man vor der Tuer; sonst geht es beim letzten Zehner weiter
	if (!g.authority || pl < 0 || pl >= int(g.players.size())) return; Player& P = g.players[size_t(pl)]; g.emit(EvKind::Effect, -1, P.m.p + V3{0, 0, 1}, "turm.sturz", std::to_string(pl)); bool andere = false; for (size_t i = 0; i < g.players.size(); ++i) andere |= int(i) != pl && innen(g.players[i]) && g.players[i].fight.down <= 0 && g.players[i].reise < 0;
	if (stock <= 0 || !kaempft() || !andere) { if (stock > 0) verloren(g); else raus(g, pl); return; } raus(g, pl); g.emit(EvKind::Step, pl, P.m.p, "Der Wind trägt dich hinunter", "Oben kämpfen die anderen weiter. Nach diesem Stockwerk geht die Tür wieder auf.");
}
void Turm::geschafft(Game& g) {
	const TurmStock& s = plan(); lage = Lage::Frei; t = 0; reserve.clear(); rest = 0; for (Mob& b : g.mobs) if ((b.mal & kMalTurm) && b.st != MobSt::Fade) { b.st = MobSt::Fade; b.t = 0; } g.touchBoxes(); g.emit(EvKind::Effect, -1, turmSaeule(s), "turm.saeule", std::to_string(s.nr), float(s.nr)); if (s.lohn > 0) g.mod.rpg.felled(g, kTurmMid, s.stufe, s.lohn);
	if (s.nr % 5 == 0 && s.art != TurmArt::Waechter) g.mod.tasche.spoils(g, {Source::Chest, "turm", s.stufe, 1, turmSaeule(s) + V3{0, 0, .5f}, -1});
	for (size_t i = 0; i < g.players.size(); ++i) { const Player& P = g.players[i]; if (!innen(P)) continue; const int pl = int(i); const bool neu = s.nr > best(g, pl); if (neu) { g.f.set(fakt(g, pl, "turm"), float(s.nr)); if (s.nr % 10 == 0) g.f.set(fakt(g, pl, "turm.ein"), float(turmEinstieg(s.nr))); }
		if (s.nr % 10 == 0) { if (const std::string k = fakt(g, pl, "turm.z") + std::to_string(s.nr / 10); !g.f.has(k)) { g.f.set(k, 1); lohn(g, pl, s.nr / 10); } else g.emit(EvKind::Step, pl, P.m.p, "Stockwerk " + std::to_string(s.nr) + " geschafft", "Den Lohn dieses Zehners hast du schon. Der Wind trägt dich trotzdem weiter."); }
		else g.emit(EvKind::Step, pl, P.m.p, "Stockwerk " + std::to_string(s.nr) + " geschafft", neu ? "Die Windsäule steht. Sie wartet, bis du so weit bist." : "Die Windsäule steht."); }
}
void Turm::lohn(Game& g, int pl, int z) {
	const TurmLohn& L = turmLohn(z); const Player& P = g.players[size_t(pl)]; if (L.def) { Gear q = g.mod.tasche.roll({Source::Main, "turm", turmStock(z * 10).stufe, 1, P.m.p, pl}, 1, L.def); if (z >= 10) q.rar = Rarity::Woven; g.mod.tasche.put(g, pl, std::move(q)); } if (L.segel) g.f.set(fakt(g, pl, "turm.segel"), float(L.segel)); if (L.umhang) g.f.set(fakt(g, pl, "turm.umhang"), float(L.umhang)); slow = 9; // gleich angelegt, am Stoffgestell vor dem Turm wieder abzulegen
	g.emit(EvKind::Effect, -1, P.m.p + V3{0, 0, 1}, "turm.lohn", std::to_string(pl), float(z)); g.emit(EvKind::Step, pl, P.m.p, L.name, L.text + std::string(" Titel: «") + L.titel + "».");
}

// ------------------------------------------------------------------ Wesen: je Stimmung eine eigene Schar, nach Kampfweise
namespace { struct Schar { MobKind nah, springt, fliegt, wirft, schwer; }; }
static const Schar& schar(int k) { using M = MobKind; static const Schar s[] = {{M::Dorn, M::Unruh, M::Irrschein, M::Schlund, M::Schlurfer}, {M::Scherbe, M::Unruh, M::Splitter, M::Glut, M::Zeiger}, {M::Greifer, M::Halm, M::Sichel, M::Ranke, M::Huene}, {M::Schlacke, M::Reif, M::Sichel, M::Gischt, M::Huene}, {M::Raeuber, M::Halm, M::Zehrer, M::Schlund, M::Zeiger}}; return s[size_t(std::clamp(k, 0, kTurmStimmungen - 1))]; }
void Turm::neueWelle(Game& g) {
	const TurmStock& s = plan(); const Schar& S = schar(s.stimmung); Rng r(s.saat + 131u * uint32_t(welle)); const int leute = std::max(1, drin(g)); float p = float(s.punkte) * (1 + .55f * float(leute - 1)); reserve.clear(); auto rein = [&](MobKind k, bool gross) { if (reserve.size() < 24) reserve.push_back(uint8_t(int(k) | (gross ? 128 : 0))); };
	if (s.art == TurmArt::Gezeichnet) { const int w = int(r.next() % 3); rein(w == 0 ? S.nah : w == 1 ? S.schwer : S.springt, true); if (leute > 2) rein(S.nah, true); }
	int schwer = 0; const bool luft = s.art == TurmArt::Schwund, steig = s.art == TurmArt::Aufstieg; while (p >= 1) { const float w = r.f(); // ueber fallendem Boden kommt, was fliegt oder wirft: sonst faellt es von allein
		if (steig || (luft && w < .68f)) { rein(S.fliegt, false); p -= 1; } else if (luft) { rein(S.wirft, false); p -= 1.3f; } else if (w < .14f + .001f * float(s.nr) && p >= 2.6f && schwer < 1 + s.nr / 50 && s.nr > 6) { rein(S.schwer, false); ++schwer; p -= 2.6f; } else if (w < .42f) { rein(S.springt, false); p -= .9f; } else if (w < .68f || s.nr < 3) { rein(S.nah, false); p -= 1; } else if (w < .86f) { rein(S.fliegt, false); p -= 1; } else { rein(S.wirft, false); p -= 1.3f; } }
	++welle; if (!reserve.empty()) for (size_t i = 0; i < g.players.size(); ++i) if (innen(g.players[i])) { g.emit(EvKind::Effect, int(i), kTurmMid, "turm.welle", std::to_string(welle), float(s.wellen)); }
}
static V3 geburt(const Game& g, const Turm& T, const TurmStock& s, MobKind k, Rng& r, int nr) {
	if (s.art == TurmArt::Aufstieg) { const auto& S = turmSchacht(s.nr).simse; return S[size_t(1 + nr) % S.size()].p + V3{0, 0, 3}; } V3 b = kTurmMid + V3{12, 0, .1f}; float bd = -1; for (int i = 0; i < 10; ++i) { V3 q = kTurmMid + yawDir(r.range(0, kTau)) * r.range(8.f, 20.f) + V3{0, 0, .1f}; if (s.art == TurmArt::Schwund) { const int pl = int(r.next() % uint32_t(kTurmPlatten)); if (turmPlatteDa(s, pl, T.uhr()) < 1) continue; const TurmPlatte& P = turmPlatte(pl); q = kTurmMid + yawDir(P.a) * ((P.r0 + P.r1) * .5f) + V3{0, 0, .1f}; }
		float d = 1e9f; for (const Player& P : g.players) if (innen(P)) d = std::min(d, distXY(P.m.p, q)); for (const Mob& m : g.mobs) d = std::min(d, 2 + distXY(m.p, q)); for (int l = 0; l < kTurmLichter && s.art == TurmArt::Lichter; ++l) d = std::min(d, distXY(turmLicht(l), q)); if (d = std::min(d, 9.f); d > bd) { bd = d; b = q; } } (void)k; return b;
}
void Turm::gefallen(Game& g, const Mob& b) { // aus Game::strikeMob: besiegt
	const bool gross = b.gross(); g.mod.rpg.felled(g, b.p, std::max<int>(1, b.lvl), gross ? 5.f : b.heavy() ? 2.5f : 1.f); g.mod.tasche.spoils(g, {gross || b.heavy() ? Source::Marked : Source::Foe, mobDef(b.kind).key, std::max<int>(1, b.lvl), 1, b.p, -1}); if (plan().regel != TurmRegel::Zehrend) g.dropLoot(b);
}
void Turm::lauf(Game& g, float dt) {
	const TurmStock& s = plan(); int lebend = 0; for (Mob& b : g.mobs) if ((b.mal & kMalTurm) && b.st != MobSt::Fade) { if (b.p.z < kTurmMid.z - 9 && !b.flies()) { b.st = MobSt::Fade; b.t = 0; g.emit(EvKind::Effect, -1, b.mid(), "wesen.frei", mobDef(b.kind).key, 1, {0, 0, -1}); continue; } /* mit dem Boden gefallen: kein Lohn */ ++lebend; }
	if (s.art == TurmArt::Waechter) { const int who = int(wardenDefs().size()) + s.nr / 10 - 1; const WardenFight* w = g.mod.hueter.find(who); if (w && w->st == WSt::Down) { geschafft(g); return; } if (!w && lebt(g)) g.mod.hueter.start(g, who, 1, kTurmMid + V3{4, 0, 0}, kTurmR - 2.5f); rest = 1; return; }
	if (s.art == TurmArt::Aufstieg) { const V3 z = turmSaeule(s); for (const Player& P : g.players) if (innen(P) && P.m.grounded() && P.fight.down <= 0 && P.m.p.z > z.z - .6f && distXY(P.m.p, z) < 6.6f) { geschafft(g); return; } }
	if (s.art == TurmArt::Lichter) { int an = 0; for (int i = 0; i < kTurmLichter; ++i) { float& L = licht[size_t(i)]; if (L <= 0) continue; const V3 c = turmLicht(i); float zehr = 0; for (const Mob& b : g.mobs) if ((b.mal & kMalZehrt) && b.st != MobSt::Fade && b.st != MobSt::Rise && b.st != MobSt::Stagger && distXY(b.p, c) < 3.f + mobDef(b.kind).r) zehr += b.heavy() ? .05f : .024f; if (zehr > 0) { const int vor = int(L * 8); L -= zehr * dt; if (int(L * 8) != vor || L <= 0) g.emit(EvKind::Effect, -1, c, L <= 0 ? "turm.licht.aus" : "turm.licht", std::to_string(i), std::max(0.f, L)); if (L <= 0) { L = 0; for (Mob& b : g.mobs) if (b.mal & kMalZehrt) { float bd = 1e9f; for (int k = 0; k < kTurmLichter; ++k) if (licht[size_t(k)] > 0 && distXY(turmLicht(k), b.p) < bd) { bd = distXY(turmLicht(k), b.p); b.home = turmLicht(k); } } } } an += L > 0; } if (!an) { sage(g, "Dunkel", "Das letzte Licht ist aus."); verloren(g); return; } }
	if (s.art == TurmArt::Schwund) for (size_t i = 0; i < g.players.size(); ++i) { const Player& P = g.players[i]; if (!innen(P)) continue; const uint8_t bit = uint8_t(1u << (i & 7)); if (P.m.p.z < kTurmMid.z - 6) { if (!(unten & bit)) { unten |= bit; g.wound(int(i), 1.f, {0, 0, 1}, 0, false); } } else if (P.m.p.z > kTurmMid.z - 1) unten &= uint8_t(~bit); }
	// Nachschub: hoechstens acht zugleich, damit niemand in einem Knaeuel untergeht
	if (pause > 0) { pause -= dt; } else if (!reserve.empty() && lebend < 6 + 2 * drin(g)) { Rng r(s.saat + 977u * uint32_t(reserve.size()) + 31u * uint32_t(welle) + versuch); const uint8_t k = reserve.back(); reserve.pop_back(); const MobKind kind = MobKind(k & 127); if (Mob* b = g.spawnMob(kind, geburt(g, *this, s, kind, r, int(reserve.size())))) { b->lvl = uint8_t(s.stufe); b->mal = uint8_t(kMalTurm | (k & 128 ? kMalGross : 0) | (s.regel == TurmRegel::Flink ? kMalFlink : 0) | (s.art == TurmArt::Lichter ? kMalZehrt : 0)); b->hp = b->full(); if (s.art == TurmArt::Lichter) { int w = int(r.next() % 3u); for (int q = 0; q < 3 && licht[size_t(w)] <= 0; ++q) w = (w + 1) % 3; b->home = turmLicht(w); } g.emit(EvKind::Effect, -1, b->p, "turm.erscheint", mobDef(kind).key, b->gross() ? 2.f : 1.f); ++lebend; pause = b->gross() ? .8f : .35f; } else reserve.push_back(k); }
	rest = lebend + int(reserve.size()); if (rest > 0 || s.art == TurmArt::Aufstieg) return; if (welle < s.wellen) { neueWelle(g); pause = 1.6f; } else geschafft(g);
}
void Turm::tick(Game& g, float dt) {
	t += dt; if (stock > 0 && plan().art == TurmArt::Schwund && lage != Lage::Leer) { uint32_t m = 0; for (int i = 0; i < kTurmPlatten; ++i) if (turmPlatteDa(plan(), i, uhr()) > 0) m |= 1u << i; if (m != platten) { for (int i = 0; i < kTurmPlatten; ++i) if ((platten >> i & 1) && !(m >> i & 1)) { const TurmPlatte& P = turmPlatte(i); g.emit(EvKind::Effect, g.authority ? -1 : -2, kTurmMid + yawDir(P.a) * ((P.r0 + P.r1) * .5f), "turm.platte", std::to_string(i)); } platten = m; g.touchBoxes(); } }
	if ((slow += dt) > 1) { slow = 0; for (size_t i = 0; i < vorteil.size(); ++i) { vorteil[i].fill(0); if (i < g.players.size() && g.players[i].used) for (int z = 1; z <= kTurmZehner; ++z) if (const TurmLohn& L = turmLohn(z); L.boon != Boon::Count && turmHat(g.f, g.players[i].id, z)) vorteil[i][size_t(L.boon)] += L.um; } }
	if (!g.authority) return; const int n = drin(g); if (stock <= 0) { for (size_t i = 0; i < g.players.size(); ++i) if (innen(g.players[i]) && g.players[i].reise < 0) { Player& P = g.players[i]; P.reise = kReiseTurmAb; P.reiseT = 0; } return; } // ohne Lauf gibt es kein Stockwerk: hinunter
	if (!n) { leer += dt; if (leer > 1.5f) { leeren(g); stock = 0; lage = Lage::Leer; t = 0; } return; } leer = 0;
	if (lage == Lage::Ansage) { if (!lebt(g)) t = 0; bool los = false; for (const Player& P : g.players) los |= innen(P) && P.reise < 0 && dist(P.m.p, kTurmMid) < 60 && P.m.p.x > kTurmMid.x + kTurmAn.x + 3.4f; if (los && t > .6f && g.fern.stock == stock) { lage = Lage::Lauf; t = 0; welle = 0; pause = .8f; const TurmStock& s = plan(); if (s.art != TurmArt::Waechter) neueWelle(g); g.touchBoxes(); std::string x = turmArtRat(s.art); if (s.regel != TurmRegel::Keine) x += std::string(" ") + rat(s.regel); sage(g, turmText(stock), x); } return; }
	if (lage == Lage::Lauf) lauf(g, dt);
}

// ------------------------------------------------------------------ Bewegung: Aufwinde, Boeen, der schwindende Boden
void Turm::drafts(std::vector<Updraft>& out) const {
	if (stock <= 0) return; const TurmStock& s = plan(); if (s.art == TurmArt::Aufstieg) { const auto& W = turmSchacht(s.nr).wind; out.insert(out.end(), W.begin(), W.end()); }
	if (frei()) { const V3 a = turmSaeule(s); out.push_back({"turm.saeule", a, a + V3{0, 0, 9.5f}, 2.4f, 5.f, true, 1.2f, 1}); }
}
void Turm::druck(Game& g, int pl, float dt) {
	Player& P = g.players[size_t(pl)]; if (stock <= 0 || !innen(P) || P.reise >= 0) return; Mover& m = P.m; const TurmStock& s = plan();
	if (const V2 b = turmBoe(s, uhr()); b.x != 0 || b.y != 0) { const float k = m.mode == Move::Climb || m.mode == Move::Mantle || m.mode == Move::Sit ? 0.f : m.grounded() ? 1.f : 1.5f; const V3 d = V3{b.x, b.y, 0} * (k * dt); if (const float l = len(d); l > 1e-5f) if (const RayHit h = g.world.col.ray(m.p + V3{0, 0, .7f}, d * (1 / l), l + Mover::R + .05f); !h.hit) m.p += d; }
	if (s.art == TurmArt::Schwund && m.p.z < kTurmMid.z - 14) { m.teleport(kTurmMid + V3{-1.6f + 1.1f * float(pl % 4), 0, 1.4f}, 0); P.fight.safe = std::max(P.fight.safe, 1.5f); }
}
void Turm::boxes(const Game&, std::vector<DynBox>& out) const { // Platten als Quader mit Umriss
	if (stock <= 0 || plan().art != TurmArt::Schwund) return; static const std::vector<std::vector<V2>> rand = [] { std::vector<std::vector<V2>> o; for (int i = 0; i < kTurmPlatten; ++i) { const TurmPlatte& P = turmPlatte(i); const float m = (P.r0 + P.r1) * .5f; std::vector<V2> q; auto p = [&](float r, float a) { q.push_back({r * std::cos(a) - m, r * std::sin(a)}); }; p(P.r0 * std::cos(P.h), -P.h); for (int k = -2; k <= 2; ++k) p(P.r1, P.h * float(k) * .5f); p(P.r0 * std::cos(P.h), P.h); o.push_back(std::move(q)); } return o; }();
	for (int i = 0; i < kTurmPlatten; ++i) { if (turmPlatteDa(plan(), i, uhr()) <= 0) continue; const TurmPlatte& P = turmPlatte(i); DynBox b; const float m = (P.r0 + P.r1) * .5f; b.c = kTurmMid + yawDir(P.a) * m - V3{0, 0, .4f}; b.h = {(P.r1 - P.r0) * .5f + .6f, P.r1 * std::sin(P.h) + .05f, .4f}; b.q = qYaw(P.a); b.mat = uint8_t(Mat::Stone); b.flags = kTriNoClimb; b.rim = &rand[size_t(i)]; out.push_back(b); }
}

// ------------------------------------------------------------------ Handgriffe
void Turm::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Player& P = g.players[size_t(pl)]; const V3 at = P.m.p; if (innen(P)) { if (stock <= 0 || P.reise >= 0) return; const V3 s = turmSaeule(plan()); if (frei()) add(stock < kTurmStock ? "turm.hoch" : "turm.raus", stock < kTurmStock ? "Hinauf: " + turmText(stock + 1) : std::string("Vom höchsten Punkt hinuntertragen lassen"), s + V3{0, 0, 1}, 3.2f, false, .8f, nullptr); add("turm.raus", "Den Turm verlassen", kTurmMid + kTurmAn + V3{-8.f, 0, 1.f}, 2.6f, false, .1f, nullptr); return; }
	if (std::fabs(at.x - kTurmOrt.x) > 40 || std::fabs(at.y - kTurmOrt.y) > 40) return; const V3 tuer = turmTuer(), r = turmRose();
	if (dist(at, tuer) < 6) { const bool laeuft = stock > 0; add("turm.rein", laeuft ? "Zu den anderen: " + turmText(stock) : "Eintreten: " + turmText(einstieg(g, pl)), tuer + V3{0, 0, 1.1f}, 2.6f, false, .7f, laeuft && kaempft() ? "Oben wird gekämpft. Zwischen zwei Stockwerken geht die Tür wieder auf." : nullptr); }
	if (const V3 tr = turmTruhe(); dist(at, tr) < 6) { const std::string& id = P.id; int s = 0, u = 0; for (int z = 1; z <= kTurmZehner; ++z) if (turmHat(g.f, id, z)) { s += turmLohn(z).segel > 0; u += turmLohn(z).umhang > 0; } const int si = turmTraegt(g.f, id, false), ui = turmTraegt(g.f, id, true); const V3 q{-std::sin(turmTuerYaw()), std::cos(turmTuerYaw()), 0};
		if (s) add("turm.segel", std::string("Segel: ") + (si ? turmSegel(si).name : "das eigene"), tr + q * .8f + V3{0, 0, 1.2f}, 1.7f, false, .5f, nullptr); if (u) add("turm.umhang", std::string("Umhang: ") + (ui ? turmUmhang(ui).name : "der eigene"), tr - q * .8f + V3{0, 0, 1.2f}, 1.7f, false, .5f, nullptr); if (!s && !u) add("turm.segel", "Stoffgestell ansehen", tr + V3{0, 0, 1.2f}, 1.7f, false, .5f, nullptr); }
	if (dist(at, r) < 5) { const int b = best(g, pl); add("turm.rose", b < 10 ? std::string("Windrose ansehen") : "Windrose drehen, Einstieg jetzt bei Stockwerk " + std::to_string(einstieg(g, pl)), r + V3{0, 0, 1.f}, 1.9f, false, .6f, nullptr); }
}
bool Turm::use(Game& g, int pl, const std::string& id, int arg, V3 at, bool& ok) {
	if (id.rfind("turm.", 0) != 0) return false; ok = false; if (pl < 0 || pl >= int(g.players.size())) return true; const Player& P = g.players[size_t(pl)]; const std::string w = id.substr(5);
	if (w == "hoch") { if (innen(P) && frei() && stock < kTurmStock) { ok = true; hoch(g); } } else if (w == "raus") { if (innen(P)) { ok = true; raus(g, pl); } }
	else if (w == "rein") ok = !innen(P) && dist(P.m.p, turmTuer()) < 8 && rein(g, pl, einstieg(g, pl));
	else if (w == "segel" || w == "umhang") { ok = dist(P.m.p, turmTruhe()) < 8; if (!ok) return true; const bool um = w == "umhang"; std::vector<int> da{0}; for (int z = 1; z <= kTurmZehner; ++z) if (const int k = um ? turmLohn(z).umhang : turmLohn(z).segel; k && turmHat(g.f, P.id, z)) da.push_back(k); if (da.size() < 2) { g.emit(EvKind::Dialog, pl, at, "", "Hundert Haken aus Messing, alle leer. An jedem zehnten hängt noch ein Faden."); return true; } const auto it = std::find(da.begin(), da.end(), turmTraegt(g.f, P.id, um)); const size_t n = it == da.end() ? 0 : size_t(it - da.begin() + 1) % da.size(); g.f.set(fakt(g, pl, um ? "turm.umhang" : "turm.segel"), float(da[n])); g.emit(EvKind::Sound, -1, at, "tuch"); g.emit(EvKind::Toast, pl, at, std::string(um ? "Umhang: " : "Segel: ") + (da[n] ? (um ? turmUmhang(da[n]).name : turmSegel(da[n]).name) : um ? "der eigene" : "das eigene") + "."); }
	else if (w == "rose") { ok = true; const int b = best(g, pl), top = turmEinstieg(b); if (b < 10) { g.emit(EvKind::Dialog, pl, at, "", b ? "Auf der Rose sind hundert Striche, jeder zehnte aus Messing. Dein Zeiger steht auf " + std::to_string(b) + ". Erst ein Zehner hält ihn fest." : "Auf der Rose sind hundert Striche, jeder zehnte aus Messing. Der Zeiger steht ganz unten."); return true; }
		const int jetzt = einstieg(g, pl), neu = arg > 0 ? std::clamp((arg - 1) / 10 * 10 + 1, 1, top) : jetzt >= top ? 1 : jetzt + 10; g.f.set(fakt(g, pl, "turm.ein"), float(neu)); g.emit(EvKind::Effect, -1, turmRose(), "turm.rose", std::to_string(neu), float(neu)); g.emit(EvKind::Toast, pl, at, "Einstieg bei Stockwerk " + std::to_string(neu) + ", " + turmStimmung(turmStock(neu).stimmung) + "."); }
	return true;
}

// ------------------------------------------------------------------ Spielstand und Netz. Gespeichert wird nur, auf welchem Stockwerk der Lauf steht; der Kampf beginnt nach dem Laden neu
void Turm::save(ModLines& l, bool) const { if (stock <= 0) return; std::string o; LineOut{o}.s("lauf").n(stock); l.push_back(std::move(o)); }
bool Turm::read(const ModLines& l, int) { for (const std::string& q : l) { LineIn r{q}; if (r.word() != "lauf") return false; const float n = r.f(); if (!r.ok || n < 1 || n > kTurmStock) return false; stock = int(n); lage = Lage::Ansage; } return true; }
void Turm::loaded(Game& g, bool withPlayers) { if (withPlayers) { platten = ~0u; g.touchBoxes(); } }
void Turm::take(Turm& neu) { if (neu.stock == stock) return; const uint8_t v = versuch; *this = std::move(neu); versuch = v; platten = ~0u; }
bool Turm::put(const Game& g, int pl, int part, std::string& out) const {
	const Player& P = g.players[size_t(pl)]; if (part > 0 || !(innen(P) || P.reise == kReiseTurm || dist(P.m.p, turmTuer()) < 60)) return false;
	wire::Out o; o.u8(stock).u8(int(lage)).f(std::min(t, 1e5f)).u8(std::min(welle, 255)).u8(std::min(rest, 255)).u8(versuch); for (float x : licht) o.q8(sat(x), 1); out = std::move(o.b); return true;
}
bool Turm::get(Game& g, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; const int s = r.u8(), la = r.u8(); const float z = r.f(); const int w = r.u8(), re = r.u8(), v = r.u8(); std::array<float, kTurmLichter> L{}; for (float& x : L) x = r.q8(1); if (!r.end() || s > kTurmStock || la >= int(Lage::Count) || z < 0 || (s == 0) != (la == 0)) return false; for (float x : L) if (x < 0) return false;
	if (s != stock || la != int(lage) || v != versuch) { platten = ~0u; g.touchBoxes(); } if (s != stock || la != int(lage) || v != versuch || std::fabs(z - t) > .25f) t = z; stock = s; lage = Lage(la); welle = w; rest = re; versuch = uint8_t(v); licht = L; return true;
}
} // namespace aether
