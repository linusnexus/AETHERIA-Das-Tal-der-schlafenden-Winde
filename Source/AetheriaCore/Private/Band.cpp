// Himmelsband: Verlauf, Weben, Umleiten, Schlitten. Tragfaehig ist nur, was sichtbar geschlossen ist.
#include "Aether/Band.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"

namespace aether {
using namespace layout;

void BandPath::make(int from, int to) {
	a = from; b = to; const BandPost P = bandPost(a, b), Q = bandPost(b, a); const V3 p0 = P.tip() - P.dir() * .3f, p3 = Q.tip() - Q.dir() * .3f; const float D = distXY(p0, p3), k = D * .28f; const V3 p1 = p0 + P.dir() * k, p2 = p3 + Q.dir() * k;
	auto bez = [&](float t) { const float u = 1 - t, s = std::sin(kPi * t); V3 q = p0 * (u * u * u) + p1 * (3 * u * u * t) + p2 * (3 * u * t * t) + p3 * (t * t * t); q.z += .012f * D * s * s; return q; }; // sanfte Woelbung, an den Enden flach
	const int N = 2000; std::vector<float> l(size_t(N + 1), 0); V3 o = p0; for (int i = 1; i <= N; ++i) { const V3 q = bez(float(i) / float(N)); l[size_t(i)] = l[size_t(i - 1)] + dist(o, q); o = q; } L = l.back(); const int n = int(std::round(L / 2.f)); ds = L / float(n); p.clear(); size_t j = 0;
	for (int i = 0; i <= n; ++i) { const float s = std::min(L, ds * float(i)); while (j + 2 < l.size() && l[j + 1] < s) ++j; const float t = sat((s - l[j]) / std::max(1e-5f, l[j + 1] - l[j])); p.push_back(bez((float(j) + t) / float(N))); }
}
V3 BandPath::at(float s) const { const float x = clampf(s / ds, 0, float(p.size() - 1)); const size_t i = std::min(size_t(x), p.size() - 2); const float t = x - float(i); return catmull(p[i ? i - 1 : 0], p[i], p[i + 1], p[std::min(i + 2, p.size() - 1)], t); }
V3 BandPath::dir(float s) const { return norm(at(std::min(L, s + .5f)) - at(std::max(0.f, s - .5f))); }
BandPath::Hit BandPath::near(V3 q) const {
	Hit h; const V2 e = p.back().xy() - p[0].xy(); const float c = sat(dot(q.xy() - p[0].xy(), e) / dot(e, e)); if (len(q.xy() - (p[0].xy() + e * c)) > 70) return h; // weit weg
	size_t b0 = 0; float bd = 1e18f; for (size_t i = 0; i < p.size(); i += 6) { const float d = len2(p[i] - q); if (d < bd) { bd = d; b0 = i; } } const size_t lo = b0 > 6 ? b0 - 6 : 0, hi = std::min(p.size() - 1, b0 + 6); for (size_t i = lo; i <= hi; ++i) { const float d = len2(p[i] - q); if (d < bd) { bd = d; b0 = i; } }
	float s = ds * float(b0); for (int k = 0; k < 3; ++k) s = clampf(s + dot(q - at(s), dir(s)), 0, L); const V3 o = at(s), r = right(s), d = q - o; h.s = s; h.side = dot(d, r); h.up = dot(d, norm(cross(r, dir(s)) * -1.f)); if (h.up * d.z < 0 && std::fabs(d.z) > .5f) h.up = -h.up; h.d = len(d); return h;
}
const BandPath& bandPath(int r) { static const std::vector<BandPath> all = [] { std::vector<BandPath> v(3); v[0].make(0, 1); v[1].make(0, 2); v[2].make(1, 2); return v; }(); return all[size_t(std::clamp(r, 0, 2))]; }
int bandRouteOf(int x, int y) { if (x > y) std::swap(x, y); return x < 0 || y > 2 || x == y ? -1 : x + y - 1; }
int bandShared(int r0, int r1) { const BandPath &p = bandPath(r0), &q = bandPath(r1); return p.a == q.a || p.a == q.b ? p.a : p.b; }
float bandGrow(float t, bool scene) { const BandTimes T = bandTimes(scene); if (t >= T.meet) return 1; const float x = sat((t - T.cast) / (T.meet - .16f - T.cast)); return x * x * (3 - 2 * x) * .992f; } // die letzte Luecke schliesst sich mit einem Ruck

// ------------------------------------------------------------------ Regeln
bool Game::bandCarries(int route) const { return route >= 0 && ((route == bandRoute() && band.t >= bandTimes(band.scene).carry) || (route == bandOld() && band.gone < 0)); }
Xf Game::sledPose() const { if (band.route < 0) return {}; const BandPath& P = bandPath(band.route); const V3 d = P.dir(band.sled), r = P.right(band.sled); return {P.at(band.sled) + r * kSledSide + V3{0, 0, .02f}, lookQuat(d)}; }
bool Game::bandBusy(int route) const { // Figuren oder Fracht auf dem Band?
	const BandPath& P = bandPath(route); auto on = [&](V3 p) { const BandPath::Hit h = P.near(p); return h.d < 6 && std::fabs(h.side) < P.half(h.s) + .4f && h.up > -.6f && h.up < 2.6f && h.s > .5f && h.s < P.L - .5f; };
	for (const Player& p : players) if (p.used && on(p.m.p)) return true; for (const Npc& n : npcs) if (on(n.m.p)) return true; return band.route == route;
}
bool Game::weaveBand(int pl, int from, int to) {
	const int r = bandRouteOf(from, to); if (r < 0 || pl < 0 || pl >= int(players.size())) return false; const V3 at = players[size_t(pl)].m.p; auto no = [&](const char* t) { emit(EvKind::Toast, pl, at, t); return false; }; if (const char* w = bandWhy(from, to)) return no(w);
	const int old = bandRoute(); f.set("band.alt", float(old + 1)); f.set("band", float(r + 1)); f.set("band.von", float(from)); band.scene = !f.has("himmelsband"); band.t = 0; band.who = pl; band.gone = -1; boxesDirty = true; players[size_t(pl)].m.yaw = bandPost(from, to).yaw;
	if (old >= 0) { const int turn = bandShared(old, r); if (band.route == old) { band.dir = bandPath(old).a == turn ? -1 : 1; band.wait = std::min(band.wait, 1.f); } if (bandBusy(old)) emit(EvKind::Toast, -1, at, "Auf dem alten Band ist noch jemand unterwegs. Es trägt, bis es leer ist."); }
	return true;
}
const char* Game::bandWhy(int from, int to) const {
	if (!f.has("glocke.1") || !f.has("glocke.2") || !f.has("glocke.3")) return "Das rote Band zuckt kurz. Erst wenn alle drei Glocken geläutet haben, finden die Fäden Halt.";
	if (bandRoute() == bandRouteOf(from, to)) return ""; // liegt schon hier
	if (band.t < bandTimes(band.scene).end) return "Die Fäden sind noch in Bewegung."; if (bandOld() >= 0) return "Das alte Band trägt noch jemanden. Warte, bis es leer ist."; return nullptr;
}
void Game::tickBand(float dt) {
	const float o = band.t; band.t = std::min(band.t + dt, 1e3f); const int r = bandRoute(), alt = bandOld(); if (r < 0) { band.route = -1; return; } const BandTimes T = bandTimes(band.scene); if (o < T.carry && band.t >= T.carry) boxesDirty = true; if (band.scene) for (int i = 0; i < 3; ++i) if (const float at = .45f + .27f * float(i); o < at && band.t >= at) ringBell((int(f.get("band.von")) + i) % 3); // die drei Glocken antworten nacheinander
	if (authority && o < T.meet && band.t >= T.meet && !f.has("himmelsband")) { f.set("himmelsband", 1); emit(EvKind::Step, -1, bandPath(r).at(bandPath(r).L * .5f), "Das Himmelsband", "Es trägt. Von hier führt ein Weg aus Licht über das ganze Tal."); }
	if (alt >= 0 && band.t >= T.carry) { if (band.gone < 0) { if (authority && !bandBusy(alt)) { band.gone = 0; boxesDirty = true; } } else { band.gone += dt; if (authority && band.gone > 1.8f) { f.set("band.alt", 0); band.gone = -1; } } }
	// Bandschlitten: traegt Handelsware von Turm zu Turm und wartet, wenn jemand im Weg steht
	if (!f.has("himmelsband") || band.t < T.end) return; if (band.route < 0) { band.route = r; band.sled = kSledStop; band.dir = 1; band.wait = 10; boxesDirty = true; }
	const BandPath& P = bandPath(band.route); const float lo = kSledStop, hi = P.L - kSledStop; const bool end = band.sled <= lo + .05f || band.sled >= hi - .05f; if (const Xf a0 = sledPose(); band.route != r && end) { const int here = band.sled < P.L * .5f ? P.a : P.b, turn = bandShared(band.route, r); if (here == turn) { band.route = r; const BandPath& N = bandPath(r); band.sled = N.a == turn ? kSledStop : N.L - kSledStop; band.dir = N.a == turn ? 1 : -1; band.wait = std::max(band.wait, 5.f); boxesDirty = true; emit(EvKind::Effect, -1, sledPose().p, "schlitten.wechsel", "", 0, a0.p); return; } }
	const Xf a = sledPose(); if (band.wait > 0) { band.wait -= dt; if (band.wait > 0) return; emit(EvKind::Sound, -1, a.p, "schlitten.los"); } if (!bandCarries(band.route)) { band.wait = 1; return; }
	float v = 8.5f * smooth(0, 14, band.sled - lo + 1.f) * smooth(0, 14, hi - band.sled + 1.f); for (const Player& p : players) if (p.used) { const V3 l = a.toLocal(p.m.p); const float ahead = l.x * float(band.dir); if (ahead > 1.15f && ahead < 7 && std::fabs(l.y) < .95f && std::fabs(l.z) < 1.8f) v *= smooth(1.6f, 6.f, ahead); }
	band.rolling = v > .2f; band.sled = clampf(band.sled + float(band.dir) * v * dt, lo, hi); if ((band.dir > 0 && band.sled >= hi - .02f) || (band.dir < 0 && band.sled <= lo + .02f)) { band.sled = band.dir > 0 ? hi : lo; const int tower = band.dir > 0 ? P.b : P.a; band.dir = -band.dir; band.wait = 16; band.rolling = false; emit(EvKind::Sound, -1, a.p, "schlitten.halt"); if (authority) { f.add("handel", 1); if (storeUsed(f) < storeCap(f)) f.add(tower == 1 ? "bretter" : tower == 2 ? "garn" : "flachs", 1); } boxesDirty = true; return; }
	const Xf b = sledPose(); for (Player& p : players) if (p.used) { const V3 l = a.toLocal(p.m.p); if (std::fabs(l.x) < 1.2f && std::fabs(l.y) < .65f && l.z > .1f && l.z < 1.8f) p.m.ride(a, b); } boxesDirty = true;
}
void Game::bandBoxes(std::vector<DynBox>& B) const {
	for (int r : {bandRoute(), bandOld()}) if (bandCarries(r)) { const BandPath& P = bandPath(r); const int n = int(std::ceil(P.L / 4.f)); for (int i = 0; i < n; ++i) { const float s0 = P.L * float(i) / float(n), s1 = P.L * float(i + 1) / float(n); const V3 a = P.at(s0), b = P.at(s1); DynBox x; x.q = lookQuat(b - a); x.h = {dist(a, b) * .5f + .06f, std::min(P.half(s0), P.half(s1)), .1f}; x.c = (a + b) * .5f - rot(x.q, V3{0, 0, .1f}); x.mat = uint8_t(Mat::Glow); x.flags = kTriThin | kTriNoClimb; B.push_back(x); } }
	if (band.route >= 0 && bandCarries(band.route) && f.has("himmelsband")) { const Xf g = sledPose(); DynBox x; x.c = g.at({0, 0, .16f}); x.h = {1.15f, .6f, .16f}; x.q = g.q; x.mat = uint8_t(Mat::Floor); x.flags = kTriThin | kTriNoClimb | kTriMoving; B.push_back(x); x.c = g.at({0, 0, .62f}); x.h = {.36f, .42f, .3f}; B.push_back(x); }
}

} // namespace aether
