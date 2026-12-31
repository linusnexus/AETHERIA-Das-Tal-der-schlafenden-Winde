// Ruhige Haltung der neun Helden: das Gewicht liegt auf einem Bein, die Huefte kippt, die Schultern halten dagegen, die Haende haben einen Ort.
#include "Aether/HeroStage.h"
#include "Aether/Wear.h"

namespace aether {
namespace {
using B = BodyBone;
enum class Hold : uint8_t { Hang /* haengt */, Belt /* Daumen im Guertel */, Hip /* in die Huefte gestemmt */, Strap /* am Kragen */, Rear /* hinter dem Ruecken */, Fold /* vor dem Bauch uebereinander */, Cross /* verschraenkt, kommt aus bodyStance */ };
struct Way { float side /* 1: rechtes Bein traegt */, shift, tilt, turn, out, fore, toe /* freier Fuss */, twist, yaw, nod, roll /* Kopf */; Hold hand[2]; };
const Way& way(int who) { static const Way w[] = {
	/* Seline */ {1, .046f, .085f, .13f, .035f, .10f, .34f, -.05f, -.02f, .00f, .07f, {Hold::Hip, Hold::Hang}},
	/* Risch  */ {-1, .026f, .035f, -.07f, .085f, .05f, .30f, .02f, .10f, .05f, -.03f, {Hold::Belt, Hold::Belt}},
	/* Zora   */ {-1, .050f, .100f, -.20f, .060f, .09f, .42f, .08f, .04f, -.05f, -.09f, {Hold::Hang, Hold::Hip}},
	/* Elio   */ {1, .022f, .030f, .10f, .010f, .05f, .18f, -.02f, -.12f, -.03f, .04f, {Hold::Fold, Hold::Fold}},
	/* Aita   */ {-1, .040f, .070f, .12f, .050f, .12f, .36f, -.06f, -.16f, .02f, .05f, {Hold::Cross, Hold::Cross}},
	/* Melk   */ {1, .030f, .045f, -.12f, .020f, .11f, .30f, .03f, .14f, .07f, .06f, {Hold::Rear, Hold::Strap}},
	/* Eibe   */ {1, .040f, .075f, .16f, .008f, .13f, .24f, -.07f, .06f, -.06f, .05f, {Hold::Hang, Hold::Hip}},
	/* Borgu  */ {-1, .024f, .020f, .06f, .085f, .04f, .36f, .05f, -.05f, .08f, .02f, {Hold::Hang, Hold::Belt}},
	/* Zinna  */ {1, .022f, .035f, -.05f, .080f, .05f, .38f, -.04f, .03f, -.09f, -.03f, {Hold::Hip, Hold::Belt}}};
	return w[size_t(std::clamp(who, 0, int(std::size(w)) - 1))]; }
Quat rx(float a) { return Quat::axis({1, 0, 0}, a); }
Quat limb(V3 dir, V3 front) { const V3 Z = -norm(dir, {0, 0, -1}); V3 X = front - Z * dot(front, Z); X = norm(X, norm(cross(V3{0, 1, 0}, Z), {1, 0, 0})); return lookQuat(X, Z); }
Quat palmQuat(V3 fingers, V3 palm, int i) { const V3 Z = -norm(fingers, {0, 0, -1}); V3 Y = palm * (i ? -1.f : 1.f); Y = norm(Y - Z * dot(Y, Z), {0, 1, 0}); return lookQuat(cross(Y, Z), Z); } // Daumen ist +X, Finger zeigen nach -Z
V3 joint(V3 a, V3 e, float la, float lb, V3 pole) { const V3 d = e - a; const float L = clampf(len(d), 1e-3f, (la + lb) * .9995f); const V3 u = norm(d); const float ca = clampf((la * la + L * L - lb * lb) / (2 * la * L), -1, 1); V3 p = pole - u * dot(pole, u); p = norm(p, {1, 0, 0}); return a + u * (la * ca) + p * (la * std::sqrt(std::max(0.f, 1 - ca * ca))); }
Xf rel(const Xf& a, const Xf& b) { return {a.toLocal(b.p), (a.q.inv() * b.q).normalized()}; }
Hold holdOf(const HeroCalm& c, int i) { const Hold h = way(c.who).hand[i]; if (c.cape && h == Hold::Hip) return Hold::Hang; return c.plain && h != Hold::Hip && h != Hold::Belt ? Hold::Hang : h; }
} // namespace

Stance HeroCalm::base() const { return !plain && way(who).hand[0] == Hold::Cross ? Stance::Verschraenkt : Stance::Stand; }
uint8_t HeroCalm::loose() const { uint8_t r = 0; for (int i = 0; i < 2; ++i) if (holdOf(*this, i) == Hold::Hang) r |= uint8_t(1 << i); return r; }

// Aeusserster Stoff (sonst Haut) in Richtung des Winkels auf dieser Hoehe, in Ruhelage. Aermel und Haende zaehlen nicht
void HeroCalm::seek(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth) {
	const V3 hip = f.rest[size_t(B::Pelvis)].p, waist = f.rest[size_t(B::Spine1)].p, top = f.rest[size_t(B::Spine3)].p; const float S = f.height / kOldTall;
	for (int i = 0; i < 2; ++i) { const Hold h = holdOf(*this, i); found[i] = false; if (h == Hold::Hang || h == Hold::Cross) continue; const float s = i ? 1.f : -1.f;
		const float deg = h == Hold::Belt ? 40 : h == Hold::Hip ? 78 : h == Hold::Strap ? 24 : h == Hold::Rear ? 166 : 4, z = h == Hold::Strap ? top.z + .035f * S : h == Hold::Belt ? waist.z - .035f * S : h == Hold::Hip ? waist.z - .005f * S : waist.z + .015f * S;
		const float a = deg * kPi / 180; const V3 d{std::cos(a), std::sin(a) * s, 0}, o{mix(hip.x, waist.x, .7f), 0, z}, q{-d.y, d.x, 0}; float far = 0;
		for (const SkinMesh* m : {skin, static_cast<const SkinMesh*>(cloth)}) if (m && !m->lod.empty()) for (const SkinVertex& v : m->lod[0].v) { const V3 r = v.p - o; if (std::fabs(r.z) > .030f * S || std::fabs(dot(r, q)) > .035f * S) continue; float arm = 0; for (int k = 0; k < 4; ++k) if (v.b[k] >= uint8_t(B::ClavicleL) && v.b[k] <= uint8_t(B::PinkyR3)) arm += v.w[k]; if (arm > .5f) continue; far = std::max(far, dot(r, d)); }
		if (far > .02f) { spot[i] = o + d * far; out[i] = d; found[i] = true; } }
}

void HeroCalm::apply(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth, const Xf& at, float t, std::vector<Xf>& p, Face& face) {
	if (p.size() < size_t(kBodyBones)) return; const void* k = cloth ? static_cast<const void*>(cloth) : &f; if (const int ask = who * 2 + (plain ? 1 : 0); k != seen || ask != asked) { seek(f, skin, cloth); seen = k; asked = ask; }
	const Way& w = way(who); const float S = f.height / kOldTall; const V3 vor = rot(at.q, {1, 0, 0}), rechts = rot(at.q, {0, 1, 0}), up{0, 0, 1}; const float breathe = std::sin(t * .33f + float(who) * 1.7f);
	auto I = [](B b) { return size_t(b); }; auto turn = [&](B from, int hi, Quat q) { const V3 o = p[I(from)].p; for (int i = int(from); i <= hi; ++i) { p[size_t(i)].p = o + rot(q, p[size_t(i)].p - o); p[size_t(i)].q = (q * p[size_t(i)].q).normalized(); } }; const int last = int(B::PinkyR3);
	Xf hipTo[2], foot[2], ball[2]; float la[2], lb[2]; for (int i = 0; i < 2; ++i) { hipTo[i] = rel(p[I(B::Pelvis)], p[I(onSide(B::ThighL, i))]); foot[i] = p[I(onSide(B::FootL, i))]; ball[i] = rel(foot[i], p[I(onSide(B::BallL, i))]); la[i] = dist(f.bone(onSide(B::ThighL, i)).p, f.bone(onSide(B::CalfL, i)).p); lb[i] = dist(f.bone(onSide(B::CalfL, i)).p, f.bone(onSide(B::FootL, i)).p); }
	// Fuesse: der tragende bleibt, der freie steht vor und nach aussen
	const int carry = w.side > 0 ? 1 : 0; for (int i = 0; i < 2; ++i) { const float s = i ? 1.f : -1.f, free = i == carry ? 0.f : 1.f; foot[i].p += rechts * (s * S * w.out * free) + vor * (S * w.fore * (free - .25f)); foot[i].q = (Quat::axis(up, s * mix(.10f, w.toe, free)) * foot[i].q).normalized(); }
	// Becken: zur tragenden Seite, dort hoeher. Die Hoehe folgt dem fast gestreckten Standbein
	const float th = w.side * w.tilt * (1 + .06f * breathe); { const V3 go = rechts * (w.side * w.shift * S * (1 + .08f * breathe)); for (int i = int(B::Pelvis); i <= last; ++i) p[size_t(i)].p += go; } const Quat lean = Quat::axis(vor, th); turn(B::Pelvis, last, Quat::axis(up, w.turn) * lean);
	{ const V3 h = (p[I(B::Pelvis)] * hipTo[carry]).p, q = foot[carry].p; const float L = (la[carry] + lb[carry]) * .9965f, side2 = sqr(h.x - q.x) + sqr(h.y - q.y), dz = q.z + std::sqrt(std::max(.01f, L * L - side2)) - h.z; for (int i = int(B::Pelvis); i <= last; ++i) p[size_t(i)].p.z += dz; }
	for (int i = 0; i < 2; ++i) { const V3 a = (p[I(B::Pelvis)] * hipTo[i]).p, e = foot[i].p; V3 zeh = rot(foot[i].q, {1, 0, 0}); zeh.z = 0; const V3 front = norm(norm(zeh, vor) + vor * .4f), kn = joint(a, e, la[i], lb[i], front); p[I(onSide(B::ThighL, i))] = {a, limb(kn - a, front)}; p[I(onSide(B::CalfL, i))] = {kn, limb(e - kn, front)}; p[I(onSide(B::FootL, i))] = foot[i]; p[I(onSide(B::BallL, i))] = foot[i] * ball[i]; }
	// Rumpf haelt dagegen, der Kopf steht wieder fast gerade
	const Quat back = Quat::axis(vor, -th * .72f); turn(B::Spine1, last, back); turn(B::Spine2, last, Quat::axis(up, w.twist * .5f - w.turn * .3f)); turn(B::Spine3, last, Quat::axis(vor, -th * .75f) * Quat::axis(up, w.twist * .5f)); const float left = w.turn * .7f + w.twist; // so weit ist der Brustkorb weggedreht
	turn(B::Neck, int(B::Head), Quat::axis(vor, th * .30f) * Quat::axis(up, -left * .4f + w.yaw * .4f)); turn(B::Head, int(B::Head), Quat::axis(up, -left * .6f + w.yaw * .6f) * Quat::axis(rechts, w.nod) * Quat::axis(vor, th * .2f + w.roll)); face.lookYaw = clampf(face.lookYaw - w.yaw * .85f, -.4f, .4f); face.lookPitch = clampf(face.lookPitch + w.nod * .6f, -.3f, .3f);
	{ const V3 weg = rechts * (-.9f * dot(p[I(B::Head)].p - at.p, rechts)); for (int i = int(B::Pelvis); i < kBodyBones; ++i) p[size_t(i)].p += weg; } // der Kopf bleibt ueber dem Platz, darauf schaut die Kamera
	// Haende
	for (int i = 0; i < 2; ++i) {
		if (!found[i]) continue; const Hold h = holdOf(*this, i); const float s = i ? 1.f : -1.f; const B U = onSide(B::UpperArmL, i), L = onSide(B::LowerArmL, i), H = onSide(B::HandL, i), an = h == Hold::Strap ? B::Spine3 : h == Hold::Belt || h == Hold::Hip ? B::Pelvis : B::Spine1;
		const Xf now{p[I(an)].p, (p[I(an)].q * f.rest[I(an)].q.inv()).normalized()}; const V3 r0 = f.rest[I(an)].p; auto D = [&](V3 d) { return rot(now.q, d); }; const V3 n = D(out[i]), hin = D(norm(V3{-out[i].y, out[i].x, 0}) * -s) /* am Leib entlang nach vorn zur Mitte */, tief = D({0, 0, -1}); const V3 x = now.p + D(spot[i] - r0);
		V3 F, N = -n, pole; float curl = .3f, daumen = .3f, luft = .012f; switch (h) {
		case Hold::Belt: F = tief * .90f + hin * .34f; pole = -vor * .8f + rechts * (s * .75f) + tief * .35f; curl = .42f; daumen = .1f; luft = .016f; break;
		case Hold::Hip: F = hin * .80f + tief * .52f; pole = rechts * s - vor * .55f; curl = .34f; daumen = .1f; luft = .010f; break;
		case Hold::Strap: F = hin * .72f - tief * .62f; pole = tief + rechts * (s * .55f) - vor * .2f; curl = .85f; daumen = .5f; luft = .020f; break;
		case Hold::Rear: F = -hin * .90f + tief * .40f; N = n; pole = rechts * s - vor * .7f; curl = .45f; break;
		default: F = hin * .93f + tief * .36f; pole = rechts * (s * .45f) + tief - vor * .45f; curl = .30f; luft = i ? .012f : .042f; break; }
		const V3 palm = heroPalm(f, i); const Quat hq = palmQuat(F, N, i); const V3 fest{palm.x, palm.y * .30f, palm.z}; V3 to = x + n * (luft * S) - rot(hq, fest), sh = p[I(U)].p; const float ua = dist(f.bone(U).p, f.bone(L).p), va = dist(f.bone(L).p, f.bone(H).p); if (const float d = dist(to, sh), full = (ua + va) * .992f; d > full) to = sh + (to - sh) * (full / d);
		const V3 el = joint(sh, to, ua, va, pole), ax = norm(to - sh), aus = el - (sh + ax * dot(el - sh, ax)), fr = len(aus) > .004f ? -norm(aus) : vor; p[I(U)] = {sh, limb(el - sh, fr)}; p[I(L)] = {el, limb(to - el, fr)}; p[I(H)] = {to, hq};
		const float v = -s; for (int fi = 0; fi < 5; ++fi) for (int g = 0; g < 3; ++g) { const B b = onSide(B(int(B::ThumbL1) + fi * 3 + g), i), par = g ? B(int(b) - 1) : H; const Xf loc = rel(f.rest[I(par)], f.rest[I(b)]); const float c = fi ? curl * (1 + .10f * float(fi - 1)) : daumen; const Quat q = fi ? rx(v * c * (g == 0 ? .95f : g == 1 ? 1.2f : .7f)) : rx(v * c * (g == 0 ? .30f : .8f)); p[I(b)] = p[I(par)] * Xf{loc.p, (loc.q * q).normalized()}; }
	}
}

void HeroCalm::ease(const BodyFit& f, const SkinMesh* skin, const WearMesh* cloth, const Xf& at, float t, float w, float look, float dt, const std::function<bool(V3, V3&, V3&)>& floor, std::vector<Xf>& p, Face& face) {
	if (w <= 0 || p.size() < size_t(kBodyBones)) return; static const std::vector<SkinBone> rig = bodyRig(f); static thread_local std::vector<Xf> q, was; const Face alt = face; const float S = f.height / kOldTall;
	q = bodyStance(f, base(), face, at); apply(f, skin, cloth, at, t, q, face); if (cloth) wearClear(*cloth, q, loose()); auto I = [](B b) { return size_t(b); }; was.assign(p.begin(), p.begin() + kBodyBones); const V3 rechts = rot(at.q, {0, 1, 0});
	// Atem: die Brust hebt sich, der Hals gleicht aus
	const float br = std::sin(t * 1.55f + float(who)); auto turn = [&](B from, int hi, Quat d) { const V3 o = q[I(from)].p; for (int i = int(from); i <= hi; ++i) { q[size_t(i)].p = o + rot(d, q[size_t(i)].p - o); q[size_t(i)].q = (d * q[size_t(i)].q).normalized(); } }; turn(B::Spine2, int(B::PinkyR3), Quat::axis(rechts, -.009f * br)); turn(B::Neck, int(B::Head), Quat::axis(rechts, .008f * br));
	// Boden: jeder Fuss auf seiner Hoehe, das Becken folgt dem tieferen
	V3 fuss[2]; Quat fq[2]; for (int i = 0; i < 2; ++i) { const Xf& F = q[I(onSide(B::FootL, i))]; V3 hit, n{0, 0, 1}; float z = 0; if (floor && floor(F.p, hit, n)) z = clampf(hit.z - at.p.z, -.32f, .32f); else n = {0, 0, 1}; const float k = land ? 1 - std::exp(-14 * dt) : 1.f; fz[i] += (z - fz[i]) * k; fn[i] = norm(mix(fn[i], n, k), {0, 0, 1}); fuss[i] = F.p + V3{0, 0, fz[i]}; fq[i] = (Quat::between({0, 0, 1}, fn[i]) * F.q).normalized(); } land = true;
	const float sink = std::min(fz[0], fz[1]); for (int i = int(B::Pelvis); i < kBodyBones; ++i) q[size_t(i)].p.z += sink;
	const float W = smooth(0, 1, w); // Rumpf und Arme Gelenk fuer Gelenk
	for (int i = 0; i < kBodyBones; ++i) { const B b = B(i); if (b == B::Root) continue; const int par = rig[size_t(i)].parent; if (b == B::Pelvis || par < 0) { p[size_t(i)] = {mix(was[size_t(i)].p, q[size_t(i)].p, W), slerp(was[size_t(i)].q, q[size_t(i)].q, W)}; continue; }
		const Xf a = rel(was[size_t(par)], was[size_t(i)]), c = rel(q[size_t(par)], q[size_t(i)]); p[size_t(i)] = p[size_t(par)] * Xf{mix(a.p, c.p, W), slerp(a.q, c.q, W)}; if (b == B::Neck) p[size_t(i)].q = slerp(p[size_t(i)].q, was[size_t(i)].q, look * .45f * W).normalized(); if (b == B::Head) p[size_t(i)].q = slerp(p[size_t(i)].q, was[size_t(i)].q, look * .85f * W).normalized(); }
	for (int i = 0; i < 2; ++i) { const B Th = onSide(B::ThighL, i), K = onSide(B::CalfL, i), Ft = onSide(B::FootL, i), Bl = onSide(B::BallL, i); const float u = smooth(i ? .30f : 0.f, i ? 1.f : .70f, w), weg = dist(was[I(Ft)].p, fuss[i]); // ein Fuss nach dem anderen
		V3 to = mix(was[I(Ft)].p, fuss[i], u); to.z += std::min(.05f, weg * .5f) * S * std::sin(kPi * u); const V3 a = p[I(Th)].p, front = norm(mix(rot(was[I(Th)].q, {1, 0, 0}), rot(q[I(Th)].q, {1, 0, 0}), u), rot(at.q, {1, 0, 0})); const float la = dist(f.bone(Th).p, f.bone(K).p), lb = dist(f.bone(K).p, f.bone(Ft).p); const V3 kn = joint(a, to, la, lb, front);
		const Xf ba = rel(was[I(Ft)], was[I(Bl)]), bc = rel(q[I(Ft)], q[I(Bl)]); p[I(Th)] = {a, limb(kn - a, front)}; p[I(K)] = {kn, limb(to - kn, front)}; p[I(Ft)] = {to, slerp(was[I(Ft)].q, fq[i], u)}; p[I(Bl)] = p[I(Ft)] * Xf{mix(ba.p, bc.p, u), slerp(ba.q, bc.q, u)}; }
	face.lookYaw = mix(alt.lookYaw, mix(face.lookYaw, alt.lookYaw, look), W); face.lookPitch = mix(alt.lookPitch, mix(face.lookPitch, alt.lookPitch, look), W); face.smile = std::max(face.smile, alt.smile);
}
} // namespace aether
