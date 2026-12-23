// Ein Bild der laufenden Szene fuer den Vorschau-Renderer
#pragma once
#include "Aether/Show.h"
#include "Aether/Layout.h"
#include "dump.h"

inline void writeShot(aether::Game& g, aether::Show& s, int me, const std::string& out, const std::string& id, const aether::V3* from = nullptr, const aether::V3* to = nullptr, float fov = 0) {
using namespace aether;
	Dump d(out + "/" + id); auto put = [&](const Geo& a, const Xf& x, const std::string& nm) { Geo q; q.id = nm; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!a.m[m].empty()) q.m[m].append(a.m[m], x); d.geo(q); };
	for (size_t i = 0; i < s.pl.size(); ++i) if (g.players[i].used && !(int(i) == me && s.cam.hideLocal && !from)) { Geo a; s.pl[i].build(a); put(a, {s.pl[i].origin, {}}, "figur"); } for (size_t i = 0; i < s.np.size(); ++i) if (s.npVisible[i] && dist(g.npcs[i].m.p, s.cam.out.p) < 90) { Geo a; s.np[i].build(a); put(a, {s.np[i].origin, {}}, "figur"); }
	for (size_t i = 0; i < g.world.dyn.size(); ++i) if (s.dynOn[i]) put(g.world.dyn[i].geo, s.dynX[i], "teil"); for (const Part& p : s.parts) for (const Xf& x : p.at) put(p.geo, x, p.id); d.geo(s.canal); d.geo(s.night); d.geo(g.buildGeo); { Geo a; a.id = "fest"; s.fx.solids(g, a); d.geo(a); } CamState c = s.cam.out; if (from) { c.p = *from; c.q = lookQuat(*to - *from); c.fov = fov; } { Geo a; s.fx.build(g, s.pl, c, a); put(a, {s.fx.origin, {}}, "effekte"); }
	const V3 t = c.p + rot(c.q, {8, 0, 0}); const Mover& m = g.players[size_t(me)].m; char b[900]; const float vf = 2 * std::atan(std::tan(rad(c.fov) * .5f) * 720.f / 1280.f) * 180.f / kPi;
	snprintf(b, sizeof b, "],\"shot\":{\"from\":[%g,%g,%g],\"to\":[%g,%g,%g],\"fov\":%g,\"hour\":%g,\"rain\":%g,\"wet\":%g,\"over\":%g,\"t\":%g,\"exp\":%g,\"push\":[%g,%g,%g,%g],\"body\":[%g,%g,%g],\"sunv\":[%g,%g,%g],\"under\":%g,\"sight\":[%g,%g,%g,%g],\"hide\":[\"dyn:\"%s],\"lights\":[", c.p.x, c.p.y, c.p.z, t.x, t.y, t.z, vf, g.hour, g.rain, g.wet, sat(g.rain * .9f + (g.cloud - .3f) * .45f), std::fmod(g.time, 3600.0), s.exposure, s.fx.push.x, s.fx.push.y, s.fx.push.z, s.fx.pushT, m.p.x, m.p.y, m.p.z, g.sunDir().x, g.sunDir().y, g.sunDir().z, s.under, s.sight.x, s.sight.y, s.sight.z, from ? 0.f : s.sightR, g.f.has("glocke.1") ? "" : ",\"kinderdrachen\""); d.js += b;
	std::vector<Light> built(g.world.lights.begin() + ptrdiff_t(std::min(g.firstBuiltLight(), g.world.lights.size())), g.world.lights.end()); if (g.sun() > .25f) built.erase(std::remove_if(built.begin(), built.end(), [](const Light& l) { return l.nightOnly; }), built.end()); built.insert(built.end(), s.lights.begin(), s.lights.end()); // die Weltdatei kennt nur die urspruenglichen Laternen
	bool f = true; for (const Light& l : built) { snprintf(b, sizeof b, "%s[%g,%g,%g,%g,%g,%g,%g,%g,0]", f ? "" : ",", l.p.x, l.p.y, l.p.z, l.c.r, l.c.g, l.c.b, l.radius, l.power); d.js += b; f = false; } d.js += "]},\"lights\":["; d.finish(); printf("%s: %zu Dreiecke, %zu Teilchen, %zu Striche, Kamera (%.1f %.1f %.1f)\n", id.c_str(), d.tris, s.fx.ps.size(), s.fx.st.size(), c.p.x, c.p.y, c.p.z);
}
