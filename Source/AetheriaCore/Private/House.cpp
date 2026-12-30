#include "Aether/World.h"

namespace aether {

Col glassOut(const Kit& k) { const V3 d = k.xf.dir({0, 1, 0}); return {.5f + .5f * d.x, .5f + .5f * d.y, 1, 1}; } // Fensterscheibe: Farbe traegt die Richtung nach draussen (siehe Glas im Shader)
static const Col kTrimDark = hex(0x4a3324);
void blumen(Kit& k, V3 p, float hx, float hy, float h, int n, uint32_t seed, V3 vorn); // FolkDetail.cpp

// Rechteck mit rechteckigen Aussparungen in Streifen zerlegen
struct Hole { float x0, x1, z0, z1; };
template <class F> static void cutRect(float x0, float x1, float z0, float z1, std::vector<Hole> hs, F&& put) {
	std::sort(hs.begin(), hs.end(), [](const Hole& a, const Hole& b) { return a.x0 < b.x0; }); float x = x0;
	for (const Hole& h : hs) {
		if (h.x1 <= x0 || h.x0 >= x1) continue; if (h.x0 > x) put(x, h.x0, z0, z1);
		if (h.z0 > z0) put(h.x0, h.x1, z0, std::min(h.z0, z1)); if (h.z1 < z1) put(h.x0, h.x1, h.z1, z1); x = std::max(x, h.x1);
	}
	if (x < x1) put(x, x1, z0, z1);
}

void makeDoor(World& w, Kit& wall, float pos, float z, float dw, float dh, const std::string& id, Col paint);
void makeDoor(World& w, Kit& wall, float pos, float z, float dw, float dh, const std::string& id, Col paint) {
	Dyn d; d.id = "door." + id; d.rest = wall.xf * Xf{{pos - dw * .5f, -.06f, z + .02f}, {}};
	Kit k(d.geo, {}, uint32_t(d.rest.p.x * 31 + d.rest.p.y * 7)); k.collide = false;
	const int n = std::max(3, int(dw / .2f)); const float bw = dw / float(n);
	for (int i = 0; i < n; ++i) k.box(Mat::Planks, {bw * (float(i) + .5f), 0, dh * .5f}, {bw * .5f - .004f, .025f, dh * .5f - .01f}, k.vary(paint, .1f), .006f);
	for (float zz : {.3f, dh - .35f}) k.box(Mat::Timber, {dw * .5f, .04f, zz}, {dw * .46f, .018f, .07f}, kTrimDark, .006f);
	k.beam(Mat::Timber, {.1f, .04f, .36f}, {dw - .1f, .04f, dh - .42f}, .036f, .1f, kTrimDark, .006f, {0, 1, 0});
	for (float zz : {.3f, dh - .35f}) k.box(Mat::Iron, {.14f, .062f, zz}, {.13f, .006f, .025f}, hex(0x3a3a40));
	for (float s : {-1.f, 1.f}) { k.box(Mat::Brass, {dw - .1f, s * .034f, 1.02f}, {.03f, .006f, .09f}, hex(0xc9964a), .004f); k.tube(Mat::Brass, {dw - .1f, s * .03f, 1.04f}, {dw - .1f, s * .085f, 1.04f}, .012f, .012f, 8, hex(0xd6a658)); k.tube(Mat::Brass, {dw - .1f, s * .08f, 1.04f}, {dw - .22f, s * .08f, 1.03f}, .013f, .01f, 8, hex(0xd6a658)); }
	Door o; o.id = id; o.dyn = int(w.dyn.size()); o.half = {dw * .5f, .05f, dh * .5f}; o.center = d.rest.at({dw * .5f, 0, dh * .5f}); o.yaw = yawOf(d.rest.dir({1, 0, 0}));
	w.dyn.push_back(std::move(d)); w.doors.push_back(o);
}

void windowParts(Kit& w, float x, float z0, float ww, float hh, Col shutter, bool flowers, float T, bool shutters) {
	const bool c0 = w.collide; w.collide = false; const Col fr = w.vary(hex(0xe9dcc2), .06f);
	for (float s : {-1.f, 1.f}) { w.box(Mat::Timber, {x + s * (ww * .5f - .03f), -T * .5f, z0 + hh * .5f}, {.04f, T * .5f + .03f, hh * .5f}, fr, .008f); w.box(Mat::Timber, {x, -T * .5f, z0 + hh * .5f + s * (hh * .5f - .03f)}, {ww * .5f, T * .5f + .03f, .04f}, fr, .008f); }
	w.box(Mat::Timber, {x, -T * .55f, z0 + hh * .5f}, {.018f, .02f, hh * .5f}, fr); w.box(Mat::Timber, {x, -T * .55f, z0 + hh * .62f}, {ww * .5f, .02f, .018f}, fr);
	w.box(Mat::Timber, {x, .07f, z0 - .04f}, {ww * .5f + .1f, .1f, .03f}, w.vary(hex(0x8a6444), .1f), .01f);
	w.quad(Mat::Glass, {x - ww * .5f, -T * .55f, z0}, {x + ww * .5f, -T * .55f, z0}, {x + ww * .5f, -T * .55f, z0 + hh}, {x - ww * .5f, -T * .55f, z0 + hh}, glassOut(w), true);
	{ const uint8_t f0 = w.flags; w.flags = kTriThin | kTriNoClimb; w.colBox({x, -T * .55f, z0 + hh * .5f}, {ww * .5f, .02f, hh * .5f}, Mat::Glass); w.flags = f0; }
	if (shutters) for (float s : {-1.f, 1.f}) { // Laeden, leicht angelehnt
		const float a = .16f + w.rng.range(0, .12f); const float bw = ww * .5f; const V3 hinge{x + s * (ww * .5f + .02f), .04f, z0};
		const V3 dirv{s * std::cos(a), std::sin(a), 0}; const V3 c = hinge + dirv * (bw * .5f) + V3{0, 0, hh * .5f}; const Quat q = lookQuat(dirv * s);
		w.box(Mat::Planks, c, {bw * .5f - .01f, .018f, hh * .5f}, w.vary(shutter, .1f), .006f, q);
		for (float zz : {-.32f, .32f}) w.box(Mat::Planks, c + V3{0, .028f, zz * hh}, {bw * .44f, .012f, .035f}, shutter * .75f, .004f, q);
	}
	if (flowers) {
		w.box(Mat::Planks, {x, .2f, z0 + .03f}, {ww * .48f, .09f, .08f}, w.vary(hex(0x7a5236), .1f), .008f);
		for (float s : {-1.f, 1.f}) w.box(Mat::Planks, {x, .2f + s * .083f, z0 + .118f}, {ww * .49f, .016f, .012f}, hex(0x8a6242), .004f); w.box(Mat::Leather, {x, .2f, z0 + .108f}, {ww * .465f, .072f, .006f}, hex(0x3a281c)); for (float s : {-.7f, .7f}) w.box(Mat::Iron, {x + s * ww * .42f, .135f, z0 - .07f}, {.012f, .09f, .012f}, hex(0x3a3a40), .003f);
		const uint32_t art = uint32_t(int(std::floor(w.xf.p.x * 1.7f + w.xf.p.y * 2.3f + x * 5 + z0 * 3)) & 0xffff); blumen(w, {x, .2f, z0 + .11f}, ww * .45f, .055f, .17f, 20, art, {0, 1, 0});
		for (int i = 0; i < 26 * 5; ++i) w.rng.next(); // so viele Zuege nahmen die alten Blumen, der Rest des Hauses bleibt gleich
	}
	w.collide = c0;
}

void buildHouse(World& world, Geo& g, V3 origin, float yaw, const HouseSpec& s, uint32_t seed) {
	Kit k(g, {origin, qYaw(yaw)}, seed); const float T = .24f; const float hx = s.hx, hy = s.hy; const Col timber = s.trim;
	const FloorSpec& top = s.floors.back(); const float eave = top.z + top.h; auto roofZ = [&](float y) { return eave + (hy - std::fabs(y)) * s.pitch; };
	// Fundament
	if (!s.pit) k.box(Mat::Stone, {0, 0, -.75f}, {hx + .12f, hy + .12f, .74f}, s.face.a > 0 && top.outer != Mat::Planks ? s.face * .9f : hex(0x8d8a86), .05f);
	else { k.boxMinMax(Mat::Stone, {-hx - .12f, -hy - .12f, -1.49f}, {hx + .12f, hy + .12f, s.pitLo.z}, hex(0x8d8a86)); cutRect(-hx - .12f, hx + .12f, -hy - .12f, hy + .12f, {{s.pitLo.x, s.pitHi.x, s.pitLo.y, s.pitHi.y}}, [&](float x0, float x1, float y0, float y1) { k.boxMinMax(Mat::Stone, {x0, y0, s.pitLo.z}, {x1, y1, -.01f}, hex(0x8d8a86)); }); }
	for (size_t fi = 0; fi < s.floors.size(); ++fi) {
		const FloorSpec& f = s.floors[fi]; const bool attic = s.roof && fi + 1 == s.floors.size();
		// Boden
		{ std::vector<Hole> hs; if (f.hole) hs.push_back({f.holeLo.x, f.holeHi.x, f.holeLo.y, f.holeHi.y}); if (fi == 0 && s.pit) hs.push_back({s.pitLo.x, s.pitHi.x, s.pitLo.y, s.pitHi.y});
		  cutRect(-hx + .02f, hx - .02f, -hy + .02f, hy - .02f, hs, [&](float x0, float x1, float y0, float y1) { k.boxMinMax(Mat::Floor, {x0, y0, f.z - .1f}, {x1, y1, f.z}, k.vary(s.boards.a > 0 ? s.boards : hex(fi == 0 ? 0x9a7c5c : 0xb08a62), .04f)); }); }
		if (fi > 0) { // Deckenbalken
			const bool c0 = k.collide; k.collide = false;
			for (float x = -hx + .55f; x < hx - .3f; x += 1.05f) { std::vector<Hole> hs; if (f.hole && x > f.holeLo.x - .1f && x < f.holeHi.x + .1f) hs.push_back({f.holeLo.y, f.holeHi.y, 0, 1}); cutRect(-hy + .1f, hy - .1f, 0, 1, hs, [&](float y0, float y1, float, float) { if (y1 - y0 > .15f) k.box(Mat::Timber, {x, (y0 + y1) * .5f, f.z - .2f}, {.075f, (y1 - y0) * .5f, .1f}, k.vary(timber, .1f), .015f); }); }
			k.collide = c0;
			if (f.hole) { // Gelaender um das Treppenloch, Antritt bei holeLo.x frei
				const V3 a = f.holeLo, b = f.holeHi; const bool fromLow = a.y < 0; const float ry = fromLow ? b.y : a.y; // Raumseite
				for (float x = a.x; x <= b.x + .01f; x += (b.x - a.x) / 3.f) k.box(Mat::Timber, {x, ry, f.z + .5f}, {.04f, .04f, .5f}, timber, .01f);
				k.box(Mat::Timber, {(a.x + b.x) * .5f, ry, f.z + 1.f}, {(b.x - a.x) * .5f + .05f, .045f, .04f}, k.vary(hex(0x8a6040), .05f), .012f); k.box(Mat::Timber, {(a.x + b.x) * .5f, ry, f.z + .55f}, {(b.x - a.x) * .5f, .02f, .03f}, timber);
				k.colBox({(a.x + b.x) * .5f, ry, f.z + .5f}, {(b.x - a.x) * .5f, .03f, .5f}, Mat::Timber);
			}
		}
		for (int wi = 0; wi < 4; ++wi) {
			const bool xw = wi < 2; const float half = xw ? hy : hx; const float out = xw ? hx : hy; static const float yaws[4] = {-kPi * .5f, kPi * .5f, 0, kPi};
			const V3 n = wi == 0 ? V3{1, 0, 0} : wi == 1 ? V3{-1, 0, 0} : wi == 2 ? V3{0, 1, 0} : V3{0, -1, 0};
			Kit w = k.sub(n * out, yaws[wi]); const float sgn = (wi == 0 || wi == 3) ? -1.f : 1.f;
			std::vector<Hole> hs; for (const Opening& o : f.op) if (o.wall == wi) hs.push_back({o.pos * sgn - o.w * .5f, o.pos * sgn + o.w * .5f, o.sill, o.sill + o.h});
			const float in = xw ? half - T + .11f : half, lift = xw ? .004f : 0.f; /* bis unter den Eckpfosten, sonst blitzt der Putz der Nachbarwand durch */ // Stirnwaende stossen innen an
			if (attic && xw) { // Giebel aus senkrechten Brettern bis unter die Dachhaut
				const int nb = int(2 * half / .21f); const float bw = 2 * half / float(nb);
				for (int i = 0; i < nb; ++i) { const float x = -half + bw * (float(i) + .5f); const float zt = roofZ(x) - f.z - .02f; std::vector<Hole> h2; for (const Hole& h : hs) if (x > h.x0 && x < h.x1) h2.push_back({-1, 1, h.z0, h.z1});
					cutRect(0, 1, 0, zt, h2, [&](float, float, float z0, float z1) { if (z1 - z0 < .03f) return; w.box(Mat::Planks, {x, -.05f, f.z + (z0 + z1) * .5f}, {bw * .5f - .004f, .05f, (z1 - z0) * .5f}, w.vary(s.wall, .13f), .008f); const bool c0 = w.collide; w.collide = false; w.box(Mat::Plaster, {x, -T + .06f, f.z + (z0 + z1) * .5f}, {bw * .5f, .06f, (z1 - z0) * .5f}, s.innen.a > 0 ? s.innen : s.boards.a > 0 ? s.face * 1.05f : hex(0xd9c6a4)); w.collide = c0; w.colBox({x, -T * .5f, f.z + (z0 + z1) * .5f}, {bw * .5f, T * .5f, (z1 - z0) * .5f}, Mat::Planks); }); }
			} else {
				cutRect(-in, in, 0, f.h, hs, [&](float x0, float x1, float z0, float z1) {
					const Mat om = f.outer; const bool c0 = w.collide; w.collide = false;
					if (om == Mat::Planks) { // liegende Bretter
						const int nb = std::max(1, int(std::lround((z1 - z0) / .24f))); const float bh = (z1 - z0) / float(nb);
						for (int i = 0; i < nb; ++i) w.box(Mat::Planks, {(x0 + x1) * .5f, -.06f + lift + .012f * float((i + wi) % 2), f.z + z0 + bh * (float(i) + .5f)}, {(x1 - x0) * .5f, .06f, bh * .5f - .003f}, w.vary(s.wall, .11f), .01f);
					} else w.box(om, {(x0 + x1) * .5f, -.06f + lift, f.z + (z0 + z1) * .5f}, {(x1 - x0) * .5f, .06f, (z1 - z0) * .5f}, s.face.a > 0 ? w.vary(s.face, .04f) : om == Mat::Stone ? hex(0x9b958c) : hex(0xeadfc8));
					w.box(om == Mat::Stone ? Mat::Stone : Mat::Plaster, {(x0 + x1) * .5f, -T + .06f, f.z + (z0 + z1) * .5f}, {(x1 - x0) * .5f, .06f, (z1 - z0) * .5f}, om == Mat::Stone ? (s.face.a > 0 ? s.face * 1.12f : hex(0xa8a196)) : om == Mat::Marble ? hex(0xf0e8da) : s.innen.a > 0 ? s.innen : hex(0xe2d2b2));
					w.collide = c0; w.colBox({(x0 + x1) * .5f, -T * .5f, f.z + (z0 + z1) * .5f}, {(x1 - x0) * .5f, T * .5f, (z1 - z0) * .5f}, om);
				});
			}
			{ const bool c0 = w.collide; w.collide = false; // Fachwerk
				if (f.outer != Mat::Stone) {
					if (!(attic && xw)) { std::vector<Hole> h2; for (const Hole& h : hs) if (h.z0 < .1f) h2.push_back(h); cutRect(-half, half, 0, .2f, h2, [&](float x0, float x1, float, float) { w.box(Mat::Timber, {(x0 + x1) * .5f, .02f, f.z + .02f}, {(x1 - x0) * .5f, .1f, .11f}, w.vary(timber, .08f), .018f); }); }
					w.box(Mat::Timber, {0, .02f, f.z + f.h - .1f}, {half, .09f, .1f}, w.vary(timber, .08f), .018f);
					if (!attic) for (float sg : {-1.f, 1.f}) { const float xb = sg * (half - .15f); bool clear = true; for (const Hole& h : hs) if (h.x1 > std::min(xb, xb - sg * 1.05f) && h.x0 < std::max(xb, xb - sg * 1.05f)) clear = false; if (clear) w.beam(Mat::Timber, {xb, .02f, f.z + .15f}, {xb - sg * .95f, .02f, f.z + f.h - .2f}, .13f, .12f, w.vary(timber, .1f), .015f, {0, 1, 0}); }
				}
				w.collide = c0;
			}
			for (const Opening& o : f.op) if (o.wall == wi) {
				const float x = o.pos * sgn; const bool c0 = w.collide; w.collide = false;
				if (o.door) {
					for (float sg : {-1.f, 1.f}) w.box(Mat::Timber, {x + sg * (o.w * .5f + .05f), -T * .5f, f.z + o.h * .5f}, {.07f, T * .5f + .05f, o.h * .5f + .02f}, w.vary(timber, .06f), .014f);
					w.box(Mat::Timber, {x, -T * .5f, f.z + o.h + .06f}, {o.w * .5f + .2f, T * .5f + .08f, .08f}, w.vary(timber, .06f), .018f); w.collide = c0;
					if (o.door[0]) makeDoor(world, w, x, f.z, o.w, o.h, s.id + "." + o.door, s.door.a > 0 ? s.door : hex(0x6f7f63));
				} else if (o.glass) windowParts(w, x, f.z + o.sill, o.w, o.h, s.boards.a > 0 ? s.door * .92f : (seed & 1) ? hex(0x6f8a86) : hex(0x7d8f6a), !attic && w.rng.f() < .7f && s.bloom, T, o.shutters);
				w.collide = c0;
			}
		}
		{ const bool c0 = k.collide; k.collide = false; const float zt = attic ? f.h : f.h; if (f.outer != Mat::Stone) for (float sx : {-1.f, 1.f}) for (float sy : {-1.f, 1.f}) k.box(Mat::Timber, {sx * (hx - .02f), sy * (hy - .02f), f.z + zt * .5f}, {.13f, .13f, zt * .5f}, k.vary(timber, .06f), .025f); k.collide = c0; }
	}
	if (s.chimney) {
		const V3 c = s.chimneyAt; const float zt = roofZ(c.y) + 1.5f; k.box(Mat::Stone, {c.x, c.y, zt * .5f}, {.38f, .38f, zt * .5f}, hex(0x9a8f86), .04f); const bool c0 = k.collide; k.collide = false; k.box(Mat::Stone, {c.x, c.y, zt + .06f}, {.46f, .46f, .07f}, hex(0x7d756e), .03f); for (float sx : {-1.f, 1.f}) k.box(Mat::Stone, {c.x + sx * .3f, c.y, zt + .28f}, {.07f, .36f, .16f}, hex(0x8a8078), .02f); k.box(Mat::Shingle, {c.x, c.y, zt + .47f}, {.5f, .5f, .035f}, hex(0x5c4a40), .01f); k.collide = c0;
	}
	if (!s.roof) return;
	// Dach
	const float over = s.over, gx = hx + .65f; const float cs = 1.f / std::sqrt(1 + s.pitch * s.pitch); const float slope = (hy + over) / cs; const float th = .09f;
	for (float side : {-1.f, 1.f}) {
		const V3 n = norm(V3{0, side * s.pitch, 1}), u = norm(V3{0, -side, s.pitch}); const Quat q = lookQuat({1, 0, 0}, n); const V3 e{0, side * (hy + over), eave - over * s.pitch};
		std::vector<Hole> hs; float h0 = 0, h1 = 0; if (s.hatch && side < 0) { h0 = slope * .42f; h1 = h0 + 1.7f; hs.push_back({s.hatchX - .65f, s.hatchX + .65f, h0, h1}); }
		std::vector<Hole> cut = hs; if (s.vent > 0) cut.push_back({-s.vent, s.vent, slope - .62f, slope + .06f}); // Oeffnung am First
		cutRect(-gx, gx, 0, slope + .05f, cut, [&](float x0, float x1, float a, float b) { k.box(Mat::Planks, e + V3{(x0 + x1) * .5f, 0, 0} + u * ((a + b) * .5f) + n * (th * .5f), {(x1 - x0) * .5f, (b - a) * .5f, th * .5f}, hex(0xa07c55), 0, q); });
		const bool c0 = k.collide; k.collide = false;
		for (float x = -hx + .2f; x <= hx + .3f; x += .95f) { if (!hs.empty() && x > hs[0].x0 - .08f && x < hs[0].x1 + .08f) continue; k.box(Mat::Timber, e + V3{x, 0, 0} + u * (slope * .5f) - n * .07f, {.055f, slope * .5f, .07f}, k.vary(timber, .08f), .012f, q); }
		const int rows = int(slope / .27f) + 1;
		for (int r = 0; r < rows; ++r) {
			const float sl = float(r) * .27f - .06f; float x = -gx - .03f - k.rng.range(0, .12f);
			while (x < gx) {
				const float w = k.rng.range(.17f, .3f), L = .4f + k.rng.range(-.02f, .035f); const float mx = x + w * .5f, ms = sl + L * .5f; x += w + .006f;
				if (!hs.empty() && mx > hs[0].x0 - .06f && mx < hs[0].x1 + .06f && ms > h0 - .1f && ms < h1 + .1f) continue; if (ms > slope + .12f) continue; if (s.vent > 0 && std::fabs(mx) < s.vent + .05f && ms > slope - .78f) continue;
				Col c = k.vary(hex(0x6d6a72), .16f); const float t = k.rng.f(); if (t < .05f) c = k.vary(hex(0xa98a68), .08f); else if (t < .2f) c = k.vary(hex(0x59606b), .1f); else if (t < .3f) c = k.vary(hex(0x6c7458), .1f); if (s.tile.a > 0) c = k.vary(s.tile * (t < .05f ? 1.25f : t < .2f ? .82f : t < .3f ? 1.1f : 1.f), .12f);
				k.box(Mat::Shingle, e + V3{mx, 0, 0} + u * ms + n * (th + .035f + k.rng.range(0, .012f)), {w * .5f, L * .5f, .014f}, c, 0, q * Quat::axis({1, 0, 0}, (side < 0 ? -1.f : 1.f) * .045f + k.rng.range(-.012f, .012f)) * qYaw(k.rng.range(-.02f, .02f)));
			}
		}
		// Ortgang, Traufe, Dachrinne mit Fallrohr
		for (float sx : {-1.f, 1.f}) k.box(Mat::Timber, e + V3{sx * (gx + .03f), 0, 0} + u * (slope * .5f) + n * .02f, {.03f, slope * .5f + .06f, .13f}, k.vary(hex(0x7a5438), .06f), .012f, q);
		{ const V3 a = e + V3{-gx, side * .1f, .0f}, b = e + V3{gx, side * .1f, -.05f}; k.tube(Mat::Brass, a, b, .062f, .062f, 8, hex(0x7f9a8c)); k.path(Mat::Brass, {b + V3{-.25f, 0, 0}, {hx + .15f, side * (hy + .15f), eave - over * s.pitch - .55f}, {hx + .15f, side * (hy + .15f), .25f}, {hx + .4f, side * (hy + .3f), .05f}}, .04f, 7, hex(0x7f9a8c)); }
		if (!hs.empty()) {
			const V3 c = e + V3{s.hatchX, 0, 0} + u * ((h0 + h1) * .5f); for (float sx : {-1.f, 1.f}) k.box(Mat::Timber, c + V3{sx * .69f, 0, 0} + n * .09f, {.05f, (h1 - h0) * .5f + .08f, .13f}, hex(0x8a5f3e), .012f, q);
			for (float sy : {-1.f, 1.f}) k.box(Mat::Timber, c + u * (sy * ((h1 - h0) * .5f + .04f)) + n * .09f, {.7f, .05f, .13f}, hex(0x8a5f3e), .012f, q);
			// offener Deckel, zurueckgeklappt nach oben
			k.box(Mat::Planks, c + u * ((h1 - h0) + .12f) + n * .22f, {.66f, (h1 - h0) * .48f, .025f}, hex(0xb0392e), .01f, q); 
			k.collide = true; k.flags = kTriLadder; const V3 lt = c - u * ((h1 - h0) * .5f - .12f); const float zf = top.z; const V3 lb{s.hatchX, lt.y - .45f * side * 1.f + .0f, zf}; (void)lb;
			const V3 la{s.hatchX, lt.y + .95f, zf}, lc{s.hatchX, lt.y + .12f, lt.z + .25f}; for (float sx : {-.24f, .24f}) k.beam(Mat::Timber, la + V3{sx, 0, 0}, lc + V3{sx, 0, 0}, .05f, .07f, hex(0x9a7048), .01f, {0, 1, 0}); const int nr = std::max(3, int((lc.z - la.z) / .28f)); for (int i = 1; i < nr; ++i) { const V3 p = mix(la, lc, float(i) / float(nr)); k.tube(Mat::Timber, p - V3{.24f, 0, 0}, p + V3{.24f, 0, 0}, .02f, .02f, 6, hex(0xb08a5c)); } k.flags = 0; k.collide = false;
		}
		k.collide = c0;
	}
	{ const bool c0 = k.collide; k.collide = false; const float zr = eave + hy * s.pitch; k.box(Mat::Timber, {0, 0, zr + .15f}, {gx + .05f, .13f, .05f}, hex(0x5a4a42), .02f); k.box(Mat::Timber, {0, 0, zr - .12f}, {hx + .55f, .08f, .11f}, timber, .02f);
	  for (float sx : {-1.f, 1.f}) { k.beam(Mat::Timber, {sx * (gx + .03f), -.32f, zr - .1f}, {sx * (gx + .03f), .1f, zr + .62f}, .04f, .13f, hex(0x7a5438), .012f, {1, 0, 0}); k.beam(Mat::Timber, {sx * (gx + .03f), .32f, zr - .1f}, {sx * (gx + .03f), -.1f, zr + .62f}, .04f, .13f, hex(0x7a5438), .012f, {1, 0, 0}); }
	  k.collide = c0; }
}

} // namespace aether
