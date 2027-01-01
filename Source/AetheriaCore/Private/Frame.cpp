#include "Aether/Gerippe.h"
#include "Aether/Fern.h"
#include "Aether/Frame.h"
#include "Aether/Game.h"
#include "Aether/Realm.h"
#include <algorithm>
#include <cstddef>
#include <cstring>
#if defined(__wasm_simd128__)
#include <wasm_simd128.h>
#endif

namespace aether {
namespace {
uint8_t byte(float x) { return uint8_t(clampf(x * 255 + .5f, 0, 255)); }
uint8_t tone(float x) { return byte(std::sqrt(std::max(0.f, x)) * .8f); }
int8_t dir(float x) { return int8_t(clampf(x, -1, 1) * 127); }
uint64_t fingerprint(const Geo& g) { uint64_t h = 1469598103934665603ull; auto put = [&](uint32_t x) { h = (h ^ x) * 1099511628211ull; }; for (const Mesh& m : g.m) { put(uint32_t(m.v.size())); put(uint32_t(m.i.size())); if (!m.v.empty()) for (const Vertex* q : {&m.v.front(), &m.v[m.v.size() / 2], &m.v.back()}) { uint32_t b[4]; const float f[4] = {q->p.x, q->p.y, q->p.z, q->c.r}; std::memcpy(b, f, sizeof b); for (uint32_t x : b) put(x); } } return h; }
template <class V> void ref(Frame::Ref& r, const std::vector<V>& v) { r = {v.data(), uint32_t(v.size()), uint32_t(sizeof(V))}; }
} // namespace

FluxV fluxV(const Vertex& q) { return {q.p, q.u, q.v, {dir(q.n.x), dir(q.n.y), dir(q.n.z), 0}, {tone(q.c.r), tone(q.c.g), tone(q.c.b), byte(q.c.a)}}; }
void flat(const Geo& g, FluxMesh& o) { o = {}; for (size_t m = 0; m < size_t(Mat::Count); ++m) { const Mesh& M = g.m[m]; if (M.i.empty()) continue; const uint32_t base = uint32_t(o.v.size()); o.part.push_back({uint32_t(m), uint32_t(o.i.size()), uint32_t(M.i.size()), 0}); for (const Vertex& q : M.v) o.v.push_back(fluxV(q)); for (uint32_t k : M.i) o.i.push_back(base + k); } }
void flat(const PropMesh& m, size_t lod, FlatMesh& o) { o = {}; if (lod >= m.lod.size()) return; const Geo& g = m.lod[lod]; for (size_t k = 0; k < size_t(Mat::Count); ++k) { const Mesh& M = g.m[k]; if (M.i.empty()) continue; const uint32_t base = uint32_t(o.v.size()); o.part.push_back({uint32_t(k), uint32_t(o.i.size()), uint32_t(M.i.size()), 0}); for (const Vertex& q : M.v) { const FluxV f = fluxV(q); FlatV x; x.p = f.p; x.u = f.u; x.v = f.v; std::memcpy(x.n, f.n, 4); std::memcpy(x.c, f.c, 4); o.v.push_back(x); } for (uint32_t i : M.i) o.i.push_back(base + i); } o.upTo = lod < m.upTo.size() ? m.upTo[lod] : 1e9f; }
void flat(const SkinMesh& m, size_t lod, FlatMesh& o) {
	o = {}; if (lod >= m.lod.size()) return; const SkinLod& L = m.lod[lod]; o.i = L.i; o.upTo = L.upTo; for (const SkinPart& p : L.parts) o.part.push_back({uint32_t(p.mat), p.first, p.count, p.look}); o.v.reserve(L.v.size());
	for (const SkinVertex& q : L.v) { FlatV x; x.p = q.p; x.u = q.u; x.v = q.v; x.n[0] = dir(q.n.x); x.n[1] = dir(q.n.y); x.n[2] = dir(q.n.z); x.c[0] = tone(q.c.r); x.c[1] = tone(q.c.g); x.c[2] = tone(q.c.b); x.c[3] = byte(q.c.a);
		int left = 255, top = 0; for (int k = 0; k < 4; ++k) { x.b[k] = q.b[k]; const int w = int(q.w[k] * 255 + .5f); x.w[k] = uint8_t(std::min(w, left)); left -= x.w[k]; if (x.w[k] > x.w[top]) top = k; } x.w[top] = uint8_t(x.w[top] + left); o.v.push_back(x); } // Rundungsrest zum staerksten Knochen
}

size_t Frame::slot(const std::string& id) { for (size_t k = 0; k < geos.size(); ++k) if (geos[k].id == id) return k; geos.push_back({id, nullptr, 0}); print.resize(geos.size()); return geos.size() - 1; }
void Frame::room() { if (fv.size() < vn) fv.resize(vn + vn / 4 + 4096); if (fi.size() < in) fi.resize(in + in / 4 + 8192); }
void Frame::flux(const Geo& g, V3 off, uint32_t key) {
	size_t nv = vn, ni = in; for (const Mesh& M : g.m) if (!M.i.empty()) { vn += M.v.size(); in += M.i.size(); } room();
	for (size_t m = 0; m < size_t(Mat::Count); ++m) { const Mesh& M = g.m[m]; if (M.i.empty()) continue; const uint32_t base = uint32_t(nv); FluxDraw d; d.mat = uint32_t(m); d.first = uint32_t(ni); d.count = uint32_t(M.i.size()); d.key = key; V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
		// Das Haeufigste im Bild (im Dorf 50000 Ecken): im Browser von Hand in Vierergruppen, dasselbe Ergebnis wie fluxV
#if defined(__wasm_simd128__)
		static_assert(offsetof(Vertex, n) == 12 && offsetof(Vertex, c) == 32 && offsetof(FluxV, n) == 20 && offsetof(FluxV, c) == 24); const v128_t shift = wasm_f32x4_make(off.x, off.y, off.z, 0); v128_t low = wasm_f32x4_splat(1e9f), high = wasm_f32x4_splat(-1e9f);
#endif
		const Vertex* q = M.v.data(); FluxV* x = fv.data() + nv; for (size_t k = 0; k < M.v.size(); ++k, ++q, ++x) {
#if defined(__wasm_simd128__)
			const v128_t at = wasm_f32x4_add(wasm_v128_load(&q->p), shift); low = wasm_f32x4_pmin(low, at); high = wasm_f32x4_pmax(high, at); wasm_v128_store(&x->p, at); x->u = q->u; x->v = q->v; // die vierte Zahl gehoert schon zu u und wird gleich ueberschrieben
			const v128_t c = wasm_f32x4_max(wasm_v128_load(&q->c), wasm_f32x4_const_splat(0)), root = wasm_i32x4_shuffle(wasm_f32x4_sqrt(c), c, 0, 1, 2, 7), ci = wasm_i32x4_trunc_sat_f32x4(wasm_f32x4_min(wasm_f32x4_add(wasm_f32x4_mul(root, wasm_f32x4_const(204, 204, 204, 255)), wasm_f32x4_const_splat(.5f)), wasm_f32x4_const_splat(255)));
			const v128_t n = wasm_f32x4_mul(wasm_f32x4_max(wasm_f32x4_min(wasm_v128_load(&q->n), wasm_f32x4_const_splat(1)), wasm_f32x4_const_splat(-1)), wasm_f32x4_const(127, 127, 127, 0)), ni4 = wasm_i32x4_trunc_sat_f32x4(n); wasm_v128_store64_lane(x->n, wasm_i8x16_shuffle(ni4, ci, 0, 4, 8, 12, 16, 20, 24, 28, 0, 0, 0, 0, 0, 0, 0, 0), 0); }
		float e4[4]; wasm_v128_store(e4, low); lo = {e4[0], e4[1], e4[2]}; wasm_v128_store(e4, high); hi = {e4[0], e4[1], e4[2]};
#else
			const V3 at = q->p + off; lo = vmin(lo, at); hi = vmax(hi, at); *x = fluxV(*q); x->p = at; }
#endif
		uint32_t* to = fi.data() + ni; for (size_t k = 0; k < M.i.size(); ++k) to[k] = base + M.i[k]; nv += M.v.size(); ni += M.i.size(); d.mid = (lo + hi) * .5f; d.radius = len(hi - lo) * .5f; fd.push_back(d); }
}
// Figuren in der Ferne wechseln die Haltung nur jedes zweite oder dritte Bild, wandern aber in jedem weiter
void Frame::figure(const Figure& f, uint32_t key, float far) {
	const uint32_t every = far > 34 ? 3 : far > 14 ? 2 : 1; Still* s = nullptr; if (every > 1) { for (Still& k : stills) if (k.key == key) s = &k; if (!s) { stills.push_back({}); s = &stills.back(); s->key = key; }
		if (!s->d.empty() && tick - s->tick <= every && (tick + key) % every) { const V3 by = f.origin - s->at; const uint32_t bv = uint32_t(vn), bi = uint32_t(in); vn += s->v.size(); in += s->i.size(); room(); FluxV* x = fv.data() + bv; for (const FluxV& q : s->v) { *x = q; x++->p += by; } uint32_t* to = fi.data() + bi; for (uint32_t k : s->i) *to++ = bv + k; for (FluxDraw d : s->d) { d.first += bi; d.mid += by; fd.push_back(d); } return; } }
	for (Mesh& M : work.m) { M.v.clear(); M.i.clear(); } const size_t bv = vn, bi = in, bd = fd.size(); f.build(work, far > 16 ? 1 : 0); flux(work, f.origin, key); if (!s) return;
	s->tick = tick; s->at = f.origin; s->v.assign(fv.begin() + std::ptrdiff_t(bv), fv.begin() + std::ptrdiff_t(vn)); s->i.assign(fi.begin() + std::ptrdiff_t(bi), fi.begin() + std::ptrdiff_t(in)); for (uint32_t& k : s->i) k -= uint32_t(bv); s->d.assign(fd.begin() + std::ptrdiff_t(bd), fd.end()); for (FluxDraw& d : s->d) d.first -= uint32_t(bi);
}
void Frame::build(const Game& g, Show& s, int local, const Options& o, float dt, float w, float h, bool title, float fade) {
	const CamState& c = s.cam.out; const V3 sun = g.sunDir(); const Air a = airAt(c.p, sun, g.hour, g.rainAt(c.p), g.cloudAt(c.p), g.eclipse(c.p)); const Mover& m = g.players[size_t(local)].m; const SkyTone& t = s.stg.air; const Kick& k = s.stg.kick; const float drin = smooth(.6f, .95f, s.shelter); /* unter Dach haengt kaum Dunst: der Nebel des Gebiets bleibt vor der Tuer */ const float dry = std::max(1 - a.heaven, smooth(kSturmZ, kSturmZ + 60.f, c.p.z)) * (1 - a.abyss);
	auto one = [](float* f, std::initializer_list<float> v) { for (float x : v) *f++ = std::isfinite(x) ? x : 0; }; auto col = [&](float* f, Col q) { one(f, {q.r, q.g, q.b}); }; auto vec = [&](float* f, V3 q) { one(f, {q.x, q.y, q.z}); }; FrameHead& H = head;
	one(H.clock, {s.stg.now()}); one(H.dt, {dt}); one(H.time, {float(std::fmod(g.time, 3600.0))}); one(H.hour, {g.hour}); vec(H.eye, c.p); one(H.turn, {c.q.x, c.q.y, c.q.z, c.q.w}); one(H.fov, {viewFov(c.fov, w, h)}); one(H.size, {w, h}); const int shot = g.mod.film.an ? g.mod.film.shot : -1; one(H.cut, {first || shot != lastShot || dist(c.p, lastEye) > 5 + 90 * dt ? 1.f : 0.f}); first = false; lastEye = c.p; lastShot = shot;
	vec(H.sun, sun); col(H.sunC, a.sun); col(H.fog, a.fog); one(H.fogK, {a.fogK}); one(H.night, {a.night}); one(H.over, {a.over}); one(H.heaven, {a.heaven}); one(H.abyss, {a.abyss}); one(H.veil, {a.veil}); { static float ruhe = 0; ruhe = damp(ruhe, gerippeRuht(g.f) && fernAt(c.p) == Fern::Gerippe ? 1.f : 0.f, 1.2f, dt); one(H.wind, {mix(a.wind, .10f, ruhe)}); /* der Wal ruht: unter .16 laesst AeWindOffset auch die Atemwelle weg */ } one(H.dusk, {g.eclipse(c.p)}); one(H.rain, {g.rainAt(c.p) * dry}); one(H.wet, {g.wetAt(c.p) * dry}); one(H.exposure, {s.exposure}); one(H.under, {s.under}); one(H.daylight, {s.daylight}); one(H.shelter, {s.shelter}); one(H.open, {g.skyOpen()});
	vec(H.body, m.p); one(H.sight, {s.sight.x, s.sight.y, s.sight.z, s.sightR}); one(H.push, {s.fx.push.x, s.fx.push.y, s.fx.push.z, s.fx.pushT}); col(H.toneSun, t.sun); col(H.toneZenith, t.zenith); col(H.toneHorizon, t.horizon); col(H.toneGround, t.ground); one(H.haze, {mix(t.haze, std::min(t.haze, .5f), drin)}); one(H.dark, {t.dark}); one(H.sat, {t.sat}); one(H.contrast, {t.contrast}); one(H.toneWind, {t.wind}); one(H.mist, {t.mist * (1 - .9f * drin)}); one(H.mistTop, {t.mistTop}); one(H.stars, {t.stars}); col(H.mistC, t.mistC); one(H.grade, {t.grade.r, t.grade.g, t.grade.b, t.grade.a});
	one(H.trauma, {k.trauma}); one(H.punch, {k.fov}); one(H.stop, {k.stop}); one(H.slow, {k.slow}); one(H.flash, {k.flash}); one(H.flashC, {k.flashC.r, k.flashC.g, k.flashC.b, k.flashC.a}); vec(H.kick, k.dir); one(H.fade, {fade}); one(H.reduced, {o.reduced ? 1.f : 0.f}); one(H.title, {title ? 1.f : 0.f});

	{ const SagaSky q = sagaSky(g.f); one(H.tear, {q.hole}); one(H.seam, {float(q.seam)}); one(H.line, {std::clamp(float(g.f.get("mond.linie")), 0.f, 1.f)}); } one(H.focus, {c.scharf, c.tief}); { const Lichterzug::Kopf q = s.zug.kopf(); one(H.lights, {q.mitte.x, q.mitte.y, q.mitte.z, q.rest}); }

	// Bleibende Netze: Ein neuer Stand zaehlt rev hoch, der Zeichner laedt nur dann
	gd.clear(); { const size_t b = slot("anbau"); if (geos[b].rev != g.buildRev + 1) geos[b].rev = g.buildRev + 1; geos[b].g = &g.buildGeo; if (g.buildGeo.triangles()) gd.push_back({uint32_t(b), 0, 1, 1, {}, 0, {}}); }
	{ const uint32_t key = s.fx.solidKey(g) + 1; if (key != solidK) { solidK = key; solids = Geo{}; s.fx.solids(g, solids); ++geos[slot("fest")].rev; } const size_t b = slot("fest"); geos[b].g = &solids; if (solids.triangles()) gd.push_back({uint32_t(b), 0, 1, 1, {}, 0, {}}); }
	const auto& D = g.world.dyn; const bool look = seenRev != g.buildRev || seenDyn != D.size(); static thread_local std::vector<uint32_t> at; if (look) { for (GeoSlot& q : geos) if (q.id.rfind("dyn:", 0) == 0) q.g = nullptr; at.assign(D.size(), 0); seenRev = g.buildRev; seenDyn = D.size(); for (size_t i = 0; i < D.size(); ++i) { const size_t b = slot("dyn:" + D[i].id); const uint64_t f = fingerprint(D[i].geo); if (print[b] != f || !geos[b].rev) { print[b] = f; ++geos[b].rev; } at[i] = uint32_t(b); } }
	if (at.size() != D.size()) { at.clear(); for (const Dyn& d : D) at.push_back(uint32_t(slot("dyn:" + d.id))); }
	for (size_t i = 0; i < D.size(); ++i) { geos[at[i]].g = &D[i].geo; if (i < s.dynOn.size() && s.dynOn[i]) gd.push_back({at[i], uint32_t(i) + 1, 1, 1, s.dynX[i].p, 0, s.dynX[i].q}); }
	for (size_t i = 0; i < s.parts.size(); ++i) { const Part& p = s.parts[i]; const size_t b = slot(std::string("teil:") + std::to_string(i) + ":" + p.id); geos[b].g = &p.geo; geos[b].rev = p.rev + 1; for (size_t n = 0; n < p.at.size(); ++n) gd.push_back({uint32_t(b), uint32_t(4096 + i * 64 + n), 1, 1, p.at[n].p, 0, p.at[n].q}); }

	// Was sich je Bild verformt: bisherige Figuren, Wasser in der Rinne, Nachtwesen, bisherige Effekte
	vn = in = 0; fd.clear(); const float side = std::tan(rad(H.fov[0]) * .5f); ++tick; // 7 m Rand: der Schatten einer Figur neben dem Bild faellt noch hinein
	 auto person = [&](const Figure& f, uint32_t key) { const float far = dist(f.origin, c.p); const V3 d = rot(c.q.inv(), f.origin - c.p); if (far > 90 || d.x < -6 || std::fabs(d.y) > std::max(0.f, d.x) * side + 7) return; figure(f, key, far); };
	for (size_t i = 0; i < s.pl.size() && i < g.players.size(); ++i) if (g.players[i].used && !(int(i) == local && (s.cam.hideLocal || title))) person(s.pl[i], uint32_t(1 + i)); for (size_t i = 0; i < s.np.size(); ++i) if (i < s.npVisible.size() && s.npVisible[i]) person(s.np[i], uint32_t(100 + i));
	flux(s.canal, {}, 60000); flux(s.night, {}, 60001); { Geo q; s.fx.build(g, s.pl, c, q); flux(q, s.fx.origin, 60002); } if (s.zug.stand == 2) { Geo q; s.zug.bau(g, c.p, q); flux(q, {}, 60003); }
	md.clear(); mv.clear(); for (const Mark& q : s.fx.marks) { md.push_back({uint32_t(mv.size()), uint32_t(q.pts.size()), q.w, rgba(q.c)}); mv.insert(mv.end(), q.pts.begin(), q.pts.end()); }

	// Lampen: pad[0] = Art (0 immer, 1 nachts, 2 innen, 3 nur dieses Bild)
	lamps.clear(); auto lamp = [&](const Light& l, float kind, float prio) { GlowLight q; q.p = l.p; q.radius = l.radius; q.c = {l.c.r, l.c.g, l.c.b}; q.power = l.power; q.prio = prio; q.pad[0] = kind; lamps.push_back(q); }; for (const Light& l : g.world.lights) lamp(l, l.indoor ? 2.f : l.nightOnly ? 1.f : 0.f, 1); for (const Light& l : s.lights) lamp(l, 3, 2); for (GlowLight q : s.stg.lights) { q.pad[0] = 3; q.prio += 2; lamps.push_back(q); }
	{ ClusterView v; v.eye = c.p; v.turn = c.q; v.fov = H.fov[0]; v.aspect = w / std::max(1.f, h); rig.grain = !o.reduced; rig.build(g, s, v, s.stg.lights, dt, H.cut[0] > .5f); view = v; veiled = false; }
	push = s.stg.pushes; auto L = [&](FrameList q) -> Ref& { return list[size_t(q)]; }; const Stage& S = s.stg;
	ref(L(FrameList::Geo), gd); ref(L(FrameList::FluxV), fv); L(FrameList::FluxV).n = uint32_t(vn); ref(L(FrameList::FluxI), fi); L(FrameList::FluxI).n = uint32_t(in); ref(L(FrameList::Flux), fd); ref(L(FrameList::Body), S.bodies); ref(L(FrameList::Prop), S.props); ref(L(FrameList::Bone), S.bones); ref(L(FrameList::Ghost), S.ghosts); ref(L(FrameList::Spark), S.sparks); ref(L(FrameList::Born), S.born); ref(L(FrameList::Live), S.live); ref(L(FrameList::Strip), S.strips); ref(L(FrameList::StripV), S.stripV); ref(L(FrameList::Sign), S.signs); ref(L(FrameList::Lamp), lamps); ref(L(FrameList::Push), push); ref(L(FrameList::Mark), md); ref(L(FrameList::MarkV), mv);
	L(FrameList::Light) = {&rig.head, 1, uint32_t(sizeof(LightHead))}; ref(L(FrameList::LampRow), rig.lamp); ref(L(FrameList::RoomRow), rig.roomTex); ref(L(FrameList::Cell), rig.grid.cell); ref(L(FrameList::CellItem), rig.grid.list); ref(L(FrameList::Ambient), rig.ambient.tex);
}

int Frame::seen(const Game& g, const Show& s, const float* boxes, int n, uint8_t* out) {
	if (!veiled) { const World& w = g.world; veil.sync(w, &g.buildGeo); veil.work(w.terrain, 2); veil.land(view.eye, 24); veil.off.resize(w.geos.size()); for (size_t i = 0; i < w.geos.size(); ++i) veil.off[i] = !s.geoVisible(g, w.geos[i].id); veil.build(view); veiled = true; } return veil.seen(boxes, n, out);
}

const std::string& frameLayout() {
	static const std::string J = [] {
		std::string j = "{\"head\":{\"bytes\":" + std::to_string(sizeof(FrameHead)) + ",\"fields\":{"; auto f = [&](const char* n, size_t at, const char* type, size_t c, bool last = false) { j += "\"" + std::string(n) + "\":[" + std::to_string(at) + ",\"" + type + "\"," + std::to_string(c) + "]" + (last ? "" : ","); };
#define X(n, c) f(#n, offsetof(FrameHead, n), "f32", c);
		AETHER_FRAME_HEAD(X)
#undef X
		j.pop_back(); j += "}},\"lists\":["; auto open = [&](const char* n, size_t stride) { j += "{\"name\":\"" + std::string(n) + "\",\"stride\":" + std::to_string(stride) + ",\"fields\":{"; }; auto shut = [&](bool last = false) { if (j.back() == ',') j.pop_back(); j += last ? "}}" : "}},"; };
#define F(T, n, type, c) f(#n, offsetof(T, n), type, c);
#define FX(T, at, n, type, c) f(#n, offsetof(T, at) + offsetof(BodyFx, n), type, c);
#define BODYFX(T) FX(T, f, tint, "f32", 4) FX(T, f, glow, "f32", 1) FX(T, f, flash, "f32", 1) FX(T, f, frost, "f32", 1) FX(T, f, burn, "f32", 1) FX(T, f, wet, "f32", 1) FX(T, f, dissolve, "f32", 1) FX(T, f, rim, "f32", 1) FX(T, f, rimC, "f32", 4) FX(T, f, arg, "f32", 4) FX(T, f, shadow, "u8", 1)
		open("geo", sizeof(GeoDraw)); F(GeoDraw, slot, "u32", 1) F(GeoDraw, key, "u32", 1) F(GeoDraw, fade, "f32", 1) F(GeoDraw, scale, "f32", 1) F(GeoDraw, p, "f32", 3) F(GeoDraw, q, "f32", 4) shut();
		open("fluxV", sizeof(FluxV)); F(FluxV, p, "f32", 3) F(FluxV, u, "f32", 2) F(FluxV, n, "i8", 4) F(FluxV, c, "u8", 4) shut(); open("fluxI", 4); shut(); open("flux", sizeof(FluxDraw)); F(FluxDraw, mat, "u32", 1) F(FluxDraw, first, "u32", 1) F(FluxDraw, count, "u32", 1) F(FluxDraw, key, "u32", 1) F(FluxDraw, mid, "f32", 3) F(FluxDraw, radius, "f32", 1) shut();
		open("body", sizeof(BodyDraw)); F(BodyDraw, mesh, "i32", 1) F(BodyDraw, bone0, "u32", 1) F(BodyDraw, bones, "u32", 1) F(BodyDraw, key, "u32", 1) BODYFX(BodyDraw) F(BodyDraw, mid, "f32", 3) F(BodyDraw, radius, "f32", 1) shut(); open("prop", sizeof(PropDraw)); F(PropDraw, mesh, "i32", 1) F(PropDraw, m, "f32", 12) F(PropDraw, key, "u32", 1) BODYFX(PropDraw) shut(); open("bone", sizeof(BoneM)); F(BoneM, m, "f32", 12) shut(); open("ghost", sizeof(GhostDraw)); F(GhostDraw, body, "u32", 1) F(GhostDraw, life, "f32", 1) F(GhostDraw, glow, "f32", 1) F(GhostDraw, c, "u32", 1) F(GhostDraw, look, "u32", 1) shut();
		open("spark", sizeof(Spark)); F(Spark, p, "f32", 3) F(Spark, t0, "f32", 1) F(Spark, v, "f32", 3) F(Spark, life, "f32", 1) F(Spark, c0, "u32", 1) F(Spark, c1, "u32", 1) F(Spark, glow, "f32", 1) F(Spark, size, "f32", 1) F(Spark, grow, "f32", 1) F(Spark, drag, "f32", 1) F(Spark, grav, "f32", 1) F(Spark, spin, "f32", 1) F(Spark, kind, "u32", 1) F(Spark, stretch, "f32", 1) F(Spark, wind, "f32", 1) F(Spark, curl, "f32", 1) F(Spark, orbit, "f32", 1) F(Spark, floor, "f32", 1) shut();
		for (const char* n : {"born", "live"}) { open(n, sizeof(Shape)); F(Shape, p, "f32", 3) F(Shape, t0, "f32", 1) F(Shape, d, "f32", 3) F(Shape, life, "f32", 1) F(Shape, u, "f32", 3) F(Shape, spin, "f32", 1) F(Shape, s0, "f32", 1) F(Shape, s1, "f32", 1) F(Shape, w, "f32", 1) F(Shape, soft, "f32", 1) F(Shape, c0, "u32", 1) F(Shape, c1, "u32", 1) F(Shape, glow, "f32", 1) F(Shape, kind, "u32", 1) F(Shape, flags, "u32", 1) F(Shape, ease, "f32", 1) F(Shape, arg, "f32", 4) shut(); }
		open("strip", sizeof(StripDraw)); F(StripDraw, first, "u32", 1) F(StripDraw, count, "u32", 1) F(StripDraw, kind, "u32", 1) F(StripDraw, flags, "u32", 1) F(StripDraw, glow, "f32", 1) F(StripDraw, t, "f32", 1) F(StripDraw, arg, "f32", 2) shut(); open("stripV", sizeof(StripV)); F(StripV, a, "f32", 3) F(StripV, u, "f32", 1) F(StripV, b, "f32", 3) F(StripV, c, "u32", 1) shut();
		open("sign", sizeof(SignDraw)); F(SignDraw, p, "f32", 3) F(SignDraw, yaw, "f32", 1) F(SignDraw, r0, "f32", 1) F(SignDraw, r1, "f32", 1) F(SignDraw, half, "f32", 1) F(SignDraw, len, "f32", 1) F(SignDraw, fill, "f32", 1) F(SignDraw, fade, "f32", 1) F(SignDraw, c, "u32", 1) F(SignDraw, form, "u8", 1) F(SignDraw, heavy, "u8", 1) shut();
		open("lamp", sizeof(GlowLight)); F(GlowLight, p, "f32", 3) F(GlowLight, radius, "f32", 1) F(GlowLight, c, "f32", 3) F(GlowLight, power, "f32", 1) F(GlowLight, prio, "f32", 1) f("art", offsetof(GlowLight, pad), "f32", 1); shut(); open("push", sizeof(PushWave)); F(PushWave, p, "f32", 3) F(PushWave, t0, "f32", 1) F(PushWave, reach, "f32", 1) F(PushWave, power, "f32", 1) shut();
		open("mark", sizeof(MarkDraw)); F(MarkDraw, first, "u32", 1) F(MarkDraw, count, "u32", 1) F(MarkDraw, w, "f32", 1) F(MarkDraw, c, "u32", 1) shut(); open("markV", sizeof(V3)); f("p", 0, "f32", 3); shut();
		open("light", sizeof(LightHead)); shut(); open("lamprow", sizeof(LampTex)); shut(); open("roomrow", sizeof(RoomTex)); shut(); open("cell", 4); shut(); open("cellitem", 2); shut(); open("ambient", 4); shut(true); j += "],\"flat\":";
		open("flat", sizeof(FlatV)); F(FlatV, p, "f32", 3) F(FlatV, n, "i8", 4) F(FlatV, u, "f32", 2) F(FlatV, c, "u8", 4) F(FlatV, b, "u8", 4) F(FlatV, w, "u8", 4) shut(true); auto names = [&](const char* key, std::initializer_list<const char*> v) { j += ",\"" + std::string(key) + "\":["; for (const char* n : v) j += "\"" + std::string(n) + "\","; j.pop_back(); j += "]"; };
		j += ",\"mats\":["; for (size_t m = 0; m < size_t(Mat::Count); ++m) j += (m ? ",\"" : "\"") + std::string(matName(Mat(m))) + "\""; j += "],\"packs\":["; for (const std::string& p : fxPacks()) j += "\"" + p + "\","; j.back() = ']';
		names("motes", {"Soft", "Smoke", "Flame", "Dust", "Ember", "Streak", "Star", "Leaf", "Petal", "Feather", "Snow", "Ash", "Drop", "Shard", "Thread", "Rune", "Bubble", "Straw", "Moth", "Pollen", "Sand", "Ink", "Spray", "Mist"}); names("forms", {"Card", "Plane", "Beam", "Tube", "Dome", "Ball", "Cone", "Ring", "Wall", "Arc", "Decal", "Shard", "Slab"}); names("paints", {"Glow", "Flare", "Star", "RingSoft", "RingInk", "RingTear", "Slash", "SlashInk", "SlashWide", "Needle", "Shockwave", "Crack", "Scorch", "FrostPatch", "Puddle", "Vines", "Bolt", "BeamHot", "BeamWeave", "Flame", "SmokeColumn", "DustWall", "WindLines", "Runes", "WebPattern", "Shield", "Portal", "Petals", "Splash", "Rays", "Warp"}); names("signs", {"Disc", "Ring", "Sector", "Strip", "Safe", "Wave"});
#undef F
#undef FX
#undef BODYFX
		return j + "}"; }();
	return J;
}

void writeFrame(const Frame& f, const Stage& s, const std::string& info, std::vector<uint8_t>& o, bool meshes) {
	o.clear(); auto raw = [&](const void* p, size_t n) { const auto* b = static_cast<const uint8_t*>(p); o.insert(o.end(), b, b + n); while (o.size() % 4) o.push_back(0); }; auto u = [&](uint32_t x) { raw(&x, 4); }; auto chunk = [&](const char* tag, uint32_t a, uint32_t b, const void* p, size_t n) { raw(tag, 4); u(a); u(b); u(uint32_t(n)); raw(p, n); };
	raw("AEF1", 4); u(1); const std::string& L = frameLayout(); chunk("LAYO", 0, 0, L.data(), L.size()); chunk("INFO", 0, 0, info.data(), info.size()); chunk("HEAD", 0, 0, &f.head, sizeof f.head); for (size_t k = 0; k < size_t(FrameList::Count); ++k) chunk("LIST", uint32_t(k), f.list[k].stride, f.list[k].p, size_t(f.list[k].n) * f.list[k].stride); if (!meshes) return;
	auto flatOut = [&](const char* tag, size_t slot, size_t lod, const std::string& id, const std::string& skin, const FlatMesh& m, const std::vector<SkinBone>* bones) { std::string j = "{\"id\":\"" + id + "\",\"skin\":\"" + skin + "\",\"upTo\":" + std::to_string(std::min(m.upTo, 1e6f)) + ",\"nv\":" + std::to_string(m.v.size()) + ",\"ni\":" + std::to_string(m.i.size()) + ",\"parts\":["; for (const FlatPart& p : m.part) j += "[" + std::to_string(p.mat) + "," + std::to_string(p.first) + "," + std::to_string(p.count) + "," + std::to_string(p.look) + "],"; if (j.back() == ',') j.pop_back(); j += "],\"bones\":" + std::to_string(bones ? bones->size() : 0) + "}"; std::vector<uint8_t> keep; std::swap(keep, o); chunk("NAME", 0, 0, j.data(), j.size()); chunk("VERT", 0, sizeof(FlatV), m.v.data(), m.v.size() * sizeof(FlatV)); chunk("INDX", 0, 4, m.i.data(), m.i.size() * 4); std::swap(keep, o); chunk(tag, uint32_t(slot), uint32_t(lod), keep.data(), keep.size()); };
	std::vector<uint8_t> need(s.skins.size()), needP(s.propMeshes.size()); for (const BodyDraw& b : s.bodies) if (b.mesh >= 0) need[size_t(b.mesh)] = 1; for (const PropDraw& b : s.props) if (b.mesh >= 0) needP[size_t(b.mesh)] = 1; FlatMesh m;
	for (size_t k = 0; k < s.skins.size(); ++k) if (need[k] && s.skins[k].m) for (size_t l = 0; l < s.skins[k].m->lod.size(); ++l) { flat(*s.skins[k].m, l, m); flatOut("SKIN", k, l, s.skins[k].m->id, s.skins[k].m->skin, m, &s.skins[k].m->bones); }
	for (size_t k = 0; k < s.propMeshes.size(); ++k) if (needP[k] && s.propMeshes[k].m) for (size_t l = 0; l < s.propMeshes[k].m->lod.size(); ++l) { flat(*s.propMeshes[k].m, l, m); flatOut("PROP", k, l, s.propMeshes[k].m->id, s.propMeshes[k].m->skin, m, nullptr); }
	std::vector<uint8_t> used(f.geos.size()); const auto* gd = static_cast<const GeoDraw*>(f.list[size_t(FrameList::Geo)].p); for (uint32_t k = 0; k < f.list[size_t(FrameList::Geo)].n; ++k) used[gd[k].slot] = 1;
	FluxMesh x; for (size_t k = 0; k < f.geos.size(); ++k) if (used[k] && f.geos[k].g) { flat(*f.geos[k].g, x); std::string j = "{\"id\":\"" + f.geos[k].id + "\",\"rev\":" + std::to_string(f.geos[k].rev) + ",\"nv\":" + std::to_string(x.v.size()) + ",\"ni\":" + std::to_string(x.i.size()) + ",\"parts\":["; for (const FlatPart& p : x.part) j += "[" + std::to_string(p.mat) + "," + std::to_string(p.first) + "," + std::to_string(p.count) + ",0],"; if (j.back() == ',') j.pop_back(); j += "]}"; std::vector<uint8_t> keep; std::swap(keep, o); chunk("NAME", 0, 0, j.data(), j.size()); chunk("VERT", 0, sizeof(FluxV), x.v.data(), x.v.size() * sizeof(FluxV)); chunk("INDX", 0, 4, x.i.data(), x.i.size() * 4); std::swap(keep, o); chunk("GEOM", uint32_t(k), 0, keep.data(), keep.size()); }
}
} // namespace aether
