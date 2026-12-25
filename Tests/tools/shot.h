// Ein Bild der laufenden Szene fuer den Vorschau-Renderer
#pragma once
#include "Aether/Show.h"
#include "Aether/Layout.h"
#include "Aether/Realm.h"
#include "Aether/Frame.h"
#include <cstdlib>
#include "dump.h"

// AETHER_AEF=<ordner>: dasselbe Bild auch fuer den neuen Zeichner, <id>_alt.aef mit Tieren und Huetern als Netz je Bild, <id>_neu.aef als Koerper mit Knochen
// Formen und Teilchen gehen im Spiel nur in dem Bild ueber die Leitung, in dem sie entstehen. Fuer ein Standbild muessen alle mit, die noch leben
struct Nachhall { std::vector<aether::Shape> form; std::vector<aether::Spark> funke;
	void merke(const aether::Stage& s) { const float jetzt = float(std::fmod(s.clock, 4096.0)); auto alt = [&](float t0, float life) { float t = jetzt - t0; if (t < -2048) t += 4096; return t > life; }; form.erase(std::remove_if(form.begin(), form.end(), [&](const aether::Shape& q) { return alt(q.t0, q.life * 1.5f); }), form.end()); funke.erase(std::remove_if(funke.begin(), funke.end(), [&](const aether::Spark& q) { return alt(q.t0, q.life); }), funke.end()); form.insert(form.end(), s.born.begin(), s.born.end()); funke.insert(funke.end(), s.sparks.begin(), s.sparks.end()); }
};
inline Nachhall& nachhall() { static Nachhall n; return n; }
inline void writeAef(aether::Game& g, aether::Show& s, int me, const std::string& dir, const std::string& id, const aether::CamState& c) {
	using namespace aether; const CamState was = s.cam.out; const bool st = s.staged; Options o; for (int neu = 0; neu < 2; ++neu) { s.staged = neu; s.closeUp(g, me, c.p); s.cam.out = c; s.stageTick(g, me, 0, o); s.stg.born = nachhall().form; s.stg.sparks = nachhall().funke; static Frame f; f.build(g, s, me, o, 0, 1280, 720); std::vector<uint8_t> b; writeFrame(f, s.stg, "{\"name\":\"" + id + "\"}", b); const std::string p = dir + "/" + id + (neu ? "_neu.aef" : "_alt.aef"); if (FILE* q = std::fopen(p.c_str(), "wb")) { std::fwrite(b.data(), 1, b.size(), q); std::fclose(q); } } s.staged = st; s.cam.out = was;
}
inline void writeShot(aether::Game& g, aether::Show& s, int me, const std::string& out, const std::string& id, const aether::V3* from = nullptr, const aether::V3* to = nullptr, float fov = 0) {
using namespace aether;
	Dump d(out + "/" + id); auto put = [&](const Geo& a, const Xf& x, const std::string& nm) { Geo q; q.id = nm; for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!a.m[m].empty()) q.m[m].append(a.m[m], x); d.geo(q); };
	for (size_t i = 0; i < s.pl.size(); ++i) if (g.players[i].used && !(int(i) == me && s.cam.hideLocal && !from)) { Geo a; s.pl[i].build(a); put(a, {s.pl[i].origin, {}}, "figur"); } for (size_t i = 0; i < s.np.size(); ++i) if (s.npVisible[i] && dist(g.npcs[i].m.p, s.cam.out.p) < 90) { Geo a; s.np[i].build(a); put(a, {s.np[i].origin, {}}, "figur"); }
	for (size_t i = 0; i < g.world.dyn.size(); ++i) if (s.dynOn[i]) put(g.world.dyn[i].geo, s.dynX[i], "teil"); for (const Part& p : s.parts) for (const Xf& x : p.at) put(p.geo, x, p.id); d.geo(s.canal); d.geo(s.night); d.geo(g.buildGeo); { Geo a; a.id = "fest"; s.fx.solids(g, a); d.geo(a); } CamState c = s.cam.out; if (from) { c.p = *from; c.q = lookQuat(*to - *from); c.fov = fov; } if (const char* dir = std::getenv("AETHER_AEF")) writeAef(g, s, me, dir, id, c); { Geo a; s.fx.build(g, s.pl, c, a); put(a, {s.fx.origin, {}}, "effekte"); }
	const Air air = airAt(c.p, g.sunDir(), g.hour, g.rain, g.cloud, g.eclipse(c.p)); const V3 t = c.p + rot(c.q, {8, 0, 0}); const Mover& m = g.players[size_t(me)].m; char b[900]; const float vf = 2 * std::atan(std::tan(rad(c.fov) * .5f) * 720.f / 1280.f) * 180.f / kPi;
	snprintf(b, sizeof b, "],\"shot\":{\"from\":[%g,%g,%g],\"to\":[%g,%g,%g],\"fov\":%g,\"hour\":%g,\"rain\":%g,\"wet\":%g,\"over\":%g,\"t\":%g,\"exp\":%g,\"push\":[%g,%g,%g,%g],\"body\":[%g,%g,%g],\"sunv\":[%g,%g,%g],\"under\":%g,\"dusk\":%g,\"world\":[%g,%g,%g,%g],\"sight\":[%g,%g,%g,%g],\"hide\":[\"dyn:\"", c.p.x, c.p.y, c.p.z, t.x, t.y, t.z, vf, g.hour, g.rain * (1 - air.heaven) * (1 - air.abyss), g.wet * (1 - air.heaven) * (1 - air.abyss), air.over, std::fmod(g.time, 3600.0), s.exposure, s.fx.push.x, s.fx.push.y, s.fx.push.z, s.fx.pushT, m.p.x, m.p.y, m.p.z, g.sunDir().x, g.sunDir().y, g.sunDir().z, s.under, g.eclipse(c.p), air.heaven, air.abyss, air.veil, g.skyOpen(), s.sight.x, s.sight.y, s.sight.z, from ? 0.f : s.sightR); d.js += b; { const CamState keep = s.cam.out; s.cam.out = c; auto hide = [&](const std::string& n) { if (!s.geoVisible(g, n)) d.js += ",\"" + n + "\""; }; for (const Geo& q : g.world.geos) hide(q.id); for (const Geo& q : g.world.chunks) hide(q.id); for (const Geo& q : g.world.protos) hide(q.id); for (const Sheet& q : g.world.sheets) hide(q.id); for (const char* n : {"wasser", "fall", "wolkenmeer"}) hide(n); s.cam.out = keep; } d.js += "],\"lights\":[";
	std::vector<Light> built(g.world.lights.begin() + ptrdiff_t(std::min(g.firstBuiltLight(), g.world.lights.size())), g.world.lights.end()); if (g.sun() > .25f) built.erase(std::remove_if(built.begin(), built.end(), [](const Light& l) { return l.nightOnly; }), built.end()); built.insert(built.end(), s.lights.begin(), s.lights.end()); // die Weltdatei kennt nur die urspruenglichen Laternen
	bool f = true; for (const Light& l : built) { snprintf(b, sizeof b, "%s[%g,%g,%g,%g,%g,%g,%g,%g,0]", f ? "" : ",", l.p.x, l.p.y, l.p.z, l.c.r, l.c.g, l.c.b, l.radius, l.power); d.js += b; f = false; } d.js += "]},\"lights\":["; d.finish(); printf("%s: %zu Dreiecke, %zu Teilchen, %zu Striche, Kamera (%.1f %.1f %.1f)\n", id.c_str(), d.tris, s.fx.ps.size(), s.fx.st.size(), c.p.x, c.p.y, c.p.z);
}
