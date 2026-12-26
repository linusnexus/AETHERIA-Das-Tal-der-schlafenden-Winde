// Grundstuecke in der Welt: verwildert, solange sie zu haben sind; danach Zaun, Tor, Kiste und je Stufe ein Stueck mehr. Preise und Regeln stehen in Grund.cpp.
// Bewuchs und Steine kommen aus dem Gebiet ringsum (growPlant), damit der Rand nicht aufhoert, sondern uebergeht.
#include "GrundBau.h"
#include "Aether/Flora.h"
#include "Aether/Folk.h"
#include "Aether/Region.h"
#include "Arch.h"
#include <map>

namespace aether {
namespace {
enum class Fence : uint8_t { Slat, Rope, Wall, Stone, Marble, Spike };
struct Style {
	uint32_t post, board, stone, lo, hi, flower, soil; Mat rockMat; Fence fence; float grass; // Halme je m2
	const char *shrub[3], *herb[4], *rock[2]; float rockS;
};
const Style& styleOf(const LotDef& l) {
	static const Style T[] = {
		{0x6a4a34, 0xa87a4e, 0x8d8a86, 0x3f5a2c, 0x9db565, 0xf2e6c8, 0x4a3524, Mat::Stone, Fence::Slat, 1.9f, {"busch.gruen", "busch.rosa", "busch.hasel"}, {"halm.blau", "halm.weiss", "halm.hoch", "halm.hoch"}, {"fels.klein", "fels.flach"}, 1},
		{0x57422f, 0x8a6a48, 0x7c8478, 0x2c4426, 0x7f9a50, 0xd8e0c0, 0x35291f, Mat::Stone, Fence::Slat, 1.2f, {"nebel.koenigsfarn", "nebel.heidelbeere", "nebel.pestwurz"}, {"nebel.farnteppich", "nebel.leuchtpilze", "nebel.waldsegge", "nebel.schachtelhalm"}, {"nebel.moosblock", "nebel.schieferstapel"}, .5f},
		{0x8a8074, 0xb0a48e, 0xa89f90, 0x6f7a4a, 0xc9c48a, 0xe6a8bc, 0x8f7a58, Mat::Stone, Fence::Rope, 1.f, {"kueste.sanddorn", "kueste.duenenschopf", "kueste.tamariske"}, {"kueste.strandhafer", "kueste.stranddistel", "kueste.grasnelke", "kueste.strandhafer"}, {"kueste.strandblock", "kueste.treibholz"}, .7f},
		{0x7a5a3a, 0xb08a58, 0x9a968c, 0x56702f, 0xc6bf6c, 0x6f8fe0, 0x503a26, Mat::Stone, Fence::Slat, 2.2f, {"gras.ginster", "gras.eselsdistel", "gras.riesenhalm"}, {"gras.margerite", "gras.wiesensalbei", "gras.kornblume", "gras.federgras"}, {"gras.findling", "gras.steinmann"}, .55f},
		{0x4c3a34, 0x8c6a54, 0x8d8078, 0x33432a, 0x7f8e4c, 0xf0a2b8, 0x43302a, Mat::Stone, Fence::Wall, 1.3f, {"dorn.brombeere", "dorn.heckenrose", "dorn.schirmrose"}, {"dorn.dornfarn", "dorn.taubnessel", "dorn.rosenteppich", "dorn.dornfarn"}, {"dorn.dornfels", "dorn.rippe"}, .5f},
		{0x6d6a68, 0x9a948c, 0x8f98a0, 0x56705c, 0xa8c4a4, 0xb8a0f0, 0x5a5a58, Mat::Stone, Fence::Stone, 1.1f, {"glas.klirrgras", "glas.distel", "glas.edelraute"}, {"glas.gratgras", "glas.polster", "glas.steinbrech", "glas.enzian"}, {"glas.glasblock", "glas.schiefer"}, .6f},
		{0x5c5450, 0x8d857c, 0xaab4bc, 0x7f9698, 0xe4eef0, 0xdfeaf6, 0x9aa8b2, Mat::Stone, Fence::Stone, .5f, {"frost.reifbusch", "frost.frostbeere", "frost.wollgras"}, {"frost.reifgras", "frost.silberwurz", "frost.eisplatten", "frost.reifgras"}, {"frost.firnfels", "frost.gletschertisch"}, .5f},
		{0x3a322f, 0x6a5a50, 0x55504e, 0x4a4238, 0xb0a084, 0xff8a3c, 0x2e2826, Mat::Stone, Fence::Stone, .6f, {"asche.kohlebusch", "asche.federgras", "asche.feuerlilie"}, {"asche.aschegras", "asche.feuerkraut", "asche.aschenstern", "asche.aschegras"}, {"asche.lavablock", "asche.basaltsaeulen"}, .5f},
		{0x7a5c40, 0xb8925e, 0xc0a47c, 0x8a7440, 0xd8bc74, 0xf0d088, 0xa8855a, Mat::Stone, Fence::Rope, .6f, {"uhr.unruhbusch", "uhr.stundengras", "uhr.zahnradrose"}, {"uhr.duerrgras", "uhr.zifferblume", "uhr.raederstreu", "uhr.duerrgras"}, {"uhr.sandstein", "uhr.zahnrad"}, .5f},
		{0xd8c49c, 0xe8d8b4, 0xe9dfca, 0x5f8480, 0xe4efe4, 0xfff0c8, 0x6a5846, Mat::Marble, Fence::Marble, 1.8f, {"himmel.busch", "himmel.rose", "himmel.baum"}, {"halm.himmel", "halm.gold", "halm.himmel", "halm.gold"}, {"fels.hell", "fels.hellflach"}, 1},
		{0x453e5a, 0x5c5070, 0x564e6a, 0x14142a, 0x4a4a86, 0x4fe0e8, 0x241e34, Mat::Stone, Fence::Spike, 1.3f, {"tiefe.kristall", "tiefe.pilz", "tiefe.schirm"}, {"halm.tiefe", "tiefe.pilzchen", "halm.tiefe", "tiefe.pilzchen"}, {"fels.tief", "fels.tiefflach"}, 1}};
	static_assert(std::size(T) == size_t(kRegUmbrael) + 1); return T[size_t(l.region)];
}

struct Site {
	const World& w; const LotDef& l; const Style& s; const int stage; const Xf X; Kit k; Rng r; std::map<std::string, std::vector<Geo>> forms;
	Site(const World& W, const LotDef& L, int st, Geo& g) : w(W), l(L), s(styleOf(L)), stage(st), X(lotFrame(W, L)), k(g, {}, uint32_t(9100 + lotNo(L.id) * 17)), r(uint32_t(4100 + lotNo(L.id) * 31)) {}
	float z(float x, float y) const { const V3 q = X.at({x, y, 0}); return folkGround(w, l.realm, q.x, q.y) - X.p.z; }
	V3 on(float x, float y, float up = 0) const { return {x, y, z(x, y) + up}; }
	template <class F> void dry(F&& f) { const bool c = k.collide; k.collide = false; f(); k.collide = c; }
	const std::vector<Geo>& form(const std::string& id) { // Gestalten einer Art: aus der Flora des Gebiets, fuer Tal, Elysara und Umbrael selbst gebaut
		auto& f = forms[id]; if (!f.empty()) return f; if (const int n = plantKind(id); n >= 0) { for (int v = 0; v < std::min(2, plantKinds()[size_t(n)].variants); ++v) { Geo g; growPlant(n, v, 1, g); f.push_back(std::move(g)); } return f; }
		for (uint32_t v = 0; v < 2; ++v) { Geo g; Kit q(g, {}, 40 + v); q.collide = false; const uint32_t sd = 70 + v * 9 + uint32_t(id.size()) * 131;
			if (id == "busch.gruen") g = bush(sd, hex(0x7fa262), hex(0xf0dcd8)); else if (id == "busch.rosa") g = bush(sd, hex(0x6f9468), hex(0xc88a9a)); else if (id == "busch.hasel") g = maple(sd, 2.9f, hex(0x93b05c)); else if (id == "himmel.busch") g = bush(sd, hex(0xa8c8b4), hex(0xfff2d8)); else if (id == "himmel.rose") g = bush(sd, hex(0x9cc0a8), hex(0xf0b0b8)); else if (id == "himmel.baum") g = maple(sd, 3.1f, hex(0xf0dca0), hex(0xd8d0c6));
			else if (id == "halm.blau") g = tuft(sd, 9, .5f, hex(s.lo), hex(s.hi), hex(0x7f8fd8), 5); else if (id == "halm.weiss") g = tuft(sd, 9, .45f, hex(s.lo), hex(s.hi), hex(0xf6f0e2), 5); else if (id == "halm.hoch") g = tuft(sd, 15, .85f, hex(s.lo), hex(0xc4bb78), {}, 0); else if (id == "halm.himmel") g = tuft(sd, 11, .5f, hex(s.lo), hex(s.hi), hex(0xb090e8), 4); else if (id == "halm.gold") g = tuft(sd, 13, .7f, hex(s.lo), hex(0xf0e4b8), hex(0xf2c860), 4); else if (id == "halm.tiefe") g = tuft(sd, 12, .6f, hex(s.lo), hex(s.hi), {}, 0);
			else if (id == "tiefe.kristall") { Col c = v ? hex(0x9a5cff) : hex(0x4fe0e8); c.a = .8f; crystals(q, {}, {0, 0, 1}, 1.05f, 6, c); } else if (id.rfind("tiefe.", 0) == 0) { const bool big = id == "tiefe.schirm"; const float H = big ? 1.5f : id == "tiefe.pilz" ? .8f : .26f; const Col glow = v ? hex(0x9a5cff) : hex(0xff5c9a); for (int i = 0; i < (big ? 3 : 5); ++i) { const float a = q.rng.range(0, kTau), d = i ? q.rng.range(.2f, .5f) * H : 0, h = H * (i ? q.rng.range(.35f, .75f) : 1.f), R = h * .42f; const V3 p{std::cos(a) * d, std::sin(a) * d, 0}; q.tube(Mat::Plaster, p - V3{0, 0, .05f}, p + V3{0, 0, h * .85f}, R * .2f, R * .13f, 7, hex(0xb8b0cc)); Col c = glow; c.a = .75f; q.lathe(Mat::Crystal, p + V3{0, 0, h * .78f}, {{R, 0}, {R * .86f, h * .1f}, {R * .5f, h * .19f}, {0, h * .23f}}, 10, c); q.lathe(Mat::Plaster, p + V3{0, 0, h * .78f}, {{R * .12f, .01f}, {R, 0}}, 10, hex(0x6a5c86)); } }
			else if (id.rfind("fels.", 0) == 0) { q.collide = true; const bool flat = id.find("flach") != std::string::npos; rock(q, {0, 0, flat ? .06f : .2f}, flat ? V3{1.1f, .8f, .3f} : V3{.75f, .62f, .55f}, sd, s.rockMat == Mat::Marble ? Mat::Marble : Mat::Rock); }
			f.push_back(std::move(g)); } return f;
	}
	void put(const std::string& id, float x, float y, float size, float sink = 0) {
		const auto& f = form(id); const Geo& g = f[r.next() % f.size()]; const Xf x0 = k.xf * Xf{on(x, y, -sink), qYaw(r.range(0, kTau))}; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!g.m[m].empty()) k.g.m[m].append(g.m[m], x0, size);
		if (k.collide) for (const Tri& t : g.col) k.g.col.push_back({x0.at(t.a * size), x0.at(t.b * size), x0.at(t.c * size), t.mat, t.flags});
	}
	bool in(const LotPart& p, float x, float y, float m = 0) const { return std::fabs(x - p.c.x) < p.h.x + m && std::fabs(y - p.c.y) < p.h.y + m; }
	bool walk(float x, float y, float m = 0) const { return (std::fabs(y) < 1.05f + m && x > -.5f) || len(V2{x - (l.hx - 2.6f), y - 1.7f}) < .95f + m || len(V2{x - (l.hx + .9f), y - 2.1f}) < .8f + m; } // Weg vom Tor zum Hof, Kiste, Schild

	// ---- Rand
	void marker(float x, float y) { const V3 p = on(x, y); const Mat m = s.rockMat; k.box(m, p + V3{0, 0, .22f}, {.13f, .13f, .42f}, k.vary(hex(s.stone), .08f), .035f, qYaw(r.range(-.2f, .2f))); dry([&] { k.box(m, p + V3{0, 0, .66f}, {.095f, .095f, .05f}, hex(s.stone) * 1.12f, .04f); k.box(Mat::Iron, p + V3{.132f, 0, .36f}, {.004f, .05f, .05f}, hex(0x4a4542), .01f); }); }
	void postAt(V3 p, float h, V2 lean) {
		const V3 t = p + V3{lean.x, lean.y, h}; const Col c = k.vary(hex(s.post), .14f), st = k.vary(hex(s.stone), .1f);
		if (s.fence == Fence::Slat || s.fence == Fence::Rope) { k.tube(Mat::Timber, p - V3{0, 0, .35f}, t, .062f, .054f, 7, c); }
		else if (s.fence == Fence::Marble) { k.box(Mat::Marble, p + V3{0, 0, h * .5f - .1f}, {.075f, .075f, h * .5f + .1f}, st, .015f); dry([&] { k.box(Mat::Marble, p + V3{0, 0, h + .03f}, {.105f, .105f, .035f}, st, .015f); k.sphere(Mat::Brass, p + V3{0, 0, h + .12f}, {.055f, .055f, .055f}, 8, hex(0xd8b04c)); }); }
		else { k.beam(Mat::Stone, p - V3{0, 0, .3f}, t, .17f, .17f, st, .03f); if (s.fence == Fence::Spike) dry([&] { Col g = hex(0x9a5cff); g.a = .7f; crystal(k, t - V3{0, 0, .03f}, {0, 0, 1}, .24f, .045f, g); }); }
	}
	void railOf(V3 a, V3 b, bool low) {
		const Col c = k.vary(hex(s.board), .14f); if (s.fence == Fence::Rope) { k.rope(a, b, .05f, .016f, hex(0xc9b48a), 6); return; }
		if (s.fence == Fence::Marble) { if (!low) k.tube(Mat::Brass, a, b, .022f, .022f, 7, hex(0xd0aa50)); else k.rope(a, b, .03f, .012f, hex(0xe8dcb8), 6); return; }
		k.beam(Mat::Planks, a, b, .035f, low ? .085f : .1f, c, .008f);
	}
	void side(V2 a, V2 b, bool wild) { // eine Seite des Zauns, mit Luecke fuer das Tor auf der Vorderseite
		const float L = len(b - a); const int n = std::max(2, int(std::lround(L / 2.15f))); const V2 d = (b - a) * (1 / L); const auto gate = [&](V2 q) { return q.x > l.hx - .2f && std::fabs(q.y) < 1.5f; }; const float h = s.fence == Fence::Wall ? .85f : 1.02f;
		std::vector<V3> top; std::vector<uint8_t> up; for (int i = 0; i <= n; ++i) { V2 q = a + d * (L * float(i) / float(n)); if (gate(q)) q.y = q.y < 0 ? -1.5f : 1.5f; const bool gone = wild && i && i < n && r.f() < .3f; const V2 lean = wild ? V2{r.range(-.24f, .24f), r.range(-.24f, .24f)} : V2{}; const V3 p = on(q.x, q.y); up.push_back(!gone); top.push_back(p + V3{lean.x, lean.y, h}); if (s.fence != Fence::Wall && !gone && !(gate(q) && !wild)) postAt(p, h, lean); }
		for (int i = 0; i < n; ++i) { const V3 p = top[size_t(i)], q = top[size_t(i + 1)]; if (std::fabs((p.y + q.y) * .5f) < 1.4f && p.x > l.hx - .5f && q.x > l.hx - .5f) continue; const bool whole = up[size_t(i)] && up[size_t(i + 1)];
			if (s.fence == Fence::Wall) { wall(p - V3{0, 0, h}, q - V3{0, 0, h}, wild ? r.range(.18f, .75f) : h, wild); continue; }
			if (!wild) { k.colBox((p + q) * .5f - V3{0, 0, h * .5f}, {len(q - p) * .5f, .05f, h * .5f}, Mat::Timber, qYaw(yawOf(q - p))); dry([&] { railOf(p - V3{0, 0, .12f}, q - V3{0, 0, .12f}, false); railOf(p - V3{0, 0, .56f}, q - V3{0, 0, .56f}, true); }); continue; }
			dry([&] { const float luck = r.f(); if (whole && luck < .4f) { railOf(p - V3{0, 0, .12f}, q - V3{0, 0, .12f}, false); if (r.f() < .4f) railOf(p - V3{0, 0, .56f}, q - V3{0, 0, .56f}, true); } else if (luck < .72f) { V3 e = q - V3{0, 0, h - .04f}; if (up[size_t(i)]) railOf(p - V3{0, 0, .16f}, e, false); else { e = q - V3{r.range(-.3f, .3f), r.range(-.3f, .3f), h - .05f}; railOf(p - V3{0, 0, h - .05f}, e, false); } } }); }
	}
	void wall(V3 a, V3 b, float h, bool wild) { // Trockenmauer aus Lagen
		const float L = len(flat(b - a)); const V3 d = norm(flat(b - a)); const float yaw = yawOf(d); if (!wild || h > .4f) k.colBox((a + b) * .5f + V3{0, 0, h * .5f - .1f}, {L * .5f, .16f, h * .5f + .1f}, Mat::Stone, qYaw(yaw));
		dry([&] { for (float z0 = -.12f; z0 < h - .05f;) { const float lh = k.rng.range(.13f, .2f); for (float t = k.rng.range(-.2f, 0.f); t < L;) { const float w0 = k.rng.range(.24f, .52f); const float m = t + w0 * .5f; if (m > 0 && m < L && !(wild && z0 > .2f && k.rng.f() < .25f)) { V3 c = a + d * m; c.z = mix(a.z, b.z, m / L) + z0 + lh * .5f; k.box(Mat::Stone, c, {w0 * .48f, k.rng.range(.13f, .18f), lh * .48f}, k.vary(hex(s.stone), .13f), .035f, qYaw(yaw + k.rng.range(-.06f, .06f))); } t += w0; } z0 += lh; } });
	}
	void edge(bool wild) {
		const V2 c[4] = {{l.hx, -l.hy}, {l.hx, l.hy}, {-l.hx, l.hy}, {-l.hx, -l.hy}}; side({l.hx, 0}, c[1], wild); side(c[1], c[2], wild); side(c[2], c[3], wild); side(c[3], c[0], wild); side(c[0], {l.hx, 0}, wild);
		const float o = .42f; for (const V2& q : c) marker(q.x + (q.x > 0 ? o : -o), q.y + (q.y > 0 ? o : -o)); marker(0, l.hy + o); marker(0, -l.hy - o);
	}

	// ---- Tor, Schild, Kiste, Wimpel
	void emblem(Kit q) { // Zeichen der Eigenart, aus dem Brett geschnitten
		const Col ink = hex(0x3a2a1c); const auto cut = [&](V3 c, V3 h, float a = 0) { q.box(Mat::Timber, c, h, ink, .004f, Quat::axis({1, 0, 0}, a)); };
		if (l.kind == LotKind::Field) for (int i = -1; i < 2; ++i) { const float y = float(i) * .15f; cut({0, y, -.02f}, {.008f, .01f, .15f}); for (int j = 0; j < 3; ++j) for (float e : {-1.f, 1.f}) cut({0, y + e * .032f, .02f + float(j) * .055f}, {.008f, .012f, .036f}, e * -.6f); }
		else if (l.kind == LotKind::Wood) for (int i = 0; i < 2; ++i) { const float y = i ? .12f : -.1f, e = i ? .8f : 1; cut({0, y, -.12f}, {.008f, .014f, .05f}); for (int j = 0; j < 3; ++j) for (float a : {-1.f, 1.f}) cut({0, y + a * .05f * e, (-.06f + float(j) * .075f) * e}, {.008f, .072f * e * (1 - .2f * float(j)), .014f}, a * -.62f); }
		else if (l.kind == LotKind::Quarry) for (int i = 0; i < 6; ++i) { const int row = i < 3 ? 0 : i < 5 ? 1 : 2, at = row == 0 ? i : row == 1 ? i - 3 : 0; cut({0, (float(at) - float(2 - row) * .5f) * .15f, -.11f + float(row) * .1f}, {.008f, .066f, .042f}); }
		else if (l.kind == LotKind::Crystal) for (int i = -1; i < 2; ++i) { const float H = i ? .1f : .16f; for (float e : {-1.f, 1.f}) cut({0, float(i) * .13f + e * .025f, H - .14f}, {.008f, .012f, H}, e * .16f - float(i) * .28f); }
		else for (int j = 0; j < 3; ++j) for (int i = 0; i < 4; ++i) cut({0, -.18f + float(i) * .12f, .1f - float(j) * .1f}, {.008f, .066f, .014f}, i % 2 ? .38f : -.38f);
	}
	void sign(bool sale) {
		const V3 p = on(l.hx + .9f, 2.1f); Kit q = k.sub(p, 0); const Col post = q.vary(hex(s.post), .1f), board = q.vary(hex(s.board), .06f); for (float y : {-.5f, .5f}) q.box(Mat::Timber, {0, y, .72f}, {.05f, .05f, 1.02f}, post, .015f); q.colBox({0, 0, 1.36f}, {.05f, .55f, .3f}, Mat::Planks);
		q.collide = false; for (int i = 0; i < 3; ++i) q.box(Mat::Planks, {.015f, 0, 1.16f + .2f * float(i)}, {.026f, .6f, .096f}, q.vary(board, .08f), .012f); q.beam(Mat::Timber, {0, -.72f, 1.72f}, {0, .72f, 1.72f}, .09f, .07f, post); for (float e : {-1.f, 1.f}) q.box(Mat::Planks, {e * .12f, 0, 1.8f}, {.17f, .78f, .014f}, q.vary(hex(s.board) * .8f, .06f), .006f, Quat::axis({0, 1, 0}, e * .52f)); emblem(q.sub({.046f, 0, 1.38f}));
		if (sale) { for (float y : {-.16f, .16f}) q.tube(Mat::Rope, {.02f, y, 1.06f}, {.02f, y * .8f, .93f}, .006f, .006f, 5, hex(0xc9b48a)); q.box(Mat::Planks, {.02f, 0, .82f}, {.014f, .27f, .115f}, hex(0xe6d6ac), .01f); q.lathe(Mat::Brass, {.036f, 0, .82f}, {{.07f, 0}, {.07f, .01f}, {.05f, .014f}, {.045f, .008f}, {0, .008f}}, 16, hex(0xd8a83c), lookQuat({0, 0, 1}, {1, 0, 0})); } // Messingmuenze: zu haben
		else { Arch::pennant(q, {.05f, -.62f, 1.7f}, {.05f, .62f, 1.7f}, .1f, 5, hex(0xc8402c), hex(0xe8d9b8)); }
	}
	void gate() {
		const bool stone = s.fence == Fence::Marble || s.fence == Fence::Spike || s.fence == Fence::Stone; const Mat m = s.fence == Fence::Marble ? Mat::Marble : stone ? Mat::Stone : Mat::Timber; const Col c = stone ? hex(s.stone) : hex(s.post); V3 top[2]; int i = 0;
		for (float y : {-1.5f, 1.5f}) { const V3 p = on(l.hx, y); k.box(m, p + V3{0, 0, 1.05f}, {.1f, .1f, 1.35f}, k.vary(c, .06f), .025f); dry([&] { k.box(m, p + V3{0, 0, 2.43f}, {.14f, .14f, .035f}, c * 1.1f, .015f); }); top[i++] = p + V3{0, 0, 2.3f}; }
		dry([&] { Arch::pennant(k, top[0], top[1], .22f, 9, hex(0xc8402c), hex(0xe8d9b8)); // Wimpel: hier wohnt jemand
			const V3 f = on(l.hx - .5f, -2.3f); k.tube(Mat::Timber, f - V3{0, 0, .4f}, f + V3{0, 0, 4.7f}, .06f, .035f, 8, k.vary(hex(s.post), .08f)); k.sphere(Mat::Brass, f + V3{0, 0, 4.76f}, {.07f, .07f, .07f}, 10, hex(0xd8a83c)); Col red = hex(0xc8402c); red.a = 0; Mesh& M = k.g[Mat::Cloth]; const uint32_t b = uint32_t(M.v.size()); const int n = 9; for (int e = 0; e <= n; ++e) { const float t = float(e) / float(n), h = .42f * (1 - t * .82f), sway = std::sin(t * 7) * .1f * t; for (float u : {-1.f, 1.f}) M.add({f + V3{sway - .3f * t, -1.7f * t - .04f, 4.35f - .28f * t * t + u * h * .5f}, {1, 0, 0}, t, u * .5f + .5f, red}); } for (int e = 0; e < n; ++e) { const uint32_t q = b + uint32_t(e) * 2; M.quad(q, q + 1, q + 3, q + 2); M.quad(q, q + 2, q + 3, q + 1); } });
	}
	void chest() {
		Kit q = k.sub(on(l.hx - 2.6f, 1.7f), 0); const Col c = hex(s.board), iron = hex(0x4a4542); q.box(Mat::Stone, {0, 0, .0f}, {.62f, .46f, .07f}, hex(s.stone), .03f); q.box(Mat::Planks, {0, 0, .32f}, {.54f, .36f, .25f}, q.vary(c, .05f), .02f); q.collide = false;
		Mesh& M = q.g[Mat::Planks]; const int n = 7; const uint32_t b = uint32_t(M.v.size()); for (int i = 0; i <= n; ++i) { const float a = kPi * float(i) / float(n), y = -std::cos(a) * .37f, z0 = .57f + std::sin(a) * .2f; for (float x : {-.555f, .555f}) M.add({q.xf.at({x, y, z0}), q.xf.dir({0, -std::cos(a), std::sin(a)}), x, a * .4f, q.vary(c, .04f)}); } for (uint32_t i = 0; i < uint32_t(n); ++i) M.quad(b + i * 2, b + i * 2 + 1, b + i * 2 + 3, b + i * 2 + 2);
		for (float x : {-.555f, .555f}) for (int i = 0; i < n; ++i) { const auto P = [&](int j) { const float a = kPi * float(j) / float(n); return V3{x, -std::cos(a) * .37f, .57f + std::sin(a) * .2f}; }; if (x > 0) q.triFace(Mat::Planks, {x, 0, .57f}, P(i), P(i + 1), c * .9f); else q.triFace(Mat::Planks, {x, 0, .57f}, P(i + 1), P(i), c * .9f); }
		for (float x : {-.36f, .36f}) { q.box(Mat::Iron, {x, 0, .33f}, {.035f, .372f, .255f}, iron, .006f); for (int i = 0; i < n; ++i) { const float a = kPi * (float(i) + .5f) / float(n); q.box(Mat::Iron, {x, -std::cos(a) * .372f, .57f + std::sin(a) * .2f}, {.035f, .088f, .008f}, iron, .003f, Quat::axis({1, 0, 0}, kPi * .5f - a)); } } q.box(Mat::Brass, {.55f, 0, .52f}, {.014f, .07f, .085f}, hex(0xd0a040), .01f); // Schloss zum Tor hin
	}
	void path() { // Trittplatten vom Tor in den Hof
		dry([&] { for (float x = l.hx + 1.2f; x > .3f; x -= r.range(.68f, .86f)) { const V3 p = on(x, r.range(-.22f, .22f)); std::vector<V2> f; const float R = r.range(.32f, .43f); k.lathe(s.rockMat, p - V3{0, 0, .05f}, {{R, 0}, {R, .075f}, {R * .9f, .09f}, {0, .095f}}, 7, k.vary(hex(s.stone), .1f), qYaw(r.range(0, kTau))); } });
	}

	// ---- Bewuchs
	template <class F> void scatter(int n, V2 c, V2 h, F&& f) { for (int i = 0; i < n; ++i) { const float x = c.x + r.range(-h.x, h.x), y = c.y + r.range(-h.y, h.y); f(x, y); } }
	void wild() {
		const float U = 4 * (l.hx + l.hy); // Buesche am Rand, halb drinnen, halb draussen: hier laeuft das Land in den Bewuchs ringsum ueber
		for (float t = 0; t < U; t += r.range(1.9f, 3.4f)) { V2 q; float a = t; const float o = r.range(-1.1f, 1.5f); if (a < 2 * l.hy) q = {l.hx - o, -l.hy + a}; else if ((a -= 2 * l.hy) < 2 * l.hx) q = {l.hx - a, l.hy - o}; else if ((a -= 2 * l.hx) < 2 * l.hy) q = {-l.hx + o, l.hy - a}; else q = {-l.hx + (a - 2 * l.hy), -l.hy + o}; if (walk(q.x, q.y, 1.1f)) continue; dry([&] { put(s.shrub[r.next() % 3], q.x, q.y, r.range(.6f, 1.12f)); }); }
		for (int st = 1; st <= 3; ++st) { const LotPart p = lotPart(l, st); const float A = 4 * p.h.x * p.h.y; dry([&] { scatter(int(A / 9) + 2, p.c, p.h, [&](float x, float y) { if (!walk(x, y, .9f)) put(s.shrub[r.next() % 3], x, y, r.range(.5f, 1.f)); }); scatter(int(A / 2.2f), p.c, p.h, [&](float x, float y) { if (!walk(x, y)) put(s.herb[r.next() % 4], x, y, r.range(.8f, 1.35f)); }); }); }
		blades(1.25f, false); for (int i = 0; i < 9; ++i) { const float x = r.range(-l.hx, l.hx) * .92f, y = r.range(-l.hy, l.hy) * .92f; if (!walk(x, y, 1.4f)) put(s.rock[r.next() % 2], x, y, s.rockS * r.range(.55f, 1.15f), .08f); } relics();
	}
	void tended() { // gepflegt: kurzer Rasen, Blumen am Zaun, ein paar gestutzte Buesche in den Ecken
		dry([&] { for (const V2& q : {V2{-l.hx + 1.1f, l.hy - 1.f}, V2{-l.hx + 1.f, -l.hy + 1.f}, V2{l.hx - 1.1f, -l.hy + 1.1f}, V2{l.hx - 1.f, l.hy - 1.f}}) { put(s.shrub[r.next() % 3], q.x, q.y, .62f); for (int i = 0; i < 4; ++i) put(s.herb[r.next() % 3], q.x + r.range(-1.2f, 1.2f), q.y + r.range(-1.2f, 1.2f), r.range(.6f, .9f)); }
			const float n = 2 * (l.hx + l.hy) * .9f; for (int i = 0; i < int(n); ++i) { const bool a = r.f() < l.hx / (l.hx + l.hy); const float e = r.f() < .5f ? -1.f : 1.f, x = a ? r.range(-l.hx, l.hx) : e * (l.hx - r.range(.25f, .6f)), y = a ? e * (l.hy - r.range(.25f, .6f)) : r.range(-l.hy, l.hy); if (!walk(x, y, .3f)) put(s.herb[r.next() % 3], x, y, r.range(.6f, 1.f)); } });
		blades(.45f, true);
	}
	void blades(float h, bool cut) { // Halme auf den Bauplaetzen: dort waechst das Gras der Welt nicht
		std::vector<Geo> T; for (uint32_t i = 0; i < 3; ++i) T.push_back(tuft(300 + i, cut ? 9 : 12, .36f * h, hex(s.lo), mix(hex(s.hi), hex(0xd8c88a), cut ? 0.f : .25f), hex(s.flower), i == 2 ? 3 : 0));
		for (int st = std::max(0, stage) + 1; st <= 3; ++st) { const LotPart p = lotPart(l, st); const int n = int(4 * p.h.x * p.h.y * s.grass * (cut ? 1.1f : 1.f)); scatter(n, p.c, p.h + V2{.3f, .3f}, [&](float x, float y) { if (walk(x, y, -.2f) || (st > 1 && stage >= 1 && in(lotPart(l, 1), x, y))) return; const Geo& g = T[r.next() % 3]; k.g[Mat::Grass].append(g[Mat::Grass], k.xf * Xf{on(x, y), qYaw(r.range(0, kTau))}, r.range(.8f, 1.35f)); }); }
	}
	void relics() { // was der letzte Besitzer liegen liess
		const LotPart a = lotPart(l, 1), b = lotPart(l, 3); const Col old = hex(s.post);
		dry([&] {
			{ Kit q = k.sub(on(b.c.x + 1.2f, b.c.y - .6f), .7f); q.lathe(Mat::Timber, {0, 0, .42f}, {{.5f, -.035f}, {.56f, -.035f}, {.56f, .035f}, {.5f, .035f}, {.5f, -.035f}}, 18, old, Quat::axis({1, 0, 0}, 1.15f)); for (int i = 0; i < 4; ++i) { const float t = kPi * float(i) / 4; const V3 d = rot(Quat::axis({1, 0, 0}, 1.15f), V3{std::cos(t), std::sin(t), 0}) * .5f; q.beam(Mat::Timber, V3{0, 0, .42f} - d, V3{0, 0, .42f} + d, .045f, .045f, old); } } // altes Rad im Gras
			if (l.kind == LotKind::Field) { Kit q = k.sub(on(a.c.x, a.c.y), .4f); q.tube(Mat::Timber, {0, 0, -.3f}, {.12f, .05f, 1.85f}, .04f, .035f, 7, old); q.beam(Mat::Timber, {.09f, -.75f, 1.45f}, {.09f, .75f, 1.32f}, .05f, .05f, old); Col c = hex(0x8a8468); c.a = 0; q.quad(Mat::Cloth, {.1f, -.45f, 1.44f}, {.1f, .45f, 1.36f}, {.16f, .34f, .72f}, {.16f, -.4f, .8f}, c, true); q.sphere(Mat::Cloth, {.12f, .05f, 1.72f}, {.15f, .15f, .17f}, 10, {.62f, .52f, .34f, 0}); q.lathe(Mat::Cloth, {.12f, .05f, 1.8f}, {{.3f, 0}, {.15f, .05f}, {.12f, .2f}, {0, .22f}}, 12, {.3f, .24f, .14f, 0}); } // Vogelscheuche
			if (l.kind == LotKind::Wood) for (int i = 0; i < 4; ++i) { const V3 p = on(a.c.x + r.range(-3.f, 3.f), a.c.y + r.range(-2.f, 2.f)); if (i < 2) { k.tube(Mat::Log, p - V3{0, 0, .2f}, p + V3{0, 0, r.range(.25f, .45f)}, .34f, .28f, 11, k.vary(hex(0x8a7458), .1f)); } else { const float w0 = r.range(0, kTau); k.tube(Mat::Log, p + V3{0, 0, .16f}, on(p.x + std::cos(w0) * 2.6f, p.y + std::sin(w0) * 2.6f, .14f), .2f, .15f, 9, k.vary(hex(0x6f6048), .1f)); } }
			if (l.kind == LotKind::Quarry) slabs(a.c, 9, true); if (l.kind == LotKind::Crystal) for (int i = 0; i < 7; ++i) { const V3 p = on(a.c.x + r.range(-1.f, 1.f) * a.h.x, a.c.y + r.range(-1.f, 1.f) * a.h.y); crystals(k, p, norm(V3{r.range(-.35f, .35f), r.range(-.35f, .35f), 1}), r.range(.35f, .8f), 4, gem(i)); }
			if (l.kind == LotKind::Shore) { for (int i = 0; i < 5; ++i) { const V3 p = on(a.c.x + r.range(-2.4f, 2.4f), a.c.y + r.range(-1.6f, 1.6f), .05f); k.box(Mat::Planks, p, {r.range(.7f, 1.2f), .11f, .02f}, k.vary(old, .12f), .008f, qYaw(r.range(0, kTau)) * Quat::axis({0, 1, 0}, r.range(-.08f, .08f))); } } });
	}
	Col gem(int i) const { Col c = l.region == kRegUmbrael ? (i % 3 ? hex(0x4fe0e8) : hex(0x9a5cff)) : l.region == int(Land::Glas) ? (i % 3 ? hex(0x9ff0dc) : hex(0xc8b8ff)) : (i % 3 ? hex(0xf0c878) : hex(0xf0ead0)); c.a = l.region == kRegUmbrael ? .8f : .4f; return c; }
	void slabs(V2 c, int n, bool loose) { // Platten und Bloecke im Stoff des Bruchs
		for (int i = 0; i < n; ++i) { const float x = c.x + r.range(-3.2f, 3.2f), y = c.y + r.range(-2.2f, 2.2f); const V3 h{r.range(.3f, .75f), r.range(.24f, .5f), l.region == int(Land::Tal) ? r.range(.03f, .07f) : r.range(.14f, .34f)}; block(on(x, y, h.z * .6f), h, qYaw(r.range(0, kTau)) * (loose ? Quat::axis({1, 0, 0}, r.range(-.28f, .28f)) : Quat{})); }
	}
	void block(V3 c, V3 h, Quat q = {}) {
		if (l.region == int(Land::Frost)) { Col e = k.vary(hex(0xa8d4e8), .06f); e.a = .12f; k.box(Mat::Crystal, c, h, e, .02f, q); } else if (l.region == int(Land::Asche)) k.box(Mat::Glaze, c, h, k.vary(hex(0x1c1a20), .15f), .03f, q); else k.box(Mat::Stone, c, h, k.vary(hex(0x5f6a76), .12f), .015f, q);
	}

	// ---- Stufe 1: die Arbeit
	void soil(LotPart p, float ridge, float pitch) { // umgegrabene Erde mit Furchen laengs x
		Mesh& M = k.g[Mat::Terrain]; const int nx = std::max(4, int(p.h.x * 2)), ny = std::max(8, int(p.h.y * 2 / pitch * 4)); const uint32_t b = uint32_t(M.v.size()); for (int j = 0; j <= ny; ++j) for (int i = 0; i <= nx; ++i) { const float x = p.c.x - p.h.x + 2 * p.h.x * float(i) / float(nx), y = p.c.y - p.h.y + 2 * p.h.y * float(j) / float(ny); const float rim = std::min({1.f, (p.h.x - std::fabs(x - p.c.x)) * 3, (p.h.y - std::fabs(y - p.c.y)) * 3}), rd = .5f - .5f * std::cos(kTau * (y - p.c.y) / pitch); Col c = hex(s.soil) * mix(.72f, 1.12f, rd); M.add({on(x, y, mix(-.06f, .035f + ridge * rd + k.rng.range(-.012f, .012f), rim)), {0, 0, 1}, x * .5f, y * .5f, c}); }
		std::vector<V3> n(M.v.size() - b); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const uint32_t q = b + uint32_t(j * (nx + 1) + i), u = uint32_t(nx + 1); M.quad(q, q + 1, q + 1 + u, q + u); const V3 f = cross(M.v[q + 1].p - M.v[q].p, M.v[q + u].p - M.v[q].p); for (uint32_t e : {q, q + 1, q + u, q + u + 1}) n[e - b] = n[e - b] + f; } for (size_t i = 0; i < n.size(); ++i) M.v[b + i].n = norm(n[i]);
	}
	void head(V3 p, float R, Col c) { for (int i = 0; i < 7; ++i) { const float a = kTau * float(i) / 7 + r.f(), t = r.range(.35f, .7f); const V3 o{std::cos(a) * t, std::sin(a) * t, .55f}, s0{-std::sin(a), std::cos(a), 0}; Col q = k.vary(c, .12f); q.a = .1f; card(k.g[Mat::Foliage], k.xf.at(p + V3{std::cos(a) * R * .15f, std::sin(a) * R * .15f, .01f}), k.xf.dir(s0) * (R * .55f), k.xf.dir(o) * (R * 1.2f), k.xf.dir(norm(V3{-o.z * std::cos(a), -o.z * std::sin(a), .7f})), q * .7f, q); } k.sphere(Mat::Foliage, p + V3{0, 0, R * .42f}, {R * .5f, R * .5f, R * .45f}, 8, mix(c, hex(0xe4ecc0), .35f)); }
	void field() {
		const LotPart p = lotPart(l, 1); const bool flax = std::string(l.ware) == "flachs", rose = l.region == int(Land::Dorn), sky = l.region == kRegElysara; const float pitch = flax ? .52f : .86f; dry([&] {
			soil(p, flax ? .06f : .13f, pitch); const int rows = int(p.h.y * 2 / pitch) - 1; std::vector<Geo> T; for (uint32_t i = 0; i < 3; ++i) T.push_back(flax ? tuft(510 + i, 15, .78f, hex(0x4f7038), hex(0xa8bc6a), hex(0x6f92ea), 9) : tuft(520 + i, 11, .4f, hex(0x3a6a2c), hex(0x9ccc58), {}, 0)); std::vector<Geo> B; for (uint32_t i = 0; i < 2; ++i) B.push_back(bush(530 + i, rose ? hex(0x5f7f4a) : sky ? hex(0xa8c8a0) : hex(0x6f9a4a), rose ? hex(0xf0a2b8) : sky ? hex(0xfff0c0) : hex(0xf0dcd8)));
			for (int j = 0; j < rows; ++j) { const float y = p.c.y + (float(j) - float(rows - 1) * .5f) * pitch + pitch * .5f * float((rows + 1) % 2); const int crop = flax ? 9 : (j + (sky ? 1 : 0)) % 4; const float step = flax ? .34f : crop == 0 ? .62f : crop == 1 ? .3f : crop == 2 ? .95f : .85f;
				for (float x = p.c.x - p.h.x + .5f; x < p.c.x + p.h.x - .4f; x += step * r.range(.9f, 1.1f)) { const V3 q = on(x, y + r.range(-.04f, .04f), .1f); const Xf X0 = k.xf * Xf{q, qYaw(r.range(0, kTau))};
					if (crop == 9 || crop == 1) k.g[Mat::Grass].append(T[r.next() % 3][Mat::Grass], X0, r.range(.85f, 1.15f)); else if (crop == 0) head(q, r.range(.24f, .32f), sky ? hex(0x8fc0a8) : rose ? hex(0x8a6f9a) : hex(0x6f9f6a)); else if (crop == 2) k.g[Mat::Foliage].append(B[r.next() % 2][Mat::Foliage], X0, r.range(.4f, .55f)); else { head(q, .3f, hex(0x5f8a3c)); const Col g = sky ? hex(0xf2d070) : hex(0xd8862c); for (int e = 0; e < 7; ++e) { const float a = kTau * float(e) / 7; k.sphere(Mat::Foliage, q + V3{.3f + std::cos(a) * .07f, std::sin(a) * .07f, .1f}, {.09f, .09f, .11f}, 6, k.vary(g, .06f)); } k.tube(Mat::Bark, q + V3{.3f, 0, .18f}, q + V3{.32f, .02f, .28f}, .018f, .014f, 5, hex(0x6a7a3c)); } } }
		});
		if (rose) for (float y : {-1.f, 1.f}) { const V3 a = on(p.c.x + p.h.x + .25f, p.c.y + y * 1.1f); k.box(Mat::Timber, a + V3{0, 0, 1.05f}, {.05f, .05f, 1.2f}, hex(s.post), .01f); }
		if (rose) dry([&] { const V3 a = on(p.c.x + p.h.x + .25f, p.c.y); std::vector<V3> A; for (int i = 0; i <= 12; ++i) { const float t = kPi * float(i) / 12; A.push_back(a + V3{0, std::cos(t) * 1.1f, 1.95f + std::sin(t) * .75f}); } k.path(Mat::Timber, A, .04f, 6, hex(s.post)); const Geo b = bush(541, hex(0x55753f), hex(0xf0a2b8)); for (size_t i = 0; i < A.size(); ++i) k.g[Mat::Foliage].append(b[Mat::Foliage], k.xf * Xf{A[i], qYaw(float(i))}, .34f); for (float y : {-1.f, 1.f}) for (float z0 : {.5f, 1.05f, 1.6f}) k.g[Mat::Foliage].append(b[Mat::Foliage], k.xf * Xf{a + V3{0, y * 1.1f, z0}, qYaw(z0 * 5)}, .3f); });
		tools(on(p.c.x + p.h.x + .35f, p.c.y - p.h.y + .4f)); basket(on(p.c.x + p.h.x + .3f, p.c.y - p.h.y + 1.2f), flax ? 2 : 0);
	}
	void tools(V3 p) { k.box(Mat::Timber, p + V3{0, 0, .55f}, {.05f, .05f, .8f}, hex(s.post), .01f); dry([&] { for (int i = 0; i < 3; ++i) { const V3 a = p + V3{.12f + .1f * float(i), -.1f + .13f * float(i), 0}, b = p + V3{.02f, -.08f + .08f * float(i), 1.4f + .08f * float(i)}; k.tube(Mat::Timber, a, b, .016f, .015f, 6, k.vary(hex(0xa8845a), .1f)); if (i == 0) k.box(Mat::Iron, a + V3{0, 0, .12f}, {.02f, .1f, .13f}, hex(0x6a6a70), .01f); else k.box(Mat::Iron, b, {i == 1 ? .1f : .02f, i == 1 ? .02f : .13f, .025f}, hex(0x6a6a70), .006f); } }); }
	void basket(V3 p, int what) { k.lathe(Mat::Rope, p, {{.2f, 0}, {.29f, .26f}, {.31f, .28f}, {.28f, .29f}, {.19f, .05f}, {0, .05f}}, 14, hex(0xb8935a)); dry([&] { for (int i = 0; i < 9; ++i) { const float a = r.range(0, kTau), d = r.range(0, .19f); const V3 q = p + V3{std::cos(a) * d, std::sin(a) * d, .26f + r.range(0, .06f)}; if (what == 0) k.sphere(Mat::Foliage, q, {.075f, .075f, .07f}, 7, k.vary(i % 3 ? hex(0xd8862c) : hex(0x8fb04a), .1f)); else if (what == 1) crystal(k, q - V3{0, 0, .05f}, norm(V3{r.range(-.6f, .6f), r.range(-.6f, .6f), 1}), .2f, .035f, gem(i)); else if (what == 2) k.tube(Mat::Grass, q, q + V3{r.range(-.1f, .1f), r.range(-.1f, .1f), .4f}, .03f, .01f, 5, k.vary(hex(0xcdb877), .1f)); else k.sphere(Mat::Plaster, q, {.1f, .1f, .07f}, 7, k.vary(what == 3 ? hex(0xf2f0ea) : hex(0x9a6a4c), .05f)); } }); }
	void wood() {
		const LotPart p = lotPart(l, 1); const Col log = l.region ? hex(0x7f7460) : hex(0x9a7450); { Kit q = k.sub(on(p.c.x + .3f, p.c.y + p.h.y - .55f), 0); q.colBox({0, 0, .6f}, {std::min(2.3f, p.h.x - .6f), .5f, .65f}, Mat::Log); q.collide = false; const float W = std::min(2.2f, p.h.x - .7f); for (int j = 0; j < 6; ++j) for (int i = 0; i < int(W * 2 / .24f); ++i) { const float R = q.rng.range(.095f, .125f); const V3 c{-W + .12f + .24f * float(i) + (j % 2 ? .12f : 0.f), q.rng.range(-.05f, .05f), .1f + .2f * float(j)}; if (c.x > W) continue; q.tube(Mat::Log, c - V3{0, .45f, 0}, c + V3{0, .45f, 0}, R, R, 8, q.vary(log, .14f)); } for (float x : {-W - .12f, W + .12f}) q.box(Mat::Timber, {x, 0, .65f}, {.05f, .05f, .85f}, hex(s.post), .01f); for (float e : {-1.f, 1.f}) q.box(Mat::Planks, {0, e * .33f, 1.5f}, {W + .3f, .36f, .02f}, hex(s.board) * .8f, .006f, Quat::axis({1, 0, 0}, -e * .3f)); } // Beige unter ihrem Dach
		{ Kit q = k.sub(on(p.c.x - p.h.x * .45f, p.c.y - .4f), .35f); q.colBox({0, 0, .45f}, {.75f, .3f, .45f}, Mat::Timber); q.collide = false; for (float x : {-.55f, .55f}) for (float e : {-1.f, 1.f}) q.beam(Mat::Timber, {x, e * .34f, 0}, {x, -e * .26f, 1.02f}, .07f, .07f, hex(s.post)); q.beam(Mat::Timber, {-.55f, 0, .42f}, {.55f, 0, .42f}, .06f, .06f, hex(s.post)); q.tube(Mat::Log, {-1.f, 0, .88f}, {1.1f, 0, .88f}, .15f, .14f, 10, log); q.box(Mat::Iron, {.25f, 0, 1.06f}, {.008f, .42f, .06f}, hex(0x8a8a92), .003f); for (float e : {-1.f, 1.f}) q.box(Mat::Timber, {.25f, e * .47f, 1.08f}, {.014f, .02f, .1f}, hex(0x7a5030), .006f); } // Saegebock mit Stamm
		{ Kit q = k.sub(on(p.c.x + p.h.x * .5f, p.c.y - .1f), -.2f); q.colBox({0, 0, .35f}, {.95f, .34f, .35f}, Mat::Planks); q.collide = false; for (int j = 0; j < 5; ++j) { for (int i = 0; i < 3; ++i) q.box(Mat::Planks, {q.rng.range(-.04f, .04f), -.22f + .22f * float(i), .08f + .13f * float(j)}, {.95f, .1f, .025f}, q.vary(hex(0xc49a68), .1f), .004f); if (j < 4) for (float x : {-.7f, .7f}) q.box(Mat::Timber, {x, 0, .145f + .13f * float(j)}, {.03f, .33f, .035f}, hex(0x9a7850), .004f); } } // Bretter zum Trocknen
		k.tube(Mat::Log, on(p.c.x - .3f, p.c.y - p.h.y * .55f, -.2f), on(p.c.x - .3f, p.c.y - p.h.y * .55f, .48f), .34f, .32f, 14, log); dry([&] { const V3 q = on(p.c.x - .3f, p.c.y - p.h.y * .55f, .48f); k.tube(Mat::Timber, q + V3{.05f, 0, .02f}, q + V3{.35f, .1f, .62f}, .018f, .016f, 6, hex(0xa8845a)); k.box(Mat::Iron, q + V3{.03f, 0, .04f}, {.03f, .1f, .09f}, hex(0x7a7a82), .01f, Quat::axis({0, 1, 0}, .45f)); });
		dry([&] { for (int i = 0; i < 4; ++i) { const float x = p.c.x - p.h.x + .5f + float(i) * (p.h.x * 2 - 1) / 3, y = p.c.y - p.h.y + .1f; const V3 q = on(x, y); k.tube(Mat::Timber, q + V3{.18f, 0, -.1f}, q + V3{.18f, 0, 1.2f}, .02f, .02f, 5, hex(s.post)); k.rope(q + V3{.18f, 0, .9f}, q + V3{0, 0, .85f}, .01f, .008f, hex(0xc9b48a), 3); const Geo t = maple(uint32_t(610 + i), 1.75f, l.region ? hex(0x5f8a5c) : hex(0x86a854)); for (Mat m : {Mat::Bark, Mat::Foliage}) k.g[m].append(t[m], k.xf * Xf{q, qYaw(float(i) * 2)}, .9f); } }); // Jungbaeume am Stecken
		if (l.region == int(Land::Nebel)) dry([&] { for (int i = 0; i < 3; ++i) { const V3 a = on(p.c.x + p.h.x + .1f, p.c.y - 1.8f + float(i) * 1.1f, .22f); k.tube(Mat::Log, a - V3{.8f, .1f, 0}, a + V3{.8f, .1f, .02f}, .2f, .18f, 10, hex(0x5f5442)); for (int e = 0; e < 4; ++e) { const auto& f = form("nebel.leuchtpilze"); const Geo& g = f[size_t(e) % f.size()]; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!g.m[m].empty()) k.g.m[m].append(g.m[m], k.xf * Xf{a + V3{-.6f + .4f * float(e), 0, .15f}, qYaw(float(e))}, .7f); } } }); // Pilzhoelzer
	}
	void quarry() {
		const LotPart p = lotPart(l, 1); const float W = p.h.x - .4f; for (int j = 0; j < 4; ++j) { const float d = .55f + .42f * float(3 - j), h0 = l.region ? .36f : .3f; for (float x = p.c.x - W; x < p.c.x + W - .2f;) { const float w0 = r.range(.5f, 1.05f); if (!(j == 3 && r.f() < .45f)) { const V3 h{w0 * .49f, d * .5f, h0 * .5f}; block(on(x + w0 * .5f, p.c.y + p.h.y - d * .5f - .1f, h0 * (float(j) + .5f) - .04f), h, qYaw(r.range(-.03f, .03f))); } x += w0; } } // Anschnitt in vier Baenken
		{ Kit q = k.sub(on(p.c.x + p.h.x * .35f, p.c.y - .3f), .2f); for (int i = 0; i < 3; ++i) { const float a = kTau * float(i) / 3 + .5f; q.beam(Mat::Timber, {std::cos(a) * .95f, std::sin(a) * .95f, -.1f}, {std::cos(a) * .06f, std::sin(a) * .06f, 2.6f}, .11f, .11f, hex(s.post)); } q.collide = false; q.tube(Mat::Iron, {0, -.05f, 2.42f}, {0, .05f, 2.42f}, .12f, .12f, 12, hex(0x4a4542)); q.tube(Mat::Rope, {0, 0, 2.3f}, {0, 0, 1.02f}, .016f, .016f, 6, hex(0xc9b48a)); q.beam(Mat::Iron, {0, -.22f, .98f}, {0, .22f, .98f}, .03f, .03f, hex(0x4a4542)); block(on(p.c.x + p.h.x * .35f, p.c.y - .3f, .76f), {.36f, .24f, .2f}, qYaw(.6f)); } // Dreibein mit Last
		{ Kit q = k.sub(on(p.c.x - p.h.x * .35f, p.c.y - p.h.y * .45f), .1f); q.colBox({0, 0, .3f}, {1.05f, .5f, .3f}, Mat::Timber); q.collide = false; for (float y : {-.42f, .42f}) { q.beam(Mat::Timber, {-1.1f, y, .1f}, {1.05f, y, .1f}, .08f, .12f, hex(s.post)); q.beam(Mat::Timber, {1.05f, y, .1f}, {1.4f, y, .42f}, .08f, .1f, hex(s.post)); } for (int i = 0; i < 6; ++i) q.box(Mat::Planks, {-.95f + .37f * float(i), 0, .19f}, {.15f, .52f, .025f}, q.vary(hex(s.board), .1f), .006f); } dry([&] { for (int i = 0; i < 3; ++i) block(on(p.c.x - p.h.x * .35f - .6f + .55f * float(i), p.c.y - p.h.y * .45f, .4f), {.25f, .36f, .18f}, qYaw(.1f)); }); // Schlitten mit Bloecken
		tools(on(p.c.x + p.h.x + .2f, p.c.y - p.h.y + .5f)); dry([&] { slabs({p.c.x + .4f, p.c.y - p.h.y * .2f}, 5, true); });
	}
	void glass() {
		const LotPart p = lotPart(l, 1); const int nx = l.hx > 10 ? 3 : 2, ny = 2; for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { const V2 c{p.c.x + (float(i) - float(nx - 1) * .5f) * (p.h.x * 2 / float(nx)), p.c.y + (float(j) - .5f) * p.h.y}; const V2 h{p.h.x / float(nx) - .42f, p.h.y * .5f - .42f}; const float z0 = z(c.x, c.y);
			const Mat m = l.region == int(Land::Uhr) ? Mat::Planks : Mat::Stone; const Col f = k.vary(m == Mat::Planks ? hex(s.board) : hex(s.stone), .08f); for (float e : {-1.f, 1.f}) { k.box(m, {c.x, c.y + e * h.y, z0 + .1f}, {h.x + .07f, .07f, .26f}, f, .02f); k.box(m, {c.x + e * h.x, c.y, z0 + .1f}, {.07f, h.y, .26f}, f, .02f); }
			dry([&] { k.box(Mat::Terrain, {c.x, c.y, z0 + .2f}, {h.x - .05f, h.y - .05f, .06f}, hex(s.soil)); int e = 0; for (float y = -h.y + .32f; y < h.y - .15f; y += .5f) for (float x = -h.x + .32f; x < h.x - .15f; x += .5f) { const float H = r.range(.28f, .52f) * (1 + .5f * float((i + j) % 2)); crystal(k, {c.x + x, c.y + y, z0 + .27f}, norm(V3{r.range(-.12f, .12f), r.range(-.12f, .12f), 1}), H, H * .15f, gem(i + j * 2 + (e++ % 5 == 0 ? 3 : 1))); } }); }
		if (l.region == int(Land::Uhr)) for (float x : {-1.f, 1.f}) { const V3 a = on(p.c.x + x * p.h.x * .33f, p.c.y); k.tube(Mat::Brass, a - V3{0, 0, .2f}, a + V3{0, 0, 3.4f}, .045f, .02f, 8, hex(0xb87a4a)); dry([&] { for (int i = 0; i < 3; ++i) k.lathe(Mat::Brass, a + V3{0, 0, 2.2f + .4f * float(i)}, {{.03f, 0}, {.16f - .03f * float(i), .02f}, {.03f, .05f}}, 14, hex(0xd0a040)); }); } // Fangstangen fuer den Blitz
		basket(on(p.c.x + p.h.x + .3f, p.c.y - p.h.y + .6f), 1); tools(on(p.c.x + p.h.x + .3f, p.c.y + p.h.y - .6f));
	}
	void shore() {
		const LotPart p = lotPart(l, 1); const bool salt = l.region != 0; if (salt) {
			for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) { const V2 c{p.c.x + (float(i) - .5f) * p.h.x, p.c.y + (float(j) - .5f) * p.h.y}, h{p.h.x * .5f - .4f, p.h.y * .5f - .4f}; float hi = -9; for (float a : {-1.f, 1.f}) for (float b : {-1.f, 1.f}) hi = std::max(hi, z(c.x + a * h.x, c.y + b * h.y)); const float z0 = hi + .1f; for (float e : {-1.f, 1.f}) { k.box(Mat::Planks, {c.x, c.y + e * h.y, z0 - .1f}, {h.x + .05f, .045f, .28f}, k.vary(hex(s.board), .1f), .01f); k.box(Mat::Planks, {c.x + e * h.x, c.y, z0 - .1f}, {.045f, h.y, .28f}, k.vary(hex(s.board), .1f), .01f); }
				k.colBox({c.x, c.y, z0 - .15f}, {h.x, h.y, .2f}, Mat::Stone); dry([&] { k.box(Mat::Plaster, {c.x, c.y, z0 - .12f}, {h.x - .03f, h.y - .03f, .14f}, hex(0xd8d2c0)); Col sea = hex((i + j) % 2 ? 0x9cc4c4 : 0xc8dcd6); k.box(Mat::Glaze, {c.x, c.y, z0 + .02f}, {h.x - .04f, h.y - .04f, .012f}, sea); for (int e = 0; e < 5; ++e) k.lathe(Mat::Plaster, {c.x + r.range(-.7f, .7f) * h.x, c.y + r.range(-.7f, .7f) * h.y, z0 + .02f}, {{r.range(.22f, .36f), 0}, {.14f, .12f}, {.03f, .22f}, {0, .23f}}, 11, hex(0xf6f4ee)); }); }
			dry([&] { const V3 a = on(p.c.x + p.h.x + .15f, p.c.y - 1.2f); k.tube(Mat::Timber, a, a + V3{-.9f, .4f, 1.5f}, .018f, .018f, 6, hex(0xb89a68)); k.box(Mat::Timber, a + V3{.02f, 0, .05f}, {.03f, .34f, .05f}, hex(0x9a7a50), .01f); }); basket(on(p.c.x + p.h.x + .3f, p.c.y + .7f), 3); basket(on(p.c.x + p.h.x + .35f, p.c.y + 1.5f), 3); return; }
		soil({{p.c.x, p.c.y + p.h.y * .3f}, {p.h.x, p.h.y * .7f}}, .02f, 1.3f); for (int i = 0; i < 3; ++i) { const V3 q = on(p.c.x + (float(i) - 1) * p.h.x * .62f, p.c.y + p.h.y * .55f); rock(k, q, {.95f, .75f, r.range(.45f, .7f)}, uint32_t(710 + i), Mat::Plaster); } for (Vertex& v : k.g[Mat::Plaster].v) v.c = hex(0x8a5f45); // Lehmhaufen
		for (int i = 0; i < 6; ++i) k.box(Mat::Planks, on(p.c.x - p.h.x + .6f + float(i) * (p.h.x * 2 - 1.2f) / 5, p.c.y - p.h.y * .28f, .09f), {p.h.x / 5.4f, .17f, .025f}, k.vary(hex(s.board), .12f), .006f); // Laufbretter
		{ Kit q = k.sub(on(p.c.x + .2f, p.c.y - p.h.y * .72f), 0); q.colBox({0, 0, .22f}, {1.7f, .34f, .24f}, Mat::Stone); q.collide = false; for (int j = 0; j < 4; ++j) for (int i = 0; i < 11 - j; ++i) for (int e = 0; e < 2; ++e) q.box(Mat::Plaster, {-1.6f + .3f * float(i) + .15f * float(j), -.16f + .32f * float(e), .06f + .115f * float(j)}, {.125f, .14f, .05f}, q.vary(j < 2 ? hex(0xa8674a) : hex(0x8f5f48), .08f), .008f); } // Ziegel zum Trocknen
		tools(on(p.c.x + p.h.x + .2f, p.c.y + p.h.y - .5f)); basket(on(p.c.x + p.h.x + .3f, p.c.y - p.h.y + .5f), 4);
	}
	void twine(const LotPart& p) { dry([&] { V3 c[4]; int i = 0; for (const V2& e : {V2{1, 1}, V2{-1, 1}, V2{-1, -1}, V2{1, -1}}) { const V3 q = on(p.c.x + e.x * p.h.x, p.c.y + e.y * p.h.y); k.tube(Mat::Timber, q - V3{0, 0, .2f}, q + V3{0, 0, .42f}, .025f, .03f, 6, k.vary(hex(s.board), .08f)); c[i++] = q + V3{0, 0, .34f}; } for (i = 0; i < 4; ++i) k.rope(c[i], c[(i + 1) % 4], .03f, .008f, hex(0xd8c69a), 8); }); } // abgesteckt: hier kommt das Naechste hin

	void all() {
		if (stage < 0) { edge(true); sign(true); wild(); return; }
		edge(false); gate(); sign(false); chest(); path(); tended(); if (stage >= 1) switch (l.kind) { case LotKind::Field: field(); break; case LotKind::Wood: wood(); break; case LotKind::Quarry: quarry(); break; case LotKind::Crystal: glass(); break; case LotKind::Shore: shore(); break; }
		if (stage < kLotStages) twine(lotPart(l, stage + 1));
	}
};
} // namespace

void lotGeo(const World& w, int lot, int stage, Geo& out) { if (lot >= 0 && lot < int(lots().size())) Site(w, lots()[size_t(lot)], std::clamp(stage, -1, kLotStages), out).all(); }
void lotWorks(World& w, const Grund& g, Kit& k) {
	static std::map<std::pair<int, int>, std::vector<Tri>> solid; // je Grundstueck und Stufe einmal gebaut: das Land darunter ist in jedem Spiel dasselbe
	for (int i = 0; i < int(lots().size()); ++i) { const Holding* h = g.of(i); const int st = h ? h->stage : -1; auto it = solid.find({i, st}); if (it == solid.end()) { Geo o; lotGeo(w, i, st, o); it = solid.emplace(std::pair{i, st}, std::move(o.col)).first; } const Xf X = lotFrame(w, lots()[size_t(i)]); for (const Tri& t : it->second) k.g.col.push_back({X.at(t.a), X.at(t.b), X.at(t.c), t.mat, t.flags}); }
}
} // namespace aether
