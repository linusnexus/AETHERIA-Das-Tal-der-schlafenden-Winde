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
struct Turn {
	std::array<Quat, kBodyBones> q{}; V3 move; float lift = 0;
	Quat& operator[](B b) { return q[size_t(b)]; }
	// Glieder: vor (+ nach vorn), ab (+ vom Koerper weg), dreh (+ nach aussen), fuer beide Seiten gleich gemeint
	void limb(B left, int s, float vor, float ab, float dreh = 0) { const float v = s ? 1.f : -1.f; q[size_t(onSide(left, s))] = (rx(ab * v) * ry(-vor) * rz(dreh * v)).normalized(); }
	void spine(B b, float vor, float seit = 0, float dreh = 0) { q[size_t(b)] = (rz(dreh) * ry(vor) * rx(seit)).normalized(); }
	void fingers(int s, float curl, float thumb = .25f) { const float v = s ? -1.f : 1.f; for (int fi = 1; fi < 5; ++fi) for (int k = 0; k < 3; ++k) q[size_t(onSide(B(int(B::ThumbL1) + fi * 3 + k), s))] = rx(curl * v * (k == 0 ? .8f : 1.f) * (1 + .08f * float(fi)));
		q[size_t(onSide(B::ThumbL1, s))] = (rx(thumb * .5f * v) * ry(-thumb * .6f)).normalized(); q[size_t(onSide(B::ThumbL2, s))] = rx(thumb * .7f * v); q[size_t(onSide(B::ThumbL3, s))] = rx(thumb * .8f * v); }
};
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
std::vector<Xf> bodyStance(const BodyFit& f, Stance st, const Face& face, const Xf& at) {
	Turn t; const float down = .56f; // so weit haengen die Arme aus der Bindelage herunter
	auto arms = [&](float ab0, float vor0, float elbow0, float curl0) { for (int s = 0; s < 2; ++s) { t.limb(B::UpperArmL, s, vor0, ab0); t.limb(B::LowerArmL, s, elbow0, 0); t.fingers(s, curl0); } };
	switch (st) {
	case Stance::Ruhe: case Stance::Count: break;
	case Stance::Stand:
		arms(-down, .04f, .22f, .32f); t.spine(B::Spine2, -.03f); t.spine(B::Neck, .04f); t.limb(B::ThighL, 0, .02f, -.03f); t.limb(B::ThighL, 1, -.02f, -.03f); break;
	case Stance::ArmeHoch:
		for (int s = 0; s < 2; ++s) { t.limb(B::ClavicleL, s, 0, .42f); t.limb(B::UpperArmL, s, .2f, 1.75f, .3f); t.limb(B::LowerArmL, s, .35f, 0); t.fingers(s, .05f, .05f); } t.spine(B::Spine3, -.08f); t.spine(B::Head, -.2f); break;
	case Stance::Seitwaerts:
		for (int s = 0; s < 2; ++s) { t.limb(B::ClavicleL, s, 0, .1f); t.limb(B::UpperArmL, s, 0, .62f); t.fingers(s, .02f, .0f); } t.spine(B::Spine1, 0, 0, .3f); t.spine(B::Spine3, 0, 0, .35f); t.spine(B::Head, 0, 0, -.5f); t.limb(B::ThighL, 0, 0, .22f); t.limb(B::ThighL, 1, 0, .22f); break;
	case Stance::Schritt:
		t.limb(B::ThighL, 0, .48f, -.03f); t.limb(B::CalfL, 0, -.2f, 0); t.limb(B::FootL, 0, .05f, 0); t.limb(B::ThighL, 1, -.34f, -.03f); t.limb(B::CalfL, 1, -.42f, 0); t.limb(B::FootL, 1, -.3f, 0); t[B::BallR] = ry(-.5f);
		t.limb(B::UpperArmL, 0, -.42f, -down); t.limb(B::LowerArmL, 0, .25f, 0); t.limb(B::UpperArmL, 1, .46f, -down); t.limb(B::LowerArmL, 1, .55f, 0); t.fingers(0, .4f); t.fingers(1, .4f); t.spine(B::Spine1, .05f, 0, .08f); t.spine(B::Spine3, 0, 0, -.14f); t.spine(B::Pelvis, 0, 0, 0); break;
	case Stance::Lauf:
		t.limb(B::ThighL, 0, 1.05f, -.04f); t.limb(B::CalfL, 0, -1.25f, 0); t.limb(B::FootL, 0, -.2f, 0); t.limb(B::ThighL, 1, -.55f, -.04f); t.limb(B::CalfL, 1, -.5f, 0); t.limb(B::FootL, 1, -.55f, 0); t[B::BallR] = ry(-.6f);
		t.limb(B::UpperArmL, 0, -.85f, -down); t.limb(B::LowerArmL, 0, 1.35f, 0); t.limb(B::UpperArmL, 1, .85f, -down + .1f); t.limb(B::LowerArmL, 1, 1.55f, 0); t.fingers(0, .9f, .5f); t.fingers(1, .9f, .5f);
		t.spine(B::Pelvis, .16f); t.spine(B::Spine1, .1f, 0, .14f); t.spine(B::Spine3, .06f, 0, -.26f); t.spine(B::Head, -.2f); break;
	case Stance::Hieb:
		t.limb(B::ThighL, 0, .62f, .12f); t.limb(B::CalfL, 0, -.62f, 0); t.limb(B::ThighL, 1, -.38f, .16f, .3f); t.limb(B::CalfL, 1, -.3f, 0); t.limb(B::FootL, 1, -.1f, 0);
		t.limb(B::ClavicleL, 1, .15f, .3f); t.limb(B::UpperArmL, 1, 1.25f, .75f, -.3f); t.limb(B::LowerArmL, 1, .75f, 0); t.fingers(1, 1.25f, .7f); t.limb(B::UpperArmL, 0, -.35f, -.25f); t.limb(B::LowerArmL, 0, .8f, 0); t.fingers(0, .6f);
		t.spine(B::Pelvis, .1f, 0, -.2f); t.spine(B::Spine1, .12f, 0, -.22f); t.spine(B::Spine3, .1f, 0, -.3f); t.spine(B::Head, -.15f, 0, .4f); break;
	case Stance::Hocke:
		for (int s = 0; s < 2; ++s) { t.limb(B::ThighL, s, 1.75f, .28f); t.limb(B::CalfL, s, -2.25f, 0); t.limb(B::FootL, s, .5f, 0); t.limb(B::UpperArmL, s, .95f, -down + .12f); t.limb(B::LowerArmL, s, .75f, 0); t.fingers(s, .3f); }
		t.spine(B::Pelvis, .35f); t.spine(B::Spine1, .22f); t.spine(B::Spine2, .16f); t.spine(B::Neck, -.2f); t.spine(B::Head, -.25f); break;
	case Stance::Sitz:
		for (int s = 0; s < 2; ++s) { t.limb(B::ThighL, s, 1.5f, .1f); t.limb(B::CalfL, s, -1.5f, 0); t.limb(B::UpperArmL, s, .42f, -down + .06f); t.limb(B::LowerArmL, s, .95f, 0); t.fingers(s, .25f); }
		t.spine(B::Spine1, .06f); t.spine(B::Spine2, .05f); t.spine(B::Head, -.06f); t.lift = .46f; break;
	case Stance::Klettern:
		t.limb(B::ClavicleL, 0, 0, .4f); t.limb(B::UpperArmL, 0, 1.2f, 1.25f); t.limb(B::LowerArmL, 0, .6f, 0); t.fingers(0, 1.1f, .6f); t.limb(B::UpperArmL, 1, .95f, -.1f); t.limb(B::LowerArmL, 1, 1.5f, 0); t.fingers(1, 1.1f, .6f);
		t.limb(B::ThighL, 1, 1.45f, .35f); t.limb(B::CalfL, 1, -1.6f, 0); t.limb(B::FootL, 1, .2f, 0); t.limb(B::ThighL, 0, .1f, .06f); t.limb(B::CalfL, 0, -.15f, 0); t.limb(B::FootL, 0, -.5f, 0);
		t.spine(B::Spine1, -.08f, .06f); t.spine(B::Spine3, -.1f); t.spine(B::Head, -.45f); t.lift = .001f; break;
	case Stance::Verbeugen:
		arms(-down, .2f, .3f, .3f); t.limb(B::UpperArmL, 1, .6f, -down + .25f, .5f); t.limb(B::LowerArmL, 1, 1.75f, 0); t.spine(B::Pelvis, .32f); t.spine(B::Spine1, .3f); t.spine(B::Spine2, .22f); t.spine(B::Spine3, .14f); t.spine(B::Neck, .12f); t.spine(B::Head, .1f);
		for (int s = 0; s < 2; ++s) t.limb(B::ThighL, s, -.3f, 0); break;
	case Stance::Verschraenkt:
		for (int s = 0; s < 2; ++s) { t.limb(B::ClavicleL, s, .12f, 0); t.limb(B::UpperArmL, s, .42f, -down + .16f, -.62f + .08f * float(s)); t.limb(B::LowerArmL, s, 1.72f - .14f * float(s), 0, .3f); t.fingers(s, .35f); }
		t.spine(B::Spine2, -.05f); t.spine(B::Head, .04f); t.limb(B::ThighL, 0, .03f, .05f); t.limb(B::ThighL, 1, -.03f, .05f); break;
	}
	std::vector<Xf> p = bodyChain(f, t.q, {}, {});
	if (st != Stance::Ruhe) { // auf den Boden stellen: der tiefere Fuss steht so hoch wie in Ruhe
		float low = 1e9f; for (int s = 0; s < 2; ++s) { const B F = onSide(B::FootL, s), Bl = onSide(B::BallL, s); low = std::min(low, std::min(p[size_t(F)].p.z - f.rest[size_t(F)].p.z, std::min(p[size_t(Bl)].p.z - f.rest[size_t(Bl)].p.z, p[size_t(Bl)].at({.07f, 0, 0}).z - f.rest[size_t(Bl)].p.z))); }
		const float lift = t.lift > 0 ? t.lift - std::min(p[size_t(B::ThighL)].p.z, p[size_t(B::ThighR)].p.z) + .09f : -low; if (t.lift == 0 || t.lift > .01f) for (Xf& x : p) x.p.z += lift; else for (Xf& x : p) x.p.z -= low;
	}
	for (Xf& x : p) x = at * x; bodyPose(f, face, p); return p;
}
} // namespace aether
