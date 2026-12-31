#include "Aether/AngelnDaten.h"
#include "Aether/Craft.h"
#include "Aether/Fern.h"
#include "Aether/Flora.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Market.h"
#include "Aether/Outer.h"
#include "Aether/Outland.h"
#include "Aether/Berg.h"
#include "Aether/Region.h"
#include "Aether/Rpg.h"
#include "Wire.h"
#include "Zeile.h"

namespace aether {
namespace {
using layout::kLure; using layout::kKilnMouth; constexpr V3 kUp{0, 0, 1}; constexpr float kNirgends = -9999; constexpr float kTiefGenug = .42f;
bool wach(const Player& P) { return P.used && P.fight.down <= 0; }
bool steht(const Player& P) { return wach(P) && P.m.mode == Move::Ground && P.cast.st == Cast::Idle && P.fight.cur == Strike::None && len(flat(P.m.v)) < 1.6f; }
float glut(float x, float y) { const float z = lavaAt(x, y); return z > -1e8f && landHeight(x, y) < z - .2f ? z : -1e9f; } // der Ring liegt auf einer Seite unter dem Hang
float tiefe(const World& w, V3 p, float z) { if (std::fabs(glut(p.x, p.y) - z) < 1) return z - landHeight(p.x, p.y); /* die Glut traegt, darum misst sie kein Strahl */ const RayHit h = w.col.ray({p.x, p.y, z + .05f}, {0, 0, -1}, 6); return h.hit ? z - h.p.z : 6.f; }
float stundeGut(const FischArt& a, float h) { if (a.von == a.bis) return 1; const bool in = a.von < a.bis ? h >= a.von && h < a.bis : h >= a.von || h < a.bis; return in ? 1.6f : .25f; }
double fangFunken(const FischArt& a, float cm, int stufe) { const float u = sat((cm - a.cm0) / std::max(1.f, a.cm1 - a.cm0)); return std::max(1.0, std::floor(4 * double(a.wert * (.75f + .75f * u) * growth(float(stufe))))); }
}

bool gewaesserAn(const World& w, V3 p, WaterHit& h, Gewaesser& wo) {
	for (float d : {.1f, -1.2f, -2.6f, 1.f}) { h = w.waterAt({p.x, p.y, p.z + d}); if (h.z > -1e8f && *h.id) { const std::string id = h.id; if (id == "weiher") { wo = Gewaesser::Weiher; return true; } if (id == "bergsee") { wo = Gewaesser::Bergsee; return true; } if (id == "mondteich") { wo = Gewaesser::Mond; return true; } if (id == "bad" || id == "kluft" || realmAt(p) != Realm::Valley || fernAt(p) != Fern::Kein) return false;
		wo = id == "meer" ? Gewaesser::Kueste : id == "see" ? Gewaesser::See : outerAt(p.x, p.y) ? Gewaesser::Fluss : Gewaesser::Bach; return true; } }
	if (realmAt(p) == Realm::Valley && fernAt(p) == Fern::Kein) if (const float z = glut(p.x, p.y); z > -1e8f && std::fabs(z - p.z) < 6) { h = {}; h.z = z; h.id = "glut"; wo = Gewaesser::Glut; return true; } return false;
}
// Springstellen: ein Raster von 10 m, alle drei Stunden neu gewuerfelt. Reine Rechnung aus Zeit und Ort, darum bei allen gleich
static bool springAt(const Game& g, int cx, int cy, float z, V3& o) {
	const uint32_t slot = uint32_t(int(g.day) * 8 + int(g.hour / 3)); if (hash2(cx, cy, slot * 7u + 3u) > .3f) return false; const V3 p{(float(cx) + .2f + .6f * hash2(cx, cy, slot * 7u + 4u)) * 10, (float(cy) + .2f + .6f * hash2(cx, cy, slot * 7u + 5u)) * 10, z};
	WaterHit h; Gewaesser wo; if (!gewaesserAn(g.world, p, h, wo) || tiefe(g.world, p, h.z) < .6f) return false; o = {p.x, p.y, h.z}; return true;
}
bool springstelle(const Game& g, V3 p, V3& o, float weit) { const int x0 = int(std::floor((p.x - weit) / 10)), x1 = int(std::floor((p.x + weit) / 10)), y0 = int(std::floor((p.y - weit) / 10)), y1 = int(std::floor((p.y + weit) / 10)); float b = weit; V3 q; for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) if (springAt(g, x, y, p.z, q)) if (const float d = distXY(q, p); d < b) { b = d; o = q; } return b < weit; }
V3 kochstelle(const Game& g, V3 p) {
	V3 b{0, 0, kNirgends}; float bd = 3.4f; const auto da = [&](V3 q) { if (std::fabs(q.z - p.z) > 2.2f) return; if (const float d = distXY(q, p); d < bd) { bd = d; b = q; } };
	da(kLure + V3{0, 0, .1f}); if (kilnHot(g.f)) da(kKilnMouth); if (const V3 h = villageHearth(p); h.z > -900) da(h); if (const int i = restNear(p, 5); i >= 0 && restLit(g.f, i)) da(rests()[size_t(i)].p + kUp * .3f);
	for (const Annex& a : g.annexes) if (a.variant >= kAnnexFirstHome && a.t >= kPhaseDone) da(Xf{a.p, qYaw(a.yaw)}.at(homeHearth(a.variant - kAnnexFirstHome))); for (const TradePost& t : tradePosts()) if (t.kind == Trade::Rest) da(t.p); return b;
}

// ------------------------------------------------------------------ Korb und Buch
const Angler* Angeln::buch(const Game& g, int pl) const { if (pl < 0 || pl >= int(g.players.size())) return nullptr; for (const Angler& a : angler) if (a.who == g.players[size_t(pl)].id) return &a; return nullptr; }
Angler& Angeln::eintrag(Game& g, int pl) { const std::string& w = g.players[size_t(pl)].id; for (Angler& a : angler) if (a.who == w) return a; angler.emplace_back(); angler.back().who = w; return angler.back(); }
int Angeln::fischZahl(const Game& g, int pl) const { int n = 0; if (const Angler* a = buch(g, pl)) for (const auto& [k, f] : a->buch) n += f.korb; return n; }
int Angeln::hat(const Game& g, int pl, const std::string& z) const { if (z == "fisch") return fischZahl(g, pl); const Angler* a = buch(g, pl); if (!a) return 0; if (z == "gross") { int n = 0; for (const auto& [k, f] : a->buch) if (const int i = fischNo(k); i >= 0 && fische()[size_t(i)].selten == 2) n += f.korb; return n; } if (const auto i = a->buch.find(z); i != a->buch.end()) return i->second.korb; const auto k = a->kraut.find(z); return k == a->kraut.end() ? 0 : k->second; }
bool Angeln::kennt(const Game& g, int pl, int s) const { if (s < 0 || s >= int(speisen().size())) return false; if (speisen()[size_t(s)].bekannt) return true; const Angler* a = buch(g, pl); return a && a->rezepte.count(speisen()[size_t(s)].id) > 0; }
const char* Angeln::kochWhy(const Game& g, int pl, int s) const {
	if (!kennt(g, pl, s)) return "Dieses Rezept kennst du noch nicht."; if (kochstelle(g, g.players[size_t(pl)].m.p).z < -9000) return "Dafür brauchst du ein Feuer."; for (const Kochtopf& t : toepfe) if (t.pl == pl) return "Du kochst gerade.";
	int fisch = 0; for (const Zutat& z : speisen()[size_t(s)].aus) { if (hat(g, pl, z.id) < z.n) return "Es fehlt noch etwas."; if (krautNo(z.id) < 0) fisch += z.n; } return fischZahl(g, pl) < fisch ? "Es fehlt noch etwas." : nullptr;
}
int Angeln::rang(const Game& g, int pl) const { const Angler* a = buch(g, pl); if (!a) return 0; double s = 0; for (const auto& [k, f] : a->buch) if (const int i = fischNo(k); i >= 0) s += double(f.gefangen) * double(fische()[size_t(i)].wert); int r = 0; for (double x : {15., 60., 180., 450., 1000.}) r += s >= x; return r; }
bool Angeln::lerne(Game& g, int pl, const std::string& q) {
	bool neu = false; for (size_t i = 0; i < speisen().size(); ++i) { const Speise& s = speisen()[i]; if (s.bekannt || q != s.quelle || !eintrag(g, pl).rezepte.insert(s.id).second) continue; neu = true; const V3 p = g.players[size_t(pl)].m.p; g.emit(EvKind::Toast, pl, p, std::string("Neues Rezept: ") + s.name + "."); g.emit(EvKind::Effect, -1, p + kUp * 1.4f, "koch.rezept", s.id, float(i)); } return neu;
}

// ------------------------------------------------------------------ Kraeuter: Pflanzen, die schon in der Welt stehen
namespace {
int krautVon(const std::string& art) { for (size_t i = 0; i < kraeuterBuch().size(); ++i) for (const char* p : kraeuterBuch()[i].pflanzen) if (art == p) return int(i); return -1; }
const std::vector<Krautstelle>& krautKachel(int ix, int iy) { // was auf einer Kachel des Umlands zu holen ist; vier Kacheln bleiben im Kopf
	struct K { int x = -1, y = -1; uint32_t alt = 0; std::vector<Krautstelle> v; }; static K kopf[4]; static uint32_t uhr = 0; K* o = kopf; for (K& k : kopf) { if (k.x == ix && k.y == iy) { k.alt = ++uhr; return k.v; } if (k.alt < o->alt) o = &k; }
	static const std::vector<int> art = [] { std::vector<int> a; for (const PlantKind& k : plantKinds()) a.push_back(krautVon(k.id)); return a; }(); std::vector<Plant> big, small; plantTile(ix, iy, big, small); *o = {ix, iy, ++uhr, {}}; uint32_t n = 0; for (const auto* l : {&big, &small}) for (const Plant& q : *l) { ++n; if (art[q.kind] >= 0) o->v.push_back({art[q.kind], uint32_t(ix * 16 + iy + 1) << 20 | n, q.p}); } return o->v;
}
}
Krautstelle Angeln::sucheKraut(const Game& g, int pl) const {
	Krautstelle b; const Player& P = g.players[size_t(pl)]; const V3 p = P.m.p; if (!wach(P) || P.m.mode != Move::Ground || realmAt(p) != Realm::Valley || fernAt(p) != Fern::Kein || bergInnen(p)) return b; const Angler* a = buch(g, pl); float bd = 2.3f;
	const auto nimm = [&](const Krautstelle& k) { const float d = distXY(k.p, p); if (d >= bd || std::fabs(k.p.z - p.z) > 1.6f) return; if (a) if (const auto i = a->gezupft.find(k.id); i != a->gezupft.end() && g.day + g.hour / 24 < i->second) return; bd = d; b = k; };
	if (!outerAt(p.x, p.y)) { static std::vector<Krautstelle> tal; static const World* von = nullptr; static size_t zahl = 0; if (von != &g.world || zahl != g.world.beiwerk.size()) { von = &g.world; zahl = g.world.beiwerk.size(); tal.clear(); std::vector<int> art; for (const Geo& q : g.world.protos) art.push_back(krautVon(q.id)); for (size_t i = 0; i < zahl; ++i) if (const Inst& q = g.world.beiwerk[i]; q.proto < art.size() && art[q.proto] >= 0) tal.push_back({art[q.proto], uint32_t(i + 1), q.x.p}); } for (const Krautstelle& k : tal) nimm(k); return b; }
	const auto feld = [](float x) { return int(std::floor((x + kLandHalf) / kLandTile)); }; const int x0 = feld(p.x - 2.3f), x1 = feld(p.x + 2.3f), y0 = feld(p.y - 2.3f), y1 = feld(p.y + 2.3f); for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) for (const Krautstelle& k : krautKachel(x, y)) nimm(k); return b;
}
bool Angeln::pfluecke(Game& g, int pl) {
	if (!g.authority || leine(pl)) return false; const Krautstelle k = sucheKraut(g, pl); if (k.kraut < 0) return false; const Kraut& q = kraeuterBuch()[size_t(k.kraut)]; Angler& a = eintrag(g, pl); const float jetzt = g.day + g.hour / 24; for (auto i = a.gezupft.begin(); i != a.gezupft.end();) i = i->second < jetzt ? a.gezupft.erase(i) : std::next(i); if (a.gezupft.size() >= 60) a.gezupft.erase(a.gezupft.begin()); a.gezupft[k.id] = std::floor(g.day) + 1.25f; // am naechsten Morgen wieder
	const int n = 1 + (rng.f() < .4f); const bool neu = !a.kraut.count(q.id); int& h = a.kraut[q.id]; h = std::min(999, h + n); g.emit(EvKind::Effect, -1, k.p + kUp * .3f, "kraut.zupf", std::to_string(pl), float(k.kraut)); g.emit(EvKind::Toast, pl, k.p, std::string(q.name) + (n > 1 ? " mal zwei" : "") + (neu ? std::string(". ") + q.text : "")); lerne(g, pl, std::string("kraut.") + q.id); return true;
}

// ------------------------------------------------------------------ Verkauf
int Angeln::kaeufer(const Game& g, int pl) const { const int r = g.mod.handel.at(g, pl, Trade::Rest); return r >= 0 ? r : g.mod.handel.at(g, pl, Trade::Shop); }
double Angeln::preis(const Game& g, int pl, const std::string& f) const { double s = 0; if (const Angler* a = buch(g, pl)) for (const auto& [k, b] : a->buch) if (b.korb > 0 && (f.empty() || k == f)) s += b.funken; return std::floor(s); }
double Angeln::verkaufe(Game& g, int pl, const std::string& f) {
	if (!g.authority || kaeufer(g, pl) < 0) return 0; const double s = preis(g, pl, f); if (s < 1) return 0; if (g.mod.rpg.level(g, pl) <= 0) g.mod.rpg.settle(g, pl); for (auto& [k, b] : eintrag(g, pl).buch) if (f.empty() || k == f) { b.korb = 0; b.funken = 0; } g.mod.rpg.credit(g, pl, s); g.emit(EvKind::Effect, -1, g.players[size_t(pl)].m.p + kUp * 1.2f, "angel.verkauf", std::to_string(pl), 0); return s;
}

// ------------------------------------------------------------------ Auswerfen
Wurfstelle Angeln::suche(const Game& g, int pl) const {
	Wurfstelle s; const Player& P = g.players[size_t(pl)]; if (!wach(P) || P.m.mode != Move::Ground) return s; const V3 vor = norm(flat(P.aim), yawDir(P.m.yaw)); const float y0 = yawOf(vor); const V3 auge = P.m.p + kUp * 1.7f;
	const auto frei = [&](V3 z) { const V3 l = z + kUp * .12f - auge; return !g.world.col.ray(auge, norm(l), len(l) - .1f).hit; }; const auto ufer = [&](V3 r, float d, float z) { for (float e = d; e > .6f; e -= .3f) { WaterHit k; Gewaesser w2; const V3 u = P.m.p + r * e; if (!gewaesserAn(g.world, {u.x, u.y, z}, k, w2) || tiefe(g.world, u, k.z) < .12f) return std::max(1.5f, e + .3f); } return 1.5f; };
	for (float a : {0.f, .28f, -.28f, .56f, -.56f}) for (float d : {5.5f, 4.2f, 6.8f, 3.2f}) { // erst geradeaus, dann daneben
		const V3 r = yawDir(y0 + a), q = P.m.p + r * d; WaterHit h; Gewaesser wo; if (!gewaesserAn(g.world, q, h, wo) || h.z > P.m.p.z + .4f || h.z < P.m.p.z - 4.5f || tiefe(g.world, q, h.z) < kTiefGenug) continue;
		if (!frei({q.x, q.y, h.z})) continue;
		s.da = true; s.ziel = {q.x, q.y, h.z}; s.wo = wo; s.ufer = ufer(r, d, h.z); V3 o; if (springstelle(g, s.ziel, o, 5.5f)) if (const V3 v = o - P.m.p; len(flat(v)) > 2.6f && len(flat(v)) < 9.5f && std::fabs(wrapPi(yawOf(v) - y0)) < .9f && frei(o)) { s.ziel = o; s.gut = true; s.ufer = ufer(norm(flat(v)), len(flat(v)), o.z); } return s; }
	return s;
}
int Angeln::beisst(const Game& g, int pl, Gewaesser wo, bool gut) { // Pech zaehlt: mit jedem Wurf ohne seltenen Fisch steigt seine Chance
	const Angler* A = buch(g, pl); const float glueck = (1 + .05f * (A ? A->pech : 0)) * (1 + .08f * float(rang(g, pl))) * (gut ? 2.f : 1.f); float sum = 0; const auto gew = [&](const FischArt& a) { static constexpr float s[] = {1.f, .42f, .085f}; return a.wo == wo ? s[std::clamp(a.selten, 0, 2)] * stundeGut(a, g.hour) * (a.selten && g.rain > .3f ? 1.5f : 1.f) * (a.selten == 2 ? glueck : a.selten && gut ? 1.5f : 1.f) : 0.f; }; for (const FischArt& a : fische()) sum += gew(a); float r = rng.f() * sum; int o = -1;
	for (size_t i = 0; i < fische().size(); ++i) if (const float w = gew(fische()[i]); w > 0) { o = int(i); r -= w; if (r <= 0) break; } return o;
}
bool Angeln::werfen(Game& g, int pl) {
	if (!g.authority || pl < 0 || pl >= int(g.players.size()) || !steht(g.players[size_t(pl)]) || (leine(pl) && leine(pl)->z != Angelzug::Fang)) return false; const Wurfstelle s = suche(g, pl); if (!s.da) return false; if (leinen.size() < g.players.size()) leinen.resize(g.players.size());
	const V3 p = g.players[size_t(pl)].m.p; Leine L; L.z = Angelzug::Wurf; L.stand = p; L.haken = s.ziel; L.yaw = yawOf(s.ziel - p); L.weite = distXY(s.ziel, p); L.ufer = s.ufer; const RegionDef& R = regions()[size_t(regionAt(p))]; L.stufe = std::clamp(std::max(1, g.mod.rpg.level(g, pl)), R.lo, R.hi); L.wo = s.wo; L.gut = s.gut; L.rang = uint8_t(rang(g, pl)); L.art = beisst(g, pl, s.wo, s.gut); if (L.art < 0) return false;
	const FischArt& a = fische()[size_t(L.art)]; L.cm = std::round(mix(a.cm0, a.cm1, std::pow(rng.f(), 2.2f)) * 10) / 10; L.dauer = rng.range(3.f, 8.f) * (a.selten == 2 ? 1.3f : 1.f) * (s.gut ? .55f : 1.f); L.zupf = L.dauer - rng.range(.9f, 1.8f); leinen[size_t(pl)] = L; g.emit(EvKind::Effect, -1, p + kUp * 1.5f, "angel.wurf", std::to_string(pl), 0, yawDir(L.yaw)); return true;
}

// ------------------------------------------------------------------ Lauf der Schnur, nur beim Gastgeber
void Angeln::verliere(Game& g, int pl, Leine& L, const char* was, const char* text) { g.emit(EvKind::Effect, -1, L.haken, was, std::to_string(pl), float(L.art)); if (text) g.emit(EvKind::Toast, pl, L.haken, text); L.z = Angelzug::Weg; L.t = 0; L.fort = true; L.halt = 0; }
void Angeln::fange(Game& g, int pl, Leine& L) {
	const FischArt& a = fische()[size_t(L.art)]; Fischbuch& b = eintrag(g, pl).buch[a.id]; L.neu = b.gefangen == 0; L.rekord = !L.neu && L.cm > b.rekord; ++b.korb; ++b.gefangen; b.rekord = std::max(b.rekord, L.cm); b.funken += fangFunken(a, L.cm, L.stufe); L.z = Angelzug::Fang; L.t = 0; L.halt = 0; Angler& A = eintrag(g, pl); A.pech = a.selten == 2 ? 0 : std::min(60.f, A.pech + 1); lerne(g, pl, std::string("fang.") + a.id); if (a.selten == 2) lerne(g, pl, "fang.gross");
	const int l = g.mod.rpg.level(g, pl); if (l > 0) g.mod.rpg.gain(g, pl, foeXp(L.stufe) * a.wert * .5f * xpGap(float(L.stufe - l)), 0, g.players[size_t(pl)].m.p); g.emit(EvKind::Effect, -1, g.players[size_t(pl)].m.p + kUp * 1.2f, "angel.fang", L.neu ? "neu" : L.rekord ? "rekord" : "", float(L.art));
}
void Angeln::drill(Game& g, int pl, Leine& L, float dt) {
	const FischArt& a = fische()[size_t(L.art)]; const float zuStark = 1 + .1f * float(std::max(0, L.stufe - std::max(1, g.mod.rpg.level(g, pl)) - 2)); // Stufenregel: wer weit unter dem Gebiet steht, dem reisst die Schnur schon in der Ruhe
	const bool zieht = L.halt > 0; if (L.lauf > 0) { if ((L.lauf -= dt) <= 0) L.ruhe = rng.range(1.5f, 2.8f); }
	else if (L.kraft > .05f && (L.ruhe -= dt) <= 0) { L.lauf = rng.range(.9f, 1.5f) * (.75f + .6f * a.wucht); L.dreh = rng.f() < .5f ? -1.f : 1.f; g.emit(EvKind::Effect, -1, L.haken, "angel.flucht", std::to_string(pl), float(L.art)); }
	const bool flieht = L.lauf > 0; const float soll = (zieht ? flieht ? 1.22f + .35f * a.wucht * L.kraft : .60f + .08f * L.kraft : flieht ? .36f : 0.f) * zuStark; L.spann = damp(L.spann, soll, soll > L.spann ? 2.7f : 3.6f, dt);
	L.riss = L.spann >= 1 ? L.riss + dt : std::max(0.f, L.riss - dt); L.locker = L.spann < .06f ? L.locker + dt : 0; if (L.riss > kRissZeit * (1 + .1f * float(L.rang))) { verliere(g, pl, L, "angel.riss", zuStark > 1.3f ? "Die Schnur ist gerissen. Die Fische hier sind noch zu stark für dich." : "Die Schnur ist gerissen. Wenn er flieht, gib ihm nach."); return; } if (L.locker > kLockerZeit) { verliere(g, pl, L, "angel.weg", "Die Schnur war zu lange schlaff. Er hat sich losgeschüttelt."); return; }
	L.kraft = std::max(0.f, L.kraft - dt / a.aus * (flieht ? 1.05f : zieht ? .8f : .1f)); const float vor = L.weite, seite = L.seite; float w = L.weite; if (flieht) { w += a.tempo * (zieht ? .4f : 1.f) * dt; L.seite += L.dreh * a.tempo * .8f * dt / std::max(1.5f, L.weite); } else L.seite = damp(L.seite, 0, .5f, dt); if (zieht) w -= 1.5f * std::min(1.f, L.spann / .5f) * (flieht ? .2f : 1.f) * (1 - .45f * L.kraft) * dt; L.weite = clampf(w, L.ufer, kLeineMax); L.seite = clampf(L.seite, -.75f, .75f);
	V3 q = L.stand + yawDir(L.yaw + L.seite) * L.weite; WaterHit h; Gewaesser wo; if (!gewaesserAn(g.world, {q.x, q.y, L.haken.z}, h, wo) || tiefe(g.world, q, h.z) < .1f) { L.dreh = -L.dreh; L.seite = damp(seite, 0, 2, dt); L.weite = std::min(vor, w); L.weite = std::max(L.weite, L.ufer); q = L.stand + yawDir(L.yaw + L.seite) * L.weite; } L.haken = {q.x, q.y, L.haken.z}; // am andern Ufer dreht er um
	if (L.weite <= L.ufer + .12f) { if (L.kraft <= .3f) { fange(g, pl, L); return; } if (!flieht && zieht) { L.lauf = rng.range(.9f, 1.4f); L.dreh = rng.f() < .5f ? -1.f : 1.f; g.emit(EvKind::Effect, -1, L.haken, "angel.sprung", std::to_string(pl), float(L.art)); } } // vor dem Ufer nimmt er noch einmal alle Kraft zusammen
}
void Angeln::fuehre(Game& g, int pl, Leine& L, float dt) {
	const Player& P = g.players[size_t(pl)]; L.t += dt; L.halt = std::max(0.f, L.halt - dt); if (L.z == Angelzug::Fang) { if (L.t > kFangZeit || (L.t > .8f && dist(P.m.p, L.stand) > .5f) || !wach(P)) L = {}; return; } if (L.z == Angelzug::Weg) { if (L.t > kEinholen) L = {}; return; }
	if (!wach(P) || P.m.mode != Move::Ground || dist(P.m.p, L.stand) > kAbgang || P.fight.cur != Strike::None || P.cast.st != Cast::Idle) { if (L.z == Angelzug::Drill) verliere(g, pl, L, "angel.weg", "Du hast die Rute losgelassen."); else { L.z = Angelzug::Weg; L.t = 0; L.fort = true; } return; }
	switch (L.z) {
	case Angelzug::Wurf: if (L.t >= kWurfZeit) { L.z = Angelzug::Warten; L.t = 0; g.emit(EvKind::Effect, -1, L.haken, "angel.platsch", "", .3f); } break;
	case Angelzug::Warten: if (L.t >= L.zupf && L.zupf > 0) { L.zupf = L.dauer - L.t > 1.2f ? L.t + rng.range(.5f, .9f) : 0; g.emit(EvKind::Effect, -1, L.haken, "angel.zupf", "", float(L.art)); } if (L.t >= L.dauer) { L.z = Angelzug::Biss; L.t = 0; g.emit(EvKind::Effect, -1, L.haken, "angel.biss", std::to_string(pl), float(L.art)); } break;
	case Angelzug::Biss: if (L.t > kBissZeit) { g.emit(EvKind::Toast, pl, L.haken, "Zu spät. Der Köder ist weg, der Fisch auch."); verliere(g, pl, L, "angel.weg", nullptr); } break;
	case Angelzug::Drill: drill(g, pl, L, dt); break;
	default: break; }
}
void Angeln::tick(Game& g, float dt) {
	if (leinen.size() < g.players.size()) leinen.resize(g.players.size()); if (stellen.size() < g.players.size()) stellen.resize(g.players.size()); bool eine = false;
	for (size_t i = 0; i < leinen.size() && i < g.players.size(); ++i) { Leine& L = leinen[i]; Player& P = g.players[i]; if (L.z == Angelzug::Keine) continue; eine = true; if (!P.used) { L = {}; continue; } if (g.authority) fuehre(g, int(i), L, dt); else { L.t += dt; L.halt = std::max(0.f, L.halt - dt); } if (L.z != Angelzug::Keine && L.z != Angelzug::Fang && P.m.mode == Move::Ground && len(flat(P.m.v)) < .4f) P.m.yaw = wrapPi(P.m.yaw + wrapPi(L.yaw + .6f * L.seite - P.m.yaw) * sat(dt * 9)); }
	if ((sucht -= dt) <= 0) { sucht = .2f; for (size_t i = 0; i < g.players.size(); ++i) stellen[i] = g.players[i].used && steht(g.players[i]) && (!leine(int(i)) || leinen[i].z == Angelzug::Fang) ? suche(g, int(i)) : Wurfstelle{};
		kraeuter.resize(g.players.size()); satt.resize(g.players.size()); for (size_t i = 0; i < g.players.size(); ++i) { kraeuter[i] = g.players[i].used && steht(g.players[i]) && !leine(int(i)) ? sucheKraut(g, int(i)) : Krautstelle{}; if (!g.authority || !g.players[i].used) continue; std::string jetzt; for (const Tonic& t : g.mod.handel.tonics) if (t.slot == 0 && t.who == g.players[i].id) jetzt = t.name; if (jetzt == satt[i]) continue; satt[i] = jetzt; if (jetzt.empty()) continue; /* im Rasthaus schaut man in den Topf */ if (const int r = g.mod.handel.at(g, int(i), Trade::Rest); r >= 0) { bool eigen = false; for (const Speise& s : speisen()) eigen |= jetzt == s.name; if (!eigen) { lerne(g, int(i), "rast"); lerne(g, int(i), "rast." + tradePosts()[size_t(r)].village); } } } }
	for (size_t i = 0; i < toepfe.size();) { Kochtopf& k = toepfe[i]; k.t += dt; if (k.t < kKochZeit) { ++i; continue; } if (g.authority) { const Speise& s = speisen()[size_t(k.speise)]; g.emit(EvKind::Effect, -1, k.p, "koch.fertig", s.id, float(k.speise)); for (size_t j = 0; j < g.players.size(); ++j) if (wach(g.players[j]) && dist(g.players[j].m.p, k.p) < 6) { g.mod.handel.tonic({g.players[j].id, s.name, 0, s.b, s.k, s.dauer}); g.emit(EvKind::Toast, int(j), k.p, std::string(s.name) + ". Das tut gut."); } } toepfe.erase(toepfe.begin() + ptrdiff_t(i)); }
	if (eine || !toepfe.empty()) aus = 2; else aus = std::max(0.f, aus - dt);
}

// ------------------------------------------------------------------ Kochen
bool Angeln::koche(Game& g, int pl, int s) {
	if (!g.authority || kochWhy(g, pl, s)) return false; Angler& a = eintrag(g, pl); const auto nimm = [](Fischbuch& b, int n) { const double je = b.funken / std::max(1, b.korb); b.korb -= n; b.funken = b.korb > 0 ? b.funken - je * n : 0; };
	for (const Zutat& z : speisen()[size_t(s)].aus) { const std::string id = z.id; if (id == "fisch" || id == "gross") { for (int i = 0; i < z.n; ++i) { Fischbuch* b = nullptr; for (auto& [k, f] : a.buch) if (f.korb > 0 && (id == "fisch" || (fischNo(k) >= 0 && fische()[size_t(fischNo(k))].selten == 2)) && (!b || f.funken / f.korb < b->funken / b->korb)) b = &f; if (b) nimm(*b, 1); } } /* der billigste zuerst */ else if (const auto f = a.buch.find(z.id); f != a.buch.end()) nimm(f->second, z.n); else a.kraut[z.id] -= z.n; }
	const V3 o = kochstelle(g, g.players[size_t(pl)].m.p); toepfe.push_back({pl, s, 0, o}); g.emit(EvKind::Effect, -1, o, "koch.start", speisen()[size_t(s)].id, float(s)); return true;
}

// ------------------------------------------------------------------ Haken
void Angeln::interacts(const Game& g, int pl, const ModAdd& add) const {
	const Player& P = g.players[size_t(pl)]; const V3 c = P.m.p + kUp * 1.1f; if (const Leine* L = leine(pl); L && L->z != Angelzug::Fang) { const char* t = L->z == Angelzug::Biss ? "Anhauen!" : L->z == Angelzug::Drill ? L->flieht() ? "Nachgeben (loslassen)" : "Einholen (halten)" : L->z == Angelzug::Warten ? "Anhauen, wenn der Schwimmer taucht" : nullptr; if (t) add("angeln.zug", t, c, 2, true, 6, nullptr); return; }
	if (pl < int(stellen.size()) && stellen[size_t(pl)].da) add("angeln.wurf", "Angel auswerfen", c + norm(flat(stellen[size_t(pl)].ziel - P.m.p), {1, 0, 0}) * .85f, 2, false, -1.2f, nullptr); if (pl < int(kraeuter.size()) && kraeuter[size_t(pl)].kraut >= 0) add("angeln.kraut", std::string(kraeuterBuch()[size_t(kraeuter[size_t(pl)].kraut)].name) + " pflücken", kraeuter[size_t(pl)].p + kUp * .4f, 2.6f, false, -.8f, nullptr);
	if (const V3 k = kochstelle(g, P.m.p); k.z > -9000) add("angeln.kochen", "Kochen", {k.x, k.y, std::max(k.z, P.m.p.z) + .5f}, 3.2f, false, -.35f, nullptr); else if (fischZahl(g, pl) > 0) if (const int i = kaeufer(g, pl); i >= 0) add("angeln.kochen", "Fang verkaufen", tradePosts()[size_t(i)].p, 3.2f, false, -.35f, nullptr);
}
bool Angeln::use(Game& g, int pl, const std::string& id, int, V3 at, bool& ok) {
	if (id == "angeln.wurf") { ok = werfen(g, pl); return true; } if (id == "angeln.kraut") { ok = pfluecke(g, pl); return true; } if (id == "angeln.kochen") { g.emit(EvKind::Pattern, pl, at, "kochen"); ok = true; return true; } if (id != "angeln.zug") return false; ok = false; if (!g.authority || !leine(pl)) return true; Leine& L = leinen[size_t(pl)]; ok = true;
	if (L.z == Angelzug::Biss) { L.z = Angelzug::Drill; L.t = 0; L.spann = .35f; L.kraft = 1; L.ruhe = rng.range(.9f, 1.6f); L.halt = .12f; g.emit(EvKind::Effect, -1, L.haken, "angel.haken", std::to_string(pl), float(L.art)); }
	else if (L.z == Angelzug::Warten) { ok = false; if (L.t > .5f) { L.dauer = L.t + rng.range(3.5f, 7.f); L.zupf = L.dauer - rng.range(.9f, 1.8f); g.emit(EvKind::Effect, -1, L.haken, "angel.zupf", "", -1); g.emit(EvKind::Toast, pl, L.haken, "Zu früh. Warte, bis der Schwimmer ganz verschwindet."); } }
	return true;
}
bool Angeln::hold(Game&, int pl, const std::string& id, float) { if (id != "angeln.zug" || !leine(pl)) return false; Leine& L = leinen[size_t(pl)]; if (L.z != Angelzug::Drill && L.z != Angelzug::Biss) return false; if (L.z == Angelzug::Drill) L.halt = .12f; return true; }
bool Angeln::order(Game& g, int pl, const std::string& w, int, V3, float) { if (w.rfind("koche.", 0) == 0) return koche(g, pl, speiseNo(w.substr(6))); if (w.rfind("verkaufe.", 0) == 0) { const std::string f = w.substr(9); return verkaufe(g, pl, f == "alle" ? "" : f) > 0; } return false; }

// ------------------------------------------------------------------ Spielstand
void Angeln::save(ModLines& l, bool) const {
	for (const Angler& a : angler) { for (const auto& [k, b] : a.buch) { std::string z = "f " + lineEsc(a.who) + ' ' + lineEsc(k); LineOut{z}.n(b.korb).n(b.gefangen).n(double(b.rekord)).n(b.funken); l.push_back(std::move(z)); } if (a.pech > 0) { std::string z = "p " + lineEsc(a.who) + " -"; LineOut{z}.n(double(a.pech)); l.push_back(std::move(z)); } for (const auto& [id, t] : a.gezupft) { std::string z = "z " + lineEsc(a.who) + " - " + std::to_string(id); LineOut{z}.n(double(t)); l.push_back(std::move(z)); } for (const auto& [k, n] : a.kraut) { std::string z = "k " + lineEsc(a.who) + ' ' + lineEsc(k); LineOut{z}.n(n); l.push_back(std::move(z)); } for (const std::string& r : a.rezepte) l.push_back("r " + lineEsc(a.who) + ' ' + lineEsc(r)); }
}
bool Angeln::read(const ModLines& l, int) {
	const auto wer = [&](const std::string& w) -> Angler& { for (Angler& a : angler) if (a.who == w) return a; angler.emplace_back(); angler.back().who = w; return angler.back(); };
	for (const std::string& z : l) { LineIn r{z}; const std::string art = r.word(), w = r.word(), k = r.word(); if (!r.ok || angler.size() > 64) return false; if (art == "f") { Fischbuch b; b.korb = r.whole(0, 100000); b.gefangen = r.whole(0, 10000000); b.rekord = r.f(); b.funken = r.n(); if (!r.ok || r.more() || b.korb > b.gefangen || b.rekord < 0 || b.rekord > 5000 || b.funken < 0 || b.funken > 1e12) return false; wer(w).buch[k] = b; } else if (art == "k") { const int n = r.whole(0, 100000); if (!r.ok || r.more()) return false; wer(w).kraut[k] = n; } else if (art == "p") { const float q = r.f(); if (!r.ok || r.more() || q < 0 || q > 1000) return false; wer(w).pech = q; } else if (art == "z") { const double id = r.n(), t = r.n(); if (!r.ok || r.more() || id < 0 || id > 4294967295.0 || t < 0 || t > 1e7) return false; wer(w).gezupft[uint32_t(id)] = float(t); } else if (art == "r") { if (r.more()) return false; wer(w).rezepte.insert(k); } } return true; // unbekannte Fische bleiben stehen
}
void Angeln::loaded(Game&, bool withPlayers) { if (withPlayers) { leinen.clear(); toepfe.clear(); satt.clear(); } }
uint64_t Angeln::sig() const { uint64_t h = 14695981039346656037ull; const auto m = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; }; for (const Angler& a : angler) { for (const auto& [k, b] : a.buch) { m(uint64_t(b.korb)); m(uint64_t(b.gefangen)); } for (const auto& [k, n] : a.kraut) m(uint64_t(n)); m(a.rezepte.size()); m(a.gezupft.size()); for (const auto& [k, t] : a.gezupft) m(k); m(uint64_t(a.pech)); } return h; }

// ------------------------------------------------------------------ Netz
bool Angeln::put(const Game& g, int pl, int part, std::string& out) const {
	if (part > 0 || aus <= 0) return false; const V3 at = g.players[size_t(pl)].m.p; wire::Out o; std::vector<int> n; for (int i = 0; i < int(leinen.size()) && n.size() < 8; ++i) if (leine(i) && (i == pl || dist(leinen[size_t(i)].stand, at) < 80)) n.push_back(i); o.u8(int(n.size()));
	for (int i : n) { const Leine& L = leinen[size_t(i)]; o.u8(i).u8(int(L.z)).u8(L.art + 1).u8(int(L.wo)).u8((L.zieht() ? 1 : 0) | (L.neu ? 2 : 0) | (L.rekord ? 4 : 0) | (L.fort ? 8 : 0) | (L.gut ? 16 : 0)).q(L.t, 64).q(L.dauer, 64).q(L.lauf, 8).q(L.ruhe, 8).qv(L.stand, wire::kSpan).qv(L.haken, wire::kSpan).q8(L.yaw, kPi).q8(L.seite, 1).q(L.spann, 4).q(L.kraft, 1).q(L.cm, 600).q(L.ufer, 16); }
	std::vector<const Kochtopf*> k; for (const Kochtopf& t : toepfe) if (k.size() < 8 && dist(t.p, at) < 80) k.push_back(&t); o.u8(int(k.size())); for (const Kochtopf* t : k) o.u8(t->pl).u8(t->speise).q(t->t, 8).qv(t->p, wire::kSpan); out = std::move(o.b); return true;
}
bool Angeln::get(Game& g, int part, const std::string& b) {
	if (part != 0) return false; wire::In r{b}; const int n = r.u8(); if (!r.ok || n > 8) return false; std::vector<Leine> neu(g.players.size()); for (int i = 0; i < n; ++i) { const int p = r.u8(), z = r.u8(), art = r.u8() - 1, wo = r.u8(), fl = r.u8(); Leine L; L.t = r.q(64); L.dauer = r.q(64); L.lauf = r.q(8); L.ruhe = r.q(8); L.stand = r.qv(wire::kSpan); L.haken = r.qv(wire::kSpan); L.yaw = r.q8(kPi); L.seite = r.q8(1); L.spann = r.q(4); L.kraft = r.q(1); L.cm = r.q(600); L.ufer = r.q(16); if (!r.ok || p >= int(neu.size()) || z <= 0 || z >= int(Angelzug::Count) || art < 0 || art >= int(fische().size()) || wo < 0 || wo >= int(Gewaesser::Count) || !wire::inWorld(L.stand) || !wire::inWorld(L.haken) || L.cm < 0 || L.t < 0) return false; L.z = Angelzug(z); L.art = art; L.halt = fl & 1 ? .2f : 0; L.neu = fl & 2; L.rekord = fl & 4; L.fort = fl & 8; L.gut = fl & 16; L.wo = Gewaesser(wo); L.weite = distXY(L.haken, L.stand); neu[size_t(p)] = L; }
	const int k = r.u8(); if (!r.ok || k > 8) return false; std::vector<Kochtopf> kt; for (int i = 0; i < k; ++i) { Kochtopf t; t.pl = r.u8(); t.speise = r.u8(); t.t = r.q(8); t.p = r.qv(wire::kSpan); if (!r.ok || t.speise >= int(speisen().size()) || !wire::inWorld(t.p)) return false; kt.push_back(t); } if (!r.end()) return false; leinen = std::move(neu); toepfe = std::move(kt); return true;
}
void Angeln::silent(Game&) { leinen.clear(); toepfe.clear(); }
} // namespace aether
