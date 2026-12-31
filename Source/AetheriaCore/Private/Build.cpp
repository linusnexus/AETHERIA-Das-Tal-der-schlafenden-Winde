#include "Hamlets/Glutstrom.h"
#include "Aether/Turm.h"
#include "Aether/Arena.h"
#include "Aether/Saga.h"
#include "Aether/Tale.h"
#include "Aether/Errand.h"
#include "Aether/Isles.h"
#include "Aether/Hollow.h"
#include "Aether/Bath.h"
#include "Aether/Adit.h"
#include "Aether/Chute.h"
#include "Aether/Boss.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Weave.h"
#include "Arch.h"
#include "GrundBau.h"
#include <memory>

namespace aether {
using namespace layout;

const std::vector<FurnDef>& furnDefs() {
	static const std::vector<FurnDef> d = {{"bett", "Bett", "bretter:2", {1.f, .5f, .4f}}, {"tisch", "Tisch", "bretter:1", {.7f, .45f, .4f}}, {"bank", "Bank", "bretter:1", {.6f, .18f, .23f}}, {"regal", "Regal", "bretter:2", {.6f, .22f, .9f}}, {"kiste", "Kiste", "bretter:1", {.4f, .3f, .3f}}, {"lampe", "Laterne", "bretter:1", {.15f, .15f, .3f}}, {"teppich", "Teppich", "garn:1", {1.f, .7f, .05f}}, {"blumen", "Blumentopf", "", {.18f, .18f, .3f}}, {"drachenbild", "Erinnerungsdrachen", "garn:1", {.35f, .1f, .5f}}};
	return d;
}
static const FurnDef* furnDef(const std::string& k) { for (const FurnDef& d : furnDefs()) if (k == d.kind) return &d; return nullptr; }
const char* annexCost(int v) { static const char* c[kAnnexKinds] = {"bretter:4", "bretter:3", "bretter:6", "bretter:8", "bretter:12", "bretter:10"}; return c[std::clamp(v, 0, kAnnexKinds - 1)]; }
static V3 half(int v) { const HouseSpec s = annexSpec(v); return {s.hx, s.hy, 0}; }

V3 Game::snapAnnex(int v, V3 p, float yaw) const { // Bodenhoehe so, dass die Schwelle am Eingang stimmt
	const V3 h = half(v); const Xf x{p, qYaw(yaw)}; float hi = -1e9f; for (float a : {-1.f, 0.f, 1.f}) for (float b : {-1.f, 0.f, 1.f}) { const V3 q = x.at({a * h.x, b * h.y, 0}); hi = std::max(hi, soilAt(world, p, q.x, q.y)); } p.z = hi + .12f; return p;
}
void Game::checkAnnex(int v, V3 p, float yaw, std::vector<BuildProblem>& out, int pl) const {
	out.clear(); const HouseSpec s = annexSpec(v); const V3 h = half(v); const Xf x{p, qYaw(yaw)}; bool own = !mod.grund.land.empty(); for (float a : {-1.f, 0.f, 1.f}) for (float b : {-1.f, 0.f, 1.f}) own = own && mod.grund.ownAt(x.at({a * h.x, b * h.y, 0})); /* auf eigenem Land, auch draussen */ if (!own && (realmAt(p) != Realm::Valley || (pl >= 0 && size_t(pl) < players.size() && realmAt(players[size_t(pl)].m.p) != Realm::Valley))) out.push_back({mod.grund.nowhere(), p}); if (!own && len(p.xy()) > kWorldR - 12) out.push_back({"Hier baust du nur auf eigenem Land.", p});
	if (const int lot = own ? lotAt(realmAt(p), p.x, p.y) : -1; lot >= 0) for (int s2 = mod.grund.of(lot)->stage + 1; s2 <= kLotStages && out.empty(); ++s2) { const LotPart r = lotPart(lots()[size_t(lot)], s2); const Xf F = lotFrame(world, lots()[size_t(lot)]); for (float a = -1; a < 1.01f; a += .25f) for (float b = -1; b < 1.01f; b += .25f) if (const V3 q = x.at({a * h.x, b * h.y, 0}), l = F.toLocal(q); std::fabs(l.x - r.c.x) < r.h.x + .3f && std::fabs(l.y - r.c.y) < r.h.y + .3f && out.empty()) out.push_back({s2 == 3 ? "Hier entsteht beim Ausbau das Haus. Rücke den Anbau nach vorn." : s2 == 2 ? "Hier entsteht beim Ausbau der Unterstand. Rücke den Anbau ein Stück weiter." : "Hier wird beim Ausbau gearbeitet. Rücke den Anbau ein Stück weiter.", q}); }
	 if (realmAt(p) == Realm::Valley && arenaSite(world.terrain, p.x, p.y, std::max(h.x, h.y))) out.push_back({"Hier schläft ein Hüter. Auf seinem Platz baut niemand.", p}); if (realmAt(p) == Realm::Valley && Terrain::inVolume(p.x, p.y)) out.push_back({"Im Fels der Wasserfallwand trägt kein Fundament.", p}); if (realmAt(p) == Realm::Valley && rissSite(p.x, p.y, std::max(h.x, h.y) + 1)) out.push_back({"Hier ist die Luft geflickt. An der Naht baut niemand.", p}); if (realmAt(p) == Realm::Valley && turmSite(p.x, p.y, std::max(h.x, h.y) + 1)) out.push_back({"Hier steht der Turm der Winde. Sein Vorplatz bleibt frei.", p});
	for (float a : {-1.f, 0.f, 1.f}) for (float b : {-1.f, 0.f, 1.f}) if (const V3 q = x.at({a * h.x, b * h.y, 0}); watchSite(q.x, q.y, .7f) && out.empty()) out.push_back({"Hier stand das Wachfeuer. Der Platz bleibt frei.", q});
	for (float a : {-1.f, 0.f, 1.f}) for (float b : {-1.f, 0.f, 1.f}) if (const V3 q = x.at({a * h.x, b * h.y, 0}); weaveSite(q.x, q.y, .7f) && out.empty()) out.push_back({"Dieser Platz bleibt frei für die Weberei. Rücke den Anbau ein Stück weiter.", q});
	for (float a : {-1.f, 0.f, 1.f}) for (float b : {-1.f, 0.f, 1.f}) if (const V3 q = x.at({a * h.x, b * h.y, 0}); chuteFoot(q.x, q.y, .7f) && out.empty()) out.push_back({pondRim(q.x, q.y) < 1.5f ? "Hier liegt der Töpferweiher. Rücke den Anbau ein Stück weiter." : f.has("a.rutsche") ? "Hier steht die Talrutsche. Rücke den Anbau ein Stück weiter." : "Dieser Platz bleibt frei für die Töpferei. Rücke den Anbau ein Stück weiter.", q});
	for (float a = -1; a < 1.01f; a += .25f) for (float b = -1; b < 1.01f; b += .25f) if (const V3 q = x.at({a * h.x, b * h.y, 0}); bathFoot(q.x, q.y, .7f) && out.empty()) out.push_back({f.has("a.badehaus") ? "Hier steht das Badehaus mit seiner Leitung. Rücke den Anbau ein Stück weiter." : "Dieser Platz bleibt frei für die Töpferei. Rücke den Anbau ein Stück weiter.", q});
	for (float a = -1; a < 1.01f; a += .25f) for (float b = -1; b < 1.01f; b += .25f) if (const V3 q = x.at({a * h.x, b * h.y, 0}); tossFoot(q.x, q.y, .7f) && out.empty()) out.push_back({f.has("a.wurfbahn") ? "Hier fliegen Krüge zum Scheibenrad. Rücke den Anbau ein Stück weiter." : "Dieser Platz bleibt frei für die Töpferei. Rücke den Anbau ein Stück weiter.", q});
	if (realmAt(p) == Realm::Valley) for (int b = 0; b < kSterne && out.empty(); ++b) if (const V3 c = beetP(world, b), q = x.toLocal(c); std::fabs(q.x) < h.x + kBeetR + .5f && std::fabs(q.y) < h.y + kBeetR + .5f) out.push_back({"Hier liegt ein Beet der alten Gärtner. Rücke den Anbau ein Stück weiter.", c});
	for (int i = 0; i < kBanners && out.empty(); ++i) { const V3 b = bannerAt(world, i), q = x.toLocal(b); if (std::fabs(q.x) < h.x + .9f && std::fabs(q.y) < h.y + .9f) out.push_back({std::string("Hier steht ein Banner ") + bannerDef(i).where + (bannerUp(f, i) ? "." : ", sobald es gewebt ist.") + " Rücke den Anbau ein Stück weiter.", b}); }
	for (const Annex& o : annexes) { // auch was erst im Bau ist, belegt schon seinen ganzen Grundriss
		if (!out.empty()) break; const V3 g = half(o.variant); const Xf y{o.p, qYaw(o.yaw)}; bool apart = false; auto axis = [&](V3 d) { const float R = std::fabs(dot(x.dir({1, 0, 0}), d)) * h.x + std::fabs(dot(x.dir({0, 1, 0}), d)) * h.y + std::fabs(dot(y.dir({1, 0, 0}), d)) * g.x + std::fabs(dot(y.dir({0, 1, 0}), d)) * g.y; apart |= std::fabs(dot(flat(o.p - p), d)) > R + .3f; };
		for (const Xf* q : {&x, &y}) { axis(q->dir({1, 0, 0})); axis(q->dir({0, 1, 0})); } if (!apart) out.push_back({"Hier steht schon etwas.", o.p}); }
	std::vector<Contact> cs; for (float a = -h.x; a <= h.x + .01f; a += h.x / 3) for (float b = -h.y; b <= h.y + .01f; b += h.y / 3) { cs.clear(); const V3 q = x.at({a, b, .5f}); world.col.capsule(q + V3{0, 0, .2f}, q + V3{0, 0, s.floors.back().z + s.floors.back().h + 1.2f}, .3f, cs); for (const Contact& c : cs) if (c.mat != uint8_t(Mat::Terrain)) { out.push_back({"Hier steht schon etwas.", c.p}); a = 99; break; } if (a > 90) break; }
	const V3 door = x.at({s.floors[0].op[0].pos, -h.y - .9f, 0}); const float dz = p.z - soilAt(world, p, door.x, door.y); if (dz > 3.2f) out.push_back({"Der Eingang liegt " + std::to_string(int(dz + .5f)) + " m über dem Boden. Dreh den Anbau oder rücke ihn hangaufwärts.", door}); if (dz < -.5f) out.push_back({"Der Eingang steckt im Hang. Dreh den Anbau.", door});
	const V3 land = x.at({s.floors[0].op[0].pos, -h.y - 1.f - std::max(0.f, dz) * 1.35f, 0}); const WaterHit w = world.waterAt({land.x, land.y, soilAt(world, p, land.x, land.y)}); if (w.in && w.z - soilAt(world, p, land.x, land.y) > .5f) out.push_back({"Vor der Tür ist tiefes Wasser. Baue zuerst eine Brücke oder dreh den Anbau.", land}); if (realmAt(p) == Realm::Valley && world.terrain.normal(land.x, land.y).z < .64f) out.push_back({"Vor der Tür ist es zu steil zum Stehen.", land});
	for (size_t i = 0; i < players.size(); ++i) if (const V3 l = x.toLocal(players[i].m.p); players[i].used && std::fabs(l.x) < h.x + .5f && std::fabs(l.y) < h.y + .5f && l.z > -3 && l.z < 4) { out.push_back({int(i) == pl ? "Du stehst selbst auf dem Bauplatz." : players[i].name + " steht gerade hier.", players[i].m.p}); break; }
	for (const Npc& n : npcs) if (npcHere(n) && std::fabs(x.toLocal(n.m.p).x) < h.x + .4f && std::fabs(x.toLocal(n.m.p).y) < h.y + .4f && std::fabs(n.m.p.z - p.z) < 3) { out.push_back({n.name + " steht gerade hier.", n.m.p}); break; }
	for (const NavNode& n : world.nav.n) { const V3 l = x.toLocal(n.p); if (std::fabs(l.x) < h.x + .5f && std::fabs(l.y) < h.y + .5f && l.z < 3 && l.z > -7) { out.push_back({"Der Anbau würde einen Weg versperren.", n.p}); break; } }
	if (!out.empty() && out.back().text.rfind("Der Anbau", 0) == 0) return; const float R = len(h) + 1; // auch die Strecken zwischen den Wegpunkten bleiben frei
	for (size_t i = 0; i < world.nav.n.size(); ++i) for (int j : world.nav.n[i].to) { if (size_t(j) < i) continue; const V3 u = world.nav.n[i].p, w2 = world.nav.n[size_t(j)].p; const float L = distXY(u, w2); if (distXY(mix(u, w2, .5f), p) > L * .5f + R) continue; for (float d = 0; d < L; d += .5f) { const V3 q = mix(u, w2, d / L), l = x.toLocal(q); if (std::fabs(l.x) < h.x + .4f && std::fabs(l.y) < h.y + .4f && l.z < 3 && l.z > -7) { out.push_back({"Der Anbau würde einen Weg versperren.", q}); return; } } }
}

static void furnGeo(Kit& k, World& w, const std::string& kind, bool lit) {
	const Col oak = hex(0x8c623e), pine = hex(0xb08a5c); Arch A{w}; if (kind == "bett") Arch::bed(k, {0, 0, 0}, 0, hex(0x5f7f86)); else if (kind == "tisch") Arch::table(k, {}, .7f, .45f, .75f, pine); else if (kind == "bank") Arch::bench(k, {}, .6f, .17f, oak); else if (kind == "regal") { Arch::shelf(k, {}, 0, .6f, 1.8f, 4, oak); Arch::books(k, {-.5f, 0, .68f}, {1, 0, 0}, 12); for (int i = 0; i < 3; ++i) Arch::pot(k, {-.35f + .35f * float(i), 0, 1.24f}, .08f, .18f, k.vary(hex(0xb0714a), .15f)); } else if (kind == "kiste") Arch::crate(k, {}, {.4f, .3f, .28f}, pine); else if (kind == "lampe") { k.box(Mat::Timber, {0, 0, .15f}, {.12f, .12f, .15f}, oak, .02f); A.lantern(k, {0, 0, .31f}, lit); } else if (kind == "teppich") Arch::rug(k, {}, 1.f, .7f, hex(0x8a3a30), hex(0xd8c49a)); else if (kind == "blumen") { Arch::pot(k, {}, .16f, .28f, hex(0xb0714a)); k.collide = false; blumen(k, {0, 0, .25f}, .10f, .10f, .28f, 14, 6); } else if (kind == "drachenbild") { k.collide = false; const V3 p[4] = {{0, 0, 1.75f}, {.28f, 0, 1.45f}, {0, 0, .95f}, {-.28f, 0, 1.45f}}; for (int i = 0; i < 4; ++i) { Col c = i % 2 ? hex(0xe8d9b8) : hex(0xc8402c); c.a = 0; k.triFace(Mat::Cloth, {0, .02f, 1.4f}, p[i], p[(i + 1) % 4], c); k.triFace(Mat::Cloth, {0, .02f, 1.4f}, p[(i + 1) % 4], p[i], c); } }
}
static HouseSpec painted(int variant, int color, Biome b) { HouseSpec s = annexSpec(variant); if (b != Biome::Larch) dress(s, b); static const uint32_t wc[] = {0xb98a58, 0x8f9f84, 0xb86a50, 0x7f94a0, 0xd8c9a4}; if (color > 0) { s.wall = hex(wc[size_t(color) % 5]); if (s.floors[0].outer == Mat::Plaster) s.face = mix(s.wall, hex(0xf2e8d4), .45f); } return s; }
Geo ghostGeo(int variant, int color, const std::string& kind, Biome b) { // Vorschau in Ursprungslage
	Geo g; g.id = "geist"; auto w = std::make_unique<World>(); if (variant >= 0) { buildHouse(*w, g, {}, 0, painted(variant, color, b), uint32_t(910 + variant)); if (variant >= kAnnexFirstHome) { Kit k(g, {}, 911); w->nav.add("geist.innen", {}); homeInside(*w, k, variant - kAnnexFirstHome, b, "geist"); } for (size_t i = 0; i < w->dyn.size(); ++i) { const Dyn& d = w->dyn[i]; Xf r = d.rest; for (const Door& q : w->doors) if (q.dyn == int(i)) r.q = r.q * qYaw(q.openAngle); /* offene Tueren zeigen Eingang und Ausblick */ for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!d.geo.m[m].empty()) g.m[m].append(d.geo.m[m], r); } } else { Kit k(g, {}, 5); furnGeo(k, *w, kind, true); } g.col.clear(); return g;
}

void Game::addAnnexGeo(const Annex& a, Geo& g) {
	const Biome biome = biomeAt(a.p); HouseSpec s = painted(a.variant, a.color, biome); s.id = "anbau" + std::to_string(a.id); Geo full; full.id = g.id; Kit k(full, {a.p, qYaw(a.yaw)}, uint32_t(900 + a.id)); const std::string base = s.id;
	const V3 h = half(a.variant); const float dx = s.floors[0].op[0].pos; const V3 dw = k.xf.at({dx, -h.y - .9f, 0}); const float drop = a.p.z - soilAt(world, a.p, dw.x, dw.y);
	// Pfaehle oder Mauersockel bis zum Boden
	for (float x : {-1.f, 0.f, 1.f}) for (float y : {-1.f, 1.f}) { const V3 q = k.xf.at({x * (h.x - .15f), y * (h.y - .15f), 0}); const float d = a.p.z - soilAt(world, a.p, q.x, q.y); if (d > 1.2f) k.box(Mat::Timber, {x * (h.x - .15f), y * (h.y - .15f), -d * .5f - .3f}, {.13f, .13f, d * .5f + .3f}, hex(0x6a4a34), .02f); }
	if (a.t < kPhaseBase) k.box(Mat::Stone, {0, 0, -.75f}, {h.x + .12f, h.y + .12f, .74f}, hex(0x8d8a86), .05f); else buildHouse(world, full, a.p, a.yaw, s, uint32_t(910 + a.id));
	if (drop > .35f) { const float run = std::max(.9f, drop * 1.35f); const V3 top{dx, -h.y - .45f, 0}, lo{dx, -h.y - .45f - run, -drop}; V3 e = k.xf.at(lo); const float dz = soilAt(world, a.p, e.x, e.y) - e.z; k.boxMinMax(Mat::Floor, {dx - .7f, -h.y - .5f, -.12f}, {dx + .7f, -h.y - .1f, 0}, hex(0x9a7a58)); Arch::stair(k, {lo.x, lo.y, lo.z + dz}, top, 1.3f, hex(0x9a7a58)); }
	else k.box(Mat::Stone, {dx, -h.y - .4f, -.13f}, {.75f, .35f, .1f}, hex(0x9b958c), .03f);
	if (a.t >= kPhaseFrame) { world.nav.add(base + ".vor", k.xf.at({dx, -h.y - 1.f - std::max(0.f, drop) * 1.35f, 0})); world.nav.add(base + ".innen", k.xf.at({dx, -h.y + 1.1f, 0})); if (a.variant >= kAnnexFirstHome && a.t >= kPhaseDone) { homeInside(world, k, a.variant - kAnnexFirstHome, biome, base); homeDetail(world, k, s, a.variant - kAnnexFirstHome, biome, true); houseDetail(k, s, biome, a.variant == kAnnexFirstHome + 1 ? 3 : a.variant - kAnnexFirstHome, [&](float x, float y) { const V3 q = k.xf.at({x, y, 0}); return soilAt(world, a.p, q.x, q.y) - a.p.z; }, true); } }
	const bool frame = a.t < kPhaseFrame; for (size_t m = 0; m < size_t(Mat::Count); ++m) { if (frame && a.t >= kPhaseBase && !(Mat(m) == Mat::Timber || Mat(m) == Mat::Stone || Mat(m) == Mat::Floor)) continue; g.m[m].append(full.m[m]); }
	if (a.t >= kPhaseFrame) g.col.insert(g.col.end(), full.col.begin(), full.col.end()); else k.colBox({0, 0, -.75f}, {h.x + .12f, h.y + .12f, .74f}, Mat::Stone);
	if (a.t < kPhaseFrame) g.col.insert(g.col.end(), full.col.end() - std::min<ptrdiff_t>(12, ptrdiff_t(full.col.size())), full.col.end());
	if (a.t >= kPhaseFrame) { const int o = world.nav.find(base + ".vor"), i = world.nav.find(base + ".innen"); V3& q = world.nav.n[size_t(o)].p; q.z = soilAt(world, a.p, q.x, q.y); world.nav.link(o, i); int last = o; for (size_t w = 1; w < a.way.size(); ++w) { const int q2 = world.nav.add(base + ".weg" + std::to_string(w), a.way[w]); world.nav.link(last, q2); last = q2; } if (a.via >= 0 && a.via < int(baseNav)) world.nav.link(last, a.via); }
}

void Game::rebuild() {
	std::map<std::string, std::pair<float, uint8_t>> st; for (size_t i = baseDoors; i < world.doors.size(); ++i) st[world.doors[i].id] = {doorOpen[i], doorWant[i]};
	world.col.removeFrom(baseTris); world.doors.resize(baseDoors); world.dyn.resize(baseDyn); world.lights.resize(baseLights); for (size_t i = baseNav; i < world.nav.n.size(); ++i) world.nav.byId.erase(world.nav.n[i].id); world.nav.n.resize(baseNav); for (size_t i = 0; i < baseNav; ++i) world.nav.n[i].to = baseLinks[i];
	Geo& geo = structGeo; geo = Geo{}; geo.id = "spielerbauten"; for (Annex& a : annexes) { if (a.via >= 0 && (size_t(a.via) >= baseNav || a.way.empty() || distXY(a.way.back(), world.nav.n[size_t(a.via)].p) > 2)) { FootSearch q; seekWay(q, a.variant, a.p, a.yaw); q.step(world, 1 << 30); a.via = q.via; a.way = q.path; } /* Stand aus einer aelteren Welt: Weg neu suchen */ addAnnexGeo(a, geo); }
	for (const Furn& q : furn) { Kit k(geo, {q.p, qYaw(q.yaw)}, uint32_t(q.id * 13 + 5)); furnGeo(k, world, q.kind, f.has("licht.f" + std::to_string(q.id))); }
	// Ausbaustufen, die man sieht
	Kit k(geo, {}, 77); Arch A{world}; craftWorks(world, f, k); aditWorks(world, f, k); weaveWorks(world, f, k); watchWorks(world, f, k); chuteWorks(world, f, k); skyWorks(world, f, k); deepWorks(world, f, k); throneWorks(world, f, k); crownWorks(world, f, k); storyWorks(world, f, k); taleWorks(world, f, k); groveWorks(world, f, k); tossWorks(world, f, k); world.seats.clear(); errandWorks(world, f, k); sagaWorks(world, f, k); bathWorks(world, f, k); loftStove(world, f, k); for (const NavGate& q : navGates()) if (f.has(q.fact)) world.nav.link(q.a, q.b); if (f.has("a.laternen")) for (V3 p : {V3{-4.f, 22.6f, 0}, V3{-10.f, 22.f, 0}, V3{10.f, 17.f, 0}, V3{16.5f, 20.4f, 0}, V3{-3.f, 47.f, 0}}) { p.z = world.terrain.height(p.x, p.y); k.box(Mat::Timber, p + V3{0, 0, 1.1f}, {.06f, .06f, 1.2f}, hex(0x6a4a34), .015f); k.beam(Mat::Timber, p + V3{0, 0, 2.2f}, p + V3{.45f, 0, 2.2f}, .06f, .06f, hex(0x6a4a34)); A.lantern(k, p + V3{.4f, 0, 1.86f}); }
	if (f.has("a.bank")) { Kit q = k.sub(kSquare + V3{0, -.2f, 0}); Arch::table(q, {}, 1.1f, .5f, .74f, hex(0xa87a4e)); Arch::bench(q, {0, -.9f, 0}, 1.f, .17f, hex(0x8c623e)); Arch::bench(q, {0, .9f, 0}, 1.f, .17f, hex(0x8c623e)); }
	if (f.has("a.regal1")) for (float y : {-.6f}) Arch::shelf(k, kStore + V3{.9f, y, 0}, kPi * .5f, .9f, 2.2f, 4, hex(0x8c623e)); if (f.has("a.regal2")) Arch::shelf(k, kStore + V3{2.9f, .1f, 3.f}, kPi * .5f, .9f, 1.8f, 3, hex(0x8c623e));
	if (f.has("a.muster")) { const Col r = hex(0xc8402c), c = hex(0xe8d9b8); Arch::pennant(k, kSquare + V3{-6.f, 3.f, f.has("laube") ? 4.f : 3.2f}, kSquare + V3{6.f, -4.f, f.has("laube") ? 4.4f : 3.6f}, .6f, 12, r, c); }
	{ // Frachtgondel: Portal mit Treppe im Dorf, Ausleger mit Steg an der Turmgalerie, ein oder zwei Seile
		const Col post = hex(0x6a4a34), deck = hex(0x9a7a58), oak = hex(0x94673f), iron = hex(0x4a4542); const float zg = kTopT, gx = -4.4f, y0 = -.12f, y1 = 1.52f; // Luecke im Galeriegelaender
		if (!f.has("a.gondel")) Arch::rail(k, kTower + V3{gx, y0, zg}, kTower + V3{gx, y1, zg}, oak, 1.f);
		else {
			const V3 a = gondelLine(0), b = gondelLine(1); auto dry = [&](auto fn) { const bool c0 = k.collide; k.collide = false; fn(); k.collide = c0; };
			{ const V3 pl{a.x, a.y, a.z - kGondelHang - .02f}; for (float x : {-1.5f, 1.5f}) { const float z = world.terrain.height(a.x + x, a.y + 2.42f); k.beam(Mat::Timber, {a.x + x, a.y + 2.42f, z - .4f}, {a.x + x, a.y + 2.42f, a.z + .7f}, .2f, .2f, post, .03f); dry([&] { k.box(Mat::Stone, {a.x + x, a.y + 2.42f, z + .05f}, {.22f, .22f, .2f}, hex(0x8d8a86), .04f); k.beam(Mat::Timber, {a.x + x, a.y + 2.75f, a.z + .6f}, {a.x + x * .3f, a.y - .5f, a.z + .42f}, .18f, .2f, post, .03f); k.beam(Mat::Timber, {a.x + x, a.y + 2.42f, a.z - .95f}, {a.x + x * .7f, a.y + 1.2f, a.z + .42f}, .12f, .12f, post, .02f); k.beam(Mat::Timber, {a.x + x, a.y + 2.42f, pl.z - 1.3f}, {a.x + x * .9f, a.y + 1.15f, pl.z - .12f}, .12f, .12f, post, .02f); }); }
				dry([&] { k.beam(Mat::Timber, {a.x - 1.75f, a.y + 2.42f, a.z + .5f}, {a.x + 1.75f, a.y + 2.42f, a.z + .5f}, .16f, .18f, post, .03f); k.beam(Mat::Timber, {a.x - .75f, a.y - .1f, a.z + .4f}, {a.x + .75f, a.y - .1f, a.z + .4f}, .16f, .16f, post, .03f); k.tube(Mat::Iron, a + V3{0, -.08f, .1f}, a + V3{0, .08f, .1f}, .3f, .3f, 18, iron); for (float y : {-.12f, .12f}) k.box(Mat::Iron, a + V3{0, y, .22f}, {.05f, .02f, .2f}, iron, .006f); });
				k.boxMinMax(Mat::Floor, {pl.x - 1.6f, pl.y + 1.f, pl.z - .1f}, {pl.x + 1.6f, pl.y + 2.3f, pl.z}, deck); const float lo = world.terrain.height(pl.x - 4.6f, pl.y + 1.6f); if (pl.z - lo > .4f) { V3 l2{pl.x - 1.6f - (pl.z - lo) * 1.25f, pl.y + 1.65f, 0}; l2.z = world.terrain.height(l2.x, l2.y); Arch::stair(k, l2, {pl.x - 1.55f, pl.y + 1.65f, pl.z}, 1.2f, deck); Arch::rail(k, {pl.x - 1.6f, pl.y + 2.28f, pl.z}, {pl.x + 1.6f, pl.y + 2.28f, pl.z}, oak); Arch::rail(k, {pl.x + 1.57f, pl.y + 1.05f, pl.z}, {pl.x + 1.57f, pl.y + 2.28f, pl.z}, oak); } }
			{ const V3 g = kTower; const float yc = (y0 + y1) * .5f; k.boxMinMax(Mat::Floor, g + V3{-5.6f, y0 - .2f, zg - .1f}, g + V3{-4.45f, y1 + .2f, zg}, deck); for (float y : {y0 - .12f, y1 + .12f}) Arch::rail(k, g + V3{-4.45f, y, zg}, g + V3{-5.55f, y, zg}, oak, 1.f);
				dry([&] { for (float y : {y0 + .1f, y1 - .1f}) k.beam(Mat::Timber, g + V3{-3.1f, y, zg - 1.7f}, g + V3{-5.45f, y, zg - .14f}, .14f, .14f, post, .02f); const float zb = zg + kGondelHang + .4f; k.beam(Mat::Timber, g + V3{-2.6f, yc, zb}, g + V3{-7.f, yc, zb}, .2f, .22f, post, .03f); k.tube(Mat::Iron, b + V3{0, -.08f, .1f}, b + V3{0, .08f, .1f}, .3f, .3f, 18, iron); for (float y : {-.12f, .12f}) k.box(Mat::Iron, b + V3{0, y, .2f}, {.05f, .02f, .16f}, iron, .006f); for (float y : {-.35f, .35f}) k.tube(Mat::Iron, g + V3{-2.3f, yc + y * 2, zb + 2.4f}, g + V3{-6.75f, yc + y * .2f, zb + .1f}, .022f, .022f, 8, iron); }); }
			dry([&] { const bool two = f.has("a.gondel2"); for (int s = 0; s < (two ? 2 : 1); ++s) { std::vector<V3> pts; for (int i = 0; i <= 72; ++i) pts.push_back(gondelLine(float(i) / 72, two ? (s ? -1.f : 1.f) : 0.f)); k.path(Mat::Rope, pts, .035f, 6, hex(0xc9b48a)); } });
		} }
	if (f.has("a.windrad")) { const V3 b = kStore + V3{3.2f, 0, 7.4f}; k.box(Mat::Timber, b + V3{0, 0, .9f}, {.12f, .12f, 1.3f}, hex(0x6a4a34), .02f); }
	samenWorks(world, f, annexes, k);
	lotWorks(world, mod.grund, k);
	hamletLights(world.lights); // zuletzt, damit alle anderen Lampen ihre Nummer behalten
	orkWorks(world, f, k); // Glutstrom von Glutzahn: kalt oder heiss
	keyStruct = structKey(f) ^ modKey(); restock(); world.col.addTris(buildGeo.col); doorOpen.resize(world.doors.size(), 0); doorWant.resize(world.doors.size(), 0); for (size_t i = baseDoors; i < world.doors.size(); ++i) { const auto it = st.find(world.doors[i].id); doorOpen[i] = it == st.end() ? 0.f : it->second.first; doorWant[i] = it == st.end() ? uint8_t(0) : it->second.second; }
	boxesDirty = true; syncBoxes(); for (Npc& n : npcs) { if (n.act == Act::Walk) n.spot = -1; if (n.homeNode >= int(baseNav)) n.homeNode = -1; } if (!trial) settle();
	moths.erase(std::remove_if(moths.begin(), moths.end(), [&](const Moths& q) { if (q.lamp.empty()) return false; for (const auto& l : world.lights) if (dist(l.p, q.home) < .5f) return false; return true; }), moths.end()); // Laterne abgebaut: Falter ziehen weiter
}

// Lagerbestand liegt wirklich dort: Tuch, Flachs und Garn im Lager, Lehmware in der Toepferei, Vorrat im Keller
void Game::restock() {
	buildGeo = structGeo; Kit k(buildGeo, {}, 78); k.collide = false; keyStock = stockKey(f); ++buildRev;
		int n = int(f.get("segeltuch")), i = 0; for (; n > 0 && i < 24; --n, ++i) { Col c = hex(0xe8dcc0); c.a = 0; Arch::bolt(k, kStore + V3{1.8f + .28f * float(i % 6), 2.9f, .14f + .26f * float(i / 6)}, {0, 1, 0}, .8f, .125f, k.vary(c, .05f)); } n = int(f.get("flachs")); for (i = 0; n > 0 && i < 16; --n, ++i) k.lathe(Mat::Grass, kStore + V3{-1.2f + .45f * float(i % 8), .9f + .5f * float(i / 8), 3.f}, {{.2f, 0}, {.13f, .5f}, {.05f, .7f}, {.1f, .92f}}, 8, k.vary(hex(0xcdb877), .12f)); n = int(f.get("garn")); for (i = 0; n > 0 && i < 12; --n, ++i) k.lathe(Mat::Cloth, kStore + V3{3.95f, -2.9f + .3f * float(i % 5), .13f + .72f * float(i / 5)}, {{.02f, 0}, {.12f, .02f}, {.14f, .14f}, {.12f, .26f}, {.02f, .28f}}, 10, {.79f, .68f, .45f, 0}); if (f.has("segel.erstes")) { Col c = hex(0xf0e6cc); c.a = 0; k.box(Mat::Cloth, kMill + V3{-1.8f, -3.3f, kMillF2 + .12f}, {.5f, .3f, .12f}, c, .05f); }
	if (f.has("paket.zahl")) { Kit q(buildGeo, {kLetters, {}}, 79); q.collide = false; lettersGeo(q, int(f.get("paket.zahl"))); }
	craftStock(world, f, k); weaveStock(world, f, k); tossStock(f, k);
}
uint64_t Game::modKey() const { uint64_t h = 0; mod.each([&](const auto& m) { h = h * 1099511628211ull + m.built(f); }); return h; }
void Game::refresh() { if (keyStruct != (structKey(f) ^ modKey())) rebuild(); else if (keyStock != stockKey(f)) restock(); }

int Game::annexAt(V3 p) const { for (const Annex& a : annexes) { const V3 l = Xf{a.p, qYaw(a.yaw)}.toLocal(p), h = half(a.variant); if (std::fabs(l.x) < h.x && std::fabs(l.y) < h.y && l.z > -.4f && l.z < 5) return a.id; } return -1; }

// Probegang mit einer echten Figur: vom bestehenden Weg ueber den gefundenen Fussweg durch die Tuer in den Raum
bool Game::probeAnnex(Annex& a, V3& at) {
	const std::string id = "anbau" + std::to_string(a.id); const int in = world.nav.find(id + ".innen"), o = world.nav.find(id + ".vor"); if (in < 0 || o < 0 || a.via < 0) return false; const V3 po = world.nav.n[size_t(o)].p, pi = world.nav.n[size_t(in)].p; std::vector<V3> r(a.way.rbegin(), a.way.rend()); if (!r.empty()) r.pop_back(); r.push_back(po); r.push_back(pi);
	const std::vector<DynBox> keep = world.col.boxes; for (size_t i = baseDoors; i < world.doors.size(); ++i) world.col.boxes[i].on = false; Mover m; m.teleport(world.nav.n[size_t(a.via)].p + V3{0, 0, .1f}, 0); Walker k; k.start(r); MoveEnv e; e.world = &world; float t = 0; while (!k.done() && !k.failed && t < 60) { m.tick(1 / 30.f, k.drive(m, 1 / 30.f, true), e); t += 1 / 30.f; }
	world.col.boxes = keep; at = m.p; return k.done() && std::fabs(m.p.z - a.p.z) < .6f;
}

bool Game::placeAnnex(int pl, int v, V3 p, float yaw, BuildProblem* why, int color) {
	v = std::clamp(v, 0, kAnnexKinds - 1); p = snapAnnex(v, p, yaw); std::vector<BuildProblem> pr; checkAnnex(v, p, yaw, pr, pl); auto fail = [&](BuildProblem q) { if (why) *why = std::move(q); return false; }; if (!pr.empty()) return fail(pr[0]); std::string w; if (!payCost(f, annexCost(v), true, &w)) return fail({w, p});
	FootSearch q; seekWay(q, v, p, yaw); q.step(world, 1 << 30); if (!q.ok) return fail({kNoWay, q.stuck});
	Annex a; a.via = q.via; a.way = q.path; a.id = nextId++; a.variant = v; a.p = p; a.yaw = yaw; a.t = 1e3f; a.color = std::clamp(color, 0, 4); annexes.push_back(a); trial = true; rebuild();
	V3 at; const bool reach = probeAnnex(annexes.back(), at); trial = false; if (!reach) { annexes.pop_back(); rebuild(); return fail({"Auf dem Weg hierher bleibt man hängen. Rücke den Anbau etwas.", at}); }
	payCost(f, annexCost(v), false, nullptr); annexes.back().t = 0; rebuild(); undoStack.push_back({true, a.id, annexCost(v)}); emit(EvKind::Sound, -1, p, "bau"); return true;
}
static void refund(Facts& f, const std::string& cost) { size_t i = 0; while (i < cost.size()) { const size_t c = cost.find(':', i), e = std::min(cost.find(',', i), cost.size()); f.add(cost.substr(i, c - i), float(std::atoi(cost.substr(c + 1, e - c - 1).c_str()))); i = e + 1; } }
bool Game::removeAnnex(int pl, int id) {
	(void)pl; for (size_t i = 0; i < annexes.size(); ++i) if (annexes[i].id == id) { for (const Player& p : players) if (p.used && annexAt(p.m.p) == id) { emit(EvKind::Toast, pl, p.m.p, "Es ist noch jemand im Raum."); return false; } for (size_t k = 0; k < furn.size();) if (annexAt(furn[k].p) == id) { f.add("lager." + furn[k].kind, 1); furn.erase(furn.begin() + ptrdiff_t(k)); } else ++k; refund(f, annexCost(annexes[i].variant)); annexes.erase(annexes.begin() + ptrdiff_t(i)); undoStack.erase(std::remove_if(undoStack.begin(), undoStack.end(), [&](const Undo& u) { return u.annex && u.id == id; }), undoStack.end()); rebuild(); return true; } return false;
}
bool Game::checkFurn(const std::string& kind, V3& p, float yaw, std::string* why) const { // dieselbe Pruefung fuer Vorschau und Aufstellen
	const FurnDef* d = furnDef(kind); if (!d) return false; if (realmAt(p) != Realm::Valley && !mod.grund.ownAt(p)) { if (why) *why = mod.grund.nowhere(); return false; } const RayHit h = world.col.ray(p + V3{0, 0, .6f}, {0, 0, -1}, 1.4f); if (!h.hit || h.n.z < .9f) { if (why) *why = "Möbel brauchen einen ebenen Boden."; return false; } p.z = h.p.z;
	if (kind != "teppich") for (const Furn& o : furn) if (o.kind != "teppich" && std::fabs(o.p.z - p.z) < 1.2f) { const FurnDef* e = furnDef(o.kind); const Xf A{p, qYaw(yaw)}, B{o.p, qYaw(o.yaw)}; bool hit = false; for (int i = 0; i < 9; ++i) { const float a = float(i % 3 - 1), b = float(i / 3 - 1); const V3 q = B.toLocal(A.at({a * d->half.x, b * d->half.y, 0})), z = A.toLocal(B.at({a * e->half.x, b * e->half.y, 0})); hit |= (std::fabs(q.x) < e->half.x && std::fabs(q.y) < e->half.y) || (std::fabs(z.x) < d->half.x && std::fabs(z.y) < d->half.y); } if (hit) { if (why) *why = std::string("Hier steht schon: ") + e->name + "."; return false; } }
	std::vector<Contact> cs; const Xf x{p, qYaw(yaw)}; const float r = std::min({d->half.x, d->half.y, .2f}); if (kind != "teppich") for (float a : {-1.f, 0.f, 1.f}) for (float b : {-1.f, 1.f}) { cs.clear(); const V3 q = x.at({a * (d->half.x - r), b * (d->half.y - r), .08f + r}); world.col.capsule(q, q + V3{0, 0, std::max(.05f, d->half.z * 2 - 2 * r - .1f)}, r, cs); for (const Contact& c : cs) if (c.depth > .03f) { if (why) *why = "Hier ist nicht genug Platz."; return false; } } for (const Npc& n : npcs) if (dist(n.m.p, p) < .8f) { if (why) *why = n.name + " steht im Weg."; return false; }
	if (f.get("lager." + kind) >= 1) return true; Facts c = f; return payCost(c, d->cost, true, why);
}
bool Game::placeFurn(int pl, const std::string& kind, V3 p, float yaw, std::string* why) {
	const FurnDef* d = furnDef(kind); if (!d || !checkFurn(kind, p, yaw, why)) return false;
	const std::string st = "lager." + kind; std::string cost; if (f.get(st) >= 1) f.add(st, -1); else { if (!payCost(f, d->cost, false, why)) return false; cost = d->cost; } Furn q; q.id = nextId++; q.kind = kind; q.p = p; q.yaw = yaw; if (kind == "lampe") f.set("licht.f" + std::to_string(q.id), 1); furn.push_back(q); undoStack.push_back({false, q.id, cost}); rebuild(); emit(EvKind::Sound, -1, p, "moebel"); (void)pl; return true;
}
bool Game::removeFurn(int pl, int id) { (void)pl; for (size_t i = 0; i < furn.size(); ++i) if (furn[i].id == id) { f.add("lager." + furn[i].kind, 1); furn.erase(furn.begin() + ptrdiff_t(i)); undoStack.erase(std::remove_if(undoStack.begin(), undoStack.end(), [&](const Undo& u) { return !u.annex && u.id == id; }), undoStack.end()); rebuild(); return true; } return false; }
bool Game::undo(int pl) {
	if (undoStack.empty()) { emit(EvKind::Toast, pl, {}, "Nichts rückgängig zu machen."); return false; } const Undo u = undoStack.back(); if (u.annex) return removeAnnex(pl, u.id); undoStack.pop_back(); for (size_t i = 0; i < furn.size(); ++i) if (furn[i].id == u.id) { if (u.cost.empty()) f.add("lager." + furn[i].kind, 1); else refund(f, u.cost); furn.erase(furn.begin() + ptrdiff_t(i)); rebuild(); return true; } return false;
}

} // namespace aether
