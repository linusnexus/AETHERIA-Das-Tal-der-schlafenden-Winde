#include "Aether/FxKit.h"
#include "Aether/Game.h"

namespace aether {

const std::vector<std::string>& fxPacks() {
	static const std::vector<std::string> n = {"allgemein",
		"mahlgast", "saeumer", "eldorn", "velune", "heimweh", "ormund", "glimmrachen", "thalassa", "halmar", "hortulan", "strohkoenig", "unk", "hecke", "ysra", "nyxar", "aurelion", "trommler", "siebenschnur", "skerrin", "reif", "frostine", "firnvater", "schlacke", "aschenbraut", "vharok", "zeigerstich", "sandmann", "orun", "kaelis", "kantor", "astrolab", "prismahydra", "koenig", "silber", "doppel", "eclipse", "riss",
		"sword", "great", "twin", "spear", "hammer", "bow", "staff", "scythe", "wesen", "beute", "gebiete", "schutz", "baukasten", "bauglut", "bauasche", "baufrost", "bauzeit", "bausand", "bauflut", "baudorn", "baustroh", "bausturm", "bauglas", "baunacht", "baunaht", "bauknochen", "bautinte"};
	return n;
}
static bool eigener(const std::string& n) { for (const char* q : {"mahlgast", "saeumer", "eldorn", "velune", "heimweh", "ormund", "nyxar", "aurelion"}) if (n == q) return true; return wardenIndex(n) < 0; }
int fxPack(const std::string& id) { const std::string name = eigener(id) ? id : "baukasten"; /* alle Hueter aus dem Baukasten teilen sich einen Satz */ const auto& n = fxPacks(); for (size_t i = 0; i < n.size(); ++i) if (n[i] == name) return int(i); return 0; }

template<class S, class M> static int slot(std::vector<S>& v, const std::shared_ptr<const M>& m, double now) {
	int free = -1; for (size_t i = 0; i < v.size(); ++i) { if (v[i].m == m) { v[i].used = now; return int(i); } if (!v[i].m || (free < 0 && now - v[i].used > 90)) free = int(i); } // seit anderthalb Minuten nicht gebraucht: Platz wird frei
	if (free < 0) { v.push_back({}); free = int(v.size()) - 1; } S& s = v[size_t(free)]; s.m = m; ++s.rev; s.used = now; return free;
}
int Stage::skin(const std::shared_ptr<const SkinMesh>& m) { return m ? slot(skins, m, clock) : -1; }
int Stage::prop(const std::shared_ptr<const PropMesh>& m) { return m ? slot(propMeshes, m, clock) : -1; }

void Stage::body(const std::shared_ptr<const SkinMesh>& m, const std::vector<Xf>& pose, const BodyFx& f, uint32_t key, const std::vector<V3>* scale) {
	if (!m || pose.size() < m->bones.size()) return; BodyDraw d; d.mesh = skin(m); d.bone0 = uint32_t(bones.size()); d.bones = uint32_t(m->bones.size()); d.key = key; d.f = f; d.radius = m->radius;
	V3 lo, hi; for (size_t k = 0; k < m->bones.size(); ++k) { bones.push_back(boneM(pose[k], m->bones[k].rest, scale && k < scale->size() ? (*scale)[k] : V3{1, 1, 1})); if (!k) lo = hi = pose[k].p; lo = vmin(lo, pose[k].p); hi = vmax(hi, pose[k].p); }
	d.mid = (lo + hi) * .5f; d.radius = std::max(d.radius, len(hi - lo) * .5f + m->radius * .35f); bodies.push_back(d);
}
void Stage::call(const BodyCall& c) {
	const size_t n0 = bones.size(), b0 = bodies.size(); body(c.mesh, c.pose, c.f, c.key, c.scale.empty() ? nullptr : &c.scale); if (!c.bent || bodies.size() == b0) return; const float* a = c.bend.m;
	for (size_t k = n0; k < bones.size(); ++k) { float* m = bones[k].m; float r[12]; for (int i = 0; i < 3; ++i) for (int j = 0; j < 4; ++j) r[i * 4 + j] = a[i * 4] * m[j] + a[i * 4 + 1] * m[4 + j] + a[i * 4 + 2] * m[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.f); std::copy(r, r + 12, m); } bodies.back().mid = at(c.bend, bodies.back().mid);
}
void Stage::put(const std::shared_ptr<const PropMesh>& m, const Xf& x, const BodyFx& f, uint32_t key, V3 scale) { if (!m) return; PropDraw d; d.mesh = prop(m); d.m = boneM(x, {}, scale); d.key = key; d.f = f; props.push_back(d); }
void Stage::strip(const std::vector<StripV>& v, int look, int pack, float glow, uint32_t flags, float seed) { if (v.size() < 2) return; StripDraw d; d.first = uint32_t(stripV.size()); d.count = uint32_t(v.size()); d.kind = uint32_t(look) << 8 | uint32_t(pack) << 16 | uint32_t(seed * 255) << 24; d.flags = flags; d.glow = glow; strips.push_back(d); stripV.insert(stripV.end(), v.begin(), v.end()); }

void Stage::begin(float dt) { clock += double(dt); for (SkinSlot& s : skins) if (s.m && clock - s.used > 5 && s.m.use_count() == 1) s.m.reset(); /* niemand sonst haelt das Netz: ein vergessener Hueter, ein abgelegtes Kleid */ bodies.clear(); props.clear(); bones.clear(); ghosts.clear(); sparks.clear(); born.clear(); live.clear(); strips.clear(); stripV.clear(); signs.clear(); lights.clear(); pushes.clear(); air = SkyTone{}; kick = Kick{}; }
void Stage::reset() { const double t = clock; *this = Stage{}; clock = t; }
size_t Stage::bytes() const { auto n = [](const auto& v) { return v.size() * sizeof(v[0]); }; return n(bodies) + n(props) + n(bones) + n(ghosts) + n(sparks) + n(born) + n(live) + n(strips) + n(stripV) + n(signs) + n(lights) + n(pushes); }

// ------------------------------------------------------------------ Werkzeugkasten
static const V3 kUp{0, 0, 1};
static V3 aside(V3 n) { return norm(cross(n, std::fabs(n.z) < .9f ? kUp : V3{1, 0, 0})); }
static V3 ball(Rng& r) { const float z = r.range(-1, 1), a = r.range(0, kTau), s = std::sqrt(std::max(0.f, 1 - z * z)); return {s * std::cos(a), s * std::sin(a), z}; }
static V3 coned(Rng& r, V3 d, float half) { if (half >= kPi * .99f) return ball(r); const float z = mix(std::cos(half), 1.f, r.f()), s = std::sqrt(std::max(0.f, 1 - z * z)), a = r.range(0, kTau); const V3 x = aside(d), y = cross(d, x); return norm(d * z + (x * std::cos(a) + y * std::sin(a)) * s, d); }
static uint32_t kindOf(int look, int pack, uint32_t seed, uint32_t top) { return uint32_t(look & 255) | uint32_t(pack & 255) << 8 | (seed & 255) << 16 | top << 24; }

void FxKit::run(float dt) { // Schritte duerfen neue Schritte anmelden: erst herausnehmen, dann ausfuehren
	std::vector<Stage::Later> due; for (size_t i = 0; i < st.later.size();) if ((st.later[i].t -= dt) <= 0) { due.push_back(std::move(st.later[i])); st.later.erase(st.later.begin() + long(i)); } else ++i; for (Stage::Later& q : due) q.run(*this);
}
void FxKit::spark(Spark q) { if (st.sparks.size() >= 12000) return; q.t0 = st.now(); st.sparks.push_back(q); }
void FxKit::burst(V3 p, V3 dir, int n, const Burst& b, bool core) {
	const float want = float(n) * (core ? 1.f : density); int k = int(want); if (rng.f() < want - float(k)) ++k; dir = norm(dir);
	for (int i = 0; i < k; ++i) { Spark q; const V3 d = coned(rng, dir, b.cone); q.p = p + ball(rng) * (b.radius * std::cbrt(rng.f())); q.v = d * rng.range(b.v0, b.v1); q.life = b.life * (1 + rng.range(-b.lifeVar, b.lifeVar)); q.c0 = rgba(b.c0); q.c1 = rgba(b.c1); q.glow = b.glow * light; q.size = b.size * (1 + rng.range(-b.sizeVar, b.sizeVar)); q.grow = b.grow; q.drag = b.drag; q.grav = b.grav; q.spin = b.spin * rng.range(-1, 1); q.stretch = b.stretch; q.wind = b.wind; q.curl = b.curl; q.orbit = b.orbit; q.floor = b.floor; q.kind = kindOf(b.mote >= 0 ? b.mote : int(b.look), b.pack, rng.next() >> 9, b.flags); spark(q); }
}
void FxKit::pull(V3 to, float r, int n, float life, const Burst& b) {
	const float want = float(n) * density; int k = int(want); if (rng.f() < want - float(k)) ++k;
	for (int i = 0; i < k; ++i) { Spark q; q.p = to + ball(rng) * (r * rng.range(.7f, 1.15f)); q.v = to; q.life = life * rng.range(.75f, 1.05f); q.c0 = rgba(b.c0); q.c1 = rgba(b.c1); q.glow = b.glow * light; q.size = b.size * (1 + rng.range(-b.sizeVar, b.sizeVar)); q.grow = b.grow; q.spin = b.spin * rng.range(-1, 1); q.stretch = b.stretch; q.orbit = b.orbit; q.kind = kindOf(b.mote >= 0 ? b.mote : int(b.look), b.pack, rng.next() >> 9, uint32_t(b.flags) | kPull); spark(q); }
}
void FxKit::ringBurst(V3 p, V3 n, float r, int count, const Burst& b) { n = norm(n); const V3 x = aside(n), y = cross(n, x); const float a0 = rng.range(0, kTau); const int k = std::max(3, int(float(count) * density)); for (int i = 0; i < k; ++i) { const float a = a0 + kTau * float(i) / float(k); const V3 d = x * std::cos(a) + y * std::sin(a); Burst q = b; q.cone = std::min(b.cone, .5f); burst(p + d * r, norm(d + n * .15f), 1, q, true); } }

Shape& FxKit::shape(Form f, int look, int packId, V3 p, float s0, float s1, float life, Col c0, Col c1, float glow) {
	if (st.born.size() >= 1500) st.born.erase(st.born.begin()); st.born.push_back({}); Shape& q = st.born.back(); q.p = p; q.t0 = st.now(); q.life = life; q.s0 = s0; q.s1 = s1; q.c0 = rgba(c0); q.c1 = rgba(c1); q.glow = glow * light; q.kind = uint32_t(f) | uint32_t(look & 255) << 8 | uint32_t(packId & 255) << 16 | (rng.next() >> 9 & 255) << 24; return q;
}
Shape& FxKit::hold(Form f, int look, int packId, V3 p, float s, float age01, Col c, float glow) { st.live.push_back({}); Shape& q = st.live.back(); q.p = p; q.t0 = sat(age01); q.life = 1; q.s0 = q.s1 = s; q.c0 = q.c1 = rgba(c); q.glow = glow * light; q.kind = uint32_t(f) | uint32_t(look & 255) << 8 | uint32_t(packId & 255) << 16; return q; }
void FxKit::flare(V3 p, float size, float life, Col c, float glow) { Col e = c; e.a = 0; shape(Form::Card, int(Paint::Flare), 0, p, size * .55f, size, life, c, e, glow); shape(Form::Card, int(Paint::Glow), 0, p, size * 1.3f, size * .7f, life * 1.4f, c, e, glow * .5f); blink(p, c, size * 3.5f, glow * .45f, life * 1.5f); }
Shape& FxKit::ring(V3 p, V3 n, float r0, float r1, float w, float life, Col c, float glow, Paint k) { Col e = c; e.a = 0; Shape& q = shape(Form::Ring, int(k), 0, p, r0, r1, life, c, e, glow); q.d = norm(n); q.u = aside(q.d); q.w = w; return q; }
Shape& FxKit::wall(V3 p, float r0, float r1, float h, float life, Col c, float glow) { Col e = c; e.a = 0; Shape& q = shape(Form::Wall, int(Paint::DustWall), 0, p, r0, r1, life, c, e, glow); q.w = h; return q; }
Shape& FxKit::beam(V3 a, V3 b, float w, float life, Col c, float glow, Paint k) { Col e = c; e.a = 0; Shape& q = shape(Form::Beam, int(k), 0, a, w, w * .2f, life, c, e, glow); q.d = b; q.w = w; return q; }
void FxKit::column(V3 p, float h, float w, float life, Col c, float glow) { // schmal: der Zopf der Weber. Breit: Licht, das aus dem Boden schiesst und oben ausweht
	Col e = c; e.a = 0; if (w < .8f) beam(p, p + V3{0, 0, h}, w, life, c, glow, Paint::BeamWeave); else { Shape& k = shape(Form::Tube, int(Paint::Rays), 0, p, w * .22f, w * .42f, life * .8f, mix(c, {1, 1, 1, 1}, .35f), e, glow * 1.3f); k.d = p + V3{0, 0, h * .8f}; }
	Shape& q = shape(Form::Tube, int(Paint::Rays), 0, p, w * .6f, w * 1.1f, life, c, e, glow * .6f); q.d = p + V3{0, 0, h};
}
Shape& FxKit::arc(V3 p, V3 n, V3 mid, float half, float r0, float r1, float w, float life, Col c, float glow, Paint k) { Col e = c; e.a = 0; Shape& q = shape(Form::Arc, int(k), 0, p, r0, r1, life, c, e, glow); q.d = norm(n); q.u = norm(mid); q.w = w; q.arg[0] = half; return q; }
Shape& FxKit::dome(V3 p, float r0, float r1, float life, Col c, float glow, Paint k) { Col e = c; e.a = 0; return shape(Form::Dome, int(k), 0, p, r0, r1, life, c, e, glow); }
void FxKit::warp(V3 p, float r0, float r1, float life, float power) { if (reduced) return; Shape& q = shape(Form::Card, int(Paint::Warp), 0, p, r0, r1, life, {1, 1, 1, power}, {1, 1, 1, 0}, 1); q.flags = kWarpPass; q.glow = power; }
void FxKit::bolt(V3 a, V3 b, float w, float life, Col c, int branches, float rough) {
	const V3 d = b - a; const float L = len(d); if (L < .05f) return; const V3 x = aside(norm(d)), y = cross(norm(d), x); auto line = [&](V3 p0, V3 p1, float ww, float amp, int n) { std::vector<V3> pts; for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n), k = std::sin(kPi * t) * amp * dist(p0, p1); pts.push_back(mix(p0, p1, t) + x * (rng.range(-1, 1) * k) + y * (rng.range(-1, 1) * k)); } for (size_t i = 1; i < pts.size(); ++i) { Col e = c; e.a = 0; Shape& q = shape(Form::Beam, int(Paint::Bolt), 0, pts[i - 1], ww, ww * .3f, life * rng.range(.7f, 1.f), c, e, 4); q.d = pts[i]; q.w = ww; } return pts; };
	const std::vector<V3> main = line(a, b, w, rough, std::clamp(int(L / .7f), 5, 14)); for (int i = 0; i < branches; ++i) { const V3 p = main[1 + size_t(rng.f() * float(main.size() - 2))]; line(p, p + coned(rng, norm(d), .9f) * (L * rng.range(.14f, .32f)), w * .45f, rough * 1.3f, 4); } if (w >= .2f) blink(mix(a, b, .5f), c, L * .8f + 3, 3, life * 1.3f); // kleine Kriecher machen kein eigenes Licht
}
Shape& FxKit::decal(V3 p, float r, float life, Col c, Col rim, Paint k, float yaw, float glow) { Shape& q = shape(Form::Decal, int(k), 0, p, r, r, life, c, rim, glow); q.u = yawDir(yaw); q.flags |= kStay; return q; }
void FxKit::cracks(V3 p, float r, float life, Col hot, float yaw) { decal(onGround(p), r, life, hex(0x17120f), hot, Paint::Crack, yaw, 2.2f); }
void FxKit::slabs(V3 p, int n, float r, float up, Col c) { const int k = std::max(3, int(float(n) * mix(.5f, 1.f, density))); for (int i = 0; i < k; ++i) { const float a = kTau * (float(i) + rng.f() * .6f) / float(k), q0 = r * rng.range(.35f, 1.f); const V3 d = yawDir(a), at = onGround(p + d * q0); Shape& q = shape(Form::Slab, 0, 0, at, r * rng.range(.10f, .22f), 0, rng.range(.7f, 1.3f), c, c, 0); q.d = norm(d * rng.range(.4f, 1.f) + kUp * rng.range(.8f, 1.6f)); q.u = d; q.w = up * rng.range(.5f, 1.f); q.spin = rng.range(-7, 7); q.flags |= kLitShape; } }
void FxKit::shards(V3 p, V3 dir, int n, float v, float size, Col c, float glow) { const int k = std::max(2, int(float(n) * mix(.4f, 1.f, density))); for (int i = 0; i < k; ++i) { Shape& q = shape(Form::Shard, 0, 0, p, size * rng.range(.5f, 1.3f), 0, rng.range(.5f, 1.1f), c, c, glow); q.d = coned(rng, norm(dir), 1.1f); q.u = ball(rng); q.w = v * rng.range(.5f, 1.2f); q.spin = rng.range(-14, 14); q.flags |= kLitShape; } }
void FxKit::smoke(V3 p, int n, float r, float up, float size, float life, Col c) { Burst b; b.look = Mote::Smoke; b.c0 = c; b.c1 = c; b.c1.a = 0; b.glow = 0; b.size = size; b.grow = 2.6f; b.life = life; b.v0 = up * .4f; b.v1 = up; b.cone = .7f; b.drag = 1.4f; b.radius = r; b.wind = .8f; b.curl = .3f; b.spin = .8f; b.flags = kLit; burst(p, kUp, n, b); }
void FxKit::dust(V3 p, float r, int n, Col c) { Burst b; b.look = Mote::Dust; b.c0 = c; b.c0.a = .55f; b.c1 = c; b.c1.a = 0; b.glow = 0; b.size = .28f + r * .08f; b.grow = 3; b.life = 1.1f; b.v0 = r * 1.6f; b.v1 = r * 2.8f; b.drag = 3.2f; b.wind = .6f; b.flags = kLit; ringBurst(onGround(p, .12f), kUp, r * .3f, n, b); }
void FxKit::trail(const std::vector<StripV>& v, Col c, float glow, Paint k) { std::vector<StripV> q = v; for (StripV& e : q) if (e.c == ~0u) e.c = rgba(c); st.strip(q, int(k), 0, glow * light); }
void FxKit::ghost(uint32_t body, float life, Col c, float glow) { if (body < st.bodies.size()) st.ghosts.push_back({body, life, glow * light, rgba(c), 0}); }
void FxKit::lamp(V3 p, Col c, float radius, float power, float prio) { if (power > .02f) st.lights.push_back({p, radius, {c.r, c.g, c.b}, power * light, prio, {0, 0, 0}}); }
void FxKit::blink(V3 p, Col c, float radius, float power, float life) { // meldet sich selbst jedes Bild neu an, bis er verklungen ist
	struct Step { static void go(FxKit& f, V3 at, Col k, float r, float pw, float t, float T, double was) { const float u = t / T; if (u >= 1) return; f.lamp(at, k, r, pw * (1 - u) * (1 - u), 3); f.after(0, [=](FxKit& q) { go(q, at, k, r, pw, t + std::max(1e-3f, float(q.st.clock - was)), T, q.st.clock); }); } }; Step::go(*this, p, c, radius, power, 0, std::max(.03f, life), st.clock);
}
void FxKit::push(V3 p, float reach, float power) { st.pushes.push_back({p, st.now(), reach, power, {0, 0}}); }
void FxKit::kick(float trauma, V3 dir, float fov) { const float k = reduced ? .35f : 1.f; st.kick.trauma = std::max(st.kick.trauma, trauma * k); st.kick.fov = std::max(st.kick.fov, fov * k); if (len2(dir) > 1e-6f) st.kick.dir = dir; }
void FxKit::stop(float s) { st.kick.stop = std::max(st.kick.stop, reduced ? std::min(s, .05f) : s); }
void FxKit::flash(Col c, float k) { if (reduced) k *= .3f; if (k > st.kick.flash) { st.kick.flash = k; st.kick.flashC = c; } }
float FxKit::ground(V3 p) const { if (!g) return p.z; const RayHit h = g->world.col.ray(p + kUp * 1.2f, {0, 0, -1}, 14, true); return h.hit ? h.p.z : g->world.ground(p) > -1e8f ? g->world.ground(p) : p.z; }
void FxKit::spikes(V3 p, V3 dir, int n, float len, float r, float life, Col c, int stuff, Col hot, float glow) {
	dir = norm(dir); const int k = std::max(1, int(float(n) * mix(.6f, 1.f, density) + .5f)); const float a0 = rng.range(0, kTau); for (int i = 0; i < k; ++i) { const float a = a0 + 2.4f * float(i), q0 = k == 1 ? 0 : r * std::sqrt((float(i) + .5f) / float(k)), l = len * rng.range(.62f, 1.1f); const V3 out = yawDir(a) * q0, foot = onGround(p + out, -.06f * len); // versetzt nach dem goldenen Winkel: nie im Kreis aufgereiht
		Shape& q = shape(Form::Cone, stuff, 0, foot + norm(dir + out * (.32f / std::max(r, .2f)) + ball(rng) * .16f) * l, l * rng.range(.095f, .15f), 0, life * rng.range(.85f, 1.1f), c, hot, glow); q.d = foot; q.u = ball(rng); q.flags |= kLitShape; }
}
void FxKit::debris(V3 p, V3 dir, int n, float v, float size, Col c, int stuff, Col hot, float glow) { const size_t was = st.born.size(); shards(p, dir, n, v, size, c, glow); const float fall = std::max(.05f, p.z - ground(p)); for (size_t i = std::min(was, st.born.size()); i < st.born.size(); ++i) { Shape& q = st.born[i]; q.kind |= uint32_t(stuff & 255) << 8; q.c1 = rgba(hot); q.arg[0] = fall; q.life *= 1.7f; } }
void FxKit::plates(V3 p, int n, float r, float up, Col c, int stuff, Col hot, float glow) { const size_t was = st.born.size(); slabs(p, n, r, up, c); for (size_t i = std::min(was, st.born.size()); i < st.born.size(); ++i) { Shape& q = st.born[i]; q.kind |= uint32_t(stuff & 255) << 8; q.c1 = rgba(hot); q.glow = glow * light; } }
void FxKit::band(const std::vector<V3>& mid, float w, Col head, Col tail, float glow, Paint k, int packId, uint32_t flags) { if (mid.size() < 2) return; std::vector<StripV> v(mid.size()); float u = 0; for (size_t i = 0; i < mid.size(); ++i) { const float t = float(i) / float(mid.size() - 1); if (i) u += dist(mid[i], mid[i - 1]); v[i] = {mid[i], u, {1, 0, 0}, rgba(mix(tail, head, t))}; } st.strip(v, int(k), packId, glow * light, flags); st.strips.back().arg[0] = w; }
void FxKit::rays(V3 p, float r, float life, Col c, float glow) { Col e = c; e.a = 0; shape(Form::Card, int(Paint::Rays), 0, p, r * .5f, r, life, c, e, glow); }
void FxTrail::add(V3 a, V3 b, double now) { while (!cuts.empty() && (now - cuts.front().t > double(span) || now < cuts.front().t)) cuts.erase(cuts.begin()); if (!cuts.empty() && len2(cuts.back().b - b) > 36.f) cuts.clear(); cuts.push_back({a, b, now}); } // ein Sprung der Figur zieht kein Band
void FxTrail::draw(FxKit& f, Col head, Col tail, float glow, Paint k, int packId) { if (cuts.size() < 2) return; std::vector<StripV> v; const double t1 = cuts.back().t; float u = 0; for (size_t i = 0; i < cuts.size(); ++i) { if (i) u += dist(cuts[i].b, cuts[i - 1].b); v.push_back({cuts[i].a, u, cuts[i].b, rgba(mix(head, tail, sat(float(t1 - cuts[i].t) / span)))}); } f.st.strip(v, int(k), packId, glow * f.light); }
} // namespace aether
