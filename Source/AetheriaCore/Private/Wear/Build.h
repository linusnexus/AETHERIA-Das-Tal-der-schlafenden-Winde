// Innenleben des Kleiderbaukastens: Karten des Koerpers, Lagen, gesammelte Flaechen
#pragma once
#include "Aether/Wear.h"
#include <deque>
#include <map>

namespace aether {

struct ChartMap { // Strahlen aus dem Innern: Ort = o + d * r. nu Spalten rundum (Spalte nu == 0), nv Zeilen von v0 bis v1
	int nu = 0, nv = 0; float v0 = 0, v1 = 1; std::vector<V3> o, d; std::vector<float> r /* Haut */, gap /* nur Rumpf: Abstand bis zur Ebene des Armlochs, unter 0 dahinter */; std::vector<Bind> k; std::vector<float> y /* Laenge ab v0 je Zeile */, g /* Umfang je Zeile */;
	size_t at(int i, int j) const { return size_t(j * nu + (i % nu + nu) % nu); }
	float vOf(int j) const { return v0 + (v1 - v0) * float(j) / float(nv - 1); }
	float rowOf(float v) const { return clampf((v - v0) / (v1 - v0) * float(nv - 1), 0, float(nv - 1)); }
	float pick(const std::vector<float>& f, float u, float v) const; // weich zwischen den Stuetzstellen
	V3 origin(float u, float v) const, dir(float u, float v) const; Bind bind(float u, float v) const;
	float length(float v) const { const float t = rowOf(v); const int j = std::min(int(t), nv - 2); return mix(y[size_t(j)], y[size_t(j + 1)], t - float(j)) + (v < v0 ? (v - v0) * (y.back() / (v1 - v0)) : v > v1 ? (v - v1) * (y.back() / (v1 - v0)) : 0); }
	float round(float v) const { const float t = rowOf(v); const int j = std::min(int(t), nv - 2); return mix(g[size_t(j)], g[size_t(j + 1)], t - float(j)); }
};
struct WearCharts { // einmal je Koerper
	ChartMap m[size_t(Chart::Count)]; float crotch = .8f, waist = 1.f, pit = 1.2f; V3 armA[2], armN[2] /* Ebene des Armlochs, Normale nach aussen */, crotchF, crotchB; std::shared_ptr<const BodyFit> fit;
	float trunkZ(float v) const { return v <= kWaistV ? mix(crotch, waist, v / kWaistV) : mix(waist, pit, (v - kWaistV) / (kPitV - kWaistV)); } // gilt bis zur Achsel
	float trunkV(float z) const { return z <= waist ? (z - crotch) / (waist - crotch) * kWaistV : kWaistV + (z - waist) / (pit - waist) * (kPitV - kWaistV); }
	float skirtV(float z) const { return 1 - z / waist; }
	static std::shared_ptr<const WearCharts> of(const std::shared_ptr<const BodyFit>& f);
};
Bind mixBind(const Bind* k, const float* w, int n);
inline Bind mixBind(const Bind& a, const Bind& b, float t) { const Bind k[2] = {a, b}; const float w[2] = {1 - t, t}; return mixBind(k, w, 2); }
inline Bind solid(int bone) { Bind k; k.b[0] = uint8_t(bone); return k; }

struct WearVert { V3 p, n; float u = 0, v = 0; Col c; Bind k; int8_t chart = -1; bool hid = false; float cu = 0, cv = 0; };
struct WearRaw { Mat mat = Mat::Cloth; uint8_t look = 0; std::vector<WearVert> v; std::vector<uint32_t> i; };
struct WearHard { Geo g; Bind k; uint8_t look = 0; };
struct WearRing { uint8_t kind = 0; int first = 0, n = 0, seg = 0; bool closed = true; float u0 = 0, u1 = 1, z0 = 0, z1 = 0; std::vector<float> at; }; // Ketten first .. first + n - 1
struct WearGrid { // Raster vor dem Zuschneiden
	int nu = 0, nv = 0; bool ring = false; std::vector<V2> q; std::vector<V3> p, n; std::vector<float> keep; std::vector<Col> c; std::vector<Bind> k; std::vector<V2> uv; int chart = -1;
	std::function<V3(float u, float v)> surf; std::function<uint8_t(float u, float v)> tag; float u0 = 0, u1 = 1, v0 = 0, v1 = 1; bool flip = false;
};
struct WearBuild {
	std::vector<std::vector<float>> top /* Aussenflaeche der Lagen je Karte */; std::vector<WearRaw> raw; std::deque<WearHard> hard; std::vector<WearRing> rings; std::vector<WearChain> chain; std::vector<SkinBone> bones; float seat = .008f /* Weite am Armloch des letzten Rumpfteils */; float skirtR = 0;
	WearRaw& of(Mat m, uint8_t look) { for (WearRaw& r : raw) if (r.mat == m && r.look == look) return r; raw.push_back({}); raw.back().mat = m; raw.back().look = look; return raw.back(); }
};
struct WearWork { // Rechnen auf einer Karte
	const ChartMap& M; std::vector<float> R;
	explicit WearWork(const ChartMap& m) : M(m), R(m.r.size()) {}
	void hull(float k), hang(float k, float vTop, bool down), blur(int n, const std::vector<float>& low);
};
void emitGrid(WearKit& k, WearGrid& g, const Cloth& c, const std::vector<Border>& border, float lining, float shade, const std::vector<float>& fold); // zuschneiden, Normalen, Raender
std::vector<float> spaced(float a, float b, int n);
int coarse(int n, int stage, int least); std::vector<float> coarse(const std::vector<float>& v, int stage);
std::vector<float> pleatCols(int n, uint32_t seed, int per, float u0 = 0, float u1 = 1); // Spalten auf Kaemmen und Taelern von fold::pleat
Col clothTone(Col c, float a); // Alpha je Stoff: Tuch 0 (am Koerper getragen)
} // namespace aether
