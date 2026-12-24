#include "Aether/Skin.h"
#include <cmath>

namespace aether {

BoneM boneM(const Xf& pose, const Xf& rest, V3 s) {
	const Quat a = pose.q, b = rest.q.inv(); BoneM o; V3 col[3];
	for (int k = 0; k < 3; ++k) { V3 e{k == 0 ? 1.f : 0.f, k == 1 ? 1.f : 0.f, k == 2 ? 1.f : 0.f}; e = rot(b, e); col[k] = rot(a, {e.x * s.x, e.y * s.y, e.z * s.z}); }
	const V3 t = pose.p - (col[0] * rest.p.x + col[1] * rest.p.y + col[2] * rest.p.z);
	const float m[12] = {col[0].x, col[1].x, col[2].x, t.x, col[0].y, col[1].y, col[2].y, t.y, col[0].z, col[1].z, col[2].z, t.z}; std::copy(m, m + 12, o.m); return o;
}

void SkinMesh::bound() {
	if (lod.empty() || lod[0].v.empty()) return; V3 lo = lod[0].v[0].p, hi = lo; for (const SkinVertex& q : lod[0].v) { lo = vmin(lo, q.p); hi = vmax(hi, q.p); }
	mid = (lo + hi) * .5f; radius = 0; for (const SkinVertex& q : lod[0].v) radius = std::max(radius, dist(q.p, mid));
}
void PropMesh::bound() {
	bool any = false; V3 lo, hi; if (lod.empty()) return; for (const Mesh& q : lod[0].m) for (const Vertex& e : q.v) { if (!any) lo = hi = e.p; any = true; lo = vmin(lo, e.p); hi = vmax(hi, e.p); }
	mid = (lo + hi) * .5f; radius = 0; for (const Mesh& q : lod[0].m) for (const Vertex& e : q.v) radius = std::max(radius, dist(e.p, mid));
}

const char* SkinMesh::fault() const {
	if (bones.empty() || lod.empty()) return "leer"; if (bones.size() > size_t(kSkinBones)) return "zu viele Knochen";
	for (size_t k = 0; k < bones.size(); ++k) if (bones[k].parent >= int(k)) return "Elternknochen steht nicht davor";
	for (const SkinLod& L : lod) {
		uint32_t sum = 0; for (const SkinPart& p : L.parts) { if (p.first != sum || p.count % 3) return "Bereiche haben Luecken"; sum += p.count; } if (sum != L.i.size()) return "Bereiche decken nicht alles";
		for (uint32_t k : L.i) if (k >= L.v.size()) return "Eckpunkt ausserhalb";
		for (const SkinVertex& q : L.v) { if (!std::isfinite(q.p.x + q.p.y + q.p.z + q.n.x + q.n.y + q.n.z + q.u + q.v + q.c.r + q.c.g + q.c.b + q.c.a)) return "keine Zahl"; float s = 0; for (int k = 0; k < 4; ++k) { s += q.w[k]; if (q.w[k] > 0 && q.b[k] >= bones.size()) return "Knochen fehlt"; if (q.w[k] < 0) return "Gewicht unter null"; } if (std::fabs(s - 1) > .01f) return "Gewichte nicht zusammen 1"; }
	}
	return nullptr;
}

void skinTo(const SkinMesh& s, const std::vector<Xf>& pose, int stage, V3 origin, Geo& out, const std::vector<V3>* scale) {
	if (s.lod.empty() || pose.size() < s.bones.size()) return; const SkinLod& L = s.lod[size_t(std::clamp(stage, 0, int(s.lod.size()) - 1))];
	std::vector<BoneM> m; m.reserve(s.bones.size()); for (size_t k = 0; k < s.bones.size(); ++k) m.push_back(boneM({pose[k].p - origin, pose[k].q}, s.bones[k].rest, scale && k < scale->size() ? (*scale)[k] : V3{1, 1, 1}));
	std::vector<uint32_t> at(L.v.size()); for (const SkinPart& part : L.parts) {
		Mesh& M = out[part.mat]; std::fill(at.begin(), at.end(), ~0u); for (uint32_t k = part.first; k < part.first + part.count; ++k) { const uint32_t id = L.i[k]; if (at[id] == ~0u) {
			const SkinVertex& q = L.v[id]; V3 p, n; for (int w = 0; w < 4; ++w) if (q.w[w] > 0) { const float* b = m[q.b[w]].m; p += aether::at(m[q.b[w]], q.p) * q.w[w]; n += V3{b[0] * q.n.x + b[1] * q.n.y + b[2] * q.n.z, b[4] * q.n.x + b[5] * q.n.y + b[6] * q.n.z, b[8] * q.n.x + b[9] * q.n.y + b[10] * q.n.z} * q.w[w]; }
			at[id] = M.add({p, norm(n), q.u, q.v, q.c}); } M.i.push_back(at[id]); }
	}
}
} // namespace aether
