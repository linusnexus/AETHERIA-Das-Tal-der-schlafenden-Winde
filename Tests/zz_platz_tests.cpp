#include "spiel.h"
TEST(zz_platzsuche, "Platzsuche Marktstand") {
	Game& g = fresh(); const World& w = g.world; const V3 c = kSquare; struct K { float s; V2 p; float yaw; }; std::vector<K> all;
	for (float x = c.x - 16; x <= c.x + 16; x += .5f) for (float y = c.y - 12; y <= c.y + 14; y += .5f) for (int a = 0; a < 8; ++a) {
		const float yaw = a * kPi / 4; const Xf X{{x, y, w.ground({x, y, 26})}, qYaw(yaw)}; bool ok = true; float lo = 1e9f, hi = -1e9f;
		for (float u = -1.5f; ok && u <= 1.5f; u += .5f) for (float v = -2.2f; v <= 1.7f; v += .5f) { const V3 q = X.at({u, v, 0}); const float z = w.ground({q.x, q.y, 26}); lo = std::min(lo, z); hi = std::max(hi, z); if (hi - lo > .35f || w.col.ray({q.x, q.y, z + 6}, {0, 0, -1}, 5.8f, true).hit) { ok = false; break; } }
		if (!ok) continue; float d = 1e9f; for (size_t i = 0; i < w.nav.n.size(); ++i) for (const auto& e : w.nav.n[i].to) { const V2 A = w.nav.n[i].p.xy(), B = w.nav.n[size_t(e)].p.xy(), P = X.at({0, .3f, 0}).xy(), ab = B - A; const float t = sat(dot(P - A, ab) / std::max(1e-4f, dot(ab, ab))); d = std::min(d, len(P - (A + ab * t))); }
		if (d < 2.0f) continue; const V2 to = c.xy() - V2{x, y}; const V3 f = rot(qYaw(yaw), {0, -1, 0}); const float face = dot(V2{f.x, f.y}, to) / len(to); if (face < .6f) continue; all.push_back({len(to) - face * 2 + (hi - lo) * 5, {x, y}, yaw}); }
	std::sort(all.begin(), all.end(), [](const K& a, const K& b) { return a.s < b.s; }); for (size_t i = 0; i < all.size() && i < 400; i += 25) printf("%.1f  %.1f %.1f yaw %.2f\n", double(all[i].s), double(all[i].p.x), double(all[i].p.y), double(all[i].yaw)); printf("%zu Plaetze\n", all.size());
}
