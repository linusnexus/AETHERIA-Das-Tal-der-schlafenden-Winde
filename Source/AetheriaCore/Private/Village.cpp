#include "Aether/Folk.h"
#include "Arch.h"
#include <array>

namespace aether {
using namespace layout;
void makeDoor(World& w, Kit& wall, float pos, float z, float dw, float dh, const std::string& id, Col paint);

static const Col kOak = hex(0x8a6040), kPine = hex(0xb08a5c), kDark = hex(0x5a3d2a), kRed = hex(0xc8402c);

void World::buildVillage() {
	Arch A{*this};
	// ---------------------------------------------------------------- Weberei
	{
		Geo& g = geo("weberei"); HouseSpec s; s.id = "weberei"; s.name = "Weberei"; s.hx = kMillHX; s.hy = kMillHY; s.wall = hex(0xa9764a); s.trim = hex(0x6a4630); s.knee = 1.25f; s.over = .8f; s.innen = hex(0xdfe0cc);
		FloorSpec f0{0, kMillF1, {{0, 2.f, 1.05f, 0, 2.1f, "ost"}, {1, -1.f, 1.05f, 0, 2.1f, "west"}, {3, -3.f, .9f, 1.f, 1.1f}, {3, 1.f, .55f, 1.23f, .55f, nullptr, false}, {2, 3.f, .9f, 1.1f, 1.1f}}, false, {}, {}, Mat::Stone};
		FloorSpec f1{kMillF1, kMillF2 - kMillF1, {{3, -3.f, .95f, .85f, 1.2f}, {3, -.6f, .95f, .85f, 1.2f}, {3, 3.4f, .95f, .85f, 1.2f}, {0, -1.2f, .95f, .85f, 1.2f}, {0, 1.6f, .95f, .85f, 1.2f}, {1, -1.6f, .95f, .85f, 1.2f}, {2, 3.f, .95f, .85f, 1.2f}}, true, {-3.4f, 2.6f, 0}, {-.35f, 3.78f, 0}, Mat::Plaster};
		FloorSpec f2{kMillF2, kMillF3 - kMillF2, {{3, -.9f, 1.15f, 0, 2.15f, "balkon"}, {3, -3.2f, 1.1f, .75f, 1.35f}, {3, 2.6f, 1.5f, .75f, 1.35f}, {0, -1.5f, 1.1f, .75f, 1.35f}, {0, 1.4f, 1.1f, .75f, 1.35f}, {1, -1.f, 1.1f, .75f, 1.35f}, {2, 2.9f, 1.1f, .75f, 1.3f}}, true, {-3.4f, 2.6f, 0}, {-.35f, 3.78f, 0}, Mat::Planks};
		FloorSpec f3{kMillF3, 1.25f, {{0, 0, 1.2f, .7f, 1.4f}, {1, 0, 1.2f, .7f, 1.4f}}, true, {-3.4f, 2.6f, 0}, {-.35f, 3.78f, 0}, Mat::Planks};
		s.floors = {f0, f1, f2, f3}; s.hatch = true; s.hatchX = 2.4f; s.chimney = true; s.chimneyAt = {4.1f, 2.9f, 0};
		buildHouse(*this, g, kMill, 0, s, 101);
		Kit k(g, {kMill, {}}, 102);
		for (float z : {0.f, kMillF1}) Arch::stair(k, {.2f, 3.2f, z}, {-3.4f, 3.2f, z + kMillF1}, 1.04f, hex(z > 1 ? 0x6f8f88 : 0xa07850));
		Arch::stair(k, {.2f, 3.2f, kMillF2}, {-3.4f, 3.2f, kMillF3}, 1.04f, hex(0xa07850));
		Arch::rail(k, {-.28f, 2.62f, kMillF3}, {-.28f, 3.7f, kMillF3}, kOak);
		// Balkon ueber dem Rad
		for (float y = -4.12f; y > -5.9f; y -= .2f) k.box(Mat::Floor, {-.2f, y, kMillF2 - .05f}, {4.5f, .097f, .035f}, k.vary(hex(0xa08262), .1f), .008f);
		for (float x : {-4.5f, -1.7f, 1.3f, 4.1f}) { k.beam(Mat::Timber, {x, -3.9f, kMillF2 - .17f}, {x, -5.95f, kMillF2 - .17f}, .14f, .16f, s.trim); const bool c0 = k.collide; k.collide = false; k.beam(Mat::Timber, {x, -4.02f, kMillF2 - 1.6f}, {x, -5.5f, kMillF2 - .22f}, .11f, .11f, s.trim); k.collide = c0; }
		Arch::rail(k, {-4.65f, -5.86f, kMillF2}, {4.25f, -5.86f, kMillF2}, hex(0x94673f), 1.02f); Arch::rail(k, {-4.65f, -4.1f, kMillF2}, {-4.65f, -5.86f, kMillF2}, hex(0x94673f), 1.02f); Arch::rail(k, {4.25f, -5.86f, kMillF2}, {4.25f, -4.1f, kMillF2}, hex(0x94673f), 1.02f);
		{ const bool c0 = k.collide; k.collide = false; for (float x : {-3.8f, 2.4f, 3.6f}) { k.box(Mat::Planks, {x, -5.98f, kMillF2 + .82f}, {.42f, .1f, .1f}, kOak, .01f); k.box(Mat::Leather, {x, -5.98f, kMillF2 + .925f}, {.4f, .08f, .006f}, hex(0x3a281c)); blumen(k, {x, -5.98f, kMillF2 + .925f}, .39f, .06f, .18f, 22, uint32_t(x * 10 + 60), {0, -1, 0}); for (int i = 0; i < 34 * 5; ++i) k.rng.next(); } k.collide = c0; }
		A.lantern(k, {-1.75f, -4.3f, kMillF2 + 1.9f}); A.lantern(k, {5.35f, 1.2f, 2.15f}); A.lantern(k, {-5.35f, -.2f, 2.15f});
		Arch::pennant(k, {-4.6f, -5.8f, kMillF2 + 2.5f}, {4.2f, -5.8f, kMillF2 + 2.5f}, .28f, 15, hex(0xc8402c), hex(0xe8d9b8));
		for (float x : {-4.65f, 4.25f}) { const bool c0 = k.collide; k.collide = false; k.box(Mat::Timber, {x, -5.86f, kMillF2 + 1.6f}, {.05f, .05f, 1.f}, s.trim, .012f); k.collide = c0; }
		// Erdgeschoss: Getriebestube
		Arch::crate(k, {-4.1f, 1.3f, 0}, {.35f, .3f, .28f}, kPine); Arch::crate(k, {-4.15f, .55f, 0}, {.3f, .32f, .24f}, kPine); Arch::barrel(k, {-4.2f, -3.2f, 0}, .32f, .85f, kOak); Arch::barrel(k, {-3.45f, -3.3f, 0}, .3f, .8f, kOak);
		k.box(Mat::Timber, {.45f, -2.6f, .6f}, {.1f, .5f, .6f}, kDark, .02f); k.box(Mat::Timber, {1.55f, -2.6f, .6f}, {.1f, .5f, .6f}, kDark, .02f); k.box(Mat::Timber, {1.f, -2.12f, 1.36f}, {.65f, .06f, .07f}, kDark, .02f); k.box(Mat::Timber, {1.f, -2.3f, 1.86f}, {.65f, .1f, .07f}, kDark, .02f);
		for (float x : {.4f, 1.6f}) k.box(Mat::Timber, {x, -2.3f, 1.35f}, {.06f, .08f, .52f}, kDark, .015f);
		Arch::table(k, {3.6f, -2.9f, 0}, 1.f, .45f, .82f, kOak); Arch::shelf(k, {4.55f, -.6f, 0}, kPi * .5f, .8f, 1.9f, 4, kPine); A.lantern(k, {3.2f, -2.9f, .84f});
		for (int i = 0; i < 5; ++i) k.lathe(Mat::Timber, {2.9f + .28f * float(i), -2.75f, .84f}, {{.0f, 0}, {.1f, 0}, {.1f, .04f}, {.03f, .05f}, {.03f, .16f}, {0, .16f}}, 10, kPine);
		// Wohnstube
		Arch::table(k, {-2.7f, -1.6f, kMillF1}, .95f, .5f, .76f, hex(0xa87a4e)); Arch::bench(k, {-2.7f, -2.5f, kMillF1}, .9f, .18f, kOak); Arch::bench(k, {-2.7f, -.75f, kMillF1}, .9f, .16f, kOak);
		Arch::rug(k, {2.4f, .2f, kMillF1}, 1.4f, .95f, hex(0x8a3a30), hex(0xd8c49a)); k.box(Mat::Stone, {3.3f, 2.9f, kMillF1 + .55f}, {.45f, .5f, .55f}, hex(0x6f8f8a), .05f); k.box(Mat::Glow, {2.84f, 2.9f, kMillF1 + .42f}, {.02f, .2f, .14f}, hex(0xff8a3c)); A.light(k, {2.5f, 2.7f, kMillF1 + .6f}, 5.f, .8f, hex(0xff9a4a), false);
		Arch::shelf(k, {4.55f, .2f, kMillF1}, kPi * .5f, .55f, 1.8f, 4, kOak); for (int i = 0; i < 6; ++i) Arch::pot(k, {4.55f, -.2f + .16f * float(i), kMillF1 + .1f + .58f * float(i % 3) + .02f}, .07f, .16f, k.vary(hex(i & 1 ? 0xb8643e : 0x6f98a0), .1f));
		Arch::books(k, {4.55f, -.25f, kMillF1 + 1.77f}, {0, 1, 0}, 14); Arch::bed(k, {3.6f, -3.1f, kMillF1}, kPi, hex(0x4f7078)); Arch::pot(k, {-2.5f, -1.55f, kMillF1 + .77f}, .1f, .2f, hex(0x6f98a0)); A.lantern(k, {-3.f, -1.6f, kMillF1 + .77f});
		{ const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 4; ++i) k.lathe(Mat::Plaster, {-3.2f + .33f * float(i), -1.4f - .38f * float(i % 2), kMillF1 + .77f}, {{0, 0}, {.05f, 0}, {.1f, .03f}, {.105f, .035f}, {.05f, .012f}, {0, .012f}}, 14, hex(0xe6dcc6)); k.collide = c0; }
		// Webstube: Werktisch, Garn, Stoffballen
		Arch::table(k, {-3.7f, -1.5f, kMillF2}, .55f, 1.25f, .86f, hex(0xa87a4e)); Arch::shelf(k, {-3.f, -3.55f, kMillF2}, 0, .0f, .01f, 2, kOak);
		Arch::shelf(k, {4.55f, -.05f, kMillF2}, kPi * .5f, .65f, 2.f, 4, kOak);
		{ static const uint32_t cs[] = {0xc8402c, 0xe3cfa0, 0x5f7f86, 0x8a9a62, 0xb77a3e, 0x3f5566}; for (int r = 0; r < 3; ++r) for (int i = 0; i < 4; ++i) Arch::bolt(k, {4.5f, -.52f + .31f * float(i), kMillF2 + .24f + .64f * float(r)}, {1, 0, 0}, .34f, .115f, k.vary(hex(cs[(r * 4 + i) % 6]), .08f)); }
		{ const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 9; ++i) { static const uint32_t cs[] = {0xc8402c, 0xe3cfa0, 0x5f7f86, 0xc8402c, 0xb77a3e}; const V3 p{-4.6f, .55f + .16f * float(i), kMillF2 + 2.2f}; k.tube(Mat::Timber, p, p + V3{.12f, 0, 0}, .01f, .01f, 5, kPine); k.lathe(Mat::Cloth, p + V3{.08f, 0, -.42f}, {{.01f, 0}, {.05f, .05f}, {.055f, .3f}, {.012f, .42f}}, 8, {hex(cs[i % 5]).r, hex(cs[i % 5]).g, hex(cs[i % 5]).b, 0}); } k.collide = c0; }
		A.lantern(k, {-3.7f, -.5f, kMillF2 + .87f}); A.lantern(k, {2.6f, 2.f, kMillF2 + 1.9f});
		{ // Webstuhl (feststehender Rahmen)
			const V3 L{.8f, .55f, kMillF2}; const Col c = hex(0x9a6c42); for (float x : {-.85f, .85f}) { for (float y : {-.65f, .65f}) k.box(Mat::Timber, L + V3{x, y, .85f}, {.05f, .05f, .85f}, k.vary(c, .06f), .012f); k.box(Mat::Timber, L + V3{x, 0, 1.68f}, {.05f, .72f, .05f}, c, .012f); k.box(Mat::Timber, L + V3{x, 0, .72f}, {.045f, .68f, .05f}, c, .012f); k.box(Mat::Timber, L + V3{x, 0, .15f}, {.04f, .65f, .04f}, c, .01f); }
			for (float y : {-.65f, .65f}) k.box(Mat::Timber, L + V3{0, y, 1.68f}, {.88f, .045f, .05f}, c, .012f); const bool c0 = k.collide; k.collide = false; k.tube(Mat::Timber, L + V3{-.86f, -.62f, .78f}, L + V3{.86f, -.62f, .78f}, .06f, .06f, 12, hex(0xb8895a)); k.tube(Mat::Timber, L + V3{-.86f, .62f, .78f}, L + V3{.86f, .62f, .78f}, .1f, .1f, 12, hex(0xb8895a)); k.tube(Mat::Cloth, L + V3{-.7f, .62f, .78f}, L + V3{.7f, .62f, .78f}, .125f, .125f, 14, {.82f, .74f, .56f, 0}); k.tube(Mat::Timber, L + V3{-.86f, -.5f, .3f}, L + V3{.86f, -.5f, .3f}, .055f, .055f, 12, hex(0xb8895a)); for (float x : {-.3f, -.1f, .1f, .3f}) k.beam(Mat::Timber, L + V3{x, -.45f, .06f}, L + V3{x, .4f, .16f}, .07f, .025f, c); k.collide = c0; Arch::bench(k, L + V3{0, -1.05f, 0}, .5f, .14f, kOak);
		}
		// Dachboden: Betten, Flachs, Hochwassermarken im Stuhl
		Arch::bed(k, {-3.4f, -1.7f, kMillF3}, 0, hex(0xb05a3c)); Arch::crate(k, {-1.6f, -2.8f, kMillF3}, {.4f, .3f, .28f}, kPine); Arch::crate(k, {4.1f, 1.2f, kMillF3}, {.35f, .45f, .3f}, kPine); A.lantern(k, {-2.f, -1.f, kMillF3 + .01f});
		{ const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 11; ++i) { const float x = -.4f + .4f * float(i); k.lathe(Mat::Grass, {x, .9f, kMillF3 + 1.75f}, {{.16f, 0}, {.09f, .35f}, {.03f, .55f}, {.05f, .7f}}, 9, k.vary(hex(0xcdb877), .12f)); } k.rope({-.6f, .9f, kMillF3 + 2.35f}, {4.f, .9f, kMillF3 + 2.35f}, .05f, .012f, hex(0xc9b48a)); for (int i = 0; i < 4; ++i) k.box(Mat::Glow, {4.7f, -2.2f, kMillF3 + .35f + .17f * float(i)}, {.012f, .13f, .008f}, hex(0x4a6f88) * .25f); k.collide = c0; }
		// Wegenetz
		auto N = [&](const char* id, float x, float y, float z) { A.node(k, id, {x, y, z}); };
		N("web.osttuer", 6.4f, 2, 0); N("web.eg", 3.9f, 1.95f, 0); N("web.eg2", 1.f, 1.2f, 0); N("web.eg3", -2.2f, -1, 0); N("web.westtuer", -6.3f, -1, 0); N("web.t0", .85f, 3.2f, 0); N("web.t0b", -3.95f, 3.2f, kMillF1); N("web.og1a", -3.95f, 1.8f, kMillF1); N("web.wohnen", .6f, 1.8f, kMillF1); N("web.t1", .85f, 3.2f, kMillF1); N("web.t1b", -3.95f, 3.2f, kMillF2); N("web.og2a", -3.9f, 2.0f, kMillF2); N("web.stube", -.9f, -1.3f, kMillF2); N("web.og2b", .85f, 2.05f, kMillF2); N("web.t2", .85f, 3.2f, kMillF2); N("web.t2b", -3.95f, 3.2f, kMillF3); N("web.dach", -1.2f, .6f, kMillF3); N("web.dach1", -3.6f, 1.2f, kMillF3); N("web.balkontuer", -.9f, -3.1f, kMillF2); N("web.balkon", -.9f, -5.f, kMillF2); N("web.og2c", -1.f, 1.9f, kMillF2);
		A.chain({"web.osttuer", "web.eg", "web.eg2", "web.eg3", "web.westtuer"}); A.chain({"web.eg2", "web.t0", "web.t0b", "web.og1a", "web.wohnen", "web.t1", "web.t1b", "web.og2a", "web.og2c", "web.og2b", "web.t2", "web.t2b", "web.dach1", "web.dach"}); A.chain({"web.og2c", "web.stube", "web.balkontuer", "web.balkon"});
		A.place("weberei", "Weberei", "weberei", PlaceKind::Building, kMill, 0, "web.osttuer"); A.place("weberei.getriebe", "Getriebestube", "weberei", PlaceKind::Room, k.xf.at({1, .8f, 0}), 0, "web.eg2"); A.place("weberei.wohnen", "Wohnstube", "weberei", PlaceKind::Room, k.xf.at({.6f, 1.4f, kMillF1}), 1, "web.wohnen"); A.place("weberei.webstube", "Webstube", "weberei", PlaceKind::Room, k.xf.at({-.9f, -1.3f, kMillF2}), 2, "web.stube"); A.place("weberei.dachboden", "Dachboden", "weberei", PlaceKind::Room, k.xf.at({-1.2f, .6f, kMillF3}), 3, "web.dach"); A.place("weberei.balkon", "Balkon", "weberei", PlaceKind::View, k.xf.at({-.9f, -5.f, kMillF2}), 2, "web.balkon"); A.place("weberei.ost", "Osttür", "weberei", PlaceKind::Entrance, k.xf.at({6.f, 2, 0}), 0, "web.osttuer"); A.place("weberei.west", "Westtür", "weberei", PlaceKind::Entrance, k.xf.at({-6.f, -1, 0}), 0, "web.westtuer");
	}
	// ---------------------------------------------------------------- Lagerhaus
	{
		Geo& g = geo("lager"); HouseSpec s; s.id = "lager"; s.name = "Lagerhaus"; s.hx = 4.5f; s.hy = 3.5f; s.wall = hex(0x9a7a58); s.trim = hex(0x574030); s.over = .8f; s.innen = hex(0xc4c0b2);
		FloorSpec f0{0, 3.f, {{3, 0, 1.45f, 0, 2.25f, "tor"}, {0, -1.f, .8f, 1.3f, .9f}, {1, -.6f, .8f, 1.3f, .9f}, {3, 3.f, .8f, 1.3f, .9f}}, false, {}, {}, Mat::Planks}; FloorSpec f1{3.f, 1.3f, {{0, 0, 1.f, .7f, 1.3f}, {1, 0, 1.f, .7f, 1.3f}}, true, {-2.5f, 2.1f, 0}, {.55f, 3.28f, 0}, Mat::Planks}; s.floors = {f0, f1};
		buildHouse(*this, g, kStore, 0, s, 202); Kit k(g, {kStore, {}}, 203);
		Arch::stair(k, {1.2f, 2.7f, 0}, {-2.5f, 2.7f, 3.f}, 1.04f, hex(0x84786a)); Arch::rail(k, {.62f, 2.12f, 3.f}, {.62f, 3.2f, 3.f}, kOak);
		Arch::shelf(k, {-4.f, -2.2f, 0}, kPi * .5f, .95f, 2.3f, 4, kOak); Arch::shelf(k, {-4.f, .9f, 0}, kPi * .5f, .95f, 2.3f, 4, kOak); Arch::shelf(k, {4.f, -2.2f, 0}, kPi * .5f, .95f, 2.3f, 4, kOak); Arch::shelf(k, {4.f, .9f, 0}, kPi * .5f, .95f, 2.3f, 4, kOak);
		static const uint32_t yc[] = {0xe3cfa0, 0xe3cfa0, 0xc8402c, 0x5f7f86};
		for (int r = 0; r < 3; ++r) for (int i = 0; i < 4; ++i) { const bool c0 = k.collide; k.collide = false; const float dick = .78f + .42f * hash2(i * 3 + r, 7); const V3 p{-4.f + .05f * hash2(i, r + 9), -2.85f + .42f * float(i) + .10f * (hash2(r, i + 3) - .5f), .13f + .72f * float(r)}; Col c = k.vary(hex(yc[size_t((i + r * 2) % 4)]), .06f); c.a = 0; if (hash2(i + 5, r * 3 + 1) < .28f) { k.collide = c0; if (r < 2) Arch::crate(k, p, {.17f, .15f, .10f + .05f * float(r)}, kPine); continue; } /* Regale ungleich gefuellt */ k.lathe(Mat::Cloth, p, {{.02f, 0}, {.13f * dick, .02f}, {.15f * dick, .14f}, {.13f * dick, .26f}, {.02f, .28f}}, 12, c); k.tube(Mat::Timber, p, p + V3{0, 0, .33f}, .022f, .022f, 6, kPine); k.collide = c0; }
		for (int r = 0; r < 3; ++r) for (int i = 0; i < 3; ++i) { const V3 p{-4.f, .3f + .58f * float(i), .12f + .72f * float(r)}; const int art = (i * 5 + r * 3) % 7; const Col c = k.rng.f() < .5f ? kPine : kOak; if (art == 1) { for (int j = 0; j < 3; ++j) Arch::bolt(k, p + V3{0, -.15f + .15f * float(j), .09f}, {1, 0, 0}, .34f, .07f, k.vary(hex(j == 1 ? 0x5f8a58 : j ? 0xe0a640 : 0x3f6f8a), .1f)); } else if (art == 5) Arch::pot(k, p, .15f, .34f, k.vary(hex(0x5f7f78), .1f)); else if (art != 3) Arch::crate(k, p, {.16f, .15f + .09f * hash2(i, r), .11f + .08f * hash2(r, i)}, c); }
		for (int r = 0; r < 3; ++r) for (int i = 0; i < 6; ++i) { const float g = hash2(i * 7 + 1, r + 2); const Col c = k.vary(hex(g < .3f ? 0x5f7f78 : g < .6f ? 0xb0714a : 0xc9a878), .15f); if (g > .82f) continue; Arch::pot(k, {4.f, .15f + .28f * float(i) + .05f * (g - .5f), .12f + .72f * float(r)}, .07f + .05f * g, .18f + .20f * hash2(r, i), c); }
		Arch::crate(k, {2.4f, -2.7f, 0}, {.4f, .4f, .35f}, kPine); Arch::crate(k, {2.5f, -2.65f, .7f}, {.3f, .3f, .25f}, kOak); Arch::barrel(k, {-2.6f, -2.9f, 0}, .33f, .9f, kOak); Arch::barrel(k, {-1.9f, -3.f, 0}, .28f, .75f, kPine);
		Arch::crate(k, {3.2f, -1.8f, 3.f}, {.45f, .4f, .3f}, kPine); Arch::crate(k, {3.3f, 1.7f, 3.f}, {.4f, .5f, .3f}, kPine); { const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 8; ++i) k.lathe(Mat::Grass, {-1.f + .45f * float(i), -1.2f, 3.f}, {{.24f, 0}, {.16f, .5f}, {.05f, .72f}, {.1f, .95f}}, 9, k.vary(hex(0xcdb877), .12f)); k.collide = c0; }
		A.lantern(k, {1.1f, -3.7f, 2.2f}); A.lantern(k, {2.4f, -2.7f, 1.21f}); A.lantern(k, {3.2f, -1.8f, 3.61f});
		auto N = [&](const char* id, float x, float y, float z) { A.node(k, id, {x, y, z}); };
		N("lag.tor", 0, -4.8f, 0); N("lag.eg", .3f, -1.4f, 0); N("lag.eg2", 2.1f, 1.f, 0); N("lag.t0", 1.9f, 2.7f, 0); N("lag.t0b", -3.1f, 2.7f, 3.f); N("lag.og1", -3.1f, 1.2f, 3.f); N("lag.og", 0, .4f, 3.f);
		A.chain({"lag.tor", "lag.eg", "lag.eg2", "lag.t0", "lag.t0b", "lag.og1", "lag.og"});
		A.place("lager", "Lagerhaus", "lager", PlaceKind::Building, kStore, 0, "lag.tor"); A.place("lager.halle", "Lagerhalle", "lager", PlaceKind::Room, k.xf.at({.3f, -1.4f, 0}), 0, "lag.eg"); A.place("lager.boden", "Flachsboden", "lager", PlaceKind::Room, k.xf.at({0, .4f, 3.f}), 1, "lag.og"); A.place("lager.tor", "Lagertor", "lager", PlaceKind::Entrance, k.xf.at({0, -4.4f, 0}), 0, "lag.tor");
	}
	// ---------------------------------------------------------------- Zimmerei
	{
		Geo& g = geo("zimmerei"); HouseSpec s; s.id = "zimmerei"; s.name = "Zimmerei"; s.hx = 5; s.hy = 4; s.wall = hex(0xb98a58); s.trim = hex(0x5f4632); s.over = .9f; s.chimney = true; s.chimneyAt = {-4.1f, 2.9f, 0}; s.innen = hex(0xdcb98a);
		FloorSpec f0{0, 3.f, {{3, 1.2f, 3.6f, 0, 2.6f, "", false}, {0, 1.4f, 1.05f, 0, 2.1f, "hof"}, {3, -3.f, 1.2f, 1.f, 1.2f}, {1, -1.f, 1.2f, 1.f, 1.2f}, {2, 3.4f, 1.1f, 1.f, 1.2f}}, false, {}, {}, Mat::Planks}; FloorSpec f1{3.f, 1.3f, {{0, 0, 1.2f, .7f, 1.4f}, {1, 0, 1.2f, .7f, 1.4f}}, true, {-2.f, 2.6f, 0}, {1.15f, 3.78f, 0}, Mat::Planks}; s.floors = {f0, f1};
		buildHouse(*this, g, kCarp, 0, s, 302); Kit k(g, {kCarp, {}}, 303);
		Arch::stair(k, {1.8f, 3.2f, 0}, {-2.f, 3.2f, 3.f}, 1.04f, hex(0xd6ab70)); Arch::rail(k, {1.22f, 2.62f, 3.f}, {1.22f, 3.7f, 3.f}, kOak);
		Arch::table(k, {-3.2f, -1.2f, 0}, .5f, 1.5f, .88f, hex(0xa9825a)); Arch::table(k, {2.6f, .4f, 0}, 1.2f, .42f, .7f, hex(0xa9825a)); k.beam(Mat::Timber, {1.2f, .4f, .8f}, {4.f, .4f, .8f}, .2f, .2f, hex(0xc9a068));
		{ const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 7; ++i) { const V3 p{-4.72f, .02f + .21f * float(i), 1.7f}; /* neben dem Fenster */ k.box(Mat::Iron, p, {.012f, .035f, .16f}, hex(0x8a8f94), .003f); k.box(Mat::Timber, p + V3{.01f, 0, .24f}, {.018f, .025f, .08f}, kOak, .006f); } for (int i = 0; i < 40; ++i) k.box(Mat::Paper, {k.rng.range(-3.5f, 3.5f), k.rng.range(-2.6f, 2.2f), .008f}, {.05f, .015f, .004f}, hex(0xdcb988), 0, qYaw(k.rng.range(0, 6))); k.collide = c0; }
		for (int i = 0; i < 6; ++i) k.beam(Mat::Timber, {-4.6f, -4.9f - .0f * float(i), .15f + .16f * float(i / 2)}, {-1.4f, -4.9f, .15f + .16f * float(i / 2)}, .15f, .14f, k.vary(hex(0xc9a068), .1f));
		for (int i = 0; i < 9; ++i) k.tube(Mat::Bark, {6.4f, -2.4f + .38f * float(i % 4 + (i > 3 ? 0 : 0)) + (i > 6 ? .19f : 0), .2f + .33f * float(i / 4)}, {9.f, -2.4f + .38f * float(i % 4) + (i > 6 ? .19f : 0), .2f + .33f * float(i / 4)}, .18f, .17f, 10, hex(0x7a5c46));
		Arch::bed(k, {3.6f, -1.8f, 3.f}, kPi, hex(0x5a7050)); Arch::table(k, {-3.2f, -.4f, 3.f}, .6f, .45f, .75f, kOak); Arch::shelf(k, {-4.45f, -.0f, 3.f}, kPi * .5f, .01f, .01f, 2, kOak); Arch::books(k, {-3.5f, -.3f, 3.76f}, {1, 0, 0}, 8); Arch::rug(k, {.2f, -.3f, 3.f}, 1.2f, .8f, hex(0x55664a), hex(0xd8c49a));
		{ // Vier Klingen der alten Nachtwache: Brett, Haken, darueber eine kleine Laterne
			k.box(Mat::Timber, {4.745f, -1.75f, 1.56f}, {.03f, .82f, .60f}, hex(0x6a4c34), .012f); const bool c0 = k.collide; k.collide = false; for (float z : {2.13f, .99f}) k.box(Mat::Timber, {4.735f, -1.75f, z}, {.040f, .88f, .035f}, kOak, .008f);
			for (int i = 0; i < 4; ++i) for (float y : {-.44f, .36f}) { const V3 q = bladeRack(i).p - kCarp; k.box(Mat::Brass, {4.695f, -1.75f + y, q.z - .035f}, {.045f, .012f, .012f}, hex(0xc9a25a), .003f); k.box(Mat::Brass, {4.655f, -1.75f + y, q.z - .012f}, {.008f, .012f, .030f}, hex(0xc9a25a), .003f); } k.collide = c0; }
		A.lantern(k, {4.55f, -.62f, 2.05f});
		A.lantern(k, {3.25f, -4.25f, 2.4f}); A.lantern(k, {-3.2f, -2.4f, .89f}); A.lantern(k, {-3.2f, -.6f, 3.76f});
		auto N = [&](const char* id, float x, float y, float z) { A.node(k, id, {x, y, z}); };
		N("zim.vorn", 1.2f, -5.6f, 0); N("zim.eg", .4f, -1.4f, 0); N("zim.eg2", 1.f, 1.7f, 0); N("zim.hofin", 4.f, 1.5f, 0); N("zim.hof", 6.2f, 1.4f, 0); N("zim.t0", 2.5f, 3.2f, 0); N("zim.t0b", -2.6f, 3.2f, 3.f); N("zim.og1", -2.6f, 1.6f, 3.f); N("zim.og", .2f, .4f, 3.f);
		A.chain({"zim.vorn", "zim.eg", "zim.eg2", "zim.hofin", "zim.hof"}); A.chain({"zim.eg2", "zim.t0", "zim.t0b", "zim.og1", "zim.og"});
		A.place("zimmerei", "Zimmerei", "zimmerei", PlaceKind::Building, kCarp, 0, "zim.vorn"); A.place("zimmerei.werkstatt", "Werkstatt", "zimmerei", PlaceKind::Room, k.xf.at({.4f, -1.4f, 0}), 0, "zim.eg"); A.place("zimmerei.kammer", "Zimmermannskammer", "zimmerei", PlaceKind::Room, k.xf.at({.2f, .4f, 3.f}), 1, "zim.og"); A.place("zimmerei.hof", "Hoftür", "zimmerei", PlaceKind::Entrance, k.xf.at({6.f, 1.4f, 0}), 0, "zim.hof");
	}
	// ---------------------------------------------------------------- Wohnhaus
	{
		Geo& g = geo("wohnhaus"); HouseSpec s; s.id = "wohnhaus"; s.name = "Haus der Botin"; s.hx = 3.8f; s.hy = 3.3f; s.wall = hex(0xc49a68); s.trim = hex(0x6a4630); s.over = .7f; s.chimney = true; s.chimneyAt = {3.f, 2.3f, 0};
		FloorSpec f0{0, 2.7f, {{3, .9f, 1.f, 0, 2.1f, "tuer"}, {3, -1.7f, 1.f, .85f, 1.15f}, {0, -.6f, 1.f, .85f, 1.15f}, {1, -.6f, 1.f, .85f, 1.15f}}, false, {}, {}, Mat::Plaster}; FloorSpec f1{2.7f, 1.25f, {{0, 0, 1.f, .6f, 1.3f}, {1, 0, 1.f, .6f, 1.3f}}, true, {-1.8f, 1.9f, 0}, {.85f, 3.08f, 0}, Mat::Planks}; s.floors = {f0, f1};
		buildHouse(*this, g, kHome, 0, s, 401); Kit k(g, {kHome, {}}, 403);
		Arch::stair(k, {1.4f, 2.5f, 0}, {-1.8f, 2.5f, 2.7f}, 1.02f, hex(0xa07850)); Arch::rail(k, {.92f, 1.92f, 2.7f}, {.92f, 3.f, 2.7f}, kOak);
		Arch::table(k, {-2.f, -1.f, 0}, .7f, .5f, .74f, hex(0xa87a4e)); Arch::bench(k, {-2.f, -1.9f, 0}, .7f, .16f, kOak); Arch::bench(k, {-2.f, -.15f, 0}, .7f, .16f, kOak); k.box(Mat::Stone, {2.95f, 1.6f, .5f}, {.5f, .4f, .5f}, hex(0x8f7a6a), .05f); k.box(Mat::Glow, {2.44f, 1.6f, .4f}, {.02f, .18f, .13f}, hex(0xff8a3c)); A.light(k, {2.f, 1.4f, .6f}, 5.f, .8f, hex(0xff9a4a), false); Arch::pot(k, {2.95f, 1.6f, 1.01f}, .16f, .24f, hex(0x55606a)); Arch::rug(k, {.7f, -.7f, 0}, .9f, .7f, hex(0x5f7f86), hex(0xe3cfa0));
		Arch::bed(k, {2.5f, -1.4f, 2.7f}, kPi, hex(0xc8402c)); Arch::bed(k, {-2.5f, -1.5f, 2.7f}, 0, hex(0x5f7f86)); Arch::crate(k, {.1f, -2.4f, 2.7f}, {.35f, .28f, .24f}, kPine); A.lantern(k, {-2.f, -.9f, .75f}); A.lantern(k, {.1f, -2.4f, 3.19f}); A.lantern(k, {1.75f, -3.5f, 2.f});
		auto N = [&](const char* id, float x, float y, float z) { A.node(k, id, {x, y, z}); };
		N("haus.tuer", .9f, -4.6f, 0); N("haus.eg", .8f, -1.6f, 0); N("haus.eg2", 1.5f, .7f, 0); N("haus.t0", 2.05f, 2.5f, 0); N("haus.t0b", -2.4f, 2.5f, 2.7f); N("haus.og1", -2.4f, 1.1f, 2.7f); N("haus.og", 0, .2f, 2.7f);
		A.chain({"haus.tuer", "haus.eg", "haus.eg2", "haus.t0", "haus.t0b", "haus.og1", "haus.og"});
		A.place("wohnhaus", "Haus der Botin", "wohnhaus", PlaceKind::Building, kHome, 0, "haus.tuer"); A.place("wohnhaus.stube", "Stube", "wohnhaus", PlaceKind::Room, k.xf.at({.8f, -1.2f, 0}), 0, "haus.eg"); A.place("wohnhaus.schlafboden", "Schlafboden", "wohnhaus", PlaceKind::Room, k.xf.at({0, .2f, 2.7f}), 1, "haus.og"); A.place("wohnhaus.tuer", "Haustür", "wohnhaus", PlaceKind::Entrance, k.xf.at({.9f, -4.2f, 0}), 0, "haus.tuer");
	}
	// ---------------------------------------------------------------- Glockenturm
	{
		Geo& g = geo("turm"); Kit k(g, {kTower, {}}, 501); const float H = 4.f, hx = 3.1f, T = .45f; const Col st = hex(0xa39c92);
		k.box(Mat::Stone, {0, 0, -1.f}, {hx + .5f, hx + .5f, .98f}, hex(0x8a857e), .08f);
		const float zf[4] = {0, H, 2 * H, 3 * H}; // 0 Eingang, 1 Zugwerk, 2 Kammer, 3 Galerie
		for (int f = 0; f < 4; ++f) {
			const bool odd = f % 2 == 1; const float z = zf[f]; std::vector<std::array<float, 4>> r;
			if (f == 0) r = {{-hx, hx, -hx, hx}}; else { const float sy = odd ? 1.f : -1.f; const float x0 = odd ? -2.f : -.7f, x1 = odd ? .7f : 2.f; const float y0 = sy > 0 ? 1.55f : -2.65f, y1 = sy > 0 ? 2.65f : -1.55f; r = {{-hx, x0, -hx, hx}, {x1, hx, -hx, hx}, {x0, x1, -hx, y0}, {x0, x1, y1, hx}}; }
			for (auto& q : r) if (q[1] - q[0] > .05f && q[3] - q[2] > .05f) k.boxMinMax(Mat::Floor, {q[0], q[2], z - .12f}, {q[1], q[3], z}, k.vary(hex(0xa08262), .05f));
			if (f > 0) { const bool c0 = k.collide; k.collide = false; for (float x : {-2.4f, 2.4f}) k.box(Mat::Timber, {x, 0, z - .23f}, {.09f, hx - .3f, .11f}, kDark, .02f); k.collide = c0; }
		}
		static const float yaws[4] = {-kPi * .5f, kPi * .5f, 0, kPi};
		for (int f = 0; f < 3; ++f) for (int wi = 0; wi < 4; ++wi) {
			const V3 n = wi == 0 ? V3{1, 0, 0} : wi == 1 ? V3{-1, 0, 0} : wi == 2 ? V3{0, 1, 0} : V3{0, -1, 0}; Kit w = k.sub(n * hx, yaws[wi]); const float z = zf[f];
			const bool door = f == 0 && wi == 1; const float ow = door ? 1.1f : .8f, os = door ? 0.f : 1.4f, oh = door ? 2.2f : 1.3f; const float in = wi < 2 ? hx - T : hx;
			const float seg[4][4] = {{-in, -ow * .5f, 0, H}, {ow * .5f, in, 0, H}, {-ow * .5f, ow * .5f, 0, os}, {-ow * .5f, ow * .5f, os + oh, H}};
			for (const auto& q : seg) if (q[3] - q[2] > .02f) w.box(Mat::Stone, {(q[0] + q[1]) * .5f, -T * .5f, z + (q[2] + q[3]) * .5f}, {(q[1] - q[0]) * .5f, T * .5f, (q[3] - q[2]) * .5f}, w.vary(st, .03f));
			const bool c0 = w.collide; w.collide = false; w.box(Mat::Stone, {0, .04f, z + os + oh + .14f}, {ow * .5f + .22f, .08f, .15f}, w.vary(hex(0xb8b0a4), .04f), .03f); for (float sg : {-1.f, 1.f}) w.box(Mat::Stone, {sg * (ow * .5f + .11f), .035f, z + os + oh * .5f}, {.11f, .07f, oh * .5f}, w.vary(hex(0xb8b0a4), .04f), .03f);
			for (float sg : {-1.f, 1.f}) for (int i = 0; i < 9; ++i) w.box(Mat::Stone, {sg * (hx - .2f - .1f * float(i % 2)), .035f, z + .22f + .444f * float(i)}, {.24f + .1f * float(i % 2), .06f, .2f}, w.vary(hex(0xb0a89c), .06f), .035f);
			w.collide = c0;
			if (door) makeDoor(*this, w, 0, z, ow, oh, "turm.tuer", hex(0x7a4a38));
			else { w.collide = false; w.quad(Mat::Glass, {-ow * .5f, -.2f, z + os}, {ow * .5f, -.2f, z + os}, {ow * .5f, -.2f, z + os + oh}, {-ow * .5f, -.2f, z + os + oh}, glassOut(w), true); w.box(Mat::Timber, {0, -.2f, z + os + oh * .5f}, {.02f, .025f, oh * .5f}, kDark); w.box(Mat::Timber, {0, -.2f, z + os + oh * .6f}, {ow * .5f, .025f, .02f}, kDark); w.collide = true; w.flags = kTriThin | kTriNoClimb; w.colBox({0, -.2f, z + os + oh * .5f}, {ow * .5f, .02f, oh * .5f}, Mat::Glass); }
		}
		Arch::stair(k, {2.2f, 2.1f, 0}, {-2.f, 2.1f, H}, 1.f, hex(0x9a7a5a)); Arch::stair(k, {-2.2f, -2.1f, H}, {2.f, -2.1f, 2 * H}, 1.f, hex(0x9a7a5a)); Arch::stair(k, {2.2f, 2.1f, 2 * H}, {-2.f, 2.1f, 3 * H}, 1.f, hex(0x9a7a5a));
		for (int f = 1; f < 4; ++f) { const float sy = f % 2 ? 1.f : -1.f, x0 = f % 2 ? -2.f : -.7f, x1 = f % 2 ? .7f : 2.f; Arch::rail(k, {x0, sy * 1.5f, zf[f]}, {x1, sy * 1.5f, zf[f]}, kOak); const float xe = f % 2 ? .78f : -.78f; if (f == 3) Arch::rail(k, {xe, 1.5f, zf[f]}, {xe, 2.6f, zf[f]}, kOak); }
		// Galerie: umlaufender Balkon, vier Pfosten, Helm
		const float zg = 3 * H, R = 4.5f; k.boxMinMax(Mat::Floor, {-R, -R, zg - .14f}, {R, -hx, zg}, hex(0x9a7c5c)); k.boxMinMax(Mat::Floor, {-R, hx, zg - .14f}, {R, R, zg}, hex(0x9a7c5c)); k.boxMinMax(Mat::Floor, {-R, -hx, zg - .14f}, {-hx, hx, zg}, hex(0x9a7c5c)); k.boxMinMax(Mat::Floor, {hx, -hx, zg - .14f}, {R, hx, zg}, hex(0x9a7c5c));
		{ // Alte Steigleiter der Gloecknerin an der Nordostseite, Luecke im Gelaender
			k.flags = kTriLadder; for (float x : {-.3f, .3f}) k.box(Mat::Timber, {x, R + .1f, zg * .5f + .45f}, {.04f, .05f, zg * .5f + .5f}, hex(0x7a5f45), .01f); for (float z = .3f; z < zg - .05f; z += .3f) k.box(Mat::Timber, {0, R + .1f, z}, {.28f, .035f, .025f}, k.vary(hex(0x9a7a58), .1f), .008f); k.colBox({0, R + .12f, zg * .5f - .05f}, {.3f, .03f, zg * .5f - .06f}, Mat::Timber); k.flags = 0;
			const bool c0 = k.collide; k.collide = false; for (float z : {3.f, 6.5f}) for (float x : {-.3f, .3f}) k.beam(Mat::Timber, {x, hx, z + .5f}, {x, R + .08f, z}, .08f, .08f, kDark, .01f); k.collide = c0; }
		for (float sg : {-1.f, 1.f}) { if (sg < 0) Arch::rail(k, {-R + .1f, sg * (R - .1f), zg}, {R - .1f, sg * (R - .1f), zg}, hex(0x94673f), 1.f); else { Arch::rail(k, {-R + .1f, R - .1f, zg}, {-2.98f, R - .1f, zg}, hex(0x94673f), 1.f); Arch::rail(k, {-1.22f, R - .1f, zg}, {-.6f, R - .1f, zg}, hex(0x94673f), 1.f); Arch::rail(k, {.6f, R - .1f, zg}, {R - .1f, R - .1f, zg}, hex(0x94673f), 1.f); } if (sg > 0) Arch::rail(k, {R - .1f, -R + .1f, zg}, {R - .1f, R - .1f, zg}, hex(0x94673f), 1.f); else { Arch::rail(k, {-R + .1f, -R + .1f, zg}, {-R + .1f, -3.33f, zg}, hex(0x94673f), 1.f); Arch::rail(k, {-R + .1f, -1.57f, zg}, {-R + .1f, -.12f, zg}, hex(0x94673f), 1.f); Arch::rail(k, {-R + .1f, 1.52f, zg}, {-R + .1f, R - .1f, zg}, hex(0x94673f), 1.f); /* dazwischen: Steg der Gondel oder Gelaender, siehe Build.cpp */ } const bool c0 = k.collide; k.collide = false; for (float t : {-2.6f, 0.f, 2.6f}) { k.beam(Mat::Timber, {t, sg * hx, zg - 1.4f}, {t, sg * (R - .15f), zg - .16f}, .14f, .14f, kDark, .02f); k.beam(Mat::Timber, {sg * hx, t, zg - 1.4f}, {sg * (R - .15f), t, zg - .16f}, .14f, .14f, kDark, .02f); } k.collide = c0; }
		for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) k.box(Mat::Timber, {x * 2.75f, y * 2.75f, zg + 1.6f}, {.16f, .16f, 1.6f}, hex(0x6a4a34), .03f);
		{ const float zr = zg + 3.2f, E = 5.1f, top = 6.2f; const V3 ap{0, 0, zr + top}; const bool c0 = k.collide; for (float sg : {-1.f, 1.f}) { k.box(Mat::Timber, {0, sg * 2.75f, zr}, {3.1f, .14f, .16f}, hex(0x6a4a34), .025f); k.box(Mat::Timber, {sg * 2.75f, 0, zr}, {.14f, 3.1f, .16f}, hex(0x6a4a34), .025f); }
		  const V3 c[4] = {{-E, -E, zr - .5f}, {E, -E, zr - .5f}, {E, E, zr - .5f}, {-E, E, zr - .5f}};
		  for (int i = 0; i < 4; ++i) { const V3 a = c[i], b = c[(i + 1) % 4]; k.collide = true; k.triFace(Mat::Planks, a, b, ap, hex(0x8a6a4c)); k.collide = false; k.triFace(Mat::Planks, b, a, ap - V3{0, 0, .1f}, hex(0x8a6a4c)); const V3 n = norm(cross(b - a, ap - a)), u = norm(ap - (a + b) * .5f), ex = norm(b - a); const float sl = len(ap - (a + b) * .5f); const Quat q = lookQuat(ex, n); const int rows = int(sl / .27f);
		    for (int r = 0; r < rows; ++r) { const float s0 = float(r) * .27f + .1f; const float hw = E * (1 - s0 / sl); float x = -hw; while (x < hw) { const float sw = k.rng.range(.18f, .3f); Col cc = k.vary(hex(0x5f6672), .16f); if (k.rng.f() < .08f) cc = k.vary(hex(0xa98a68), .08f); const float xm = std::min(x + sw * .5f, hw); k.box(Mat::Shingle, (a + b) * .5f + ex * xm + u * s0 + n * (.04f + k.rng.range(0, .012f)), {std::min(sw, hw - x + .02f) * .5f, .2f, .014f}, cc, 0, q * Quat::axis({1, 0, 0}, -.045f)); x += sw + .006f; } }
		    k.beam(Mat::Timber, a, ap, .16f, .12f, hex(0x5a4a42), .02f); }
		  k.collide = false; k.tube(Mat::Brass, ap, ap + V3{0, 0, 1.6f}, .05f, .015f, 8, hex(0xc9964a)); k.sphere(Mat::Brass, ap + V3{0, 0, .4f}, {.16f, .16f, .16f}, 12, hex(0xd6a658)); k.collide = c0; }
		k.box(Mat::Timber, {0, 0, zg + 3.02f}, {2.7f, .15f, .15f}, hex(0x5a3d2a), .03f);
		// Fernrohr mit Blick auf den Balkon der Weberei
		{ const V3 tp{-3.85f, 3.6f, zg}; const V3 d = norm(kMill + V3{-.9f, -5.f, kMillF2 + 1.5f} - (kTower + tp + V3{0, 0, 1.55f})); k.tube(Mat::Brass, tp, tp + V3{0, 0, 1.45f}, .05f, .035f, 10, hex(0xb0843e)); k.lathe(Mat::Brass, tp, {{.0f, 0}, {.22f, 0}, {.2f, .05f}, {.05f, .1f}}, 12, hex(0xb0843e)); k.collide = false; const V3 h = tp + V3{0, 0, 1.55f}; k.tube(Mat::Brass, h - d * .45f, h + d * .1f, .045f, .055f, 14, hex(0xd6a658)); k.tube(Mat::Brass, h + d * .1f, h + d * .6f, .065f, .075f, 14, hex(0xc9964a)); k.tube(Mat::Leather, h - d * .2f, h + d * .05f, .06f, .06f, 14, hex(0x6a3a2a)); k.collide = true; }
		// Innenausbau
		Arch::crate(k, {-2.2f, -2.2f, 0}, {.32f, .32f, .3f}, kPine); Arch::barrel(k, {-2.25f, 1.2f, 0}, .28f, .8f, kOak); k.box(Mat::Stone, {.3f, -1.7f, .35f}, {.3f, .3f, .35f}, hex(0x7d786f), .04f);
		Arch::table(k, {2.1f, .8f, H}, .45f, .6f, .8f, kOak); Arch::shelf(k, {2.4f, -.7f, H}, kPi * .5f, .01f, .01f, 2, kOak); Arch::bed(k, {1.5f, -.2f, 2 * H}, kPi * .5f, hex(0x4f5f7a)); Arch::table(k, {-2.1f, .3f, 2 * H}, .4f, .7f, .76f, kOak); Arch::books(k, {-2.2f, -.1f, 2 * H + .77f}, {0, 1, 0}, 12);
		A.lantern(k, {-2.1f, .8f, 2 * H + .77f}); A.lantern(k, {2.1f, .5f, H + .81f}); A.lantern(k, {-3.6f, .8f, 2.4f}); A.lantern(k, {2.4f, 2.4f, zg + 2.2f}); A.lantern(k, {-2.4f, -2.4f, zg + 2.2f});
		auto N = [&](const char* id, float x, float y, float z) { A.node(k, id, {x, y, z}); };
		N("turm.vor", -4.6f, 0, 0); N("turm.eg", -1.4f, 0, 0); N("turm.eg2", 1.6f, .5f, 0); N("turm.t0", 2.6f, 2.05f, 0); N("turm.t0b", -2.32f, 2.05f, H); N("turm.og1", -2.1f, 0, H); N("turm.t1", -2.55f, -2.05f, H); N("turm.t1b", 2.32f, -2.05f, 2 * H); N("turm.og2", 2.35f, .9f + .6f, 2 * H); N("turm.t2", 2.6f, 2.05f, 2 * H); N("turm.t2b", -2.32f, 2.05f, zg); N("turm.gal", -1.9f, .4f, zg); N("turm.galw", -3.8f, 0, zg); N("turm.fern", -3.7f, 2.9f, zg); N("turm.og1b", .6f, .2f, H); N("turm.og2a", 2.45f, -1.2f, 2 * H); N("turm.og2c", -.4f, 1.f, 2 * H);
		A.chain({"turm.vor", "turm.eg", "turm.eg2", "turm.t0", "turm.t0b", "turm.og1", "turm.t1", "turm.t1b", "turm.og2a", "turm.og2", "turm.t2", "turm.t2b", "turm.gal", "turm.galw", "turm.fern"}); A.chain({"turm.og1", "turm.og1b"}); A.chain({"turm.og2", "turm.og2c"}); N("turm.nw", -3.02f, 3.78f, zg); N("turm.sw", -3.8f, -2.45f, zg); N("band.turm.nord", -2.1f, 5.2f, zg); N("band.turm.nord.vor", -2.1f, 3.8f, zg); N("band.turm.sued", -5.2f, -2.45f, zg); A.chain({"turm.fern", "turm.nw", "band.turm.nord.vor", "band.turm.nord"}); A.chain({"turm.galw", "turm.sw", "band.turm.sued"});
		for (int to : {1, 2}) { const BandPost b = bandPost(0, to); bandTongue(k, b.base - kTower, b.yaw, b.len0, 1.42f, hex(0x9a7c5c)); const char* id = to == 1 ? "band.turm.nord" : "band.turm.sued"; A.place(id, to == 1 ? "Webzunge zum Lärchenturm" : "Webzunge zum Klangturm", "turm", PlaceKind::View, b.base + b.dir() * .7f, 3, id); }
		A.place("turm", "Erster Glockenturm", "turm", PlaceKind::Building, kTower, 0, "turm.vor"); A.place("turm.eingang", "Gewichtskammer", "turm", PlaceKind::Room, k.xf.at({-1.4f, 0, 0}), 0, "turm.eg"); A.place("turm.zugwerk", "Zugwerk", "turm", PlaceKind::Room, k.xf.at({.6f, .2f, H}), 1, "turm.og1b"); A.place("turm.kammer", "Kammer der Glöcknerin", "turm", PlaceKind::Room, k.xf.at({-.4f, 1.f, 2 * H}), 2, "turm.og2c"); A.place("turm.galerie", "Glockengalerie", "turm", PlaceKind::View, k.xf.at({-3.8f, 0, zg}), 3, "turm.galw"); A.place("turm.tuer", "Turmtür", "turm", PlaceKind::Entrance, k.xf.at({-4.2f, 0, 0}), 0, "turm.vor");
	}
}

HouseSpec annexSpec(int variant) {
	if (variant >= kAnnexFirstHome) return homeSpec(variant - kAnnexFirstHome, Biome::Larch);
	HouseSpec s; s.id = "anbau"; s.over = .55f; s.trim = hex(0x6a4630); s.atticFloor = false;
	if (variant == 0) { s.name = "Werkstube"; s.hx = 2.6f; s.hy = 2.3f; s.wall = hex(0xb98a58); s.floors = {{0, 2.35f, {{3, .8f, 1.05f, 0, 2.1f, "tuer"}, {3, -1.2f, 1.1f, .8f, 1.2f}, {0, 0, 1.1f, .8f, 1.2f}, {1, 0, 1.1f, .8f, 1.2f}, {2, 0, 1.3f, .8f, 1.2f}}, false, {}, {}, Mat::Planks}}; }
	else if (variant == 1) { s.name = "Schlafstube"; s.hx = 2.3f; s.hy = 2.3f; s.wall = hex(0xc49a68); s.floors = {{0, 2.35f, {{3, 0, 1.05f, 0, 2.1f, "tuer"}, {0, 0, 1.f, .8f, 1.2f}, {1, 0, 1.f, .8f, 1.2f}}, false, {}, {}, Mat::Planks}}; }
	else { s.name = "Färberhalle"; s.hx = 3.4f; s.hy = 2.5f; s.wall = hex(0xa9764a); s.floors = {{0, 2.5f, {{3, 0, 2.6f, 0, 2.2f, "", false}, {0, 0, 1.f, .8f, 1.2f}, {1, 0, 1.05f, 0, 2.1f, "tuer"}, {2, -1.4f, 1.1f, .8f, 1.2f}, {2, 1.4f, 1.1f, .8f, 1.2f}}, false, {}, {}, Mat::Planks}}; }
	return s;
}

} // namespace aether
