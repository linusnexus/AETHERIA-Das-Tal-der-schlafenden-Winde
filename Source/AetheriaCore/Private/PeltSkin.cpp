#include "Aether/PeltSkin.h"
#include <array>
#include <cmath>
#include <map>

namespace aether {
namespace {
const V3 kBack = norm(V3{-1, 0, -.35f}); // Bezugsrichtung des Strichs: nach hinten und etwas hinab, nur an der Stirnkante unbestimmt
constexpr float kApart = 64;             // so weit zieht rigid die Knochen auseinander
// Mittlerer Strich und Haarlaenge aus den Bueschel in der Naehe; kahle Stellen bekommen 0
struct Groom {
	const Pelt& P; float r; std::map<std::array<int, 3>, std::vector<uint32_t>> grid;
	explicit Groom(const Pelt& p) : P(p) { float a = 0; for (const Tuft& t : P.tufts) a += t.wide; r = P.tufts.empty() ? .01f : std::max(.004f, a / float(P.tufts.size()) * 1.6f); for (uint32_t i = 0; i < P.tufts.size(); ++i) grid[cell(P.tufts[i].p)].push_back(i); }
	std::array<int, 3> cell(V3 p) const { return {int(std::floor(p.x / r)), int(std::floor(p.y / r)), int(std::floor(p.z / r))}; }
	V2 at(V3 p, V3 n) const {
		V3 f; float l = 0, w = 0; const auto c = cell(p); for (int x = -1; x < 2; ++x) for (int y = -1; y < 2; ++y) for (int z = -1; z < 2; ++z) if (const auto it = grid.find({c[0] + x, c[1] + y, c[2] + z}); it != grid.end()) for (uint32_t i : it->second) { const Tuft& t = P.tufts[i]; const float k = sat(1 - dist(t.p, p) / r) * std::max(0.f, dot(t.n, n)); f += t.f * k; l += t.len * k; w += k; }
		return w < .02f ? V2{} : peltStroke(n, f, l / w * smooth(.02f, .35f, w));
	}
};
} // namespace

V2 peltStroke(V3 n, V3 f, float l) { const V3 a = norm(kBack - n * dot(kBack, n), {0, 0, -1}), b = cross(n, a), d = norm(f - n * dot(f, n), a); return {dot(d, a) * l, dot(d, b) * l}; }
BoneMix twoBones(int a, int b, float t) { BoneMix m; t = sat(t); if (t > .5f) { std::swap(a, b); t = 1 - t; } m.b[0] = uint8_t(a); m.b[1] = uint8_t(b); m.w[0] = 1 - t; m.w[1] = t; return m; }

SkinMaker::SkinMaker(const std::string& id, const std::string& skin) : m(std::make_shared<SkinMesh>()) { m->id = id; m->skin = skin; }
int SkinMaker::bone(const std::string& name, int parent, Xf rest) { m->bones.push_back({name, parent, rest}); return bones() - 1; }
std::vector<uint32_t>& SkinMaker::bin(Mat mat, uint8_t look) { for (Bin& b : bins) if (b.mat == mat && b.look == look) return b.i; bins.push_back({mat, look, {}}); return bins.back().i; }
void SkinMaker::close() { if (m->lod.empty()) return; SkinLod& L = m->lod.back(); for (Bin& b : bins) if (!b.i.empty()) { L.parts.push_back({b.mat, uint32_t(L.i.size()), uint32_t(b.i.size()), b.look}); L.i.insert(L.i.end(), b.i.begin(), b.i.end()); } bins.clear(); }
void SkinMaker::stage(float upTo) { close(); m->lod.emplace_back(); m->lod.back().upTo = upTo; }
void SkinMaker::add(Mat mat, uint8_t look, const Mesh& g, const Weigh& w) {
	if (g.i.empty()) return; SkinLod& L = m->lod.back(); const uint32_t o = uint32_t(L.v.size()); for (size_t k = 0; k < g.v.size(); ++k) { const Vertex& q = g.v[k]; const BoneMix b = w(k, q); SkinVertex s; s.p = q.p; s.n = q.n; s.u = q.u; s.v = q.v; s.c = q.c; for (int e = 0; e < 4; ++e) { s.b[e] = b.b[e]; s.w[e] = b.w[e]; } L.v.push_back(s); }
	std::vector<uint32_t>& I = bin(mat, look); for (uint32_t i : g.i) I.push_back(o + i);
}
void SkinMaker::add(const Geo& g, uint8_t look, const Weigh& w) { for (size_t k = 0; k < size_t(Mat::Count); ++k) add(Mat(k), look, g.m[k], w); }
void SkinMaker::rigid(const Draw& draw, uint8_t look, const Move& to) {
	std::vector<Xf> a = m->restPose(), b = a; for (size_t k = 0; k < b.size(); ++k) b[k].p.z += kApart * float(k); Geo A, B; draw(a, A); draw(b, B); size_t n = 0;
	for (size_t mm = 0; mm < size_t(Mat::Count); ++mm) { const Mesh &x = A.m[mm], &y = B.m[mm]; if (x.v.size() != y.v.size()) { ++loose; continue; } add(Mat(mm), look, x, [&](size_t k, const Vertex& q) { const float z = (y.v[k].p.z - q.p.z) / kApart; int w = std::clamp(int(std::lround(z)), 0, bones() - 1); loose += std::fabs(z - float(w)) > .01f; if (to) w = to(n + k, w); return onBone(w); }); n += x.v.size(); }
}
void SkinMaker::pelt(const Pelt& P, int step, uint8_t look) {
	const Pelt::Stage& S = P.lod[std::clamp(step, 0, 2)]; const Groom G(P); Mesh g; g.i = S.i; g.v.reserve(S.v.size()); for (const PeltV& v : S.v) { const V2 f = G.at(v.p, v.n); g.v.push_back({v.p, v.n, f.x, f.y, v.c}); } add(Mat::Fur, look, g, [&](size_t k, const Vertex&) { return S.v[k].b; });
}
void SkinMaker::tufts(const Pelt& P, float share, float wide, FurUv kind, uint8_t look) {
	std::vector<Xf> rest; for (const V3& j : P.joint) rest.push_back({j, {}}); Mesh g; P.fur(rest, 1, share, wide, 0, g, kind); add(Mat::Fur, look, g, [&](size_t k, const Vertex&) { return P.tufts[k / 4].b; });
}
std::shared_ptr<const SkinMesh> SkinMaker::done() { close(); m->bound(); return m; }

std::shared_ptr<const SkinMesh> peltSkin(const Pelt& P, const std::string& id, const std::string& skin, float size, FurUv kind, const std::function<void(SkinMaker&)>& extra, const std::function<void(SkinMaker&, int)>& trim) {
	SkinMaker K(id, skin); for (size_t k = 0; k < P.joint.size(); ++k) K.bone("k" + std::to_string(k), k ? 0 : -1, {P.joint[k], {}}); if (extra) extra(K);
	struct Step { float upTo; int pelt; float share, wide; }; static const Step steps[] = {{12, 0, 1, 1}, {26, 0, .5f, 1.45f}, {68, 1, .16f, 2.4f}, {1e9f, 2, .05f, 3.4f}}; // etwas weiter als bisher: das Netz liegt schon auf der Karte
	for (const Step& s : steps) { K.stage(s.upTo * size); K.pelt(P, s.pelt); K.tufts(P, s.share, s.wide, kind); if (trim) trim(K, s.pelt); } return K.done();
}
} // namespace aether
