// Gestalt der drei Uebungspuppen. Der Fuss steht fest, alles darueber pendelt nach einem Treffer um den Zapfen.
#include "Aether/Drill.h"
#include "Aether/Game.h"
#include "Aether/Mesh.h"

namespace aether {
namespace {
constexpr float kPivot = .3f; // Hoehe des Zapfens ueber dem Boden
const Col kStraw{.60f, .43f, .15f}, kSack{.42f, .33f, .21f, 0} /* a = 0: weht nicht im Wind */, kTwine{.24f, .17f, .09f}, kOak{.30f, .19f, .10f}, kOakCut{.52f, .36f, .19f}, kSteel{.34f, .36f, .39f}, kDark{.13f, .13f, .14f}, kBrass{.62f, .44f, .17f}, kHide{.21f, .13f, .08f}, kChalk{.74f, .70f, .60f, 0}, kBlue{.10f, .19f, .27f, 0};

// Buendel Halme, das nach unten ausfranst
void sheaf(Kit& k, V3 a, V3 b, float r, int n) { const V3 d = norm(b - a); V3 s = norm(cross(d, V3{0, 1, .2f})), u = cross(d, s); for (int i = 0; i < n; ++i) { const float w = kTau * (float(i) + k.rng.range(-.4f, .4f)) / float(n), q = r * k.rng.range(.35f, 1.f); const V3 o = s * (std::cos(w) * q) + u * (std::sin(w) * q); k.tube(Mat::Rope, a + o * .55f, b + o * 1.25f + d * k.rng.range(-.05f, .07f), .013f, .005f, 4, k.vary(kStraw, .22f), false); } }
// Wicklung aus mehreren Schnurlagen
void bind(Kit& k, V3 a, V3 b, float r, int turns, Col c) { const V3 d = norm(b - a); const V3 s = norm(cross(d, V3{0, 1, .2f})), u = cross(d, s); std::vector<V3> p; const int n = turns * 12; for (int i = 0; i <= n; ++i) { const float w = kTau * float(i) / 12.f; p.push_back(mix(a, b, float(i) / float(n)) + (s * std::cos(w) + u * std::sin(w)) * r); } k.path(Mat::Rope, p, .011f, 5, c); }
// Ring aus Metall mit Nieten um einen Stamm
void band(Kit& k, float z, float r, float h, Col c, int rivets) { k.lathe(Mat::Iron, {0, 0, z}, {{r, -h}, {r + .014f, -h}, {r + .017f, 0}, {r + .014f, h}, {r, h}}, 24, c); for (int i = 0; i < rivets; ++i) { const V3 d = yawDir(kTau * (float(i) + .5f) / float(rivets)); k.sphere(Mat::Iron, d * (r + .017f) + V3{0, 0, z}, {.013f, .013f, .013f}, 6, c * 1.3f); } }
void foot(Kit& k, float r, Col wood) { // Kreuzfuss mit Streben und Feldsteinen
	for (int i = 0; i < 2; ++i) { const V3 d = yawDir(kPi * .25f + kPi * .5f * float(i)); k.beam(Mat::Timber, d * -.52f + V3{0, 0, .05f + .02f * float(i)}, d * .52f + V3{0, 0, .05f + .02f * float(i)}, .12f, .1f, k.vary(wood, .1f)); for (float s : {-1.f, 1.f}) k.beam(Mat::Timber, d * (s * .4f) + V3{0, 0, .1f}, d * (s * r * .7f) + V3{0, 0, kPivot + .02f}, .07f, .06f, k.vary(wood, .12f)); }
	for (int i = 0; i < 7; ++i) { const float a = kTau * (float(i) + k.rng.range(-.25f, .25f)) / 7, q = k.rng.range(.05f, .095f); k.sphere(Mat::Stone, yawDir(a) * k.rng.range(.3f, .42f) + V3{0, 0, q * .45f}, {q * 1.2f, q, q * .75f}, 8, k.vary({.40f, .39f, .37f}, .12f)); }
}
void rings(Kit& k, V3 c, float r, Mat m) { for (int i = 0; i < 3; ++i) k.lathe(m, c + V3{.004f * float(i), 0, 0}, {{0, .004f}, {r * (1 - .33f * float(i)), .004f}, {r * (1 - .33f * float(i)), -.01f}}, 24, i == 1 ? kChalk : kBlue, Quat::between({0, 0, 1}, {1, 0, 0})); } // Scheibe zum Zielen

void straw(Kit& k, float h) {
	k.tube(Mat::Timber, {0, 0, 0}, {0, 0, h - .3f}, .05f, .045f, 10, kOak); // Pfahl
	k.lathe(Mat::Cloth, {0, 0, 0}, {{.09f, .36f}, {.19f, .44f}, {.225f, .62f}, {.2f, .82f}, {.215f, 1.02f}, {.25f, 1.17f}, {.2f, 1.28f}, {.08f, 1.34f}}, 22, kSack); // Sack
	sheaf(k, {0, 0, .5f}, {0, 0, .22f}, .19f, 46); sheaf(k, {0, 0, 1.27f}, {0, 0, 1.42f}, .09f, 20);
	k.tube(Mat::Timber, {0, -.56f, 1.16f}, {0, .56f, 1.2f}, .027f, .024f, 8, kOak); for (float s : {-1.f, 1.f}) { const V3 a{0, s * .2f, 1.17f}, b{0, s * .5f, 1.18f}; k.path(Mat::Cloth, {a, mix(a, b, .5f) + V3{0, 0, -.012f}, b}, .085f, 12, k.vary(kSack, .08f), .066f); sheaf(k, b, b + V3{0, s * .15f, -.01f}, .07f, 26); bind(k, b - V3{0, s * .05f, 0}, b, .073f, 3, kTwine); }
	bind(k, {0, 0, .79f}, {0, 0, .86f}, .207f, 3, kTwine); bind(k, {0, 0, 1.31f}, {0, 0, 1.345f}, .085f, 2, kTwine);
	k.sphere(Mat::Cloth, {0, 0, h - .22f}, {.135f, .13f, .16f}, 18, k.vary(kSack, .06f)); for (float s : {-1.f, 1.f}) for (float d : {-1.f, 1.f}) k.path(Mat::Rope, {{.122f, s * .05f - .02f, h - .2f - .02f * d}, {.134f, s * .05f, h - .2f}, {.122f, s * .05f + .02f, h - .2f + .02f * d}}, .006f, 5, kTwine); // gestickte Augen
	k.path(Mat::Rope, {{.117f, -.05f, h - .275f}, {.127f, 0, h - .29f}, {.117f, .05f, h - .275f}}, .005f, 5, kTwine);
	k.lathe(Mat::Rope, {0, 0, h - .13f}, {{.27f, -.035f}, {.16f, .015f}, {.12f, .1f}, {.04f, .17f}, {0, .18f}}, 20, kStraw); k.lathe(Mat::Rope, {0, 0, h - .137f}, {{0, .0f}, {.16f, .0f}, {.27f, -.035f}}, 20, kStraw * .6f); bind(k, {0, 0, h - .1f}, {0, 0, h - .07f}, .148f, 2, kTwine); // Strohhut
	rings(k, {.236f, 0, .98f}, .115f, Mat::Cloth);
}
void oak(Kit& k, float h) {
	k.lathe(Mat::Bark, {0, 0, 0}, {{.2f, kPivot}, {.235f, .42f}, {.225f, .75f}, {.21f, 1.1f}, {.235f, 1.3f}, {.19f, 1.4f}}, 20, kOak * 1.25f); k.lathe(Mat::Timber, {0, 0, 0}, {{.2f, 1.395f}, {.1f, 1.43f}, {0, 1.44f}}, 20, kOakCut);
	for (float z : {.5f, 1.22f}) band(k, z, z < 1 ? .236f : .226f, .035f, kSteel, 10);
	k.lathe(Mat::Timber, {0, 0, 1.42f}, {{.07f, 0}, {.075f, .06f}, {.15f, .12f}, {.165f, .24f}, {.15f, .36f}, {.09f, .45f}, {0, .47f}}, 18, kOakCut); band(k, 1.72f, .158f, .02f, kDark, 6); (void)h; // gedrechselter Kopf
	for (float s : {-1.f, 1.f}) k.beam(Mat::Iron, {.158f, s * .035f, 1.65f}, {.16f, s * .1f, 1.665f}, .02f, .02f, kDark, .003f); // Sehschlitze
	struct Arm { float z, yaw, len; }; for (const Arm a : {Arm{1.24f, .75f, .62f}, Arm{1.12f, -.8f, .58f}, Arm{.72f, .1f, .5f}}) { const V3 d = yawDir(a.yaw), p = d * .17f + V3{0, 0, a.z}, q = d * a.len + V3{0, 0, a.z + .02f}; k.lathe(Mat::Timber, p, {{.045f, 0}, {.04f, .1f}, {.032f, .3f * a.len / .6f}, {.045f, a.len - .2f}, {.03f, a.len - .16f}, {0, a.len - .155f}}, 12, kOakCut, Quat::between({0, 0, 1}, norm(q - p))); k.lathe(Mat::Iron, p, {{.056f, 0}, {.056f, .07f}, {.044f, .085f}}, 12, kDark, Quat::between({0, 0, 1}, norm(q - p))); } // Arme wie am Schlagpfahl
	for (int i = 0; i < 9; ++i) { const float a = k.rng.range(-.7f, .7f), z = k.rng.range(.62f, 1.08f); const V3 d = yawDir(a) * .229f, t = V3{-std::sin(a), std::cos(a), k.rng.range(-.6f, .6f)} * k.rng.range(.04f, .08f); k.beam(Mat::Timber, d + V3{0, 0, z} - t, d + V3{0, 0, z} + t, .018f, .012f, kOakCut * 1.15f, .003f, yawDir(a)); } // Kerben frueherer Hiebe
	for (int i = 0; i < 5; ++i) k.sphere(Mat::Foliage, yawDir(kPi + k.rng.range(-.8f, .8f)) * .222f + V3{0, 0, k.rng.range(.4f, 1.1f)}, {.03f, .05f, .035f}, 7, k.vary({.17f, .25f, .08f}, .2f)); // Moos auf der Wetterseite
}
void plated(Kit& k, float h) {
	k.tube(Mat::Timber, {0, 0, 0}, {0, 0, h - .35f}, .09f, .08f, 12, kOak); k.lathe(Mat::Leather, {0, 0, 0}, {{.12f, .5f}, {.235f, .56f}, {.22f, .8f}, {.25f, 1.1f}, {.24f, 1.34f}, {.1f, 1.46f}}, 22, kHide);
	k.lathe(Mat::Iron, {0, 0, 0}, {{.255f, .88f}, {.235f, .9f}, {.262f, 1.02f}, {.29f, 1.18f}, {.27f, 1.34f}, {.17f, 1.44f}, {.13f, 1.45f}}, 26, kSteel); k.beam(Mat::Iron, {.256f, 0, .9f}, {.283f, 0, 1.36f}, .03f, .02f, kSteel * 1.25f, .006f); band(k, 1.0f, .262f, .012f, kBrass, 14); // Brustplatte mit Grat
	for (int i = 0; i < 3; ++i) { const float z = .84f - .1f * float(i), r = .262f + .018f * float(i); k.lathe(Mat::Iron, {0, 0, z}, {{r, -.075f}, {r + .012f, -.07f}, {r - .008f, .05f}, {r - .02f, .055f}}, 26, k.vary(kSteel, .06f)); for (int j = 0; j < 8; ++j) k.sphere(Mat::Brass, yawDir(kTau * (float(j) + .5f) / 8) * (r + .002f) + V3{0, 0, z + .02f}, {.011f, .011f, .011f}, 6, kBrass); } // Bauchreifen
	k.tube(Mat::Timber, {0, -.5f, 1.3f}, {0, .5f, 1.3f}, .045f, .045f, 10, kOak); for (float s : {-1.f, 1.f}) { for (int i = 0; i < 3; ++i) k.sphere(Mat::Iron, {0, s * (.3f + .07f * float(i)), 1.36f - .055f * float(i)}, {.15f - .012f * float(i), .11f, .085f}, 14, k.vary(kSteel, .05f)); k.lathe(Mat::Leather, {0, s * .5f, 1.3f}, {{.06f, -.03f}, {.07f, 0}, {.05f, .05f}, {0, .055f}}, 12, kHide, Quat::between({0, 0, 1}, {0, s, 0})); }
	k.lathe(Mat::Iron, {0, 0, 1.47f}, {{.1f, 0}, {.155f, .03f}, {.165f, .2f}, {.15f, .34f}, {.09f, .44f}, {0, .475f}}, 24, kSteel * 1.08f); k.beam(Mat::Iron, {.03f, 0, 1.945f}, {.166f, 0, 1.62f}, .024f, .03f, kSteel * 1.3f, .006f); k.beam(Mat::Iron, {.163f, -.095f, 1.7f}, {.163f, .095f, 1.7f}, .018f, .02f, kDark, .002f); for (int i = 0; i < 4; ++i) for (float s : {-1.f, 1.f}) k.sphere(Mat::Iron, {.158f - .008f * float(i % 2), s * (.05f + .018f * float(i % 2)), 1.64f - .03f * float(i)}, {.008f, .008f, .008f}, 5, kDark); // Topfhelm mit Sehschlitz und Luftloechern
	k.lathe(Mat::Timber, {.16f, .5f, 1.06f}, {{0, .045f}, {.12f, .04f}, {.26f, .012f}, {.265f, -.012f}, {0, 0}}, 28, kBlue, Quat::between({0, 0, 1}, {1, 0, 0})); k.lathe(Mat::Iron, {.16f, .5f, 1.06f}, {{.262f, -.02f}, {.284f, -.015f}, {.284f, .02f}, {.255f, .022f}}, 28, kSteel, Quat::between({0, 0, 1}, {1, 0, 0})); k.sphere(Mat::Brass, {.205f, .5f, 1.06f}, {.045f, .07f, .07f}, 14, kBrass); (void)h; // Rundschild
}
} // namespace

void puppetGeo(const Game& g, V3 eye, Geo& out) {
	static const std::array<std::array<Geo, 2>, kPuppets> made = [] { std::array<std::array<Geo, 2>, kPuppets> m; for (int i = 0; i < kPuppets; ++i) { const PuppetDef& d = puppetDef(i); const Xf turn{{}, qYaw(d.yaw)}; Kit a(m[size_t(i)][0], turn, 60u + uint32_t(i)), b(m[size_t(i)][1], turn, 70u + uint32_t(i)); a.collide = b.collide = false; foot(a, d.r, kOak); if (i == 0) straw(b, d.h); else if (i == 1) oak(b, d.h); else plated(b, d.h); } return m; }();
	for (int i = 0; i < kPuppets; ++i) { const V3 p = puppetSpot(g, i); if (dist(p, eye) > 80) continue; const Puppet& q = g.mod.puppen.at[size_t(i)]; const Quat t = Quat::axis(cross(V3{0, 0, 1}, q.dir), clampf(q.lean, -.6f, .6f)); const Xf base{p, {}}, top{p + V3{0, 0, kPivot} - rot(t, V3{0, 0, kPivot}), t}; for (size_t m = 0; m < size_t(Mat::Count); ++m) { if (!made[size_t(i)][0].m[m].empty()) out.m[m].append(made[size_t(i)][0].m[m], base); if (!made[size_t(i)][1].m[m].empty()) out.m[m].append(made[size_t(i)][1].m[m], top); } }
}
} // namespace aether
