// Ebene Vielecke, sechseckige Saeulen und Beschnitt: Bausteine fuer die Boeden der beiden Arenen
#pragma once
#include "Aether/Mesh.h"
#include <cmath>
#include <vector>

namespace aether {
inline void face(Kit& k, Mat m, const std::vector<V2>& P, float z, Col c, bool col) { // ebenes Vieleck nach oben
	Mesh& M = k.g[m]; const uint32_t o = uint32_t(M.v.size()); for (V2 q : P) M.add({k.xf.at({q.x, q.y, z}), k.xf.dir({0, 0, 1}), q.x, q.y, c}); for (uint32_t i = 1; i + 1 < P.size(); ++i) M.tri(o, o + i, o + i + 1); if (col) for (size_t i = 1; i + 1 < P.size(); ++i) k.colTri({P[0].x, P[0].y, z}, {P[i].x, P[i].y, z}, {P[i + 1].x, P[i + 1].y, z}, m);
}
inline void prism(Kit& k, Mat m, V2 c, float r, float z0, float z1, float turn, Col lo, Col hi, bool cap, bool under, V2 slip = {}) { // sechseckige Saeule
	Mesh& M = k.g[m]; for (int i = 0; i < 6; ++i) { const float a = turn + kPi / 3 * float(i), b = a + kPi / 3; const V3 p{c.x + std::cos(a) * r, c.y + std::sin(a) * r, 0}, q{c.x + std::cos(b) * r, c.y + std::sin(b) * r, 0}, s{slip.x, slip.y, 0}, n = k.xf.dir({std::cos(a + kPi / 6), std::sin(a + kPi / 6), 0}); const uint32_t o = M.add({k.xf.at(p + s + V3{0, 0, z0}), n, r * float(i), z0, lo}); M.add({k.xf.at(q + s + V3{0, 0, z0}), n, r * float(i + 1), z0, lo}); M.add({k.xf.at(q + V3{0, 0, z1}), n, r * float(i + 1), z1, hi}); M.add({k.xf.at(p + V3{0, 0, z1}), n, r * float(i), z1, hi}); M.quad(o, o + 1, o + 2, o + 3); if (k.collide) { k.colTri(p + V3{0, 0, z0}, q + V3{0, 0, z0}, q + V3{0, 0, z1}, m); k.colTri(p + V3{0, 0, z0}, q + V3{0, 0, z1}, p + V3{0, 0, z1}, m); } }
	std::vector<V2> P; for (int i = 0; i < 6; ++i) { const float a = turn + kPi / 3 * float(i); P.push_back({c.x + std::cos(a) * r, c.y + std::sin(a) * r}); } if (cap) face(k, m, P, z1, hi, k.collide); if (under) { Mesh& U = k.g[m]; const uint32_t o = U.add({k.xf.at({c.x + slip.x, c.y + slip.y, z0 - r * .7f}), k.xf.dir({0, 0, -1}), 0, 0, lo}); for (int i = 0; i < 6; ++i) U.add({k.xf.at({P[size_t(i)].x + slip.x, P[size_t(i)].y + slip.y, z0}), k.xf.dir({0, 0, -1}), P[size_t(i)].x, P[size_t(i)].y, lo}); for (uint32_t i = 0; i < 6; ++i) U.tri(o, o + 1 + (i + 1) % 6, o + 1 + i); }
}
inline std::vector<V2> clip(std::vector<V2> P, V2 n, float d) { std::vector<V2> o; for (size_t i = 0; i < P.size(); ++i) { const V2 a = P[i], b = P[(i + 1) % P.size()]; const float da = dot(a, n) - d, db = dot(b, n) - d; if (da <= 0) o.push_back(a); if ((da < 0) != (db < 0) && da != db) o.push_back(a + (b - a) * (da / (da - db))); } return o; }
inline std::vector<V2> shrink(const std::vector<V2>& P, float e) { std::vector<V2> o = P; for (size_t i = 0; i < P.size(); ++i) { const V2 a = P[i], b = P[(i + 1) % P.size()]; const V2 t = b - a; const float l = len(t); if (l < 1e-4f) continue; const V2 n{t.y / l, -t.x / l}; o = clip(o, n, dot(a, n) - e); } return o; }
} // namespace aether
