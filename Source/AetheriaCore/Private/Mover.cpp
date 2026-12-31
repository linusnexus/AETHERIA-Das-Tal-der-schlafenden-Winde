#include "Aether/Berg.h"
#include "Aether/Fern.h"
#include "Aether/Mover.h"
#include "Aether/Hollow.h"
#include "Aether/Band.h"
#include "Aether/Chute.h"
#include "Aether/Layout.h"
#include "Aether/Outer.h"

namespace aether {

float Wind::gust(V2 p) const {
	const float s = dot(p, dir), c = p.x * -dir.y + p.y * dir.x; const float w = std::sin(s * .045f - time * .55f + std::sin(c * .021f + time * .07f) * 1.7f) * .5f + .5f;
	const float g = std::sin(s * .13f - time * 1.35f + c * .05f) * .5f + .5f; return sat(w * w * .8f + g * w * .35f);
}
V3 Wind::at(V3 p) const { const float g = gust(p.xy()); return V3{dir.x, dir.y, 0} * (strength * (1.2f + 4.2f * g)); }

bool Mover::probeGround(const World& w, float up, float down, float& z, V3& n, uint8_t& m, uint8_t* flags) const {
	bool ok = false; z = -1e9f; V3 ns; const V3 o = p + V3{0, 0, up};
	for (int k = 0; k < 7; ++k) {
		const float a = kTau * float(k) / 6.f; const V3 d = k == 6 ? V3{} : V3{std::cos(a), std::sin(a), 0} * (R * .62f); const RayHit h = w.col.ray(o + d, {0, 0, -1}, up + down);
		if (!h.hit) continue; const float hz = h.p.z; if (h.n.z > .3f && hz > z) { z = hz; m = h.mat; if (flags) *flags = h.flags; ok = true; } if (h.n.z > .3f) ns += h.n;
	}
	n = norm(ns); return ok;
}

void Mover::depenetrate(const World& w, float lift) {
	for (int it = 0; it < 5; ++it) {
		cs.clear(); w.col.capsule(p + V3{0, 0, lift + R}, p + V3{0, 0, H - R}, R, cs); if (cs.empty()) return; const Contact* b = nullptr; for (const Contact& c : cs) if (!b || c.depth > b->depth) b = &c;
		if (b->depth < 1e-4f) return; V3 n = b->n; if (mode == Move::Ground && n.z > -.2f && n.z < .75f) { n.z = 0; n = norm(n, b->n); } // am Boden nur seitlich schieben
		p += n * (b->depth + 1e-4f); const float vn = dot(v, n); if (vn < 0) v -= n * vn;
	}
}

bool Mover::findWall(const World& w, V3 toward, float reach, V3& n, V3& at, uint8_t& f) {
	cs.clear(); const float r = R + reach; w.col.capsule(p + V3{0, 0, .35f + r * .5f}, p + V3{0, 0, H - r * .5f}, r, cs); V3 ns, ps; float ws = 0; uint8_t fl = 0; bool blocked = false;
	for (const Contact& c : cs) { if (c.n.z > .62f || c.n.z < -.55f) continue; const float al = dot(c.n, toward); if (al > -.25f) continue; if (c.flags & kTriNoClimb) { blocked = true; continue; } if (c.depth <= 0) continue; const float k = c.depth * (c.depth) * (c.flags & kTriLadder ? 4.f : 1.f); ns += c.n * k; ps += c.p * k; ws += k; fl |= c.flags; }
	(void)blocked; if (ws <= 1e-7f) return false; n = norm(ns); at = ps * (1.f / ws); f = fl; return true;
}

bool Mover::tryMantle(const World& w) {
	const V3 in = norm(flat(-wallN), yawDir(yaw)); 
	for (float reach : {.45f, .65f, .9f}) {
		const V3 o = p + in * (R + reach) + V3{0, 0, H + .75f}; if (w.col.ray(p + V3{0, 0, 1.f}, {0, 0, 1}, H + .75f - 1.f + .15f).hit) return false;
		const RayHit h = w.col.ray(o, {0, 0, -1}, H + .75f - .45f); if (!h.hit || h.n.z < .62f) continue; const float dz = h.p.z - p.z; if (dz < .45f || dz > H + .55f) continue;
		cs.clear(); w.col.capsule(h.p + V3{0, 0, .5f + R}, h.p + V3{0, 0, H + .02f - R}, R * .92f, cs); bool free = true; for (const Contact& c : cs) if (c.depth > .05f) free = false; if (!free) continue;
		if (w.col.ray(p + V3{0, 0, dz + 1.0f}, in, R + reach).hit) continue; mantleFrom = p; mantleTo = h.p; set(Move::Mantle); v = {}; emit(Ev::Mantle, h.p, in, dz, h.mat); return true;
	}
	return false;
}

// ------------------------------------------------------------------ Talrutsche: die Figur ist eine Perle auf der Glasur, vorwaerts vom Gefaelle gezogen, seitlich ein Pendel, das in Kurven nach aussen steigt
bool Mover::tryChute(const MoveEnv& e) {
	if (!e.chute || noGrab > 0 || p.x < 30 || p.y > -14 || p.y < -72) return false; const ChutePath& P = *e.chute; const ChutePath::Hit h = P.near(p); if (h.d > 1.3f || h.s < .02f || h.s > P.L - 1.2f || std::fabs(h.side) > .56f) return false;
	const float bowl = kChuteR - std::sqrt(std::max(0.f, sqr(kChuteR) - sqr(h.side))); if (h.up < bowl - .25f || h.up > bowl + (mode == Move::Air ? std::max(.10f, -v.z * .02f) : .16f)) return false;
	const V3 d = P.dir(h.s), n = P.up(h.s); if (mode == Move::Air && dot(v, n) > .4f) return false; chuteS = h.s; chuteV = std::max(.8f, dot(v, d)); chuteA = std::asin(clampf(h.side / kChuteR, -.9f, .9f)); chuteW = clampf(dot(v, P.right(h.s)) / kChuteR, -5.f, 5.f); const float hit = sat(-dot(v, n) / 12.f); set(Move::Chute); kickUsed = false; kickPending = false; kickT = 10; landImpact = hit; emit(Ev::ChuteIn, p, d, hit, uint8_t(Mat::Glaze)); return true;
}
void Mover::slideOn(float dt, const MoveInput& in, const MoveEnv& e) {
	if (!e.chute) { set(Move::Air); airTime = 0; return; } const ChutePath& P = *e.chute; const V3 d = P.dir(chuteS), r = P.right(chuteS), u = P.up(chuteS); const float fwd = dot(flat(in.wish), norm(flat(d))), sidew = dot(flat(in.wish), r); const bool brake = in.walk || fwd < -.4f, tuck = in.sprint && !brake;
	float a = -kGravity * d.z - .4f - (tuck ? .0075f : .0115f) * chuteV * chuteV; if (chuteV < 3.f) a += (3.f - chuteV) * 1.6f; if (brake && chuteV > 2.5f) a -= 7.f; a -= .062f * smooth(P.L - 18, P.L - 9, chuteS) * sqr(std::max(0.f, chuteV - 4.f)) * 1.6f; /* unten steht das Wasser tiefer in der Rinne und bremst */ climbVel = {damp(climbVel.x, tuck ? 1.f : brake ? -1.f : 0.f, 6, dt), 0}; chuteV = clampf(chuteV + a * dt, .6f, 24.f); // unter Schritttempo schiebt das Wasser
	const float k = P.bend(chuteS); chuteW += ((-kGravity * std::sqrt(std::max(0.f, 1 - d.z * d.z)) * std::sin(chuteA) - k * chuteV * chuteV * std::cos(chuteA) + sidew * 7.5f) / .75f - 1.7f * chuteW) * dt; chuteA += chuteW * dt; if (std::fabs(chuteA) > kChuteRim - .06f) { chuteA = clampf(chuteA, -kChuteRim + .06f, kChuteRim - .06f); if (chuteW * chuteA > 0) chuteW = 0; }
	chuteS += chuteV * dt; const float ca = std::cos(chuteA), sa = std::sin(chuteA); const V3 n = u * ca - r * sa; v = d * chuteV + (r * ca + u * sa) * (kChuteR * chuteW); yaw = yawOf(d); bank = chuteA; pitch = std::asin(clampf(d.z, -1, 1)); groundN = n; groundMat = uint8_t(Mat::Glaze); stamina = clampf(stamina + dt * .28f, 0, 1); airTime = 0;
	if (chuteS >= P.L) { p = P.seat(P.L, chuteA) + d * (chuteS - P.L); chuteS = P.L; set(Move::Air); noGrab = .6f; coyote = 0; emit(Ev::ChuteOut, p, v, sat(chuteV / 18.f), uint8_t(Mat::Glaze)); return; }
	p = P.seat(chuteS, chuteA); groundZ = p.z; if (jumpBuf > 0 && modeTime > .15f) { jumpBuf = 0; v = d * chuteV + n * 4.6f + V3{0, 0, 2.2f}; p += n * .12f; set(Move::Air); noGrab = .55f; chuteFree = .45f; coyote = 0; emit(Ev::Jump, p, v, 0, uint8_t(Mat::Glaze)); }
}

// ------------------------------------------------------------------ Sitzen: hinsetzen, bleiben, mit einem Schritt wieder aufstehen. Am Beckenrand geht es nach vorn ins Wasser
void Mover::sitOn(float dt, const MoveInput& in) {
	const float wl = len(flat(in.wish)); v = {}; stamina = std::min(1.f, stamina + dt * kAtemSitz); breath = 1; airTime = 0; groundN = {0, 0, 1};
	if (!rising && modeTime > .6f && (wl > .4f || jumpBuf > 0 || dashBuf > 0)) { rising = true; if (seatWade && wl > .4f && dot(norm(flat(in.wish)), yawDir(seatYaw)) > .45f) riseTo = seatP + yawDir(seatYaw) * .66f; emit(Ev::Rise, p, yawDir(seatYaw), seatWade ? 1.f : 0.f); } if (rising || modeTime < .6f) jumpBuf = dashBuf = 0;
	seatK = clampf(seatK + dt / (rising ? -.42f : .55f), 0, 1); p = mix(rising ? riseTo : seatFrom, seatP, smooth(0, 1, seatK)); groundZ = p.z; if (!rising) yaw = wrapPi(yaw + clampf(wrapPi(seatYaw - yaw), -9 * dt, 9 * dt));
	if (rising && seatK <= 0) { p = riseTo; rising = false; set(Move::Ground); }
}

// ------------------------------------------------------------------ Bewegtes Land
static float drehung(const Xf& a, const Xf& b) { return wrapPi(yawOf(b.dir({1, 0, 0})) - yawOf(a.dir({1, 0, 0}))); }
V3 Mover::ruhe(const Fahrt& f) const { return mit && len2(mitW - p) == 0 ? mitR : f.innen(p); }
void Mover::an(const Fahrt& f) { if (mit || !f.on()) return; v -= f.tempo(p); if (airTime > .05f && mode != Move::Climb) { v.x *= .6f; v.y *= .6f; } // wer aufsetzt, faengt den Unterschied mit den Beinen ab
	 mit = true; mitR = f.innen(p); mitW = p; }
void Mover::ab(const Fahrt& f) { if (!mit) return; mit = false; if (f.on()) v += f.tempo(p); }
void Mover::setz(const Fahrt& f, V3 r, float y) { const V3 heim = lastSafe; teleport(f.aussen(r), y); lastSafe = heim; mit = f.on(); mitR = r; mitW = p; }
void Mover::trag(const Fahrt& a, const Fahrt& b) {
	if (!mit) return; if (!a.on() || !b.on()) { ab(a); return; } const V3 r = ruhe(a), q = b.aussen(r); const float d = drehung(a.jetzt.x, b.jetzt.x); const Quat z = qYaw(d); const auto um = [&](V3& s) { s = b.aussen(a.innen(s)); };
	if (mode == Move::Mantle) { um(mantleFrom); um(mantleTo); } if (mode == Move::Sit) { um(seatP); um(seatFrom); um(riseTo); seatYaw = wrapPi(seatYaw + d); }
	for (V3* s : {&v, &groundN, &wallN, &kickDir, &dashDir, &drive}) *s = rot(z, *s); groundZ += q.z - p.z; rideP += q - p; rideYaw += d; yaw = wrapPi(yaw + d); p = q; mitR = r; mitW = q;
}

void Mover::tick(float dt, const MoveInput& in, const MoveEnv& e) {
	acc += std::min(dt, .1f); constexpr float h = 1.f / 120.f; bool first = true; if (in.jump) jumpBuf = .14f; if (in.dash) dashBuf = .14f;
	// Der erste Teilschritt laeuft sofort, damit Eingaben im selben Bild wirken.
	while (acc > 1e-5f) { const float s = std::min(acc, h); step(s, in, e, first); acc -= s; first = false; }
}

void Mover::step(float dt, const MoveInput& in, const MoveEnv& e, bool first) {
	const World& w = *e.world; modeTime += dt; kickT += dt; landImpact = damp(landImpact, 0, 5, dt); noGrab -= dt; chuteFree -= dt; jumpBuf -= dt; coyote -= dt; dashT += dt; dashBuf -= dt; driveT -= dt; atemT = stamina < atemWar ? 0 : atemT + dt; atemWar = stamina;
	const float wl = std::min(1.f, len(in.wish)); const V3 wd = norm(flat(in.wish), yawDir(yaw)); const WaterHit wh = w.waterAt(p + V3{0, 0, .05f}); waterZ = wh.z;
	auto turn = [&](float target, float rate) { yaw = wrapPi(yaw + clampf(wrapPi(target - yaw), -rate * dt, rate * dt)); };
	const Fahrt& F = w.col.fahrt; if (mit && (!F.on() || mode == Move::Swim || mode == Move::Swing || mode == Move::Chute || mode == Move::Glide)) ab(F); const bool hier = mit && len2(mitW - p) == 0; const V3 stand = p;
	// Aufwinde
	updraftK = 0; float swirl = 0; V3 up, upAxis; if (e.updrafts) for (const Updraft& u : *e.updrafts) if (u.on && !(u.who == 1 && mode != Move::Glide) && !(u.who == 2 && mode != Move::Air)) { const V3 ab = u.b - u.a; const float t = dot(p - u.a, ab) / dot(ab, ab); if (t < -.02f || t > 1.f) continue; const float d = len(p - (u.a + ab * clampf(t, 0, 1))); const float k = (1.f - smooth(u.r * .55f, u.r, d)) * (1 - smooth(.93f, 1.f, t)); if (k > updraftK) { updraftK = k; up = norm(ab) * u.speed; upAxis = u.a + ab * clampf(t, 0, 1); swirl = u.swirl; } }

	// Rueckenwind auf dem Himmelsband: ueber der Bahn traegt er auch den Gleiter
	if (mode == Move::Glide) for (const BandPath* b : e.band) if (b) { const BandPath::Hit q = b->near(p); const float k = (1 - smooth(4, 8, std::fabs(q.side))) * (1 - smooth(9, 14, q.up)) * smooth(-1.5f, .2f, q.up) * smooth(0, 6, q.s) * smooth(0, 6, b->L - q.s); if (q.d < 20 && k > updraftK) { const V3 d = b->dir(q.s); updraftK = k; up = d * (dot(d, v) < 0 ? -7.f : 7.f); upAxis = b->at(q.s) + V3{0, 0, 3.2f}; } }

	if (mode == Move::Mantle) {
		const float T = .55f, t = sat(modeTime / T); const float a = smooth(0, .62f, t), b = smooth(.38f, 1, t); p = {mix(mantleFrom.x, mantleTo.x, b), mix(mantleFrom.y, mantleTo.y, b), mix(mantleFrom.z, mantleTo.z, a)}; if (t >= 1) { p = mantleTo; set(Move::Ground); v = yawDir(yaw) * (wl * 2.f); stamina = std::min(1.f, stamina + .04f); } return;
	}
	if (mode == Move::Sit) { sitOn(dt, in); return; }
	if (mode == Move::Ride) { rideOn(dt, in, e, up); return; }
	const bool deep = wh.z > p.z + 1.2f;
	if (deep && mode != Move::Swim && mode != Move::Swing) { if (v.z < -2.5f) emit(Ev::Splash, {p.x, p.y, wh.z}, v, sat(std::max(-v.z / 14, len(v) / 17))); else emit(Ev::Splash, {p.x, p.y, wh.z}, v, .15f); set(Move::Swim); v *= .45f; kickUsed = false; }

	if (mode == Move::Chute || ((mode == Move::Ground || mode == Move::Slide || mode == Move::Air) && tryChute(e))) { slideOn(dt, in, e); if (mode == Move::Chute) { breath = clampf(breath + dt * .5f, 0, 1); return; } }
	// Windsprung: ein kurzer Satz in Laufrichtung. In der Luft traegt er waagrecht, danach braucht der Fuss wieder Halt.
	const bool light = mode == Move::Ground || mode == Move::Slide || mode == Move::Air; if (light && mode != Move::Air && dashT > kDashRest) dashLeft = e.dashes;
	if (dashBuf > 0 && light && dashLeft > 0 && dashT > kDashLen + .05f && stamina > .06f && !kickPending) { dashBuf = 0; --dashLeft; dashT = 0; driveT = -1; dashDir = wl > .1f ? wd : yawDir(yaw); yaw = yawOf(dashDir); stamina = std::max(0.f, stamina - .13f * e.ease); if (mode == Move::Air) { v.z = 0; airTime = std::max(airTime, .1f); } emit(Ev::Dash, p, dashDir, mode == Move::Air ? 1.f : 0.f, groundMat); }
	const bool dashing = light && dashT < kDashLen, driven = light && driveT > 0;

	switch (mode) {
	case Move::Ground: case Move::Slide: {
		const float up0 = kStep; float gz; V3 gn; uint8_t gm = 0, gf = 0; const bool hit = probeGround(w, up0, mode == Move::Ground ? .42f : .3f, gz, gn, gm, &gf);
		if (!hit) { set(Move::Air); airTime = 0; coyote = .13f; v.z = std::min(v.z, 0.f); break; } if (gf & kTriFahrt) an(F); else ab(F);
		groundN = damp(groundN, gn, 18, dt); groundMat = gm; groundZ = gz; const bool steep = gn.z < .62f; set(steep ? Move::Slide : Move::Ground); kickUsed = false; airTime = 0;
		const float depth = std::max(0.f, wh.z - p.z); const bool face = len2(in.face) > .25f; float sp = in.sprint && stamina > .02f ? 7.2f : in.walk ? 1.7f : face ? mix(3.3f, 4.3f, smooth(-.2f, .8f, dot(wd, in.face))) : 4.3f; sp *= 1.f - .55f * sat(depth / 1.2f); const bool onBand = gm == uint8_t(Mat::Glow); if (onBand && !in.walk) sp *= 1.5f;
		if (dashing || driven) { v = dashing ? dashDir * (kDashV * mix(1.f, .62f, smooth(.5f, 1.f, dashT / kDashLen))) : flat(drive); v.z = 0; }
		else if (steep) { const V3 down = norm(V3{gn.x, gn.y, 0}); v += down * (11.f * dt); v = flat(v) * (1 - .9f * dt) + wd * (wl * 3.5f * dt); if (modeTime > .1f) turn(yawOf(down), 6); if (wl > .3f && dot(wd, down) < -.3f && noGrab <= 0) { V3 n, at; uint8_t f = 0; if (findWall(w, wd, .3f, n, at, f)) { wallN = n; set(Move::Climb); v = {}; emit(Ev::Grab, at, n); break; } } }
		else {
			const float slopeK = 1.f - .55f * clampf(dot(norm(flat(gn), {0, 0, 0}), wd * -1.f) * (1 - gn.z) * 2.2f, -.35f, .8f); const V3 tgt = wd * (wl * sp * slopeK); const float cur = len(flat(v)); const float ac = driveT > -.35f ? 120.f /* Schwung eines Hiebs oder Stosses: abfangen statt rutschen */ : dashT < kDashRest ? 60.f : wl > .01f ? (cur > sp + .5f ? 5.f : 26.f) : 22.f; V3 dv = tgt - flat(v); const float m = ac * dt; v += len(dv) > m ? norm(dv) * m : dv; v.z = 0;
			if (face) turn(yawOf(in.face), 9.f); else if (wl > .05f) turn(yawOf(wd), mix(11.f, 6.5f, sat(cur / 7.f)));
		}
		if (in.sprint && wl > .1f && !onBand) atemT = 0; stamina = clampf(stamina + dt * (in.sprint && wl > .1f && !onBand ? -.035f * e.ease : atem(wl > .1f && !in.walk ? kAtemLauf : kAtemRuhe)), 0, 1);
		if (jumpBuf > 0 && (first || jumpBuf > 0)) { jumpBuf = 0; v.z = kJumpV; p.z = std::max(p.z, gz); set(Move::Air); airTime = 0; coyote = 0; emit(Ev::Jump, p, v, 0, gm); p += v * dt; break; }
		p += flat(v) * dt; const float fz = [&] { float z2; V3 n2; uint8_t m2 = 0; return probeGround(w, up0, .42f, z2, n2, m2) ? z2 : gz; }();
		p.z = std::fabs(fz - p.z) < .02f ? fz : damp(p.z, fz, fz > p.z ? 24.f : 38.f, dt); if (p.z < fz - .3f) p.z = fz - .3f;
		depenetrate(w, .5f); if (hier && mit && wl < .01f && len2(v) < 1e-4f && !dashing && !driven && dist(p, stand) < .012f) { V3 r = F.innen(p); r.x = mitR.x; r.y = mitR.y; p = F.aussen(r); mitR = r; mitW = p; } /* wer steht, bleibt auf derselben Stelle, auch wenn sich der Boden neigt */ safeT += dt; if (safeT > .5f && !steep && depth < .3f && !onBand && !(gf & kTriMoving) && fernSicher(p)) { safeT = 0; lastSafe = p; } else if (safeT > 4 && fernVerloren(p)) { safeT = 0; emit(Ev::Respawn, p); p = lastSafe + V3{0, 0, .1f}; v = {}; mit = false; set(Move::Air); airTime = 0; break; }
		if (wl > .3f && noGrab <= 0 && !dashing) { V3 n, at; uint8_t f = 0; if (findWall(w, wd, .16f, n, at, f) && (f & kTriLadder) && dot(n, wd) < -.6f) { grabT += dt; if (grabT > .1f) { wallN = n; onLadder = true; grabT = 0; set(Move::Climb); v = {}; emit(Ev::Grab, at, n); } } else grabT = 0; }
		break; }
	case Move::Air: {
		airTime += dt; if (mit && airTime > .2f && (!F.nah(p, 6) || !F.unter(p + V3{0, 0, .3f}, 14.f))) ab(F); // neben ihm oder hoch ueber ihm gehoert die Figur wieder der Welt
		if (jumpBuf > 0 && coyote > 0) { jumpBuf = 0; coyote = 0; v.z = kJumpV; emit(Ev::Jump, p, v); }
		else if (jumpBuf > 0 && !kickUsed) { jumpBuf = 0; kickUsed = true; kickT = 0; kickPending = true; kickPerfect = std::fabs(v.z) < 1.3f; kickDir = wl > .1f ? wd : yawDir(yaw); v.z = std::max(v.z * .35f, -2.5f); turn(yawOf(kickDir), 30); }
		else if ((in.glide || jumpBuf > 0) && e.gliderUnlocked && !kickPending && airTime > .08f) { jumpBuf = 0; ab(F); set(Move::Glide); const float s = std::max(6.f, len(flat(v)) + (kickPerfect && kickT < .5f ? 3.f : 0.f)); const V3 d = len(flat(v)) > 1 ? norm(flat(v)) : yawDir(yaw); yaw = yawOf(d); v = d * std::min(s, 14.f) + V3{0, 0, std::max(v.z * .3f, -4.f)}; pitch = 0; bank = 0; emit(Ev::GlideOpen, p, v); break; }
		if (kickPending && kickT >= kKickDelay) { // Kraftuebertragung am virtuellen Kontaktpunkt
			kickPending = false; const V3 h = flat(v); const float keep = std::max(0.f, dot(h, kickDir)); const bool side = wl > .1f && dot(norm(h, kickDir), kickDir) < .3f; v = kickDir * (std::min(12.f, keep + (side ? 6.5f : 2.8f) * (wl > .1f ? 1.f : .25f))) + V3{0, 0, side ? kKickV * .82f : kKickV}; emit(kickPerfect ? Ev::KickPerfect : Ev::Kick, p + V3{0, 0, .1f} - kickDir * .25f, kickDir, 1); }
		v.z -= grav * kGravity * fernSchwere(p) * dt * (v.z > 0 && !in.jumpHeld && kickUsed == false ? 1.25f : 1.f); v.z = std::max(v.z, -32.f); if (updraftK > 0) v.z = damp(v.z, up.z * .55f, 1.2f * updraftK, dt);
		if (dashing) v = dashDir * (kDashV * mix(1.f, .42f, smooth(.45f, 1.f, dashT / kDashLen))); else if (driven) v = {drive.x, drive.y, std::max(v.z, drive.z)};
		else { V3 h = flat(v); const float s0 = len(h); h += wd * (wl * 13.f * dt); const float lim = std::max(s0, 4.5f); h = clampLen(h, lim); if (wl < .05f) h *= 1 - .5f * dt; v.x = h.x; v.y = h.y; } if (wl > .1f && kickT > kKickLen) turn(yawOf(wd), 5);
		p += v * dt; const bool loose = chuteFree > 0 && e.chute && e.chute->near(p).d < 1.25f; if (!loose) depenetrate(w, .06f); // nach dem Absprung aus der Talrutsche haelt die Lippe niemanden fest
		if (!loose) { float gz; V3 gn; uint8_t gm = 0, gf = 0; if (v.z <= .5f && probeGround(w, kStep, std::max(.04f, -v.z * dt), gz, gn, gm, &gf) && p.z <= gz + .05f) { if (gf & kTriFahrt) an(F); else ab(F); landImpact = sat(-v.z / 15.f); emit(v.z < -13.f ? Ev::HardLand : Ev::Land, {p.x, p.y, gz}, v, landImpact, gm); if (-v.z > 13.f) v = flat(v) * .75f; p.z = std::max(p.z, gz - .05f); v.z = 0; kickPending = false; kickT = 10; groundN = gn; set(gn.z < .62f ? Move::Slide : Move::Ground); break; } }
		if (noGrab <= 0 && wl > .3f && airTime > .12f && !kickPending) { V3 n, at; uint8_t f = 0; if (findWall(w, wd, .16f, n, at, f) && dot(n, wd) < -.45f && stamina > .03f) { grabT += dt; if (grabT > .05f) { grabT = 0; wallN = n; onLadder = f & kTriLadder; if (f & kTriFahrt) an(F); else ab(F); set(Move::Climb); v = {}; emit(Ev::Grab, at, n); } } else grabT = 0; }
		break; }
	case Move::Glide: {
		airTime += dt; const V3 fwd = yawDir(yaw); float turnIn, dive; if (len(flat(in.wish)) > .05f) { const float da = wrapPi(yawOf(wd) - yaw); turnIn = clampf(da * 1.6f, -1, 1) * wl; dive = std::cos(da) * wl; if (std::fabs(da) > 2.2f && std::fabs(in.stick.x) < .3f && in.stick.y < -.3f) turnIn = 0; } else { turnIn = 0; dive = 0; }
		bank = damp(bank, turnIn, 4.5f, dt); pitch = damp(pitch, dive, 3.f, dt); yaw = wrapPi(yaw + bank * dt * mix(1.9f, 1.25f, sat(len(flat(v)) / 16)));
		const float ts = pitch > 0 ? mix(9.5f, 14.5f, pitch) : mix(9.5f, 5.5f, -pitch); float sink = pitch > 0 ? mix(-1.55f, -4.6f, pitch * pitch) : mix(-1.55f, -1.25f, -pitch); sink -= std::fabs(bank) * mix(.7f, .4f, e.sail); if (sink < 0) sink *= mix(1.f, .76f, e.sail); float s = len(flat(v)); s = damp(s, ts, 1.1f, dt); s += -v.z * .25f * dt; V3 wnd; if (e.wind) wnd = e.wind->at(p); const float ground = p.z - bodenBei(w, p); if (p.z < 20) wnd *= smooth(kDeepZ, 10, p.z); /* unter dem Fels weht nichts */ wnd *= mix(.22f, .09f, e.sail) * smooth(2, 12, ground);
		const V3 tv = yawDir(yaw) * s + wnd * dt; v.x = tv.x; v.y = tv.y; float lift = up.z; if (const float uh = len(up.xy()); updraftK > 0 && uh > .25f * std::fabs(up.z)) { // schraeger Luftstrom: Steigrate folgt dem Strom, sanft zur Mitte
			const float along = dot(v, norm(flat(up))); lift = std::max(up.z * .25f, up.z / uh * std::max(along, 0.f)) + clampf((upAxis.z - p.z) * .8f, -2.5f, 2.5f); }
		if (swirl > 0 && updraftK > .15f) { // im Schacht nimmt der Wind den Gleiter auf eine Kreisbahn; wer deutlich nach aussen steuert, landet auf der Treppe
			const V3 o = flat(p - upAxis), ro = norm(o, yawDir(yaw)); const float rad0 = len(o), sg = dot(cross(ro, yawDir(yaw)), {0, 0, 1}) >= 0 ? 1.f : -1.f, k = updraftK * (1 - .85f * smooth(.75f, .95f, wl * dot(wd, ro))); const V3 want = V3{-ro.y, ro.x, 0} * (sg * 5.4f) + ro * clampf((swirl - rad0) * 2.4f, -6.f, 4.f); const V3 h = damp(flat(v), want, 7.f * k, dt); v.x = h.x; v.y = h.y; yaw = wrapPi(yaw + wrapPi(yawOf(want) - yaw) * (1 - std::exp(-5.f * k * dt))); bank = damp(bank, sg * .75f, 4.f * k, dt); }
		const float tz = updraftK > 0 ? mix(sink, lift, updraftK) : sink; v.z = damp(v.z, tz, updraftK > 0 ? 2.6f : 2.2f, dt); if (updraftK > 0) { v.x += up.x * updraftK * dt; v.y += up.y * updraftK * dt; } (void)fwd;
		p += (v + wnd) * dt; const V3 v0 = v; depenetrate(w, .06f); if (len(flat(v0)) - len(flat(v)) > 5.f) { set(Move::Air); emit(Ev::GlideClose, p, v); noGrab = .1f; break; }
		if (in.drop || (in.glide && modeTime > .25f) || (jumpBuf > 0 && modeTime > .25f)) { jumpBuf = 0; set(Move::Air); kickUsed = true; airTime = .2f; emit(Ev::GlideClose, p, v); break; }
		{ float gz; V3 gn; uint8_t gm = 0, gf = 0; if (probeGround(w, kStep, .06f, gz, gn, gm, &gf) && p.z <= gz + .08f) { emit(Ev::GlideClose, p, v); if (gf & kTriFahrt) an(F); landImpact = sat(-v.z / 9.f) * .6f + .12f; emit(Ev::Land, {p.x, p.y, gz}, v, landImpact, gm); v = flat(v) * .8f; set(Move::Ground); break; } }
		break; }
	case Move::Climb: {
		V3 n, at; uint8_t f = 0; if (!findWall(w, -wallN, .42f, n, at, f)) { if (in.stick.y > .1f && tryMantle(w)) break; set(Move::Air); airTime = 0; noGrab = .25f; break; }
		if (f & kTriFahrt) an(F); else ab(F); onLadder = f & kTriLadder; wallN = norm(damp(wallN, n, 14, dt)); const V3 nf = norm(flat(wallN), yawDir(yaw + kPi)); turn(yawOf(-nf), 9); const V3 side = norm(cross({0, 0, 1}, -nf)); const V3 upT = norm(V3{0, 0, 1} - wallN * wallN.z);
		if (jumpBuf > 0) { jumpBuf = 0; if (in.stick.y < -.4f || (std::fabs(in.stick.x) < .3f && in.stick.y < .1f)) { v = nf * 4.2f + V3{0, 0, 4.6f}; set(Move::Air); airTime = 0; yaw = yawOf(nf); noGrab = .4f; kickUsed = false; emit(Ev::Jump, p, v); break; } if (stamina > .12f && !onLadder) { stamina -= .09f * e.ease; climbVel = {in.stick.x * 6.f, std::max(.25f, in.stick.y) * 7.5f}; emit(Ev::ClimbLeap, p, upT); } }
		if (in.drop) { set(Move::Air); airTime = 0; noGrab = .5f; v = nf * .8f; break; }
		const float sp = onLadder ? 2.3f : 1.75f * (1.f - .3f * (realmAt(p) == Realm::Valley ? e.wet : 0.f)); const V2 tv{in.stick.x * sp * .85f, in.stick.y * sp}; climbVel = {damp(climbVel.x, tv.x, 7, dt), damp(climbVel.y, tv.y, 7, dt)}; const float mv = len(climbVel); if (!onLadder && mv > .1f) atemT = 0; if (!onLadder) stamina -= dt * (mv > .1f ? .021f * e.ease * (1 + .5f * e.wet) : -.03f); stamina = clampf(stamina, 0, 1); if (stamina <= 0) climbVel = {0, -1.6f};
		if (in.stick.y > .1f && tryMantle(w)) break;
		v = side * climbVel.x + upT * climbVel.y; p += v * dt; { // Abstand zur Wand halten
			const V3 c{p.x, p.y, clampf(at.z, p.z + .5f, p.z + 1.3f)}; const float d = dot(c - at, wallN); p += wallN * clampf((R + .1f) - d, -1.6f * dt, 3.f * dt); }
		{ const V3 v1 = v; depenetrate(w, .1f); v = v1; }
		{ float gz; V3 gn; uint8_t gm = 0; if (in.stick.y < -.1f && probeGround(w, .3f, .05f, gz, gn, gm) && gn.z > .62f && p.z <= gz + .06f) { p.z = gz; set(Move::Ground); v = {}; noGrab = .4f; break; } }
		break; }
	case Move::Swim: {
		if (!wh.in && wh.z < p.z) { set(Move::Air); break; } const float surf = wh.z - 1.28f; const bool under = p.z < surf - .35f; breath = clampf(breath + dt * (under ? -1.f / 45.f : .6f), 0, 1); const float sp = in.sprint ? 3.7f : 2.3f; V3 t = wd * (wl * sp);
		if (in.dive && breath > 0) { t = norm(in.look) * (wl * sp); t.z -= wl < .1f ? 1.7f : .3f; } else if (under) t.z = in.dive ? t.z : (breath <= 0 ? 3.f : 1.3f + (in.jumpHeld ? 1.2f : 0)); else t.z = (surf - p.z) * 5.f; t += wh.flow * .5f; v = damp(v, t, 3.4f, dt); if (wl > .05f) turn(yawOf(wd), 4); p += v * dt; if (p.z > surf + .05f && !in.dive) p.z = damp(p.z, surf, 10, dt);
		if (jumpBuf > 0 && !under) { jumpBuf = 0; V3 n, at; uint8_t f = 0; wallN = -yawDir(yaw); if (findWall(w, yawDir(yaw), .5f, n, at, f)) { wallN = n; if (tryMantle(w)) break; } v.z = 6.2f; p.z += .3f; set(Move::Air); airTime = 0; emit(Ev::Surface, {p.x, p.y, wh.z}, v); break; }
		const V3 v1 = v; depenetrate(w, .05f); if (!under && wl > .4f && len(v) < len(v1) * .55f) { V3 n, at; uint8_t f = 0; if (findWall(w, wd, .3f, n, at, f)) { wallN = n; if (tryMantle(w)) break; if (dot(n, wd) < -.4f) { set(Move::Climb); v = {}; emit(Ev::Grab, at, n); break; } } }
		{ float gz; V3 gn; uint8_t gm = 0; if (probeGround(w, kStep, .12f, gz, gn, gm) && wh.z - gz < 1.12f && gn.z > .62f) { set(Move::Ground); p.z = std::max(p.z, gz); emit(Ev::Surface, {p.x, p.y, wh.z}, v); } else if (gz > -1e8f && p.z < gz) p.z = gz; }
		kickUsed = false; stamina = clampf(stamina + dt * .06f, 0, 1); break; }
	case Move::Swing: {
		airTime += dt; v.z -= kGravity * fernSchwere(p) * dt; v += wd * (wl * 6.5f * dt); if (in.sprint) swingRope = std::max(2.2f, swingRope - 5.f * dt); if (jumpBuf > 0) { jumpBuf = 0; release(); break; }
		p += v * dt; const V3 d = hand() - swingAnchor; const float L = len(d); if (L > swingRope) { const V3 n = d * (1.f / L); p -= n * std::min(L - swingRope, 9.f * dt + .002f); const float vn = dot(v, n); if (vn > 0) v -= n * vn; } v = clampLen(v, 24.f) * (1 - .04f * dt); if (len(flat(v)) > 1.f) turn(yawOf(v), 5);
		depenetrate(w, .06f); { float gz; V3 gn; uint8_t gm = 0; if (v.z <= .1f && modeTime > .3f && probeGround(w, kStep, .04f, gz, gn, gm) && p.z <= gz + .05f && gn.z > .62f) { emit(Ev::Land, {p.x, p.y, gz}, v, .2f, gm); v.z = 0; set(Move::Ground); } } break; }
	default: break;
	}
	// Weltgrenze: Gegenwind am Seil, sichere Rueckkehr aus dem Wolkenmeer
	if (const Fern ort = fernAt(p); ort != Fern::Kein) { // Orte hinter den Portalen: eigener Rand, eigener Grund
		const FernDef& D = fernDef(ort); const V2 q = p.xy() - D.mid; const float over = len(q) - D.rand; if (over > 0) { const V3 in2 = norm(V3{-q.x, -q.y, 0}); if (dot(v, in2) < 30.f) v += in2 * (std::min(34.f, 5.f + over * 1.2f) * dt); if (mode == Move::Glide) turn(yawOf(in2), 2.5f); }
		if (p.z < D.grund) { emit(Ev::Respawn, p); p = lastSafe + V3{0, 0, .1f}; v = {}; mit = false; set(Move::Air); airTime = 0; }
	} else { const Realm W = realmAt(p); const float r = len(p.xy()), over = W == Realm::Sky ? r - kSkyR : W == Realm::Deep ? r - kDeepR : landRim(p).over; if (W == Realm::Valley && p.z > kLandSky && outerAt(p.x, p.y) && v.z > 0) v.z = damp(v.z, 0, 6.f * smooth(kLandSky, kLandSkyTop, p.z), dt); if (over > 0) { const V3 in2 = norm(flat(-p)); if (dot(v, in2) < 30.f) v += in2 * (std::min(34.f, 5.f + over * 1.2f) * dt); if (mode == Move::Glide) turn(yawOf(in2), 2.5f); }
	  if (W == Realm::Deep ? p.z < kDeepFloor : p.z < layout::kCloudSea - 14.f && !inChasm(p)) { emit(Ev::Respawn, p); p = lastSafe + V3{0, 0, .1f}; v = {}; mit = false; set(Move::Air); airTime = 0; } }
	if (mode != Move::Swim) breath = clampf(breath + dt * .5f, 0, 1);
	if (mode != Move::Glide) { bank = damp(bank, 0, 6, dt); pitch = damp(pitch, 0, 6, dt); }
}

MoveInput Walker::drive(const Mover& m, float dt, bool run) {
	MoveInput in; in.walk = !run; if (done()) return in; V3 d = path[i] - m.p; const float dh = len(flat(d)); const bool last = i + 1 == path.size();
	if (dh < (last ? .22f : .42f) && std::fabs(d.z) < 1.1f) { ++i; best = 1e9f; stuck = 0; if (done()) return in; d = path[i] - m.p; }
	const float D = len(d); if (D < best - .05f) { best = D; stuck = 0; } else stuck += dt; if (stuck > 4.f) failed = true; in.wish = norm(flat(d)) * (last ? clampf(dh * 1.6f, .25f, 1.f) : 1.f);
	if (agile && m.mode == Move::Climb && !m.onLadder) in.drop = true; // Bewohner klettern nicht: loslassen und aussen herum
	if (agile && stuck > .6f) { const float side = std::fmod(stuck, 1.8f) < 1.1f ? 1.1f : -1.1f; in.wish = rot(qYaw(side), in.wish); if (m.grounded() && std::fmod(stuck, 1.2f) > 1.f) in.jump = in.jumpHeld = true; } return in;
}

} // namespace aether
