#include <cstdlib>
#include <cstdio>
#define KN(i,d) ([]{ static float w=[]{ float a[12]={-99,-99,-99,-99,-99,-99,-99,-99,-99,-99,-99,-99}; if(const char*e=getenv("KN")){int j,n=0;float f;const char*p=e;while(sscanf(p,"%d=%f%n",&j,&f,&n)==2){a[j]=f;p+=n;while(*p==',')++p;}} return a[i]<-90?float(d):a[i];}(); return w; }())
// Haltung der alten Figur auf den neuen Koerper. Rumpf und Kopf uebernehmen die Drehungen, Beine und Arme werden neu gebeugt:
// Fuesse stehen, wo sie standen, und eine Hand, die etwas haelt, liegt genau am alten Griffpunkt.
#include "Aether/HeroStage.h"
#include "Gait.h"

namespace aether {
namespace {
using B = BodyBone;
constexpr float kLegOld = .415f + .395f, kArmOld = .268f + .238f, kPalmOld = .077f, kAnkleOld = .07f;
Quat rx(float a) { return Quat::axis({1, 0, 0}, a); }
Quat limb(V3 dir, V3 front) { const V3 Z = -norm(dir, {0, 0, -1}); V3 X = front - Z * dot(front, Z); X = norm(X, norm(cross(V3{0, 1, 0}, Z), {1, 0, 0})); return lookQuat(X, Z); } // Glied laeuft nach -Z, vorn ist +X
// Mittelgelenk zwischen a und e. Reicht die Laenge nicht, werden beide Glieder gleich gestreckt; Rueckgabe: um wie viel
float bend(V3 a, V3 e, float la, float lb, V3 pole, V3& mid) {
	V3 d = e - a; const float L = std::max(len(d), 1e-4f), full = (la + lb) * .999f; float k = 1; if (L > full) { k = L / full; la *= k; lb *= k; } const V3 dir = d * (1 / L); const float ca = clampf((la * la + L * L - lb * lb) / (2 * la * L), -1, 1);
	V3 p = pole - dir * dot(pole, dir); p = norm(p, norm(cross(dir, V3{0, 1, 0}), {1, 0, 0})); mid = a + dir * (la * ca) + p * (la * std::sqrt(std::max(0.f, 1 - ca * ca))); return k;
}
Xf back(const Xf& a, const Xf& b) { return {a.toLocal(b.p), (a.q.inv() * b.q).normalized()}; }
float bone(const BodyFit& f, B a, B b) { return dist(f.bone(a).p, f.bone(b).p); }
} // namespace

V3 heroPalm(const BodyFit& f, int side) { // zwischen Handgelenk und Grundgelenk des Mittelfingers, einen Griff dick vor der Haut
	const V3 m = f.bone(onSide(B::HandL, side)).toLocal(f.bone(onSide(B::MiddleL1, side)).p); const float s = side ? -1.f : 1.f, L = len(m); return {m.x * .8f, m.y * .8f + s * L * .26f, m.z * .86f};
}
float heroScale(const BodyFit& f) {
	const float S = f.height / kOldTall, reach = bone(f, B::UpperArmR, B::LowerArmR) + bone(f, B::LowerArmR, B::HandR) + len(heroPalm(f, 1)); return clampf(reach / (kArmOld + kPalmOld), S * .93f, S * 1.05f);
}

void heroPose(const Figure& F, const BodyFit& f, std::vector<Xf>& o, Face& face, HeroStretch* st) {
	const Joints& j = F.j; const Pose& P = F.pose; const float h = F.look.h, S = f.height / kOldTall; o.assign(size_t(kRigBones), Xf{});
	const V3 up{0, 0, 1}; auto R = [&](B b) -> const Xf& { return f.rest[size_t(b)]; };
	Quat turn[kBodyBones]; // Drehung aus der Ruhe, je Knochen
	auto put = [&](B b, V3 p, Quat t) { turn[size_t(b)] = t.normalized(); o[size_t(b)] = {p, (turn[size_t(b)] * R(b).q).normalized()}; };
	auto child = [&](B b, B par) { return o[size_t(par)].p + rot(turn[size_t(par)], R(b).p - R(par).p); };

	// Becken: Hueftgelenke an die alten, die Beinlaenge gleicht aus, solange die Fuesse tragen und die Schenkel stehen
	const float leg = bone(f, B::ThighL, B::CalfL) + bone(f, B::CalfL, B::FootL), legOld = kLegOld * h * F.look.leg, k = leg / legOld; const V3 mid = (j.hipJ[0] + j.hipJ[1]) * .5f; V3 sole[2]; float stand = 0, rise = 0;
	for (int i = 0; i < 2; ++i) {
		const B Ft = onSide(B::FootL, i); const Quat q = j.foot[i].q; sole[i] = j.foot[i].at({0, 0, -kAnkleOld * h}) + rot(q, {0, 0, R(Ft).p.z}); // Knoechel ueber derselben Sohle
		if (const float an = F.grounded() ? sat(P.footIk[i]) : 0.f; an > 0 && std::fabs(P.footP[i]) > .001f) { const Quat flach = (q * qPitch(P.footP[i]).inv()).normalized(); const V2 alt = footRoll(P.footP[i]), neu = footRoll(P.footP[i], R(Ft).p.z, R(onSide(B::BallL, i)).p.x - R(Ft).p.x, kFootHeel * S); // der eigene Ballen und die eigene Ferse bleiben liegen, wo der Fuss abrollt
			sole[i] = mix(sole[i], j.ankle[i] + rot(flach, V3{neu.x - alt.x * h, 0, neu.y - alt.y * h + R(Ft).p.z - kAnkleOld * h}), an); }
		{ V3 at, wn; if (const float an = F.wallHold(2 + i, at, wn); an > 0) sole[i] = mix(sole[i], at - rot(q, {(R(onSide(B::BallL, i)).p.x - R(Ft).p.x) * 1.42f, 0, -R(Ft).p.z * .6f}), an); } // am Fels steht die Schuhspitze auf dem Tritt
		const float w = smooth(.25f, .75f, dot(norm(j.hipJ[i] - j.knee[i]), up)) * mix(.35f, 1.f, sat(P.footIk[i])); stand += w * .5f; rise = std::max(rise, w * dot(j.hipJ[i] - j.ankle[i], up));
	}
	V3 hip = mid; hip.z += rise * (k - 1) * sat(stand * 2) + (R(B::FootL).p.z - kAnkleOld * h) * sat(stand * 2); const V3 rmid = (R(B::ThighL).p + R(B::ThighR).p) * .5f;
	if (F.grounded()) { float tief[2]; for (int i = 0; i < 2; ++i) tief[i] = legDrop(hip + rot(j.hip.q, R(onSide(B::ThighL, i)).p - rmid), sole[i], leg) * sat(P.footIk[i]) * F.traegt(i); hip.z -= clampf(softMax(softMax(tief[0], tief[1], .03f * S), 0, .02f * S), 0, .30f * leg); }
	for (int n = 0; n < 3; ++n) for (int i = 0; i < 2; ++i) if (V3 at, wn; F.wallHold(2 + i, at, wn) > 0) { const float traegt = F.wallFirm(2 + i); const V3 d = sole[i] - (hip + rot(j.hip.q, R(onSide(B::ThighL, i)).p - rmid)); const float l = len(d), lang = leg * .985f, zu = softMax(l - lang, 0, .03f * leg); if (zu > 0) { V3 z = d * (zu / l); z -= wn * std::min(0.f, dot(z, wn)) * .8f; hip += z * traegt; if (getenv("DBG")) printf("[leg %.3f figlen %.3f d %.3f figd %.3f]<%d:%.0f*%.2f>", double(leg), double((dist(j.hipJ[i],j.knee[i])+dist(j.knee[i],j.ankle[i]))), double(l), double(dist(j.hipJ[i], j.ankle[i])), i, double(len(z))*1000, double(traegt)); } } // am Fels sinkt das Becken, bis das kurze Bein reicht
	put(B::Pelvis, hip - rot(j.hip.q, rmid - R(B::Pelvis).p), j.hip.q); put(B::Root, {F.origin.x, F.origin.y, F.origin.z}, qYaw(F.yaw));
	// Liegt die zweite Hand auf der anderen Seite am Schaft, dreht der Oberkoerper mit. Sonst griffe der Arm durch den Bauch
	float both = 0; V3 butt; if (F.bladeOn && !armPair(F.arm) && F.arm != Arm::Bow) { const V3 q = F.blade.toLocal(F.grip[0]); both = sat(F.bladeK) * (1 - smooth(.10f, .17f, std::sqrt(q.y * q.y + q.z * q.z))) * sat(F.firm[0]); butt = F.blade.at({std::max(q.x, -.23f), 0, 0}); }
	const float wind = both * .62f * smooth(-.08f, .30f, j.chest.toLocal(butt).y / S); const Quat q1 = qYaw(wind * .3f), q2 = qYaw(wind * .6f), q3 = qYaw(wind);
	put(B::Spine1, child(B::Spine1, B::Pelvis), slerp(j.hip.q, j.spine.q, .55f) * q1); put(B::Spine2, child(B::Spine2, B::Spine1), slerp(j.spine.q, j.chest.q, .30f) * q2); const Quat chest = (j.chest.q * q3).normalized(); put(B::Spine3, child(B::Spine3, B::Spine2), chest);
	put(B::Neck, child(B::Neck, B::Spine3), j.neck.q); put(B::Head, child(B::Head, B::Neck), j.head.q);
	for (int n = 0; n < 4; ++n) for (int i = 0; i < 2; ++i) if (V3 gt, gn; const float an = F.wallHold(i, gt, gn)) { // am Fels geht der Leib so weit mit, dass auch kurze Arme bis zum Griff reichen
		const B C = onSide(B::ClavicleL, i), U = onSide(B::UpperArmL, i), L = onSide(B::LowerArmL, i); const V3 sh = child(C, B::Spine3) + rot(chest, R(U).p - R(C).p), d = F.grip[i] - rot(j.hand[i].q, heroPalm(f, i)) - sh; const float l = len(d), lang = (bone(f, U, L) + bone(f, L, onSide(B::HandL, i))) * 1.06f;
		if (l > lang) { V3 z = d * ((l - lang) / l * an); if (getenv("DBG")) printf("(%d:%.0f)", i, double(len(z))*1000); z -= gn * std::min(0.f, dot(z, gn)) * .8f; for (B b : {B::Pelvis, B::Spine1, B::Spine2, B::Spine3, B::Neck, B::Head}) o[size_t(b)].p += z; } }

	auto knick = [](V3 a, V3 gelenk, V3 e, V3 sonst) { const V3 d = norm(e - a), q = gelenk - a - d * dot(gelenk - a, d); return len(q) > .012f ? norm(q) : sonst; }; // wohin Knie und Ellbogen am Fels zeigen, auch wenn sie stark gebeugt sind
	for (int i = 0; i < 2; ++i) {
		const float s = i ? 1.f : -1.f;
		// Bein
		{ const B T = onSide(B::ThighL, i), K = onSide(B::CalfL, i), Ft = onSide(B::FootL, i), Bl = onSide(B::BallL, i); const V3 at = child(T, B::Pelvis), hang = at + (j.ankle[i] - j.hipJ[i]) * k + (sole[i] - j.ankle[i]);
			V3 tritt, tn; const float firm = std::max({sat(P.footIk[i]), stand > .3f ? .6f : 0.f, F.wallHold(2 + i, tritt, tn)}); V3 to = mix(hang, sole[i], firm), kn; if (F.grounded() && P.footIk[i] > .5f) to = mix(legSoft(at, to, leg), to, bears(P.foot[i].z - footRoll(P.footP[i]).y)); const float la = bone(f, T, K), lb = bone(f, K, Ft), far = (la + lb) * .998f; V3 d = to - at; if (len(d) > far) to = at + norm(d) * std::max(far, std::min(len(d), far * 1.02f));
			const V3 front = F.wallHold(2 + i, tritt, tn) > 0 ? knick(j.hipJ[i], j.knee[i], j.ankle[i], j.thigh[i].dir({1, 0, 0})) : j.thigh[i].dir({1, 0, 0}); bend(at, to, la, lb, front, kn); o[size_t(T)] = {at, limb(kn - at, front)}; o[size_t(K)] = {kn, limb(to - kn, j.shin[i].dir({1, 0, 0}))}; put(Ft, to, j.foot[i].q); put(Bl, child(Bl, Ft), j.foot[i].q * qPitch(P.toe[i])); }
		// Schulter und Arm
		const B C = onSide(B::ClavicleL, i), U = onSide(B::UpperArmL, i), L = onSide(B::LowerArmL, i), H = onSide(B::HandL, i); const float la = bone(f, U, L), lb = bone(f, L, H), arm = la + lb; const V3 root = child(C, B::Spine3), palm = heroPalm(f, i); const Quat hq = j.hand[i].q;
		V3 at = F.grip[i]; float hold = i ? 0.f : both; if (!i) at = mix(at, butt, both); if (F.bladeOn) for (const Xf* b : {&F.blade, &F.blade2}) if (b == &F.blade || armPair(F.arm)) { const V3 q = b->toLocal(F.grip[i]); hold = std::max(hold, sat(F.bladeK) * (1 - smooth(.05f, .11f, F.arm == Arm::Bow ? len(q) : std::sqrt(q.y * q.y + q.z * q.z)))); } // Faust um den Schaft; die zweite Hand liegt genau darauf statt daneben
		const float lift = clampf((P.shrug[i] + .035f * sat(P.hand[i].z)) * S / std::max(.05f, bone(f, C, U)), -.4f, .6f); Quat cq = chest * rx(lift * s); V3 sh = root + rot(cq, R(U).p - R(C).p);
		const V3 loose = sh + (j.wrist[i] - j.shoulder[i]) * (arm / (kArmOld * h)), firm = at - rot(hq, palm); V3 to = mix(loose, firm, std::max(sat(F.firm[i]), 1 - smooth(.86f, .99f, dist(firm, sh) / arm))); // eine freie Hand haelt sich an den alten Ort, solange der Arm nicht durchgestreckt ist
		if (const float d = dist(to, sh), want = arm * .985f; d > want) { // Schulter geht mit: hoechstens gut zwanzig Grad
			const V3 a = norm(sh - root), t = norm(to - root); const float open = std::acos(clampf(dot(a, t), -1, 1)); const V3 ax = cross(a, t); if (len(ax) > 1e-4f) { const float turnBy = std::min({open, .38f, (d - want) / std::max(.05f, dist(sh, root)) * 1.3f}); cq = Quat::axis(norm(ax), turnBy) * cq; sh = root + rot(cq, R(U).p - R(C).p); } }
		put(C, root, cq); V3 el; V3 front = j.arm[i].dir({1, 0, 0}); { V3 gt, gn; if (F.wallHold(i, gt, gn) > 0) front = -knick(j.shoulder[i], j.elbow[i], j.wrist[i], -front); } if (!i && wind > 0) front = norm(mix(front, rot(chest, V3{-.75f, .55f, .25f}), sat(wind * 3.f)), front); /* Ellbogen vor den Bauch */ const float pull = bend(sh, to, la, lb, -front, el); if (st) { st->arm[i] = pull; st->pull[i] = pull > 1 ? norm(sh - to) * (dist(sh, to) * (1 - 1 / pull)) : V3{}; } const V3 ax = norm(to - sh), out = el - (sh + ax * dot(el - sh, ax)), fr = len(out) > .004f ? -norm(out) : front;
		o[size_t(U)] = {sh, limb(el - sh, fr)}; o[size_t(L)] = {el, limb(to - el, fr)}; o[size_t(H)] = {to, hq};
		// Finger: die alte Kruemmung auf drei Glieder, der Daumen legt sich darueber
		const float v = -s; for (int fi = 0; fi < 5; ++fi) for (int g = 0; g < 3; ++g) {
			const B b = onSide(B(int(B::ThumbL1) + fi * 3 + g), i), par = g ? B(int(b) - 1) : H; const Xf loc = back(R(par), R(b)); Quat t; const float c = clampf(fi ? P.curl[i][fi - 1] : P.curl[i][4], -.1f, 1.15f), full = std::max(c, hold * (fi ? .92f + .04f * float(fi - 1) : .95f));
			if (fi) t = rx(v * (full * (g == 0 ? 1.15f : g == 1 ? 1.45f : .95f) - .06f)); else t = rx(v * full * (g == 0 ? .30f : g == 1 ? .80f : .90f)); const Quat across = fi || g ? Quat{} : Quat::axis({0, 0, 1}, v * full * .95f); // der Daumen klappt vor die Handflaeche
			o[size_t(b)] = o[size_t(par)] * Xf{loc.p, (across * loc.q * t).normalized()}; }
	}
	face = Face{}; const float shut = 1 - sat(P.open / .93f); face.blinkL = face.blinkR = shut; face.smile = clampf(P.smile, -1, 1) * .55f; face.open = sat(P.mouth) * .6f; face.round = sat(P.mouth) * .2f; face.anger = sat(P.brow) * .8f; face.brow = sat(-P.brow) * .8f; face.worry = sat(-P.brow) * .3f; face.squint = sat(P.smile - .5f) * .5f; face.lookYaw = clampf(P.gaze.x, -1, 1) * .42f; face.lookPitch = clampf(P.gaze.y, -1, 1) * .32f;
}
void heroReach(Figure& F, const BodyFit& f) {
	if (!F.bladeOn || F.bladeK < .01f) return; const bool pair = armPair(F.arm); const int haupt = F.arm == Arm::Bow ? 0 : 1; std::vector<Xf> o; Face face;
	const auto ruecke = [&](int i, V3 d) { F.grip[i] += d; F.j.wrist[i] += d; F.j.hand[i].p += d; };
	for (int n = 0; n < 6; ++n) { HeroStretch st; heroPose(F, f, o, face, &st); bool weit = false; // die Schulter geht jedes Mal etwas anders mit, darum in Schritten
		const auto lang = [&](int i) { return F.firm[i] > .01f && st.arm[i] > 1.012f; }; const auto weg = [&](int i) { return st.pull[i] * (1.05f * sat(F.firm[i])); }; const int neben = 1 - haupt;
		if (pair) { for (int i = 0; i < 2; ++i) if (lang(i)) { const V3 d = weg(i); weit = true; (i == haupt ? F.blade : F.blade2).p += d; ruecke(i, d); } }
		else { V3 mit; if (lang(haupt)) mit = weg(haupt); else if (lang(neben)) mit = weg(neben); // die ganze Waffe folgt dem laengeren Weg der fuehrenden Hand
			if (lang(neben) && F.firm[haupt] > .01f && F.arm != Arm::Bow && F.arm != Arm::Shield) { const V3 ax = F.blade.dir({1, 0, 0}), d = weg(neben); const float s = dot(d, ax), ab = dot(F.grip[haupt] - F.grip[neben], ax); // die zweite Hand rutscht am Schaft nach, hoechstens bis neben die erste: beide zugleich erreicht ein kurzer Arm sonst nie
				if (s * ab > 0) { const V3 r = ax * (std::copysign(std::min(std::fabs(s), std::max(0.f, std::fabs(ab) - .09f)), s)); ruecke(neben, r); weit = true; if (!lang(haupt)) mit = d - r; } }
			if (lang(haupt) || lang(neben)) { weit = true; F.blade.p += mit; for (int k = 0; k < 2; ++k) if (F.firm[k] > .01f) ruecke(k, mit); } }
		if (!weit) return; }
}
} // namespace aether
