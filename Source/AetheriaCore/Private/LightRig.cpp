#include "Aether/Berg.h"
#include "Aether/LightRig.h"
#include "Aether/Grove.h"
#include "Aether/Realm.h"
#include "Aether/Show.h"
#include <chrono>

namespace aether {
namespace {
constexpr float kGain = 2.6f;                      // Staerke 1 im Kern, wie bisher im Zeichner
inline float seedOf(V3 p) { return hash2(int(std::lround(p.x * 20)), int(std::lround(p.y * 20)), uint32_t(int(std::lround(p.z * 20)) * 7919)); }
inline float wave(double t, float f, uint32_t s) { const double x = t * f; const int i = int(std::floor(x)); const float u = float(x - i), w = u * u * (3 - 2 * u); return mix(hash2(i, 0, s), hash2(i + 1, 0, s), w); } // 0..1
inline bool flame(V3 c) { return c.x > c.z * 1.6f && c.x > .5f; }
}
float lampOn(V3 p, float night) { const float at = .14f + .30f * seedOf(p); return smooth(at, at + .07f, night); }
float lampFlicker(V3 p, V3 c, double t) {
	const float s = seedOf(p); const uint32_t k = uint32_t(s * 65535) * 2654435761u; t = std::fmod(t, 3600.0);
	if (!flame(c)) return 1 + .045f * std::sin(float(std::fmod(t * (.5 + .5 * s), 6.283185307)) + s * 40); // Kristall: atmet
	const float slow = wave(t, 1.7f + s, k) - .5f, fast = wave(t, 8.5f + 3 * s, k + 1) - .5f, dip = smooth(.90f, 1.f, wave(t, .55f + .3f * s, k + 2)); return 1 + .10f * slow + .07f * fast - .16f * dip * (.6f + .8f * fast); // Flamme: zittert, duckt sich ab und zu
}

void LightRig::build(const Game& g, const Show& s, const ClusterView& v, const std::vector<GlowLight>& extra, float dt, bool cut) {
	const World& w = g.world; const bool first = !started; cut |= first; started = true; clock += dt; ++beat; dt = std::min(dt, .1f); const V3 eye = v.eye, sunDir = g.sunDir(); const Air air = airAt(eye, sunDir, g.hour, g.rain, g.cloud, g.eclipse(eye)); const float wantNight = std::max(air.night, air.abyss); nightNow = cut ? wantNight : nightNow + clampf(wantNight - nightNow, -.4f * dt, .4f * dt); /* airAt springt um 20.2 und 5.4 Uhr, die Lampen nicht */ const float night = nightNow; const double t = grain ? g.time : 0; const Realm here = realmAt(eye);
	rooms.sync(w, &g.buildGeo); if (first) rooms.work(w, eye, 1e6f, 1 << 20); /* einmal alle, rund 0.3 s; entfaellt mit Rooms::load */ else if (cut) rooms.work(w, eye, 45, 40); else if (beat % 2 == 0) rooms.work(w, eye, 1e6f, 1);
	auto put = [](LampTex& q, const Prism& W) { if (!W.any()) return; for (int i = 0; i < 8; ++i) q.side[i] = W.side[i]; q.cs = std::cos(W.yaw); q.sn = std::sin(W.yaw); q.lo = W.lo; q.hi = W.hi; q.src = {W.slope, W.up0, W.up1}; q.kind += 4; };
	auto near = [&](V3 p, float r) { const float d = std::max(1.f, dist(p, eye) - r); return r * r / (d * d); }; // Anteil am Bild, fuer die Auswahl
	const SkyTone& tone = s.stg.air; const float rain = g.rainAt(eye), dunst = (mix(.018f, .013f, air.abyss) /* unten haengen viele grosse Lichter: je Licht weniger, zusammen mehr */ + .036f * rain + .012f * air.over + .10f * tone.mist + .10f * air.veil) * mix(.8f, 1.f, night) * std::max(.3f, tone.haze), drin = std::min(1.f, .018f * mix(.8f, 1.f, night) / std::max(dunst, 1e-4f)); // drin: Nebel, Asche und Regen bleiben draussen, unter Dach ist die Luft klar
	cand.clear(); glow.assign(rooms.room.size(), {}); std::vector<std::pair<float, int>> lead(rooms.room.size(), {0.f, -1}); // je Raum: Licht aller Lampen und die staerkste
	for (size_t i = 0; i < w.lights.size(); ++i) {
		const Light& l = w.lights[i]; Rooms::Site& S = rooms.site[i]; const float d = dist(l.p, eye); if (S.state) S.shown = cut ? 1 : std::min(1.f, S.shown + dt * 1.5f); const float far = realmAt(l.p) == here ? smooth(900, 700, d) : smooth(260, 200, d); if (far <= 0) continue; float on = l.indoor ? bergInnen(l.p) ? 1.f : std::max(.42f, night) : l.nightOnly ? lampOn(l.p, night) * std::max(.55f, night) : 1; on *= groveLamp(l.p, g.skyOpen()) * far * S.shown; if (on < .004f) continue;
		Cand c; V3 hue{l.c.r, l.c.g, l.c.b}; const bool warm = flame(hue); c.site = int(i); c.t.p = l.p; c.t.radius = l.radius; const float beatNow = lampFlicker(l.p, hue, t); if (l.indoor) { c.t.bars = 15; on *= 1.25f; if (warm) hue = mix(hue, V3{.74f, .66f, .52f}, .20f); } /* im Zimmer enger und weniger orange: das Auge gewoehnt sich an die Flamme */ c.t.c = hue * (l.power * kGain * on * beatNow); const bool lantern = warm && (l.indoor || l.nightOnly) && l.radius < 12; c.t.body = lantern ? .07f : std::min(.6f, .05f * l.radius);
		if (lantern) { c.t.kind = float(LampKind::Cone); c.t.d = {0, 0, -1}; c.t.a = -.28f; c.t.b = .52f; c.t.rest = .34f; } c.t.halo = lantern ? 1.f : .55f;
		if (S.state) put(c.t, S.wall); else if (l.indoor || S.shown < 1) continue; // noch nicht vermessen: sie wartet auf ihre Waende
		if (l.indoor) c.t.halo *= drin;
		if (S.room >= 0) { const size_t r = size_t(S.room); glow[r] += c.t.c; const float p = l.power * l.radius; if (p > lead[r].first) lead[r] = {p, int(i)}; }
		c.v = std::max({c.t.c.x, c.t.c.y, c.t.c.z}) * near(l.p, l.radius); cand.push_back(c);
	}
	// Pilze, Kristalle, Runen: kleine Lichter ohne eigenen Leuchtkoerper
	if (glints.sync(w, &g.buildGeo)) cut |= first; for (size_t i = 0; i < glints.on.size(); ++i) if (!w.geos[i].m[size_t(Mat::Glow)].i.empty() || !w.geos[i].m[size_t(Mat::Crystal)].i.empty()) { const float want = s.geoVisible(g, w.geos[i].id) ? 1.f : 0.f; float& o = glints.on[i]; o = cut ? want : o + clampf(want - o, -dt * 2, dt * 2); }
	const float gloom = std::max(night, smooth(1.15f, 1.65f, ambient.lift(ambient.at(eye)))); // in der Hoehle leuchten Pilze auch am Tag
	glints.near(eye, 64, [&](const Glint& q) { const float o = (q.geo < 0 ? 1.f : glints.on[size_t(q.geo)]) * mix(q.day, 1.f, gloom) * smooth(64, 42, dist(q.p, eye)); if (o < .02f) return; Cand c; c.t.p = q.p; c.t.radius = q.r; c.t.c = q.c * (o * lampFlicker(q.p, {0, 0, 1}, t)); c.t.body = .30f; c.t.halo = .20f; if (q.flat > .02f) { c.t.kind = float(LampKind::Cone); c.t.d = q.n; c.t.a = .02f; c.t.b = .75f; c.t.rest = 1 - q.flat; } if (const int room = rooms.at(q.p, .02f); room >= 0) put(c.t, rooms.room[size_t(room)].from(q.p)); c.v = std::max({c.t.c.x, c.t.c.y, c.t.c.z}) * near(q.p, q.r); const float seenK = smooth(.0006f, .0020f, c.v); if (seenK <= 0) return; c.t.c = c.t.c * seenK; c.v *= seenK; cand.push_back(c); }); // fern lohnen sie nicht
	// Fensterschein: die staerkste Lampe des Raums wirft das Fenster als helles Feld nach draussen, der Rest streut an der Scheibe
	const float dark = smooth(.12f, .62f, night); if (dark > .01f) for (size_t r = 0; r < rooms.room.size(); ++r) if (const float off = smooth(190, 140, dist(rooms.room[r].p, eye)); lead[r].second >= 0 && off > 0) for (int id : rooms.glass[r]) {
		const Pane& P = rooms.pane[size_t(id)]; const Light& l = w.lights[size_t(lead[r].second)]; const V3 src = l.p; const float far = dist(src, P.mid), back = dot(P.mid - src, P.out); if (back < .25f || rooms.at(P.mid + P.out * 1.f, -.1f) >= 0) continue; Cand c; c.t.kind = float(LampKind::Pane); c.t.p = P.mid; c.t.d = P.out; c.t.a = P.hw; c.t.b = P.hh; c.t.src = src; c.t.radius = 7.f + 3.f * std::min(1.f, P.hw * P.hh * 2); c.t.body = .10f; c.t.rest = .30f; c.t.halo = .55f; c.t.bars = 2 + 8 * 2;
		c.t.c = glow[r] * (off * dark * 2.1f / (1 + .10f * far * far) * std::min(1.4f, 1.6f * std::sqrt(P.hw * P.hh))); c.v = std::max({c.t.c.x, c.t.c.y, c.t.c.z}) * near(P.mid, c.t.radius) * .7f; if (c.v > 1e-6f) cand.push_back(c); }
	// Am Tag umgekehrt: jede Scheibe gibt Himmelslicht ins Zimmer, weich wie ein grosses Fenster eben ist (die Quelle draussen legt lampen.glsl fest)
	const float bright = 1 - smooth(.10f, .55f, night); if (bright > .01f) for (size_t r = 0; r < rooms.room.size(); ++r) if (const float off = smooth(46, 34, dist(rooms.room[r].p, eye)); off > 0) for (int id : rooms.glass[r]) {
		const Pane& P = rooms.pane[size_t(id)]; if (rooms.at(P.mid + P.out * 1.f, -.1f) >= 0) continue; const V3 sky = ambient.at(P.mid + P.out * 2.4f).at(norm(P.out + V3{0, 0, .7f})); Prism W = rooms.room[r].from(P.mid); for (float& q : W.side) q += .22f; /* die Leibung gehoert dazu */
		Cand c; c.t.kind = float(LampKind::Pane); c.t.p = P.mid; c.t.d = -P.out; c.t.a = P.hw; c.t.b = P.hh; c.t.radius = 6.5f + 2.5f * std::min(1.f, P.hw * P.hh * 2); c.t.body = 1.1f; c.t.rest = .50f; c.t.halo = .30f; c.t.bars = 2 + 8 * 2; put(c.t, W); c.t.c = sky * (5.8f * bright * off * clampf(2 * std::sqrt(P.hw * P.hh), .5f, 1.35f)); c.v = std::max({c.t.c.x, c.t.c.y, c.t.c.z}) * near(P.mid, c.t.radius) * .7f; if (c.v > 1e-6f) cand.push_back(c); }
	// Nur dieses Bild: Effekte, Figuren, Hueter. Was ploetzlich fehlt, klingt in einer Zehntelsekunde aus
	for (Echo& e : echo) e.seen = false; auto live = [&](V3 p, float r, V3 c, float pow, float prio) { if (pow < .01f || r < .05f) return; LampTex q; q.p = p; q.radius = r; q.c = c * (pow * kGain); q.body = std::min(.5f, .045f * r); q.halo = .22f; q.bars = 4.5f; /* faellt langsamer ab: ein Schlag erhellt den Boden weit herum */ if (const int room = rooms.at(p, .02f); room >= 0) put(q, rooms.room[size_t(room)].from(p)); float best = 2.2f; Echo* hit = nullptr; for (Echo& e : echo) if (!e.seen && std::fabs(e.t.radius - r) < .6f + .2f * r) if (const float d = dist(e.t.p, p); d < best) { best = d; hit = &e; } if (!hit) { echo.push_back({}); hit = &echo.back(); } hit->t = q; hit->k = 1; hit->seen = true; Cand x; x.frei = true; x.t = q; x.v = std::max({q.c.x, q.c.y, q.c.z}) * near(p, r) * (1 + prio); cand.push_back(x); };
	for (const Light& l : s.lights) live(l.p, l.radius, {l.c.r, l.c.g, l.c.b}, l.power, 2); for (const GlowLight& l : extra) live(l.p, l.radius, l.c, l.power, 2 + l.prio);
	if (cut) echo.clear(); for (Echo& e : echo) if (!e.seen) { e.k *= std::exp(-dt * 14); Cand x; x.frei = true; x.t = e.t; x.t.c = x.t.c * e.k; x.v = std::max({x.t.c.x, x.t.c.y, x.t.c.z}) * near(x.t.p, x.t.radius) * 3; if (e.k > .03f) cand.push_back(x); } echo.erase(std::remove_if(echo.begin(), echo.end(), [](const Echo& e) { return !e.seen && e.k <= .03f; }), echo.end());
	if (s.zug.kopf().rest < 1) { for (Cand& c : cand) if (const float k = c.frei ? 1.f : s.zug.an(c.t.p); k != 1) { c.t.c = c.t.c * k; c.v *= k; } } // Hochlaub loescht seine Lichter
	// Die wichtigsten 512; wer knapp vor der Grenze steht, ist schon verblasst
	order.resize(cand.size()); for (uint32_t i = 0; i < order.size(); ++i) order[i] = i; std::sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return cand[a].v > cand[b].v; }); const float edge = order.size() > Cluster::Lamps ? cand[order[Cluster::Lamps]].v : 0; if (order.size() > Cluster::Lamps) order.resize(Cluster::Lamps);
	lamp.clear(); balls.clear(); for (uint32_t i : order) { LampTex q = cand[i].t; if (edge > 0) q.c = q.c * sat((cand[i].v / edge - 1) / .5f); lamp.push_back(q); float r = q.radius; V3 p = q.p; if (int(q.kind) % 4 == int(LampKind::Pane)) { p += q.d * (r * .42f); r *= .92f; } balls.push_back({p, r, q.c}); } for (size_t i = 0; i < lamp.size(); ++i) if (const LampTex& q = lamp[i]; q.kind > 3.5f) { balls[i].wall = q.side; balls[i].roof = &q.src.x; balls[i].from = q.p; }
	// Streulicht: feste Lampen ruhig (ohne Flackern waere es genauer, die Traegheit der Zellen glaettet es)
	std::vector<AmbientLamp> al; al.reserve(256); for (const Cand& c : cand) if (int(c.t.kind) % 4 != int(LampKind::Pane) && dist(c.t.p, eye) < 110) al.push_back({c.t.p, c.t.radius, c.t.c, c.site >= 0 && rooms.site[size_t(c.site)].state ? &rooms.site[size_t(c.site)].wall : nullptr, c.t.bars});
	AmbientSky sky = ambientSky(air, sunDir); if (sky.deep > .5f) { const auto ton = [&](V3 o, V3 u) { sky.zenith = o; sky.under = u; sky.side = (o + u) * .5f; }; if (eye.z < -900) ton({.092f, .092f, .104f}, {.050f, .047f, .045f}); else if (eye.y > 450) ton({.108f, .098f, .086f}, {.062f, .050f, .036f}); /* Tintenarchiv */ else if (eye.x > 425) ton({.046f, .098f, .134f}, {.026f, .054f, .064f}); else if (eye.x < -128) ton({.112f, .092f, .068f}, {.058f, .044f, .030f}); } // Orte hinter den Portalen, gleich wie in luft.js
 ambient.build(w, rooms.bins ? *rooms.bins : rooms.near8(), rooms, eye, sky, al, dt, cut);
	// Raeume in der Naehe
	std::vector<std::pair<float, int>> nr; for (size_t r = 0; r < rooms.room.size(); ++r) if (const float d = dist(rooms.room[r].p, eye); d < 90) nr.push_back({d, int(r)}); std::sort(nr.begin(), nr.end()); if (nr.size() > Cluster::Rooms) nr.resize(Cluster::Rooms); roomTex.clear(); rballs.clear();
	for (const auto& [d, r] : nr) { const Prism& P = rooms.room[size_t(r)]; const Ambient::RoomGlow& G = ambient.room[size_t(r)]; RoomTex q; q.p = P.p; q.cs = std::cos(P.yaw); q.sn = std::sin(P.yaw); q.lo = P.lo; q.hi = P.hi; for (int i = 0; i < 8; ++i) q.side[i] = P.side[i]; q.slope[0] = P.slope; q.slope[1] = P.up0; q.slope[2] = P.up1; q.soft = smooth(90, 70, d); const float up = ambient.lift(G.now); for (int i = 0; i < 6; ++i) { float* c = q.light(i); c[0] = G.now.c[i].x * up; c[1] = G.now.c[i].y * up; c[2] = G.now.c[i].z * up; c[3] = G.ao; } roomTex.push_back(q); const V3 h = P.half(); rballs.push_back({P.mid(), len(h) + .4f, {}}); } for (size_t i = 0; i < roomTex.size(); ++i) { rballs[i].wall = roomTex[i].side; rballs[i].roof = roomTex[i].slope; rballs[i].from = roomTex[i].p; }
	grid.build(v, balls, rballs);
	LightHead& H = head; H = {}; H.eye = eye; H.fw = v.fw(); H.rt = v.rt() * (1 / v.tx()); H.up = v.up() * (1 / v.ty()); H.lamps = float(lamp.size()); H.rooms = float(roomTex.size()); H.nearest = Cluster::Near; H.zk = float(Cluster::Z - 1) / std::log(Cluster::Far / Cluster::Near);
	H.gridMid = ambient.mid(); H.gridHalf = {Ambient::NX * Ambient::Cell * .5f, Ambient::NX * Ambient::Cell * .5f, Ambient::NZ * Ambient::Cell * .5f}; H.gridOn = 1 + bergAnteil(v.eye); H.cell = Ambient::Cell; for (int i = 0; i < 6; ++i) { H.open[i][0] = ambient.open.c[i].x; H.open[i][1] = ambient.open.c[i].y; H.open[i][2] = ambient.open.c[i].z; H.open[i][3] = 0; }
	// Lichthoefe: die Luft im Tal ist fast klar, Regen, Bodennebel und die Tiefe machen sie sichtbar
	H.rain = rain; H.night = night; H.time = float(std::fmod(g.time, 3600.0)); H.haze = dunst; H.floorZ = tone.mistTop;
}
} // namespace aether
