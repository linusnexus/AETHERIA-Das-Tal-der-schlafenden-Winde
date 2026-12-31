#include "Aether/Game.h"
#include "Aether/Grube.h"
#include "Aether/Mesh.h"

namespace aether {
void grubeGeo(const Game& g, V3 eye, Geo& out) { // je besiegtem Rang ein Eisenring an einem roten Band, quer unter dem Knochenbogen
	const GrubeOrt& O = grubeOrt(); const int n = std::clamp(int(g.f.get("grube.sieg")), 0, kGrubeGegner); if (!O.da || n <= 0 || dist(eye, O.vor) > 90) return; Kit k(out, {V3{O.vor.x, O.vor.y, O.vor.z}, qYaw(O.yaw)}, 7); k.collide = false;
	for (int i = 0; i < n; ++i) { const float y = -.66f + .44f * float(i), a = .10f * std::sin(float(std::fmod(g.time, 1000.0)) * 1.3f + float(i) * 1.9f), l = .46f + .07f * float(i % 2), r = .15f + .012f * float(i); const V3 o{-2.4f, y, 3.36f}, u = o + V3{std::sin(a) * l, 0, -std::cos(a) * l}; k.quad(Mat::Cloth, o + V3{0, -.03f, 0}, o + V3{0, .03f, 0}, u + V3{0, .025f, 0}, u + V3{0, -.025f, 0}, hex(0xb83a2a), true); std::vector<V3> p; const V3 c = u - V3{0, 0, r}; for (int j = 0; j <= 12; ++j) { const float w = kTau * float(j) / 12; p.push_back(c + V3{0, std::cos(w) * r, std::sin(w) * r}); } k.path(i == kGrubeGegner - 1 ? Mat::Brass : Mat::Iron, p, .024f, 5, i == kGrubeGegner - 1 ? hex(0xc89a4a) : hex(0x7c7872)); }
}
} // namespace aether
