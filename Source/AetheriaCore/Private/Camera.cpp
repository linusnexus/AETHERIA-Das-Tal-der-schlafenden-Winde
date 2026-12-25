#include "Aether/Aurelion.h"
#include "Aether/Chute.h"
#include "Aether/Show.h"
#include "Aether/Layout.h"

namespace aether {
using namespace layout;

// Wo man steht und wohin man blickt, um einen geplanten Anbau aus Augenhoehe zu beurteilen
void annexEye(const Game& g, const Ghost& q, int view, V3& at, V3& to) {
	const HouseSpec h = annexSpec(q.variant); const Xf x{q.p, qYaw(q.yaw)}; const float dx = h.floors[0].op[0].pos; const Terrain& t = g.world.terrain;
	if (view == 2) { at = x.at({-dx * .4f, h.hy - .75f, 1.6f}); to = x.at({dx * .7f, -h.hy, 1.35f}); return; } // hinten im Raum, Blick zur Tuer hinaus
	to = x.at({0, -h.hy, 1.9f}); const V3 a = x.at({dx, -h.hy - 1.2f, 0}); const V3 a0{a.x, a.y, std::max(t.height(a.x, a.y), q.p.z - .4f) + 1.6f}; at = a0;
	for (float d = .5f; d < 7.5f; d += .5f) { V3 b = x.at({dx + d * .42f, -h.hy - 1.2f - d, 0}); b.z = t.height(b.x, b.y) + 1.6f; const V3 v = b - a0; if (g.world.waterAt({b.x, b.y, b.z - 1.6f}).in || g.world.col.ray(a0, norm(v), len(v) + .35f, true).hit) break; at = b; } // so weit zurueck, wie der Platz reicht
}

void CamRig::tick(float dt, const Game& g, int pl, const CamInput& in, const Options& o) {
	const Player& P = g.players[size_t(pl)]; const Mover& m = P.m; const float sp = len(flat(m.v)); const float calm = o.reduced ? .35f : 1.f; const auto& col = g.world.col;
	yaw = wrapPi(yaw + in.yaw); pitch = clampf(pitch + in.pitch, -1.32f, 1.15f); idle = std::fabs(in.yaw) + std::fabs(in.pitch) > 1e-4f ? 0 : idle + dt; zoom = clampf(zoom + in.zoom, 0, 1);
	const bool glide = m.mode == Move::Glide, chute = m.mode == Move::Chute; chuteK = damp(chuteK, chute ? 1.f : 0.f, chute ? 5.f : 3.f, dt); float ground = 99; if (!m.grounded() && m.mode != Move::Sit) { const RayHit h = col.ray(m.p + V3{0, 0, .2f}, {0, 0, -1}, 40); if (h.hit) ground = h.t; }
	if (o.autoCam && !in.build && idle > (chute ? .35f : glide ? .8f : 1.8f) && sp > 2.f) { // sanft hinter die Bewegung; im Gleitflug vorausschauen, vor der Landung den Boden zeigen
		const float k = chute ? 4.2f : glide ? 1.7f : g.players[size_t(pl)].in.sprint ? 1.1f : .45f; const float d = wrapPi(yawOf(m.v) - yaw); if (std::fabs(d) < 2.4f) yaw = wrapPi(yaw + d * (1 - std::exp(-k * dt))); const float tp = chute ? clampf(m.pitch * .75f, -.45f, .05f) - .17f : glide ? mix(-.16f, -.50f, smooth(16, 3, ground)) : -.10f; pitch = damp(pitch, tp, chute ? 2.4f : glide ? 1.3f : .35f, dt); }
	V3 want = m.p + V3{0, 0, m.mode == Move::Swim ? 1.35f : 1.48f}; diveK = damp(diveK, m.mode == Move::Swim ? smooth(.12f, .40f, m.waterZ - 1.28f - m.p.z) : 0.f, 6, dt); want.z = mix(want.z, std::min(want.z, m.waterZ - .75f), diveK); if (glide) want += V3{0, 0, .35f} + flat(m.v) * .06f; want.z -= .34f * chuteK; if (m.mode == Move::Sit) { const float k = smooth(0, 1, m.seatK); want += yawDir(m.seatYaw) * (.10f * k); want.z += (m.seatWade ? -.02f : -.42f) * k; } if (!started) { pivot = want; started = true; dist = 3; shake = roll = {}; fov = o.fov; }
	{ const V3 d = want - pivot; const float kz = m.grounded() ? 11.f : 17.f; pivot.x += d.x * (1 - std::exp(-26 * dt)); pivot.y += d.y * (1 - std::exp(-26 * dt)); pivot.z += d.z * (1 - std::exp(-kz * dt)); if (len(d) > 6) pivot = want; if (std::fabs(pivot.z - want.z) > .7f) pivot.z = want.z + (pivot.z > want.z ? .7f : -.7f); }
	const bool giant = (g.nyx.on() && inThrone(m.p)) || (g.aur.on() && inCrown(m.p)); armK = damp(armK, giant ? 1.f : 0.f, 2.5f, dt); // vor Riesen blickt man hinauf, ohne dass die Kamera dafuer in den Boden sinkt
	const Quat q = qYaw(yaw) * qPitch(pitch); const V3 f = rot(qYaw(yaw) * qPitch(mix(pitch, std::min(pitch, .03f), armK)), {1, 0, 0}), r = rot(qYaw(yaw), {0, 1, 0});
	const float shelt = g.world.shelter(pivot); float dt0 = glide ? 5.6f : m.mode == Move::Climb ? 3.7f : m.mode == Move::Swim ? 3.8f : m.mode == Move::Swing ? 5.f : m.mode == Move::Sit ? 3.3f : chute ? 4.1f + 1.1f * smooth(6, 17, sp) : 3.15f + .75f * smooth(4.6f, 7.f, sp); dt0 = mix(dt0, std::min(dt0, 2.15f), shelt * (m.grounded() ? 1.f : 0.f)); if (g.nyx.on() && inThrone(m.p)) { // Riese: weiter zurueck, und wer die Kamera laufen laesst, behaelt Leib und Boden im Bild
		dt0 = std::max(dt0, 8.6f); if (const V3 v = g.nyx.p - pivot; o.autoCam && !in.build && g.nyx.st != NyxSt::Fade && len(flat(v)) > 1.5f) { bossK = damp(bossK, idle > .7f ? 1.f : 0.f, 2.f, dt); const float l = len(flat(v)); yaw = wrapPi(yaw + wrapPi(yawOf(v) - yaw) * (1 - std::exp(-3.f * bossK * dt))); pitch = damp(pitch, clampf(std::atan2((g.nyx.core().z - pivot.z) * .55f, l + 4.f), -.05f, .42f), 2.6f * bossK, dt); } } else if (const AurState& A = g.aur; A.on() && inCrown(m.p)) { // Aurelion: Kopf, Schwingen und Scheibe zugleich; gefesselt zaehlt das Siegel
		dt0 = std::max(dt0, glide ? 13.f : 12.6f); const V3 aim_ = A.st == AurSt::Bound ? A.sealAt(A.seals, g.time) + V3{0, 0, 2.f} : A.p + V3{0, 0, 1.2f}; if (const V3 v = aim_ - pivot; o.autoCam && !in.build && A.st != AurSt::Free && len(flat(v)) > 1.5f) { bossK = damp(bossK, idle > .7f ? 1.f : 0.f, 2.f, dt); const float l = len(flat(v)); yaw = wrapPi(yaw + wrapPi(yawOf(v) - yaw) * (1 - std::exp(-(A.act(AurMove::Dive) ? 1.2f : 3.f) * bossK * dt))); pitch = damp(pitch, clampf(std::atan2(v.z * .62f + .6f, l + 6.f), -.10f, .34f), 2.6f * bossK, dt); }
	} else bossK = 0; if (P.cast.st != Cast::Idle || P.toss.aim) dt0 = std::min(dt0, P.toss.aim ? 2.45f : 2.7f);
	// Schulterseite: wechselt, wenn die Sicht auf dieser Seite verstellt ist
	auto room = [&](float s) { const V3 a = pivot + r * (s * .45f); if (col.ray(pivot, r * s, .55f, true).hit) return .2f; const RayHit h = col.ray(a, -f, dt0 + .2f, true); const RayHit h2 = col.ray(a, f, 2.2f, true); return (h.hit ? h.t : dt0 + .2f) + (h2.hit ? std::min(0.f, h2.t - 1.6f) : 0.f); };
	flipT -= dt; if (flipT <= 0) { const float a = room(sideT), b = room(-sideT); if (a < dt0 * .6f && b > a + .7f) { sideT = -sideT; flipT = .8f; } else flipT = .12f; } side = damp(side, sideT, 7, dt);
	float so = .43f * side * (1 - .8f * chuteK); { const RayHit h = col.ray(pivot, r * (so < 0 ? -1.f : 1.f), std::fabs(so) + .2f, true); if (h.hit) so = (so < 0 ? -1.f : 1.f) * std::max(0.f, std::min(std::fabs(so), h.t - .2f)); }
	const V3 a = pivot + r * so; float d = dt0; const V3 up = rot(q, {0, 0, 1}); for (int k = 0; k < 5; ++k) { const V3 e = k == 0 ? V3{} : r * (k & 1 ? .17f : -.17f) + up * (k & 2 ? .13f : -.13f); const RayHit h = col.ray(a, norm(-f * dt0 + e), dt0 + .22f, true); if (h.hit) d = std::min(d, std::max(.28f, h.t - .22f)); }
	{ const float gz = g.world.terrain.height(a.x - f.x * d, a.y - f.y * d); (void)gz; } dist = d < dist ? damp(dist, d, 30, dt) : damp(dist, d, 3.2f, dt); V3 pos = a - f * dist; Quat rq = q;
	if (diveK > .01f) pos.z = mix(pos.z, std::min(pos.z, m.waterZ - .35f), diveK); // beim Tauchen bleibt auch die Kamera unter Wasser
	if (g.f.has("a.rutsche") && m.mode != Move::Chute) { const ChutePath& C = chutePath(); const V3 c = C.at(C.L) + C.dir(C.L) * .7f, w = pos - a; const float A = dot(flat(w), flat(w)), R = 1.35f; if (distXY(pos, c) < R && pos.z < c.z + .7f && distXY(a, c) > R + .1f && A > .01f) { // der Wasserstrahl am Auslauf soll nicht vor der Linse stehen
		const V3 ac = flat(a - c); const float B = dot(ac, flat(w)), D = B * B - A * (dot(ac, ac) - R * R); if (D > 0) { const float t = sat((-B - std::sqrt(D)) / A); pos = a + w * t; dist = std::min(dist, len(pos - a)); } } }
	{ // Letzte Pruefung: freie Linie vom Kopf zur Kamera und etwas Luft nach allen Seiten
		const V3 h0 = m.p + V3{0, 0, m.mode == Move::Swim ? 1.25f : 1.35f}, d3 = pos - h0; const float n = len(d3); if (n > .05f) { const RayHit h = col.ray(h0, d3 * (1 / n), n + .12f, true); if (h.hit) { pos = h0 + d3 * (std::max(.12f, h.t - .16f) / n); dist = std::min(dist, len(pos - a)); } }
		static const V3 dirs[14] = {{0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {.58f, .58f, .58f}, {-.58f, .58f, .58f}, {.58f, -.58f, .58f}, {-.58f, -.58f, .58f}, {.58f, .58f, -.58f}, {-.58f, .58f, -.58f}, {.58f, -.58f, -.58f}, {-.58f, -.58f, -.58f}}; for (int it = 0; it < 2; ++it) for (const V3& d2 : dirs) { const RayHit h = col.ray(pos, d2, .15f, true); if (h.hit) pos -= d2 * (.15f - h.t); } }
	// Bauansicht: stufenlos bis zur Vogelperspektive
	buildK = damp(buildK, in.build ? 1.f : 0.f, 5, dt); if (!in.build && buildK < .01f) focus = m.p; else { const float s = mix(5.f, 60.f, zoom) * dt; focus += rot(qYaw(yaw), V3{in.pan.y, in.pan.x, 0}) * s; if (distXY(focus, m.p) > 90) focus = m.p + clampLen(flat(focus - m.p), 90); focus.z = damp(focus.z, g.world.terrain.height(focus.x, focus.y), 6, dt); }
	// Himmelsband: die Kamera folgt der kleinen Drehung, zieht beim Spannen heran und gibt beim Wurf nach. Eingaben haben immer Vorrang.
	float weaveFov = 0; if (g.band.who == pl && g.band.t < bandTimes(g.band.scene).end) { const BandTimes B = bandTimes(g.band.scene); const float t = g.band.t; weaveFov = (g.band.scene ? 1.f : .5f) * (-7.f * smooth(B.answer, B.pull, t) * (1 - smooth(B.pull, B.cast, t)) + 9.f * smooth(B.pull, B.cast + .2f, t) * (1 - smooth(B.meet - .6f, B.end, t))); if (o.autoCam && idle > .25f && sp < .6f) { const float want2 = m.yaw + (g.band.scene ? .22f * aether::bump(t, B.grip, .8f, B.answer) : 0.f); yaw = wrapPi(yaw + wrapPi(want2 - yaw) * (1 - std::exp(-2.6f * dt))); pitch = damp(pitch, mix(-.06f, .03f, smooth(B.cast, B.meet, t)), 1.6f, dt); } }
	// Die Antwort: wer stillsteht, wird sanft erst zum Himmel, dann zum Wasserfall gefuehrt; am Siegelstein folgt der Blick dem Drachen
	if (o.autoCam && !in.build && idle > .4f && sp < .6f && (g.story.answering() || (g.story.rising() && g.story.who == pl))) { const float t = g.story.answer; const bool hoch = g.story.rising() ? g.story.rise > 1.2f && g.story.rise < kRise.done + 1.5f : t > kAnswer.fourth + .5f && t < kAnswer.fifth - .2f, tief = !g.story.rising() && t > kAnswer.fifth + .3f && t < kAnswer.fifth + 3.6f; if (hoch || tief) { const V3 to = g.story.rising() ? g.kitePose().p : hoch ? kSkyLook : kLedge + V3{-6, 0, 6}, v = to - pivot; const float k = (tief ? 1.5f : 1.1f) * calm; yaw = wrapPi(yaw + wrapPi(yawOf(v) - yaw) * (1 - std::exp(-k * dt))); pitch = damp(pitch, clampf(std::atan2(v.z, len(flat(v))), -.25f, .78f), k, dt); } }
	fov = damp(fov, o.fov + (glide ? 7.f : 6.f * smooth(4.8f, 7.f, sp) + 9.f * chuteK * smooth(8, 17, sp) + weaveFov - (g.players[size_t(pl)].toss.aim ? 7.f : 0.f)) * calm, weaveFov != 0 ? 9.f : 4.f, dt); float F = fov;
	if (buildK > .001f) { const float p = std::min(pitch, mix(-.42f, -1.42f, std::pow(zoom, .7f))), D = mix(6.f, 110.f, zoom * zoom); const Quat bq = qYaw(yaw) * qPitch(p); V3 bp = focus + V3{0, 0, 1.2f} - rot(bq, {1, 0, 0}) * D; bp.z = std::max(bp.z, g.world.terrain.height(bp.x, bp.y) + .6f); const float k = smooth(0, 1, buildK); pos = mix(pos, bp, k); rq = slerp(rq, bq, k); F = mix(F, 58.f, k); }
	if (in.eye) { if (in.eye != wasEye) { const V3 vd = in.eyeTo - in.eyeAt; yaw = yawOf(vd); pitch = std::atan2(vd.z, len(flat(vd))); if (wasEye == 0) eyePos = in.eyeAt; } eyePos = o.reduced ? in.eyeAt : damp(eyePos, in.eyeAt, 7, dt); } else if (wasEye) pitch = -.6f; wasEye = in.eye; eyeK = o.reduced ? (in.eye ? 1.f : 0.f) : damp(eyeK, in.eye ? 1.f : 0.f, 6, dt);
	if (eyeK > .001f) { const float k = smooth(0, 1, eyeK); pos = mix(pos, eyePos, k); rq = slerp(rq, qYaw(yaw) * qPitch(pitch), k); F = mix(F, 74.f, k); }
	// Fernrohr im Glockenturm
	telescope = in.telescope; if (in.telescope) { const V3 tb = kTower + V3{-3.85f, 3.6f, 13.55f}, e = tb + norm(kMill + V3{-.9f, -5.f, kMillF2 + 1.5f} - tb) * .66f + V3{0, 0, .1f}; /* vorn an der Linse */ if (!wasTele) { const V3 t = kMill + V3{-.9f, -5.f, kMillF2 + 1.2f} - e; yaw = yawOf(t); pitch = std::atan2(t.z, len(flat(t))); } pos = e; rq = qYaw(yaw) * qPitch(pitch); F = mix(22.f, 5.f, zoom); } wasTele = in.telescope;
	// Titelbild: ruhiger Blick ueber das Tal, der langsam wandert
	if (in.title) { titleT += dt; const float ta = o.reduced ? 0.f : std::sin(titleT * .05f), tb = o.reduced ? 0.f : std::sin(titleT * .037f + 1); const V3 e = introEye(2.1f) + V3{-1.6f, -.8f + .5f * tb, .55f + .15f * ta}; pos = e; rq = lookQuat(norm(V3{95, -2.f + 5.f * ta, 40.f + 2.f * tb} - e)); F = 62; out = {pos, rq.normalized(), F}; hideLocal = true; return; }
	// Vorspann: Dachkante, Drachen, Tal, dann hinter die Schulter
	if (g.intro && g.introT < 5.4f) {
		const float t = g.introT; const V3 c = introEye(o.reduced ? 2.1f : t); const V3 dv = norm(V3{95, -8, 46} - c), dk = norm(g.kitePose().p - c); // reduziert: ruhiger Blick ins Tal, kein Schwenk
		const V3 w2 = o.reduced ? dv : norm(mix(dk, dv, smooth(1.8f, 3.1f, t)) - V3{0, 0, .85f * (1 - smooth(.1f, .95f, t)) + .05f}); introDir = len2(introDir) < .1f ? w2 : norm(damp(introDir, w2, 8, dt)); const float k = smooth(3.1f, 4.6f, t); pos = mix(c, pos, k); rq = slerp(lookQuat(introDir), rq, k); F = mix(60.f, F, k);
	}
	shake.step(0, 5.5f, .22f, dt); roll.step(0, 3.1f, .3f, dt); const float s = o.shake * calm; pos += up * clampf(shake.x * .05f * s, -.12f, .12f); rq = rq * qPitch(clampf(shake.x * .012f * s, -.03f, .03f)) * qRoll(clampf(roll.x * .010f * s, -.03f, .03f) + (glide ? m.bank * .11f * calm : 0.f) - (chute ? m.bank * .10f * chuteK * calm : 0.f));
	hideLocal = in.telescope || in.eye || (dist < .75f && buildK < .3f && !(g.intro && g.introT < 3.4f)); out = {pos, rq.normalized(), F};
	if (in.talk) talk.tick(dt, g.world, *in.talk, o, out, hideLocal);
}

} // namespace aether
