// aether_studio <szene> <ordner> [t0,t1,...] [kamera] [blick] [name=wert ...]     spielt eine Szene aus Tests/szenen und schreibt <ordner>/<szene>_<n>.aef
// aether_studio --liste                                                            nennt alle Szenen
// Bilder macht daraus der Browser: Tools/studio.mjs, bequem ueber studio.sh. Siehe Docs/Studio.md
#include "studio.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace aether {
struct GameTest { // Zugang zu den Zaehlern, die sonst Game::init nach dem Weltbau setzt: alles bis hierher gehoert zur Buehne und bleibt bei Umbauten stehen
	static void studioBase(Game& g) { g.baseTris = g.world.col.count(); g.baseDoors = g.world.doors.size(); g.baseDyn = g.world.dyn.size(); g.baseNav = g.world.nav.n.size(); g.baseLights = g.world.lights.size(); g.baseLinks.clear(); for (const NavNode& n : g.world.nav.n) g.baseLinks.push_back(n.to); }
};
std::vector<StudioScene>& studioScenes() { static std::vector<StudioScene> v; return v; }

// ------------------------------------------------------------------ Befehlszeile
static bool numbers(const char* a, std::vector<float>& o) { // 1,2,3 oder von:bis:schritt
	o.clear(); while (*a) { char* e = nullptr; const float f = std::strtof(a, &e); if (e == a || !std::isfinite(f)) return false; o.push_back(f); a = e; if (*a == ':') { std::vector<float> q; if (o.size() != 1) return false; for (++a; q.size() < 2; ++a) { const float x = std::strtof(a, &e); if (e == a || !std::isfinite(x)) return false; q.push_back(x); a = e; if (*a != ':') break; } if (*a || q.empty()) return false; const float step = q.size() > 1 ? q[1] : (q[0] - f) / 8; if (step <= 0 || (q[0] - f) / step > 2000) return false; for (int k = 1; f + float(k) * step <= q[0] + step * .01f; ++k) o.push_back(f + float(k) * step); return true; } if (*a == ',') ++a; else if (*a) return false; } return !o.empty();
}
std::string StudioOrder::parse(int argc, const char* const* argv) {
	std::vector<float> v; int places = 0; auto place = [&](const std::string& q, const std::string& what) -> std::string { if (!numbers(q.c_str(), v) || v.size() != 3) return "Ort als x,y,z angeben: " + what; const bool e = places == 0; (e ? eye : to) = V3{v[0], v[1], v[2]}; (e ? hasEye : hasTo) = true; ++places; return {}; }; int n = 0;
	for (int i = 0; i < argc; ++i) {
		const std::string a = argv[i]; const size_t eq = a.find('='); const std::string name = eq == std::string::npos ? "" : a.substr(0, eq), val = eq == std::string::npos ? a : a.substr(eq + 1);
		if (!name.empty()) {
			if (name == "kamera" || name == "blick") { const int was = places; places = name == "blick"; const std::string e = place(val, a); places = was; if (!e.empty()) return e; continue; }
			if (!numbers(val.c_str(), v)) return "Keine Zahl: " + a; if (name == "zeit") times.insert(times.end(), v.begin(), v.end()); else if (name == "breite") w = int(v[0]); else if (name == "hoehe") h = int(v[0]); else if (name == "runde") round = std::clamp(int(v[0]), 1, 24); else arg[name] = v[0]; continue;
		}
		if (n == 0) scene = a; else if (n == 1) dir = a; else if (a == "-") { if (n > 2) ++places; } else if (n == 2) { if (!numbers(a.c_str(), v)) return "Zeiten als 0,0.5,1 oder 0:2:0.25 angeben: " + a; times.insert(times.end(), v.begin(), v.end()); } else if (places < 2) { if (const std::string e = place(a, a); !e.empty()) return e; } else return "Zu viel: " + a;
		++n;
	}
	if (n < 2) return "Es fehlen Szene und Ordner"; for (float x : times) if (x < 0 || x > 600) return "Zeit ausserhalb von 0 bis 600 s"; std::sort(times.begin(), times.end()); if (w < 16 || h < 16 || w > 4096 || h > 4096) return "Bildgroesse ausserhalb von 16 bis 4096"; return {};
}

// ------------------------------------------------------------------ Buehne
Studio::Studio(const StudioOrder& q) : order(q) {
	if (!order.times.empty()) want = order.times; g.authority = true; g.addPlayer("a", "A"); g.players[0].used = false; bare(mid); light(10.5f); g.mobT = 1e9f; g.peaceful = true; o.shake = 0; s.init(g);
}
void Studio::bare(V3 a) { // Welt ohne Bau: ebenes Gelaende auf Hoehe der Buehne, ein Stueck Rinne, damit das Wasserwerk rechnen kann
	mid = a; World& W = g.world; Terrain& T = W.terrain; const size_t n = size_t(Terrain::N + 1) * size_t(Terrain::N + 1); T.h.assign(n, a.z); T.nrm.assign(n, {0, 0, 1}); T.mask.assign(n, {0, 0, 0, 1}); T.streams.clear(); T.trails.clear(); W.canal.clear(); g.water.s = {0, 1}; g.water.lvl.assign(2, 0.f); tris.clear();
	if (realmAt(a) != Realm::Valley) { const float r = 150; const V3 q[4] = {a + V3{-r, -r, 0}, a + V3{r, -r, 0}, a + V3{r, r, 0}, a + V3{-r, r, 0}}; for (int k : {1, 2}) { Tri f; f.a = q[0]; f.b = q[k]; f.c = q[k + 1]; f.mat = uint8_t(Mat::Stone); tris.push_back(f); } } // ausserhalb des Tals kennt der Kern kein Gelaende, nur Flaechen
	solid(); Player& P = g.players[0]; P.m.teleport(a + V3{0, 0, .02f}, 0); s.cam.reset(P.m); fresh = true;
}
void Studio::solid() { g.world.col.build(&g.world.terrain, tris); GameTest::studioBase(g); }
size_t Studio::part(const char* id) { for (size_t k = 0; k < s.parts.size(); ++k) if (!std::strcmp(s.parts[k].id, id)) return k; Part p; p.id = id; p.at = {{}}; s.parts.push_back(std::move(p)); return s.parts.size() - 1; }

void Studio::floor(Floor f, float r) {
	Part& P = s.parts[part("studio.boden")]; P.geo = Geo{}; ++P.rev; if (f == Floor::None) return; static const Mat mats[] = {Mat::Stone, Mat::Terrain, Mat::Terrain, Mat::Terrain, Mat::Rock, Mat::Marble, Mat::Floor}; const Mat m = mats[size_t(f)]; Mesh& M = P.geo[m];
	static const Col tint[] = {hex(0x8f8a82), {0, 0, 0, 1}, {0, .9f, 0, 1}, {0, 0, 1, 1}, hex(0x77716a), hex(0xd9d2c4), hex(0x9a7a58)}; const Col c = tint[size_t(f)]; // beim Gelaende steht die Farbe fuer Fels, Pfad, Schnee, Verdeckung
	std::vector<float> e; for (float x = 4; x < r; x += std::max(4.f, x * .22f)) e.push_back(x); e.push_back(r); std::vector<float> l; for (size_t k = e.size(); k--;) l.push_back(-e[k]); l.push_back(0); l.insert(l.end(), e.begin(), e.end()); const uint32_t w = uint32_t(l.size());
	for (float y : l) for (float x : l) M.add({mid + V3{x, y, 0}, {0, 0, 1}, x, y, c}); for (uint32_t y = 0; y + 1 < w; ++y) for (uint32_t x = 0; x + 1 < w; ++x) M.quad(y * w + x, y * w + x + 1, (y + 1) * w + x + 1, (y + 1) * w + x);
}
void Studio::land(float x, float y, float r) {
	Terrain& T = g.world.terrain; T.generate(); mid = {x, y, T.height(x, y)}; tris.clear(); solid(); Player& P = g.players[0]; P.m.teleport(mid + V3{0, 0, .02f}, 0); s.cam.reset(P.m); fresh = true;
	Part& Q = s.parts[part("studio.boden")]; Q.geo = Geo{}; ++Q.rev; constexpr int size = 32; const float c = Terrain::kCell * float(size); auto cell = [&](float v) { return int(std::floor((v + Terrain::kHalf) / c)); }; const int n = Terrain::N / size;
	for (int j = std::max(0, cell(y - r)); j <= std::min(n - 1, cell(y + r)); ++j) for (int i = std::max(0, cell(x - r)); i <= std::min(n - 1, cell(x + r)); ++i) { Mesh M; T.chunk(i, j, size, M); Q.geo[Mat::Terrain].append(M); }
}
void Studio::world(float x, float y, float r) {
	std::destroy_at(&g); std::construct_at(&g); g.init(false); g.authority = true; g.addPlayer("a", "A"); g.players[0].used = false; g.mobT = 1e9f; g.peaceful = true; s.init(g); light(arg("stunde", g.hour)); built = true; fresh = true; bounds.clear(); World& W = g.world; mid = {x, y, W.terrain.height(x, y)}; if (const RayHit h = W.col.ray(mid + V3{0, 0, 60}, {0, 0, -1}, 120); h.hit && h.p.z < mid.z + 4) mid.z = h.p.z; Player& P = g.players[0]; P.m.teleport(mid + V3{0, 0, .02f}, 0); s.cam.reset(P.m); reach = std::max(reach, r + 40);
	Part& Q = s.parts[part("studio.welt")]; Q.geo = Geo{}; ++Q.rev; const V3 c = mid; auto cut = [&](const Mesh& a, Mesh& o) { if (a.i.empty()) return; V3 lo{1e9f, 1e9f, 0}, hi{-1e9f, -1e9f, 0}; for (const Vertex& q : a.v) { lo.x = std::min(lo.x, q.p.x); lo.y = std::min(lo.y, q.p.y); hi.x = std::max(hi.x, q.p.x); hi.y = std::max(hi.y, q.p.y); } if (lo.x > c.x + r || lo.y > c.y + r || hi.x < c.x - r || hi.y < c.y - r) return; // ganze Netze zuerst, dann Dreieck fuer Dreieck
		std::vector<uint32_t> to(a.v.size(), ~0u); for (size_t k = 0; k + 2 < a.i.size(); k += 3) { const V3 p = (a.v[a.i[k]].p + a.v[a.i[k + 1]].p + a.v[a.i[k + 2]].p) * (1 / 3.f); if (std::hypot(p.x - c.x, p.y - c.y) > r || std::fabs(p.z - c.z) > r * 1.5f) continue; for (size_t j = k; j < k + 3; ++j) { uint32_t& t_ = to[a.i[j]]; if (t_ == ~0u) t_ = o.add(a.v[a.i[j]]); o.i.push_back(t_); } } };
	for (const auto* l : {&W.geos, &W.chunks}) for (const Geo& q : *l) for (size_t m = 0; m < size_t(Mat::Count); ++m) cut(q.m[m], Q.geo.m[m]); for (const Sheet& q : W.sheets) cut(q.m, Q.geo[Mat::Water]); cut(W.water, Q.geo[Mat::Water]);
	for (const auto* l : {&W.inst, &W.grass}) { const float lim = l == &W.grass ? std::min(r, 26.f) : r; for (const Inst& q : *l) if (dist(q.x.p, c) < lim) for (size_t m = 0; m < size_t(Mat::Count); ++m) if (const Mesh& a = W.protos[q.proto].m[m]; !a.i.empty()) { Mesh& o = Q.geo.m[m]; const uint32_t base = uint32_t(o.v.size()); for (Vertex v : a.v) { v.p = q.x.at(v.p * q.scale); v.n = rot(q.x.q, v.n); v.c = {v.c.r * q.tint.r, v.c.g * q.tint.g, v.c.b * q.tint.b, v.c.a}; o.v.push_back(v); } for (uint32_t k : a.i) o.i.push_back(base + k); } }
}
void Studio::build(const std::function<void(Kit&)>& f) { Part& P = s.parts[part("studio.bau")]; ++P.rev; const size_t was = P.geo.col.size(); Kit k(P.geo, {mid, {}}, uint32_t(4711 + P.rev)); f(k); const std::vector<Tri> neu(P.geo.col.begin() + ptrdiff_t(was), P.geo.col.end()); if (built) { g.world.col.addTris(neu); GameTest::studioBase(g); return; } tris.insert(tris.end(), neu.begin(), neu.end()); solid(); }
void Studio::arena(void (*f)(World&)) {
	World& W = g.world; const size_t was = W.geos.size(); f(W); Part& P = s.parts[part("studio.arena")]; ++P.rev; std::vector<Tri> neu; for (size_t k = was; k < W.geos.size(); ++k) { for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!W.geos[k].m[m].empty()) P.geo.m[m].append(W.geos[k].m[m]); neu.insert(neu.end(), W.geos[k].col.begin(), W.geos[k].col.end()); }
	tris = std::move(neu); solid(); Player& Q = g.players[0]; Q.m.teleport(mid + V3{0, 0, .05f}, 0); // die Arena bringt ihren eigenen Boden mit
}
void Studio::light(float hour, float rain, float cloud) { g.hour = arg("stunde", hour); rainK = arg("regen", rain); g.hoursPerSec = 0; g.cloud = arg("wolken", std::max(cloud, rainK)); g.rain = rainK; g.wet = rainK; g.weather = rainK > .5f ? Weather::Rain : Weather::Clear; g.weatherT = 1e9f; }

// ------------------------------------------------------------------ Mitspieler
Player& Studio::hero(V3 p, float yaw) { Player& P = g.players[0]; P.used = P.ready = true; V3 q = at(p); q.z = std::max(q.z, g.world.ground(q + V3{0, 0, 1}) + .02f); P.m.teleport(q, yaw); for (int k = 0; k < 6; ++k) P.m.tick(dt, {}, g.env()); P.m.events.clear(); s.cam.reset(P.m); s.cam.yaw = yaw; return P; }
void Studio::sword(int level) { g.f.set("p.a.klinge", 1); if (level) g.f.set("a.schliff", 1); if (level > 1) g.f.set("a.morgenklinge", 1); g.players[0].fight.idle = 0; }
Mob& Studio::mob(MobKind k, V3 p, float yaw) { Mob& b = *g.spawnMob(k, at(p) + V3{0, 0, .02f}); b.yaw = yaw; b.st = MobSt::Chase; b.t = 1; b.cool = 60; return b; }
Beast& Studio::beast(Kin k, V3 p, float yaw, Mood m, float since) { if (g.fauna.capacity() < 32) g.fauna.reserve(32); Beast b; b.id = uint8_t(g.fauna.size() + 1); b.herd = b.id; b.kin = k; b.p = b.goal = b.np = b.home = at(p) + V3{0, 0, .02f}; b.yaw = b.want = b.nyaw = yaw; b.mood = m; b.t = since; b.len = b.think = 1e9f; g.fauna.push_back(b); return g.fauna.back(); }
void Studio::drawn(const std::function<void(Geo&)>& f) { static const char* const id[] = {"studio.koerper0", "studio.koerper1", "studio.koerper2", "studio.koerper3", "studio.koerper4", "studio.koerper5", "studio.koerper6", "studio.koerper7"}; if (shapes.size() < std::size(id)) shapes.push_back({part(id[shapes.size()]), f}); }

// ------------------------------------------------------------------ Ablauf
namespace { struct Call final : StageActor { Studio& u; const Studio::Fn* f = nullptr; explicit Call(Studio& q) : u(q) {} void tick(StageCtx& c) override { if (f && *f) (*f)(c, u.t); } }; }
void Studio::aim(float turn) {
	if (!game) { V3 e = order.hasEye ? order.eye : eyeAt, l = order.hasTo ? order.to : lookAt; if (const float k = arg("naeher", 1); k != 1) e = l + (e - l) * (1 / std::max(.02f, k)); if (turn != 0) e = l + rot(qYaw(turn), e - l); s.cam.out.p = at(e); s.cam.out.q = lookQuat(norm(l - e, {1, 0, 0})); s.cam.out.fov = arg("fov", fovA); }
	s.cam.hideLocal = false; s.sightR = 0;
}
void Studio::one(bool live) {
	Player& P = g.players[0]; P.aim = s.cam.aimDir(); P.eye = s.cam.out.p; MoveInput q = in; q.look = P.aim; P.in = q; P.m.events.clear(); g.events.clear();
	if (P.used) { if (cast || P.cast.st != Cast::Idle || P.cast.swinging) g.castInput(0, false, cast, dt); g.fightInput(0, press, held, wave, dt); } press = wave = false;
	g.tick(dt); g.rain = rainK; g.wet = std::max(g.wet, rainK); in.dash = in.jump = in.glide = in.drop = false; aim(); s.tick(g, 0, dt, ci, o); ci.yaw = ci.pitch = ci.zoom = 0; aim(); if (live) keep();
}
void Studio::keep() { // Was nur einmal gemeldet wird (Teilchen, Formen, Nachbilder, Druck, Stoss), braucht ein Standbild als Vorgeschichte
	const Stage& S = s.stg; const Kick& k = S.kick; if (S.sparks.empty() && S.born.empty() && S.ghosts.empty() && S.pushes.empty() && k.trauma + k.fov + k.stop + k.slow + k.flash <= 0) return;
	Past p; p.step = step; p.head = frame.head; p.head.clock[0] = S.now(); p.head.dt[0] = dt; p.head.time[0] = float(std::fmod(g.time, 3600.0)); const CamState& c = s.cam.out; const float e[7] = {c.p.x, c.p.y, c.p.z, c.q.x, c.q.y, c.q.z, c.q.w}; std::memcpy(p.head.eye, e, 12); std::memcpy(p.head.turn, e + 3, 16);
	p.head.trauma[0] = k.trauma; p.head.punch[0] = k.fov; p.head.stop[0] = k.stop; p.head.slow[0] = k.slow; p.head.flash[0] = k.flash; const float fc[4] = {k.flashC.r, k.flashC.g, k.flashC.b, k.flashC.a}, d[3] = {k.dir.x, k.dir.y, k.dir.z}; std::memcpy(p.head.flashC, fc, 16); std::memcpy(p.head.kick, d, 12);
	p.sparks = S.sparks; p.born = S.born; p.push = S.pushes; if (!S.ghosts.empty()) { p.ghosts = S.ghosts; p.bodies = S.bodies; p.bones = S.bones; } past.push_back(std::move(p));
}
void Studio::play(Fn f) {
	std::vector<float> T = want; std::sort(T.begin(), T.end()); if (T.empty()) T = {0}; fn = std::move(f); auto call = std::make_unique<Call>(*this); Call* C = call.get(); s.actors.push_back(std::move(call)); const V3 was = lookAt;
	step = -1; t = 0; for (int k = 0; k < warm; ++k) one(false); past.clear(); aim(); frame.build(g, s, 0, o, dt, float(order.w), float(order.h)); C->f = &fn; lookAt = was; // die Vorlaufzeit gehoert nicht zur Szene
	size_t n = 0; for (step = 0; n < T.size() && fault.empty(); ++step) { t = float(step) * dt; one(true); for (; n < T.size() && T[n] < t + dt * .5f; ++n) for (int v = 0; v < order.round; ++v) shoot(int(n), v); }
	C->f = nullptr;
}

void Studio::near() { // Einzelteile aus anderen Gegenden (Gondel, Haengebruecke ...) gehoeren nicht ins Bild
	bounds.resize(frame.geos.size()); near_.clear(); const Frame::Ref& r = frame.list[size_t(FrameList::Geo)]; const auto* d = static_cast<const GeoDraw*>(r.p);
	for (uint32_t k = 0; k < r.n; ++k) { const Frame::GeoSlot& q = frame.geos[d[k].slot]; Bound& b = bounds[d[k].slot]; if (!q.g) continue; if (b.rev != q.rev || b.g != q.g) { b.rev = q.rev; b.g = q.g; V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; for (const Mesh& m : q.g->m) for (const Vertex& v : m.v) { lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)}; hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)}; } b.mid = (lo + hi) * .5f; b.r = hi.x < lo.x ? -1 : len(hi - lo) * .5f; }
		if (b.r < 0) continue; const V3 c = d[k].p + rot(d[k].q, b.mid * d[k].scale); const float rad = b.r * d[k].scale; if (q.id.find("studio.") == std::string::npos && (dist(c, mid) > reach + rad || (!built && c.z + rad < mid.z - 2))) continue; near_.push_back(d[k]); }
	frame.list[size_t(FrameList::Geo)] = {near_.data(), uint32_t(near_.size()), uint32_t(sizeof(GeoDraw))};
}

// ------------------------------------------------------------------ Dateien
static bool fine(std::initializer_list<float> v) { for (float x : v) if (!std::isfinite(x)) return false; return true; }
static bool fine(V3 p) { return fine({p.x, p.y, p.z}); }
static std::string broken(const Frame& f) { // Zahlen, die keine sind, machen im Browser stille schwarze Flecken. Hier fallen sie auf
	auto look = [&](FrameList l, const char* name, auto ok, auto type) -> std::string { using X = decltype(type); const Frame::Ref& r = f.list[size_t(l)]; const X* p = static_cast<const X*>(r.p); for (uint32_t k = 0; k < r.n; ++k) if (!ok(p[k])) return std::string("Keine Zahl (NaN oder unendlich) in ") + name + ", Eintrag " + std::to_string(k); return {}; }; std::string e;
	auto note = [&](std::string q) { if (e.empty()) e = std::move(q); };
	note(look(FrameList::Spark, "Teilchen", [](const Spark& q) { return fine(q.p) && fine(q.v) && fine({q.t0, q.life, q.glow, q.size, q.grow, q.drag, q.grav, q.spin, q.stretch, q.wind, q.curl, q.orbit, q.floor}); }, Spark{}));
	for (FrameList l : {FrameList::Born, FrameList::Live}) note(look(l, "Formen", [](const Shape& q) { return fine(q.p) && fine(q.d) && fine(q.u) && fine({q.t0, q.life, q.spin, q.s0, q.s1, q.w, q.soft, q.glow, q.ease, q.arg[0], q.arg[1], q.arg[2], q.arg[3]}); }, Shape{}));
	note(look(FrameList::Bone, "Knochen", [](const BoneM& q) { for (float x : q.m) if (!std::isfinite(x)) return false; return true; }, BoneM{})); note(look(FrameList::FluxV, "verformten Netzen", [](const FluxV& q) { return fine(q.p) && fine({q.u, q.v}); }, FluxV{}));
	note(look(FrameList::StripV, "Baendern", [](const StripV& q) { return fine(q.a) && fine(q.b) && fine({q.u}); }, StripV{})); note(look(FrameList::Sign, "Bodenzeichen", [](const SignDraw& q) { return fine(q.p) && fine({q.yaw, q.r0, q.r1, q.half, q.len, q.fill, q.fade}); }, SignDraw{}));
	note(look(FrameList::Lamp, "Lampen", [](const GlowLight& q) { return fine(q.p) && fine(q.c) && fine({q.radius, q.power}); }, GlowLight{})); note(look(FrameList::Push, "Druckwellen", [](const PushWave& q) { return fine(q.p) && fine({q.t0, q.reach, q.power}); }, PushWave{})); return e;
}
static std::string quoted(const std::string& q) { std::string r = "\""; for (char c : q) if (c == '"' || c == '\\') { r += '\\'; r += c; } else r += uint8_t(c) < 32 ? ' ' : c; return r + "\""; }
void Studio::shoot(int n, int v) {
	aim(kTau * float(v) / float(order.round)); for (const auto& q : shapes) { Part& p = s.parts[q.first]; p.geo = Geo{}; q.second(p.geo); ++p.rev; } if (!built) g.buildGeo = Geo{}; frame.build(g, s, 0, o, dt, float(order.w), float(order.h)); near(); if (n || v || !fresh) frame.head.cut[0] = v ? 1.f : frame.head.cut[0]; fresh = false;
	if (fault.empty()) fault = broken(frame); const float now = s.stg.now(); char b[512];
	std::string info = "{\"szene\":" + quoted(order.scene); std::snprintf(b, sizeof b, ",\"nr\":%d,\"ansicht\":%d,\"ansichten\":%d,\"von\":%d,\"t\":%.4f,\"schritt\":%d,\"uhr\":%.4f,\"mitte\":[%.3f,%.3f,%.3f],\"abstand\":%.2f,\"breite\":%d,\"hoehe\":%d}", n, v, order.round, int(want.size()), double(t), step, double(now), double(mid.x), double(mid.y), double(mid.z), double(dist(s.cam.out.p, game ? g.players[0].m.p : at(order.hasTo ? order.to : lookAt))), order.w, order.h); info += b;
	std::vector<uint8_t> out; writeFrame(frame, s.stg, info, out); auto raw = [](std::vector<uint8_t>& o_, const void* p, size_t k) { const auto* q = static_cast<const uint8_t*>(p); o_.insert(o_.end(), q, q + k); while (o_.size() % 4) o_.push_back(0); }; auto chunk = [&](std::vector<uint8_t>& o_, const char* tag, uint32_t x, uint32_t y, const void* p, size_t k) { const uint32_t h[3] = {x, y, uint32_t(k)}; raw(o_, tag, 4); raw(o_, h, 12); raw(o_, p, k); };
	size_t alive = 0; for (const Past& p : past) { // Verklungenes faellt weg; Bodenspuren bleiben etwas laenger
		if (p.step == step) continue; std::vector<Spark> sp; std::vector<Shape> bo; for (const Spark& q : p.sparks) if (now - q.t0 < q.life + .1f) sp.push_back(q); for (const Shape& q : p.born) if (now - q.t0 < q.life + (q.flags & kStay ? 4.f : .1f)) bo.push_back(q); const float age = now - p.head.clock[0]; const bool ghosts = !p.ghosts.empty() && age < 3; if (sp.empty() && bo.empty() && !ghosts && age > 3) continue; alive += sp.size();
		std::vector<uint8_t> in_; chunk(in_, "HEAD", 0, 0, &p.head, sizeof p.head); auto list = [&](FrameList l, const auto& w) { if (!w.empty()) chunk(in_, "LIST", uint32_t(l), uint32_t(sizeof w[0]), w.data(), w.size() * sizeof w[0]); }; list(FrameList::Spark, sp); list(FrameList::Born, bo); list(FrameList::Push, p.push); if (ghosts) { list(FrameList::Body, p.bodies); list(FrameList::Bone, p.bones); list(FrameList::Ghost, p.ghosts); } chunk(out, "VORL", uint32_t(p.step), 0, in_.data(), in_.size()); }
	std::string name = order.dir + "/" + order.scene + "_" + std::to_string(n); if (order.round > 1) name += "_" + std::to_string(v); name += ".aef"; FILE* f = std::fopen(name.c_str(), "wb"); const bool ok = f && std::fwrite(out.data(), 1, out.size(), f) == out.size(); if (f && std::fclose(f) != 0) fault = "Schreiben misslungen: " + name; if (!ok) { fault = "Schreiben misslungen: " + name; return; } files.push_back(name);
	size_t tri = 0; const auto* fd = static_cast<const FluxDraw*>(frame.list[size_t(FrameList::Flux)].p); for (uint32_t k = 0; k < frame.list[size_t(FrameList::Flux)].n; ++k) tri += fd[k].count / 3; std::printf("%s  t %.2f s  %zu KB  Teilchen %zu  Formen %zu  Koerper %zu  verformte Dreiecke %zu\n", name.c_str(), double(t), out.size() / 1024, alive + s.stg.sparks.size(), s.stg.born.size() + s.stg.live.size(), s.stg.bodies.size() + s.stg.props.size(), tri);
}
void studioPast(const std::vector<uint8_t>& f, std::vector<int>& steps) { steps.clear(); for (size_t p = 8; p + 16 <= f.size();) { uint32_t h[3]; std::memcpy(h, f.data() + p + 4, 12); if (!std::memcmp(f.data() + p, "VORL", 4)) steps.push_back(int(h[0])); p += 16 + (size_t(h[2]) + 3) / 4 * 4; } }
} // namespace aether

#ifndef AETHER_STUDIO_TEST
int main(int argc, char** argv) {
	auto& S = studioScenes(); std::sort(S.begin(), S.end(), [](const StudioScene& a, const StudioScene& b) { return std::strcmp(a.id, b.id) < 0; });
	if (argc < 2 || !std::strcmp(argv[1], "--liste")) { for (const StudioScene& q : S) std::printf("%-18s %s\n", q.id, q.text); return argc < 2 ? 2 : 0; }
	StudioOrder q; if (const std::string e = q.parse(argc - 1, argv + 1); !e.empty()) { std::fprintf(stderr, "%s\nAufruf: aether_studio <szene> <ordner> [t0,t1,... oder von:bis:schritt] [kamera x,y,z] [blick x,y,z] [name=wert ...]\n", e.c_str()); return 2; }
	for (const StudioScene& c : S) if (q.scene == c.id) { auto u = std::make_unique<Studio>(q); c.run(*u); if (!u->fault.empty()) { std::fprintf(stderr, "%s\n", u->fault.c_str()); return 1; } if (u->files.empty()) { std::fprintf(stderr, "Die Szene hat play() nicht aufgerufen\n"); return 1; } return 0; }
	std::fprintf(stderr, "Szene «%s» gibt es nicht. Vorhanden:", q.scene.c_str()); for (const StudioScene& c : S) std::fprintf(stderr, " %s", c.id); std::fprintf(stderr, "\n"); return 2;
}
#endif
