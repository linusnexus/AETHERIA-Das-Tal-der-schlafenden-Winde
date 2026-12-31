#include "Aether/Tale.h"
#include "Aether/Folk.h"
#include "Aether/Errand.h"
#include "Aether/Figure.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Outland.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Quest.h"
#include "Arch.h"
#include <set>

namespace aether {
using namespace layout;

// ------------------------------------------------------------------ Landschaft

static float ground(const World& w, Realm r, float x, float y);
float folkGround(const World& w, Realm r, float x, float y) { return ground(w, r, x, y); }
static float ground(const World& w, Realm r, float x, float y) {
	if (r == Realm::Valley) return w.terrain.height(x, y); if (r == Realm::Sky) return isleTop(1, x, y); V3 q{x, y, hollowFloor(x, y)}; for (int k = 0; k < 4; ++k) q.z -= hollowField(q) * 1.15f; return q.z; }
Biome biomeAt(V3 p) {
	const Realm r = realmAt(p); if (r == Realm::Sky) return Biome::Heaven; if (r == Realm::Deep) return Biome::Abyss; if (p.z > 55 || distXY(p, kLake) < 70) return Biome::Lake; return p.x < -64 ? Biome::Brook : Biome::Larch;
}
struct Tone { uint32_t wall, trim, tile, face, wood, cloth, rug, light; float pitch, over; Mat low, high; bool shutters; };
static const Tone& tone(Biome b) {
	static const Tone t[] = {
		{0xc49a68, 0x6a4630, 0x6d6a72, 0xeadfc8, 0xa87a4e, 0x5f7f86, 0x8a6a4a, 0xffb765, 1.f, .7f, Mat::Plaster, Mat::Planks, true},     // Laerchenholz und Putz
		{0x8b98a0, 0x46525c, 0x52667a, 0x9da6ab, 0x9a8468, 0x4a6f8c, 0x54748a, 0xffc070, 1.18f, .85f, Mat::Stone, Mat::Planks, true},     // Bruchstein, verwittertes Holz, steiles Schieferdach gegen den Schnee
		{0x8a7c4c, 0x58462c, 0x647548, 0xd8cfa8, 0x8f6f44, 0x6f8a4e, 0x7a7440, 0xffb35c, .82f, 1.05f, Mat::Planks, Mat::Planks, true},    // dunkles Erlenholz, weites Moosdach
		{0xf1e9d8, 0xc6a04c, 0x8fb4c4, 0xf6f0e4, 0xd8c49c, 0xc8d8ec, 0xd8b868, 0xffe2a0, .72f, .8f, Mat::Marble, Mat::Marble, false},      // heller Stein mit Gold, perlblaues Dach
		{0x453e5a, 0x2c2638, 0x392f5e, 0x564e6a, 0x5c5070, 0x6a4a9c, 0x4a3a78, 0xa070ff, 1.32f, .5f, Mat::Stone, Mat::Stone, false}};      // dunkler Stein, spitzes Dach
	return t[size_t(b)];
}
void dress(HouseSpec& s, Biome b) { const Tone& t = tone(b); s.wall = hex(t.wall); s.trim = hex(t.trim); s.tile = hex(t.tile); s.face = hex(t.face); s.pitch = t.pitch; static const uint32_t door[] = {0x6f7f63, 0x4a6c86, 0x6c7a3e, 0x9fbcd0, 0x43366a}, board[] = {0, 0x8f877a, 0x8a6a48, 0xd9c9a6, 0x524868}; s.door = hex(door[size_t(b)]); s.bloom = b != Biome::Abyss; if (b != Biome::Larch) s.boards = hex(board[size_t(b)]); for (FloorSpec& f : s.floors) for (Opening& o : f.op) o.shutters = o.shutters && t.shutters; for (size_t i = 0; i < s.floors.size(); ++i) s.floors[i].outer = b == Biome::Larch && s.floors[i].outer == Mat::Planks ? Mat::Planks : i ? t.high : t.low; }

// ------------------------------------------------------------------ Haeuser
HouseSpec homeSpec(int kind, Biome b) {
	HouseSpec s; s.id = "anbau"; s.atticFloor = false; s.over = tone(b).over; s.chimney = true;
	if (kind == 0) { s.name = "Kleines Haus"; s.hx = 3.2f; s.hy = 2.8f; s.chimneyAt = {2.6f, .3f, 0}; s.floors = {{0, 2.45f, {{3, .9f, 1.05f, 0, 2.1f, "tuer"}, {3, -1.5f, 1.1f, .85f, 1.15f}, {0, -1.2f, 1.f, .85f, 1.15f}, {1, -.6f, 1.1f, .85f, 1.15f}, {2, 0, 1.f, .95f, 1.05f}}, false, {}, {}, Mat::Plaster}}; }
	else if (kind == 1) { s.name = "Wohnhaus"; s.hx = 3.8f; s.hy = 3.3f; s.chimneyAt = {3.f, 2.3f, 0}; s.floors = {{0, 2.7f, {{3, .9f, 1.f, 0, 2.1f, "tuer"}, {3, -1.7f, 1.f, .85f, 1.15f}, {0, -.6f, 1.f, .85f, 1.15f}, {1, -.6f, 1.f, .85f, 1.15f}}, false, {}, {}, Mat::Plaster}, {2.7f, 1.25f, {{0, 0, 1.f, .6f, 1.3f}, {1, 0, 1.f, .6f, 1.3f}}, true, {-1.8f, 1.9f, 0}, {.85f, 3.08f, 0}, Mat::Planks}}; }
	else { s.name = "Werkhaus"; s.hx = 3.8f; s.hy = 3.f; s.chimneyAt = {3.2f, .2f, 0}; s.floors = {{0, 2.55f, {{3, .9f, 1.05f, 0, 2.1f, "tuer"}, {3, -1.7f, 1.2f, .85f, 1.15f}, {0, -1.3f, 1.f, .85f, 1.15f}, {1, -.2f, 1.2f, .85f, 1.15f}, {2, -1.6f, 1.4f, 1.05f, 1.05f}}, false, {}, {}, Mat::Planks}}; }
	dress(s, b); if (kind != 1) s.floors[0].h = std::max(s.floors[0].h, 2.3f + s.over * s.pitch); return s; // die Traufe haengt ueber der Tuer: Kopffreiheit
}
const HomePlan& homePlan(int kind) {
	const float H = kPi * .5f; static const HomePlan p[kHomeKinds] = {
		{{{"mitte", {-1.9f, 2.f, .48f}, 0}, {"mitte", {1.85f, 2.f, .48f}, kPi}}, {{"mitte", {-1.7f, -.2f, .45f}, -H}, {"innen", {-1.7f, -1.7f, .45f}, H}}, {}},
		{{{"og", {2.5f, -1.4f, 3.18f}, kPi}, {"og", {-2.5f, -1.5f, 3.18f}, 0}}, {{"innen", {-1.7f, -.15f, .45f}, -H}, {"innen", {-1.7f, -1.9f, .45f}, H}}, {}},
		{{{"mitte", {2.45f, 2.2f, .48f}, kPi}}, {{"mitte", {-2.2f, -.55f, .45f}, -H}}, {{"mitte", {-1.6f, 1.3f, 0}, H}}}}; return p[size_t(std::clamp(kind, 0, kHomeKinds - 1))];
}
static void lamp(Arch& A, Kit& k, V3 p, Biome b) { // in Umbrael leuchten Kristalle, sonst Laternen
	if (b != Biome::Abyss) { A.lantern(k, p); return; } const bool c0 = k.collide; k.collide = false; Col c = hex(0xa070ff); c.a = 1; crystals(k, p, {0, 0, 1}, .34f, 5, c); k.collide = c0; A.light(k, p + V3{0, 0, .25f}, 7.f, 1.f, hex(0xa070ff), false);
}
static void stove(Arch& A, Kit& k, V3 p, V3 out, Biome b) { // Ofen mit Feuerloch zur Stube
	const Col body = b == Biome::Heaven ? hex(0xe9dfca) : b == Biome::Abyss ? hex(0x3d3650) : b == Biome::Lake ? hex(0x7f898f) : hex(0x8f7a6a); const Col fire = hex(b == Biome::Abyss ? 0xff7a58 : 0xff8a3c); /* in Umbrael die einzige warme Farbe */ k.box(b == Biome::Heaven ? Mat::Marble : Mat::Stone, p + V3{0, 0, .5f}, {.42f, .4f, .5f}, body, .05f); const V3 h{std::fabs(out.x) > .5f ? .02f : .18f, std::fabs(out.x) > .5f ? .18f : .02f, .13f}; k.box(Mat::Glow, p + out * (std::fabs(out.x) > .5f ? .43f : .41f) + V3{0, 0, .4f}, h, fire); Arch::pot(k, p + V3{0, 0, 1.01f}, .15f, .22f, hex(0x55606a)); A.light(k, p + out * 1.f + V3{0, 0, .6f}, 5.f, .8f, fire, false);
}
void homeInside(World& w, Kit& k, int kind, Biome b, const std::string& base) {
	Arch A{w}; const Tone& t = tone(b); const Col wood = hex(t.wood), cloth = hex(t.cloth), oak = wood * .8f; auto N = [&](const char* id, V3 p, const char* from) { w.nav.link(A.node(k, base + "." + id, p), w.nav.find(base + "." + from)); };
	if (kind == 0) {
		Arch::bed(k, {-1.9f, 2.f, 0}, 0, cloth); Arch::bed(k, {1.85f, 2.f, 0}, kPi, k.vary(cloth, .3f)); Arch::table(k, {-1.7f, -.95f, 0}, .62f, .38f, .74f, wood); Arch::bench(k, {-1.7f, -.2f, 0}, .6f, .16f, oak); Arch::bench(k, {-1.7f, -1.7f, 0}, .6f, .16f, oak); Arch::shelf(k, {-2.75f, -2.2f, 0}, kPi * .5f, .3f, 1.7f, 4, oak); Arch::rug(k, {.5f, .3f, 0}, .8f, .6f, hex(t.rug), hex(0xe3d4aa));
		stove(A, k, {2.45f, .3f, 0}, {-1, 0, 0}, b); lamp(A, k, {-1.7f, -.95f, .75f}, b); N("mitte", {.4f, .5f, 0}, "innen");
	} else if (kind == 1) {
		Arch::stair(k, {1.4f, 2.5f, 0}, {-1.8f, 2.5f, 2.7f}, 1.02f, b == Biome::Heaven ? hex(0xe6dccb) : oak, b == Biome::Heaven); Arch::rail(k, {.92f, 1.92f, 2.7f}, {.92f, 3.f, 2.7f}, oak); Arch::table(k, {-1.7f, -1.f, 0}, .7f, .5f, .74f, wood); Arch::bench(k, {-1.7f, -1.9f, 0}, .7f, .16f, oak); Arch::bench(k, {-1.7f, -.15f, 0}, .7f, .16f, oak); Arch::rug(k, {.8f, -.7f, 0}, .8f, .6f, hex(t.rug), hex(0xe3d4aa));
		stove(A, k, {2.98f, 1.55f, 0}, {-1, 0, 0}, b); Arch::bed(k, {2.5f, -1.4f, 2.7f}, kPi, cloth); Arch::bed(k, {-2.5f, -1.5f, 2.7f}, 0, k.vary(cloth, .3f)); Arch::crate(k, {.1f, -2.4f, 2.7f}, {.35f, .28f, .24f}, wood); lamp(A, k, {-1.7f, -1.f, .75f}, b); lamp(A, k, {.1f, -2.4f, 3.19f}, b);
		N("eg2", {1.5f, .7f, 0}, "innen"); N("t0", {2.05f, 2.5f, 0}, "eg2"); N("t0b", {-2.4f, 2.5f, 2.7f}, "t0"); N("og1", {-2.4f, 1.1f, 2.7f}, "t0b"); N("og", {0, .2f, 2.7f}, "og1");
	} else {
		Arch::table(k, {-1.6f, 2.2f, 0}, 1.f, .38f, .9f, wood); { const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 5; ++i) k.box(i % 2 ? Mat::Iron : Mat::Timber, {-2.3f + .34f * float(i), 2.25f, .93f}, {.05f, .16f, .025f}, i % 2 ? hex(0x5a5a62) : oak, .01f, qYaw(k.rng.range(-.6f, .6f))); k.collide = c0; }
		Arch::bed(k, {2.45f, 2.2f, 0}, kPi, cloth); Arch::table(k, {-2.2f, -1.3f, 0}, .6f, .4f, .74f, wood); Arch::bench(k, {-2.2f, -.55f, 0}, .55f, .16f, oak); Arch::barrel(k, {.35f, 2.35f, 0}, .28f, .75f, wood); Arch::crate(k, {3.05f, -2.25f, 0}, {.36f, .3f, .28f}, wood); Arch::shelf(k, {-3.32f, .9f, 0}, kPi * .5f, .45f, 1.9f, 4, oak); Arch::rug(k, {.6f, .1f, 0}, .8f, .6f, hex(t.rug), hex(0xe3d4aa));
		stove(A, k, {3.08f, .2f, 0}, {-1, 0, 0}, b); lamp(A, k, {-2.2f, -1.3f, .75f}, b); lamp(A, k, {-.9f, 2.3f, .91f}, b); N("mitte", {.3f, .6f, 0}, "innen");
	}
}

// ------------------------------------------------------------------ Doerfer
const std::vector<VillageDef>& villages() {
	static const std::vector<VillageDef> v = withHamlets(std::vector<VillageDef>{
		{"valdoria", "Valdoria", "Stein, Schiefer und Netze zum Trocknen. Hier lebt man vom See.", Biome::Lake, Realm::Valley, {163, -5}, "seeweg", {{1, 5, 12.5f}, {2, 312, 12.5f}, {0, 252, 12.5f}, {1, 135, 16.f}}, {{Post::Stall, 338, 7.5f}, {Post::Bench2, 282, 7.5f}, {Post::Bench, 218, 7.f}, {Post::Look, 32, 7.5f}, {Post::Read, 70, 6.5f}}, {{Prop::Big, 50, 10.f, 0}, {Prop::Lamp, 148, 5.6f, 0}, {Prop::Lamp, 260, 5.6f, 0}, {Prop::Lamp, 8, 6.1f, 0}, {Prop::Lamp, 95, 6.6f, 0}, {Prop::Rack, 152, 10.5f, 0}, {Prop::Hives, 120, 10.5f, 0}, {Prop::Garden, 172, 10.f, 0}, {Prop::Garden, 200, 10.5f, 0}, {Prop::Stack, 182, 11.75f, 0}, {Prop::Stack, 280, 11.25f, 0}, {Prop::Tub, 88, 10.85f, 0}}},
		{"dreistegen", "Dreistegen", "Drei Stege gab es hier einmal. Geblieben sind die Moosdächer und das Rauschen.", Biome::Brook, Realm::Valley, {-99, 9}, "talweg", {{1, 52, 12.5f}, {0, 108, 12.f}, {2, 172, 12.5f}, {1, 300, 12.5f}}, {{Post::Bed, 80, 7.5f}, {Post::Stall, 140, 7.5f}, {Post::Bench, 212, 7.f}, {Post::Bench2, 256, 7.5f}, {Post::Read, 332, 7.f}}, {{Prop::Big, 350, 9.75f, 0}, {Prop::Lamp, 152, 5.6f, 0}, {Prop::Lamp, 275, 5.6f, 0}, {Prop::Lamp, 58, 5.6f, 0}, {Prop::Lamp, 230, 7.35f, 0}, {Prop::Rack, 232, 10.f, 0}, {Prop::Hives, 30, 7.5f, 0}, {Prop::Garden, 18, 9.5f, 0}, {Prop::Garden, 205, 9.75f, 0}, {Prop::Stack, 182, 7.f, 0}, {Prop::Stack, 265, 10.25f, 0}, {Prop::Tub, 112, 6.1f, 0}, {Prop::Tub, 310, 7.1f, 0}}},
		{"seraphina", "Seraphina", "Helle Mauern, goldene Balken. Als hätte jemand das Dorf aus Morgenlicht gebaut.", Biome::Heaven, Realm::Sky, {322, 79}, nullptr, {{1, 352, 12.5f}, {0, 300, 12.f}, {2, 246, 12.5f}, {1, 192, 12.5f}}, {{Post::Bed, 325, 7.5f}, {Post::Stall, 274, 7.5f}, {Post::Bench2, 219, 7.5f}, {Post::Bench, 145, 7.f}, {Post::Look, 35, 7.f}}, {{Prop::Big, 65, 8.f, 0}, {Prop::Lamp, 128, 5.6f, 0}, {Prop::Lamp, 285, 5.6f, 0}, {Prop::Lamp, 8, 5.6f, 0}, {Prop::Lamp, 195, 5.6f, 0}, {Prop::Rack, 98, 8.f, 0}, {Prop::Hives, 170, 7.5f, 0}, {Prop::Garden, 122, 8.f, 0}, {Prop::Garden, 155, 9.5f, 0}, {Prop::Stack, 138, 9.75f, 0}, {Prop::Tub, 252, 7.35f, 0}, {Prop::Tub, 275, 11.6f, 0}}},
		{"nocthollow", "Nocthollow", "Dunkler Stein und violettes Licht. Jemand hat hier die Türen offen gelassen.", Biome::Abyss, Realm::Deep, {157, 45}, nullptr, {{0, 25, 12.5f}, {2, 338, 12.5f}, {1, 255, 14.f}, {1, 166, 14.f}}, {{Post::Stall, 1, 7.f}, {Post::Bed, 52, 7.f}, {Post::Bench, 312, 6.5f}, {Post::Read, 78, 6.f}, {Post::Bench2, 136, 7.5f}}, {{Prop::Big, 285, 8.f, 0}, {Prop::Lamp, 182, 5.6f, 0}, {Prop::Lamp, 340, 5.6f, 0}, {Prop::Lamp, 28, 7.1f, 0}, {Prop::Lamp, 90, 7.85f, 0}, {Prop::Rack, 198, 8.f, 0}, {Prop::Hives, 260, 8.25f, 0}, {Prop::Garden, 172, 8.75f, 0}, {Prop::Garden, 80, 9.5f, 0}, {Prop::Stack, 98, 9.75f, 0}, {Prop::Stack, 225, 11.75f, 0}, {Prop::Tub, 50, 11.6f, 0}}}});
	return v;
}
static V2 polar(V2 c, float deg, float r) { const float a = deg * kPi / 180; return {c.x + std::cos(a) * r, c.y + std::sin(a) * r}; }
static float facing(float deg) { const float a = deg * kPi / 180; return std::atan2(-std::cos(a), std::sin(a)); } // -Y zeigt zur Mitte
static Xf houseXf(const World* w, size_t v, size_t h) {
	const VillageDef& V = villages()[v]; const VillageHouse& H = V.houses[h]; const V2 c = polar(V.c, H.deg, H.r); Xf x{{c.x, c.y, 0}, qYaw(facing(H.deg))}; if (!w) return x; const HouseSpec s = homeSpec(H.kind, V.biome); float hi = -1e9f;
	for (int i = 0; i <= 8; ++i) for (int j = 0; j <= 8; ++j) { const V3 q = x.at({(float(i) / 4 - 1) * s.hx, (float(j) / 4 - 1) * s.hy, 0}); hi = std::max(hi, ground(*w, V.realm, q.x, q.y)); } x.p.z = hi + .10f; return x;
}
static std::vector<std::vector<Xf>>& placed() { static std::vector<std::vector<Xf>> p; return p; } // Lage steht nach dem Bau der Welt fest und haengt nur vom Gelaende ab
static std::vector<std::vector<V3>>& postAt() { static std::vector<std::vector<V3>> p; return p; }
static std::vector<V3>& mids() { static std::vector<V3> m; return m; }
Xf villageHouse(size_t v, size_t h) { return placed()[v][h]; }
V3 villageMid(size_t i) { return mids()[i]; }
Xf villagePost(size_t v, size_t j) { return {postAt()[v][j], qYaw(facing(villages()[v].posts[j].deg))}; }
bool villagesPlaced() { return mids().size() == villages().size() && !mids().empty(); }
V3 villageSpout(size_t i) { if (villages()[i].far) return {0, 0, -999}; const Biome b = villages()[i].biome; return b == Biome::Brook ? mids()[i] + V3{-.155f, 0, .57f} : b == Biome::Heaven ? mids()[i] + V3{0, 0, 1.22f} : V3{0, 0, -999}; }
V3 homeHearth(int kind) { static const V3 at[kHomeKinds] = {{2.f, .3f, .5f}, {2.55f, 1.55f, .5f}, {2.65f, .2f, .5f}}; return at[size_t(std::clamp(kind, 0, kHomeKinds - 1))]; }
V3 villageHearth(V3 near_) { V3 best{0, 0, -999}; float bd = 14; for (size_t v = 0; v < placed().size(); ++v) if (dist(near_, mids()[v]) < 40) for (size_t h = 0; h < placed()[v].size(); ++h) { const V3 p = placed()[v][h].at(homeHearth(villages()[v].houses[h].kind)); if (const float d = dist(p, near_); d < bd) { bd = d; best = p; } } for (size_t h = 0; h < hamlets().size(); ++h) if (const HamletPlan& q = hamletPlan(h); dist(near_, q.at.p) < 70) for (const V3& p : q.hearths) if (const float d = dist(p, near_); d < bd) { bd = d; best = p; } return best; }
bool folkSite(Realm r, float x, float y, float m) {
	if (errandSite(r, x, y, m) || taleSite(r, x, y, m)) return true;
	for (size_t v = 0; v < villages().size(); ++v) { const VillageDef& V = villages()[v]; if (V.far || V.realm != r || len(V2{x, y} - V.c) > 26 + m) continue; if (len(V2{x, y} - V.c) < 5.2f + m) return true;
		for (size_t h = 0; h < V.houses.size(); ++h) { const Xf X = houseXf(nullptr, v, h); const V3 q = X.toLocal({x, y, 0}); const HouseSpec s = homeSpec(V.houses[h].kind, V.biome); if (std::fabs(q.x) < s.hx + 1.1f + m && std::fabs(q.y) < s.hy + 1.1f + m) return true; const float lane = std::fabs(q.x - s.floors[0].op[0].pos); if (lane < 1.1f + m && q.y < 0 && q.y > -V.houses[h].r) return true; }
		for (const VillagePost& p : V.posts) if (len(V2{x, y} - polar(V.c, p.deg, p.r)) < 2.2f + m) return true;
		for (const VillageProp& p : V.props) if (len(V2{x, y} - polar(V.c, p.deg, p.r)) < propRadius(p.kind) + .3f + m) return true; } return false;
}
static void heart(Arch& A, Kit& k, Biome b) { // Mitte des Dorfs
	if (b == Biome::Lake) { // Ziehbrunnen mit Dach
		k.lathe(Mat::Stone, {0, 0, -.3f}, {{1.05f, 0}, {1.05f, 1.1f}, {.78f, 1.1f}, {.78f, .55f}, {0, .55f}}, 20, hex(0x98a2a8)); k.colBox({0, 0, .4f}, {.85f, .85f, .42f}, Mat::Stone); const Col w = hex(0x5a5046); for (float x : {-.95f, .95f}) k.box(Mat::Timber, {x, 0, 1.2f}, {.08f, .08f, 1.2f}, w, .015f); const bool c0 = k.collide; k.collide = false; k.beam(Mat::Timber, {-1.05f, 0, 1.75f}, {1.05f, 0, 1.75f}, .13f, .13f, w); k.tube(Mat::Rope, {0, 0, 1.7f}, {0, 0, 1.12f}, .015f, .015f, 6, hex(0xc9b48a)); Arch::barrel(k, {0, 0, .85f}, .17f, .3f, hex(0x8a7258)); for (float s : {-1.f, 1.f}) { const V3 u = norm(V3{0, s * 1.05f, -.72f}), n = norm(V3{0, s * .72f, 1.05f}); const Quat q = lookQuat({1, 0, 0}, n); k.box(Mat::Planks, V3{0, 0, 2.95f} + u * .64f, {1.32f, .64f, .025f}, hex(0x7a6a58), .006f, q); for (int i = 0; i < 6; ++i) for (int j = 0; j < 11; ++j) k.box(Mat::Shingle, V3{-1.3f + .26f * (float(j) + (i & 1 ? .1f : -.05f)), 0, 2.97f} + u * (.12f + .21f * float(i)) + n * (.03f + .008f * float(6 - i)), {.125f, .15f, .012f}, k.vary(hex(0x52667a), .14f), 0, q * Quat::axis({1, 0, 0}, s * -.05f)); }
		k.beam(Mat::Timber, {-1.4f, 0, 3.f}, {1.4f, 0, 3.f}, .11f, .09f, w); for (float x : {-.95f, .95f}) { for (float s : {-1.f, 1.f}) { k.beam(Mat::Timber, {x, s * .06f, 2.86f}, {x, s * .98f, 2.24f}, .09f, .08f, w); k.beam(Mat::Timber, {x, 0, 1.95f}, {x, s * .62f, 2.44f}, .06f, .06f, w); } k.beam(Mat::Timber, {x, -.85f, 2.3f}, {x, .85f, 2.3f}, .08f, .09f, w); } k.lathe(Mat::Timber, {0, 0, 1.75f}, {{0, -.7f}, {.11f, -.7f}, {.11f, .7f}, {0, .7f}}, 12, hex(0x7a6448), lookQuat({0, 1, 0}, {1, 0, 0})); for (int i = 0; i < 9; ++i) k.lathe(Mat::Rope, {-.16f + .04f * float(i), 0, 1.75f}, {{.11f, -.018f}, {.132f, 0}, {.11f, .018f}}, 12, hex(0xc9b48a), lookQuat({0, 1, 0}, {1, 0, 0})); // Welle mit Seil
		k.path(Mat::Iron, {{1.05f, 0, 1.75f}, {1.2f, 0, 1.75f}, {1.2f, -.22f, 1.55f}, {1.4f, -.22f, 1.55f}}, .018f, 7, hex(0x3a3a40)); k.lathe(Mat::Glaze, {0, 0, .3f}, {{.77f, 0}, {0, .004f}}, 20, hex(0x35586a)); for (int i = 0; i < 14; ++i) { const float a = kTau * float(i) / 14 + .1f; k.box(Mat::Stone, {std::cos(a) * .92f, std::sin(a) * .92f, .82f}, {.16f, .19f, .045f}, k.vary(hex(0xa8b0b4), .08f), .02f, qYaw(a)); } k.collide = c0;
	} else if (b == Biome::Brook) { // Waschtrog aus einem Stamm, Mast mit Wimpeln
		{ k.colBox({.5f, 0, .32f}, {1.15f, .42f, .32f}, Mat::Log); const bool c0 = k.collide; k.collide = false; const Col bark = hex(0x7a6644), cut = hex(0xc8a878); const int N = 14; auto P = [&](int j, float rr) { const float a = kPi + kPi * float(j) / N; return V3{0, std::cos(a) * rr, .62f + std::sin(a) * rr * 1.25f}; }; // ausgehoehlter Stamm auf zwei Lagern, Wasser laeuft aus einem Rohr zu
			for (int j = 0; j < N; ++j) { const V3 a = P(j, .42f), b1 = P(j + 1, .42f), c = P(j, .32f), d = P(j + 1, .32f), l{-.65f, 0, 0}, h{1.65f, 0, 0}, li{-.52f, 0, 0}, hi{1.52f, 0, 0}; k.quad(Mat::Bark, a + l, b1 + l, b1 + h, a + h, k.vary(bark, .08f), true); k.quad(Mat::Log, c + li, c + hi, d + hi, d + li, cut * .8f, true); k.quad(Mat::Log, a + l, c + l, d + l, b1 + l, cut, true); k.quad(Mat::Log, a + h, b1 + h, d + h, c + h, cut, true); k.triFace(Mat::Log, V3{0, 0, .62f} + li, c + li, d + li, cut * .75f); k.triFace(Mat::Log, V3{0, 0, .62f} + li, d + li, c + li, cut * .75f); k.triFace(Mat::Log, V3{0, 0, .62f} + hi, c + hi, d + hi, cut * .75f); k.triFace(Mat::Log, V3{0, 0, .62f} + hi, d + hi, c + hi, cut * .75f); k.quad(Mat::Log, c + l, d + l, d + li, c + li, cut * .8f, true); k.quad(Mat::Log, c + hi, d + hi, d + h, c + h, cut * .8f, true); }
			for (float s : {-1.f, 1.f}) k.box(Mat::Log, {.5f, s * .37f, .622f}, {1.15f, .05f, .012f}, cut, .004f); k.box(Mat::Glaze, {.5f, 0, .555f}, {1.02f, .32f, .006f}, hex(0x5a96a0)); for (float x : {-.35f, 1.35f}) k.box(Mat::Log, {x, 0, .04f}, {.1f, .46f, .12f}, hex(0x6a5438), .03f);
			k.box(Mat::Timber, {-.8f, 0, .55f}, {.09f, .09f, .75f}, hex(0x58462c), .02f); k.tube(Mat::Log, {-.86f, 0, 1.12f}, {-.3f, 0, 1.02f}, .055f, .045f, 9, hex(0x8a7048)); k.path(Mat::Glaze, {{-.3f, 0, 1.01f}, {-.22f, 0, .95f}, {-.17f, 0, .75f}, {-.155f, 0, .55f}}, .022f, 7, hex(0xbfe4ea), .032f); for (int i = 0; i < 5; ++i) k.lathe(Mat::Glaze, {-.155f, 0, .562f}, {{.06f + .05f * float(i), 0}, {.066f + .05f * float(i), .004f}, {.072f + .05f * float(i), 0}}, 16, hex(0xd8f0f2)); Arch::barrel(k, {1.95f, .35f, 0}, .2f, .32f, hex(0x8a7048)); k.box(Mat::Cloth, {1.05f, -.37f, .66f}, {.2f, .1f, .03f}, {.86f, .84f, .74f, 0}, .02f); k.collide = c0; } k.box(Mat::Timber, {-1.05f, 0, 2.2f}, {.09f, .09f, 2.2f}, hex(0x58462c), .02f); for (int i = 0; i < 3; ++i) { const float a = kTau * float(i) / 3 + .5f; const V3 e = V3{-1.05f, 0, 0} + V3{std::cos(a), std::sin(a), 0} * 4.2f; const bool c0 = k.collide; k.collide = false; k.box(Mat::Timber, e + V3{0, 0, 1.3f}, {.05f, .05f, 1.5f}, hex(0x58462c), .01f); Arch::pennant(k, {-1.05f, 0, 4.3f}, e + V3{0, 0, 2.7f}, .35f, 9, hex(0xc8402c), hex(0xe8d9b8)); k.collide = c0; }
	} else if (b == Biome::Heaven) { // Brunnen in zwei Schalen
		k.lathe(Mat::Marble, {0, 0, -.25f}, {{1.6f, 0}, {1.6f, .62f}, {1.38f, .7f}, {1.34f, .5f}, {.22f, .46f}, {.16f, 1.2f}, {.7f, 1.42f}, {.72f, 1.5f}, {.14f, 1.42f}, {.08f, 1.9f}, {0, 1.95f}}, 32, hex(0xf6f0e4)); k.colBox({0, 0, .3f}, {1.2f, 1.2f, .3f}, Mat::Marble); const bool c0 = k.collide; k.collide = false; k.lathe(Mat::Glaze, {0, 0, .36f}, {{1.37f, 0}, {0, .01f}}, 32, hex(0x9fd4e4)); k.lathe(Mat::Glaze, {0, 0, 1.2f}, {{.66f, 0}, {0, .01f}}, 24, hex(0x9fd4e4)); k.lathe(Mat::Brass, {0, 0, .42f}, {{1.62f, 0}, {1.62f, .05f}, {1.36f, .05f}}, 32, hex(0xd6b25c)); Col g = hex(0xffe2a0); g.a = .8f; crystals(k, {0, 0, 1.68f}, {0, 0, 1}, .5f, 5, g); k.collide = c0; A.light(k, {0, 0, 2.f}, 9, .8f, hex(0xffe2a0), true);
	} else { Col c = hex(0x9a5cff); c.a = 1; k.lathe(Mat::Stone, {0, 0, -.3f}, {{1.5f, 0}, {1.45f, .7f}, {1.2f, .8f}, {0, .82f}}, 14, hex(0x564e6a)); k.colBox({0, 0, .25f}, {1.1f, 1.1f, .28f}, Mat::Stone); const bool c0 = k.collide; k.collide = false; crystals(k, {0, 0, .5f}, {0, 0, 1}, 2.3f, 9, c); k.collide = c0; A.light(k, {0, 0, 2.2f}, 15, 1.2f, hex(0x9a62ff), false); }
}
namespace leben { void obststand(Kit& k, uint32_t art); } // LebenTal.cpp
static void goods(Kit& k, Biome b) { // was auf dem Stand liegt
	for (int i = 0; i < 7; ++i) { const V3 p{-.62f + .2f * float(i), k.rng.range(-.14f, .14f), .86f}; if (b == Biome::Lake) { k.sphere(Mat::Glaze, p + V3{0, 0, .04f}, {.05f, .15f, .035f}, 8, k.vary(hex(0x9ab4c0), .1f)); k.box(Mat::Cloth, p + V3{0, .17f, .04f}, {.045f, .035f, .008f}, {.5f, .6f, .65f, 0}); } else if (b == Biome::Abyss) { Col c = i % 2 ? hex(0x4fe0e8) : hex(0x9a5cff); c.a = .8f; crystals(k, p, {0, 0, 1}, .2f, 3, c); } }
	if (b != Biome::Lake && b != Biome::Abyss) leben::obststand(k, b == Biome::Heaven ? 1 : 0);
}
static V3 postStand(Post p) { return p == Post::Bench ? V3{0, 0, .45f} : p == Post::Stall ? V3{0, .85f, 0} : p == Post::Bed ? V3{0, 1.05f, 0} : p == Post::Bench2 ? V3{0, .82f, 0} : V3{}; }
static V3 postNode(Post p) { return p == Post::Bench ? V3{0, -.95f, 0} : p == Post::Stall || p == Post::Bed || p == Post::Bench2 ? V3{1.75f, .5f, 0} : V3{}; }
static void postGeo(Arch& A, Kit& k, Post p, Biome b) {
	const Tone& t = tone(b); const Col wood = hex(t.wood); Col c1 = hex(t.cloth), c2 = hex(0xe8dcc0); c1.a = c2.a = 0;
	if (p == Post::Bench) Arch::bench(k, {}, .85f, .19f, wood);
	else if (p == Post::Stall) { Arch::table(k, {}, .95f, .36f, .85f, wood); for (float x : {-1.f, 1.f}) for (float y : {-.5f, 1.25f}) k.box(Mat::Timber, {x * 1.08f, y, 1.25f}, {.045f, .045f, 1.25f}, hex(t.trim), .01f); const bool c0 = k.collide; k.collide = false; for (int i = 0; i < 6; ++i) { const float x0 = -1.25f + 2.5f * float(i) / 6, x1 = x0 + 2.5f / 6; k.quad(Mat::Cloth, {x0, 1.5f, 2.78f}, {x1, 1.5f, 2.78f}, {x1, -.95f, 2.3f}, {x0, -.95f, 2.3f}, i % 2 ? c1 : c2, true); k.quad(Mat::Cloth, {x0, -.95f, 2.3f}, {x1, -.95f, 2.3f}, {x1, -.97f, 2.08f}, {x0, -.97f, 2.08f}, i % 2 ? c1 : c2, true); } goods(k, b); k.collide = c0; lamp(A, k, {.8f, .1f, .86f}, b); }
	else if (p == Post::Bed) { k.box(b == Biome::Heaven ? Mat::Marble : b == Biome::Abyss ? Mat::Stone : Mat::Timber, {0, 0, 0}, {1.15f, .62f, .16f}, b == Biome::Heaven ? hex(0xf2ead8) : b == Biome::Abyss ? hex(0x564e6a) : hex(t.trim), .03f); const bool c0 = k.collide; k.collide = false; k.box(Mat::Leather, {0, 0, .15f}, {1.05f, .52f, .03f}, hex(0x43301f)); for (int i = 0; i < 26; ++i) { const V3 q{k.rng.range(-.98f, .98f), k.rng.range(-.45f, .45f), .18f}; const float h = k.rng.range(.12f, .34f); if (b == Biome::Abyss) { Col g = i % 3 ? hex(0x4fe0e8) : hex(0xff5c9a); g.a = 1; k.tube(Mat::Plaster, q, q + V3{0, 0, h}, .014f, .01f, 6, hex(0xb8b0cc)); k.sphere(Mat::Crystal, q + V3{0, 0, h}, {.07f, .07f, .045f}, 8, g); } else { for (int j = 0; j < 3; ++j) { k.rng.next(); k.rng.next(); k.vary({}, .1f); } if (i % 5 == 0 && i < 25) blumen(k, {-.84f + .42f * float(i / 5 % 5), i % 2 ? -.22f : .22f, .18f}, .26f, .24f, .30f, 9, uint32_t(i / 5) + (b == Biome::Heaven ? 1u : 6u)); } } k.collide = c0; }
	else if (p == Post::Bench2) { Arch::table(k, {}, 1.f, .36f, .9f, wood); const bool c0 = k.collide; k.collide = false; k.beam(Mat::Timber, {-.8f, .05f, .95f}, {.75f, -.06f, .95f}, .12f, .06f, k.vary(wood, .1f)); k.box(Mat::Iron, {.55f, .2f, .94f}, {.1f, .035f, .03f}, hex(0x5a5a62), .008f); k.collide = c0; Arch::crate(k, {-1.45f, .1f, 0}, {.3f, .28f, .26f}, wood); lamp(A, k, {-.85f, -.15f, .91f}, b); }
	else if (p == Post::Read) { k.box(Mat::Timber, {-.75f, .55f, .9f}, {.05f, .05f, .95f}, hex(t.trim), .01f); lamp(A, k, {-.75f, .55f, 1.86f}, b); Arch::crate(k, {-.75f, 1.05f, 0}, {.3f, .28f, .26f}, wood); }
	else { Arch::rail(k, {-1.f, .65f, 0}, {1.f, .65f, 0}, hex(t.trim)); }
}
static constexpr int kRing = 8;
namespace leben { void haus(World& w, const std::string& id, const Xf& X); void talplatz(World& w); void valplatz(World& w, V2 c, const Xf& stand); void himmelplatz(World& w, const std::vector<Xf>& P); void tiefplatz(World& w, const std::vector<Xf>& P); /* LebenFern.cpp, LebenTief.cpp */ } // was in den Stuben von Laerchenfall und Valdoria herumliegt, siehe Hamlets/LebenAlt.cpp
void buildVillages(World& w) {
	{ const Xf x{{kStall.x, kStall.y, w.terrain.height(kStall.x, kStall.y)}, qYaw(kStallYaw)}; Kit k(w.geo("marktstand"), x, 6090); Arch A{w}; postGeo(A, k, Post::Stall, Biome::Larch); w.nav.add("markt", x.at({-1.75f, .5f, 0})); w.nav.link("markt", "platz"); w.places.push_back({"marktstand", "Miras Marktstand", "", PlaceKind::Landmark, x.p, 0, w.nav.find("markt"), false}); } // Laden von Laerchenfall, siehe Market.cpp
	std::vector<std::vector<Xf>> P; std::vector<V3> M; std::vector<std::vector<V3>> B;
	for (size_t v = 0; v < villages().size(); ++v) {
		if (villages()[v].far) { const int h = hamletOf(v); const LandSite* s = h < 0 ? nullptr : landSite(hamlets()[size_t(h)].site); M.push_back(s ? V3{s->p.x, s->p.y, s->z} : V3{0, 0, -999}); P.push_back({}); B.push_back({}); continue; } // steht in Hamlet.cpp
		const VillageDef& V = villages()[v]; const std::string id = V.id, mesh = std::string(V.realm == Realm::Sky ? "himmel." : V.realm == Realm::Deep ? "tiefe." : "") + "dorf."; const float mz = ground(w, V.realm, V.c.x, V.c.y); M.push_back({V.c.x, V.c.y, mz}); P.push_back({}); B.push_back({});
		auto on = [&](V2 q) { return V3{q.x, q.y, ground(w, V.realm, q.x, q.y)}; }; std::vector<V3> ring; for (int i = 0; i < kRing; ++i) { ring.push_back(on(polar(V.c, 360.f * float(i) / kRing, 3.4f))); w.nav.add(id + ".r" + std::to_string(i), ring.back()); } for (int i = 0; i < kRing; ++i) w.nav.link(id + ".r" + std::to_string(i), id + ".r" + std::to_string((i + 1) % kRing));
		auto toRing = [&](const std::string& n) { const V3 q = w.nav.n[size_t(w.nav.find(n))].p; int b = 0; for (int i = 1; i < kRing; ++i) if (distXY(q, ring[size_t(i)]) < distXY(q, ring[size_t(b)])) b = i; w.nav.link(n, id + ".r" + std::to_string(b)); };
		{ Geo& g = w.geo(mesh + id); Kit k(g, {M.back(), {}}, uint32_t(6100 + v)); Arch A{w}; heart(A, k, V.biome); for (size_t i = 0; i < V.posts.size(); ++i) { const VillagePost& p = V.posts[i]; B.back().push_back(on(polar(V.c, p.deg, p.r))); Kit q(g, {on(polar(V.c, p.deg, p.r)), qYaw(facing(p.deg))}, uint32_t(6150 + v * 10 + i)); postGeo(A, q, p.kind, V.biome); const std::string n = id + ".p" + std::to_string(i); const V3 e = q.xf.at(postNode(p.kind)); w.nav.add(n, on(e.xy())); toRing(n); }
			Kit all(g, {}, uint32_t(6400 + v)); std::vector<std::pair<V2, V2>> lanes; for (size_t h = 0; h < V.houses.size(); ++h) { const HouseSpec s = homeSpec(V.houses[h].kind, V.biome); const V2 to = houseXf(nullptr, v, h).at({s.floors[0].op[0].pos, -s.hy - 1.1f, 0}).xy(), d = to - V.c; lanes.push_back({V.c + d * (4.9f / len(d)), to}); } squareDetail(all, V.biome, V.c, on, lanes);
			for (size_t i = 0; i < V.props.size(); ++i) { const VillageProp& p = V.props[i]; Kit q(g, {on(polar(V.c, p.deg, p.r)), qYaw(facing(p.deg) + p.turn)}, uint32_t(6500 + v * 20 + i)); propGeo(w, q, p.kind, V.biome); } }
		if (V.trail) { const std::string pre = std::string("weg.") + V.trail + "."; int a = -1, b = 0; float bd = 1e9f; for (size_t i = 0; i < w.nav.n.size(); ++i) if (w.nav.n[i].id.rfind(pre, 0) == 0) for (int j = 0; j < kRing; ++j) if (const float d = dist(w.nav.n[i].p, ring[size_t(j)]); d < bd) { bd = d; a = int(i); b = j; } w.nav.link(a, w.nav.find(id + ".r" + std::to_string(b))); }
		w.places.push_back({id, V.name, "", PlaceKind::Landmark, M.back(), 0, w.nav.find(id + ".r0"), V.realm != Realm::Valley});
		for (size_t h = 0; h < V.houses.size(); ++h) {
			const int kind = V.houses[h].kind; const Xf X = houseXf(&w, v, h); P.back().push_back(X); const std::string base = id + ".h" + std::to_string(h); HouseSpec s = homeSpec(kind, V.biome); s.id = base; Geo& g = w.geo(mesh + base); const float yaw = facing(V.houses[h].deg); buildHouse(w, g, X.p, yaw, s, uint32_t(6200 + v * 10 + h)); Kit k(g, X, uint32_t(6300 + v * 10 + h)); Arch A{w}; const float dx = s.floors[0].op[0].pos;
			k.box(V.biome == Biome::Heaven ? Mat::Marble : Mat::Stone, {0, 0, -2.1f}, {s.hx + .1f, s.hy + .1f, .7f}, s.face, .05f); // tieferes Fundament am Hang
			auto low = [&](float y) { const V3 q = X.at({dx, y, 0}); return ground(w, V.realm, q.x, q.y) - X.p.z; }; const float drop = -low(-s.hy - .9f); float front = -s.hy - 1.f; const Mat sm = V.biome == Biome::Larch || V.biome == Biome::Brook ? Mat::Floor : Mat::Stone;
			if (drop > .3f) { const float run = std::max(.8f, drop * 1.5f); front -= run; const float z = low(-s.hy - .5f - run); k.boxMinMax(sm, {dx - .75f, -s.hy - .55f, -.14f}, {dx + .75f, -s.hy - .08f, 0}, s.face); Arch::stair(k, {dx, -s.hy - .5f - run, z}, {dx, -s.hy - .5f, 0}, 1.4f, sm == Mat::Stone ? s.face : hex(tone(V.biome).wood), sm == Mat::Stone); } else k.box(sm, {dx, -s.hy - .4f, -.14f}, {.75f, .35f, .11f}, s.face, .03f);
			const V3 e = X.at({dx, front, 0}); w.nav.add(base + ".vor", on(e.xy())); w.nav.add(base + ".innen", X.at({dx, -s.hy + 1.1f, 0})); w.nav.link(base + ".vor", base + ".innen"); toRing(base + ".vor"); homeInside(w, k, kind, V.biome, base); homeDetail(w, k, s, kind, V.biome, false); houseDetail(k, s, V.biome, kind == 1 ? (h ? 3 : 1) : kind, [&](float x, float y) { const V3 q = X.at({x, y, 0}); return ground(w, V.realm, q.x, q.y) - X.p.z; }, false); lamp(A, k, {dx + .95f, -s.hy - .22f, 1.75f}, V.biome); k.box(Mat::Iron, {dx + .95f, -s.hy - .12f, 1.73f}, {.03f, .14f, .015f}, hex(0x3a3a40));
			const bool gate = V.realm != Realm::Valley; const std::string deep = base + (kind == 1 ? ".og" : ".mitte"); w.places.push_back({base, std::string(s.name) + " in " + V.name, base, PlaceKind::Building, X.p, 0, w.nav.find(base + ".vor"), gate}); w.places.push_back({base + ".eingang", "Eingang", base, PlaceKind::Entrance, X.at({dx, -s.hy, 0}), 0, w.nav.find(base + ".vor"), gate}); w.places.push_back({base + ".stube", "Stube", base, PlaceKind::Room, X.at({dx, -s.hy + 1.1f, 0}), 0, w.nav.find(base + ".innen"), gate}); w.places.push_back({deep, kind == 0 ? "Schlafecke" : kind == 1 ? "Schlafboden" : "Werkbank", base, PlaceKind::Room, w.nav.n[size_t(w.nav.find(deep))].p, kind == 1 ? 1 : 0, w.nav.find(deep), gate});
		}
	}
	for (const auto& h : std::initializer_list<std::pair<const char*, V3>>{{"weberei", layout::kMill}, {"lager", layout::kStore}, {"zimmerei", layout::kCarp}, {"wohnhaus", layout::kHome}, {"turm", layout::kTower}}) leben::haus(w, h.first, {h.second, {}});
	leben::talplatz(w); leben::valplatz(w, villages()[0].c, {B[0][0], qYaw(facing(villages()[0].posts[0].deg))}); // Valdoria: Post 0 ist der Marktstand
	for (size_t h = 0; h < P[0].size(); ++h) leben::haus(w, "dorf.valdoria.h" + std::to_string(h), P[0][h]);
	if (placed().size() != P.size()) { placed() = std::move(P); mids() = std::move(M); postAt() = std::move(B); }
	leben::himmelplatz(w, placed()[2]); leben::tiefplatz(w, placed()[3]); // fragen nach dem Kopfgeldbrett, darum nach der Lage
}

// ------------------------------------------------------------------ Leute
int folkIndex(const std::string& n) { const auto& d = folkDefs(); for (size_t i = 0; i < d.size(); ++i) if (n == d[i].name) return int(i); return -1; }
Look folkLook(int i) {
	if (const int v = folkDefs()[size_t(i)].village; v >= 0 && villages()[size_t(v)].far) return hamletLook(i);
	const FolkDef& d = folkDefs()[size_t(i)]; const Biome b = d.village < 0 ? Biome::Larch : villages()[size_t(d.village)].biome; Look l; Rng r(uint32_t(7700 + i * 13)); l.seed = uint32_t(300 + i * 7); l.h = d.height; l.style = HairStyle(d.hair % 6); l.beard = d.beard; l.skirt = d.skirt; l.skirtLen = d.skirt == 1 ? r.range(.5f, .72f) : r.range(.18f, .28f); l.bulk = d.beard ? r.range(1.05f, 1.18f) : r.range(.96f, 1.08f); l.iris = int(r.next() % 5); l.apron = i % 3 == 0; l.collar = i % 2 == 0; l.cape = b == Biome::Heaven ? i % 2 == 0 : b == Biome::Abyss && i % 2; l.scarfOn = b == Biome::Lake && i % 2;
	static const uint32_t skin[] = {0xf0c6a6, 0xe8b896, 0xd79f7c, 0xb97f5c, 0x8d5c40, 0xddaa88}, hair[] = {0x2d2530, 0x5d3b22, 0xb5532f, 0xd6a45c, 0xa9a49c, 0x1f2430, 0x7a4a2c}; static const uint32_t coat[5][5] = {{0x7d8a5c, 0x9a6a4e, 0x5f7f86, 0x8d6749, 0x7b5360}, {0x4d6484, 0x5c7480, 0x6f7f8c, 0x3f5870, 0x70606c}, {0x76803f, 0x8a6a3c, 0x5f7548, 0x9a7f4c, 0x6a5a34}, {0xe8dcc0, 0xc8d8ec, 0xe0c890, 0xd4e0d8, 0xecd8d0}, {0x4a3a6c, 0x35304e, 0x5c3a64, 0x2e3a5c, 0x54406e}};
	l.skin = hex(skin[r.next() % 6]); l.hair = hex(b == Biome::Heaven ? (i % 2 ? 0xe8dcc0 : 0xc9b48a) : b == Biome::Abyss ? (i % 2 ? 0xc8c4dc : 0x2a2440) : hair[r.next() % 7]); l.coat = hex(coat[size_t(b)][size_t(i) % 5]); l.lining = l.coat * .62f; l.lining.a = 1; l.shirt = hex(b == Biome::Abyss ? 0x8a84a4 : 0xe9dfc6); l.pants = hex(b == Biome::Heaven ? 0xb8a888 : b == Biome::Abyss ? 0x2a2636 : 0x4d4a48); l.boots = hex(b == Biome::Heaven ? 0xa8884c : b == Biome::Abyss ? 0x2c2638 : 0x5b4230); l.trim = hex(b == Biome::Heaven ? 0xd6b25c : b == Biome::Abyss ? 0x9a5cff : b == Biome::Lake ? 0xa8c0cc : b == Biome::Brook ? 0xc8b45c : 0xe0b257); l.scarf = hex(b == Biome::Lake ? 0x7fa0b4 : 0xc8b48a); return l;
}
static const char* keep(const std::string& s) { static std::set<std::string> k; return k.insert(s).first->c_str(); } // Spot haelt nur einen Zeiger
std::vector<Spot> folkDay(int i, const std::string& home, const Xf& at, int kind, int bed) {
	const FolkDef& d = folkDefs()[size_t(i)]; const HomePlan& P = homePlan(kind); const float yaw = yawOf(at.dir({1, 0, 0})), e = .13f * float(i % 5); std::vector<Spot> s; auto in = [&](float h, const HomeSpot& q, Act a) { s.push_back({h, keep(home + "." + q.node), a, at.at(q.p), wrapPi(q.yaw + yaw)}); }; const HomeSpot &seat = P.seats[size_t(bed) % P.seats.size()], &cot = P.beds[size_t(bed) % P.beds.size()];
	if (d.village >= 0) {
		const size_t vi = size_t(d.village); const VillageDef& V = villages()[vi]; const V3 mid = villageMid(vi); const int n = int(V.posts.size()), me = i % 5; auto post = [&](float h, int p) { const size_t j = size_t(p % n); const VillagePost& q = V.posts[j]; const float a = facing(q.deg); const Xf x{postAt()[vi][j], qYaw(a)}; V3 o = x.at(postStand(q.kind)); static const Act acts[] = {Act::Sit, Act::Stand, Act::Dig, Act::Read, Act::Work, Act::Look}; s.push_back({h, keep(std::string(V.id) + ".p" + std::to_string(j)), acts[size_t(q.kind)], o, wrapPi(a + (q.kind == Post::Look ? .5f : -.5f) * kPi)}); };
		auto square = [&](float h, int slot) { const float a = 360.f * float(slot) / 5 + 12.f; const V2 c = polar(V.c, a, 2.75f); const int r = int(std::lround(a / 45.f)) % kRing; s.push_back({h, keep(std::string(V.id) + ".r" + std::to_string(r)), Act::Talk, {c.x, c.y, mid.z}, a * kPi / 180 + (slot % 2 ? -1.9f : 1.9f)}); };
		in(6.f + e, seat, Act::Sit); post(7.1f + e, me); square(10.3f + e, me); post(11.f + e, me + 1); in(12.4f + e, seat, Act::Sit); if (!P.work.empty()) in(13.3f + e, P.work[0], Act::Work); else post(13.3f + e, me); post(16.4f + e, me + 2); square(18.2f + e * .5f, (me + 2) % 5); in(20.1f + e, seat, Act::Sit); in(21.4f + e, cot, Act::Sleep);
	} else { // Zugezogene: im Haus und an Orten, die in Laerchenfall immer frei sind
		struct T { const char* node; Act act; V3 p; float yaw; }; static const T place[] = {{"platz", Act::Talk, kSquare + V3{-3.4f, -2.4f, 0}, .7f}, {"probefeld", Act::Look, kTestField + V3{1.6f, .4f, 0}, 2.4f}, {"becken.ufer", Act::Look, {76.f, 9.f, 22.5f}, -.8f}, {"platz", Act::Read, kSquare + V3{3.4f, -2.6f, 0}, 2.2f}, {"bauplatz", Act::Read, kPlot + V3{.4f, -.3f, 0}, 1.2f}, {"platz", Act::Talk, kSquare + V3{-2.4f, 3.1f, 0}, -.7f}}; const int me = i % 6; auto go = [&](float h, int p) { const T& q = place[p % 6]; s.push_back({h, q.node, q.act, q.p, q.yaw}); };
		in(6.1f + e, seat, Act::Sit); go(7.4f + e, me); go(10.2f + e, me + 1); in(12.2f + e, seat, Act::Sit); if (!P.work.empty()) in(13.2f + e, P.work[0], Act::Work); else go(13.2f + e, me + 2); go(17.9f + e * .5f, me % 2 ? 0 : 5); in(20.f + e, seat, Act::Sit); in(21.5f + e, cot, Act::Sleep);
	}
	return s;
}
bool folkTalk(Facts& f, const std::string& name, float hour, float rain, std::vector<DialogLine>& d) {
	const int i = folkIndex(name); if (i < 0) return false; const FolkDef& q = folkDefs()[size_t(i)]; auto say = [&](const char* t) { d.push_back({name, t}); }; const std::string key = "gesagt.folk." + name;
	if (!f.has(key)) { f.set(key, 1); for (const char* t : q.meet) say(t); return true; } const auto turn = [&](const std::vector<const char*>& v, const char* what) { const std::string k = key + what; const int m = int(f.get(k)); f.set(k, float((m + 1) % int(v.size()))); say(v[size_t(m) % v.size()]); return true; }; // neue Doerfer: Nacht und Regen haben mehrere Saetze
	if (hour < 6 || hour > 21.2f) { if (!q.nights.empty()) return turn(q.nights, ".nacht"); if (*q.night) { say(q.night); return true; } }
	for (size_t k = 0; k < q.news.size(); ++k) if (f.has(q.news[k].fact) && !f.has(key + "." + std::to_string(k))) { f.set(key + "." + std::to_string(k), 1); say(q.news[k].text); return true; }
	if (rain > .5f) { if (!q.rains.empty()) return turn(q.rains, ".regen"); if (*q.rain) { say(q.rain); return true; } } const int n = int(f.get(key)); f.set(key, float(n + 1 > int(q.talk.size()) ? 1 : n + 1)); say(q.talk[size_t(n - 1) % q.talk.size()]); return true;
}
} // namespace aether
