// Laufzyklus: Schluesselhaltungen fuer Gehen, Laufen und Sprint, dazwischen gemischt. Bodenphase genau im Tempo des Koerpers, Schwungphase als Kurve ohne Knick.
#include "Gait.h"

namespace aether {
namespace {
struct Key { float u, x, z, p; };                  // Zeit in der Schwungphase, Aufsatzpunkt vor dem Becken, Luft unter der Sohle, Neigung des Fusses (Spitze hoch > 0)
struct Gait { float x0 /* setzt so weit vorn auf */, on /* Neigung beim Aufsetzen */, off /* beim Abdruck */, flat /* bis dahin liegt die Sohle */, heel /* ab dann hebt die Ferse */, pow; Key k[4];
	float armBack, armFore, elbBack, elbFore, elbMid /* Ellbogen oeffnet im Durchschwung */, outBack, outFore, curl; };
constexpr Gait kWalk{.36f, .34f, -1.02f, .16f, .46f, 2.0f, {{.25f, -.49f, .035f, -1.02f}, {.52f, -.08f, .050f, -.42f}, {.78f, .27f, .050f, .10f}, {.93f, .385f, .028f, .31f}}, -.42f, .38f, .18f, .50f, .00f, .10f, .00f, .34f};
constexpr Gait kRun{.35f, .10f, -1.05f, .12f, .44f, 2.4f, {{.25f, -.70f, .19f, -1.45f}, {.52f, -.24f, .26f, -1.05f}, {.78f, .32f, .19f, -.18f}, {.93f, .415f, .060f, .10f}}, -.92f, .34f, 1.50f, 1.72f, -.22f, .17f, -.08f, .74f};
constexpr Gait kDash{.31f, -.04f, -1.15f, .10f, .36f, 2.2f, {{.23f, -.76f, .22f, -1.65f}, {.50f, -.28f, .37f, -1.35f}, {.76f, .31f, .23f, -.38f}, {.93f, .395f, .045f, -.04f}}, -1.12f, .62f, 1.38f, 1.80f, -.30f, .16f, -.12f, .62f};
Gait blend(const Gait& a, const Gait& b, float t) { Gait r = a; const float *x = &a.x0, *y = &b.x0; float* z = &r.x0; for (size_t i = 0; i < sizeof(Gait) / sizeof(float); ++i) z[i] = mix(x[i], y[i], t); return r; }
struct Sole { float x, z, p; };
Sole stance(const Gait& g, float S, float s) { const float l = std::pow(sat((s - g.heel) / (1 - g.heel)), g.pow); return {g.x0 - S * s, 0, g.on * (1 - smooth(0, g.flat, s)) + g.off * l}; }
Sole swing(const Gait& g, float S, float duty, float u, float lift) { // Kurve durch die Schluessel; Anfang und Ende gehen im Tempo der Bodenphase weiter
	const float q = S / (kWalk.x0 + .63f), t = (1 - duty) / duty; const Sole a = stance(g, S, 1), a1 = stance(g, S, .98f), e = stance(g, S, 0), e1 = stance(g, S, .02f); float U[6] = {0}, Y[6][3], M[6][3];
	Y[0][0] = a.x; Y[0][1] = 0; Y[0][2] = a.p; for (int i = 0; i < 4; ++i) { U[i + 1] = g.k[i].u; Y[i + 1][0] = g.k[i].x * q; Y[i + 1][1] = g.k[i].z * lift; Y[i + 1][2] = g.k[i].p; } U[5] = 1; Y[5][0] = e.x; Y[5][1] = 0; Y[5][2] = e.p;
	for (int c = 0; c < 3; ++c) { for (int i = 1; i < 5; ++i) M[i][c] = (Y[i + 1][c] - Y[i - 1][c]) / (U[i + 1] - U[i - 1]); } M[0][0] = -S * t; M[5][0] = -S * t; M[0][1] = .45f * Y[1][1] / U[1]; M[5][1] = -.45f * Y[4][1] / (1 - U[4]); /* der Fuss kommt von oben auf und loest sich nach oben, statt ueber den Boden zu schleifen */ M[0][2] = (a.p - a1.p) / .02f * t * .5f; M[5][2] = (e1.p - e.p) / .02f * t; M[5][2] = std::max(M[5][2], -1.5f);
	int i = 0; while (i < 4 && u > U[i + 1]) ++i; const float h = U[i + 1] - U[i], w = (u - U[i]) / h, w2 = w * w, w3 = w2 * w; float r[3]; for (int c = 0; c < 3; ++c) r[c] = Y[i][c] * (2 * w3 - 3 * w2 + 1) + M[i][c] * h * (w3 - 2 * w2 + w) + Y[i + 1][c] * (3 * w2 - 2 * w3) + M[i + 1][c] * h * (w3 - w2);
	return {r[0], std::max(0.f, r[1]), r[2]};
}
} // namespace

float gaitDuty(float v) { return v < 3.6f ? mix(.62f, .335f, smooth(1.6f, 3.6f, v)) : mix(.335f, .205f, smooth(3.8f, 7.4f, v)); }
float gaitCycle(float v) { return v < 1.7f ? mix(.55f, 1.54f, std::pow(sat(v / 1.7f), .75f)) : v < 4.3f ? mix(1.54f, 2.62f, (v - 1.7f) / 2.6f) : mix(2.62f, 3.90f, sat((v - 4.3f) / 3.6f)); }

void gaitPose(Pose& P, float ph, float v, V2 dir, float leg) {
	const float run = smooth(1.9f, 3.6f, v), spr = smooth(4.2f, 6.1f, v), duty = gaitDuty(v), S = duty * gaitCycle(v), slow = sat(v / 1.4f); Gait g = blend(blend(kWalk, kRun, run), kDash, spr); { const float q = S / (kWalk.x0 + .63f); g.x0 *= q; g.on *= mix(.4f, 1.f, slow); g.off *= mix(.55f, 1.f, sat(q)); for (Key& k : g.k) if (q < 1) k.p *= mix(.55f, 1.f, sat(q)); }
	const float tip = dir.x >= 0 ? mix(.45f, 1.f, dir.x) : mix(.45f, -.45f, -dir.x), side = 1 - std::fabs(dir.x); auto fract = [](float x) { return x - std::floor(x); };
	for (int i = 0; i < 2; ++i) {
		const float s = i ? 1.f : -1.f, p = fract(ph + .5f * float(i)); const bool down = p < duty; const Sole f = down ? stance(g, S, p / duty) : swing(g, S, duty, (p - duty) / (1 - duty), mix(.7f, 1.f, slow)); const float pitch = f.p * tip; const V2 roll = footRoll(pitch);
		const float narrow = mix(mix(-.030f, -.052f, run), .02f, side); // die Fuesse setzen fast auf einer Linie auf, seitwaerts bleiben sie auseinander
		P.foot[i] = {dir.x * f.x * leg + roll.x, narrow + dir.y * f.x * leg * s, f.z * leg + roll.y}; P.footP[i] = pitch; P.footY[i] = mix(.12f, .05f, run); P.knee[i] = {1, mix(.07f, .05f, run), 0};
		P.toe[i] = down ? std::max(0.f, -pitch) + .12f * std::max(0.f, pitch) : mix(std::max(0.f, -g.off * tip), .10f, smooth(0, .34f, (p - duty) / (1 - duty))); P.footIk[i] = 1;
		// Arm: aus Schulter und Ellbogen gerechnet, gegengleich zum Bein. w 0 hinten, 1 vorn
		const float w = .5f - .5f * std::cos(kTau * (p + .03f)), a = mix(g.armBack, g.armFore, w), e = mix(g.elbBack, g.elbFore, w) + g.elbMid * std::sin(kPi * w), A = .53f, B = .47f; const V3 up{std::sin(a) * A, 0, -std::cos(a) * A}, fo{std::sin(a + e) * B, 0, -std::cos(a + e) * B};
		V3 h = up + fo; h.y = mix(g.outBack, g.outFore, w); h = h * (.985f / std::max(.985f, len(h))); P.hand[i] = h; P.elbow[i] = {std::sin(a) - .25f, mix(.12f, .22f, run), -std::cos(a) * run - .15f}; P.handR[i] = {-.05f, 0, mix(.15f, .05f, run)}; for (int k = 0; k < 5; ++k) P.curl[i][k] = g.curl + .04f * float(k) * (1 - run); P.curl[i][4] = g.curl * .7f; P.shrug[i] = 0;
	}
	// Rumpf: tief im Aufsetzen, hoch im Durchgang (Gehen) oder im Flug (Laufen). Becken und Brust drehen gegeneinander, die Last wandert ueber den stehenden Fuss
	const float mid = kTau * (ph - duty * .5f), two = 2 * mid, c1 = std::cos(kTau * ph), over = std::cos(mid); const float k = slow;
	P.hip = {mix(.0f, .02f, run), -over * mix(.024f, .012f, run) * k, mix(-.030f + .016f * std::cos(two), mix(-.052f, -.060f, spr) - mix(.034f, .030f, spr) * std::cos(two - .25f), run) * mix(.5f, 1.f, k) * leg};
	P.hipR = {over * mix(.055f, .045f, run) * k, mix(-.015f, mix(-.085f, -.15f, spr), run), mix(.12f, mix(.17f, .22f, spr), run) * c1 * k}; P.spineR = {-over * mix(.045f, .035f, run) * k, mix(-.02f, mix(-.055f, -.085f, spr), run), -.11f * c1 * k};
	P.chestR = {-over * .015f * k, mix(-.01f, mix(-.03f, -.05f, spr), run) - .02f * run * std::cos(two), -mix(.12f, mix(.22f, .28f, spr), run) * c1 * k}; P.neckR = {0, mix(.02f, mix(.07f, .13f, spr), run), .05f * c1 * k}; P.headR = {over * .010f * k, mix(.01f, mix(.07f, .12f, spr), run) + .02f * run * std::cos(two), mix(.06f, .11f, run) * c1 * k};
}
} // namespace aether
