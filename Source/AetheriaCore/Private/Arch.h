// Interne Bauhelfer (Moebel, Treppen, Stege)
#pragma once
#include "Aether/World.h"
#include "Aether/Layout.h"

namespace aether {
struct Arch {
	World& w;
	static constexpr float kStepH = .19f;
	void place(const char* id, const char* name, const char* bld, PlaceKind k, V3 p, int floor, const char* navId) { Place q; q.id = id; q.name = name; q.building = bld; q.kind = k; q.p = p; q.floor = floor; q.nav = navId ? w.nav.find(navId) : -1; w.places.push_back(q); }
	int node(const Kit& k, const std::string& id, V3 p) { return w.nav.add(id, k.xf.at(p)); }
	void chain(std::initializer_list<const char*> ids) { const char* a = nullptr; for (const char* b : ids) { if (a) w.nav.link(std::string(a), std::string(b)); a = b; } }
	void light(const Kit& k, V3 p, float r = 6, float pw = 1, Col c = hex(0xffb765), bool night = true) { w.lights.push_back({k.xf.at(p), c, r, pw, night}); }

	static void stair(Kit& k, V3 a, V3 b, float width, Col c, bool stone = false) {
		const V3 d = flat(b - a); const float run = len(d); const V3 u = norm(d), s{-u.y, u.x, 0}; const int n = std::max(2, int(std::ceil((b.z - a.z) / kStepH))); const float r = (b.z - a.z) / float(n), t = run / float(n);
		const Quat q = lookQuat(s); const Mat m = stone ? Mat::Stone : Mat::Floor;
		for (int i = 0; i < n; ++i) { const V3 p = a + u * (t * (float(i) + .5f)) + V3{0, 0, r * float(i + 1) - .03f}; k.box(m, p, {width * .5f, t * .5f + .02f, .03f}, k.vary(c, .08f), .01f, q); if (stone) k.box(m, p - V3{0, 0, .12f}, {width * .5f, t * .5f, .1f}, k.vary(c * .85f, .06f), 0, q); }
		const bool c0 = k.collide; k.collide = false;
		if (!stone) for (float sg : {-1.f, 1.f}) k.beam(Mat::Timber, a + s * (sg * (width * .5f - .03f)) + V3{0, 0, .02f}, b + s * (sg * (width * .5f - .03f)) - V3{0, 0, .14f}, .05f, .24f, k.vary(hex(0x7a5438), .08f), .012f);
		k.collide = c0;
	}
	static void rail(Kit& k, V3 a, V3 b, Col c, float h = 1.f, bool col = true) {
		const float L = len(b - a); const int n = std::max(1, int(L / 1.5f)); const bool c0 = k.collide; k.collide = false; const V3 up{0, 0, 1};
		for (int i = 0; i <= n; ++i) { const V3 p = mix(a, b, float(i) / float(n)); k.box(Mat::Timber, p + up * (h * .5f), {.045f, .045f, h * .5f + .03f}, k.vary(c, .08f), .012f); }
		k.beam(Mat::Timber, a + up * h, b + up * h, .1f, .06f, k.vary(c * 1.1f, .05f), .016f); k.beam(Mat::Timber, a + up * (h * .55f), b + up * (h * .55f), .035f, .07f, k.vary(c, .05f), .01f); k.beam(Mat::Timber, a + up * .14f, b + up * .14f, .035f, .07f, k.vary(c, .05f), .01f);
		k.collide = c0; if (col) { const uint8_t f = k.flags; k.flags = kTriThin; const V3 m = (a + b) * .5f + up * (h * .5f); k.colBox(m, {L * .5f, .03f, h * .5f}, Mat::Timber, lookQuat(flat(b - a))); k.flags = f; }
	}
	void lantern(Kit& k, V3 p, bool lit = true) {
		const bool c0 = k.collide; k.collide = false; k.box(Mat::Iron, p, {.075f, .075f, .012f}, hex(0x35302e), .004f); k.box(Mat::Iron, p + V3{0, 0, .23f}, {.085f, .085f, .015f}, hex(0x35302e), .004f); k.lathe(Mat::Iron, p + V3{0, 0, .245f}, {{.08f, 0}, {.03f, .06f}, {.0f, .075f}}, 8, hex(0x35302e));
		for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) k.box(Mat::Iron, p + V3{x * .066f, y * .066f, .115f}, {.007f, .007f, .115f}, hex(0x35302e));
		k.box(Mat::Glow, p + V3{0, 0, .11f}, {.05f, .05f, .085f}, hex(0xffc06a), .015f); k.collide = c0; if (lit) light(k, p + V3{0, 0, .1f}, 7.f, 1.f);
	}
	static void table(Kit& k, V3 p, float hx, float hy, float h, Col c) { k.box(Mat::Floor, p + V3{0, 0, h - .025f}, {hx, hy, .025f}, k.vary(c, .06f), .012f); const bool c0 = k.collide; k.collide = false; for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) k.box(Mat::Timber, p + V3{x * (hx - .07f), y * (hy - .07f), h * .5f - .025f}, {.04f, .04f, h * .5f - .025f}, k.vary(c * .8f, .06f), .008f); k.collide = c0; }
	static void bench(Kit& k, V3 p, float hx, float hy, Col c) { table(k, p, hx, hy, .45f, c); }
	static void crate(Kit& k, V3 p, V3 h, Col c) { k.box(Mat::Planks, p + V3{0, 0, h.z}, h, k.vary(c, .12f), .012f); const bool c0 = k.collide; k.collide = false; for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) k.box(Mat::Timber, p + V3{x * h.x, y * h.y, h.z}, {.025f, .025f, h.z + .01f}, k.vary(c * .7f, .06f), .006f); k.collide = c0; }
	static void barrel(Kit& k, V3 p, float r, float h, Col c) { k.lathe(Mat::Planks, p, {{0, 0}, {r * .82f, 0}, {r * .97f, h * .3f}, {r, h * .5f}, {r * .97f, h * .7f}, {r * .82f, h}, {r * .76f, h}, {r * .76f, h - .03f}, {0, h - .03f}}, 14, k.vary(c, .1f)); const bool c0 = k.collide; k.collide = false; for (float z : {.18f, .82f}) k.lathe(Mat::Iron, p, {{r * .9f, h * z - .025f}, {r * .93f, h * z - .02f}, {r * .95f, h * z + .02f}, {r * .9f, h * z + .025f}}, 14, hex(0x44403e)); k.collide = c0; }
	static void shelf(Kit& k, V3 p, float yaw, float hw, float h, int n, Col c) { Kit q = k.sub(p, yaw); for (float s : {-1.f, 1.f}) q.box(Mat::Timber, {s * hw, 0, h * .5f}, {.025f, .2f, h * .5f}, q.vary(c, .06f), .006f); for (int i = 0; i < n; ++i) q.box(Mat::Floor, {0, 0, .1f + (h - .15f) * float(i) / float(n - 1)}, {hw, .2f, .018f}, q.vary(c, .06f), .005f); k.rng = q.rng; }
	static void bolt(Kit& k, V3 p, V3 dir, float L, float r, Col c) { const bool c0 = k.collide; k.collide = false; k.tube(Mat::Cloth, p - dir * (L * .5f), p + dir * (L * .5f), r, r, 14, {c.r, c.g, c.b, 0}); k.tube(Mat::Timber, p - dir * (L * .5f + .05f), p + dir * (L * .5f + .05f), .02f, .02f, 6, hex(0x9a7048)); k.collide = c0; }
	static void bed(Kit& k, V3 p, float yaw, Col blanket) { Kit q = k.sub(p, yaw); q.box(Mat::Timber, {0, 0, .2f}, {1.f, .48f, .06f}, hex(0x8a6040), .015f); q.box(Mat::Planks, {-1.f, 0, .45f}, {.03f, .5f, .45f}, hex(0x8a6040), .015f); q.box(Mat::Planks, {1.f, 0, .3f}, {.03f, .5f, .3f}, hex(0x8a6040), .015f); q.box(Mat::Cloth, {0, 0, .36f}, {.96f, .45f, .1f}, {.86f, .8f, .68f, 0}, .06f); const bool c0 = q.collide; q.collide = false; q.box(Mat::Cloth, {.22f, 0, .45f}, {.74f, .49f, .06f}, {blanket.r, blanket.g, blanket.b, 0}, .05f); q.box(Mat::Cloth, {-.72f, 0, .5f}, {.18f, .32f, .07f}, {.93f, .9f, .82f, 0}, .06f); q.collide = c0; k.rng = q.rng; }
	static void rug(Kit& k, V3 p, float hx, float hy, Col a, Col b) { const bool c0 = k.collide; k.collide = false; a.a = b.a = 0; k.box(Mat::Cloth, p + V3{0, 0, .008f}, {hx, hy, .008f}, a, .004f); for (float s : {-.8f, -.55f, .55f, .8f}) k.box(Mat::Cloth, p + V3{s * hx, 0, .012f}, {hx * .05f, hy * .96f, .007f}, b, .002f); k.box(Mat::Cloth, p + V3{0, 0, .012f}, {hx * .22f, hx * .22f, .007f}, b, .002f, qYaw(kPi * .25f)); k.collide = c0; }
	static void pot(Kit& k, V3 p, float r, float h, Col c) { k.lathe(Mat::Plaster, p, {{0, 0}, {r * .6f, 0}, {r, h * .4f}, {r * .85f, h * .8f}, {r * .6f, h * .9f}, {r * .7f, h}, {r * .6f, h}, {r * .5f, h * .85f}, {0, h * .8f}}, 14, c); }
	static void books(Kit& k, V3 p, V3 dir, int n) { const bool c0 = k.collide; k.collide = false; static const uint32_t cs[] = {0x7a3b34, 0x3f5a66, 0x8a7440, 0x55664a, 0x6a4a66, 0xb8a888}; float x = 0; for (int i = 0; i < n; ++i) { const float t = k.rng.range(.018f, .035f), h = k.rng.range(.09f, .13f); k.box(Mat::Leather, p + dir * (x + t) + V3{0, 0, h}, {t, .075f, h}, k.vary(hex(cs[k.rng.next() % 6]), .1f), .004f, lookQuat(dir) * qRoll(k.rng.range(-.05f, .05f))); x += 2 * t + .003f; } k.collide = c0; }
	// Tuch, das im Wind geht: Alpha = Beweglichkeit (0 oben fest .. 1 unten frei)
	static void cloth(Kit& k, V3 a, V3 b, V3 down, int nu, int nv, Col c, float wave = .05f) {
		Mesh& M = k.g[Mat::Cloth]; const uint32_t base = uint32_t(M.v.size()); const V3 n = norm(cross(b - a, down)); const float U = len(b - a), W = len(down);
		for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) { const float u = float(i) / float(nu), v = float(j) / float(nv); Col q = c; q.a = v; M.add({k.xf.at(mix(a, b, u) + down * v + n * (std::sin(u * 9.f + float(j)) * wave * v)), k.xf.dir(n), u * U, v * W, q}); }
		for (uint32_t j = 0; j < uint32_t(nv); ++j) for (uint32_t i = 0; i < uint32_t(nu); ++i) { const uint32_t s = base + j * uint32_t(nu + 1) + i; M.quad(s, s + 1, s + uint32_t(nu) + 2, s + uint32_t(nu) + 1); }
	}
	static void pennant(Kit& k, V3 a, V3 b, float sag, int n, Col c1, Col c2) { k.rope(a, b, sag, .008f, hex(0xc23b2a), n); for (int i = 0; i < n; ++i) { auto P = [&](float t) { V3 q = mix(a, b, t); q.z -= sag * 4 * t * (1 - t); return q; }; const V3 p0 = P((float(i) + .2f) / float(n)), p1 = P((float(i) + .8f) / float(n)); Mesh& M = k.g[Mat::Cloth]; Col c = i & 1 ? c1 : c2; c.a = 0; const V3 nn = k.xf.dir(norm(cross(p1 - p0, {0, 0, -1}))); const uint32_t s = M.add({k.xf.at(p0), nn, 0, 0, c}); M.add({k.xf.at(p1), nn, .25f, 0, c}); c.a = 1; M.add({k.xf.at((p0 + p1) * .5f - V3{0, 0, .34f}), nn, .12f, .34f, c}); M.tri(s, s + 1, s + 2); } }
};
Col glassOut(const Kit& k); // Farbe einer Fensterscheibe: Richtung nach draussen (+Y des Bausatzes)
void windowParts(Kit& w, float x, float z0, float ww, float hh, Col shutter, bool flowers, float T, bool shutters = true); // Fenster mit Laeden (House.cpp)
void rock(Kit& k, V3 c, V3 r, uint32_t seed, Mat m = Mat::Rock, bool flatTop = false); // Felsbrocken (World.cpp)
Geo maple(uint32_t seed, float H, Col leaf, Col bark = hex(0x8a7768), int lod = 0); Geo bush(uint32_t seed, Col leaf, Col bloom, int lod = 0); Geo larch(uint32_t seed, float H, Col leaf, bool dense, int lod = 0); Geo tuft(uint32_t seed, int blades, float h, Col lo, Col hi, Col flower, int nf, int rispen = 0); /* Flora/Tal.cpp */ void card(Mesh& M, V3 c, V3 ux, V3 uy, V3 n, Col lo, Col hi); float billow(float x, float y);
void crystal(Kit& k, V3 p, V3 dir, float L, float r, Col c); void crystals(Kit& k, V3 p, V3 up, float size, int n, Col c); // Kristall und Gruppe, c.a Leuchtkraft (Isles.cpp)
void bandTongue(Kit& k, V3 at, float yaw, float len0, float back, Col wood); // Webzunge: hier beginnt das Himmelsband (Towers.cpp)
} // namespace aether
