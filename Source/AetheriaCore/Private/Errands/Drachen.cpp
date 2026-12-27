// Die Drachen ueber Siebenwimpel: sieben, sobald der Knoten geloest ist, der achte mit Flurins Bitte. Jeder haengt an seinem Mast und schwebt fuer sich.
#include "Aether/Errand.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Show.h"
#include "../Hamlets/Teile.h"
#include <cmath>

namespace aether {
constexpr float kGross = 2.1f; // sieben Meter vom Bart bis zum Schwanz
void Show::drachenBau() {
	drachenAb = int(parts.size()); for (int i = 0; i < 2; ++i) { Part p; p.id = i ? "drache.achter" : "drache.sieben"; Kit k(p.geo, {}, uint32_t(9101 + i)); k.collide = false; papierdrache(k, {}, 0, 3.f, i == 1); for (Mesh& m : p.geo.m) for (Vertex& q : m.v) q.p *= kGross; parts.push_back(std::move(p)); }
}
void Show::drachen(const Game& g) {
	if (drachenAb < 0) return; for (int i = 0; i < 2; ++i) parts[size_t(drachenAb + i)].at.clear(); static const Xf at = [] { for (size_t h = 0; h < hamlets().size(); ++h) if (std::string(hamlets()[h].id) == "siebenwimpel") return hamletPlan(h).at; return Xf{{0, 0, -1e6f}, {}}; }(); if (dist(cam.out.p, at.p) > 620) return; const bool sieben = g.f.has("boss.siebenschnur.siege"); bool acht = false; for (size_t e = 0; e < errands().size(); ++e) if (std::string(errands()[e].id) == "achter") acht = errandState(g.f, int(e)) > 3; if (!sieben && !acht) return;
	const V3 W = at.dir(norm(V3{.25f, 1, 0})), S{-W.y, W.x, 0}; const float t = float(std::fmod(g.time, 3600.0)), day = mix(.22f, 1.f, g.sun()); // gleiche Windrichtung wie die Wimpel an den Masten
	for (int i = 0; i < 8; ++i) { if (i < 7 ? !sieben : !acht) continue; const float a = float(i) * 1.7f; V3 kopf = i < 7 ? mastSpitze(i) : kAchterMast + V3{0, 0, kAchterHoch}; kopf = at.at(kopf); const float hoch = 13.f + 3.2f * std::sin(a * 2.3f) + (i == 7 ? 3.f : 0.f), weit = 9.f + 2.5f * std::cos(a * 1.9f);
		const V3 p = kopf + W * (weit + .9f * std::sin(t * .31f + a)) + S * (2.6f * std::sin(t * .23f + a * 2)) + V3{0, 0, hoch + 1.1f * std::sin(t * .41f + a * 3)}; const V3 vor = norm(W * -1.f + S * (.32f * std::cos(t * .23f + a * 2)) + V3{0, 0, .30f + .12f * std::sin(t * .53f + a)}); const Quat q = lookQuat(vor) * Quat::axis({1, 0, 0}, .22f * std::sin(t * .7f + a)); parts[size_t(drachenAb + (i == 7))].at.push_back({p, q}); // Kopf im Wind
		Mark m; const Col zinn = hex(0xc23b2a); m.c = {zinn.r * day, zinn.g * day, zinn.b * day, .95f}; m.w = .022f; const V3 e = p + rot(q, {.5f, 0, -.25f}); for (int j = 0; j <= 12; ++j) { const float u = float(j) / 12; m.pts.push_back(mix(kopf, e, u) - V3{0, 0, 1.3f * std::sin(kPi * u)}); } fx.marks.push_back(m);
		for (float s : {-1.f, 1.f}) { Mark b; const Col c = i == 7 ? hex(0xf0d48a) : s > 0 ? zinn : hex(0xf0e8d6); b.c = {c.r * day, c.g * day, c.b * day, .95f}; b.w = .13f; const V3 z = p + rot(q, {-3.1f, s * .12f, 0}); for (int j = 0; j <= 14; ++j) { const float u = float(j) / 14; b.pts.push_back(z + W * (5.2f * u) + S * (s * .3f * u + .55f * u * std::sin(t * 2.1f - u * 7 + a + s)) + V3{0, 0, -1.6f * u * u + .4f * u * std::sin(t * 1.7f - u * 6 + a)}); } fx.marks.push_back(b); } } // zwei Baender als Schwanz
}
} // namespace aether
