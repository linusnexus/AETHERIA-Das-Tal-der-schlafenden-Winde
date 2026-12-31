// Regeln der Schatzkarten: Funde, der Ort, Graben, Waechter, Truhe, Sammlung, Spielstand, Netz. Das gezeichnete Blatt: SchatzBlatt.cpp, Gestalt: SchatzGeo.cpp, Effekte: SchatzBuehne.cpp
#include "Aether/Schatz.h"
#include "Aether/Arena.h"
#include "Aether/Berg.h"
#include "Aether/Flora.h"
#include "Aether/Game.h"
#include "Aether/Greif.h"
#include "Aether/Hamlet.h"
#include "Aether/Layout.h"
#include "Aether/MapPaint.h"
#include "Aether/Nightfolk.h"
#include "Aether/Outer.h"
#include "Wire.h"
#include "Zeile.h"

namespace aether {
using namespace layout;
namespace {
std::string kenn(const char* w, int id) { return std::string("schatz.") + w + "." + std::to_string(id); }
int nummer(const std::string& id, const char* w) { const std::string k = std::string("schatz.") + w + "."; if (id.rfind(k, 0) != 0 || id.size() > k.size() + 3 || id.size() == k.size()) return -1; int n = 0; for (size_t i = k.size(); i < id.size(); ++i) { if (id[i] < '0' || id[i] > '9') return -1; n = n * 10 + id[i] - '0'; } return n; }
int gebietFuer(const Game& g, int hier, int stufe, Rng& r) { // meist in derselben Gegend, sonst in einer offenen, die zur Stufe passt
	if (hier >= 0 && hier < int(kLands) && regionOpen(g.f, hier) && r.f() < .7f) return hier; std::vector<int> o; for (int i = 0; i < int(kLands); ++i) if (regionOpen(g.f, i) && regions()[size_t(i)].lo <= stufe + 2 && regions()[size_t(i)].hi >= stufe - 14) o.push_back(i); if (!o.empty()) return o[size_t(r.next() >> 8) % o.size()]; return hier >= 0 && hier < int(kLands) && regionOpen(g.f, hier) ? hier : 0;
}
}

// ------------------------------------------------------------------ Der Ort
static float zumWeg(const World& w, V2 p, V2& bei) { // Abstand zum naechsten Weg und die Stelle darauf
	float best = 1e9f; const auto strecke = [&](V2 a, V2 b) { const V2 u = b - a, v = p - a; const float t = sat(dot(v, u) / std::max(1e-3f, dot(u, u))); const V2 q = a + u * t; const float d = len(p - q); if (d < best) { best = d; bei = q; } };
	for (const LandWay& l : landWays()) for (size_t i = 0; i + 1 < l.pts.size(); ++i) if (std::fabs(l.pts[i].x - p.x) < 160 && std::fabs(l.pts[i].y - p.y) < 160) strecke(l.pts[i], l.pts[i + 1]);
	if (len(p) < 330) for (const Polyline& l : w.terrain.trails) for (size_t i = 0; i + 1 < l.pts.size(); ++i) strecke(l.pts[i].p.xy(), l.pts[i + 1].p.xy()); return best;
}
struct Stueck { V2 a, b; float bis; }; // Wegstuecke eines Gebiets, aufsummierte Laenge
static const std::vector<Stueck>* stuecke(const World& w) {
	static std::vector<Stueck> S[kLands]; static const bool da = [&] { const auto dazu = [](V2 a, V2 b) { const V2 m = (a + b) * .5f; const float l = len(b - a); if (l < .05f || !inLand(m.x, m.y, 30)) return; std::vector<Stueck>& T = S[size_t(landAt(m.x, m.y))]; T.push_back({a, b, (T.empty() ? 0 : T.back().bis) + l}); }; for (const LandWay& l : landWays()) for (size_t i = 0; i + 1 < l.pts.size(); ++i) dazu(l.pts[i], l.pts[i + 1]); for (const Polyline& l : w.terrain.trails) for (size_t i = 0; i + 1 < l.pts.size(); ++i) dazu(l.pts[i].p.xy(), l.pts[i + 1].p.xy()); return true; }(); (void)da; return S;
}
static bool nass(const World& w, float x, float y, float z) { return mapWater(x, y) > z - .25f || (len(V2{x, y}) < 330 && w.waterAt({x, y, z + .1f}).z > z - .3f); }
static bool ortRunde(const Game& g, int region, uint32_t saat, V3& out) { // eine Runde: sechs brauchbare Flecken suchen, nur den besten genau pruefen (10 bis 50 ms, weil dort das Land gepflanzt wird)
	if (region < 0 || region >= int(kLands)) return false; const World& w = g.world; Rng r(saat * 2654435761u + uint32_t(region) * 977u + 5u); struct Fleck { V3 p; float s; }; std::vector<Fleck> F; const std::vector<Stueck>& S = stuecke(w)[size_t(region)]; if (S.empty()) return false;
	const auto taugt = [&](V2 q, float& weg) { // billige Pruefungen: neben einem Weg, eben, trocken, kein Platz, kein Bau
		if (int(landAt(q.x, q.y)) != region || !inLand(q.x, q.y, 45) || Terrain::inVolume(q.x, q.y) || bergKasten(q.x, q.y) || (!region && len(q) < 62)) return false;
		V2 bei; weg = zumWeg(w, q, bei); if (weg < 7 || weg > 60) return false; const float z = mapGround(q.x, q.y); const V3 p{q.x, q.y, z};
		bool ok = true; for (int i = 0; i < 12 && ok; ++i) { const float b = kTau * float(i) / 8, m = i < 8 ? 2.6f : 1.2f; const V2 e = q + V2{std::cos(b), std::sin(b)} * m; ok = std::fabs(mapGround(e.x, e.y) - mapGround(q.x, q.y)) < m * .26f; } if (!ok || nass(w, q.x, q.y, z)) return false;
		for (int i = 0; i < 9 && ok; ++i) { const float b = kTau * float(i) / 8, m = i < 8 ? 3.f : 0.f; const V2 e = q + V2{std::cos(b), std::sin(b)} * m; ok = !nass(w, e.x, e.y, z) && lavaAt(e.x, e.y) < z - 2 && glutAt(e.x, e.y) < .02f && dornAt(e.x, e.y) < .02f && scherbAt(e.x, e.y) < .02f && spaltAt(e.x, e.y) < .02f; } if (!ok) return false;
		for (const LandSite& s : landSites()) if (len(q - s.p) < s.r + 7) ok = false; if (!ok || lotSite(Realm::Valley, q.x, q.y, 6) || arenaSite(w.terrain, q.x, q.y, 5) || torSite(q.x, q.y, 6) || turmSite(q.x, q.y, 10)) return false; for (int b = 0; b < kSterne; ++b) ok = ok && len(q - sternDef(b).beet) > 8; for (const Place& o : w.places) if (o.kind != PlaceKind::View && distXY(o.p, p) < 14 && std::fabs(o.p.z - z) < 9) ok = false; if (!ok) return false;
		{ const float d = len(q - bei); float vor = mapGround(bei.x, bei.y); for (float s = 1.5f; s < d && ok; s += 1.5f) { const V2 e = mix(bei, q, s / d); const float h = mapGround(e.x, e.y); ok = std::fabs(h - vor) < 1.6f && mapWater(e.x, e.y) < h + .6f && lavaAt(e.x, e.y) < h; vor = h; } if (!ok) return false; } // vom Weg her zu Fuss zu erreichen
		return true;
	};
	const auto offen = [&](V3& p) { if (nightBarred(p) || g.refuge(p) > .02f || g.annexAt(p) >= 0) return false; const RayHit hit = w.col.ray(p + V3{0, 0, 50}, {0, 0, -1}, 52); if (!hit.hit || std::fabs(hit.p.z - p.z) > .5f) return false; p.z = hit.p.z; /* am Rand des Tals weicht die Karte bis zu einem halben Meter vom Boden ab */ std::vector<Contact> c; w.col.capsule(p + V3{0, 0, 1.7f}, p + V3{0, 0, 1.8f}, 1.15f, c); if (!c.empty() || w.shelter(p + V3{0, 0, .4f}, true) > .5f) return false; if (!region) for (const Inst& i : w.inst) if (i.proto < 14 && std::fabs(i.x.p.x - p.x) < 3 && std::fabs(i.x.p.y - p.y) < 3 && std::fabs(i.x.p.z - p.z) < 6 && distXY(i.x.p, p) < 2.4f) return false; return true; };
	const auto frei = [&](V3& p) { // teuer, weil es das Land dort erst pflanzt: darum nur fuer die Besten. Steht etwas im Weg, einige Schritte daneben. Freier Himmel, keine Pflanze, kein Stein, keine Wand
		if (!region) return offen(p); const int ix = int((p.x + kLandHalf) / kLandTile), iy = int((p.y + kLandHalf) / kLandTile); std::vector<Plant> gross, klein; plantTile(ix, iy, gross, klein);
		for (int i = 0; i < 25; ++i) { const V2 q = p.xy() + V2{std::cos(float(i) * 2.4f), std::sin(float(i) * 2.4f)} * (1.9f * std::sqrt(float(i))); if (int((q.x + kLandHalf) / kLandTile) != ix || int((q.y + kLandHalf) / kLandTile) != iy) continue; bool ok = true; for (const Plant& t : gross) if (len(t.p.xy() - q) < 1.5f + (plantKinds()[t.kind].stem > 0 ? .7f : plantKinds()[t.kind].r * .8f) * t.scale) { ok = false; break; } float weg; V3 da{q.x, q.y, mapGround(q.x, q.y)}; if (ok && (!i || taugt(q, weg)) && offen(da)) { p = da; return true; } } return false;
	};
	for (int n = 0; n < 700 && F.size() < 6; ++n) { // gleich neben einem Weg des Gebiets: zufaellige Stellen im Land laegen meist zu weit weg
		const float wo = r.f() * S.back().bis; const Stueck& st = *std::lower_bound(S.begin(), S.end(), wo, [](const Stueck& a, float v) { return a.bis < v; }); const float l = st.bis - wo, seit = r.range(8, 46) * (r.f() < .5f ? -1.f : 1.f); const V2 lauf = (st.b - st.a) * (1 / std::max(.01f, len(st.b - st.a))), q = st.b - lauf * l + V2{-lauf.y, lauf.x} * seit; float weg; if (!taugt(q, weg)) continue; const float z = mapGround(q.x, q.y); const V3 p{q.x, q.y, z};
		// Je mehr es ringsum zu erkennen gibt, desto lieber: Wasser, ein Platz, eine Wegbiegung, bewegtes Gelaende
		float lo = 1e9f, hi = -1e9f; int see = 0; for (int i = 0; i < 48; ++i) { const float b = kTau * float(i) / 16, m = 18.f + 18.f * float(i / 16); const V2 e = q + V2{std::cos(b), std::sin(b)} * m; const float h = mapGround(e.x, e.y); lo = std::min(lo, h); hi = std::max(hi, h); see += mapWater(e.x, e.y) > h; }
		float s = 1.2f * sat(float(see) / 8) + smooth(3, 14, hi - lo) + .7f * (1 - smooth(20, 50, weg)); for (const LandSite& o : landSites()) if (const float d = len(q - o.p); d < 85) s += (*o.kind == 'd' ? 1.f : .7f) * (1 - smooth(45, 85, d)); if (!region) for (const Place& o : w.places) if (o.kind == PlaceKind::Building && distXY(o.p, p) < 60) { s += .5f; break; }
		F.push_back({p, s});
	}
	if (F.empty()) return false; Fleck f = *std::max_element(F.begin(), F.end(), [](const Fleck& x, const Fleck& y) { return x.s < y.s; }); if (!frei(f.p)) return false; out = f.p; return true;
}
bool schatzOrt(const Game& g, int region, uint32_t saat, V3& p) { for (uint32_t i = 0; i < 40; ++i) if (ortRunde(g, region, saat + i * 7349u, p)) return true; return false; }
static bool roh(const Rolle& r) { return r.k.stand == Truhe::Offen; } // gefallen, aber der Ort steht noch nicht fest: er wird ueber einige Schritte gesucht, damit das Bild nicht stockt

// ------------------------------------------------------------------ Karten
float schatzWert(bool gross) { return gross ? 34.f : 10.f; }
double schatzFunken(const Schatzkarte& k) { return std::floor(4 * double(schatzWert(k.gross)) * double(growth(float(k.stufe)))); }
float truheHub(const Schatzkarte& k) { return k.stand == Truhe::Tief ? 0 : k.stand == Truhe::Offen || k.t < 0 ? 1 : sat(k.t / kTruheHebt); }
float truheDeckel(const Schatzkarte& k) { return k.stand == Truhe::Offen ? sat(k.t / kTruheAuf) : 0; }
Schatzkarte* Schaetze::find(int id) { for (Schatzkarte& k : alle) if (k.id == id) return &k; return nullptr; }
int Schaetze::klein() const { int n = 0; for (const Schatzkarte& k : alle) n += !k.gross && k.stand != Truhe::Offen; for (const Rolle& r : rollen) n += !r.k.gross; return n; }
static Schatzkarte leeres(Schaetze& S, const Game& g, int region, int stufe, bool gross) {
	Schatzkarte k; const auto belegt = [&](int id) { for (const Rolle& r : S.rollen) if (r.k.id == id) return true; return S.find(id) != nullptr; }; k.id = S.naechste; while (belegt(k.id)) k.id = k.id % 250 + 1; S.naechste = k.id % 250 + 1; k.region = std::clamp(region, 0, int(kLands) - 1); const RegionDef& R = regions()[size_t(k.region)]; k.stufe = std::clamp(stufe, R.lo, R.hi); k.gross = gross; k.saat = (S.wurf.next() ^ uint32_t(int64_t(g.time * 60)) * 2654435761u) & 0xffffffu; if (gross) k.hat = 0; return k;
}
Schatzkarte Schaetze::zeichne(Game& g, int region, int stufe, bool gross) {
	Schatzkarte k = leeres(*this, g, region, stufe, gross); for (int n = 0; n < 6; ++n) if (schatzOrt(g, k.region, k.saat, k.p)) return k; else k.saat = (wurf.next() ^ uint32_t(int64_t(g.time * 60)) * 2654435761u) & 0xffffffu; k.id = 0; return k;
}
void Schaetze::fund(Game& g, const Spoils& s) { // je Beute einmal: die Wahrscheinlichkeit sammelt sich an, darum gibt es keine Pechstraehne
	if (!g.authority || s.id == "schatz") return; static const float chance[] = {.010f, .05f, .22f, .30f, .45f, .16f}; const int hier = regionAt(s.at); // auch hinter den Portalen findet man Karten: sie zeigen das Land draussen
	float topf = std::min(1.f, g.f.get("schatz.topf") + chance[std::min<size_t>(size_t(s.from), 5)] * wurf.range(.6f, 1.4f) * (g.f.has("schatz.erste") ? 1.f : 5.f)); if (topf < 1) { g.f.set("schatz.topf", topf); return; }
	bool gross = false; int region = -1; if (s.level >= 20 && s.from != Source::Foe && wurf.f() < .45f) { std::vector<int> o; for (int i = int(Land::Dorn); i <= int(Land::Uhr); ++i) { bool da = false; for (size_t n = 0; n < funde().size(); ++n) da = da || (funde()[n].gross && funde()[n].region == i && fundDa(g.f, int(n))); for (const Schatzkarte& k : alle) da = da || (k.gross && k.region == i && k.hat == 15); for (const Rolle& r : rollen) da = da || (r.k.gross && r.k.region == i); if (!da && regionOpen(g.f, i) && regions()[size_t(i)].lo <= s.level + 4) o.push_back(i); } for (int i : o) if (i == hier && wurf.f() < .7f) region = i; if (region < 0 && !o.empty()) region = o[size_t(wurf.next() >> 8) % o.size()]; gross = region >= 0; }
	if (!gross) { if (klein() >= kSchatzPlatz) { g.f.set("schatz.topf", 1); return; } region = gebietFuer(g, hier, s.level, wurf); }
	Schatzkarte k; if (gross) for (const Schatzkarte& q : alle) if (q.gross && q.region == region) k = q; const bool neu = !k.id; if (neu) k = leeres(*this, g, region, s.level, gross); if (gross) { std::vector<int> f; for (int i = 0; i < kFetzen; ++i) if (!(k.hat >> i & 1)) f.push_back(i); k.hat = uint8_t(1 << f[size_t(wurf.next() >> 8) % f.size()]); } g.f.set("schatz.topf", 0); g.f.set("schatz.erste", 1); if (!neu) { lege(g, k, s.at); return; } Rolle r; k.stand = Truhe::Offen; r.k = k; r.at = s.at; rollen.push_back(r);
}
void Schaetze::lege(Game& g, Schatzkarte k, V3 at) { Rolle r; const float a = wurf.range(0, kTau); V3 q = at + yawDir(a) * 1.5f; const float z = bodenBei(g.world, q + V3{0, 0, 1.5f}); if (z < at.z - 3) q = at; else q.z = z; r.k = k; r.at = q; rollen.push_back(r); if (rollen.size() > 6) { const Rolle o = rollen.front(); rollen.erase(rollen.begin()); nimm(g, o.k, -1); } g.emit(EvKind::Effect, -1, q + V3{0, 0, .4f}, "schatz.faellt", "", k.gross ? 1.f : 0.f); }
void Schaetze::nimm(Game& g, Schatzkarte k, int pl) {
	const V3 at = pl >= 0 ? g.players[size_t(pl)].m.p + V3{0, 0, 1.1f} : k.p; g.emit(EvKind::Effect, -1, at, "schatz.nimm", std::to_string(pl), k.gross ? 1.f : 0.f); if (k.gross) for (Schatzkarte& q : alle) if (q.gross && q.region == k.region) { q.hat |= k.hat; int n = 0; for (int i = 0; i < kFetzen; ++i) n += q.hat >> i & 1; if (n < kFetzen) g.emit(EvKind::Step, -1, at, "Noch ein Fetzen", std::to_string(n) + " von 4 Teilen passen zusammen. " + schatzTitel(q) + " wächst."); else g.emit(EvKind::Step, -1, at, schatzTitel(q), "Der letzte Fetzen passt. Jetzt sieht man das Kreuz und alles, was darum herum liegt."); return; }
	alle.push_back(k); g.emit(EvKind::Step, -1, at, k.gross ? "Ein Fetzen einer grossen Karte" : "Eine Schatzkarte", k.gross ? "Ein Viertel davon, sauber gerissen. Drei weitere müssen irgendwo in fernen Ländern liegen." : "Jemand hat eine Gegend gezeichnet und ein Kreuz gemacht. Schlag das Buch bei den Schätzen auf und such, was du wiedererkennst.");
}

// ------------------------------------------------------------------ Am Kreuz
void Schaetze::hoch(Game& g, Schatzkarte& k) { k.grab = 1; k.t = 0; const bool w = k.waechter() && !g.peaceful; k.stand = w ? Truhe::Wacht : Truhe::Frei; k.gerufen = false; g.emit(EvKind::Effect, -1, k.p, "schatz.hebt", std::to_string(k.id), k.gross ? 1.f : 0.f); }
void Schaetze::ruf(Game& g, Schatzkarte& k) { // zwei oder drei, beim grossen Schatz vier und einer davon gezeichnet
	const int reg = k.region, n = k.gross ? 5 : 3; int da = 0; for (int i = 0; i < n; ++i) { const MobKind a = nightOf(reg, i == n - 1 ? 1 : 0), m = a == MobKind::Count ? MobKind(i % 3 == 2 ? int(MobKind::Moth) : int(MobKind::Soot)) : a; V3 q; if (!g.mobSpot(k.p, 3.4f, 7.5f, q)) continue; Mob* b = g.spawnMob(m, q); if (!b) break; b->mal = uint8_t(b->mal | kMalSchatz | (k.gross && i == 0 ? kMalGross : 0)); b->lvl = uint8_t(k.stufe); b->hp = b->full(); b->home = q; b->cool = .8f + .3f * float(i); ++da; g.emit(EvKind::Effect, -1, q, "schatz.erwacht", std::to_string(i), k.gross ? 1.f : 0.f, norm(flat(q - k.p))); }
	k.gerufen = true; if (!da) { k.stand = Truhe::Frei; return; } if (k.t < kTruheHebt + 1) g.emit(EvKind::Toast, -1, k.p, k.gross ? "Fünf Hüter der Truhe steigen aus der Erde. Einer davon ist sehr gross." : "Etwas hat auf der Truhe geschlafen. Jetzt nicht mehr.");
}
void Schaetze::auf(Game& g, Schatzkarte& k, int pl) {
	k.stand = Truhe::Offen; k.t = 0; g.f.add("schatz.zahl", 1); const V3 at = k.p + V3{0, 0, .8f}; std::vector<int> neu; for (size_t i = 0; i < funde().size(); ++i) if (funde()[i].region == k.region && funde()[i].gross == k.gross && !fundDa(g.f, int(i))) neu.push_back(int(i)); if (!neu.empty()) k.fund = neu[k.saat / 7 % neu.size()]; int satz = -1; for (size_t s = 0; s < fundSaetze().size(); ++s) if (fundSaetze()[s].region == k.region) satz = int(s); const bool voll = satzVoll(g.f, satz);
	if (k.fund >= 0) { const FundDef& F = funde()[size_t(k.fund)]; g.f.set(std::string("schatz.fund.") + F.id, 1); std::string t = F.text; const auto prozent = [](float v) { char b[24]; std::snprintf(b, sizeof b, "%.1f", double(v * 100)); std::string o = b; if (o.size() > 2 && o.compare(o.size() - 2, 2, ".0") == 0) o.resize(o.size() - 2); else for (char& c : o) if (c == '.') c = ','; return o + " Prozent"; }; if (F.gross) t += std::string(" Bleibt bei euch: ") + boonName(F.b) + " +" + prozent(F.k) + "."; else if (!voll && satzVoll(g.f, satz)) { const SatzDef& S = fundSaetze()[size_t(satz)]; t += std::string(" «") + S.name + "» ist vollständig: " + boonName(S.b) + " +" + prozent(S.k) + ", für immer."; } g.emit(EvKind::Step, -1, k.p, F.name, t); }
	g.emit(EvKind::Effect, -1, at, "schatz.auf", k.fund >= 0 ? funde()[size_t(k.fund)].id : "", k.gross ? 1.f : 0.f, yawDir(float(k.saat % 628) * .01f)); (void)pl;
	for (int i = 0; i < int(g.players.size()); ++i) { const Player& P = g.players[size_t(i)]; const int L = g.mod.rpg.level(g, i); if (!P.used || L <= 0 || dist(P.m.p, k.p) > 80) continue; g.mod.rpg.gain(g, i, foeXp(k.stufe) * schatzWert(k.gross) * .5f * xpGap(float(k.stufe - L)), float(schatzFunken(k)), k.p); }
	Spoils s; s.from = Source::Chest; s.id = "schatz"; s.level = k.stufe; s.rank = k.gross ? 3 : 1; s.at = at; g.mod.tasche.spoils(g, s); if (k.gross) { s.from = Source::Marked; g.mod.tasche.spoils(g, s); }
}
void Schaetze::tick(Game& g, float dt) {
	for (Schatzkarte& k : alle) { const float vor = k.t; k.t += dt; if (k.stand != Truhe::Tief && vor <= kTruheHebt * .5f && k.t > kTruheHebt * .5f) g.touchBoxes(); if (k.eifer > 0) k.wild += dt / kStichZeit; else k.wild = 0; k.eifer = std::max(0.f, k.eifer - dt); } for (Rolle& r : rollen) r.t += dt; if (!g.authority) return;
	for (size_t i = 0; i < rollen.size(); ++i) if (roh(rollen[i])) { Rolle r = rollen[i]; r.k.stand = Truhe::Tief; if (ortRunde(g, r.k.region, r.k.saat, r.k.p)) { rollen.erase(rollen.begin() + ptrdiff_t(i)); lege(g, r.k, r.at); } else { rollen[i].k.saat = (r.k.saat * 1664525u + 1013904223u) & 0xffffffu; if (r.t > 30) rollen.erase(rollen.begin() + ptrdiff_t(i)); } break; }
	for (size_t i = 0; i < rollen.size();) { const Rolle& r = rollen[i]; if (roh(r)) { ++i; continue; } int wer = -1; bool nah = false; for (int p = 0; p < int(g.players.size()); ++p) { const Player& P = g.players[size_t(p)]; if (!P.used) continue; const float d = dist(P.m.p, r.at); nah = nah || d < 90; if (r.t > .9f && d < 1.7f && P.fight.down <= 0 && wer < 0) wer = p; } if (wer < 0 && nah && r.t < 240) { ++i; continue; } const Schatzkarte k = r.k; rollen.erase(rollen.begin() + ptrdiff_t(i)); nimm(g, k, wer); } // was liegen bleibt, geht nicht verloren
	for (size_t i = 0; i < alle.size();) { Schatzkarte& k = alle[i]; if (k.stand == Truhe::Offen && k.t > kTruheBleibt) { g.emit(EvKind::Effect, -1, k.p, "schatz.geht", "", k.gross ? 1.f : 0.f); alle.erase(alle.begin() + ptrdiff_t(i)); g.touchBoxes(); continue; } ++i;
		if (k.stand != Truhe::Wacht) continue; float nah = 1e9f; for (const Player& P : g.players) if (P.used && P.fight.down <= 0) nah = std::min(nah, dist(P.m.p, k.p)); const auto seine = [&](const Mob& b) { return (b.mal & kMalSchatz) && distXY(b.home, k.p) < 12; };
		if (!k.gerufen) { if (k.t > kTruheHebt * .55f && nah < 32) ruf(g, k); continue; } if (nah > 75 || g.peaceful) { std::erase_if(g.mobs, seine); k.gerufen = false; if (g.peaceful) k.stand = Truhe::Frei; continue; } int da = 0; for (const Mob& b : g.mobs) da += seine(b) && b.st != MobSt::Fade; if (!da) { k.stand = Truhe::Frei; g.emit(EvKind::Effect, -1, k.p + V3{0, 0, .6f}, "schatz.frei", "", k.gross ? 1.f : 0.f); g.emit(EvKind::Toast, -1, k.p, "Es ist wieder still. Die Truhe gibt nach."); } }
	if ((sucht -= dt) > 0) return; sucht = 2; for (Schatzkarte& k : alle) if (k.stand == Truhe::Tief && k.grab <= 0 && k.region == 0 && g.annexAt(k.p) >= 0) { for (int n = 1; n < 20; ++n) if (V3 p; schatzOrt(g, 0, k.saat + uint32_t(n), p) && g.annexAt(p) < 0) { k.p = p; k.saat += uint32_t(n); break; } } // jemand hat darauf gebaut: das Blatt zeigt jetzt einen anderen Fleck
}
void Schaetze::interacts(const Game& g, int pl, const ModAdd& add) const {
	const V3 at = g.players[size_t(pl)].m.p; for (const Schatzkarte& k : alle) { if (!k.ganz() || dist(at, k.p) > 7) continue; if (k.stand == Truhe::Tief) add(kenn("graben", k.id), k.grab > 0 ? "Weitergraben" : "Graben", k.p + V3{0, 0, .45f}, kGrabWeit - .2f, true, .7f, nullptr); else if (k.stand != Truhe::Offen && k.t > kTruheHebt * .9f) add(kenn("auf", k.id), "Truhe öffnen", k.p + V3{0, 0, .8f}, 2.4f, false, .9f, k.stand == Truhe::Wacht ? "Die Ketten halten, solange ihre Wächter wach sind." : nullptr); }
}
bool Schaetze::use(Game& g, int pl, const std::string& id, int, V3, bool& ok) {
	if (id.rfind("schatz.", 0) != 0) return false; ok = false; if (const Schatzkarte* k = find(nummer(id, "graben"))) { ok = k->stand == Truhe::Tief && k->ganz(); return true; } if (Schatzkarte* k = find(nummer(id, "auf"))) { if (k->stand != Truhe::Frei) return true; ok = true; if (g.authority) auf(g, *k, pl); } return true;
}
bool Schaetze::hold(Game& g, int pl, const std::string& id, float dt) {
	Schatzkarte* k = find(nummer(id, "graben")); if (!k || k->stand != Truhe::Tief || !k->ganz()) return false; Player& P = g.players[size_t(pl)]; if (P.fight.down > 0 || P.fight.busy() || !P.m.grounded() || distXY(P.m.p, k->p) > kGrabWeit || std::fabs(P.m.p.z - k->p.z) > 1.6f) return false;
	const float weg = distXY(P.m.p, k->p), soll = yawOf(k->p - P.m.p); if (weg > .3f) P.m.yaw = wrapPi(P.m.yaw + wrapPi(soll - P.m.yaw) * (1 - std::exp(-9 * dt))); if (len(flat(P.m.v)) > 1.2f) return true; /* wer laeuft, graebt nicht */ { const V3 ab = weg > .15f ? norm(flat(P.m.p - k->p)) : yawDir(P.m.yaw) * -1.f; const V3 ziel = k->p + ab * .82f, d = flat(ziel - P.m.p) * (1 - std::exp(-5 * dt)); if (len(flat(ziel - P.m.p)) > .04f) { P.m.p += d; P.m.p.z += mapGround(P.m.p.x, P.m.p.y) - mapGround(P.m.p.x - d.x, P.m.p.y - d.y); } } /* einen Schritt an den Rand */ k->eifer = .2f;
	if (!g.authority) return true; k->grab += dt / kGrabZeit * (k->gross ? .75f : 1.f); if (k->grab >= 1) { hoch(g, *k); return false; } return true;
}
void Schaetze::boxes(const Game&, std::vector<DynBox>& out) const { for (const Schatzkarte& k : alle) if (k.stand != Truhe::Tief && k.t > kTruheHebt * .5f) { const float s = k.gross ? 1.32f : 1.f; DynBox b; b.c = k.p + V3{0, 0, .36f * s}; b.h = {.36f * s, .56f * s, .38f * s}; b.q = qYaw(float(k.saat % 628) * .01f); out.push_back(b); } }
float Schaetze::heldShare(const Game&, const std::string& id) const { const Schatzkarte* k = find(nummer(id, "graben")); return k ? k->grab : -1; }
bool Schaetze::kauf(Game& g, int pl, V3 laden, int stufe) { if (klein() >= kSchatzPlatz) return false; const Schatzkarte k = zeichne(g, gebietFuer(g, regionAt(laden), stufe, wurf), stufe, false); if (!k.id) return false; g.f.set("schatz.erste", 1); nimm(g, k, pl); return true; }
bool Schaetze::order(Game& g, int pl, const std::string& c, int n, V3, float) { if (c != "weg" || !g.authority) return false; for (size_t i = 0; i < alle.size(); ++i) if (alle[i].id == n && alle[i].stand == Truhe::Tief) { g.emit(EvKind::Toast, pl, alle[i].p, "Das Blatt fliegt davon. Vielleicht findet es jemand anders."); alle.erase(alle.begin() + ptrdiff_t(i)); return true; } return false; }

// ------------------------------------------------------------------ Spielstand und Netz
static void zeile(ModLines& l, const char* w, const Schatzkarte& k) { std::string z; LineOut o{z}; o.s(w).n(k.id).n(k.region).n(k.stufe).n(k.gross).n(k.hat).n(double(k.saat)).n(int(k.stand)).n(k.grab).v(k.p).n(k.fund); l.push_back(std::move(z)); }
void Schaetze::save(ModLines& l, bool) const { for (const Schatzkarte& k : alle) zeile(l, "karte", k); for (const Rolle& r : rollen) if (!roh(r)) { zeile(l, "rolle", r.k); std::string& z = l.back(); LineOut o{z}; o.v(r.at); } }
bool Schaetze::read(const ModLines& l, int) {
	for (const std::string& z : l) { LineIn r{z}; const std::string w = r.word(); if (w != "karte" && w != "rolle") { if (w.empty()) return false; continue; } Schatzkarte k; k.id = r.whole(1, 250); k.region = r.whole(0, int(kLands) - 1); k.stufe = r.whole(1, 130); k.gross = r.whole(0, 1); k.hat = uint8_t(r.whole(1, 15)); k.saat = uint32_t(r.whole(0, 0xffffff)); k.stand = Truhe(r.whole(0, 3)); k.grab = sat(r.f()); k.p = r.v(); k.fund = r.whole(-1, 200); if (w == "rolle") { Rolle q; q.k = k; q.at = r.v(); if (!r.ok || r.more() || rollen.size() > 8) return false; rollen.push_back(q); continue; } if (!r.ok || r.more() || find(k.id) || alle.size() > 12) return false; if (k.fund >= int(funde().size())) k.fund = -1; k.t = 60; if (k.stand == Truhe::Offen) k.t = kTruheBleibt - 2; alle.push_back(k); }
	for (const Schatzkarte& k : alle) naechste = std::max(naechste, k.id % 250 + 1); for (const Rolle& q : rollen) naechste = std::max(naechste, q.k.id % 250 + 1); uint32_t h = 4711; for (const Schatzkarte& k : alle) h = h * 31 + k.saat; wurf = Rng(h); return true;
}
uint64_t Schaetze::sig() const { uint64_t h = 14695981039346656037ull; const auto m = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; }; if (alle.empty() && rollen.empty()) return 0; for (const Schatzkarte& k : alle) { m(uint64_t(k.id)); m(k.saat); m(uint64_t(k.stand)); m(k.hat); } for (const Rolle& r : rollen) if (!roh(r)) { m(uint64_t(r.k.id) + 1000); m(r.k.saat); } return h; }
void Schaetze::loaded(Game& g, bool) { g.touchBoxes(); }
void Schaetze::take(Schaetze& neu) { for (Schatzkarte& k : neu.alle) if (const Schatzkarte* o = find(k.id); o && o->saat == k.saat) { k.t = o->stand == k.stand ? o->t : k.stand == Truhe::Frei && o->stand == Truhe::Wacht ? o->t : 0; k.eifer = o->eifer; k.wild = o->wild; } for (Rolle& r : neu.rollen) for (const Rolle& o : rollen) if (o.k.id == r.k.id && o.k.saat == r.k.saat) r.t = o.t; alle = std::move(neu.alle); /* der Quader der Truhe folgt beim naechsten Takt */ rollen = std::move(neu.rollen); naechste = neu.naechste; }
bool Schaetze::put(const Game& g, int pl, int part, std::string& out) const { // nur das Loch, an dem gerade gegraben wird
	if (part > 0) return false; wire::Out o; int n = 0; std::string b; for (const Schatzkarte& k : alle) if (k.stand == Truhe::Tief && k.eifer > 0 && n < 8 && dist(k.p, g.players[size_t(pl)].m.p) < 90) { wire::Out q; q.u8(k.id).u8(int(k.grab * 250)); b += q.b; ++n; } if (!n) return false; o.u8(n); out = std::move(o.b) + b; return true;
}
bool Schaetze::get(Game&, int part, const std::string& b) { if (part != 0) return false; wire::In r{b}; const int n = r.u8(); if (!r.ok || n > 8) return false; std::vector<std::pair<int, float>> v; for (int i = 0; i < n; ++i) { const int id = r.u8(), g = r.u8(); if (g > 250) return false; v.push_back({id, float(g) / 250}); } if (!r.end()) return false; for (const auto& [id, g] : v) if (Schatzkarte* k = find(id); k && k->stand == Truhe::Tief) { k->grab = g; k->eifer = std::max(k->eifer, .3f); } return true; }
} // namespace aether
