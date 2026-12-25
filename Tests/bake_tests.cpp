// Gebackene Welt: Behaelter, Regeldatei, Bilddateien
#include "Aether/Bake.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Show.h"
#include "test.h"
#include <cstring>
#include <memory>
using namespace aether;

static const std::vector<uint8_t>& rules() { static const std::vector<uint8_t> r = bakeRules(protoGame().world); return r; }

TEST(bake_box, "Weltdateien: Behälter gibt jede Zahl zurück und weist Beschädigtes ab") {
	Rng r(9); BakeWriter w; std::vector<std::vector<uint8_t>> src; const BakeCode codes[] = {BakeCode::Raw, BakeCode::Step8, BakeCode::Step16, BakeCode::Step32}; const uint32_t wide[] = {5, 3, 6, 12};
	for (int t = 0; t < 40; ++t) { const int c = t % 4; const size_t n = t < 4 ? 0 : t < 8 ? 1 : size_t(r.next() % 900); std::vector<uint8_t> d(n * wide[c]); for (uint8_t& q : d) q = uint8_t(r.next()); if (t > 30) for (size_t i = 0; i < d.size(); ++i) d[i] = uint8_t(i / wide[c]); w.add(("T" + std::to_string(t)).c_str(), d.data(), n, wide[c], codes[c], uint32_t(t), uint32_t(t * 3)); src.push_back(std::move(d)); }
	std::vector<uint16_t> ix; std::vector<uint32_t> at; for (int k = 0; k < 5; ++k) { at.push_back(uint32_t(ix.size())); uint16_t hi = 0; for (int i = 0; i < 600; ++i) { const uint16_t v = hi < 3 || r.f() < .4f ? hi++ : uint16_t(r.next() % hi); ix.push_back(v); } } w.add("IDX", ix.data(), ix.size() / 3, 6, BakeCode::Index, 0, 0, at);
	std::vector<uint32_t> jx; uint32_t top = 0; for (int i = 0; i < 90000; ++i) jx.push_back(top < 3 || r.f() < .9f ? top++ : uint32_t(r.next() % top)); w.add("JDX", jx.data(), jx.size() / 3, 12, BakeCode::Index32);
	std::vector<uint8_t> f = w.file(BakeKind::Tiles); std::vector<BakeData> o; CHECK(bakeRead(f.data(), f.size(), BakeKind::Tiles, o)); CHECK(o.size() == src.size() + 2, "%zu", o.size()); if (o.size() != src.size() + 2) return;
	for (size_t i = 0; i < src.size(); ++i) CHECK(o[i].v == src[i] && o[i].head.a == i && o[i].head.b == i * 3, "Abschnitt %zu", i);
	CHECK(o[src.size()].v.size() == ix.size() * 2 && std::memcmp(o[src.size()].v.data(), ix.data(), ix.size() * 2) == 0, "Ecken zu 16 Bit"); CHECK(o.back().v.size() == jx.size() * 4 && std::memcmp(o.back().v.data(), jx.data(), jx.size() * 4) == 0, "Ecken zu 32 Bit");
	CHECK(!bakeRead(f.data(), f.size(), BakeKind::Rules, o) && o.empty(), "falsche Art"); CHECK(!bakeRead(f.data(), f.size() - 1, BakeKind::Tiles, o), "abgeschnitten"); CHECK(!bakeRead(nullptr, 0, BakeKind::Tiles, o)); CHECK(!bakeRead(f.data(), 20, BakeKind::Tiles, o));
	for (int t = 0; t < 200; ++t) { std::vector<uint8_t> g = f; const size_t k = r.next() % g.size(); g[k] ^= uint8_t(1u << (r.next() % 8)); if (k >= 4 && k >= 8) CHECK(!bakeRead(g.data(), g.size(), BakeKind::Tiles, o), "Byte %zu", k); }
	{ std::vector<uint8_t> g = f; g.resize(g.size() + 100, 7); CHECK(bakeRead(g.data(), g.size(), BakeKind::Tiles, o), "Anhang stört nicht"); }
}

template <class T> static bool bits(const T& a, const T& b) { return std::memcmp(&a, &b, sizeof(T)) == 0; }
static bool same(V3 a, V3 b) { return bits(a.x, b.x) && bits(a.y, b.y) && bits(a.z, b.z); }

TEST(bake_rules, "Weltdateien: geladene Welt antwortet auf jede Frage wie die gebaute") {
	const World& a = protoGame().world; auto P = std::make_unique<World>(); World& b = *P; const double t0 = cpuSeconds(); const bool ok = b.open(rules().data(), rules().size()); const double t1 = cpuSeconds() - t0; CHECK(ok); if (!ok) return; printf("  spiel.bin %.2f MB, geladen in %.0f ms\n", double(rules().size()) / 1e6, t1 * 1e3); CHECK(t1 < .4 * kSlow, "%.0f ms", t1 * 1e3);
	CHECK(a.terrain.h.size() == b.terrain.h.size() && std::memcmp(a.terrain.h.data(), b.terrain.h.data(), a.terrain.h.size() * 4) == 0, "Höhen"); CHECK(a.terrain.nrm.size() == b.terrain.nrm.size() && std::memcmp(a.terrain.nrm.data(), b.terrain.nrm.data(), a.terrain.nrm.size() * sizeof(V3)) == 0, "Normalen");
	const auto &p = a.col.all(), &q = b.col.all(); bool tri = p.size() == q.size(); for (size_t i = 0; tri && i < p.size(); ++i) tri = same(p[i].a, q[i].a) && same(p[i].b, q[i].b) && same(p[i].c, q[i].c) && p[i].mat == q[i].mat && p[i].flags == q[i].flags; CHECK(tri, "%zu / %zu Dreiecke", p.size(), q.size());
	CHECK(a.col.boxes.size() == b.col.boxes.size()); for (size_t i = 0; i < std::min(a.col.boxes.size(), b.col.boxes.size()); ++i) CHECK(same(a.col.boxes[i].c, b.col.boxes[i].c) && same(a.col.boxes[i].h, b.col.boxes[i].h) && a.col.boxes[i].flags == b.col.boxes[i].flags);
	CHECK(a.nav.n.size() == b.nav.n.size() && a.nav.byId == b.nav.byId); for (size_t i = 0; i < std::min(a.nav.n.size(), b.nav.n.size()); ++i) CHECK(a.nav.n[i].id == b.nav.n[i].id && same(a.nav.n[i].p, b.nav.n[i].p) && a.nav.n[i].to == b.nav.n[i].to, "%s", a.nav.n[i].id.c_str());
	CHECK(a.doors.size() == b.doors.size()); for (size_t i = 0; i < std::min(a.doors.size(), b.doors.size()); ++i) { const Door &x = a.doors[i], &y = b.doors[i]; CHECK(x.id == y.id && x.dyn == y.dyn && same(x.center, y.center) && same(x.half, y.half) && x.yaw == y.yaw && x.label == y.label && x.openAngle == y.openAngle, "%s", x.id.c_str()); }
	CHECK(a.lights.size() == b.lights.size()); for (size_t i = 0; i < std::min(a.lights.size(), b.lights.size()); ++i) { const Light &x = a.lights[i], &y = b.lights[i]; CHECK(same(x.p, y.p) && bits(x.c, y.c) && x.radius == y.radius && x.power == y.power && x.nightOnly == y.nightOnly && x.indoor == y.indoor, "Licht %zu", i); }
	CHECK(a.places.size() == b.places.size()); for (size_t i = 0; i < std::min(a.places.size(), b.places.size()); ++i) { const Place &x = a.places[i], &y = b.places[i]; CHECK(x.id == y.id && x.name == y.name && x.building == y.building && x.kind == y.kind && same(x.p, y.p) && x.floor == y.floor && x.nav == y.nav && x.gated == y.gated, "%s", x.id.c_str()); }
	CHECK(a.dyn.size() == b.dyn.size()); for (size_t i = 0; i < std::min(a.dyn.size(), b.dyn.size()); ++i) { const Dyn &x = a.dyn[i], &y = b.dyn[i]; CHECK(x.id == y.id && same(x.rest.p, y.rest.p) && bits(x.rest.q, y.rest.q), "%s", x.id.c_str());
		for (size_t m = 0; m < size_t(Mat::Count); ++m) { V3 l0{1e9f, 1e9f, 1e9f}, h0 = -l0, l1 = l0, h1 = h0; float a0 = 0, a1 = 0; auto box = [](const Mesh& M, V3& lo, V3& hi, float& s) { for (const uint32_t k : M.i) { lo = vmin(lo, M.v[k].p); hi = vmax(hi, M.v[k].p); } for (size_t k = 0; k < M.i.size(); k += 3) s += .5f * len(cross(M.v[M.i[k + 1]].p - M.v[M.i[k]].p, M.v[M.i[k + 2]].p - M.v[M.i[k]].p)); }; box(x.geo.m[m], l0, h0, a0); box(y.geo.m[m], l1, h1, a1); CHECK(x.geo.m[m].empty() == y.geo.m[m].empty() && (x.geo.m[m].empty() || (dist(l0, l1) < .002f && dist(h0, h1) < .002f && std::fabs(a0 - a1) < a0 * .004f + 1e-4f)), "%s Stoff %zu: %.3f / %.3f m2", x.id.c_str(), m, double(a0), double(a1)); } }
	CHECK(a.canal.size() == b.canal.size()); for (size_t i = 0; i < std::min(a.canal.size(), b.canal.size()); ++i) CHECK(same(a.canal[i].p, b.canal[i].p) && a.canal[i].w == b.canal[i].w);
	Rng r(4711); std::vector<Contact> c0, c1; size_t hits = 0, wet = 0, touch = 0; const float mids[3] = {-400, 60, 424};
	for (int i = 0; i < 24000; ++i) { const int k = i % 3; const V3 o{r.range(-300, 300), r.range(-300, 300), mids[k] + r.range(k == 1 ? -60.f : -90.f, 90.f)}, d = norm(V3{r.range(-1, 1), r.range(-1, 1), r.range(-1, 1)});
		const RayHit x = a.col.ray(o, d, 120), y = b.col.ray(o, d, 120); CHECK(x.hit == y.hit && x.t == y.t && same(x.n, y.n) && x.mat == y.mat && x.flags == y.flags); hits += x.hit; const V3 u{0, 0, 1.2f}, s = x.hit ? x.p - d * .2f : o; c0.clear(); c1.clear(); a.col.capsule(s, s + u, .35f, c0); b.col.capsule(s, s + u, .35f, c1); bool eq = c0.size() == c1.size(); for (size_t j = 0; eq && j < c0.size(); ++j) eq = same(c0[j].n, c1[j].n) && same(c0[j].p, c1[j].p) && c0[j].depth == c1[j].depth && c0[j].mat == c1[j].mat; CHECK(eq); touch += !c0.empty();
		CHECK(a.ground(s) == b.ground(s) && a.terrain.height(s.x, s.y) == b.terrain.height(s.x, s.y) && same(a.terrain.normal(s.x, s.y), b.terrain.normal(s.x, s.y)) && a.terrain.valleyAxis(s.x).y == b.terrain.valleyAxis(s.x).y); const V3 w{s.x, s.y, a.terrain.height(s.x, s.y) + r.range(-1, 1)}; for (const V3& g : {s, w}) { const WaterHit h0 = a.waterAt(g), h1 = b.waterAt(g); CHECK(h0.in == h1.in && h0.z == h1.z && same(h0.flow, h1.flow) && std::string(h0.id) == h1.id); wet += h0.in; } CHECK(a.nav.nearest(s) == b.nav.nearest(s)); if (i % 40 == 0) { CHECK(a.shelter(s) == b.shelter(s)); const int n0 = int(r.next() % a.nav.n.size()), n1 = int(r.next() % a.nav.n.size()); CHECK(a.nav.route(n0, n1) == b.nav.route(n0, n1)); } }
	CHECK(hits > 6000 && touch > 3000 && wet > 60, "Probe trifft zu wenig: %zu Strahlen, %zu Berührungen, %zu im Wasser", hits, touch, wet);
}

static uint64_t fold(uint64_t h, const void* d, size_t n) { const uint8_t* p = static_cast<const uint8_t*>(d); for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 1099511628211ull; return h; }
static uint64_t playThrough(Game& g) { // eine kurze Partie quer durch die Welten, danach eine Pruefsumme ueber alles Bewegte
	g.addPlayer("probe", "Probe"); auto S = std::make_unique<Show>(); S->init(g); uint64_t h = 14695981039346656037ull; static const V3 at[] = {{12, 18, 0}, {90, 4, 0}, {-60, -4, 0}, {0, 0, 424}, {30, -20, -400}};
	for (int part = 0; part < 5; ++part) { V3 p = at[part]; p.z = part < 3 ? g.world.terrain.height(p.x, p.y) + .1f : g.world.ground(p) + .1f; if (p.z < -1e8f) p = {0, 0, 424}; g.players[0].m.teleport(p, float(part)); S->cam.reset(g.players[0].m);
		for (int i = 0; i < 150; ++i) { Player& P = g.players[0]; P.in.wish = yawDir(float(part) + float(i) * .02f); P.in.sprint = i % 50 > 25; P.in.jump = i % 60 == 10; g.tick(1.f / 60); CamInput ci; S->tick(g, 0, 1.f / 60, ci, Options{}); h = fold(h, &P.m.p, 12); h = fold(h, &S->cam.out.p, 12); for (const Npc& n : g.npcs) h = fold(h, &n.m.p, 12); for (const Xf& x : S->dynX) h = fold(h, &x, sizeof x); }
		h = fold(h, g.save().data(), g.save().size()); }
	return h;
}
TEST(bake_play, "Weltdateien: dieselbe Partie auf gebauter und geladener Welt, Bild für Bild gleich") {
	auto a = std::make_unique<Game>(protoGame()), b = std::make_unique<Game>(); CHECK(b->init(rules().data(), rules().size())); CHECK(a->save() == b->save(), "Grundzustand"); CHECK(a->npcs.size() == b->npcs.size() && a->world.col.count() == b->world.col.count() && a->world.lights.size() == b->world.lights.size() && a->world.nav.n.size() == b->world.nav.n.size());
	const uint64_t x = playThrough(*a), y = playThrough(*b); CHECK(x == y, "%016llx / %016llx", (unsigned long long)x, (unsigned long long)y);
	std::vector<uint8_t> bad = rules(); bad[bad.size() / 2] ^= 4; auto c = std::make_unique<Game>(); CHECK(!c->init(bad.data(), bad.size()) && c->world.terrain.h.empty() && c->npcs.empty(), "beschädigte Datei");
}
