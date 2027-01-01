// Reiten auf dem Sonnengreif: traben, abheben, fliegen, stuerzen, landen, dazu der wilde erste Ritt.
// p ist der Fusspunkt des Greifs. Tempo laeuft entlang der Bahn (rideV), pitch ist ihr Winkel, bank die Kurvenlage.
#include "Aether/Fern.h"
#include "Aether/Greif.h"
#include "Aether/Hollow.h"
#include "Aether/Layout.h"
#include "Aether/Mover.h"
#include "Aether/Outer.h"

namespace aether {
// ------------------------------------------------------------------ Erster Ritt: steil hinauf, drei Kreise mit Haken, zurueck in den Horst
V3 wildBahn(float t) {
	const float u = sat(t / kWildLen), a = .9f + u * kTau * 2.6f, r = 30.f * smooth(0, .16f, u) * (1 - smooth(.84f, 1.f, u)) + 5.f * std::sin(t * .9f) * smooth(.12f, .25f, u) * (1 - smooth(.72f, .86f, u));
	const float hoch = 30.f * smooth(0, .20f, u) * (1 - smooth(.80f, 1.f, u)) + 7.f * std::sin(t * 1.15f) * smooth(.18f, .3f, u) * (1 - smooth(.68f, .82f, u));
	return horstP() + yawDir(a) * r + V3{0, 0, std::max(0.f, hoch)};
}
float wildWurf(float t) { // jeder Wurf kuendigt sich an: er schwillt an, haelt kurz und laesst los, dazwischen ist Ruhe
	static const float beginn[] = {2.f, 4.6f, 7.f, 9.2f, 11.6f, 13.6f, 15.8f}, seite[] = {1, -1, 1, 1, -1, 1, -1}; float w = 0;
	for (int i = 0; i < 7; ++i) w += seite[i] * bump(t, beginn[i], beginn[i] + .7f, beginn[i] + 1.75f) * (.85f + .05f * float(i)); return w;
}

void Mover::mount(V3 at, float y, bool air, bool wild, float kraft) { p = at; yaw = y; rideAir = air || wild; rideV = std::max(0.f, dot(flat(v), yawDir(y))); if (air) rideV = std::max(rideV, 9.f); rideKraft = kraft; rideFlap = air ? 1.f : 0.f; rideWild = wild ? 0.f : -1.f; rideBal = 0; bank = pitch = 0; onLadder = false; kickPending = false; driveT = -1; rideHinten = false; set(Move::Ride); modeTime = 0; if (!air) v = {}; emit(Ev::RideOn, p + V3{0, 0, 1.f}, yawDir(y), wild ? 1.f : 0.f); }
bool Mover::dismount(const World& w) {
	if (mode != Move::Ride || rideAir || rideWild >= 0) return false; const V3 f = yawDir(yaw), l{f.y, -f.x, 0}; V3 to = p; const float s = rideHinten ? -1.f : 1.f; for (const V3 d : {l * (1.7f * s), l * (-1.7f * s), f * -2.6f, f * 2.6f, V3{}}) { // links absitzen (wer hinten sitzt: rechts), sonst dort, wo Platz ist
		const RayHit h = w.col.ray(p + d + V3{0, 0, 2.f}, {0, 0, -1}, 3.6f); if (!h.hit || h.n.z < .62f || w.col.ray(p + V3{0, 0, 1.f}, norm(d, {0, 0, 1}), std::max(.1f, len(d))).hit) continue; cs.clear(); w.col.capsule(h.p + V3{0, 0, .5f + R}, h.p + V3{0, 0, H - R}, R, cs); bool frei = true; for (const Contact& c : cs) frei &= c.depth < .04f; if (frei) { to = h.p; break; } }
	emit(Ev::RideOff, p + V3{0, 0, 1.f}, yawDir(yaw)); p = to; groundZ = to.z; v = {}; rideV = 0; set(Move::Ground); coyote = 0; noGrab = .4f; return true;
}
void Mover::absprung(V3 f, float seite) { // das Segel geht im selben Zug auf
	emit(Ev::RideOff, p + V3{0, 0, 1.5f}, f); p += V3{0, 0, 2.6f} + V3{-f.y, f.x, 0} * seite; rideAir = false; set(Move::Glide); v = f * std::min(14.f, std::max(7.f, rideV)) + V3{0, 0, 2.f}; pitch = bank = 0; emit(Ev::GlideOpen, p, v);
}
void Mover::mitreiten(const Mover& l) {
	p = l.p; v = l.v; yaw = l.yaw; bank = l.bank; pitch = l.pitch; rideAir = l.rideAir; rideV = l.rideV; rideFlap = l.rideFlap; rideKraft = l.rideKraft; rideWild = -1; rideBal = 0; mit = l.mit; mitR = l.mitR; mitW = l.mitW; groundZ = l.groundZ; groundN = l.groundN; groundMat = l.groundMat;
}
void Mover::uebernehmen() { rideHinten = false; rideWild = -1; rideBal = 0; rideV = std::max(rideAir ? 9.f : 0.f, len(v)); }
// Leib gegen die Welt: Brust und Schultern, die Beine federn darunter weg
void Mover::rideHit(const World& w) {
	const float lo = rideAir ? 1.f : 1.25f; for (int it = 0; it < 4; ++it) { cs.clear(); w.col.capsule(p + V3{0, 0, lo + (rideAir ? 0.f : .25f)}, p + V3{0, 0, 2.5f}, kReitR, cs); const Contact* b = nullptr; for (const Contact& c : cs) if (!b || c.depth > b->depth) b = &c; if (!b || b->depth < 1e-4f) return;
		V3 n = b->n; if (!rideAir && n.z > -.3f) { n.z = 0; n = norm(n, b->n); } p += n * (b->depth + 1e-4f); const float vn = dot(v, n); if (vn < 0) { v -= n * vn; const float hart = -vn; if (hart > 9 && rideAir) emit(Ev::Land, p + V3{0, 0, 1.5f}, v, sat(hart / 30.f), b->mat); rideV = std::max(rideAir ? 5.f : 0.f, std::min(rideV, len(v))); } }
}

void Mover::rideOn(float dt, const MoveInput& in, const MoveEnv& e, V3 up) {
	const World& w = *e.world; const float wl = std::min(1.f, len(in.wish)); const V3 wd = norm(flat(in.wish), yawDir(yaw)); breath = 1; stamina = std::min(1.f, stamina + dt * .12f); kickUsed = false; airTime = 0; groundN = {0, 0, 1}; dashBuf = 0;
	if (rideHinten) { jumpBuf = 0; if (in.glide && rideAir && modeTime > .5f && e.gliderUnlocked) absprung(yawDir(yaw), 1.4f); return; } // hinten lenkt niemand, aber abspringen darf man
	auto turn = [&](float to, float rate) { yaw = wrapPi(yaw + clampf(wrapPi(to - yaw), -rate * dt, rate * dt)); };
	if (rideWild >= 0) { // wilder Ritt: die Bahn gehoert ihm, das Gleichgewicht dem Reiter
		const V3 was = p; rideWild += dt; const float t = rideWild, wurf = wildWurf(t); const V3 q = wildBahn(t); p = mix(p, q, 1 - std::exp(-9.f * dt)); v = damp(v, (p - was) * (1 / std::max(dt, 1e-4f)), 12, dt); if (len(flat(v)) > 1.f) turn(yawOf(v), 3.2f); rideV = len(v);
		pitch = damp(pitch, std::atan2(v.z, std::max(1.f, len(flat(v)))), 4, dt); bank = damp(bank, wurf * 1.05f, 6, dt); rideFlap = damp(rideFlap, v.z > 0 ? 1.f : .35f, 4, dt); // kippt nach rechts, und der Reiter rutscht nach rechts: links halten
		rideBal += (wurf * 1.25f + rideBal * .40f + clampf(in.stick.x, -1, 1) * .80f) * dt; if (std::fabs(wurf) < .05f && std::fabs(in.stick.x) < .2f) rideBal = damp(rideBal, 0, 2.4f, dt); rideBal = clampf(rideBal, -1.05f, 1.05f);
		if (std::fabs(rideBal) >= 1.f) { const V3 f = yawDir(yaw), s = V3{-f.y, f.x, 0} * (rideBal > 0 ? 1.f : -1.f); const float g = rideBal; p += V3{0, 0, 2.f} + s * 1.2f; v = v * .4f + s * 4.5f + V3{0, 0, 4.f}; rideWild = -1; rideAir = false; rideBal = 0; set(Move::Air); airTime = .2f; noGrab = .4f; emit(Ev::RideOff, p, s, g > 0 ? 1.f : -1.f); return; }
		if (rideWild >= kWildLen) { rideWild = -1; rideBal = 0; rideAir = false; rideV = 0; v = {}; pitch = 0; p = horstP(); emit(Ev::WingDown, p, yawDir(yaw), .4f); } return;
	}
	float gz; V3 gn; uint8_t gm = 0, gf = 0; const float dach = realmAt(p) == Realm::Valley && outerAt(p.x, p.y) ? kLandSkyTop - 3.f : kReitDach;
	const Fahrt& F = w.col.fahrt; if (mit && rideAir) { rideV = std::min(42.f, rideV + std::max(0.f, dot(F.tempo(p), yawDir(yaw)))); ab(F); }
	if (!rideAir) { // Trab und Lauf: er geht dorthin, wohin er schaut
		const float da = wrapPi(yawOf(wd) - yaw), sp = in.sprint && rideKraft > .02f ? kReitLauf : in.walk ? 2.f : kReitTrab; if (wl > .05f) turn(yawOf(wd), mix(3.6f, 1.9f, sat(rideV / kReitLauf))); bank = damp(bank, wl > .05f ? clampf(da, -1, 1) * .28f * sat(rideV / 9.f) : 0.f, 5, dt); pitch = damp(pitch, 0, 6, dt); rideFlap = damp(rideFlap, 0, 5, dt);
		const float ziel = wl * sp * mix(1.f, .25f, smooth(.6f, 1.9f, std::fabs(da))), ac = ziel > rideV ? 13.f : 19.f; rideV += clampf(ziel - rideV, -ac * dt, ac * dt); rideKraft = clampf(rideKraft + dt * (in.sprint && wl > .1f ? .02f : wl > .1f ? .055f : .085f), 0, 1);
		const float up0 = .85f; if (!probeGround(w, up0, .75f, gz, gn, gm, &gf)) { rideAir = true; rideV = std::max(rideV, 8.f); pitch = -.12f; emit(Ev::WingUp, p, yawDir(yaw), .4f); return; } if (gf & kTriFahrt) an(F); else ab(F); // ueber die Kante: die Fluegel gehen von selbst auf
		groundN = gn; groundMat = gm; groundZ = gz; const V3 was = p, f = yawDir(yaw), q{-f.y, f.x, 0}; const float vor = rideV; bool steil = false; v = f * rideV; p += v * dt; float z2; V3 n2; uint8_t m2 = 0, f2 = 0; if (probeGround(w, up0, .75f, z2, n2, m2, &f2)) { if (n2.z < .62f && z2 > gz + .01f) { const RayHit d = w.col.ray(was + f * 1.3f + V3{0, 0, 2.2f}, {0, 0, -1}, 4.f); steil = !d.hit || d.n.z < .62f || d.p.z > gz + 1.05f; } if (steil) { p = was; rideV *= .5f; } /* zu steil fuer Pranken mit Reiter: abheben. Ueber einen Stein steigt er weg */ else gz = z2; } p.z = std::fabs(gz - p.z) < .02f ? gz : damp(p.z, gz, 16, dt);
		rideHit(w); if (wl > .05f && vor > .1f && (steil || rideV < vor * .93f)) { // steht etwas im Weg, geht er auf der freien Seite daran vorbei; vor einer Wand bleibt er stehen
			for (const float s : {da < -.05f ? -1.f : 1.f, da < -.05f ? 1.f : -1.f}) { const V3 o = p + V3{0, 0, 1.5f}; if (w.col.ray(o, q * s, 2.7f).hit || w.col.ray(o + q * (s * 2.2f), f, 3.f).hit) continue; const RayHit d = w.col.ray(o + q * (s * 2.2f) + f * 1.6f, {0, 0, -1}, 3.2f); if (!d.hit || d.n.z < .62f || d.p.z > p.z + 1.05f) continue; const V3 da2 = p; p += q * (s * std::clamp(vor, 1.5f, 4.f) * dt); rideHit(w); if (distXY(p, da2) > 1e-4f) rideV = std::max(rideV, std::min(vor, 3.4f)); break; } }
		safeT += dt; const float tief = waterZ - p.z; if (safeT > .5f && gn.z > .75f && tief < .3f && !(gf & kTriMoving) && fernSicher(p)) { safeT = 0; lastSafe = p; }
		const bool nass = tief > 1.15f; if ((jumpBuf > 0 && modeTime > .3f && rideKraft > .04f) || nass) { jumpBuf = 0; rideAir = true; rideV = std::max(rideV, 9.f); pitch = .62f; rideFlap = 1; rideKraft = std::max(nass ? .05f : 0.f, rideKraft - .05f); p.z += .1f; emit(Ev::WingUp, p, yawDir(yaw), 1, gm); } return;
	}
	// Flug
	if (in.glide && modeTime > .5f && e.gliderUnlocked) { absprung(yawDir(yaw), 0); return; }
	const RayHit unten = w.col.ray(p + V3{0, 0, 1.f}, {0, 0, -1}, 46.f); const float hoehe = unten.hit ? unten.t - 1.f : 99.f, ueberW = waterZ > -1e8f ? p.z - waterZ : 99.f; const bool matt = rideKraft <= 0;
	const bool hoch = in.jumpHeld && !matt, sturz = in.dive && !hoch, eilig = in.sprint && wl > .1f && !matt && !sturz, ruhig = wl < .05f && !hoch && !sturz; const float thermik = up.z > 0 ? updraftK : 0.f;
	float th = hoch ? .72f : sturz ? -1.05f : matt ? -.20f : ruhig ? mix(-.34f, -.22f, smooth(9.f, 20.f, hoehe)) : 0.f, tempo = hoch ? std::max(13.5f, std::min(rideV, 22.f)) : sturz ? kReitSturz : matt ? 13.f : eilig ? kReitEile : ruhig ? mix(5.5f, 11.f, smooth(4.f, 14.f, hoehe)) : kReitFlug;
	if (!hoch && unten.hit && unten.n.z > .5f) th = std::max(th, -std::max(.10f, (hoehe - .2f) / std::max(6.f, rideV * .62f))); // kurz ueber dem Boden faengt er sich selbst ab
	if (ruhig && unten.hit && hoehe < 9.f && (unten.flags & kTriFahrt) && unten.n.z > .5f) { const V3 landV = F.tempo(unten.p), rel = v - landV; const float sinkt = landV.z - (unten.n.x * rel.x + unten.n.y * rel.y) / unten.n.z; th += clampf(sinkt / std::max(5.f, rideV), -.45f, .20f); tempo = std::max(4.f, len(flat(landV)) + mix(.6f, 4.f, smooth(1.f, 7.f, hoehe)));  if (len2(flat(landV)) > 1) turn(yawOf(landV), 1.6f * smooth(9.f, 3.f, hoehe)); } // ueber dem Wal: sinkt relativ zum Ruecken, der unter ihm wegzieht und nach vorn abfaellt, wird so langsam wie er und dreht sich in seinen Weg
	if (ueberW < 2.5f && !hoch) th = std::max(th, clampf((.9f - ueberW) * .5f, -.4f, .35f)); if (p.z > dach - 14.f) th = std::min(th, .62f * smooth(dach, dach - 14.f, p.z));
	const float da = wrapPi(yawOf(wd) - yaw); bank = damp(bank, wl > .05f ? clampf(da * 1.35f, -1, 1) * wl : ruhig && hoehe > 12.f ? (bank < 0 ? -.30f : .30f) : 0.f, wl > .05f || hoehe <= 12.f ? 3.4f : .9f, dt); /* wer loslaesst, sinkt in weiten Kreisen, statt davonzutreiben */ yaw = wrapPi(yaw + bank * dt * mix(1.75f, 1.0f, sat(rideV / 32.f)));
	pitch = damp(pitch, th, th > pitch ? 2.6f : 2.1f, dt); rideV = damp(rideV, tempo, tempo > rideV ? .95f : .42f, dt); rideV = clampf(rideV - 6.5f * std::sin(pitch) * (sturz ? 1.f : .55f) * dt, 4.f, 42.f); rideFlap = damp(rideFlap, hoch ? 1.f : eilig ? .85f : sturz || thermik > .4f ? 0.f : ruhig ? .5f : rideV < kReitFlug - 1.5f ? .55f : .18f, 3.5f, dt);
	const float kost = hoch ? mix(.046f, .012f, sat((rideV - 14.f) / 10.f)) : eilig ? .030f : sturz ? -.018f : .0095f; rideKraft = clampf(rideKraft - (kost > 0 ? kost * e.ease * (1 - thermik) : kost) * dt + thermik * .05f * dt, 0, 1); // im Aufwind ruht er sich aus
	v = yawDir(yaw) * (std::cos(pitch) * rideV) + V3{0, 0, std::sin(pitch) * rideV}; if (thermik > 0) v.z += up.z * .75f * thermik; if (p.z > dach && v.z > 0) v.z = 0;
	const V3 was = p; p += v * dt; rideHit(w); if (len(p - was) < rideV * dt * .25f && rideV > 6) pitch = damp(pitch, .5f, 6, dt); // haengt er an einer Wand, zieht er hoch
	if (waterZ > -1e8f && p.z < waterZ + .25f && w.waterAt(p + V3{0, 0, .1f}).in) { p.z = damp(p.z, waterZ + .25f, 12, dt); pitch = std::max(pitch, 0.f); } // Wasser traegt ihn nicht, er streift darueber hin
	else if (v.z <= 1.f && modeTime > .4f && probeGround(w, .9f, std::max(.10f, -v.z * dt + .06f), gz, gn, gm, &gf) && p.z <= gz + .12f) { if (gn.z > .70f) { if (gf & kTriFahrt) an(F); const float hart = sat((-v.z - 2.f) / 14.f); p.z = gz; rideAir = false; rideV = std::min(kReitLauf, len(flat(v))); groundN = gn; groundZ = gz; emit(Ev::WingDown, {p.x, p.y, gz}, v, hart, gm); } else { p.z = std::max(p.z, gz + .02f); pitch = std::max(pitch, .25f); } } // zu steil zum Stehen
	// Rand der Welt: Gegenwind, unter dem Wolkenmeer ist Schluss
	if (fernAt(p) == Fern::Kein) { const Realm W = realmAt(p); const float over = W == Realm::Sky ? len(p.xy()) - kSkyR : landRim(p).over; if (over > 0) { const V3 in2 = norm(flat(-p)); turn(yawOf(in2), 2.5f); p += in2 * (std::min(40.f, 4.f + over * 1.6f) * dt); } if (W == Realm::Valley && p.z < layout::kCloudSea + 2.f && !inChasm(p)) { p.z = damp(p.z, layout::kCloudSea + 2.5f, 6, dt); pitch = std::max(pitch, .1f); } }
}
} // namespace aether
