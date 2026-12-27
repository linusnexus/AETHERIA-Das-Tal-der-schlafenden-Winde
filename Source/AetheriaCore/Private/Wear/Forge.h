// Schmiede: harte und gewachsene Teile der Ruestungen, dichter und sparsamer als Kit. Alles geht als fertiges Stueck an WearKit::add.
// Beschrieben wird immer die linke Seite (y < 0): both() baut rechts dasselbe gespiegelt, Knochen und Orte wechseln von selbst.
#pragma once
#include "Aether/Armor.h"
#include "Aether/Wear.h"

namespace aether {

// Reihenfolge wie in Web/bild/haut/ruestung.glsl: SkinPart::look = 64 + Ore + 32 * Gait
enum class Ore : uint8_t { Blech /* 0 geschmiedet, 1 geschliffen, 2 poliert, 3 angelaufen, 4 geschwaerzt */, Leder /* 0 glatt, 1 rau, 2 rissig */, Stein /* 0 Granit, 1 Schiefer, 2 bemoost */, Holz /* 0 roh, 1 geoelt */, Horn /* 0 Geweih, 1 Knochen, 2 Dorn */, Glas /* 0 klar, 1 rauchig, 2 milchig, 3 Eis */, Feder /* 0 matt, 1 Metall, 2 Glanz */, Muschel /* 0 Kamm, 1 Napf, 2 Perlmutt, 3 Krebs */, Halm /* 0 Stroh, 1 Bast, 2 Gras */, Blatt /* 0 Blatt, 1 Bluete, 2 welk */, Glut /* Einlage: leuchtet ab Kostbar */, Gewebt /* Perlmutt mit Lichtfaeden */, Schlacke, Stick /* gestickt: 0 Garn, 1 Gold, 2 Silber */, Falter /* 1: Fenster */, Flaum };
enum class Gait : uint8_t { Fest, RadX /* dreht um +X, key = Hoehe der Achse / 2.55 */, RadZ /* dreht um +Z, key = Achse auf X + .5 */, Schweben /* key = Takt */, Wehen /* key = Ausschlag */, Schlag /* key = Ausschlag */ };
enum Rune : uint8_t { mGlatt, mZweige, mRanken, mFeder, mSchuppen, mWellen, mRauten, mStrahlen, mDornen, mStunden, mWaben, mBlitze, mKannelur, mSterne, mGewebe, mZeichen };
struct Ware { // Werkstoff eines Teils
	Ore o = Ore::Blech; Col c = hex(0x8d949a); uint8_t art = 0, mus = 0 /* Rune */; Gait gait = Gait::Fest; float key = 1;
	Ware in(Col k) const { Ware q = *this; q.c = k; return q; } Ware dim(float s) const { Ware q = *this; q.c = c * s; return q; } Ware rune(int m) const { Ware q = *this; q.mus = uint8_t(m); return q; } Ware go(Gait g, float k = 1) const { Ware q = *this; q.gait = g; q.key = k; return q; }
};
using Surf2 = std::function<V3(float s, float t)>; using Fn1 = std::function<float(float t)>; using Fn2 = std::function<float(float s, float t)>; using Tint = std::function<Col(float s, float t, Col c)>;

struct Sheet { // Blech, Schale, Blatt: Ort je (s, t) in 0..1. Rand als Wulst, Kante mit Dicke
	int nu = 8, nv = 6; float rim = .007f /* Breite, 0 ohne */, bead = .0016f, thick = .004f /* 0: ohne Kante */; uint8_t edges = 15 /* Seiten mit Wulst: 1 s0, 2 s1, 4 t0, 8 t1 */;
	bool back = false /* Rueckseite sichtbar */, ring = false /* s laeuft rundum */, facet = false; Fn2 lift; Tint paint; Ware face, edge, inner{Ore::Leder, hex(0x2c2420)}; std::vector<float> cols, rows /* eigene Teilung in 0..1 statt nu, nv */, crease /* s-Werte mit harter Kante */; float grime = .22f /* dunkler zum Rand hin */; V2 uv{0, 0} /* Versatz des Musters */;
};
struct Blade { // flache Klinge laengs eines Wegs: Feder, Scherbe, Sichel, Blatt, Dorn
	std::vector<V3> way; V3 face{1, 0, 0} /* Blickseite */; Fn1 half /* halbe Breite */; float thick = .004f, skew = 0 /* Grat seitlich, -1..1 */, camber = 0 /* Raender nach hinten, m */; int n = 7; bool soft = false /* gewoelbt statt mit Grat */, back = true; Ware w; Ware inner{Ore::Blech, {0, 0, 0, -1}} /* Rueckseite, a < 0: wie vorn */; Tint paint /* s -1..1 quer */; float twist = 0;
};
inline Fn1 leaf(float w, float peak = .4f, float tip = 1.f) { return [=](float t) { return w * (t < peak ? .25f + .75f * std::sin(t / peak * kPi * .5f) : std::pow(std::max(0.f, std::cos((t - peak) / (1 - peak) * kPi * .5f)), tip)); }; }
inline Fn1 sickle(float w, float peak = .3f) { return [=](float t) { return w * (t < peak ? .55f + .45f * smooth(0, peak, t) : 1 - std::pow((t - peak) / (1 - peak), 1.6f)); }; }

struct AETHERIACORE_API Forge {
	WearKit& w; const WearArgs& a; const BodyFit& b; const int r /* Seltenheit 0..5 */, lod; int side = 0 /* 1: es entsteht gerade die rechte Seite */; Xf xf; Bind k; std::function<Bind(V3)> flow /* statt k je Ecke, Ort in Koerperlage */; Rng rng;
	Forge(WearKit& kit, const WearArgs& args, uint32_t salt = 1); ~Forge() { flush(); } Forge(const Forge&) = delete; Forge& operator=(const Forge&) = delete;
	void flush();

	// Sitz und Orte, stets linke Seite
	Xf bone(BodyBone q) const; Bind rigid(BodyBone q) const, blend(BodyBone p, BodyBone q, float t) const;  // Knochen der linken Seite
	Forge& seat(BodyBone q) { xf = bone(q); k = rigid(q); flow = {}; return *this; } Forge& seat(const Pin& p) { xf = p.frame(); k = p.k; flow = {}; return *this; } Forge& seat(const Xf& x, const Bind& e) { xf = x; k = e; flow = {}; return *this; } Forge& world(const Bind& e) { xf = {}; k = e; flow = {}; return *this; } Forge& world(BodyBone q) { return world(rigid(q)); }
	void both(const std::function<void(int i)>& f) { for (side = 0; side < 2; ++side) f(side); side = 0; }
	Pin on(Chart c, float u, float v, float off = 0) const, skin(Chart c, float u, float v, float off = 0) const, limb(BodyBone q, float t, float angle, float off = 0) const;
	Surf2 over(Chart c, const std::function<V2(float s, float t)>& uv, float air, int cu = 5, int cv = 5, float pull = .5f) const; // glatte Flaeche mit Luft ueber der Lage darunter, in Koerperlage (world)
	Surf2 cuff(BodyBone q, float t0, float t1, float air, float flare0 = 0, float flare1 = 0, float a0 = 0, float a1 = kTau) const;    // runde Roehre um ein Glied: s rundum ab Winkel a0, t laengs
	bool kind(int from) const { return r >= from; } bool near() const { return lod == 0; } float pick(float lo, float hi) const { return mix(lo, hi, float(r) / 5.f); } // waechst mit der Seltenheit

	// Werkstoffe nach Seltenheit
	Ware metal(Col base, int art = 0) const;    // Blech des Satzes
	Ware trim(Col fine, Col raw = hex(0x4a4c50)) const; // Rand: roh, Eisen, Metall des Satzes, poliert, Gold, Himmelsgewebt
	Ware inlay(Col dull = hex(0x3c4048)) const { return {Ore::Glut, dull}; } Ware leather(Col c, int art = 0) const { return {Ore::Leder, c, uint8_t(art)}; }

	// Formen. Orte in xf, Laengen in m
	void sheet(const Sheet& h, const Surf2& at, V3 out);
	void blade(const Blade& e);
	void horn(const std::vector<V3>& way, float r0, float r1, const Ware& m, int seg = 6, int n = 0 /* 0: je Punkt 3 */, const Fn1& bulge = {} /* Faktor auf den Halbmesser */, float flat = 1 /* Tiefe quer */, V3 up = {0, 0, 1}, const Tint& paint = {});
	void hoop(const Xf& at, float R, float rIn, float rUp, const Ware& m, int seg = 24, float a0 = 0, float a1 = kTau, int sides = 4, const Fn1& bulge = {}); // Reif in der XY-Ebene von at: rIn halbe Breite in der Ebene, rUp quer dazu
	void turn(const Xf& at, const std::vector<V2>& prof /* r, z */, int seg, const Ware& m, bool facet = false, V2 squash = {1, 1}, const Tint& paint = {});
	void block(const Xf& at, V3 half, float bevel, const Ware& m, float rough = 0, float taper = 1 /* Breite oben */);
	void rock(const Xf& at, V3 half, const Ware& m, uint32_t seed, int seg = 11, int cuts = 14, const Tint& paint = {});                     // Stein mit Bruchflaechen
	void prism(const Xf& at /* waechst nach +Z */, float r0, float len, const Ware& m, int sides = 6, float tip = .28f, float taper = .82f, V2 lean = {0, 0}, float squash = 1); // Kristall
	void spike(V3 p, V3 dir, float r0, float len, const Ware& m, V3 soft = {0, 0, 0} /* Normale dorthin ziehen */, float bend = 0);           // dreiseitige Zotte, Dorn, Halm: drei Dreiecke
	void gem(const Pin& p, float rad, float high, const Ware& m, int seg = 7, V2 squash = {1, 1}); void rivet(const Pin& p, float rad, const Ware& m); void rivets(const std::vector<Pin>& p, float rad, const Ware& m) { for (const Pin& q : p) rivet(q, rad, m); }
	void line(const std::vector<V3>& way, float rad, const Ware& m, int seg = 4, int n = 0) { horn(way, rad, rad, m, seg, n); } void chainlinks(V3 p0, V3 p1, float sag, float rad, const Ware& m); // Kette zum Anschauen, starr
	void fuzz(const std::vector<Pin>& way, float rad, float len, const Ware& m, int perM = 90, int rings = 5, float droop = .3f, const Tint& paint = {}); // Pelz oder Flaum als Wulst aus Zotten rund um einen Weg
	void disc(const Xf& at, float R, float thick, const Ware& m, int seg = 20, float hole = 0);
	void bolt(V3 p0, V3 p1, float rad, const Ware& m, int seg = 7);                                                                          // Walze mit gebrochenen Kanten
	size_t made = 0, glowing = 0; // Dreiecke, davon Einlagen
private:
	struct Batch { Mat m; uint8_t look; std::vector<SkinVertex> v; std::vector<uint32_t> i; }; std::vector<Batch> out_;
	struct Patch { int nu, nv; std::vector<V3> p, n; std::vector<V2> uv; std::vector<Col> c; }; Batch& of(const Ware& m); uint32_t vert(Batch& q, V3 p, V3 n, V2 uv, const Ware& m, Col c); void grid(Patch& g, const Ware& m, bool flip, bool facet = false, bool normals = true, bool wrap = false); void face(Batch& q, uint32_t x, uint32_t y, uint32_t z, const Ware& m);
};
std::vector<V3> curve(const std::vector<V3>& p, int n, bool closed = false); // n + 1 Punkte auf einer weichen Linie durch p

// Kennungen "<satz>.<teil>" fuer wearDefs(): eine Funktion je Satz, gesammelt in armorWearDefs
struct ArmorBuild { const char* set; void (*part[4])(WearKit&, const WearArgs&); uint32_t hides[4]; };
AETHERIACORE_API void armorWearDefs(std::vector<WearDef>& d); // eine Zeile in Private/Wear/List.cpp
constexpr uint32_t kTrunkZones = zoneBit(Zone::Brust) | zoneBit(Zone::Bauch) | zoneBit(Zone::Huefte), kArmZones = zoneBit(Zone::OberarmL) | zoneBit(Zone::OberarmR), kForeZones = zoneBit(Zone::UnterarmL) | zoneBit(Zone::UnterarmR), kHandZones = zoneBit(Zone::HandL) | zoneBit(Zone::HandR), kThighZones = zoneBit(Zone::OberschenkelL) | zoneBit(Zone::OberschenkelR), kCalfZones = zoneBit(Zone::UnterschenkelL) | zoneBit(Zone::UnterschenkelR), kFootZones = zoneBit(Zone::FussL) | zoneBit(Zone::FussR);
} // namespace aether
