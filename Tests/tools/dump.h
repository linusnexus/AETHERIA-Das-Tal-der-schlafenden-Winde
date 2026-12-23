#pragma once
#include "Aether/World.h"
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
inline void dumpWorld(Dump& d, const aether::World& w) {
	using namespace aether; for (const Geo& g : w.geos) d.geo(g); for (const Geo& g : w.chunks) d.geo(g); for (size_t p = 0; p < w.protos.size(); ++p) d.geo(w.protos[p], w.protos[p].id.find("gras") != std::string::npos ? &w.grass : &w.inst, int(p));
	for (const Sheet& s : w.sheets) d.mesh(s.id, s.fall ? 100 : int(Mat::Water), s.m); d.mesh("wasser", int(Mat::Water), w.water); d.mesh("fall", 100, w.fall); d.mesh("wolkenmeer", int(Mat::Cloud), w.cloudSea);
	for (const Dyn& y : w.dyn) { Geo g; g.id = "dyn:" + y.id; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!y.geo.m[m].empty()) g.m[m].append(y.geo.m[m], y.rest); d.geo(g); }
	d.js += "],\"lights\":["; bool f = true; for (const Light& l : w.lights) { char b[256]; snprintf(b, 256, "%s[%g,%g,%g,%g,%g,%g,%g,%g,%d]", f ? "" : ",", l.p.x, l.p.y, l.p.z, l.c.r, l.c.g, l.c.b, l.radius, l.power, l.indoor ? 2 : l.nightOnly ? 1 : 0); d.js += b; f = false; }
}
