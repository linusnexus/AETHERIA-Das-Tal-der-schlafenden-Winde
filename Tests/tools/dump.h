#pragma once
#include "Aether/FernBau.h"
#include "Aether/Fernwelt.h"
#include "Aether/Flora.h"
#include "Aether/Hamlet.h"
#include "Aether/Outland.h"
#include <cstdio>
#include <cstring>
#include <string>
struct Dump {
	FILE* bin; std::string path, js; size_t off = 0, tris = 0; bool first = true;
	explicit Dump(const std::string& p) : path(p) { bin = fopen((p + ".bin").c_str(), "wb"); js = "{\"meshes\":["; }
	static uint8_t u8(float f) { return uint8_t(aether::clampf(f * 255.f + .5f, 0, 255)); }
	void mesh(const std::string& name, int mat, const aether::Mesh& m, const std::vector<aether::Inst>* inst = nullptr, int proto = -1) {
		if (m.i.empty()) return; std::vector<uint8_t> v(m.v.size() * 28);
		for (size_t k = 0; k < m.v.size(); ++k) { const aether::Vertex& q = m.v[k]; float f[5] = {q.p.x, q.p.y, q.p.z, q.u, q.v}; memcpy(&v[k * 28], f, 20); int8_t n[4] = {int8_t(q.n.x * 127), int8_t(q.n.y * 127), int8_t(q.n.z * 127), 0}; memcpy(&v[k * 28 + 20], n, 4); uint8_t c[4] = {u8(std::sqrt(q.c.r) * .8f), u8(std::sqrt(q.c.g) * .8f), u8(std::sqrt(q.c.b) * .8f), u8(q.c.a)}; memcpy(&v[k * 28 + 24], c, 4); }
		std::string s = (first ? "" : ",") + std::string("{\"name\":\"") + name + "\",\"mat\":" + std::to_string(mat) + ",\"v\":" + std::to_string(off) + ",\"nv\":" + std::to_string(m.v.size()); first = false;
		fwrite(v.data(), 1, v.size(), bin); off += v.size(); s += ",\"i\":" + std::to_string(off) + ",\"ni\":" + std::to_string(m.i.size()); fwrite(m.i.data(), 4, m.i.size(), bin); off += m.i.size() * 4; size_t n = 1;
		if (inst) { std::vector<float> f; for (const aether::Inst& i : *inst) if (int(i.proto) == proto) { const aether::Quat& q = i.x.q; for (float x : {i.x.p.x, i.x.p.y, i.x.p.z, i.scale, q.x, q.y, q.z, q.w, i.tint.r, i.tint.g, i.tint.b, 1.f}) f.push_back(x); } n = f.size() / 12; s += ",\"inst\":" + std::to_string(off) + ",\"n\":" + std::to_string(n); fwrite(f.data(), 4, f.size(), bin); off += f.size() * 4; }
		js += s + "}"; tris += m.i.size() / 3 * n;
	}
	void geo(const aether::Geo& g, const std::vector<aether::Inst>* inst = nullptr, int proto = -1) { for (size_t m = 0; m < size_t(aether::Mat::Count); ++m) mesh(g.id, int(m), g.m[m], inst, proto); }
	void finish(const std::string& extra = "") { js += "]" + extra + "}"; fclose(bin); FILE* f = fopen((path + ".json").c_str(), "w"); fwrite(js.data(), 1, js.size(), f); fclose(f); }
};
// Land um das Tal so, wie es der Browser um den Betrachter herum laedt: feine Kacheln und Pflanzen im Umkreis r um (x, y)
struct DumpLand { float x = 0, y = 0, r = 0; bool in(int ix, int iy) const { using namespace aether; const float cx = (float(ix) + .5f) * kLandTile - kLandHalf, cy = (float(iy) + .5f) * kLandTile - kLandHalf; const bool tal = std::max(std::fabs(cx), std::fabs(cy)) < 320.f; return !tal && std::hypot(std::max(0.f, std::fabs(cx - x) - 80.f), std::max(0.f, std::fabs(cy - y) - 80.f)) < r; } };
inline void dumpLand(Dump& d, const DumpLand& l) {
	using namespace aether; std::vector<Plant> all; for (int iy = 0; iy < kLandTiles; ++iy) for (int ix = 0; ix < kLandTiles; ++ix) if (l.in(ix, iy)) { Geo g; g.id = "land." + std::to_string(ix) + "." + std::to_string(iy); landTile(ix, iy, 0, g); d.geo(g); plantTile(ix, iy, all, all); }
	for (int cy = 0; cy < 64; ++cy) for (int cx = 0; cx < 64; ++cx) { const float mx = (float(cx) + .5f) * kTurfTile - kLandHalf - l.x, my = (float(cy) + .5f) * kTurfTile - kLandHalf - l.y; if (std::hypot(std::max(0.f, std::fabs(mx) - 20), std::max(0.f, std::fabs(my) - 20)) < std::min(l.r, 150.f)) turfTile(cx, cy, all); }
	const auto& K = plantKinds(); size_t n = 0; for (size_t k = 0; k < K.size(); ++k) for (int v = 0; v < K[k].variants; ++v) { std::vector<Inst> in; for (const Plant& q : all) if (q.kind == k && q.variant == v) { Inst i; i.proto = 0; i.x = plantXf(q); i.scale = q.scale; i.tint = q.tint; in.push_back(i); } if (in.empty()) continue; n += in.size(); Geo g; growPlant(int(k), v, 0, g); g.id = K[k].id + ("#" + std::to_string(v)); d.geo(g, &in, 0); }
	printf("Land: %zu Pflanzen\n", n);
}
inline void dumpWorld(Dump& d, const aether::World& w, const DumpLand& land = {}) { // AETHER_ORTE=1: samt den Orten hinter den Portalen, die im Spiel erst beim Betreten entstehen
	std::list<aether::World> orte; if (getenv("AETHER_ORTE")) for (int f = 1; f < int(aether::Fern::Count); ++f) if (aether::fernTeile(aether::Fern(f)) > 2) { aether::World& o = orte.emplace_back(); aether::spiegelTal(&w); aether::fernWelt(o, aether::Fern(f), &w.terrain); size_t n = 0; for (const auto* l : {&o.geos, &o.protos}) for (const aether::Geo& g : *l) n += g.triangles(); printf("%s: %zu Dreiecke in Netzen, %zu feste, %zu Pflanzen, %zu Gras\n", aether::fernDef(aether::Fern(f)).id, n, o.col.count(), o.inst.size(), o.grass.size()); for (const aether::Geo& g : o.geos) d.geo(g); for (size_t p = 0; p < o.protos.size(); ++p) d.geo(o.protos[p], o.protos[p].id.find("gras") != std::string::npos ? &o.grass : &o.inst, int(p)); }
	using namespace aether; for (const Geo& g : w.geos) d.geo(g); for (const Geo& g : w.chunks) { int ix, iy; if (land.r > 0 && sscanf(g.id.c_str(), "land.%d.%d", &ix, &iy) == 2 && land.in(ix, iy)) continue; d.geo(g); } if (land.r > 0) dumpLand(d, land); for (size_t p = 0; p < w.protos.size(); ++p) { d.geo(w.protos[p], &w.orte(p), int(p)); if (p < w.mittel.size() && !w.mittel[p].id.empty()) d.geo(w.mittel[p], &w.orte(p), int(p)); }
	for (const Geo& g : hamletNets(w, [&](V3 p) { return land.r > 0 && std::hypot(p.x - land.x, p.y - land.y) < land.r + 60 ? 0 : 2; })) d.geo(g);
	for (const Sheet& s : w.sheets) d.mesh(s.id, s.fall ? 100 : int(Mat::Water), s.m); d.mesh("wasser", int(Mat::Water), w.water); d.mesh("fall", 100, w.fall); d.mesh("wolkenmeer", int(Mat::Cloud), w.cloudSea);
	for (const Dyn& y : w.dyn) { Geo g; g.id = "dyn:" + y.id; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!y.geo.m[m].empty()) g.m[m].append(y.geo.m[m], y.rest); d.geo(g); }
	d.js += "],\"lights\":["; bool f = true; orte.emplace_front(); orte.front().lights = w.lights; for (const World& o : orte) for (const Light& l : o.lights) { char b[256]; snprintf(b, 256, "%s[%g,%g,%g,%g,%g,%g,%g,%g,%d]", f ? "" : ",", l.p.x, l.p.y, l.p.z, l.c.r, l.c.g, l.c.b, l.radius, l.power, l.indoor ? 2 : l.nightOnly ? 1 : 0); d.js += b; f = false; }
}
