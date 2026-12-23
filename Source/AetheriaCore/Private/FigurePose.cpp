// Haltungen und Bewegungszyklen. Jede Funktion beschreibt eine Zielhaltung; Uebergaenge klingen als Abweichung aus (keine Spruenge).
#include "Aether/Figure.h"
#include "Aether/Band.h"
#include <cstring>

namespace aether {

// Eine Schwelle fuer Haltung und Uebergang; zwei verschiedene Werte liessen den Koerper springen.
static bool diving(const Mover& m) { return m.waterZ - m.p.z > 1.6f; }

Look playerLook(int s) {
	Look l; l.glider = true; l.scarfOn = true; l.bag = true; l.iris = 0; l.seed = uint32_t(11 + s); l.collar = true; l.skirtLen = .50f;
	switch (s & 3) {
	case 0: l.coat = hex(0x5c7d76); l.hair = hex(0x33262b); break;
	case 1: l.coat = hex(0x8d6749); l.hair = hex(0xa8643a); l.iris = 1; l.style = HairStyle::Ponytail; l.skin = hex(0xf0c6a6); l.scarf = hex(0xe2b04a); break;
	case 2: l.coat = hex(0x625a80); l.hair = hex(0xd9c9a8); l.iris = 2; l.style = HairStyle::Messy; l.skin = hex(0xb97f5c); l.scarf = hex(0xd98a3a); break;
	default: l.coat = hex(0x737c50); l.hair = hex(0x1f2430); l.iris = 3; l.style = HairStyle::Braids; l.skin = hex(0x8d5c40); l.scarf = hex(0xdfe3d6); break;
	}
	return l;
}
Look npcLook(int s) {
	Look l; l.seed = uint32_t(40 + s * 7);
	switch (s) {
	case 1: l.h = .975f; l.style = HairStyle::Bun; l.hair = hex(0x4a2f2a); l.coat = hex(0x7b5360); l.lining = hex(0x5b3745); l.shirt = hex(0xefe5cd); l.pants = hex(0x46546b); l.skirt = 1; l.skirtLen = .72f; l.apron = true; l.iris = 1; l.collar = false; l.trim = hex(0xe0b257); break; // Yuna, Weberin
	case 2: l.h = 1.07f; l.bulk = 1.2f; l.chest = 1.12f; l.style = HairStyle::Short; l.hair = hex(0x77736e); l.beard = true; l.coat = hex(0x8b6b45); l.lining = hex(0x5f4930); l.shirt = hex(0xc9b892); l.pants = hex(0x4d4338); l.skirt = 2; l.skirtLen = .2f; l.apron = true; l.iris = 4; l.skin = hex(0xd79f7c); l.trim = hex(0x4f6b5a); l.brow = 1; break; // Aurel, Zimmermann
	case 3: l.h = .985f; l.style = HairStyle::Ponytail; l.hair = hex(0xb5532f); l.coat = hex(0x4d6484); l.lining = hex(0xd8c79c); l.pants = hex(0x5b4a3f); l.skirt = 2; l.skirtLen = .24f; l.cape = true; l.bag = true; l.scarfOn = false; l.iris = 3; l.trim = hex(0xe3c15a); break; // Mira, Botin
	case 4: l.h = .74f; l.head = 1.24f; l.leg = .92f; l.style = HairStyle::Messy; l.hair = hex(0x5d3b22); l.coat = hex(0xa97f4c); l.lining = hex(0x8a5c2a); l.shirt = hex(0xe8ddc2); l.pants = hex(0x4e5f56); l.skirt = 2; l.skirtLen = .16f; l.scarfOn = true; l.scarf = hex(0x4f7d78); l.iris = 2; l.collar = false; break; // Nilo
	case 6: l.h = .94f; l.bulk = 1.08f; l.chest = 1.04f; l.style = HairStyle::Bun; l.hair = hex(0xa9a49c); l.coat = hex(0x9a6a4e); l.lining = hex(0x6d4736); l.shirt = hex(0xd9cfb8); l.pants = hex(0x59605a); l.boots = hex(0x4f3f34); l.skirt = 2; l.skirtLen = .26f; l.apron = true; l.iris = 2; l.collar = false; l.skin = hex(0xddaa88); l.trim = hex(0x6f938c); l.brow = 1; break; // Ilda, Toepferin
	default: l.h = .775f; l.head = 1.22f; l.leg = .94f; l.style = HairStyle::Braids; l.hair = hex(0xd6a45c); l.coat = hex(0x76906a); l.lining = hex(0x4e6942); l.shirt = hex(0xf0e6d0); l.pants = hex(0x7a5a4a); l.skirt = 1; l.skirtLen = .40f; l.iris = 0; l.collar = false; l.trim = hex(0xc63f26); break; // Fenja
	}
	return l;
}

namespace {
constexpr size_t kPoseN = sizeof(Pose) / sizeof(float);
struct PF { float f[kPoseN]; };
PF toF(const Pose& p) { PF r; std::memcpy(&r, &p, sizeof(Pose)); return r; }
Pose fromF(const PF& r) { Pose p; std::memcpy(static_cast<void*>(&p), &r, sizeof(Pose)); return p; }
Pose mixP(const Pose& a, const Pose& b, float k) { PF x = toF(a); const PF y = toF(b); for (size_t i = 0; i < kPoseN; ++i) x.f[i] = mix(x.f[i], y.f[i], k); return fromF(x); }
float fr(float x) { return x - std::floor(x); }
void curlAll(Pose& P, int i, float c, float th = -1) { for (int k = 0; k < 5; ++k) P.curl[i][k] = c; P.curl[i][4] = th < 0 ? c * .6f : th; }

Pose stand() {
	Pose P; P.hip = {0, 0, -.012f}; for (int i = 0; i < 2; ++i) { P.hand[i] = {.10f, .17f, -.92f}; P.elbow[i] = {-.9f, .45f, -.1f}; P.knee[i] = {1, .12f, 0}; P.foot[i] = {i ? .02f : -.02f, .015f, 0}; P.footY[i] = .16f; P.footP[i] = P.toe[i] = P.shrug[i] = P.handIk[i] = 0; P.footIk[i] = 1; P.handR[i] = {-.06f, 0, .1f}; for (int k = 0; k < 5; ++k) P.curl[i][k] = .28f + .05f * float(k); P.curl[i][4] = .25f; } return P;
}

// Gehen, Laufen, Sprinten als ein Zyklus. ph: Doppelschritt-Phase, dir: lokale Bewegungsrichtung
float dutyOf(float v) { return v < 4.f ? mix(.63f, .40f, smooth(1.4f, 3.6f, v)) : mix(.40f, .31f, smooth(4.f, 7.f, v)); }
float cycleLen(float v) { return v < 1.5f ? mix(.75f, 1.30f, sat(v / 1.5f)) : v < 4.3f ? mix(1.30f, 2.35f, (v - 1.5f) / 2.8f) : mix(2.35f, 3.45f, sat((v - 4.3f) / 2.9f)); }
void locomotion(Pose& P, float ph, float v, V2 dir, float scale) {
	const float run = smooth(1.9f, 3.7f, v), spr = smooth(4.6f, 7.f, v), duty = dutyOf(v), C = cycleLen(v), S = duty * C / scale; const float am = sat(v / .8f);
	for (int i = 0; i < 2; ++i) {
		const float p = fr(ph + .5f * float(i)); float x, z = 0, pitch, toe = 0;
		if (p < duty) { const float s = p / duty; x = S * (.5f - s); pitch = mix(.38f, .16f, run) * (1 - smooth(0, .22f, s)); const float lift = smooth(.58f, 1.f, s); pitch -= lift * mix(.62f, .85f, run); toe = lift * .7f; z = lift * mix(.055f, .09f, run); }
		else { const float s = (p - duty) / (1 - duty); const float e = s * s * (3 - 2 * s); x = S * (-.5f + e); const float arc = std::sin(kPi * std::pow(s, .82f)); z = arc * mix(.10f, mix(.30f, .42f, spr), run) + mix(.055f, .09f, run) * (1 - smooth(0, .35f, s)); pitch = mix(-mix(.62f, 1.25f, run), mix(.38f, .16f, run), smooth(.12f, .9f, s)); toe = .7f * (1 - smooth(0, .3f, s)); if (run > 0) x += -.10f * run * std::sin(kPi * s) * (1 - s); }
		P.foot[i] = {dir.x * x * am, P.foot[i].y * (1 - run) - .035f * run + dir.y * x * am * (i ? 1.f : -1.f), z * am}; P.footP[i] = pitch * am * (dir.x < -.2f ? -.5f : 1.f); P.toe[i] = toe * am; P.footY[i] = mix(.14f, .03f, run); P.knee[i] = {1, mix(.1f, .02f, run), 0};
		const float sw = -std::cos(kTau * (p - .02f)); // -1 Hand hinten, +1 vorn (gegengleich zum Bein)
		const V3 bk = mix(V3{-.25f, .17f, -.92f}, mix(V3{-.42f, .20f, -.52f}, V3{-.52f, .20f, -.36f}, spr), run), fw = mix(V3{.36f, .08f, -.88f}, mix(V3{.52f, -.02f, -.30f}, V3{.60f, -.04f, -.12f}, spr), run); const float w = sw * .5f + .5f; P.hand[i] = mix(P.hand[i], mix(bk, fw, w) + V3{0, 0, -.08f * run * std::sin(kPi * w)}, am); P.elbow[i] = {-.9f, mix(.4f, .25f, run), mix(-.1f, -.45f, run)}; P.handR[i] = {-.05f, 0, .15f}; for (int k = 0; k < 5; ++k) P.curl[i][k] = mix(.3f, .78f, run);
	}
	const float two = kTau * (2 * ph - duty), one = kTau * ph; const float c1 = std::cos(one); P.hip = {.0f, .018f * std::sin(one - duty * kPi) * (1 - run) * am, mix(-.022f + .014f * std::cos(two), -.055f - .042f * std::cos(two), run) * am - .008f};
	P.hipR = {.055f * std::sin(one) * am, -.02f - .10f * run, mix(.13f, .20f, run) * c1 * am}; P.spineR = {-.04f * std::sin(one) * am, -.03f - .10f * run - .10f * spr, -.10f * c1 * am}; P.chestR = {0, -.02f - .03f * run, -mix(.14f, .26f, run) * c1 * am}; P.neckR = {0, .05f + .10f * run + .06f * spr, .04f * c1 * am}; P.headR = {0, .05f + .09f * run + .06f * spr + .02f * std::cos(two) * run, .06f * c1 * am};
}

Pose airPose(float vz, float side, float ground, float t) {
	const float up = smooth(-1.f, 5.f, vz), fall = smooth(-2.f, -14.f, vz); Pose P = stand(); const int a = side > 0 ? 0 : 1, b = 1 - a;
	P.foot[a] = mix(V3{.10f, .03f, .20f}, V3{.20f, 0, .40f}, up); P.foot[b] = mix(V3{-.20f, .04f, .16f}, V3{-.34f, .02f, .10f}, up); P.footP[a] = mix(-.35f, -.55f, up); P.footP[b] = -.8f; P.toe[a] = P.toe[b] = 0;
	for (int i = 0; i < 2; ++i) { P.footIk[i] = 0; const float w = std::sin(t * 9.f + float(i) * 2.f); P.hand[i] = mix(mix(V3{.18f, .72f, -.18f}, V3{i == a ? -.25f : .55f, .42f, i == a ? -.45f : .25f}, up), V3{.05f + .1f * w, .85f, .42f + .08f * w}, fall); P.elbow[i] = {-.6f, .1f, -.7f}; curlAll(P, i, .12f); P.handR[i] = {.25f, 0, 0}; }
	P.hip = {0, 0, 0}; P.bodyR = {0, mix(-.06f, -.20f, up) - .05f * fall, 0}; P.spineR = {0, mix(-.16f, .05f, up), 0}; P.chestR = {0, .04f * up, (a ? -1.f : 1.f) * .16f * up}; P.hipR = {0, 0, (a ? 1.f : -1.f) * .16f * up}; P.headR = {0, mix(-.28f, .12f, up), 0}; P.brow = .2f * fall; P.mouth = .25f * fall;
	const float reach = smooth(1.5f, .25f, ground) * (1 - up); for (int i = 0; i < 2; ++i) { P.foot[i] = mix(P.foot[i], V3{i ? .10f : -.02f, .03f, .01f}, reach); P.footP[i] = mix(P.footP[i], .12f, reach); } return P;
}

// Windtritt bei 60 Bildern: 0-2 anziehen, 3-5 strecken, 6-12 beschleunigen, 13-22 aufrichten
Pose kickPose(float kt, float side, const Pose& air) {
	const int K = side > 0 ? 1 : 0, O = 1 - K; const float s = side > 0 ? 1.f : -1.f; const float f = kt * 60.f; Pose A = stand(); A.footIk[0] = A.footIk[1] = 0; Pose B = A, C = A;
	A.foot[K] = {.16f, -.02f, .52f}; A.footP[K] = .15f; A.foot[O] = {-.12f, 0, .10f}; A.footP[O] = -.7f; A.hip = {-.02f, 0, -.05f}; A.hipR = {-.12f * s, .10f, -.55f * s}; A.spineR = {0, -.32f, .15f * s}; A.chestR = {0, -.12f, .35f * s}; A.headR = {0, .22f, .12f * s}; A.hand[K] = {-.30f, .42f, -.40f}; A.hand[O] = {.55f, .15f, -.08f}; A.brow = .5f; // Knie hoch, Huefte eingedreht
	B.foot[K] = {-.20f, .02f, -.14f}; B.footP[K] = .05f; B.toe[K] = -.1f; B.foot[O] = {.20f, 0, .42f}; B.footP[O] = -.5f; B.hip = {.05f, 0, .05f}; B.hipR = {.10f * s, -.12f, .42f * s}; B.spineR = {0, .06f, -.10f * s}; B.chestR = {0, .10f, -.34f * s}; B.headR = {0, .06f, .0f}; B.hand[K] = {.62f, .22f, .10f}; B.hand[O] = {-.42f, .50f, -.25f}; B.bodyR = {0, -.16f, 0}; B.brow = .5f; // Bein gestreckt, Kontakt
	C.foot[K] = {-.44f, .02f, .06f}; C.footP[K] = -1.15f; C.foot[O] = {.16f, 0, .46f}; C.footP[O] = -.55f; C.hip = {.06f, 0, .06f}; C.hipR = {0, -.10f, .30f * s}; C.spineR = {0, .12f, -.1f * s}; C.chestR = {0, .16f, -.2f * s}; C.headR = {0, .10f, 0}; C.hand[K] = {.30f, .62f, .38f}; C.hand[O] = {-.50f, .55f, .02f}; C.bodyR = {0, -.34f, 0};
	for (Pose* q : {&A, &B, &C}) for (int i = 0; i < 2; ++i) { q->elbow[i] = {-.6f, .2f, -.6f}; curlAll(*q, i, .25f); }
	if (f < 2.4f) return mixP(air, A, smooth(-.6f, 2.2f, f)); if (f < 5) return mixP(A, B, smooth(2.4f, 4.4f, f)); if (f < 12) return mixP(B, C, smooth(5, 10, f)); return mixP(C, air, smooth(12, 22, f));
}
} // namespace

static uint32_t stateKey(const FigureInput& in) {
	const Mover& m = *in.m; uint32_t k = uint32_t(m.mode); if (m.mode == Move::Slide) k = 20; if (in.seated) k = 40 + uint32_t(in.act); if (in.cast && in.cast->st != Cast::Idle) k |= (uint32_t(in.cast->cur) + 1) << 8 | uint32_t(in.cast->st) << 12; if (m.kickT < Mover::kKickLen && m.mode == Move::Air) k |= 1u << 16; if (m.mode == Move::Swim) k |= (diving(m) ? 1u : 0u) << 17; if (in.fight && in.blade && in.fight->drawn()) k |= 1u << 18 | uint32_t(in.fight->cur) << 20 | uint32_t(in.fight->count & 1) << 23 | (in.fight->charge > .12f ? 1u : 0u) << 24; return k;
}

void Figure::target(Pose& T, float dt, const FigureInput& in) {
	const Mover& m = *in.m; const float sc = look.h; const V3 lv = rot(qYaw(-m.yaw), vSm); const float sp = len(flat(vSm)); speed = sp;
	T = stand(); const float br = std::sin(clock * 1.7f + float(look.seed)); const float air = clock; float ground = 9; if (!m.grounded() && in.world) { const RayHit h = in.world->col.ray(m.p + V3{0, 0, .3f}, {0, 0, -1}, 4.f); if (h.hit) ground = h.t - .3f; }
	const float acc = clampf(lean.x, -1, 1);
	if (in.seated) {
		const float c = in.cycle * kTau; T.footIk[0] = T.footIk[1] = 1;
		auto sit = [&](float h) { T.hip = {-.04f, 0, h / sc - .90f + .06f}; for (int i = 0; i < 2; ++i) { T.foot[i] = {.36f + (i ? .04f : -.02f), .03f, 0}; T.knee[i] = {.8f, .15f, .6f}; T.hand[i] = {.62f, .02f, -.62f}; T.elbow[i] = {-.7f, .5f, -.4f}; } T.spineR.y = -.08f; T.headR.y = -.05f; };
		auto kneel = [&] { T.hip = {-.02f, 0, -.42f}; T.foot[0] = {.26f, .04f, 0}; T.foot[1] = {-.34f, .0f, .05f}; T.footP[1] = -1.1f; T.toe[1] = 1.0f; T.knee[1] = {.6f, .1f, -.8f}; T.footIk[1] = 0; };
		switch (in.act) {
		case Act::Weave: { sit(.47f); const float beat = bump(fr(in.cycle), 0, .12f, .5f), th = std::sin(c * .5f); T.spineR = {.06f * th, -.16f + .12f * beat, .08f * th}; T.chestR = {0, -.05f, .10f * th}; T.hand[0] = {.72f - .20f * beat, .05f + .18f * sat(-th), -.18f}; T.hand[1] = {.72f - .20f * beat, .05f + .18f * sat(th), -.18f}; curlAll(T, 0, .5f); curlAll(T, 1, .5f); T.headR = {0, -.26f, .12f * th}; for (int i = 0; i < 2; ++i) T.footP[i] = .25f * sat((i ? 1.f : -1.f) * std::sin(c * .5f + .8f)); T.smile = .3f; break; }
		case Act::Turn: { // Toepfern: Unterarme auf den Knien, beide Haende am Ton; oeffnen, hochziehen, glaetten
			sit(.50f); for (int i = 0; i < 2; ++i) { T.foot[i] = {.32f, .31f, 0}; T.knee[i] = {.6f, .5f, .7f}; T.elbow[i] = {-.3f, .8f, -.6f}; T.handR[i] = {.35f, 0, -.35f}; curlAll(T, i, .32f); T.hand[i] = {.78f, -.16f, -.34f}; T.handIk[i] = in.reach ? 1.f : 0.f; } const float u = fr(in.cycle), up = smooth(.35f, .70f, u) - smooth(.88f, .98f, u); T.spineR = {0, -.44f + .05f * up, 0}; T.chestR = {0, -.22f, 0}; T.neckR.y = .04f; T.headR = {.04f * br, -.10f, .05f * std::sin(clock * .5f)}; T.gaze.y = -.3f; T.smile = .2f; break; }
		case Act::Crank: { // Kurbeln: breiter Stand, Gewicht wandert mit dem Griff
			const float s = std::sin(in.cycle), q = std::cos(in.cycle); T.foot[0] = {.20f, .05f, 0}; T.foot[1] = {-.26f, .07f, 0}; T.hip = {.03f, .035f * s, -.07f - .03f * (1 - q)}; T.hipR.z = .10f; T.spineR = {-.05f * s, -.24f - .07f * (1 - q), .06f * s}; T.chestR = {0, -.10f, .05f * s}; T.headR = {0, -.02f, .10f * std::sin(clock * .4f)}; for (int i = 0; i < 2; ++i) { T.hand[i] = {.56f, -.04f, -.28f + .16f * q}; T.elbow[i] = {-.4f, .7f, -.7f}; T.handIk[i] = in.reach ? 1.f : 0.f; curlAll(T, i, .85f); } T.smile = .15f; break; }
		case Act::Dine: { // Essen: Becher heben, zum Mund, absetzen; dazwischen zur Seite plaudern
			sit(.45f); const float u = fr(clock * .085f + float(look.seed) * .37f), lift = smooth(.05f, .16f, u) - smooth(.30f, .42f, u), drink = smooth(.15f, .20f, u) - smooth(.27f, .32f, u), toast = smooth(.55f, .62f, u) - smooth(.72f, .80f, u), t = std::sin(clock * 1.3f + float(look.seed)); T.spineR.y = -.12f + .06f * drink; T.hand[1] = mix(mix(V3{.72f, .06f, -.46f}, V3{.50f, -.20f, .13f}, lift), V3{.86f, .02f, .04f}, toast); T.elbow[1] = {-.5f, .7f, -.5f}; T.handR[1] = {0, 0, 0}; curlAll(T, 1, .62f); T.hand[0] = {.72f + .02f * t, .02f, -.47f}; T.elbow[0] = {-.5f, .7f, -.5f}; curlAll(T, 0, .35f);
			T.headR = {.03f * t, mix(-.10f, .20f, drink), (1 - lift) * .45f * std::sin(clock * .31f + float(look.seed) * 1.7f)}; T.smile = .55f; T.mouth = lift < .1f ? .25f * sat(std::sin(clock * 7.f + float(look.seed)) * std::sin(clock * 1.1f)) : 0.f; break; }
		case Act::Dig: { // kniend graben oder jaeten: Stich, Hebel, ablegen
			kneel(); const float u = fr(in.cycle), st = smooth(.0f, .18f, u) - smooth(.30f, .45f, u), side = smooth(.45f, .62f, u) - smooth(.80f, .95f, u); T.spineR = {.10f * side, -.38f - .12f * st, -.12f * side}; T.chestR.y = -.08f; T.hand[1] = mix(mix(V3{.62f, .04f, -.62f}, V3{.60f, -.02f, -.84f}, st), V3{.42f, .42f, -.62f}, side); T.hand[0] = {.60f - .06f * side, .12f, -.80f}; curlAll(T, 1, .95f); curlAll(T, 0, .35f); T.elbow[0] = T.elbow[1] = {-.6f, .6f, -.2f}; T.headR = {0, -.24f, .20f * side}; T.gaze.y = -.2f; break; }
		case Act::Work: { if (look.beard) { // Zimmermann: Hammerschlag im Takt des Klangs, linke Hand haelt das Werkstueck
				const float u = fr(in.cycle), hit = 1 - smooth(0, .12f, u) + smooth(.88f, 1.f, u), up = smooth(.30f, .72f, u) * (1 - smooth(.86f, 1.f, u)); T.spineR = {0, -.26f - .05f * hit, .05f * up}; T.chestR = {0, -.05f + .06f * up, -.10f * up}; T.hand[0] = {.66f, -.10f, -.42f}; T.hand[1] = mix(V3{.62f, .02f, -.34f}, V3{.34f, .26f, .16f}, up); T.elbow[0] = {-.6f, .7f, -.4f}; T.elbow[1] = {-.5f, .9f, -.2f}; curlAll(T, 0, .5f); curlAll(T, 1, .97f); T.headR = {0, -.26f, .02f * br}; T.brow = .3f; break; }
			const float a = std::sin(clock * 2.1f), b = std::sin(clock * 1.3f + 1); T.spineR.y = -.22f; T.chestR = {0, -.06f, .08f * b}; T.hand[0] = {.66f, -.06f, -.42f + .03f * b}; T.hand[1] = {.68f + .06f * a, -.02f + .08f * b, -.38f + .04f * a}; curlAll(T, 0, .55f); curlAll(T, 1, .7f); T.headR = {0, -.28f, .1f * b}; T.elbow[0] = T.elbow[1] = {-.6f, .7f, -.4f}; break; }
		case Act::Saw: { const float a = std::sin(clock * 6.2f); T.foot[0] = {.24f, .03f, 0}; T.foot[1] = {-.24f, .08f, 0}; T.hip = {.02f + .02f * a, 0, -.10f}; T.hipR.z = .25f; T.spineR = {0, -.34f - .04f * a, .1f}; T.chestR = {0, -.08f, .12f * a}; T.hand[0] = {.60f, .0f, -.45f}; T.hand[1] = {.36f + .22f * a, .02f, -.44f - .10f * a}; curlAll(T, 0, .5f); curlAll(T, 1, .95f); T.headR = {0, -.14f, -.05f}; T.brow = .25f; break; }
		case Act::Sit: { sit(.45f); T.headR = {.03f * br, -.02f + .03f * std::sin(clock * .4f), .25f * std::sin(clock * .23f)}; T.spineR.y = .02f; break; }
		case Act::Sleep: { T.bodyR = {0, kPi * .5f, 0}; T.hip = {-.1f, 0, -.90f + .13f}; T.footIk[0] = T.footIk[1] = 0; for (int i = 0; i < 2; ++i) { T.hand[i] = {.20f, -.16f, -.62f}; T.foot[i] = {.05f, .02f, .03f}; T.footP[i] = -.5f; } T.chestR.y = .03f * br; T.open = 0; T.headR = {0, -.18f, .3f}; T.smile = .2f; break; }
		case Act::Look: { const float w = std::sin(clock * .31f + float(look.seed)); T.hip = {0, .03f * w, -.015f}; T.hipR.x = .05f * w; T.hand[0] = {-.16f, -.22f, -.72f}; T.hand[1] = {-.18f, -.20f, -.70f}; T.elbow[0] = T.elbow[1] = {-.8f, .9f, 0}; T.headR = {0, .06f * std::sin(clock * .17f), .45f * std::sin(clock * .21f + float(look.seed))}; T.gaze.x = .3f * std::sin(clock * .21f + .4f + float(look.seed)); break; }
		case Act::Hang: { const float a = .5f + .5f * std::sin(clock * 1.1f); T.hand[0] = {.55f, .10f, .62f}; T.hand[1] = {.55f - .15f * a, .10f, mix(.68f, -.25f, smooth(.55f, .95f, a))}; T.spineR = {0, mix(.08f, -.22f, smooth(.55f, .95f, a)), 0}; T.headR.y = mix(.25f, -.2f, smooth(.55f, .95f, a)); curlAll(T, 0, .6f); curlAll(T, 1, .6f); T.elbow[0] = T.elbow[1] = {-.2f, .7f, -.8f}; break; }
		case Act::Repair: { kneel(); const float a = fr(in.cycle), hit = smooth(.25f, .75f, a) * (1 - smooth(.86f, 1.f, a)); T.spineR.y = -.28f; T.hand[0] = {.62f, -.05f, -.68f}; T.hand[1] = mix(V3{.60f, .02f, -.62f}, V3{.34f, .22f, .22f}, hit); curlAll(T, 1, .95f); curlAll(T, 0, .5f); T.headR.y = -.25f; T.brow = .3f; break; }
		case Act::Read: { T.hand[0] = {.55f, -.10f, -.16f}; T.hand[1] = {.55f, -.10f, -.16f}; curlAll(T, 0, .55f); curlAll(T, 1, .55f); T.headR.y = -.32f; T.gaze = {.35f * std::sin(clock * .9f), -.4f}; T.elbow[0] = T.elbow[1] = {-.4f, .5f, -.8f}; break; }
		default: break;
		}
		T.chestR.y += .012f * br;
	} else switch (m.mode) {
	case Move::Ground: {
		const float v = sp; if (v > .12f) { const V2 d{lv.x / std::max(v, .01f), lv.y / std::max(v, .01f)}; const float C = cycleLen(v / std::sqrt(sc)) * sc; phase = fr(phase + v * dt / C); locomotion(T, phase, v / std::sqrt(sc), d, sc); idleT = 0; } else { idleT += dt; const float w = std::sin(clock * .42f); T.hip.y = .020f * w; T.hipR.x = .045f * w; T.chestR = {-.03f * w, .014f * br, .03f * std::sin(clock * .3f)}; T.shrug[0] = T.shrug[1] = .004f * br; T.headR = {-.02f * w, .02f * br, .10f * std::sin(clock * .27f) * smooth(2, 6, idleT)}; for (int i = 0; i < 2; ++i) T.hand[i] += V3{.01f * br, .015f * br * .5f, .006f * br};
			const float id = fr(idleT / 14.f) * 14.f; const float k = bump(id, 7.f, 8.f, 8.6f) + (id >= 8.6f && id < 10.4f ? 1.f : 0.f) - (id >= 8.6f ? 0.f : 0.f); const float kk = id < 7 ? 0 : id < 10.4f ? std::max(smooth(7, 8, id), 0.f) : 1 - smooth(10.4f, 11.2f, id); (void)k; if (look.glider && kk > 0) { T.hand[1] = mix(T.hand[1], V3{.46f, -.30f, -.34f}, kk); T.hand[0] = mix(T.hand[0], V3{.50f, -.16f, -.42f}, kk); T.headR.y -= .28f * kk; T.elbow[0] = T.elbow[1] = mix(V3{-.9f, .45f, -.1f}, V3{-.4f, .6f, -.7f}, kk); T.handR[1].z += .25f * std::sin(clock * 7) * kk; } } // bindet das rote Band nach
		// Beschleunigung, Kurvenlage, Landung
		const float br2 = clampf(-acc, 0, 1); T.bodyR = {clampf(bankS.x, -.32f, .32f), -.15f * acc, 0}; T.hip.x -= .05f * acc; if (br2 > .2f && sp < 6) { T.hip.z -= .06f * br2; }
		const float c = landC; T.hip.z -= .40f * c; T.hip.x -= .05f * c; T.spineR.y -= .62f * c; T.headR.y += .35f * c; for (int i = 0; i < 2; ++i) { T.hand[i] = mix(T.hand[i], V3{.12f, .55f, -.62f}, sat(c * 1.6f)); T.foot[i].y += .05f * c; }
		if (rollT < .62f) { const float u = rollT / .62f; const float k = bump(u, 0, .28f, 1.f); T.bodyR.y -= kTau * smooth(.02f, .95f, u); T.hip.z = mix(T.hip.z, -.52f, k); for (int i = 0; i < 2; ++i) { T.foot[i] = mix(T.foot[i], V3{.20f, 0, .30f}, k); T.hand[i] = mix(T.hand[i], V3{.55f, .02f, -.55f}, k); T.footIk[i] = 1 - k; } T.spineR.y -= .7f * k; T.headR.y -= .5f * k; }
		if (const float d = m.waterZ - m.p.z; d > .35f) for (int i = 0; i < 2; ++i) T.hand[i] = mix(T.hand[i], V3{.25f, .75f, .0f}, smooth(.6f, 1.05f, d));
		break; }
	case Move::Slide: { T.hip = {-.18f, 0, -.34f}; T.bodyR = {0, .16f, 0}; T.foot[0] = {.42f, .02f, .02f}; T.foot[1] = {.10f, .06f, .0f}; T.footP[0] = .25f; T.spineR.y = -.12f; T.hand[0] = {.25f, .75f, .15f + .05f * std::sin(clock * 8)}; T.hand[1] = {-.45f, .45f, -.62f}; T.headR.y = -.05f; T.knee[1] = {1, .5f, .3f}; T.brow = .3f; break; }
	case Move::Air: { const Pose A = airPose(m.v.z, kickSide, ground, air); T = m.kickT < Mover::kKickLen ? kickPose(m.kickT, kickSide, A) : A; if (rollT > 1) T.bodyR.x = bankS.x * .5f; break; }
	case Move::Glide: {
		const float o = smooth(0, .35f, m.modeTime), jerk = bump(m.modeTime, .02f, .16f, .42f); T.bodyR = {m.bank * .55f, -.78f - .22f * m.pitch + .35f * jerk, 0}; T.hip = {-.18f, 0, .02f + .05f * jerk}; T.hipR = {0, .10f, 0}; T.spineR = {m.bank * .12f, .16f, m.bank * .10f}; T.chestR = {0, .16f, 0}; T.neckR.y = .28f; T.headR = {-m.bank * .25f, .30f - .15f * smooth(5, 1, ground), m.bank * .35f};
		for (int i = 0; i < 2; ++i) { const float s = i ? 1.f : -1.f; T.handIk[i] = o; T.shrug[i] = .035f + .03f * jerk; T.hand[i] = {.45f, .25f, .75f}; T.elbow[i] = {-.2f, .8f, -.6f}; T.foot[i] = {-.10f + .05f * std::sin(clock * 1.7f + float(i)) - (i ? .06f : 0.f) + .30f * jerk, .01f - s * m.bank * .06f, .05f + (i ? .06f : .0f)}; T.footP[i] = -1.05f; T.footIk[i] = 0; curlAll(T, i, .95f, .8f); T.knee[i] = {1, .05f, 0}; }
		const float l = smooth(2.2f, .3f, ground) * smooth(0, -.4f, m.v.z); T.bodyR.y = mix(T.bodyR.y, .05f, l); for (int i = 0; i < 2; ++i) { T.foot[i] = mix(T.foot[i], V3{i ? .28f : .08f, .02f, i ? .10f : .02f}, l); T.footP[i] = mix(T.footP[i], .15f, l); } break; }
	case Move::Climb: {
		const float mv = sat(len(m.climbVel)); T.hip = {-.05f, 0, -.06f}; T.bodyR = {0, .02f, 0}; T.spineR = {-.05f * m.climbVel.x, .02f, 0}; for (int i = 0; i < 2; ++i) { T.handIk[i] = 1; T.footIk[i] = 0; T.hand[i] = {.6f, .3f, .7f}; T.elbow[i] = {-.5f, .75f, -.7f}; T.knee[i] = {.7f, .9f, .25f}; T.footP[i] = -.12f; curlAll(T, i, .62f, .3f); T.handR[i] = {0, 0, 0}; } T.headR = {0, .30f + .18f * sat(m.climbVel.y), .55f * clampf(m.climbVel.x, -1, 1)}; T.gaze = {.4f * clampf(m.climbVel.x, -1, 1), .3f * mv}; T.brow = .2f; break; }
	case Move::Mantle: {
		const float u = sat(m.modeTime / .55f); Pose A = stand(), B = stand(); for (int i = 0; i < 2; ++i) { A.hand[i] = {.5f, .2f, .75f}; B.hand[i] = {.32f, .18f, -.80f}; A.elbow[i] = {-.5f, .7f, -.6f}; B.elbow[i] = {-.9f, .5f, .2f}; A.footIk[i] = B.footIk[i] = 0; curlAll(A, i, .6f); curlAll(B, i, .15f); B.handR[i] = {-.9f, 0, 0}; } A.foot[0] = {.12f, .02f, .12f}; A.foot[1] = {-.05f, .02f, .02f}; A.hip = {-.1f, 0, 0}; A.headR.y = .3f; B.foot[1] = {.26f, .05f, .46f}; B.foot[0] = {-.22f, .02f, .06f}; B.footP[0] = -.9f; B.hip = {-.05f, 0, -.10f}; B.spineR.y = -.5f; B.hipR.y = -.25f; B.headR.y = .35f; B.brow = .4f; T = u < .55f ? mixP(A, B, smooth(.1f, .55f, u)) : mixP(B, T, smooth(.55f, 1.f, u)); break; }
	case Move::Swim: {
		const bool under = diving(m); const float k = smooth(.35f, 1.3f, len(vSm)); const float f = under ? 1.25f : .95f; const float cy = fr(clock * f); T.footIk[0] = T.footIk[1] = 0; Pose A = T, B = T;
		const float w = std::sin(clock * 3.1f); for (int i = 0; i < 2; ++i) { const float s = i ? 1.f : -1.f; A.hand[i] = {.45f + .12f * w * s, .60f + .14f * std::cos(clock * 3.1f), -.12f}; A.handR[i] = {0, 0, .7f * w}; A.foot[i] = {.12f * std::sin(clock * 3.6f + s), .10f + .05f * std::cos(clock * 3.6f + s), .08f + .06f * std::cos(clock * 3.6f + s)}; A.footP[i] = -.6f; curlAll(A, i, .15f); }
		A.bodyR.y = -.12f; A.headR.y = .2f; // Wassertreten; B: Brustzug
		const float pull = smooth(.05f, .45f, cy) * (1 - smooth(.55f, .8f, cy)), out = bump(cy, .02f, .25f, .5f), leg = bump(cy, .45f, .68f, .86f); const float pit = under ? clampf(std::atan2(vSm.z, std::max(.2f, sp)), -1.2f, 1.2f) : .06f + .10f * pull;
		B.bodyR.y = -1.45f + pit; B.hip = {-.20f, 0, under ? 0.f : .33f}; for (int i = 0; i < 2; ++i) { B.hand[i] = mix(V3{.12f, .06f, .97f}, V3{.30f, .10f, .25f}, pull) + V3{0, .62f, -.2f} * out; B.elbow[i] = {.1f, .9f, .1f}; const float fl = under ? .10f * std::sin(clock * 11.f + float(i) * kPi) : 0; B.foot[i] = V3{-.02f + fl, -.01f, .0f} + V3{-.10f, .26f, .36f} * (leg * (under ? .1f : 1.f)); B.footP[i] = -1.1f + .7f * leg; B.knee[i] = {.8f, .8f * leg, 0}; curlAll(B, i, .08f); } B.spineR.y = .10f + .12f * pull; B.neckR.y = .35f; B.headR.y = under ? .35f : .62f; B.mouth = under ? 0 : .3f * pull; T = mixP(A, B, k); break; }
	case Move::Swing: {
		const V3 r = rot(qYaw(-m.yaw), norm(m.swingAnchor - m.hand())); const float pump = clampf(lv.x / 9.f, -1, 1); T.bodyR = {std::atan2(r.y, std::max(r.z, .2f)) * .8f, -std::atan2(r.x, std::max(r.z, .2f)) * .8f, 0}; T.hand[1] = {.15f, .0f, .98f}; T.handIk[1] = 1; T.shrug[1] = .05f; T.elbow[1] = {-.4f, .8f, 0}; curlAll(T, 1, .97f, .8f); T.hand[0] = {-.15f, .75f, -.30f}; T.spineR = {-.10f, .10f * pump, 0}; for (int i = 0; i < 2; ++i) { T.footIk[i] = 0; T.foot[i] = {.32f * pump + (i ? .06f : -.12f), .0f, .10f + .10f * std::fabs(pump) + (i ? .0f : .12f)}; T.footP[i] = -.7f; } T.headR = {0, .15f, 0}; break; }
	default: break;
	}
	// Kraefte: Oberkoerper folgt dem Ziel, jede Geste hat eine eigene Silhouette
	const bool casting = in.cast && in.cast->st != Cast::Idle; castK = damp(castK, casting ? 1.f : 0.f, casting ? 26.f : 9.f, dt);
	if (casting && !in.seated) {
		const CastState& c = *in.cast; const PowerDef& D = powerDef(c.cur); const V3 to = c.target - (m.p + V3{0, 0, 1.3f * sc}); const V3 lt = rot(qYaw(-m.yaw), to); const float ay = clampf(std::atan2(lt.y, lt.x), -1.f, 1.f), ap = std::atan2(lt.z, len(flat(lt))); const bool still = m.mode == Move::Ground && sp < .6f; const float wu = c.st == Cast::Windup ? smooth(0, std::max(.05f, D.windup), c.t) : 1.f, rec = c.st == Cast::Recover ? smooth(0, D.recover, c.t) : 0.f; const float lo = m.mode == Move::Ground ? 1.f : 0.f; Pose Q = T; const float shake = std::sin(clock * 41.f) * .006f;
		auto stance = [&](float w, float d) { if (!still) return; Q.foot[0] = {.20f * w, .05f, 0}; Q.foot[1] = {-.20f * w, .09f, 0}; Q.footY[1] = .5f; Q.hip.z = T.hip.z - d; };
		switch (c.cur) {
		case Power::Water: { stance(1, .09f); const float fl = std::sin(clock * 2.4f), g = c.st == Cast::Windup ? wu : 1; Q.chestR.z = ay * .55f; Q.spineR.z = ay * .35f; Q.hand[1] = mix(V3{.25f, .35f, -.80f}, V3{.86f, .10f + .05f * fl, .12f + ap * .75f + .06f * fl}, g); Q.hand[0] = mix(V3{.1f, .3f, -.85f}, V3{.34f, .38f + .08f * fl, -.38f - .06f * fl}, g); Q.handR[1] = {-.35f, 0, -.9f}; for (int k = 0; k < 4; ++k) Q.curl[1][k] = c.st == Cast::Windup ? .1f + .5f * smooth(.03f + .05f * float(k), .12f + .05f * float(k), c.t) : .30f + .12f * std::sin(clock * 2.4f - float(k) * .7f); if (rec > 0) { Q.hand[1] = mix(Q.hand[1], V3{.72f, .25f, -.35f}, rec); curlAll(Q, 1, .05f); } Q.bodyR.y -= .05f; break; }
		case Power::Root: { const float dn = c.st == Cast::Windup ? smooth(0, .3f, c.t) : 1 - rec, up = c.st == Cast::Active ? smooth(0, .4f, c.t) : 0; if (still) { Q.hip = {.02f, 0, -.44f}; Q.foot[0] = {.28f, .03f, 0}; Q.foot[1] = {-.32f, 0, .05f}; Q.footP[1] = -1.1f; Q.toe[1] = 1; Q.knee[1] = {.6f, .1f, -.8f}; } Q.spineR.y = -.52f + .10f * up; Q.chestR = {.05f, -.18f, -.22f}; Q.hand[1] = {.50f, -.02f, -.95f}; Q.handIk[1] = still ? 1.f : 0.f; Q.handR[1] = {-1.35f, 0, -1.4f}; curlAll(Q, 1, .05f + .35f * up, .1f); Q.hand[0] = {.55f, .02f, -.40f}; Q.headR.y = .10f + .28f * up; Q = mixP(T, Q, dn); break; }
		case Power::Frost: { Q.hand[1] = {-.35f, .58f, -.55f}; Q.handR[1] = {.7f, 0, 0}; Q.hand[0] = {.50f, .48f, -.12f}; curlAll(Q, 1, .02f); curlAll(Q, 0, .1f); Q.chestR.z += .22f; Q.hip.z -= .05f * lo; Q.spineR.y -= .06f; break; }
		case Power::Thread: { const float th = c.st == Cast::Windup ? smooth(0, .1f, c.t) : 1; Q.chestR.z = mix(.55f, -.45f, th) + ay * .5f; Q.spineR.z = mix(.2f, -.15f, th); if (m.mode != Move::Swing) { Q.hand[1] = mix(V3{-.45f, .50f, .25f}, V3{.90f, .05f, .15f + ap * .85f}, th); Q.hand[0] = mix(V3{.6f, .1f, .1f}, V3{-.3f, .45f, -.5f}, th); curlAll(Q, 1, th > .5f ? .5f : .9f); } stance(1.1f, .06f); break; }
		case Power::Stone: { const float l = c.st == Cast::Windup ? 0 : c.st == Cast::Active ? smooth(0, 1.2f, c.t) : 1; if (still) { Q.foot[0] = {.03f, .19f, 0}; Q.foot[1] = {.03f, .19f, 0}; Q.footY[0] = Q.footY[1] = .55f; Q.knee[0] = Q.knee[1] = {.8f, .8f, 0}; Q.hip.z = T.hip.z - .24f + .10f * l; } Q.spineR.y = -.22f + .20f * l; for (int i = 0; i < 2; ++i) { Q.hand[i] = mix(V3{.45f, .20f, -.72f}, V3{.52f, .22f, .12f}, l) + V3{0, 0, shake * (1 - l) * 3}; Q.handR[i] = {-.3f, 0, 1.2f}; curlAll(Q, i, mix(.75f, .35f, l)); Q.elbow[i] = {-.5f, .7f, -.6f}; Q.shrug[i] = .03f * (1 - l); } Q.brow = .7f; Q.headR.y = .05f; if (rec > 0) Q = mixP(Q, T, rec); break; }
		case Power::Ember: { const float op = c.st == Cast::Windup ? smooth(.28f, .5f, c.t) : 1 - rec; const float cup = c.st == Cast::Windup ? smooth(0, .18f, c.t) : 1 - rec; stance(.6f, .04f); for (int i = 0; i < 2; ++i) { Q.hand[i] = mix(T.hand[i], mix(V3{.46f, -.26f, -.26f}, V3{.66f, .16f, .10f}, op), cup); Q.handR[i] = {-.2f, 0, .9f}; curlAll(Q, i, mix(.6f, .08f, op)); Q.elbow[i] = {-.5f, .5f, -.8f}; } Q.headR.y = mix(-.30f, .10f, op); Q.smile = .5f; break; }
		case Power::Echo: { const float st = c.st == Cast::Windup ? smooth(.1f, .32f, c.t) : 1; stance(.5f, .02f); Q.elbow[0] = Q.elbow[1] = {-.3f, .35f, -.9f}; Q.hand[0] = {.50f, -.12f, -.34f}; Q.handR[0] = {0, 0, .4f}; Q.hand[1] = mix(V3{.44f, -.30f, -.28f}, V3{.42f, .16f, .26f}, st); curlAll(Q, 1, .8f, .7f); curlAll(Q, 0, .4f); Q.headR = {.18f * st, -.12f + .15f * st, -.18f * st}; Q.open = mix(1.f, .15f, st * (1 - rec)); if (rec > 0) Q = mixP(Q, T, rec); break; }
		case Power::Wind: { const float p = c.st == Cast::Windup ? 0 : 1 - rec; stance(1.2f, .10f); Q.hand[1] = mix(V3{.10f, .22f, -.15f}, V3{.96f, .02f, .05f + ap * .8f}, p); Q.handR[1] = {-1.2f, 0, -1.4f}; curlAll(Q, 1, .04f); Q.hand[0] = mix(V3{.6f, .1f, -.1f}, V3{-.2f, .35f, -.5f}, p); Q.chestR.z = mix(.4f, -.35f, p) + ay * .4f; break; }
		default: break;
		}
		if (c.cur != Power::Root && c.cur != Power::Echo && c.cur != Power::Ember) { Q.headR.z += ay * .4f; Q.headR.y += ap * .4f; } T = Q;
	}
	// Himmelsband: Griff ans rote Band am Handgelenk, Faeden aufziehen, ein einziger Wurf
	if (in.kite) { const float w = std::sin(clock * 1.7f), z = std::sin(clock * 3.1f + 1); T.hand[1] = {.66f + .04f * z, .06f, .10f + .08f * w}; T.elbow[1] = {-.3f, .5f, -.8f}; T.handR[1] = {-.2f, -.3f, -.3f}; curlAll(T, 1, .85f); T.hand[0] = {.50f, .02f, -.16f + .06f * z}; T.elbow[0] = {-.3f, .5f, -.8f}; curlAll(T, 0, .7f); T.headR.y += .38f; T.spineR.y += .05f; T.smile = .8f; }
	// Lichtfaden mit Last: der Koerper spannt sich entlang des Fadens, dann holen die Haende abwechselnd ein; zuletzt oeffnen sie sich
	haulK = damp(haulK, in.haul >= 0 && !in.seated ? 1.f : 0.f, in.haul >= 0 ? 16.f : 9.f, dt); if (in.haul >= 0) { haulT = in.haul; haulTo = in.haulAt; }
	if (haulK > .01f && (m.mode == Move::Ground || m.mode == Move::Air || m.mode == Move::Glide)) {
		const V3 l = rot(qYaw(-m.yaw), haulTo - (m.p + V3{0, 0, 1.35f * sc})); const float D = len(l), el = std::atan2(l.z, len(flat(l))), az = clampf(std::atan2(l.y, l.x), -1.1f, 1.1f), tense = smooth(.10f, kParcelTug, haulT), near = smooth(6.5f, 2.2f, D), c = std::max(0.f, haulT - kParcelTug) * 1.55f; const bool still = m.mode == Move::Ground && sp < .6f, both = m.mode != Move::Glide; Pose Q = T; const float rise = .62f * std::sin(clampf(el, -.4f, 1.25f)), fwd = std::cos(clampf(el, -.4f, 1.25f));
		for (int i = both ? 0 : 1; i < 2; ++i) { const float u = c - std::floor(c + .5f * float(i)) + .5f * float(i), pull = smooth(0, .58f, u), back = smooth(.58f, 1, u); const V3 top{.22f + .52f * fwd, .02f, .10f + rise}, low{.12f, .20f, -.38f}, out{0, .16f * std::sin(kPi * back), .05f * std::sin(kPi * back)}; V3 h = mix(top, low, pull * (1 - back)) + out + V3{.17f, .09f, 0} * (std::sin(kPi * pull) * (1 - back)); /* im Bogen am Gesicht vorbei */ if (haulT < kParcelTug) h = i ? mix(V3{.72f, .02f, .12f + rise}, V3{.46f, .04f, .12f + .8f * rise}, tense) : mix(V3{.30f, .10f, -.10f}, V3{.30f, .00f, .02f + .5f * rise}, tense); Q.hand[i] = mix(h, V3{.50f, .10f, -.12f + .25f * rise}, near); Q.elbow[i] = {-.45f, .60f, -.75f}; Q.handR[i] = mix(V3{-.3f, 0, .3f}, V3{-.2f, 0, 1.2f}, near); curlAll(Q, i, mix(mix(.95f, .35f, back * (1 - smooth(.9f, 1, u))), .15f, near), mix(.9f, .2f, near)); }
		const float rock = std::sin(kTau * c) * (1 - near) * tense; Q.chestR.z = az * .5f + .26f * rock; Q.spineR.z = az * .25f + .10f * rock; Q.spineR.y = T.spineR.y + (.16f * tense + .05f * std::fabs(rock)) * (1 - near) - .06f * near; Q.headR.y += clampf(el, -.3f, .9f) * .55f; Q.headR.z += az * .3f - .15f * rock; Q.brow = .5f * tense * (1 - near); Q.smile = .7f * near; Q.shrug[0] = Q.shrug[1] = .03f * tense * (1 - near);
		if (still) { Q.foot[0] = {.30f, .05f, 0}; Q.foot[1] = {-.30f, .10f, 0}; Q.footY[1] = .6f; Q.hip.z = T.hip.z - mix(.13f, .05f, near) * tense; Q.hip.x = T.hip.x - .10f * tense * (1 - near); } T = mixP(T, Q, haulK);
	}
	if (in.carry > .01f && !in.seated && m.mode != Move::Glide && m.mode != Move::Climb) { Pose Q = T; for (int i = 0; i < 2; ++i) { Q.hand[i] = {.41f, .17f, -.44f}; Q.elbow[i] = {-.5f, .5f, -.8f}; Q.handR[i] = {-.2f, 0, 1.3f}; curlAll(Q, i, .3f, .3f); } Q.spineR.y = T.spineR.y + .08f; Q.headR.y = T.headR.y - .16f; Q.smile = .9f; Q.hip.z = T.hip.z - .03f; T = mixP(T, Q, in.carry); }
	if (in.weave >= 0 && !in.seated && m.mode == Move::Ground) {
		const BandTimes B = bandTimes(in.weaveScene); const float t = in.weave; const float w = smooth(0, B.grip * .8f, t) * (1 - smooth(B.end - 1.1f, B.end - .1f, t)); if (w > .001f) { Pose Q = T; const bool still = sp < .6f; const float turn = in.weaveScene ? bump(t, B.grip, .8f, B.answer) : 0.f, pull = smooth(B.answer, B.pull - .15f, t), cast = smooth(B.pull, B.cast - .03f, t), over = bump(t, B.cast - .06f, B.cast + .1f, B.cast + .5f), calm = smooth(B.cast + .4f, B.meet, t), shake = std::sin(clock * 38.f) * .006f * pull * (1 - cast);
			const V3 l0{.40f, .12f, -.20f}, r0{.35f, -.17f, -.19f}, l1{.86f, -.06f, .00f}, r1{.02f, .52f, .03f}, l2{-.22f, .34f, -.46f}, r2{.95f, .02f, .24f + .05f * over}, r3{.70f, .16f, .02f}, l3{.12f, .30f, -.72f}; Q.hand[0] = mix(mix(mix(l0, l1, pull), l2, cast), l3, calm) + V3{0, 0, shake}; Q.hand[1] = mix(mix(mix(r0, r1, pull), r2, cast), r3, calm) + V3{0, 0, -shake}; Q.elbow[0] = {-.2f, .7f, -.7f}; Q.elbow[1] = mix(V3{-.3f, .6f, -.7f}, V3{-.6f, .8f, .1f}, pull * (1 - cast)); Q.handR[0] = mix(V3{0, 0, 1.2f}, V3{-.2f, 0, -.2f}, pull); Q.handR[1] = mix(V3{0, 0, .7f}, mix(V3{0, 0, .2f}, V3{-1.1f, 0, -1.4f}, cast), pull);
			const float fist = .55f + .35f * smooth(0, B.grip, t); curlAll(Q, 1, mix(fist, .06f, cast), mix(.8f, .1f, cast)); curlAll(Q, 0, mix(.35f, mix(.85f, .2f, cast), pull)); Q.chestR.z = .30f * turn + mix(mix(0.f, .52f, pull), -.42f, cast) * (1 - .7f * calm); Q.spineR.z = .16f * turn + mix(mix(0.f, .20f, pull), -.18f, cast) * (1 - .7f * calm); Q.spineR.y = -.10f * (1 - pull) + .06f * pull * (1 - cast) - .14f * cast * (1 - calm); Q.headR.z = -Q.chestR.z * .8f - .1f * turn; Q.headR.y = -.22f * (1 - smooth(B.grip, B.answer, t)) + .10f * calm; Q.brow = mix(.1f, .55f, pull * (1 - cast)); Q.smile = .7f * calm; Q.open = 1 + .12f * calm;
			if (still) { const float s = pull * (1 - .5f * calm); Q.foot[0] = mix(T.foot[0], V3{.30f, .04f, 0}, s); Q.foot[1] = mix(T.foot[1], V3{-.34f, .10f, 0}, s); Q.footY[1] = .55f * s; Q.hip.z = T.hip.z - .11f * s; Q.hip.x = T.hip.x + mix(-.08f * pull, .10f, cast) * (1 - calm); } T = mixP(T, Q, w); } }
	// Benutzen: rechte Hand greift zum Objekt
	useK = damp(useK, in.using_ ? 1.f : 0.f, 14.f, dt); if (useK > .01f && !in.seated) { const float w = std::sin(clock * 9); T.handIk[1] = std::max(T.handIk[1], useK); T.hand[1] = mix(T.hand[1], V3{.8f, .0f, -.2f}, useK); T.hand[0] = mix(T.hand[0], V3{.62f, .02f + .05f * w, -.35f}, useK * .8f); T.spineR.y -= .10f * useK; T.headR.y -= .10f * useK; for (int k = 0; k < 5; ++k) T.curl[1][k] = mix(T.curl[1][k], .65f, useK); }
	// Reden: Haende begleiten, Blick zum Gegenueber
	talkK = damp(talkK, in.talking ? 1.f : 0.f, 6, dt); if (talkK > .01f && in.act != Act::Sleep) { const float a = std::sin(clock * 1.9f), b = std::sin(clock * 2.7f + 1); T.mouth = std::max(T.mouth, talkK * sat(.35f + .5f * std::sin(clock * 13.f) * std::sin(clock * 4.3f))); T.smile = mix(T.smile, .45f, talkK); T.headR += V3{.05f * a, .05f * b, 0} * talkK; if (!in.seated || in.act == Act::Look || in.act == Act::Sit) { T.hand[1] = mix(T.hand[1], V3{.48f + .06f * a, .12f + .06f * b, -.28f + .10f * a}, talkK * smooth(-.2f, .5f, std::sin(clock * .8f))); T.handR[1] = mix(T.handR[1], V3{-.2f, 0, -.8f}, talkK); } }
	lookK = damp(lookK, in.looking ? 1.f : 0.f, 5, dt); if (lookK > .01f) { const V3 l = rot(qYaw(-yaw), in.lookAt - (origin + V3{0, 0, 1.5f * sc})); const V3 want{0, clampf(std::atan2(l.z, len(flat(l))), -.6f, .6f), clampf(std::atan2(l.y, l.x), -1.15f, 1.15f)}; lookSm = damp(lookSm, want, 7, dt); T.headR.z = mix(T.headR.z, lookSm.z * .62f, lookK); T.neckR.z = mix(T.neckR.z, lookSm.z * .25f, lookK); T.headR.y = mix(T.headR.y, lookSm.y * .8f - (T.spineR.y + T.chestR.y + T.hipR.y + T.neckR.y) * .8f, lookK); T.gaze = {mix(T.gaze.x, clampf(want.z * .5f, -.6f, .6f), lookK), mix(T.gaze.y, want.y * .5f, lookK)}; }
	if (in.react > 0) { const float r = smooth(0, 1, in.react); T.brow = -.5f * r; T.smile = mix(T.smile, .8f, r); T.open = mix(T.open, 1.12f, r); }
	T.smile = std::max(T.smile, in.emote); if (in.listening) T.headR.x += .12f;
	armed(T, dt, in, sp);
	// Lidschlag
	blink -= dt; if (blink <= 0) { Rng r(uint32_t(clock * 1000) + look.seed); blink = r.range(1.6f, 5.2f); blinkT = 0; } blinkT += dt; if (blinkT < .2f && T.open > .3f) T.open *= 1 - bump(blinkT, 0, .07f, .19f);
}

void Figure::tick(float dt, const FigureInput& in) {
	const Mover& m = *in.m; steps.clear(); sturdy = in.sturdy; dt = std::min(dt, .1f); if (dt <= 0) return; clock += dt; if (!started) { clock = float(look.seed) * 1.7f; vSm = m.v; vPrev = m.v; yawPrev = yaw = m.yaw; origin = m.p; for (FootLock& f : fix) f = {}; for (Hold& h : hold) h.init = false; pelvisDrop = 0; }
	{ // Mitfahrt in Gondel oder Schlitten: Standfuesse und Griffe fahren mit
		const V3 by = m.rideP - rideWas; const float ty = wrapPi(m.rideYaw - rideYawWas); rideWas = m.rideP; rideYawWas = m.rideYaw;
		if (started && (len2(by) > 0 || ty != 0) && len(by) < 1.5f) { const Quat q = qYaw(ty); auto go = [&](V3& p) { p = origin + by + rot(q, p - origin); }; for (FootLock& f : fix) go(f.at); for (Hold& h : hold) { go(h.at); go(h.from); go(h.to); } yawPrev = wrapPi(yawPrev + ty); } }
	if (dist(origin, m.p) > 3.f) started = false; origin = m.p; const float dy = wrapPi(m.yaw - yawPrev); yawPrev = m.yaw; yaw = m.yaw; yawRate = damp(yawRate, dy / dt, 9, dt);
	const V3 a = (m.v - vPrev) * (1.f / dt); vPrev = m.v; const V3 al = rot(qYaw(-yaw), clampLen(a, 40)); vSm = damp(vSm, m.v, 22, dt); lean.step(clampf(al.x / 24.f, -1, 1), 2.6f, .75f, dt); bankS.step(clampf(yawRate * len(flat(vSm)) * .016f, -.4f, .4f), 2.2f, .8f, dt);
	for (const MoveEvent& e : m.events) { if (e.e == Ev::Land || e.e == Ev::HardLand) { landV += 2.2f + 7.5f * e.k; if (e.e == Ev::HardLand && len(flat(m.v)) > 2.5f) rollT = 0; } if (e.e == Ev::Jump) { landV = 0; landC = 0; kickSide = fr(phase + .2f) < .5f ? 1.f : -1.f; } if (e.e == Ev::Grab) for (Hold& h : hold) h.init = false; }
	{ const float w = 13.f; landV += (-landC * w * w - landV * 2 * .82f * w) * dt; landC = clampf(landC + landV * dt, -.1f, 1.f); } rollT += dt; prevMode = m.mode;
	const uint32_t k = stateKey(in); Pose T; target(T, dt, in);
	if (!started) { delta = fromF(PF{}); offT = 1; } else if (k != key) { const PF x = toF(last), y = toF(T); PF o; for (size_t i = 0; i < kPoseN; ++i) o.f[i] = x.f[i] - y.f[i]; delta = fromF(o); delta.bodyR = {wrapPi(delta.bodyR.x), wrapPi(delta.bodyR.y), wrapPi(delta.bodyR.z)}; offT = 0; const bool quick = m.kickT < .05f && m.mode == Move::Air; offD = quick ? .05f : m.mode == Move::Air ? .16f : m.mode == Move::Glide ? .22f : in.seated ? .5f : (k >> 20 & 7) ? .06f : (k >> 8 & 15) ? .14f : .24f; if (quick || (k >> 20 & 7)) offD = std::min(offD, .06f); }
	key = k; offT += dt; const float w = 1 - smooth(0, offD, offT); PF p = toF(T); if (w > 0) { const PF o = toF(delta); for (size_t i = 0; i < kPoseN; ++i) p.f[i] += o.f[i] * w; } pose = last = fromF(p);
	{ const float want = m.mode == Move::Glide ? 1.f : 0.f; gliderOpen = clampf(gliderOpen + (want > gliderOpen ? dt / .32f : -dt / .22f), 0, 1); const Quat q = qYaw(yaw) * qPitch(-.10f * m.pitch + .06f) * qRoll(m.bank * .62f); gliderX = {origin + rot(qYaw(yaw), V3{.34f, 0, 0}) * look.h + V3{0, 0, 1.62f * look.h}, q}; }
	solve(in, dt); if (!started) initCloth(); simulate(dt, in); started = true; groundedNow = m.grounded();
}

} // namespace aether
