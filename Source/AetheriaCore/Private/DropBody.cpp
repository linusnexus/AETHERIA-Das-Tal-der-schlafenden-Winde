// Beute am Boden: Waffen stehen als kleine leuchtende Umrisse im Licht, Ruestung liegt als verschnuertes Buendel, Talismane drehen sich an der Schnur.
#include "Aether/Items.h"
#include "Aether/Mesh.h"

namespace aether {
namespace {
const Col kSteel{.32f, .35f, .39f}, kWood{.27f, .17f, .09f}, kCloth{.20f, .22f, .27f, 0}, kTwine{.30f, .22f, .12f}, kBrass{.60f, .43f, .17f};
void blade(Kit& k, V3 a, V3 b, float w, Col glow) { const V3 d = norm(b - a), s{0, 1, 0}, m = mix(a, b, .8f); for (float q : {-1.f, 1.f}) { const V3 n{q * .012f, 0, 0}; k.triFace(Mat::Iron, a + s * w, q > 0 ? m + s * w : a + n, q > 0 ? a + n : m + s * w, kSteel * 1.5f); k.triFace(Mat::Iron, a - s * w, q > 0 ? a + n : m - s * w, q > 0 ? m - s * w : a + n, kSteel * 1.2f); k.triFace(Mat::Iron, m + s * w, q > 0 ? b : a + n, q > 0 ? a + n : b, kSteel * 1.7f); k.triFace(Mat::Iron, m - s * w, q > 0 ? a + n : b, q > 0 ? b : a + n, kSteel * 1.4f); } k.path(Mat::Glow, {a + d * .02f, m, b}, .006f, 5, glow, .002f); }
void grip(Kit& k, float z0, float z1, float r) { k.tube(Mat::Timber, {0, 0, z0}, {0, 0, z1}, r, r * .92f, 8, kWood); }
void weapon(Kit& k, Arm a, Col c) {
	switch (a) {
	case Arm::Sword: grip(k, -.36f, -.2f, .016f); k.beam(Mat::Brass, {0, -.09f, -.19f}, {0, .09f, -.19f}, .022f, .02f, kBrass); blade(k, {0, 0, -.18f}, {0, 0, .42f}, .028f, c); break;
	case Arm::Great: grip(k, -.5f, -.22f, .019f); k.beam(Mat::Iron, {0, -.13f, -.2f}, {0, .13f, -.2f}, .03f, .026f, kSteel); blade(k, {0, 0, -.19f}, {0, 0, .6f}, .058f, c); break;
	case Arm::Twin: for (float s : {-1.f, 1.f}) { Kit q(k.g, k.xf * Xf{{0, s * .1f, 0}, qRoll(s * .38f)}, 3); q.collide = false; grip(q, -.28f, -.15f, .014f); q.beam(Mat::Brass, {0, -.045f, -.14f}, {0, .045f, -.14f}, .018f, .016f, kBrass); blade(q, {0, 0, -.13f}, {0, 0, .3f}, .022f, c); } break;
	case Arm::Spear: grip(k, -.62f, .34f, .014f); k.lathe(Mat::Brass, {0, 0, .32f}, {{.015f, 0}, {.024f, .02f}, {.016f, .06f}}, 10, kBrass); blade(k, {0, 0, .37f}, {0, 0, .66f}, .034f, c); break;
	case Arm::Hammer: grip(k, -.46f, .3f, .018f); k.lathe(Mat::Iron, {0, -.17f, .3f}, {{0, 0}, {.075f, 0}, {.085f, .02f}, {.062f, .07f}, {.062f, .27f}, {.085f, .32f}, {.075f, .34f}, {0, .34f}}, 14, kSteel, Quat::between({0, 0, 1}, {0, 1, 0})); for (float s : {-.11f, .11f}) k.lathe(Mat::Glow, {0, s, .3f}, {{.064f, -.008f}, {.068f, 0}, {.064f, .008f}}, 16, c, Quat::between({0, 0, 1}, {0, 1, 0})); break;
	case Arm::Bow: { std::vector<V3> p; for (int i = 0; i <= 16; ++i) { const float t = float(i) / 8 - 1; p.push_back({0, .20f * (1 - t * t) - .06f * std::exp(-t * t * 18), .55f * t}); } k.path(Mat::Timber, p, .015f, 8, kWood * 1.3f, .007f); k.path(Mat::Glow, {p.front(), {0, -.01f, 0}, p.back()}, .003f, 4, c); break; }
	case Arm::Staff: grip(k, -.62f, .42f, .016f); for (int i = 0; i < 3; ++i) { std::vector<V3> p; for (int j = 0; j <= 9; ++j) { const float t = float(j) / 9; p.push_back(yawDir(kTau * float(i) / 3 + t * 1.5f) * (.10f * std::sin(kPi * t * .9f)) + V3{0, 0, .38f + .27f * t}); } k.path(Mat::Timber, p, .010f, 6, kWood * 1.4f, .004f); } k.sphere(Mat::Glow, {0, 0, .53f}, {.045f, .045f, .045f}, 12, c); break;
	default: { grip(k, -.6f, .42f, .015f); std::vector<V3> in; for (int i = 0; i <= 9; ++i) { const float t = float(i) / 9; in.push_back({0, .42f * t, .42f + .12f * std::sin(kPi * .75f * t) - .10f * t}); } for (size_t i = 0; i + 1 < in.size(); ++i) { const float w0 = .06f * (1 - float(i) / 9), w1 = .06f * (1 - float(i + 1) / 9); const V3 d0{0, 0, -w0}, d1{0, 0, -w1}; k.triFace(Mat::Iron, in[i], in[i + 1], in[i] + d0, kSteel * 1.5f); k.triFace(Mat::Iron, in[i + 1], in[i + 1] + d1, in[i] + d0, kSteel * 1.5f); k.triFace(Mat::Iron, in[i + 1], in[i], in[i] + d0, kSteel * 1.2f); k.triFace(Mat::Iron, in[i + 1] + d1, in[i + 1], in[i] + d0, kSteel * 1.2f); } k.path(Mat::Glow, in, .005f, 5, c, .002f); break; } }
}
void bundle(Kit& k, Col c) { // gefaltetes Tuch, darueber eine leuchtende Schnur mit Knoten
	for (int i = 0; i < 3; ++i) k.sphere(Mat::Leather, {0, 0, -.10f + .062f * float(i)}, {.17f - .016f * float(i), .125f - .010f * float(i), .045f}, 16, k.vary(i == 1 ? kCloth * 1.5f : kCloth, .1f)); std::vector<V3> a, b; for (int i = 0; i <= 24; ++i) { const float w = kTau * float(i) / 24; a.push_back({std::cos(w) * .172f, .02f * std::sin(w * 2), -.038f + std::sin(w) * .115f}); b.push_back({.02f * std::sin(w * 2), std::cos(w) * .130f, -.038f + std::sin(w) * .115f}); }
	k.path(Mat::Glow, a, .007f, 5, c * .9f); k.path(Mat::Glow, b, .007f, 5, c * .9f); for (float s : {-1.f, 1.f}) { std::vector<V3> p; for (int i = 0; i <= 10; ++i) { const float w = kPi * float(i) / 10; p.push_back({s * .075f * std::sin(w), s * .02f * std::sin(w), .078f + .045f * (1 - std::cos(w)) * std::sin(w * .8f)}); } k.path(Mat::Rope, p, .008f, 5, kTwine); }
}
void charm(Kit& k, Col c) { k.lathe(Mat::Brass, {0, 0, 0}, {{.055f, -.012f}, {.085f, -.012f}, {.092f, 0}, {.085f, .012f}, {.055f, .012f}}, 22, kBrass, Quat::between({0, 0, 1}, {1, 0, 0})); k.sphere(Mat::Glow, {}, {.02f, .045f, .045f}, 14, c); for (int i = 0; i < 6; ++i) { const V3 d{0, std::cos(kTau * float(i) / 6), std::sin(kTau * float(i) / 6)}; k.path(Mat::Glow, {d * .048f, d * .078f}, .004f, 4, c * .8f); } std::vector<V3> p; for (int i = 0; i <= 12; ++i) { const float w = kPi * float(i) / 12; p.push_back({0, .055f * std::cos(w), .085f + .16f * std::sin(w)}); } k.path(Mat::Rope, p, .005f, 5, kTwine); }
} // namespace

void dropGeo(const Drop& d, float time, Geo& out) {
	const float s = smooth(0, .4f, d.t), t = time * .9f + float(d.id) * 1.7f; const Col c = mix(rarityCol(d.gear.rar), {1, 1, 1, 1}, .15f); const bool w = d.gear.weapon(), c2 = d.gear.fits(GearSlot::CharmA); Kit k(out, {d.at + V3{0, 0, (w ? .55f : c2 ? .3f : .12f) * s + .04f * std::sin(t * 1.7f)}, qYaw(t) * qRoll(w ? .16f : 0.f)}, uint32_t(d.id)); k.collide = false; if (w) weapon(k, d.gear.arm(), c); else if (c2) charm(k, c); else bundle(k, c);
}
} // namespace aether
