// Nachklaenge in Bild und Klang: Figuren aus Licht, der Faden, die Finsternis und der Schnitt, Fadensteine und Reise. Regeln in Tale.cpp.
#include "Aether/Tale.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Layout.h"
#include "Aether/Show.h"
#include "Aether/Story.h"
#include <algorithm>

namespace aether {
using namespace layout;
static const V3 kUp{0, 0, 1};
static const Col kGoldT = hex(0xffd68a), kViolT = hex(0xa982ff), kPearl = hex(0xffe9d2), kHellT = hex(0xfff6e4), kZinn = hex(0xc8402c);
static Col al(Col c, float a) { c.a = a; return c; }
static Col kinCol(Kin3 k) { return k == Kin3::Sunna ? kGoldT : k == Kin3::Toras ? kViolT : k == Kin3::Ylva ? kPearl : hex(0xffc7b0); }
static V3 knotAt(int i) { return tales()[size_t(i)].at + kUp * 1.45f; }

Look taleLook(Kin3 k, Age a) {
	Look l; l.seed = 900 + uint32_t(k) * 10 + uint32_t(a); l.scarfOn = false; l.glider = false;
	if (k == Kin3::Ylva) { l.h = .98f; l.style = a == Age::Kid ? HairStyle::Braids : HairStyle::Bun; l.hair = a == Age::Old ? hex(0xe2ddd4) : hex(0x5a382c); l.coat = hex(0xa5784f); l.lining = hex(0x6d4a38); l.shirt = hex(0xf0e6d2); l.pants = hex(0x55606c); l.skirt = 1; l.skirtLen = .74f; l.apron = true; l.collar = false; l.trim = hex(0xe0b257); l.iris = 1; }
	else if (k == Kin3::Sunna) { l.h = 1.0f; l.style = a == Age::Kid ? HairStyle::Messy : HairStyle::Ponytail; l.hair = hex(0xe9c477); l.coat = hex(0xe8dcc0); l.lining = hex(0xd8a84e); l.shirt = hex(0xfaf3e2); l.pants = hex(0xb8a688); l.skirt = 1; l.skirtLen = .82f; l.cape = a != Age::Kid; l.collar = false; l.trim = hex(0xf0c25a); l.iris = 3; }
	else if (k == Kin3::Toras) { l.h = 1.05f; l.style = a == Age::Kid ? HairStyle::Swept : HairStyle::Short; l.hair = hex(0x2a2436); l.coat = hex(0x4a3f6e); l.lining = hex(0x7a5cb0); l.shirt = hex(0xc9c2dc); l.pants = hex(0x36324a); l.skirt = 0; l.cape = a != Age::Kid; l.trim = hex(0xa982ff); l.iris = 0; l.brow = 1; }
	else { l.style = HairStyle::Braids; l.hair = hex(0x7a4a34); l.coat = hex(0x8f6f5a); l.shirt = hex(0xf0e6d2); l.skirt = 1; l.skirtLen = .42f; l.collar = false; l.iris = 1; }
	if (a == Age::Kid) { l.h *= .76f; l.head = 1.23f; l.leg = .93f; } if (a == Age::Old) { l.h = .92f; l.leg = .96f; } return l;
}

bool Vfx::taleEffect(const Game& g, const GameEvent& e) {
	(void)g; if (e.a == "nachklang") { const V3 p = e.p + kUp * 1.45f; flare(p, 2.6f, .8f, kHellT, 0); for (int i = 0; i < 3; ++i) lring(e.p + kUp * .06f, kUp, .3f, 2.6f + 1.6f * float(i), .07f, 1.4f + .5f * float(i), al(i == 0 ? kGoldT : i == 1 ? kPearl : kViolT, .8f)); sparks(p, kUp * .8f, 40, 1.8f, 2.6f, al(kGoldT, 1), .026f); return true; }
	if (e.a == "nachklang.aus") { sparks(e.p + kUp, kUp * 1.2f, 30, 1.6f, 1.8f, al(kPearl, 1), .022f); return true; }
	if (e.a == "faden.reise") for (const V3& p : {e.d, e.p}) { const Col c = kGoldT; flare(p + kUp, 3.2f, .6f, kHellT, 0); beam(p, 12, 1.0f, 1.2f, al(c, .8f)); for (int i = 0; i < 2; ++i) lring(p + kUp * .1f, kUp, .3f, 2.4f + 1.5f * float(i), .09f, 1.f, al(i ? kViolT : c, .9f)); sparks(p + kUp, kUp * 3, 40, 1.2f, 1.6f, al(kHellT, 1), .028f); }
	return e.a == "faden.reise";
}
static void hang(std::vector<V3>& o, V3 a, V3 b, float sag, int n = 14) { for (int i = 0; i <= n; ++i) { const float t = float(i) / float(n); o.push_back(mix(a, b, t) - kUp * (sag * 4 * t * (1 - t))); } }

void Vfx::tale(const Game& g, V3 cam, float dt) {
	const float D = density * (reduced ? .5f : 1.f), t = float(std::fmod(g.time, 3600.0)); const int e = int(g.f.get("faden.ende"));
	// Knoten aus Licht: drei Schlingen, die langsam umeinander kreisen
	if (g.f.has("faden") && g.tale.scene < 0) for (int i = 0; i < kTales; ++i) { if (!taleOpen(g.f, i) || dist(cam, knotAt(i)) > 90) continue; const bool old = g.f.has("nk." + std::to_string(i)) && !(i == 0 && g.taleChoice()); if (old && dist(cam, knotAt(i)) > 14) continue; const V3 c = knotAt(i) + kUp * (.06f * std::sin(t * 1.3f)); const float k = old ? .35f : i == 4 && !reduced ? .75f + .25f * std::sin(t * 7.f) * std::sin(t * 3.1f) : 1.f, R = old ? .13f : .34f;
		for (int j = 0; j < 3; ++j) { Mark m; m.c = al(j == 0 ? kGoldT : j == 1 ? kPearl : kViolT, .9f * k); m.w = old ? .006f : .020f; const Quat q = Quat::axis(norm(V3{std::cos(float(j) * 2.1f), std::sin(float(j) * 2.1f), .4f}), t * (.5f + .13f * float(j)) + float(j)); for (int n = 0; n <= 32; ++n) { const float a = kTau * float(n) / 32, r = R * (1 + .32f * std::cos(3 * a)); m.pts.push_back(c + rot(q, V3{std::cos(2 * a) * r, std::sin(2 * a) * r, R * .5f * std::sin(3 * a)})); } marks.push_back(m); }
		lights.push_back({c, kGoldT, old ? 2.f : 5.f, .8f * k, false}); if (!old && rng.f() < 7 * D * dt) { Particle& q = add(Fx::Halo, c + V3{rng.range(-.5f, .5f), rng.range(-.5f, .5f), rng.range(-.7f, .3f)}, kUp * rng.range(.08f, .25f), rng.range(1.2f, 2.6f), rng.range(.012f, .026f), rng.f() < .5f ? kGoldT : kViolT); q.drag = .3f; q.spin = 2; } }
	// Der geknuepfte Faden: eine feine Linie von der Tiefe durchs Tal bis in den Himmel, Licht wandert darin
	auto thread = [&](V3 a, V3 b, float grow, Col ca, Col cb) { const float L = dist(a, b); const int n = 24; for (int j = 0; j < 2; ++j) { Mark m; m.c = al(j ? cb : ca, .85f); for (int i = 0; i <= n; ++i) { const float s = float(i) / float(n) * grow, w = .05f + .25f * smooth(0, .2f, s) * smooth(1, .8f, s); const float an = s * L * .16f + t * .8f + kPi * float(j); m.pts.push_back(mix(a, b, s) + V3{std::cos(an) * w, std::sin(an) * w, 0}); } const float d = dist(cam, mix(a, b, sat(dot(cam - a, b - a) / (L * L)))); m.w = clampf(d * .0016f, .010f, .24f); marks.push_back(m); }
		if (rng.f() < 8 * D * dt) { const float s = rng.f() * grow; const V3 p = mix(a, b, s); if (dist(p, cam) < 160) { Particle& q = add(Fx::Halo, p, norm(b - a) * rng.range(3.f, 9.f), rng.range(1.4f, 3.f), clampf(dist(p, cam) * .004f, .03f, .4f), rng.f() < .5f ? ca : cb); q.drag = 0; } } };
	const bool tie = g.tale.scene == kTaleKnot; if (e == 1 || (tie && g.tale.t > kTaleTurn)) { const float gr = e == 1 ? 1.f : smooth(kTaleTurn, kTaleTurn + 7, g.tale.t); const V3 top = threadStone(0) + kUp * 1.9f, mid = threadStone(1) + kUp * 1.9f, low = threadStone(2) + kUp * 1.9f; const Realm r = realmAt(cam); if (r != Realm::Deep) thread(mid, top, gr, kGoldT, kHellT); if (r == Realm::Deep) thread(low, V3{kChasm.x, kChasm.y, -330}, gr, kViolT, kPearl); if (r == Realm::Valley) thread(mid, mid - kUp * 2.6f, gr, kViolT, kPearl); }
	if (e == 1) for (int i = 0; i < 3; ++i) { V3 p = threadStone(i); if (dist(p, cam) < 30 && rng.f() < 6 * D * dt) { const float a = rng.range(0, kTau); Particle& q = add(Fx::Halo, p + V3{std::cos(a) * .8f, std::sin(a) * .8f, rng.range(.2f, 1.f)}, kUp * rng.range(.3f, .7f), rng.range(1.2f, 2.2f), rng.range(.014f, .03f), i == 2 ? kViolT : kGoldT); q.drag = .2f; q.spin = 2; } }
	if (g.tale.scene < 0) return; const TaleScene& s = tales()[size_t(g.tale.scene)]; if (dist(cam, s.at) > 60) return; const float T = g.tale.t;
	// Staub der Erinnerung haengt um die Szene
	if (rng.f() < 16 * D * dt) { const float a = rng.range(0, kTau), r = 3.6f * std::sqrt(rng.f()); Particle& q = add(Fx::Halo, s.at + V3{std::cos(a) * r, std::sin(a) * r, rng.range(.1f, 2.2f)}, V3{rng.range(-.08f, .08f), rng.range(-.08f, .08f), rng.range(.02f, .14f)}, rng.range(2.f, 4.f), rng.range(.008f, .020f), rng.f() < .6f ? kPearl : kGoldT); q.drag = .1f; q.spin = 1.5f; }
	lights.push_back({s.at + kUp * 1.9f, kPearl, 6.f, .55f * smooth(0, 1.5f, T) * smooth(s.end, s.end - 2, T), false});
	auto at = [&](float x) { return T >= x && T - dt < x; };
	if (g.tale.scene == 4) { const V3 c = s.at + yawDir(.45f) * .55f + kUp * 1.25f; if (T > 1.5f) { const float in = smooth(1.5f, 4.5f, T), gone = T > kTaleCut ? (T - kTaleCut) * (T - kTaleCut) * 9.f : 0.f; for (int j = 0; j < 2; ++j) { const float dir = j ? -1.f : 1.f, z0 = dir * gone; if (std::fabs(z0) > 90) continue; const Col cc = j ? kViolT : kGoldT; Mark m; m.c = al(cc, .95f); m.w = .018f; const float L = (j ? 1.9f : 70.f) * in; for (int i = 0; i <= 18; ++i) { const float u = float(i) / 18; const V3 q = c + kUp * (z0 + dir * L * u) + V3{std::sin(t * 6 + u * 14), std::cos(t * 5 + u * 11), 0} * (.02f + (gone > 0 ? .25f * (1 - u) : 0.f)); if (j && q.z < s.at.z - .4f) break; m.pts.push_back(q); } if (m.pts.size() > 1) marks.push_back(m); } }
		if (at(kTaleCut)) { flare(c, 3.2f, .5f, kHellT, 0); flare(c, 2.4f, 1.1f, kViolT, .7f); glint(c, kHellT, 20, 3.2f, .8f); for (int k = 0; k < 4; ++k) lring(c, k % 2 ? kUp : norm(V3{.5f, .8f, .3f}), .3f, 6.f + 9.f * float(k), .26f - .04f * float(k), 1.f + .5f * float(k), al(k % 2 ? kViolT : kGoldT, .95f)); for (int k = 0; k < 2; ++k) sparks(c, kUp * (k ? -5.f : 9.f), 60, 2.4f, 2.6f, al(k ? kViolT : kGoldT, 1), .034f); push = s.at; pushT = 0; } }
	if (g.tale.scene == 3 && at(kTaleCrown)) { const V3 c = talePose(g.world, 3, 0, T).p + kUp * 1.9f; flare(c, 1.6f, .7f, kViolT, 0); for (int k = 0; k < 2; ++k) lring(c - kUp * 1.8f, kUp, .4f, 3.f + 3.f * float(k), .10f, 1.3f + .5f * float(k), al(kViolT, .9f)); puffs(c - kUp * 1.7f, kUp * .5f, 14, 1.3f, .5f, 2.6f, al(hex(0x3a2a5c), .6f), .1f); }
	if (g.tale.scene >= kTaleKnot && at(kTaleTurn)) { const V3 c = s.at + kUp * 1.3f; flare(c, 1.1f, .8f, kHellT, 0); glint(c, kGoldT, 6, 1.4f, 1.2f); for (int k = 0; k < 3; ++k) lring(s.at + kUp * .08f, kUp, .3f, 1.1f + .6f * float(k), .06f, 1.2f + .4f * float(k), al(k == 1 ? kPearl : k ? kViolT : kGoldT, .9f)); sparks(c, kUp * 2.4f, 70, 2.f, 2.8f, al(kGoldT, 1), .03f); push = s.at; pushT = 0; }
	if (g.tale.scene == kTaleOpen && T > kTaleTurn && rng.f() < 40 * D * dt * smooth(kTaleTurn + 14, kTaleTurn, T)) { const float a = rng.range(0, kTau), r = rng.range(1.f, 3.4f); const V3 p = s.at + V3{std::cos(a) * r, std::sin(a) * r, rng.range(.2f, 1.6f)}; Particle& q = add(Fx::Leaf, p, V3{-std::sin(a), std::cos(a), .5f} * 2.2f, rng.range(1.2f, 2.4f), rng.range(.04f, .08f), rng.f() < .5f ? kPearl : kGoldT); q.drag = .4f; q.spin = 5; }
}

void Show::tale(const Game& g, float dt) {
	fx.shades.clear(); const TaleState& S = g.tale; const float o_ = echoT; if (S.scene < 0) { if (echoOf >= 0) { echoOf = -1; echo.clear(); echoM.clear(); } return; } const TaleScene& s = tales()[size_t(S.scene)]; const float T = S.t;
	if (dist(cam.out.p, s.at) > 60) { echoOf = -1; return; } if (echoOf != S.scene || T + .5f < o_) { echoOf = S.scene; echo.clear(); echoM.clear(); for (const TaleActor& A : s.actors) { echo.emplace_back(taleLook(A.who, A.age)); echoM.emplace_back(); } if (T < 1) cue("nachklang", s.at + kUp, .9f); }
	echoT = T; auto at = [&](float x) { return T >= x && o_ < x && T - o_ < 1; }; std::vector<V3> grip[2];
	for (size_t i = 0; i < s.actors.size() && i < echo.size(); ++i) { const TaleActor& A = s.actors[i]; const TalePose p = talePose(g.world, S.scene, int(i), T); Mover& m = echoM[i]; m.p = p.p; m.yaw = p.yaw; m.v = yawDir(p.yaw) * p.speed; m.mode = Move::Ground; m.groundZ = p.p.z; m.groundN = kUp; m.airTime = 0; m.modeTime += dt; Figure& f = echo[i];
		FigureInput in = input(g, m, 1); in.wind = {}; in.wet = 0; in.act = p.speed > .05f ? Act::Stand : p.act; in.seated = in.act != Act::Stand; in.talking = p.talks; const TaleLine* l = taleLine(S.scene, T); in.emote = p.talks ? .25f : 0.f; in.cycle = T * .1f + float(i);
		if (l && !p.talks && p.speed < .05f && p.act != Act::Look) for (size_t j = 0; j < s.actors.size(); ++j) if (j != i && s.actors[j].who == l->who && !l->far) { in.looking = true; in.listening = true; in.lookAt = talePose(g.world, S.scene, int(j), T).p + kUp * (1.5f * echo[j].look.h); }
		if (S.scene == 4 && T > 4 && T < 24) { in.looking = true; in.lookAt = p.p + yawDir(p.yaw) * 3.f + kUp * (l && l->who == Kin3::Toras ? -.8f : 5.f); } if (S.scene == 1 && A.who == Kin3::Ylva) in.kite = p.speed < .05f; if (S.scene == 1 && p.speed < .05f && !p.talks && !in.listening) { in.looking = true; in.lookAt = s.at + V3{2.5f, 1.5f, 7}; }
		f.tick(dt, in); f.steps.clear(); grip[0].push_back(f.grip[0]); grip[1].push_back(f.grip[1]); if (p.k < .02f) continue;
		Geo G; f.build(G, 1); if (S.scene == 3 && A.who == Kin3::Toras && T > kTaleCrown) { Kit k(G, {f.j.head.p - f.origin, f.j.head.q}, 5); k.collide = false; const float h = f.look.h, up = .165f * h + .5f * (1 - smooth(kTaleCrown, kTaleCrown + 1.6f, T)); for (int j = 0; j < 9; ++j) { const float a = kTau * float(j) / 9, r = .125f * h; const V3 q{std::cos(a) * r - .01f, std::sin(a) * r, up}; k.box(Mat::Iron, q, {.05f, .02f, .022f}, hex(0x8a6cd8), .008f, qYaw(a + kPi * .5f)); if (j != 4) k.triFace(Mat::Iron, q + V3{-std::sin(a), std::cos(a), 0} * .035f, q - V3{-std::sin(a), std::cos(a), 0} * .035f, q + V3{std::cos(a) * .035f, std::sin(a) * .035f, .11f + (j % 2 ? .05f : 0.f)}, hex(0xb79aff)); } }
		Vfx::Shade H; H.at = f.origin; H.k = p.k; const Col base = kinCol(A.who); for (size_t q = 0; q < size_t(Mat::Count); ++q) { const Mesh& M = G.m[q]; const uint32_t o = uint32_t(H.v.size()); for (Vertex v : M.v) { const float grey = .30f * v.c.r + .59f * v.c.g + .11f * v.c.b; const Col own = Mat(q) == Mat::Eye ? hex(0x2a2030) : v.c; v.c = mix(own, Col{base.r * (.25f + grey), base.g * (.25f + grey), base.b * (.25f + grey), 1}, .55f); H.v.push_back(v); } for (uint32_t e : M.i) H.i.push_back(o + e); } fx.shades.push_back(std::move(H)); }
	auto cord = [&](V3 a, V3 b, float sag, Col c, float w) { Mark m; m.c = c; m.w = w; hang(m.pts, a, b, sag); fx.marks.push_back(m); }; const float vis = smooth(3.4f, 5.f, T) * smooth(s.end - .8f, s.end - 2.4f, T);
	if ((S.scene == 0 || (S.scene == kTaleKnot && T > 11.5f)) && grip[0].size() == 3 && vis > .02f) for (size_t i = 0; i < 3; ++i) { const size_t n = (i + 1) % 3; const Col c = i == 0 ? kGoldT : i == 1 ? kPearl : kViolT; cord(grip[1][i], grip[0][n], .10f + .03f * std::sin(T * 1.3f + float(i)), al(c, .95f * vis), .008f); }
	if (S.scene == 1 && !grip[1].empty() && T > 2) { const float up = smooth(2, 7, T), w = float(std::fmod(g.time, 3600.0)); const V3 h = grip[1][0], k = h + V3{2.6f + .5f * std::sin(w * .7f), 1.6f + .8f * std::sin(w * .9f), .5f + 6.6f * up + .4f * std::sin(w * 1.3f)}; cord(h, k, .35f, al(mix(kZinn, kHellT, .25f), .95f), .007f); // der erste rote Drachen
		Vfx::Shade H; H.at = k; H.k = smooth(s.end, s.end - 1.8f, T); const Quat q = qYaw(.6f + .2f * std::sin(w)) * qPitch(-.7f) * qRoll(.2f * std::sin(w * 1.7f)); const V3 P[4] = {{0, 0, .62f}, {0, -.42f, .16f}, {0, 0, -.62f}, {0, .42f, .16f}}; const V3 n = rot(q, {1, 0, 0}); for (int j = 0; j < 4; ++j) H.v.push_back({rot(q, P[j]), n, 0, 0, j % 2 ? mix(kZinn, kHellT, .15f) : kZinn}); H.i = {0, 1, 2, 0, 2, 3, 0, 2, 1, 0, 3, 2}; fx.shades.push_back(std::move(H)); std::vector<V3> tail; const V3 b = k + rot(q, P[2]); for (int j = 0; j <= 10; ++j) { const float u = float(j) / 10; tail.push_back(b + V3{-.5f * u + .14f * std::sin(w * 4 - u * 7), .12f * std::sin(w * 3 - u * 6), -1.3f * u}); } fx.marks.push_back({tail, al(kZinn, .9f), .016f}); if (at(2.05f)) cue("tuch", k, .7f, 1.1f); }
	// Klang: jede Stimme hat ihren Ton, dazu die Ereignisse der Szene
	for (const TaleLine& l : s.lines) if (at(l.t)) cue("nachklang.stimme", s.at + kUp * (l.far ? (l.who == Kin3::Toras ? -4.f : 9.f) : 1.5f), l.far ? .55f : .7f, l.who == Kin3::Toras ? .75f : l.who == Kin3::Sunna ? 1.26f : l.who == Kin3::Child ? 1.5f : 1.f);
	if (S.scene == 3 && at(kTaleCrown)) { cue("nachklang.krone", s.at + kUp, 1.f); cam.bump(-4); }
	if (S.scene == 4) { if (at(kTaleDark)) cue("nachklang.finster", s.at, 1.f, 1, true); if (at(kTaleCut)) { cue("nachklang.schnitt", s.at + kUp, 1.f); cam.bump(-14); } }
	if (S.scene == 5 && at(2.6f)) cue("ton.glocke", kTower + V3{0, 0, 14}, .8f, .8f); if (S.scene == 5 && at(44)) cue("ton.glocke", kTower + V3{0, 0, 14}, .8f, .8f);
	if (S.scene == kTaleKnot && at(kTaleTurn)) { cue("faden.fest", s.at + kUp, 1.f); cam.bump(-6); } if (S.scene == kTaleOpen && at(kTaleTurn)) { cue("winde.wach", s.at + kUp * 3, 1.f); cam.bump(-6); }
}
} // namespace aether
