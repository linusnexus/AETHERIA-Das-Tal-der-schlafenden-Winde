// Schmiede: harte und gewachsene Teile der Ruestungen. Was am Koerper anliegt, geht als Bahn durch WearKit::lay (platte), alles Freistehende entsteht hier.
// Orte in xf, Laengen in m. Mit zwei = true entsteht jedes Stueck auch gespiegelt: beschrieben wird immer die linke Seite (y < 0).
#pragma once
#include "Armory.h"
#include "Pieces.h"

namespace aether {
// Reihenfolge wie in Web/bild/haut/ruestung.glsl: SkinPart::look = 64 + Ore + 32 * Gait. Tuch: Oberflaeche aus kleid.glsl
enum class Ore : uint8_t { Blech /* 0 geschmiedet, 1 geschliffen, 2 poliert, 3 angelaufen, 4 geschwaerzt, 5 Goldrand mit ruhigem Glimmen, 6 Edelrand mit wanderndem Licht */, Leder /* 0 glatt, 1 rau, 2 rissig */, Stein /* 0 Granit, 1 Schiefer, 2 bemoost */, Holz /* 0 roh, 1 geoelt */, Horn /* 0 Geweih, 1 Knochen, 2 Dorn */, Glas /* 0 klar, 1 rauchig, 2 milchig, 3 Eis */, Feder /* 0 matt, 1 Metall, 2 Glanz */, Muschel /* 0 Kamm, 1 Napf, 2 Perlmutt, 3 Krebs */, Halm /* 0 Stroh, 1 Bast, 2 Gras */, Blatt /* 0 Blatt, 1 Bluete, 2 welk */, Glut /* Einlage: 0 stumpf, 1 leuchtet */, Gewebt /* Perlmutt mit Lichtfaeden */, Schlacke /* 1: Glut in den Rissen */, Stick /* gestickt: 0 Garn, 1 Gold, 2 Silber */, Falter /* 1 Fenster */, Flaum, Tuch };
enum class Gait : uint8_t { Fest, RadX /* dreht um +X, key = Hoehe der Achse / 2.55 */, RadZ /* dreht um +Z, key = Achse auf X + .5 */, Schweben /* key = Takt */, Wehen /* key = Ausschlag */, Schlag /* key = Ausschlag */ };
enum Rune : uint8_t { mGlatt, mZweige, mRanken, mFeder, mSchuppen, mWellen, mRauten, mStrahlen, mDornen, mStunden, mWaben, mBlitze, mKannelur, mSterne, mGewebe, mZeichen };
struct Ware { // Werkstoff eines Teils
	Ore o = Ore::Blech; Col c = hex(0x8d949a); uint8_t art = 0, mus = 0 /* Rune */; Gait gait = Gait::Fest; float key = 0; Cloth t /* nur Ore::Tuch */;
	Ware in(Col k) const { Ware q = *this; q.c = k; q.t.c = k; return q; } Ware dim(float s) const { return in(tone(c, s)); } Ware rune(int m) const { Ware q = *this; q.mus = uint8_t(m); return q; } Ware go(Gait g, float k = 1) const { Ware q = *this; q.gait = g; q.key = k; return q; }
	uint8_t look() const { return o == Ore::Tuch ? 0 : uint8_t(64 + int(o) + 32 * int(gait)); } Cloth cloth(float thick = .0032f) const; // fuer Bahnen und Baender
};
inline Ware ware(const Cloth& t) { Ware q; q.o = Ore::Tuch; q.c = t.c; q.t = t; return q; }
using Flaeche = std::function<V3(float s, float t)>; using Fn1 = std::function<float(float t)>; using Farbe = std::function<Col(float s, float t, Col c)>;
inline Fn1 spitz(float r0, float r1 = 0, float hoch = 1) { return [=](float t) { return mix(r0, r1, std::pow(t, hoch)); }; }
inline Fn1 blatt(float w, float peak = .4f, float tip = 1.f) { return [=](float t) { return w * (t < peak ? .22f + .78f * std::sin(t / peak * kPi * .5f) : std::pow(std::max(0.f, std::cos((t - peak) / (1 - peak) * kPi * .5f)), tip)); }; }

struct Blech { bool ring = false /* s laeuft rundum */, facet = false; float rand = 0 /* Halbmesser des Randwulsts */; uint8_t seiten = 15 /* 1 s0, 2 s1, 4 t0, 8 t1 */; Ware randW; Farbe farbe; float schmutz = .25f /* zum Rand hin dunkler */; V2 uv{0, 0} /* Muschel: Rippen je Breite in x */; };
struct Schmied {
	WearKit& w; const WearArgs& a; const int r /* Seltenheit 0..5 */, lod; const float S; bool zwei = false, steckt = false /* horn: der Anfang sitzt in einem anderen Teil, ohne Deckel */; Xf xf; Bind k; std::function<Bind(V3)> flow /* statt k je Ecke, Ort in Koerperlage */; Rng rng; size_t made = 0;
	Schmied(WearKit& kit, const WearArgs& args);
	V3 ort(BodyBone b) const { return w.joint(b); } int seg(int n, int least = 3) const; // Teilung nach Stufe und Dichte
	Schmied& an(BodyBone b) { xf = {}; k = solid(int(b)); flow = {}; return *this; } Schmied& an(const Bind& b) { xf = {}; k = b; flow = {}; return *this; } Schmied& an(const Pin& p) { xf = p.frame(); k = p.k; flow = {}; return *this; } Schmied& bei(V3 p, Quat q = {}) { xf = {p, q}; return *this; }
	bool ab(int from) const { return r >= from; }
	// Raender und Einlagen wachsen mit der Seltenheit: roher Stahl, Eisen, Metall des Satzes, poliert, Gold, Himmelsgewebt
	Ware zier(Col fein) const; Ware einlage(Col licht) const { Ware q; q.o = Ore::Glut; q.c = r >= 3 ? licht : tone(licht, .45f); q.art = r >= 3; return q; }

	void platte(Panel p, const Ware& m, float rand = 0, const Ware& z = {});                                // Bahn am Koerper in diesem Werkstoff, Rand als Band
	void beide(const std::function<Panel(int seite)>& p, const Ware& m, float rand = 0, const Ware& z = {}) { for (int s = 0; s < 2; ++s) platte(p(s), m, rand, z); }
	void leiste(Chart c, const std::vector<V2>& way, float rad, const Ware& m, int n = 0, bool zu = false, float flach = .7f, float off = 0); // Wulst auf einer Karte
	void blech(int nu, int nv, const Flaeche& f, V3 raus, const Ware& m, const Blech& e = {});
	void horn(const std::vector<V3>& way, const Fn1& rad, const Ware& m, int sg = 6, int n = 0, bool zu = false, float flach = 1, V3 up = {0, 0, 1}, const Farbe& f = {});
	void horn_(const std::vector<V3>& way, const Fn1& rad, const Ware& m, int sg, int n, bool zu, float flach, V3 up, const Farbe& f);
	void klinge(const std::vector<V3>& way, V3 face, const Fn1& halb, float dick, const Ware& m, bool weich = false, int n = 6, const Farbe& f = {}, float biegung = 0); // Feder, Blatt, Scherbe, Sichel. Farbe: s -1..1 quer
	void reif(const Xf& at, float R, float rad, const Ware& m, int sg = 24, float a0 = 0, float a1 = kTau, float flach = 1, int seiten = 4);  // in der XY-Ebene von at
	void dreh(const Xf& at, const std::vector<V2>& prof /* r, z */, int sg, const Ware& m, bool facet = false, const Farbe& f = {});       // Drehkoerper um +Z
	void kristall(const Xf& at, float r0, float len, const Ware& m, int seiten = 6, float spitze = .3f, float schmal = .85f, V2 schief = {0, 0}); // waechst nach +Z
	void fels(const Xf& at, V3 halb, const Ware& m, uint32_t seed, int sg = 9, const Farbe& f = {});
	void quader(const Xf& at, V3 halb, float fase, const Ware& m, float oben = 1);
	void stein(const Pin& p, float rad, const Ware& m, V2 q = {1, 1}, int sg = 7); void niet(const Pin& p, float rad, const Ware& m) { if (!lod) stein(p, rad, m, {1, 1}, 5); }
	void pelz(const std::vector<V3>& way, const std::vector<V3>& raus, float len, float breit, const Ware& m, int n, float fall = .5f, const Farbe& f = {}); // Zotten in Reihe
private:
	struct Stk { std::vector<SkinVertex> v; std::vector<uint32_t> i; }; uint32_t ecke(Stk& q, const Ware& m, V3 p, V3 n, float u, float v, Col c) const; void fertig(Stk& q, const Ware& m); void netz(Stk& q, int nu, int nv, bool flip) const; void flach(Stk& q) const;
};
std::vector<V3> kurve(const std::vector<V3>& p, int n, bool zu = false); // n + 1 Punkte auf einer weichen Linie
Quat drehung(V3 z, V3 x = {1, 0, 0});                                     // +Z zeigt nach z, +X moeglichst nach x
} // namespace aether
