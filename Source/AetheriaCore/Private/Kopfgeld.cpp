// Kopfgelder: Zettel, Auftraege, Kampf der Gesuchten, Lohn und Ruf. Daten: KopfgeldDaten.cpp, Gestalt: KopfgeldGeo.cpp, Effekte: KopfgeldBuehne.cpp.
#include "Aether/Berg.h"
#include "Aether/Kopfgeld.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Outer.h"
#include "Aether/Region.h"
#include "Aether/Hamlet.h"
#include "Wire.h"
#include "Zeile.h"
#include <algorithm>

namespace aether {
using namespace layout;
namespace {
constexpr float kRufWeit = 26, kFlucht = 52, kSpurNah = 34; constexpr int kWellen = 3, kUeberfaelle = 2; constexpr float kUeberfallAb[kUeberfaelle] = {.28f, .62f};
uint32_t saatOf(const std::string& s, uint32_t h = 2166136261u) { for (char c : s) h = (h ^ uint8_t(c)) * 16777619u; return h ? h : 1; }
std::string fakt(int d, const char* k) { return std::string("kopf.") + brettDorf(d) + "." + k; }
bool wach(const Player& P) { return P.used && P.fight.down <= 0 && !P.fight.home; }
int spieltag(const Game& g) { return int(g.day) + 1; }
int hoechste(const Game& g) { int L = 1; for (size_t i = 0; i < g.players.size(); ++i) if (g.players[i].used) L = std::max(L, g.mod.rpg.level(g, int(i))); return L; }
const char* mehrereVon(MobKind k) { static const char* n[] = {"Russlinge", "Dunkelfalter", "Steinmahre", "Schattenbilder", "Nebelgreifer", "Irrscheine", "Tangschlurfer", "Gischtspeier", "Halmspringer", "Windsicheln", "Hagezecken", "Rosenstelzer", "Scherbenläufer", "Splitterlichter", "Eishünen", "Reifspringer", "Schlackenkriecher", "Glutspeier", "Zeigerschreiter", "Unruhspringer", "Wolkenzehrer", "Glanzräuber", "Sporenhocker", "Schlundwürmer", "Rippenläufer", "Magenegel", "Aasmotten", "Letterlinge", "Bücherwürmer", "Loseblätter", "Kraterkrebse", "Glasreiher", "Versteinerte"}; static_assert(sizeof n / sizeof n[0] == size_t(MobKind::Count)); return n[std::min(size_t(k), size_t(MobKind::Count) - 1)]; }
MobKind artOf(const std::string& key) { for (int k = 0; k < int(MobKind::Count); ++k) if (key == mobDef(MobKind(k)).key) return MobKind(k); return MobKind::Count; }
MobKind hiesige(int d, int i) { const MobKind k = nightOf(brettGebiet(d), i); return k != MobKind::Count ? k : i & 1 ? MobKind::Moth : MobKind::Soot; }
const Revier* revier(int d, const std::string& id) { for (const Revier& r : reviere(d)) if (r.id == id) return &r; return nullptr; }
V3 revierP(const Game& g, int d, const std::string& id) { const Revier* r = revier(d, id); if (!r) return {0, 0, -999}; V3 p = r->p; p.z = folkGround(g.world, d > 0 ? villages()[size_t(d) - 1].realm : Realm::Valley, p.x, p.y); return p; }
bool verwandt(int d, int e) { if (d == e) return false; const Realm a = d ? villages()[size_t(d) - 1].realm : Realm::Valley, b = e ? villages()[size_t(e) - 1].realm : Realm::Valley; return a == Realm::Valley && b == Realm::Valley; }
V2 mitte(int d) { return d ? villageMid(size_t(d) - 1).xy() : kSquare.xy(); }
int naechsteFrei(const std::vector<Auftrag>& A, int n) { for (int i = 0; i < 250; ++i) { const int k = 1 + (n - 1 + i) % 250; bool frei = true; for (const Auftrag& a : A) frei = frei && a.id != k; if (frei) return k; } return 1; }
}

// ------------------------------------------------------------------ Brett
// Lage zur Dorfmitte; die Bedingungen stehen im Test kopfgeld_bretter
static V2 lage(int d) {
	static constexpr float L[][2] = {{4.3f, 1.4f}, {5.7f, 5.7f}, {6.7f, 3.4f}, {2.f, 6.2f}, {-4.4f, -3.2f}, {5.f, 0}, {4.1f, 5.7f}, {4.4f, .7f}, {5.7f, -5.7f}, {4.7f, 6.5f}, {4.4f, .7f}, {8.1f, 2.6f}, {0, -8.5f}};
	d = std::clamp(d, 0, brettDoerfer() - 1); if (d < int(std::size(L))) return {L[d][0], L[d][1]}; const int h = hamletOf(size_t(d) - 1); return h < 0 ? V2{4.3f, 1.4f} : hamlets()[size_t(h)].brett;
}
V2 brettXY(int d) { return mitte(std::clamp(d, 0, brettDoerfer() - 1)) + lage(d); }
Xf brettOrt(const World& w, int d) {
	d = std::clamp(d, 0, brettDoerfer() - 1); const V2 q = lage(d), p = mitte(d) + q; return {{p.x, p.y, folkGround(w, d ? villages()[size_t(d) - 1].realm : Realm::Valley, p.x, p.y)}, qYaw(std::atan2(-q.y, -q.x))};
}
const char* jagdName(Jagd j) { static const char* n[] = {"Gesucht", "Rudel", "Nachtlager", "Hüter", "Lieferung"}; return n[std::min<size_t>(size_t(j), 4)]; }

const char* mehrere(MobKind k) { return mehrereVon(k); }

// ------------------------------------------------------------------ Zettel
float kopfWert(Jagd a, int s) { static constexpr float W[5][3] = {{7, 10, 15}, {4, 6, 9}, {4, 6, 10}, {16, 20, 26}, {7, 10, 14}}; return W[std::min<size_t>(size_t(a), 4)][std::clamp(s, 0, 2)]; }
double kopfFunken(const Zettel& z) { return std::floor(4 * double(kopfWert(z.art, z.schwere)) * double(growth(float(z.stufe)))); }
int kopfRuf(const Zettel& z) { return 1 + z.schwere; }
Spoils kopfBeute(const Zettel& z) { Spoils s; s.from = z.art == Jagd::Hueter || (z.schwere > 1 && z.art != Jagd::Rudel && z.art != Jagd::Fracht) ? Source::Marked : Source::Work; s.id = "kopfgeld"; s.level = std::clamp(z.stufe, 1, kMaxLevel); s.rank = std::clamp(z.schwere + 1, 1, kWardenRanks); return s; }
std::string kopfTitel(const Zettel& z) {
	switch (z.art) {
	case Jagd::Gesucht: { const int i = gesuchtNo(z.wer); return i < 0 ? "Gesucht" : gesuchte()[size_t(i)].name; }
	case Jagd::Rudel: { const MobKind k = artOf(z.wer); return std::string("Das Rudel: ") + (k == MobKind::Count ? "Wesen" : mehrereVon(k)); }
	case Jagd::Lager: return "Die Nacht der drei Wellen";
	case Jagd::Hueter: { const int i = wardenIndex(z.wer); static const char* const rom[] = {"I", "II", "III", "IV", "V"}; return (i < 0 ? std::string("Ein Hüter") : std::string(wardenDefs()[size_t(i)].name)) + ", Rang " + rom[std::clamp(z.rang, 1, 5) - 1]; }
	default: return std::string("Ein Paket für ") + brettName(z.ziel); }
}
std::string kopfText(const Zettel& z) {
	const uint32_t h = saatOf(z.wo + z.wer, 77u + uint32_t(z.stufe)); static const char* rudel[] = {"Sie kommen nicht einzeln, und sie gehen nicht hungrig. Eines führt sie an. Lasst keines übrig.", "Zwei Ziegen, ein Hund, und gestern fehlte der Hirte. Ein Leittier hetzt sie. Holt sie alle.", "Man hört sie bis ins Dorf kauen. Wer sie zum Schweigen bringt, wird gut bezahlt."},
		*lager[] = {"Dort brennt nachts ein Feuer, das keine Wärme gibt. Drei Mal kommen sie daraus hervor. Beim dritten Mal kommt auch ihr Hauptmann.", "Wer es löschen will, muss nachts dort stehen und stehen bleiben. Drei Wellen, dann ist Ruhe.", "Bei Tag ist da nur Asche. Bei Nacht hat die Asche Augen."},
		*fracht[] = {"Nicht schütteln, nicht öffnen, nicht hineinhorchen. Unterwegs warten welche darauf. Wer fliegt, trifft niemanden und bekommt weniger.", "Es muss zu Fuss gehen, wenn es sich lohnen soll. Unterwegs lauern sie, und sie wissen, was darin ist.", "Der letzte Bote kam ohne Paket zurück. Der davor kam nicht zurück."};
	switch (z.art) { case Jagd::Gesucht: { const int i = gesuchtNo(z.wer); return i < 0 ? "" : gesuchte()[size_t(i)].tat; } case Jagd::Rudel: return rudel[h % 3]; case Jagd::Lager: return lager[h % 3]; case Jagd::Hueter: return "Er liegt wieder da, und er atmet. Weck ihn und bring es zu Ende, diesmal im Rang, der hier steht, oder in einem höheren."; default: return fracht[h % 3]; }
}
std::string kopfOrt(int d, const Zettel& z) { if (z.art == Jagd::Hueter) { const int i = wardenIndex(z.wer); return i < 0 ? "" : wardenDefs()[size_t(i)].place; } if (z.art == Jagd::Fracht) return std::string("Von ") + brettName(d) + " nach " + brettName(z.ziel); const Revier* r = revier(d, z.wo); return r ? r->name : ""; }

void Kopfgeld::aufschlagen(Game& g, int d) {
	if (!g.authority || d < 0 || d >= brettDoerfer() || int(g.f.get(fakt(d, "tag"))) == spieltag(g)) return; Facts& f = g.f; int lo, hi; brettSpanne(d, lo, hi); const int L = hoechste(g), tag = spieltag(g), reg = brettGebiet(d);
	Rng r{saatOf(brettDorf(d), 31u + uint32_t(tag) * 7919u)}; for (int i = 0; i < 4; ++i) r.next();
	// Ein Hueter, der schon einmal fiel und einen hoeheren Rang offen hat, der zu den Figuren passt. Zuerst aus der eigenen Gegend
	int best = 0; for (int runde = 0; runde < 2 && !best; ++runde) { std::vector<int> o; for (int i = 0; i < int(wardenDefs().size()); ++i) { const WardenDef& D = wardenDefs()[size_t(i)]; if (!wardenKit(i) || !wardenSpot(g, i).ok || !wardenBeaten(f, D.id) || wardenWhy(f, i) || (runde == 0) != (regionNo(D.region) == reg)) continue; const int offen = g.mod.hueter.openRank(f, i); int rang = 0; for (int k = 2; k <= offen; ++k) if (wardenLevel(i, k) <= L + 5 && wardenLevel(i, k) >= L - 14) rang = k; if (rang) o.push_back(i * 8 + rang); } if (!o.empty()) best = o[size_t(r.next() >> 4) % o.size()]; }
	std::vector<std::pair<float, int>> z; for (int e = 0; e < brettDoerfer(); ++e) if (verwandt(d, e) && regionOpen(f, brettGebiet(e))) z.push_back({len(mitte(d) - mitte(e)), e}); std::sort(z.begin(), z.end()); if (z.size() > 3) z.resize(3); const int ziel = z.empty() ? 0 : z[size_t(r.next() >> 4) % z.size()].second + 1; // eines der drei naechsten offenen Doerfer
	f.set(fakt(d, "stufe"), float(std::clamp(L, lo, hi))); f.set(fakt(d, "hueter"), float(best)); f.set(fakt(d, "ziel"), float(ziel)); f.set(fakt(d, "weg"), 0); f.set(fakt(d, "tag"), float(tag));
}
std::vector<Zettel> Kopfgeld::aushang(const Game& g, int d) const {
	std::vector<Zettel> o; const Facts& f = g.f; if (d < 0 || d >= brettDoerfer() || int(f.get(fakt(d, "tag"))) != spieltag(g) || reviere(d).empty()) return o; const int tag = spieltag(g), S = std::max(1, int(f.get(fakt(d, "stufe")))), weg = int(f.get(fakt(d, "weg"))), reg = brettGebiet(d); Rng r{saatOf(brettDorf(d), 977u + uint32_t(tag) * 104729u)}; for (int i = 0; i < 4; ++i) r.next();
	std::vector<Revier> R = reviere(d); for (size_t i = R.size(); i > 1; --i) std::swap(R[i - 1], R[size_t(r.next() >> 5) % i]); size_t ri = 0; std::vector<int> G; for (size_t i = 0; i < gesuchte().size(); ++i) if (gesuchte()[i].region == reg) G.push_back(int(i)); for (size_t i = G.size(); i > 1; --i) std::swap(G[i - 1], G[size_t(r.next() >> 5) % i]); size_t gi = 0;
	auto zettel = [&](Jagd a, int schwere) { Zettel z; z.art = a; z.nr = int(o.size()); z.schwere = schwere; z.stufe = std::clamp(S + (schwere == 0 ? -2 : schwere == 2 ? 4 : 0), 1, kMaxFoe); z.weg = weg >> z.nr & 1; if (a != Jagd::Hueter && a != Jagd::Fracht) z.wo = R[ri++ % R.size()].id; return z; };
	auto jagd = [&](int schwere) { Zettel z = zettel(Jagd::Gesucht, schwere); z.wer = gesuchte()[size_t(G[gi++ % G.size()])].id; z.n = 1; o.push_back(z); };
	auto rudel = [&](int schwere) { Zettel z = zettel(Jagd::Rudel, schwere); const MobKind k = hiesige(d, int(r.next() >> 7 & 1)); z.wer = mobDef(k).key; z.n = (mobDef(k).way == MobWay::Heavy ? 4 : 6) + schwere; o.push_back(z); };
	auto lager = [&](int schwere) { Zettel z = zettel(Jagd::Lager, schwere); z.wer = mobDef(hiesige(d, int(r.next() >> 7 & 1))).key; z.n = kWellen; o.push_back(z); };
	const int m = tag % 2; jagd(1); if (m) rudel(0); else lager(0); // immer dabei: ein Name, etwas Leichtes
	if (const int h = int(f.get(fakt(d, "hueter"))); h > 0 && h / 8 < int(wardenDefs().size())) { Zettel z = zettel(Jagd::Hueter, 1); z.wer = wardenDefs()[size_t(h / 8)].id; z.rang = h % 8; z.stufe = wardenLevel(h / 8, z.rang); z.n = 1; o.push_back(z); } else if (m) lager(1); else rudel(1);
	if (const int e = int(f.get(fakt(d, "ziel"))) - 1; e >= 0 && e < brettDoerfer() && e != d) { Zettel z = zettel(Jagd::Fracht, int(r.next() >> 6) % 3); z.ziel = e; z.wer = mobDef(hiesige(d, int(r.next() >> 7 & 1))).key; z.n = kUeberfaelle; o.push_back(z); } else if (m) lager(2); else rudel(2);
	if (rufStufe(f, d) >= 1) jagd(2); return o; // wer bekannt ist, bekommt den Zettel, der sonst unter dem Tisch liegt
}
const Auftrag* Kopfgeld::find(int id) const { for (const Auftrag& a : alle) if (a.id == id) return &a; return nullptr; }
Auftrag* Kopfgeld::find(int id) { for (Auftrag& a : alle) if (a.id == id) return &a; return nullptr; }
int Kopfgeld::folgt(const Game& g) const { const int k = int(g.f.get("kopf.folgt")); if (k < 0) return 0; if (find(k)) return k; return alle.empty() ? 0 : alle.front().id; }
const char* Kopfgeld::nimmWhy(const Game& g, int d, const Zettel& z) const {
	if (z.weg) return "Diesen Zettel hat heute schon jemand abgehängt."; if (int(alle.size()) >= kKopfPlatz) return "Drei Zettel trägst du schon. Bring zuerst einen davon zu Ende."; for (const Auftrag& a : alle) { if (z.art == a.z.art && z.wer == a.z.wer && (z.art == Jagd::Gesucht || z.art == Jagd::Hueter)) return "Hinter dem bist du schon her."; if (!z.wo.empty() && a.z.wo == z.wo && a.dorf == d && !a.fertig()) return "Dort bist du schon auf der Jagd."; }
	bool klinge = false; for (size_t i = 0; i < g.players.size(); ++i) klinge = klinge || (g.players[i].used && g.armed(int(i))); return klinge ? nullptr : "Ohne Waffe gibt dir hier niemand einen Zettel.";
}
int Kopfgeld::nimm(Game& g, int d, int nr, int pl) {
	if (!g.authority || d < 0 || d >= brettDoerfer()) return 0; aufschlagen(g, d); const std::vector<Zettel> Z = aushang(g, d); if (nr < 0 || nr >= int(Z.size()) || nimmWhy(g, d, Z[size_t(nr)])) return 0;
	Auftrag a; a.z = Z[size_t(nr)]; a.id = naechste = naechsteFrei(alle, naechste); naechste = naechste % 250 + 1; a.dorf = d; a.tag = spieltag(g); a.stand = a.z.art == Jagd::Gesucht ? 0 : 1; a.spur = {0, 0, -999}; const V3 at = brettOrt(g.world, d).p; a.paket = at; if (a.z.art == Jagd::Fracht) { a.traeger = pl; a.vorP = g.players[size_t(pl)].m.p; }
	g.f.set(fakt(d, "weg"), float(int(g.f.get(fakt(d, "weg"))) | 1 << nr)); g.f.set("kopf.folgt", float(a.id)); alle.push_back(a); g.emit(EvKind::Effect, -1, at + V3{0, 0, 1.6f}, "kopf.nimm", brettDorf(d), float(a.id)); g.emit(EvKind::Step, -1, at, kopfTitel(a.z), ziel(g, a).text); return a.id;
}
void Kopfgeld::weg(Game& g, int id) { // zurueck ans Brett, ohne Strafe
	for (size_t i = 0; i < alle.size(); ++i) if (alle[i].id == id) { const Auftrag a = alle[i]; hinaus(g, id); alle.erase(alle.begin() + ptrdiff_t(i)); if (a.tag == int(g.f.get(fakt(a.dorf, "tag")))) g.f.set(fakt(a.dorf, "weg"), float(int(g.f.get(fakt(a.dorf, "weg"))) & ~(1 << a.z.nr))); return; }
}

// ------------------------------------------------------------------ Ruf und Lohn
int rufSchwelle(int s) { static constexpr int P[kRufStufen + 1] = {0, 3, 10, 24}; return P[std::clamp(s, 0, kRufStufen)]; }
int rufStufe(const Facts& f, int d) { const int p = int(f.get(std::string("ruf.") + brettDorf(d))); int s = 0; while (s < kRufStufen && p >= rufSchwelle(s + 1)) ++s; return s; }
const char* rufName(int s) { static const char* n[kRufStufen + 1] = {"Fremd", "Bekannt", "Geschätzt", "Ehrengast"}; return n[std::clamp(s, 0, kRufStufen)]; }
float rufRabatt(const Facts& f, const std::string& dorf) { const int d = brettNo(dorf); return d < 0 ? 0.f : .04f * float(rufStufe(f, d)); }
static int lohnDorf(const Auftrag& a) { return a.z.art == Jagd::Fracht && a.z.ziel >= 0 ? a.z.ziel : a.dorf; }
const char* Kopfgeld::lohnWhy(const Game& g, int pl, const Auftrag& a) const {
	if (!a.fertig()) return "Das ist noch nicht erledigt."; if (dist(g.players[size_t(pl)].m.p, brettOrt(g.world, lohnDorf(a)).p) > kBrettWeit) return "Den Lohn gibt es nur am Brett."; return nullptr;
}
bool Kopfgeld::lohn(Game& g, int id, int pl) {
	const Auftrag* q = find(id); if (!g.authority || !q || lohnWhy(g, pl, *q)) return false; const Auftrag a = *q; const int d = lohnDorf(a); const V3 at = brettOrt(g.world, d).p; const float teil = a.z.art == Jagd::Fracht ? .5f + .25f * float(std::min(a.zahl, kUeberfaelle)) : 1.f; // jeder Ueberfall, den das Paket ueberstanden hat, zaehlt
	alle.erase(std::remove_if(alle.begin(), alle.end(), [&](const Auftrag& x) { return x.id == id; }), alle.end());
	for (int i = 0; i < int(g.players.size()); ++i) { const Player& P = g.players[size_t(i)]; const int L = g.mod.rpg.level(g, i); if (!P.used || L <= 0) continue; g.mod.rpg.gain(g, i, foeXp(a.z.stufe) * kopfWert(a.z.art, a.z.schwere) * .5f * teil * xpGap(float(a.z.stufe - L)), float(kopfFunken(a.z)) * teil, P.m.p); Spoils s = kopfBeute(a.z); s.pl = i; s.at = dist(P.m.p, at) < 40 ? at + V3{0, 0, .4f} + flat(P.m.p - at) * .5f : P.m.p; g.mod.tasche.spoils(g, s); } // wer mitgejagt hat, wird bezahlt, wo er auch steht
	g.f.add("kopf.zahl", 1); auto steige = [&](int e, int n) { const int alt = rufStufe(g.f, e); g.f.add(std::string("ruf.") + brettDorf(e), float(n)); const int neu = rufStufe(g.f, e); if (neu <= alt) return; const V3 b = brettOrt(g.world, e).p; g.emit(EvKind::Effect, -1, b + V3{0, 0, 1.6f}, "kopf.ruf", brettDorf(e), float(neu)); static const char* was[] = {"", "Die Läden lassen dir etwas nach, und am Brett hängt von nun an ein Zettel mehr.", "Die Läden legen die guten Stücke für dich zurück. Am Brett brennt jetzt eine Laterne.", "Dein Name steht über dem Brett. Man rückt zur Seite, wenn du kommst, und nicht aus Angst."}; g.emit(EvKind::Step, -1, b, std::string(rufName(neu)) + " in " + brettName(e), was[neu]); };
	g.emit(EvKind::Effect, -1, at + V3{0, 0, 1.6f}, "kopf.lohn", brettDorf(d), float(a.z.schwere)); steige(d, kopfRuf(a.z)); if (d != a.dorf) steige(a.dorf, 1); return true;
}

// ------------------------------------------------------------------ Ziel fuer Anzeige, Karte und Tagebuch
KopfZiel Kopfgeld::ziel(const Game& g, const Auftrag& a) const {
	KopfZiel z; z.id = a.id; if (a.fertig()) { z.fertig = true; z.p = brettOrt(g.world, lohnDorf(a)).p; z.text = std::string("Hol dir den Lohn am Brett in ") + brettName(lohnDorf(a)) + "."; return z; }
	const std::string wo = kopfOrt(a.dorf, a.z); switch (a.z.art) {
	case Jagd::Gesucht: { const V3 m = revierP(g, a.dorf, a.z.wo); const int i = gesuchtNo(a.z.wer); if (a.stand == 0) { z.p = a.spur.z > -900 ? a.spur : m; z.r = a.spur.z > -900 ? 6.f : 48.f; z.text = "Such die Fährte. Letzter Ort: " + wo + "."; } else { z.p = m; z.r = 10; z.text = a.schirm ? "Schlag zuerst die Diener. Solange sie leben, schützen sie ihn." : a.kampf ? std::string("Bring ") + (i < 0 ? "ihn" : gesuchte()[size_t(i)].name) + " zur Strecke." : "Folge der Fährte zum Unterschlupf."; } break; }
	case Jagd::Rudel: z.p = revierP(g, a.dorf, a.z.wo); z.r = 14; z.text = std::to_string(a.zahl) + " von " + std::to_string(a.z.n) + " erlegt. " + wo + "."; break;
	case Jagd::Lager: z.p = revierP(g, a.dorf, a.z.wo); z.r = 12; z.text = a.zahl > 0 || a.kampf ? "Welle " + std::to_string(std::min(a.zahl + 1, kWellen)) + " von " + std::to_string(kWellen) + ". Halte stand." : g.mobHour() ? "Tritt an das kalte Feuer. " + wo + "." : "Warte die Nacht ab. " + wo + "."; break;
	case Jagd::Hueter: { const int i = wardenIndex(a.z.wer); const WardenSpot s = i < 0 ? WardenSpot{} : wardenSpot(g, i); z.p = s.p; z.r = s.r; z.text = "Weck ihn und besiege ihn in diesem Rang. " + wo + "."; break; }
	default: if (a.traeger < 0) { z.p = a.paket; z.r = 3; z.text = "Das Paket liegt noch da. Heb es auf."; } else { z.p = brettOrt(g.world, a.z.ziel).p; z.text = std::string("Bring das Paket zum Brett in ") + brettName(a.z.ziel) + (a.kampf ? ". Überfall!" : ". Zu Fuss zahlt es sich mehr aus."); } break; }
	return z;
}

// ------------------------------------------------------------------ Kampf
bool Kopfgeld::ruhig(V3 p) const { for (const Auftrag& a : alle) if (a.kampf && dist(p, a.vorP) < 60) return true; return false; }
void Kopfgeld::platz(Game& g, int n) { // gewoehnliche Wesen weichen, die fernsten zuerst
	while (int(g.mobs.size()) + n > 14) { int best = -1; float bd = -1; for (size_t i = 0; i < g.mobs.size(); ++i) if (!g.mobs[i].job) { float d = 1e9f; for (const Player& P : g.players) if (P.used) d = std::min(d, dist(P.m.p, g.mobs[i].p)); if (g.mobs[i].st == MobSt::Fade) d = 1e8f; if (d > bd) { bd = d; best = int(i); } } if (best < 0) return; g.mobs.erase(g.mobs.begin() + best); }
}
void Kopfgeld::hinaus(Game& g, int job) { for (Mob& b : g.mobs) if (b.job == job && b.st != MobSt::Fade) { b.st = MobSt::Fade; b.t = 0; b.zug = 0; zonen.erase(std::remove_if(zonen.begin(), zonen.end(), [&](const WardenZone& z) { return z.by == b.id; }), zonen.end()); } }
Mob* Kopfgeld::ruf(Game& g, const Auftrag& a, MobKind k, uint8_t mark, V3 c, float r0, float r1) {
	V3 q; bool da = false; for (int i = 0; i < 4 && !da; ++i) da = g.mobSpot(c, r0 + float(i), r1 + 2.5f * float(i), q); if (!da) { const float w = rng.range(0, kTau); q = c + yawDir(w) * (r0 * .5f); const float gz = bodenBei(g.world, q + V3{0, 0, 2.5f}); q.z = gz > c.z - 6 ? gz : c.z; } // so oder so kommt er: ein Auftrag muss sich beenden lassen
	platz(g, 1); Mob* b = g.spawnMob(k, q); if (!b) return nullptr; b->job = uint8_t(a.id); b->mark = mark; b->lvl = uint8_t(std::clamp(a.z.stufe, 1, kMaxFoe)); b->hp = b->full(); b->home = {c.x, c.y, q.z}; b->zorn = rng.range(2.f, 3.4f); b->cool = rng.range(.8f, 2.2f); if (b->flies()) b->p.z += b->r(); return b;
}
bool Kopfgeld::geschuetzt(const Game& g, const Mob& b) const {
	if (!b.mark || b.mark == kAnfuehrer || !b.job || size_t(b.mark) > gesuchte().size() || !gesuchte()[size_t(b.mark) - 1].schutz) return false; for (const Mob& o : g.mobs) if (o.job == b.job && !o.mark && o.st != MobSt::Fade) return true; return false;
}
int Kopfgeld::zugWahl(const Game& g, const Mob& b, float l) {
	(void)g; const WKit& k = kopfKit(); const int kann = b.mark == kAnfuehrer ? (b.flies() ? kZRegen : kZStampf | kZSprung) : size_t(b.mark) <= gesuchte().size() ? gesuchte()[size_t(b.mark) - 1].zuege : 0; float sum = 0; int best = 0;
	for (size_t i = 0; i < k.moves.size(); ++i) if (kann >> i & 1) { const WMove& m = k.moves[i]; if (l < m.near || l > m.far) continue; sum += m.weight; if (rng.f() * sum < m.weight) best = int(i) + 1; } return best;
}
void Kopfgeld::lege(Game& g, const Mob& b, int mv, int hit, int k, float t) {
	const WMove& m = kopfKit().moves[size_t(mv)]; const WHit& h = m.hits[size_t(hit)]; std::vector<int> wen; if (h.flags & kWEach) { for (size_t i = 0; i < g.players.size(); ++i) if (wach(g.players[i]) && distXY(g.players[i].m.p, b.p) < 34) wen.push_back(int(i)); } else wen.push_back(b.target);
	for (int w : wen) { if (zonen.size() >= 36) return; WardenZone z; z.id = ++zid; z.mv = uint8_t(mv); z.hit = uint8_t(hit); z.k = uint8_t(k); z.by = b.id; z.t = std::min(-.05f, t - h.at - h.step * float(k)); const V3 q = w >= 0 && w < int(g.players.size()) ? g.players[size_t(w)].m.p : b.aim; const bool viele = h.flags & kWEach; z.p = h.flags & kWAim ? (viele ? q : b.aim) : b.p; if (viele && w >= 0) z.p += clampLen(flat(g.players[size_t(w)].m.v) * .35f, 2.f); if (viele && k % 2) z.p += yawDir(rng.range(0, kTau)) * rng.range(.4f, 1.6f);
		z.yaw = wrapPi(b.yaw + h.turn + h.spread.x * (float(k) - .5f * float(h.n - 1))); if (const float gz = bodenBei(g.world, z.p + V3{0, 0, 2.5f}); gz > b.p.z - 12) z.p.z = gz; zonen.push_back(z); still = 0; g.emit(EvKind::Effect, -1, z.p, "kopf.zeichen", std::string(m.key) + "." + std::to_string(hit), float(b.mark), yawDir(z.yaw)); }
}
void Kopfgeld::zug(Game& g, Mob& b, float dt) { // laufender eigener Zug: Ausholen, Schlag, Ausklang. b.t laeuft je Zustand
	const WMove& m = kopfKit().moves[size_t(b.zug) - 1]; const float t = b.st == MobSt::Windup ? b.t : b.st == MobSt::Strike ? m.windup + b.t : m.windup + m.active + b.t; const float fest = m.hits.front().at - m.hits.front().warn; // ab hier liegt das Ziel fest
	if (b.target >= 0 && b.target < int(g.players.size()) && t < std::max(.05f, fest)) { b.aim = g.players[size_t(b.target)].m.p; const V3 d = flat(b.aim - b.p); if (len(d) > .1f) b.yaw = wrapPi(b.yaw + clampf(wrapPi(yawOf(d) - b.yaw), -7 * dt, 7 * dt)); }
	const float ab = m.windup - .58f; if (m.leap > 0 && t >= ab && t < m.windup) { // Sprung im Bogen, landet mit dem Schlag
		const float rest = std::max(m.windup - t, dt); const V3 d = flat(b.aim - b.p) * (1 / rest); b.v.x = clampf(d.x, -34, 34); b.v.y = clampf(d.y, -34, 34); if (b.flies()) b.v.z = clampf((b.aim.z + 1.1f - b.p.z) / rest, -20, 20); else if (t - dt < ab) { b.v.z = 15 * .58f * .5f; b.ground = false; } }
	else { const float halt = std::exp(-6 * dt); b.v.x *= halt; b.v.y *= halt; if (b.flies()) b.v.z = damp(b.v.z, clampf((bodenBei(g.world, b.p) + (b.st == MobSt::Recover ? .9f : 2.1f) + b.r() - b.p.z) * 3, -4.f, 4.f), 5, dt); }
	int n = 0; for (size_t i = 0; i < m.hits.size(); ++i) for (int k = 0; k < m.hits[i].n; ++k, ++n) { const WHit& h = m.hits[i]; if (n < b.made || n > b.made || t < h.at + h.step * float(k) - h.warn) continue; ++b.made; lege(g, b, int(b.zug) - 1, int(i), k, t); }
	auto zu = [&](MobSt s) { b.st = s; b.t = 0; b.bit = false; }; if (b.st == MobSt::Windup) { if (t >= m.windup) zu(MobSt::Strike); } else if (b.st == MobSt::Strike) { if (t >= m.windup + m.active) zu(MobSt::Recover); } else if (b.t >= m.recover) { b.zug = 0; b.cool = rng.range(.5f, 1.1f); b.zorn = rng.range(3.2f, 5.4f); zu(MobSt::Chase); }
}
void Kopfgeld::getroffen(Game& g, Mob& b, float k) {
	if (geschuetzt(g, b)) { g.emit(EvKind::Effect, -1, b.mid(), "kopf.schutz", "", float(b.mark), yawDir(b.yaw)); if (Auftrag* a = find(b.job); a && a->warte <= 0) { a->warte = 9; g.emit(EvKind::Toast, -1, b.p, "Die Klinge gleitet ab. Seine Diener halten das Dunkel um ihn fest."); } return; }
	const float F = b.full(), s = F * .4f; if (b.hp <= s && b.hp + k > s) { b.zorn = 0; b.cool = 0; g.emit(EvKind::Effect, -1, b.mid(), "kopf.zorn", "", float(b.mark), yawDir(b.yaw)); } b.fest += k; if (b.fest < F * .24f || b.st == MobSt::Stagger) return; b.fest = 0; b.st = MobSt::Stagger; b.t = 0; b.zug = 0; b.zorn = std::max(b.zorn, 1.2f); g.emit(EvKind::Effect, -1, b.mid(), "kopf.wankt", "", float(b.mark), yawDir(b.yaw));
	zonen.erase(std::remove_if(zonen.begin(), zonen.end(), [&](const WardenZone& z) { return z.by == b.id && z.t < 0; }), zonen.end());
}
void Kopfgeld::gefallen(Game& g, Mob& b, int) {
	Auftrag* a = find(b.job); if (!a || a->fertig()) return; int diener = 0; Mob* haupt = nullptr; for (Mob& o : g.mobs) if (o.job == b.job && o.id != b.id && o.st != MobSt::Fade) { if (o.mark) haupt = &o; else ++diener; } if (b.mark) { g.emit(EvKind::Effect, -1, b.mid(), "kopf.faellt", b.mark == kAnfuehrer ? "" : gesuchte()[size_t(b.mark) - 1].id, float(b.mark), yawDir(b.yaw)); zonen.erase(std::remove_if(zonen.begin(), zonen.end(), [&](const WardenZone& z) { return z.by == b.id; }), zonen.end()); }
	const V3 at = b.p; switch (a->z.art) {
	case Jagd::Gesucht: if (b.mark) fertig(g, *a, at); else if (!diener && haupt && gesuchte()[size_t(haupt->mark) - 1].schutz) { haupt->st = MobSt::Stagger; haupt->t = -1.4f; haupt->zug = 0; haupt->zorn = 1.5f; a->schirm = false; zonen.clear(); g.emit(EvKind::Effect, -1, haupt->mid(), "kopf.schutzbricht", "", float(haupt->mark), yawDir(haupt->yaw)); } break;
	case Jagd::Rudel: ++a->zahl; if (a->zahl >= a->z.n) fertig(g, *a, at); else if (!diener && !haupt) a->ruhe = 1.6f; break;
	case Jagd::Lager: if (!diener && !haupt) { ++a->zahl; a->ruhe = 3.5f; g.emit(EvKind::Effect, -1, revierP(g, a->dorf, a->z.wo), "kopf.welle", std::to_string(a->zahl)); if (a->zahl >= kWellen) fertig(g, *a, at); } break;
	case Jagd::Fracht: if (!diener && !haupt) { a->ruhe = 14; g.emit(EvKind::Toast, -1, at, a->zahl >= kUeberfaelle ? "Das war der letzte Hinterhalt. Das Paket hat keinen Kratzer." : "Überstanden. Das Paket ist jetzt mehr wert."); } break;
	default: break; }
}
void Kopfgeld::hueterFiel(Game& g, int who, int rang, V3 at) { for (Auftrag& a : alle) if (a.z.art == Jagd::Hueter && !a.fertig() && a.z.wer == wardenDefs()[size_t(who)].id && rang >= a.z.rang) fertig(g, a, at); }
void Kopfgeld::fertig(Game& g, Auftrag& a, V3 at) { a.stand = 9; a.kampf = a.schirm = false; hinaus(g, a.id); g.emit(EvKind::Effect, -1, at, "kopf.fertig", "", float(a.id)); g.emit(EvKind::Step, -1, at, "Erledigt: " + kopfTitel(a.z), ziel(g, a).text); }

void Kopfgeld::flaechen(Game& g, float dt) { // dieselben Regeln wie bei den Huetern: erst das Zeichen, dann der Schlag
	const WKit& K = kopfKit(); still += dt; for (WardenZone& z : zonen) z.t += dt; if (!g.authority) { zonen.erase(std::remove_if(zonen.begin(), zonen.end(), [&](const WardenZone& z) { return z.t > zoneDur(K.moves[z.mv].hits[z.hit]) + .1f; }), zonen.end()); return; }
	for (size_t i = 0; i < zonen.size();) { WardenZone& z = zonen[i]; const WMove& m = K.moves[z.mv]; const WHit& h = m.hits[z.hit]; Mob* b = nullptr; for (Mob& o : g.mobs) if (o.id == z.by && o.st != MobSt::Fade) b = &o; bool aus = !b || z.t > zoneDur(h);
		if (!aus && z.t >= 0 && !z.shown) { z.shown = true; g.emit(EvKind::Effect, -1, z.p, "kopf.trifft", std::string(m.key) + "." + std::to_string(z.hit), float(b->mark), yawDir(z.yaw)); }
		if (!aus && z.t >= 0) for (size_t p = 0; p < g.players.size(); ++p) { Player& P = g.players[p]; if (!wach(P) || (z.mask >> p & 1) || distXY(P.m.p, z.p) > 30) continue; V3 fuss = P.m.p; if (const float gz = bodenBei(g.world, P.m.p + V3{0, 0, .5f}); gz > z.p.z - 12) fuss.z = z.p.z + (P.m.p.z - gz); if (!zoneHits(K, z, fuss, .15f)) continue;
			Bite q; q.n = h.bite * b->harm(); q.push = h.push; q.level = g.foeLevel(*b); q.kind = FoeKind::Mob; q.block = !(h.flags & kWNoBlock); q.parry = q.block && !(h.flags & kWNoParry); const bool leib = !(h.flags & kWAim); q.at = leib ? b->p : z.p; q.dir = norm(flat(P.m.p - q.at), yawDir(z.yaw)); const Took t = g.bite(int(p), q); if (t == Took::None) continue; z.mask |= 1u << p; if (t == Took::Parried) { getroffen(g, *b, b->full() * .16f); break; } }
		if (aus) zonen.erase(zonen.begin() + ptrdiff_t(i)); else ++i; }
}

// ------------------------------------------------------------------ Lauf eines Auftrags, nur beim Gastgeber
void Kopfgeld::trage(Game& g, Auftrag& a, float) {
	const V3 ort = brettOrt(g.world, a.z.ziel).p, von = brettOrt(g.world, a.dorf).p; auto fallen = [&](V3 wo, const char* text) { a.traeger = -1; a.paket = wo; if (const float gz = bodenBei(g.world, wo + V3{0, 0, 1}); gz > wo.z - 60 && gz > -9000) a.paket.z = gz; g.emit(EvKind::Effect, -1, a.paket, "kopf.paket", "", 0); if (text) g.emit(EvKind::Toast, -1, a.paket, text); };
	if (a.traeger < 0 || a.traeger >= int(g.players.size())) return; const Player& P = g.players[size_t(a.traeger)];
	if (!P.used) { fallen(a.vorP, "Das Paket ist liegen geblieben."); return; } if (!wach(P)) { fallen(a.vorP, "Das Paket ist dir aus der Hand gefallen. Es liegt noch dort."); return; } if (dist(P.m.p, a.vorP) > 30) { fallen(a.vorP, "So reist kein Paket. Es liegt dort, wo du verschwunden bist."); return; } // Rastlicht, Wegstein, Portal
	a.vorP = P.m.p; a.weit = std::max(a.weit, sat(1 - distXY(P.m.p, ort) / std::max(1.f, distXY(von, ort)))); if (dist(P.m.p, ort) < kBrettWeit) { a.traeger = -1; a.paket = ort; a.stand = 9; a.kampf = false; hinaus(g, a.id); g.emit(EvKind::Effect, -1, ort + V3{0, 0, 1.2f}, "kopf.fertig", "", float(a.id)); g.emit(EvKind::Step, -1, ort, "Zugestellt", "Jemand nimmt dir das Paket ab und fragt nicht, woher die Kratzer kommen. Dein Lohn liegt am Brett."); return; }
	if (a.zahl >= kUeberfaelle || a.kampf || a.ruhe > 0 || a.weit < kUeberfallAb[a.zahl] || P.m.mode != Move::Ground || g.refuge(P.m.p) > .05f || nightBarred(P.m.p) || g.world.shelter(P.m.p + V3{0, 0, .4f}) > .3f) return;
	const MobKind k = artOf(a.z.wer) == MobKind::Count ? MobKind::Soot : artOf(a.z.wer); int n = 0; const int soll = (mobDef(k).way == MobWay::Heavy ? 2 : 3) + (a.z.schwere > 0); platz(g, soll + 1); for (int i = 0; i < soll; ++i) n += ruf(g, a, k, 0, P.m.p, 9, 15) != nullptr; if (a.zahl || a.z.schwere == 2) n += ruf(g, a, k, kAnfuehrer, P.m.p, 10, 16) != nullptr; if (n) { ++a.zahl; a.kampf = true; a.leer = 0; g.emit(EvKind::Effect, -1, P.m.p, "kopf.ueberfall", "", float(n)); g.emit(EvKind::Toast, -1, P.m.p, "Hinterhalt! Sie wollen das Paket."); }
}
void Kopfgeld::fuehre(Game& g, Auftrag& a, float dt) {
	a.ruhe = std::max(0.f, a.ruhe - dt); a.warte = std::max(0.f, a.warte - dt); if (a.fertig()) return; int leben = 0; V3 wo{}; for (const Mob& b : g.mobs) if (b.job == a.id && b.st != MobSt::Fade) { ++leben; wo = b.home; } a.kampf = leben > 0; a.schirm = false; if (a.z.art == Jagd::Gesucht) for (const Mob& b : g.mobs) if (b.job == a.id && b.mark && b.st != MobSt::Fade) a.schirm = geschuetzt(g, b);
	if (leben) { bool nah = false; for (const Player& P : g.players) nah = nah || (wach(P) && dist(P.m.p, wo) < kFlucht); a.leer = nah ? 0 : a.leer + dt; if (a.z.art != Jagd::Fracht) a.vorP = wo; if (a.leer > 8) { hinaus(g, a.id); a.kampf = a.schirm = false; a.leer = 0; } } // alle fort oder gefallen: es legt sich wieder und wartet, erholt
	if (a.z.art == Jagd::Fracht) { trage(g, a, dt); return; } if (a.z.art == Jagd::Hueter) return;
	const V3 m = revierP(g, a.dorf, a.z.wo); if (m.z < -900) return; float d = 1e9f; const Player* wer = nullptr; for (const Player& P : g.players) if (wach(P)) if (const float l = dist(P.m.p, m); l < d) { d = l; wer = &P; } if (!wer || !g.fernDa(m)) return; const V3 mw = m;
	if (a.z.art == Jagd::Gesucht && a.stand == 0 && a.spur.z < -900 && d < 130) { // die Faehrte liegt auf der Seite, von der man kommt
		const float w0 = yawOf(flat(wer->m.p - m)); const auto flach = [&](V3 q, float mehr) { for (int k = 0; k < 8; ++k) { const V3 e = q + yawDir(kTau * float(k) / 8) * 2.5f; if (std::fabs(folkGround(g.world, realmAt(m), e.x, e.y) - q.z) > 1.1f * mehr) return false; } return std::fabs(q.z - m.z) < 8 * mehr; }; for (int i = 0; i < 48 && a.spur.z < -900; ++i) { V3 q; const float mehr = i < 24 ? 1.f : 1.6f; const V3 c = m + yawDir(w0 + (i % 2 ? .22f : -.22f) * float(i % 24)) * (kSpurNah - .6f * float(i % 24)); V3 b = c; b.z = folkGround(g.world, realmAt(m), c.x, c.y); if (g.mobSpot(b, 0, 2.5f, q) && flach(q, mehr)) a.spur = q; } /* nicht an einer Wand */ if (a.spur.z < -900) a.spur = m; }
	if (leben || a.ruhe > 0 || d > kRufWeit) { if (a.z.art == Jagd::Lager && !leben && a.zahl > 0 && !g.mobHour()) { a.zahl = 0; g.emit(EvKind::Toast, -1, m, "Es wird hell. In der nächsten Nacht brennt das kalte Feuer wieder."); } return; } if (a.z.art == Jagd::Gesucht && a.stand < 1) return;
	const MobKind k = artOf(a.z.wer); switch (a.z.art) {
	case Jagd::Gesucht: { const int i = gesuchtNo(a.z.wer); if (i < 0) return; const GesuchtDef& G = gesuchte()[size_t(i)]; int mit = 0; for (const Player& P : g.players) mit += wach(P) && dist(P.m.p, m) < 60; const int n = G.n + std::max(0, mit - 1); platz(g, n + 1); if (Mob* b = ruf(g, a, G.kind, uint8_t(i + 1), mw, 0, 3)) { b->yaw = b->nyaw = yawOf(flat(wer->m.p - b->p)); b->cool = 2; const V3 bei = b->p; for (int j = 0; j < n; ++j) ruf(g, a, G.diener, 0, bei, 3 + b->size(), 8); a.kampf = true; a.schirm = G.schutz; g.emit(EvKind::Effect, -1, bei, "kopf.auftritt", G.id, float(i + 1)); g.emit(EvKind::Step, -1, bei, G.name, G.schutz ? "Seine Diener halten das Dunkel um ihn fest. Nimm sie ihm zuerst." : "Stufe " + std::to_string(a.z.stufe) + ". Er hat dich erwartet."); } break; }
	case Jagd::Rudel: { if (k == MobKind::Count) return; const int rest = a.z.n - a.zahl, n = std::min(4, rest); const bool fuehrt = rest <= 4; platz(g, n); int da = 0; for (int i = 0; i < n; ++i) da += ruf(g, a, k, fuehrt && i == 0 ? kAnfuehrer : uint8_t(0), mw, 1, 8) != nullptr; if (da) { a.kampf = true; g.emit(EvKind::Effect, -1, m, "kopf.auftritt", "", fuehrt ? float(kAnfuehrer) : 0.f); if (fuehrt) g.emit(EvKind::Toast, -1, m, "Das Leittier kommt heraus."); } break; }
	case Jagd::Lager: { if (!g.mobHour() || k == MobKind::Count || d > 17) return; const bool heavy = mobDef(k).way == MobWay::Heavy; const MobKind zwei = hiesige(a.dorf, artOf(a.z.wer) == hiesige(a.dorf, 0) ? 1 : 0); const int n = (a.zahl == 0 ? 3 : 4) - heavy; platz(g, n + 1); int da = 0; for (int i = 0; i < n; ++i) da += ruf(g, a, a.zahl > 0 && i % 2 ? zwei : k, 0, mw, 2, 9) != nullptr; if (a.zahl == kWellen - 1) da += ruf(g, a, k, kAnfuehrer, mw, 0, 4) != nullptr; if (da) { a.kampf = true; g.emit(EvKind::Effect, -1, m, "kopf.auftritt", "", a.zahl == kWellen - 1 ? float(kAnfuehrer) : 0.f); g.emit(EvKind::Toast, -1, m, a.zahl == 0 ? "Das kalte Feuer flackert. Die erste Welle." : a.zahl == 1 ? "Die zweite Welle." : "Die letzte Welle, und mit ihr der Hauptmann."); } break; }
	default: break; }
}
void Kopfgeld::init(Game&) { *this = Kopfgeld{}; }
void Kopfgeld::tick(Game& g, float dt) {
	flaechen(g, dt); if (!g.authority) { for (Auftrag& a : alle) { a.kampf = a.schirm = false; for (const Mob& b : g.mobs) if (b.job == a.id && b.st != MobSt::Fade) { a.kampf = true; a.vorP = b.home; if (b.mark) a.schirm = geschuetzt(g, b); } } return; }
	if (villagesPlaced()) for (int d = 0; d < brettDoerfer(); ++d) if (int(g.f.get(fakt(d, "tag"))) != spieltag(g)) for (const Player& P : g.players) if (P.used && len(P.m.p.xy() - mitte(d)) < 40 && dist(P.m.p, brettOrt(g.world, d).p) < 14) { aufschlagen(g, d); break; } // der erste Blick des Tages gilt fuer alle
	for (Mob& b : g.mobs) if (b.job && b.st != MobSt::Fade && !find(b.job)) { b.st = MobSt::Fade; b.t = 0; b.zug = 0; } for (size_t i = 0; i < alle.size(); ++i) fuehre(g, alle[i], dt);
}

// ------------------------------------------------------------------ Haken
void Kopfgeld::interacts(const Game& g, int pl, const ModAdd& add) const {
	if (!villagesPlaced()) return; const V3 p = g.players[size_t(pl)].m.p; for (int d = 0; d < brettDoerfer(); ++d) if (len(p.xy() - mitte(d)) < 40) if (const Xf B = brettOrt(g.world, d); dist(B.p, p) < 8) { const V3 b = B.p, o = B.toLocal(p); if (o.x < .3f || std::fabs(o.y) > 1.4f + o.x) continue; /* von hinten sieht man nur Bretter, etwas seitlich darf sein */ bool geld = false; for (const Auftrag& a : alle) geld = geld || (a.fertig() && lohnDorf(a) == d); add(std::string("kopf.brett.") + brettDorf(d), geld ? "Lohn am Brett holen" : "Das Dorfbrett lesen", b + V3{0, 0, 1.3f}, 2.8f, false, geld ? .7f : .1f, nullptr); }
	for (const Auftrag& a : alle) { if (a.z.art == Jagd::Gesucht && a.stand == 0 && a.spur.z > -900 && dist(a.spur, p) < 7) add("kopf.spur." + std::to_string(a.id), "Die Fährte lesen", a.spur + V3{0, 0, .4f}, 2.6f, false, .9f, nullptr); if (a.z.art == Jagd::Fracht && !a.fertig() && a.traeger < 0 && dist(a.paket, p) < 7) add("kopf.paket." + std::to_string(a.id), "Das Paket aufheben", a.paket + V3{0, 0, .4f}, 2.6f, false, .9f, a.kampf ? "Erst die Angreifer." : nullptr); }
}
bool Kopfgeld::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id.rfind("kopf.", 0) != 0) return false; ok = false; const size_t e = id.find('.', 5); if (e == std::string::npos) return true; const std::string was = id.substr(5, e - 5), rest = id.substr(e + 1);
	if (was == "brett") { const int d = brettNo(rest); if (d < 0) return true; aufschlagen(g, d); g.emit(EvKind::Pattern, pl, at, "brett." + rest); ok = true; return true; }
	Auftrag* a = find(std::atoi(rest.c_str())); if (!a) return true; const V3 p = g.players[size_t(pl)].m.p;
	if (was == "spur" && a->z.art == Jagd::Gesucht && a->stand == 0 && a->spur.z > -900 && dist(p, a->spur) < 4) { ok = true; a->stand = 1; const int i = gesuchtNo(a->z.wer); const V3 m = revierP(g, a->dorf, a->z.wo); g.emit(EvKind::Effect, -1, a->spur, "kopf.spur", std::to_string(a->id), dist(a->spur, m), norm(flat(m - a->spur), {1, 0, 0})); g.emit(EvKind::Dialog, pl, a->spur, "", std::string("Tiefe Abdrücke, und in jedem steht noch Dunkel. Sie sind frisch. ") + (i < 0 ? "" : gesuchte()[size_t(i)].rat)); }
	if (was == "paket" && a->z.art == Jagd::Fracht && !a->fertig() && a->traeger < 0 && !a->kampf && dist(p, a->paket) < 4) { ok = true; a->traeger = pl; a->vorP = p; g.emit(EvKind::Effect, -1, p + V3{0, 0, 1}, "kopf.paket", "", 1); }
	return true;
}
bool Kopfgeld::order(Game& g, int pl, const std::string& w, int n, V3, float) {
	if (w.rfind("nimm.", 0) == 0) { const int d = brettNo(w.substr(5)); return d >= 0 && dist(g.players[size_t(pl)].m.p, brettOrt(g.world, d).p) < kBrettWeit && nimm(g, d, n, pl) > 0; } if (w == "lohn") return lohn(g, n, pl); if (w == "folgen") { if (n && !find(n)) return false; g.f.set("kopf.folgt", n ? float(n) : -1.f); return true; }
	Auftrag* a = find(n); if (!a) return false; if (w == "weg") { if (a->fertig()) return false; weg(g, n); return true; }
	if (w == "paket") { if (a->z.art != Jagd::Fracht || a->fertig() || a->traeger >= 0 || dist(g.players[size_t(pl)].m.p, brettOrt(g.world, a->dorf).p) > kBrettWeit) return false; a->traeger = pl; a->vorP = g.players[size_t(pl)].m.p; a->weit = 0; a->zahl = 0; return true; } // verloren, wo keiner hinkommt: am Brett gibt es ein neues, der Weg beginnt von vorn
	return false;
}

// ------------------------------------------------------------------ Spielstand
void Kopfgeld::save(ModLines& l, bool) const {
	for (const Auftrag& a : alle) { std::string z; LineOut o{z}; o.s("auftrag").n(a.id); z += ' '; o.s(brettDorf(a.dorf)).n(a.tag).n(a.stand).n(a.zahl).n(int(a.z.art)).n(a.z.nr).n(a.z.schwere).n(a.z.stufe).n(a.z.n).n(a.z.rang); z += ' '; o.s(a.z.ziel < 0 ? "_" : brettDorf(a.z.ziel)); z += ' '; o.s(lineEsc(a.z.wer)); z += ' '; o.s(lineEsc(a.z.wo)).n(a.weit).v(a.spur).v(a.traeger >= 0 ? a.vorP : a.paket).n(a.traeger); l.push_back(std::move(z)); }
}
bool Kopfgeld::read(const ModLines& l, int) {
	for (const std::string& z : l) { LineIn r{z}; const std::string w = r.word(); if (w != "auftrag") { if (w.empty()) return false; continue; } Auftrag a; a.id = r.whole(1, 250); a.dorf = brettNo(r.word()); a.tag = r.whole(0, 10000000); a.stand = r.whole(0, 9); a.zahl = r.whole(0, 99); a.z.art = Jagd(r.whole(0, int(Jagd::Count) - 1)); a.z.nr = r.whole(0, 15); a.z.schwere = r.whole(0, 2); a.z.stufe = r.whole(1, kMaxFoe); a.z.n = r.whole(0, 99); a.z.rang = r.whole(1, kWardenRanks); const std::string e = r.word(); a.z.ziel = e == "_" ? -1 : brettNo(e); a.z.wer = r.word(); a.z.wo = r.word(); if (a.z.wo == "_") a.z.wo.clear(); if (a.z.wer == "_") a.z.wer.clear(); a.weit = r.f(); a.spur = r.v(); a.paket = r.v(); a.traeger = r.whole(-1, 15); if (!r.ok || r.more() || find(a.id) || int(alle.size()) >= kKopfPlatz) return false; a.vorP = a.paket;
		// Ein Auftrag, den es in dieser Fassung nicht mehr gibt (Dorf, Gesuchter, Ort umbenannt), faellt weg, der Rest des Spielstands gilt
		if (a.dorf < 0 || (a.z.art == Jagd::Gesucht && gesuchtNo(a.z.wer) < 0) || (a.z.art == Jagd::Hueter && wardenIndex(a.z.wer) < 0) || ((a.z.art == Jagd::Rudel || a.z.art == Jagd::Lager) && artOf(a.z.wer) == MobKind::Count) || (a.z.art == Jagd::Fracht && a.z.ziel < 0) || (!a.z.wo.empty() && villagesPlaced() && !revier(a.dorf, a.z.wo))) continue; alle.push_back(std::move(a)); }
	for (const Auftrag& a : alle) naechste = std::max(naechste, a.id % 250 + 1); return true;
}
void Kopfgeld::loaded(Game&, bool withPlayers) { if (!withPlayers) return; zonen.clear(); for (Auftrag& a : alle) if (a.traeger > 0) a.traeger = 0; } // von der Platte: das Paket traegt, wer das Spiel oeffnet
uint64_t Kopfgeld::sig() const { uint64_t h = 14695981039346656037ull; auto m = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; }; for (const Auftrag& a : alle) { m(uint64_t(a.id)); m(uint64_t(a.stand)); m(uint64_t(a.zahl)); m(uint64_t(a.traeger + 1)); m(uint64_t(a.z.stufe)); m(uint64_t(int64_t(a.spur.x * 4))); if (a.traeger < 0) m(uint64_t(int64_t(a.paket.x * 4))); } return h; }
void Kopfgeld::take(Kopfgeld& neu) { for (Auftrag& a : neu.alle) if (const Auftrag* o = find(a.id)) { a.kampf = o->kampf; a.schirm = o->schirm; a.vorP = o->vorP; } alle = std::move(neu.alle); naechste = neu.naechste; } // die Flaechen kommen ueber die schnellen Meldungen

// ------------------------------------------------------------------ Netz: nur die Flaechen der laufenden Zuege
bool Kopfgeld::put(const Game& g, int pl, int part, std::string& out) const {
	if (part > 0 || still > 6) return false; const V3 at = g.players[size_t(pl)].m.p; wire::Out o; std::vector<const WardenZone*> n; for (const WardenZone& z : zonen) if (n.size() < 36 && dist(z.p, at) < 90) n.push_back(&z); o.u8(int(n.size())); for (const WardenZone* z : n) o.u8(z->id).u8(z->mv).u8(z->hit).u8(z->k).u8(z->by).qv(z->p, wire::kSpan).q8(z->yaw, kPi).q(z->t, 32); out = std::move(o.b); return true;
}
bool Kopfgeld::get(Game&, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; const int n = r.u8(); if (!r.ok || n > 36) return false; std::vector<WardenZone> neu; for (int i = 0; i < n; ++i) { WardenZone z; z.id = uint8_t(r.u8()); z.mv = uint8_t(r.u8()); z.hit = uint8_t(r.u8()); z.k = uint8_t(r.u8()); z.by = uint8_t(r.u8()); z.p = r.qv(wire::kSpan); z.yaw = r.q8(kPi); z.t = r.q(32); if (!r.ok || z.mv >= kopfKit().moves.size() || z.hit >= kopfKit().moves[z.mv].hits.size() || !wire::inWorld(z.p)) return false; neu.push_back(z); } if (!r.end()) return false; zonen = std::move(neu); still = 0; return true;
}
void Kopfgeld::silent(Game&) { zonen.clear(); }
} // namespace aether
