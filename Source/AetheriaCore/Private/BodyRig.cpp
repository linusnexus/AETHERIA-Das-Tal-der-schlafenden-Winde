// Menschenkoerper: Knochenliste, Helfer gegen das Einknicken, Gesichtsknochen aus der Mimik, feste Haltungen.
#include "BodyData.h"

namespace aether {
namespace {
using B = BodyBone;
int parentOf(int b) {
	const B k = B(b); if (k == B::Root) return -1; if (k == B::Pelvis) return int(B::Root); if (k <= B::Head) return b - 1;
	if (k < B::ThighL) { const int s = k >= B::ClavicleR ? 1 : 0, o = b - int(onSide(B::ClavicleL, s)); if (o == 0) return int(B::Spine3); if (o <= 3) return b - 1; return (o - 4) % 3 == 0 ? int(onSide(B::HandL, s)) : b - 1; }
	const int o = (b - int(B::ThighL)) % 4; return o == 0 ? int(B::Pelvis) : b - 1;
}
Quat delta(const std::vector<Xf>& pose, const BodyFit& f, B b) { return (pose[size_t(b)].q * f.rest[size_t(b)].q.inv()).normalized(); }
Quat twistAbout(Quat rel, V3 a) { const float d = rel.x * a.x + rel.y * a.y + rel.z * a.z; Quat t{a.x * d, a.y * d, a.z * d, rel.w}; const float l = std::sqrt(d * d + rel.w * rel.w); return l < 1e-5f ? Quat{} : Quat{t.x / l, t.y / l, t.z / l, t.w / l}; }
Quat rotVec(V3 r) { const float a = len(r); return a < 1e-7f ? Quat{} : Quat::axis(r, a); }
Quat rx(float a) { return Quat::axis({1, 0, 0}, a); } Quat ry(float a) { return Quat::axis({0, 1, 0}, a); } Quat rz(float a) { return Quat::axis({0, 0, 1}, a); }
} // namespace

std::vector<SkinBone> bodyRig(const BodyFit& f) {
	std::vector<SkinBone> r; r.resize(size_t(kRigBones)); for (int b = 0; b < kBodyBones; ++b) r[size_t(b)] = {bodyRigName(b), parentOf(b), f.rest[b]};
	static const B helpParent[7] = {B::ClavicleL, B::LowerArmL, B::UpperArmL, B::ClavicleL, B::Pelvis, B::ThighL, B::Pelvis};
	for (int s = 0; s < 2; ++s) for (int k = 0; k < 7; ++k) { const int b = kBodyBones + s * 7 + k; r[size_t(b)] = {bodyRigName(b), helpParent[k] == B::Pelvis ? int(B::Pelvis) : int(onSide(helpParent[k], s)), f.more[s * 7 + k]}; }
	for (int k = 0; k < kFaceBones; ++k) { const int b = kBodyBones + kHelpBones + k; r[size_t(b)] = {bodyRigName(b), int(B::Head), f.more[kHelpBones + k]}; }
	return r;
}

void bodyPose(const BodyFit& f, const Face& face, std::vector<Xf>& pose) {
	if (pose.size() < size_t(kBodyBones)) { const size_t had = pose.size(); pose.resize(size_t(kBodyBones)); for (size_t b = had; b < size_t(kBodyBones); ++b) pose[b] = f.rest[b]; }
	pose.resize(size_t(kRigBones)); const BodyData& D = bodyData();
	for (int s = 0; s < 2; ++s) {
		const B U = onSide(B::UpperArmL, s), L = onSide(B::LowerArmL, s), H = onSide(B::HandL, s), C = onSide(B::ClavicleL, s), T = onSide(B::ThighL, s), K = onSide(B::CalfL, s);
		const Quat dU = delta(pose, f, U), dL = delta(pose, f, L), dH = delta(pose, f, H), dC = delta(pose, f, C), dT = delta(pose, f, T), dK = delta(pose, f, K), dP = delta(pose, f, B::Pelvis);
		Xf* o = pose.data() + kBodyBones + s * 7; auto put = [&](int k, B at, Quat d) { o[k] = {pose[size_t(at)].p, (d * f.rest[size_t(at)].q).normalized()}; };
		auto swing = [&](Quat dParent, Quat dChild, B bone) { const Quat rel = (dParent.inv() * dChild).normalized(), tw = twistAbout(rel, f.rest[size_t(bone)].dir({0, 0, -1})); return (dParent * rel * tw.inv()).normalized(); };
		put(0, U, swing(dC, dU, U)); { const Quat rel = (dL.inv() * dH).normalized(); put(1, L, (dL * twistAbout(rel, f.rest[size_t(L)].dir({0, 0, -1}))).normalized()); }
		put(2, L, slerp(dU, dL, .5f)); put(3, U, slerp(dC, dU, .5f)); put(4, T, swing(dP, dT, T)); put(5, K, slerp(dT, dK, .5f)); put(6, T, slerp(dP, dT, .5f));
	}
	// Gesicht: Die Tafel der Datei sagt je Kanal, wie weit jeder Gesichtsknochen dreht und faehrt, gemessen am ruhenden Kopf
	const float pitch = clampf(face.lookPitch, -.6f, .6f), yaw = clampf(face.lookYaw, -.7f, .7f);
	const float w[kFaceChannels] = {sat(face.blinkL), sat(face.blinkR), sat(face.open), sat(face.smile), sat(-face.smile), sat(face.brow), sat(-face.brow), sat(face.anger), sat(face.squint), sat(face.round), sat(face.worry), sat(face.teeth), sat(pitch / .5f), sat(-pitch / .5f)};
	const Xf head = pose[size_t(B::Head)] * xfInv(f.rest[size_t(B::Head)]); Xf* o = pose.data() + kBodyBones + kHelpBones; const Xf* rest = f.more + kHelpBones;
	for (int b = 0; b < kFaceBones; ++b) {
		V3 r, t; const int src = b == kFaceBones - 1 ? 0 : b; // die Zunge faehrt mit dem Kiefer
		if (D.ok) for (int c = 0; c < kFaceChannels; ++c) if (w[c] > 0) { const float* e = D.mimic[c][src]; r += V3{e[0], e[1], e[2]} * w[c]; t += V3{e[3], e[4], e[5]} * w[c]; }
		Xf m;
		if (b == 1 || b == 2) m = {f.eye[b - 1], (qYaw(yaw) * qPitch(pitch)).normalized()};
		else { const bool lid = b == 3 || b == 4; const V3 piv = src == 0 ? f.jaw : lid ? f.eye[b - 3] : V3{}; const Quat R = rotVec(lid ? r * f.lidGain : r); m = {rot(R, rest[b].p - piv) + piv + t * f.faceScale, R}; }
		o[b] = head * m;
	}
}

std::vector<Xf> bodyChain(const BodyFit& f, const std::array<Quat, kBodyBones>& turn, V3 move, const Xf& at) {
	std::vector<Xf> p; p.resize(size_t(kBodyBones));
	for (int b = 0; b < kBodyBones; ++b) {
		const int par = parentOf(b); const Xf& r = f.rest[b]; const Quat t = turn[size_t(b)].normalized();
		if (par < 0) { p[0] = at * Xf{r.p, (r.q * t).normalized()}; continue; }
		Xf loc = xfInv(f.rest[par]) * r; if (b == int(B::Pelvis)) loc.p += rot(f.rest[par].q.inv(), move);
		p[size_t(b)] = p[size_t(par)] * Xf{loc.p, (loc.q * t).normalized()};
	}
	return p;
}

const char* stanceName(Stance s) {
	static const char* const N[size_t(Stance::Count)] = {"Ruhe", "Stand", "Arme hoch", "Seitwärts", "Schritt", "Lauf", "Hieb", "Hocke", "Sitz", "Klettern", "Verbeugen", "Verschränkt"};
	return s < Stance::Count ? N[size_t(s)] : "";
}
namespace {
// Haltung bauen: Rumpf in Drehungen aus der Ruhe, Arme und Beine als Richtungen zum Brustkorb und zum Becken. So stimmt die Haltung fuer jeden Koerperbau, gleich wie seine Bindelage steht
struct Maker {
	const BodyFit& f; std::array<Quat, kBodyBones> turn{}; std::vector<Xf> p; float seat = 0; bool tiptoe[2] = {false, false};
	explicit Maker(const BodyFit& fit) : f(fit) { solve(); }
	void solve() { p = bodyChain(f, turn); }
	Quat frame(B ref) { solve(); return (p[size_t(ref)].q * f.rest[size_t(ref)].q.inv()).normalized(); }                    // wie weit der Knochen aus der Ruhe gedreht ist
	void set(B b, Quat world) { solve(); const int par = parentOf(int(b)); const Quat zero = (p[size_t(par)].q * (f.rest[size_t(par)].q.inv() * f.rest[size_t(b)].q)).normalized(); turn[size_t(b)] = (zero.inv() * world).normalized(); }
	void spine(B b, float vor, float seit = 0, float dreh = 0) { turn[size_t(b)] = (rz(dreh) * ry(vor) * rx(seit)).normalized(); }
	static V3 dir(float vorGrad, float abGrad) { const float a = rad(vorGrad), b = rad(abGrad); return {std::sin(a) * std::cos(b), std::sin(b), -std::cos(a) * std::cos(b)}; } // haengt bei 0, 0; vor schwingt nach vorn, ab vom Koerper weg
	// Arm: Richtung des Oberarms zum Brustkorb, Beugung des Ellbogens, Drehung um den Oberarm (+ nach aussen), Hand zum Unterarm
	void arm(int s, V3 d, float elbow, float roll = 0, float wrist = 0, float turnHand = 0) {
		const float v = s ? 1.f : -1.f; const Quat chest = frame(B::Spine3); d.y *= v; const Quat up = (chest * quatAxes(V3{1, 0, 0} + V3{0, 0, 2} * d.x, -d) * rz(roll * v)).normalized(), fore = (up * ry(-elbow)).normalized();
		set(onSide(B::UpperArmL, s), up); set(onSide(B::LowerArmL, s), fore); set(onSide(B::HandL, s), (fore * rz(turnHand * v) * ry(-wrist)).normalized());
	}
	void shrug(int s, float up, float vor = 0) { const float v = s ? 1.f : -1.f; turn[size_t(onSide(B::ClavicleL, s))] = (rx(up * v) * ry(-vor)).normalized(); }
	void fingers(int s, float curl, float thumb = .25f) {
		const float v = s ? -1.f : 1.f; for (int fi = 1; fi < 5; ++fi) for (int k = 0; k < 3; ++k) turn[size_t(onSide(B(int(B::ThumbL1) + fi * 3 + k), s))] = rx(curl * v * (k == 0 ? .8f : 1.f) * (1 + .08f * float(fi)));
		turn[size_t(onSide(B::ThumbL1, s))] = (rx(thumb * .5f * v) * ry(-thumb * .6f)).normalized(); turn[size_t(onSide(B::ThumbL2, s))] = rx(thumb * .7f * v); turn[size_t(onSide(B::ThumbL3, s))] = rx(thumb * .8f * v);
	}
	// Bein: Richtung des Oberschenkels zum Becken, Beugung des Knies, Fuss (pitch + Zehen hoch; ground: Sohle waagrecht, sonst zum Schienbein), Zehen
	void leg(int s, V3 d, float knee, float pitch = 0, bool ground = true, float toes = 0, float roll = 0) {
		const float v = s ? 1.f : -1.f; const Quat pel = frame(B::Pelvis); d.y *= v; const Quat th = (pel * quatAxes(V3{1, 0, 0} + V3{0, 0, 2} * d.x, -d) * rz(roll * v)).normalized(), calf = (th * ry(knee)).normalized();
		set(onSide(B::ThighL, s), th); set(onSide(B::CalfL, s), calf); V3 fw = flat(rot(calf, {1, 0, 0})); if (len2(fw) < .04f) fw = flat(rot(pel, {1, 0, 0})); const Quat rest = f.rest[size_t(onSide(B::FootL, s))].q; // die Fuesse stehen in Ruhe leicht nach aussen: das bleibt
		const Quat foot = ground ? (quatAxes(fw, {0, 0, 1}) * quatAxes(flat(rot(rest, {1, 0, 0})), {0, 0, 1}) * ry(-pitch)).normalized() : (calf * ry(-pitch)).normalized();
		set(onSide(B::FootL, s), foot); turn[size_t(onSide(B::BallL, s))] = ry(-toes); tiptoe[s] = toes > .2f;
	}
};
} // namespace
std::vector<Xf> bodyStance(const BodyFit& f, Stance st, const Face& face, const Xf& at) {
	Maker m(f); const auto D = Maker::dir;
	switch (st) {
	case Stance::Ruhe: case Stance::Count: break;
	case Stance::Stand:
		m.spine(B::Spine2, -.02f); m.spine(B::Neck, .03f); for (int s = 0; s < 2; ++s) { m.arm(s, D(s ? 4.f : 1.f, 6), .22f, -.25f, .05f); m.fingers(s, .26f, .22f); m.leg(s, D(s ? -1.5f : 1.5f, 3.5f), .03f); } break;
	case Stance::ArmeHoch:
		m.spine(B::Spine3, -.08f); m.spine(B::Head, -.2f); for (int s = 0; s < 2; ++s) { m.shrug(s, .4f); m.arm(s, D(12, 158), .3f, .2f); m.fingers(s, .05f, .05f); m.leg(s, D(0, 4), .02f); } break;
	case Stance::Seitwaerts:
		m.spine(B::Spine1, 0, 0, .25f); m.spine(B::Spine3, 0, 0, .3f); m.spine(B::Head, 0, 0, -.5f); for (int s = 0; s < 2; ++s) { m.shrug(s, .08f); m.arm(s, D(0, 90), .05f); m.fingers(s, .02f, 0); m.leg(s, D(0, 15), .02f); } break;
	case Stance::Schritt:
		m.spine(B::Spine1, .04f, 0, .08f); m.spine(B::Spine3, 0, 0, -.16f); m.arm(0, D(-24, 7), .3f, -.3f); m.arm(1, D(27, 7), .55f, -.3f); m.fingers(0, .4f); m.fingers(1, .4f);
		m.leg(0, D(27, 2), .14f, .22f, false); m.leg(1, D(-21, 2), .3f, -.5f, true, .45f); break;
	case Stance::Lauf:
		m.spine(B::Pelvis, .14f); m.spine(B::Spine1, .1f, 0, .14f); m.spine(B::Spine3, .06f, 0, -.28f); m.spine(B::Head, -.2f); m.arm(0, D(-52, 10), 1.45f, -.3f); m.arm(1, D(48, 8), 1.6f, -.45f); m.fingers(0, .9f, .5f); m.fingers(1, .9f, .5f);
		m.leg(0, D(66, 3), 1.35f, -.25f, false); m.leg(1, D(-32, 3), .45f, -.75f, true, .6f); break;
	case Stance::Hieb:
		m.spine(B::Pelvis, .08f, 0, -.2f); m.spine(B::Spine1, .1f, 0, -.2f); m.spine(B::Spine3, .08f, 0, -.3f); m.spine(B::Head, -.1f, 0, .45f); m.shrug(1, .3f);
		m.arm(1, D(125, 35), 1.3f, .4f, 0); m.fingers(1, 1.3f, .7f); m.arm(0, D(42, 22), 1.0f, -.5f); m.fingers(0, .6f); m.leg(0, D(40, 9), .75f, 0, true, 0, .25f); m.leg(1, D(-27, 12), .22f, -.25f, true, .25f, .5f); break;
	case Stance::Hocke:
		m.spine(B::Pelvis, .42f); m.spine(B::Spine1, .18f); m.spine(B::Spine2, .12f); m.spine(B::Neck, -.2f); m.spine(B::Head, -.3f);
		for (int s = 0; s < 2; ++s) { m.arm(s, D(38, 12), .85f, -.55f); m.fingers(s, .3f); m.leg(s, D(118, 20), 2.25f, -.35f, true, .45f); } break;
	case Stance::Sitz:
		m.spine(B::Spine1, .05f); m.spine(B::Spine2, .04f); m.spine(B::Head, -.05f); for (int s = 0; s < 2; ++s) { m.arm(s, D(24, 7), 1.05f, -.3f); m.fingers(s, .25f); m.leg(s, D(86, 8), 1.5f); } m.seat = .46f; break;
	case Stance::Klettern:
		m.spine(B::Spine1, -.06f, .06f); m.spine(B::Spine3, -.1f); m.spine(B::Head, -.45f); m.shrug(0, .4f); m.arm(0, D(25, 150), .7f, .3f); m.fingers(0, 1.1f, .6f); m.arm(1, D(72, 32), 1.45f, -.2f); m.fingers(1, 1.1f, .6f);
		m.leg(1, D(82, 26), 1.6f, .1f, false); m.leg(0, D(4, 5), .12f, -.6f, true, .55f); break;
	case Stance::Verbeugen:
		m.spine(B::Pelvis, .30f); m.spine(B::Spine1, .28f); m.spine(B::Spine2, .2f); m.spine(B::Spine3, .12f); m.spine(B::Neck, .1f); m.spine(B::Head, .08f);
		m.arm(0, D(-42, 9), .25f, -.3f); m.fingers(0, .3f); m.arm(1, D(-12, 12), 2.05f, -1.25f, 0, .4f); m.fingers(1, .15f, .1f); for (int s = 0; s < 2; ++s) m.leg(s, D(-17, 3), .02f); break;
	case Stance::Verschraenkt:
		m.spine(B::Spine2, -.05f); m.spine(B::Head, .04f); for (int s = 0; s < 2; ++s) { m.shrug(s, .05f, .15f); m.arm(s, D(s ? 24.f : 17.f, 9), s ? 1.62f : 1.82f, -1.28f, 0, .5f); m.fingers(s, .35f); m.leg(s, D(s ? -2.f : 2.f, 5), .03f); } break;
	}
	m.solve(); std::vector<Xf> p = m.p;
	if (st != Stance::Ruhe) { // auf den Boden stellen: der tiefere Fuss steht wie in Ruhe, auf den Zehen steht der Ballen
		float low = 1e9f; for (int s = 0; s < 2; ++s) { const B F = onSide(B::FootL, s), Bl = onSide(B::BallL, s); const float ball = p[size_t(Bl)].p.z - f.rest[size_t(Bl)].p.z, heel = p[size_t(F)].at({-.05f, 0, -f.rest[size_t(F)].p.z}).z, tip = p[size_t(Bl)].at({.07f, 0, -f.rest[size_t(Bl)].p.z}).z; low = std::min(low, std::min(ball, std::min(heel, tip))); }
		const float lift = m.seat > 0 ? m.seat + .085f - std::min(p[size_t(B::ThighL)].p.z, p[size_t(B::ThighR)].p.z) : -low; for (Xf& x : p) x.p.z += lift;
	}
	for (Xf& x : p) x = at * x; bodyPose(f, face, p); return p;
}
} // namespace aether
