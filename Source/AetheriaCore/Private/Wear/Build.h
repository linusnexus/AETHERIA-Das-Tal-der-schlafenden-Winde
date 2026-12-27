// Innenleben des Kleiderbaukastens: Karten des Koerpers, Lagen, Raster und gesammelte Flaechen
#pragma once
#include "Aether/Wear.h"
#include <deque>
#include <map>

namespace aether {
namespace fold { float crushWave(float u, float y, float len, uint32_t seed, float wave); } // crush mit eigener Faltenweite, wo das Netz groeber ist

struct ChartMap { // Strahlen aus dem Innern: Ort = o + d * r. nu Spalten rundum (Spalte nu == 0), nv Zeilen von v0 bis v1
	int nu = 0, nv = 0; float v0 = 0, v1 = 1; std::vector<V3> o, d; std::vector<float> r /* Haut */; std::vector<Bind> k; std::vector<float> y /* Laenge ab v0 je Zeile */, g /* Umfang je Zeile */;
	size_t at(int i, int j) const { return size_t(j * nu + (i % nu + nu) % nu); }
	float vOf(int j) const { return v0 + (v1 - v0) * float(j) / float(nv - 1); }
	float rowOf(float v) const { return clampf((v - v0) / (v1 - v0) * float(nv - 1), 0, float(nv - 1)); }
	float pick(const std::vector<float>& f, float u, float v) const; // weich zwischen den Stuetzstellen
	V3 origin(float u, float v) const, dir(float u, float v) const; Bind bind(float u, float v) const;
	float length(float v) const { const float t = rowOf(v), m = y.back() / (v1 - v0); const int j = std::min(int(t), nv - 2); return mix(y[size_t(j)], y[size_t(j + 1)], t - float(j)) + (v < v0 ? (v - v0) * m : v > v1 ? (v - v1) * m : 0); }
	float round(float v) const { const float t = rowOf(v); const int j = std::min(int(t), nv - 2); return mix(g[size_t(j)], g[size_t(j + 1)], t - float(j)); }
	float find(float len) const { float a = v0, b = v1; for (int i = 0; i < 18; ++i) { const float m = (a + b) * .5f; (length(m) < len ? a : b) = m; } return (a + b) * .5f; } // Umkehrung von length
};
struct WearCharts { // einmal je Koerper
	ChartMap m[size_t(Chart::Count)]; float crotch = .8f, waist = 1.f, pit = 1.2f, size = 1 /* Koerpermass gegen 1.68 m */; V3 armA[2], armN[2] /* Ebene des Armlochs, Normale nach aussen */, armF[2], armO[2] /* Richtungen u = 0 und u = .25 darin */; std::vector<float> axis /* Mitte in x, alle 2 cm ab z = 0 */; std::shared_ptr<const BodyFit> fit;
	float trunkZ(float v) const { return v <= kWaistV ? mix(crotch, waist, v / kWaistV) : mix(waist, pit, (v - kWaistV) / (kPitV - kWaistV)); } // gilt bis zur Achsel
	float trunkV(float z) const { return z <= waist ? (z - crotch) / (waist - crotch) * kWaistV : kWaistV + (z - waist) / (pit - waist) * (kPitV - kWaistV); }
	float skirtV(float z) const { return 1 - z / waist; }
	float mid(float z) const { const float t = clampf(z / .02f, 0, float(axis.size()) - 1.001f); const size_t i = size_t(t); return mix(axis[i], axis[i + 1], t - float(i)); }
	static std::shared_ptr<const WearCharts> of(const std::shared_ptr<const BodyFit>& f);
};
Bind mixBind(const Bind* k, const float* w, int n);
inline Bind mixBind(const Bind& a, const Bind& b, float t) { const Bind k[2] = {a, b}; const float w[2] = {1 - t, t}; return mixBind(k, w, 2); }
inline Bind solid(int bone) { Bind k; k.b[0] = uint8_t(bone); return k; }
Bind skinBind(const SkinSpot& s); // ohne Gesichtsknochen

struct WearVert { V3 p, n; float u = 0, v = 0; Col c; Bind k; int8_t chart = -1; float cu = 0, cv = 0, r = 0 /* Abstand auf der Karte: was tief unter einer Decke liegt, faellt weg */; int lay = 0 /* so viele Decken lagen schon da, die eigene zaehlt mit */; };
struct WearRaw { Mat mat = Mat::Cloth; uint8_t look = 0; std::vector<WearVert> v; std::vector<uint32_t> i; };
struct WearHard { Geo g; Bind k; uint8_t look = 0; };
struct WearRing { uint8_t kind = 0; int first = 0, n = 0, seg = 0; bool closed = true; float u0 = 0, u1 = 1; std::vector<float> at; std::vector<V3> p; /* (seg + 1) je Kette */ }; // Ketten first .. first + n - 1
struct WearCover { int chart = 0, id = 0; std::vector<float> r /* Aussenflaeche, unter 0: hier deckt nichts */; };
struct GridV { V3 p, n /* vor normals(): ungefaehr hinaus */; V2 q /* u, v der Karte */, uv /* Meter */; Col c; Bind k; float keep = 1; uint8_t tag = 0 /* Schnitt, der hier am naechsten ist */; float r = 0, fi = 0, fj = 0; };
struct WearGrid { // Raster vor dem Zuschneiden: (nu + 1) x (nv + 1) Punkte, bei ring ist die letzte Spalte gleich der ersten
	int nu = 0, nv = 0; bool ring = false, flip = false; int chart = -1; std::vector<GridV> v; int lay = 0;
	void size(int a, int b, bool r) { nu = a; nv = b; ring = r; v.assign(size_t((a + 1) * (b + 1)), {}); }
	GridV& at(int i, int j) { return v[size_t(j * (nu + 1) + i)]; } const GridV& at(int i, int j) const { return v[size_t(j * (nu + 1) + i)]; }
	GridV sample(float i, float j) const; void normals(); void shade(float k); // shade: Taeler der Falten dunkler
};
struct LoopV : GridV { V3 out; float s = 0; };
struct RimV { float a = 0 /* Winkel um die Mitte */, r = 0; GridV v; };
struct WearSeat { bool on = false; std::vector<RimV> rim /* nach Winkel */; std::vector<float> r; std::vector<Bind> k; int lay = 0; /* unterste Lage, die ihn bildet */ }; // Rand des Armlochs: genaue Ecken, dazu weich in 48 Richtungen
struct Loop { std::vector<LoopV> v; bool closed = false; uint8_t tag = 0; };
struct WearBuild {
	std::shared_ptr<const WearCharts> C;
	std::vector<std::vector<float>> top /* Aussenflaeche der Lagen je Karte */; std::vector<WearRaw> raw; std::deque<WearHard> hard; std::vector<WearRing> rings; std::vector<WearChain> chain; std::vector<SkinBone> bones; std::vector<WearCover> cover; WearSeat seat[2]; int lays = 0;
	WearRaw& of(Mat m, uint8_t look) { for (WearRaw& r : raw) if (r.mat == m && r.look == look) return r; raw.push_back({}); raw.back().mat = m; raw.back().look = look; return raw.back(); }
};
struct WearWork { // Rechnen auf einer Karte
	const ChartMap& M; std::vector<float> R;
	explicit WearWork(const ChartMap& m) : M(m), R(m.r.size()) {}
	void hull(float k), blur(int n, const std::vector<float>& low); // darueberspannen; glaetten, nie unter low
};
std::vector<Loop> emitGrid(WearKit& k, WearGrid& g, const Cloth& c, const std::vector<Border>& border, float lining = 0); // zuschneiden, Raender, Futter. Ergebnis: die Raender, je Strecke mit einer Marke
void emitTube(WearKit& k, const std::vector<Pin>& way, float r, const Cloth& c, int seg, bool closed, float r1 = -1, float squash = 1);
void emitRibbon(WearKit& k, const std::vector<Pin>& way, float w, float thick, const Cloth& c, bool closed, float edge = .0008f); // Band mit Dicke, Mitte auf way, Breite quer zu Weg und n
std::vector<float> spaced(float a, float b, int n);
float wearDense(float k = 0); // Dichte der nahen Stufe, k > 0 setzt sie (je Faden)
int coarse(int n, int stage, int least); std::vector<float> coarse(const std::vector<float>& v, int stage);
std::vector<float> pleatCols(int n, uint32_t seed, int per, float u0 = 0, float u1 = 1); // Spalten auf Kaemmen und Taelern von fold::pleat
inline Col tone(Col c, float k) { return {c.r * k, c.g * k, c.b * k, c.a}; }
inline Col clothTone(Col c, const Cloth& f) { c.a = f.stuff() == Mat::Cloth ? 0.f : 1.f; return c; } // Alpha 0: am Koerper getragen (alter Zeichner)
inline V2 hardUv(Mat m) { return {8.f * float(m), 0}; } // harte Teile: der Stoff steht in uv.x
struct Surface { // gerechnete Aussenseite einer Lage: at(u, v) = Abstand auf der Karte
	const ChartMap* M = nullptr; std::vector<float> R; WearFn at; V3 p(float u, float v) const { return M->origin(u, v) + M->dir(u, v) * at(u, v); }
};
Surface surfaceOf(WearKit& k, const Panel& p); // legt nichts
void raise(WearKit& k, Chart c, const WearFn& at, const WearFn& keep /* m bis zum Rand, unter 0 nichts */, bool covers, int id = 0 /* gehoert zu dieser Lage */); // naechste Lagen liegen darueber
float bodyR(const WearBuild& B, float u, float z); // Aussenflaeche rund um die Mittelachse, vom Boden bis zur Achsel
inline Border randOf(uint8_t tags, float roll) { Border b; b.tags = tags; b.roll = roll; return b; }
constexpr uint8_t kHardLook = 1; // SkinPart::look fuer Metall, Horn, Holz in kleid.glsl
} // namespace aether
