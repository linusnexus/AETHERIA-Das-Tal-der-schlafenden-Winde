// Stoffe und Kehlen der Hueter. Jeder Stoff kann vier Gesten: Stoss, Spannung, Schwung, Zerfall.
#include "VoiceParts.h"

namespace aether::syn {
namespace {
inline float rise(float x) { return std::pow(x, 1.6f) * smooth(1.f, .985f, x); }
inline float hold(float x) { return smooth(0, .3f, x) * (.35f + .65f * x) * smooth(1.f, .97f, x); }
inline float die(float x) { return fall(x, .05f, 1.6f); }
}

void knock(Bench& b, const VoiceKit& k, float t, float a, float big) {
	const float f = deep(k), S = k.size; auto near = [&](float hz) { return hz * f * b.r.range(.9f, 1.12f); }; const float V = std::sqrt(f);
	if (k.stone > 0) { const float q = a * k.stone; b.stone(t, near(238), q, .05f + .045f * S, .8f); b.stone(t + .017f, near(161), q * .6f, .07f * S, .6f); b.debris(t + .012f, .16f + .75f * big, int(3 + 26 * big), q * .42f, .7f + .42f * S); }
	if (k.wood > 0) { const float q = a * k.wood; b.timber(t, near(172), q, .06f + .045f * S, .7f); b.timber(t + .021f, near(113), q * .6f, .09f * S, .5f); if (big > .15f) b.splinters(t + .01f, .12f + .5f * big, int(2 + 15 * big), q * .5f, 430 * f); }
	if (k.metal > 0) { const float q = a * k.metal; b.clank(t, near(345), q * .8f, (.10f + .15f * S) * (.45f + big), .85f); b.clank(t + .013f, near(221), q * .5f, (.08f + .14f * S) * (.5f + big), .7f); if (big > .4f) b.links(t + .05f, .35f, 5, q * .3f, 1900 * V, 1.6f); }
	if (k.wet > 0) { const float q = a * k.wet; b.hiss(t, .14f + .42f * big, q * .9f, 2600 * f + 500, 420 * f + 120, .6f, .04f, 1.8f); b.bubble(t + .015f, near(122), q * .8f, .04f * S, .15f); b.drips(t + .07f, .22f + .9f * big, int(4 + 20 * big), q * .34f, 380, 2300); }
	if (k.glass > 0) { const float q = a * k.glass; b.glassy(t, near(1480) + 300, q * .55f, .10f + .12f * big, 1); b.shatter(t + .003f, .12f + .6f * big, int(3 + 42 * big), q * .75f, 1500 * f + 700, 7600, .042f); }
	if (k.fire > 0) { const float q = a * k.fire; b.hiss(t, .26f + .4f * big, q * .85f, 760, 150, .5f, .05f, 1.6f); b.blaze(t + .01f, .35f + .8f * big, q * .7f, [](float x) { return fall(x, .06f, 1.5f); }, 1.5f, 150 * V); }
	if (k.ice > 0) { const float q = a * k.ice; b.crack(t, .05f + .05f * big, int(3 + 6 * big), q * .32f); b.strike(t, kShellM, near(610), q * .55f, .04f + .02f * S, .9f, .05f); b.shatter(t + .008f, .12f + .45f * big, int(3 + 22 * big), q * .42f, 900 * f + 300, 4600, .026f); if (big > .3f) for (int i = 0; i < 2; ++i) b.pew(t + b.r.range(.02f, .22f), near(420), q * .4f, .06f * S); }
	if (k.sand > 0) { const float q = a * k.sand; b.hiss(t, .18f + .55f * big, q * .75f, 4200, 1700, .5f, .05f, 1.7f); b.rustle(t + .03f, .3f + .6f * big, q * .42f, die, 5600, .7f, 40); }
	if (k.leaf > 0) { const float q = a * k.leaf; b.rustle(t, .18f + .4f * big, q * .75f, die, 3900, .8f, 26); b.splinters(t, .10f + .2f * big, int(2 + 5 * big), q * .35f, 820); }
	if (k.cloth > 0) { const float q = a * k.cloth; b.hiss(t, .10f + .1f * big, q * .6f, 1100, 380, .7f, .12f, 1.8f); b.crinkle(t, .16f + .3f * big, q * .4f, die, 2100, 70); }
	if (k.gear > 0) { const float q = a * k.gear; for (int i = 0; i < int(2 + 6 * big); ++i) { const float s = t + .028f * float(i) * (1 + .12f * float(i)); b.strike(s, kBarM, (i & 1 ? 1430.f : 1720.f) * V, q * .4f * std::pow(.86f, float(i)), .018f, .9f, .01f); b.tick(s, 5200, q * .28f, .003f); } }
	if (k.spark > 0) { const float q = a * k.spark; b.crack(t, .03f, 5, q * .32f); b.zap(t, .10f + .4f * big, q * .85f, [](float x) { return fall(x, .02f, 1.7f); }, 130, 3000); }
	if (k.bone > 0) { const float q = a * k.bone; b.strike(t, kShellM, near(520), q * .75f, .018f + .012f * S, .9f, .03f); b.strike(t + .03f, kShellM, near(690), q * .4f, .016f * S, .9f, .03f); b.tick(t, 2900, q * .4f, .006f); }
	if (k.wind > 0) b.hiss(t, .20f + .5f * big, a * k.wind * .6f, 900 * V, 240 * V, .9f, .08f, 1.7f);
}

void strain(Bench& b, const VoiceKit& k, float t, float L, float a) {
	const float f = deep(k), S = k.size, V = std::sqrt(f);
	if (k.stone > 0) b.grind(t, L, 122 * f, a * k.stone * 1.1f, rise, .6f, 1.6f / S);
	if (k.wood > 0) { b.creak(t, L, kWoodM, 248 * f, a * k.wood * .9f, 9, 44, hold, .018f * S, .4f); b.creak(t + .1f * L, L * .9f, kWoodM, 149 * f, a * k.wood * .6f, 6, 23, rise, .028f * S, .5f); }
	if (k.metal > 0) { b.air(t, L, a * k.metal * .42f, 15, rise, [=](float x) { return (820 + 260 * x) * V; }); b.air(t, L, a * k.metal * .30f, 19, rise, [=](float x) { return (1910 + 700 * x) * V; }); b.grind(t, L, 760 * f, a * k.metal * .28f, rise, .3f); }
	if (k.wet > 0) { b.air(t, L, a * k.wet * .5f, 1.1f, rise, [=](float x) { return (250 + 620 * x * x) * f; }); b.scatter(t, L * .97f, int(8 + 9 * L), .62f, [&](float q, float x, float u) { b.bubble(q, (150 + 420 * x) * f * (.7f + .6f * u), a * k.wet * .55f * (.3f + .7f * x), .017f * S, .15f); }); }
	if (k.glass > 0) { static constexpr float h[3] = {1174.7f, 1760, 2637}; for (int i = 0; i < 3; ++i) { const float F = h[i] * V; b.series(t, L, a * k.glass * .16f, [=](float x) { return F * (1 + .006f * std::sin(x * L * 34) * x); }, rise, {1, 0, .12f}); } b.scatter(t + .25f * L, L * .72f, int(6 + 8 * L), .6f, [&](float q, float x, float u) { b.glassy(q, (1800 + 2800 * u) * V, a * k.glass * .2f * (.3f + x), .05f); }); }
	if (k.fire > 0) { b.blaze(t, L, a * k.fire * 1.1f, rise, 1.2f, 150 * V); b.suck(t, L, a * k.fire * .4f, 240 * V, 1300 * V, .8f, 1.8f); }
	if (k.ice > 0) { b.creak(t, L, kShellM, 560 * f, a * k.ice * .6f, 10, 74, hold, .010f * S, .5f); b.scatter(t, L * .95f, 2 + int(3 * L), .6f, [&](float q, float x, float) { b.pew(q, b.r.range(320, 900) * f, a * k.ice * .34f * (.3f + x), .045f * S); }); }
	if (k.sand > 0) b.rustle(t, L, a * k.sand * .65f, rise, 5200, .6f, 30);
	if (k.leaf > 0) { b.rustle(t, L, a * k.leaf * .6f, rise, 3700, .8f, 22); b.creak(t, L, kWoodM, 520 * V, a * k.leaf * .3f, 12, 34, hold, .010f, .6f); }
	if (k.cloth > 0) { b.crinkle(t, L, a * k.cloth * .6f, rise, 2200, 60); b.rustle(t, L, a * k.cloth * .35f, hold, 1500, .7f, 34); }
	if (k.gear > 0) { float x = .02f; while (x < .99f) { const float e = .35f + .65f * x; b.strike(t + x * L, kBarM, (1540 + 260 * x) * V, a * k.gear * .4f * e, .012f, .9f, .015f); b.tick(t + x * L, 4800, a * k.gear * .25f * e, .003f); x += 1 / (L * mix(7, 34, x * x)); } }
	if (k.spark > 0) b.zap(t, L, a * k.spark * .8f, rise, 90, 3300);
	if (k.bone > 0) b.scatter(t, L, int(4 + 11 * L), .6f, [&](float q, float x, float u) { b.strike(q, kShellM, 640 * f * (.8f + .5f * u), a * k.bone * .4f * (.3f + .7f * x), .014f * S, .9f, .03f); });
	if (k.wind > 0) { b.suck(t, L, a * k.wind * .75f, 260 * V, 1500 * V, 3.2f, 1.5f); b.suck(t, L, a * k.wind * .45f, 500 * V, 3400 * V, 1.2f, 2); }
}

void swish(Bench& b, const VoiceKit& k, float t, float L, float a, float peak) {
	const float f = deep(k), V = std::sqrt(f), q = t + L * peak; auto arc = [=](float x) { return hump(x, peak, 1.8f); };
	b.whoosh(t, L, a, 260 * f, 2100 * f + 300, peak, 1.2f, 2.f); if (k.size > 1.5f) b.whoosh(t, L * 1.15f, a * .8f, 60 * V, 420 * V, peak, .9f, 1.5f); // das Gewicht hinter dem Schlag
	if (k.stone > 0) b.grind(t, L, 170 * f, a * k.stone * .55f, arc, .5f);
	if (k.wood > 0) { b.creak(t, L * .8f, kWoodM, 260 * f, a * k.wood * .45f, 24, 60, arc, .014f, .4f); b.whoosh(t, L, a * k.wood * .3f, 180 * f, 900 * f, peak, 2.2f, 2); }
	if (k.metal > 0) { b.blade(q - .03f, 1240 * V, a * k.metal * .20f, .14f + .1f * k.size, 1); b.whoosh(t, L, a * k.metal * .4f, 1400 * V, 7200 * V, peak, 2.4f, 2.8f); }
	if (k.wet > 0) { b.whoosh(t, L * 1.2f, a * k.wet * .6f, 120 * V, 900 * V, peak, .8f, 1.4f); b.drips(q, L * 1.2f, 9, a * k.wet * .28f, 500, 2400); }
	if (k.glass > 0) { b.scatter(t + L * .2f, L * .9f, 12, 1, [&](float s, float x, float u) { b.glassy(s, (1900 + 3400 * u) * V, a * k.glass * .24f * (1 - .5f * x), .06f); }); b.whoosh(t, L, a * k.glass * .4f, 2400, 8200, peak, 3.f, 2.6f); }
	if (k.fire > 0) { b.blaze(t, L * 1.5f, a * k.fire * 1.0f, [=](float x) { return hump(x, peak * .7f, 1.4f); }, 1.2f, 190 * V); b.whoosh(t, L * 1.2f, a * k.fire * .6f, 220 * V, 1100 * V, peak, .7f, 1.5f); }
	if (k.ice > 0) { b.whoosh(t, L, a * k.ice * .45f, 1700, 6400, peak, 3.4f, 2.4f); for (int i = 0; i < 4; ++i) b.glassy(q + .03f * float(i), (1568 + 392 * float(i)) * V, a * k.ice * .13f, .07f); }
	if (k.sand > 0) b.rustle(t, L * 1.3f, a * k.sand * .7f, [=](float x) { return hump(x, peak * .8f, 1.5f); }, 5000, .6f, 40);
	if (k.leaf > 0) b.rustle(t, L * 1.3f, a * k.leaf * .7f, [=](float x) { return hump(x, peak * .8f, 1.5f); }, 3400, .8f, 30);
	if (k.cloth > 0) { b.air(t, L * 1.2f, a * k.cloth * .6f, .8f, [=](float x) { return hump(x, peak, 1.6f) * (.55f + .45f * std::sin(x * L * 150)); }, [=](float x) { return (500 + 900 * hump(x, peak)) * V; }); b.crinkle(t, L, a * k.cloth * .35f, arc, 2300, 70); }
	if (k.gear > 0) for (int i = 0; i < 6; ++i) { const float s = t + L * (.15f + .14f * float(i)); b.strike(s, kBarM, (1500 + 90 * float(i)) * V, a * k.gear * .22f, .012f, .9f, .01f); b.tick(s, 5400, a * k.gear * .2f, .003f); }
	if (k.spark > 0) b.zap(t, L * 1.2f, a * k.spark * .8f, [=](float x) { return hump(x, peak * .9f, 1.6f); }, 150, 3600);
	if (k.bone > 0) b.whoosh(t, L, a * k.bone * .35f, 420 * V, 2600 * V, peak, 4.5f, 2.2f);
	if (k.wind > 0) { b.whoosh(t, L * 1.25f, a * k.wind * .7f, 300 * V, 1700 * V, peak, 6.f, 1.7f); b.whoosh(t, L * 1.25f, a * k.wind * .6f, 160 * V, 1200 * V, peak, .8f, 1.4f); }
}

void ruin(Bench& b, const VoiceKit& k, float t, float L, float a) {
	const float f = deep(k), S = k.size, V = std::sqrt(f); auto once = [&](int cnt, float bend, auto&& g) { b.scatter(t, L * .8f, cnt, bend, g); };
	if (k.stone > 0) { b.debris(t, L, int(18 + 22 * L), a * k.stone * .75f, .8f + .5f * S, 1.6f); once(4, 1, [&](float q, float x, float u) { b.stone(q, 190 * f * (.7f + .7f * u), a * k.stone * (1 - .5f * x), .07f * S, .7f); }); }
	if (k.wood > 0) { b.creak(t, L * .7f, kWoodM, 215 * f, a * k.wood * .75f, 38, 11, die, .024f * S, .5f); b.splinters(t, L * .8f, int(8 + 12 * L), a * k.wood * .55f, 460 * f); once(4, 1.2f, [&](float q, float x, float u) { b.timber(q, 132 * f * (.8f + .7f * u), a * k.wood * (1 - .5f * x), .07f * S, .7f); }); }
	if (k.metal > 0) { once(5, 1.2f, [&](float q, float x, float u) { b.clank(q, 260 * f * (.8f + 1.1f * u), a * k.metal * .7f * (1 - .5f * x), .10f + .07f * S, .85f); }); b.links(t, L * .8f, int(6 + 6 * L), a * k.metal * .3f, 1700 * V, 1.5f); }
	if (k.wet > 0) { b.hiss(t, L * .8f, a * k.wet * .8f, 2300 * f + 400, 260, .55f, .05f, 1.4f); b.drips(t + .1f, L, int(16 + 18 * L), a * k.wet * .34f, 340, 2400); once(6, 1, [&](float q, float x, float u) { b.bubble(q, 110 * f * (.8f + u), a * k.wet * .6f * (1 - .4f * x), .03f * S, .2f); }); }
	if (k.glass > 0) { b.shatter(t, L * .8f, int(34 + 34 * L), a * k.glass * .85f, 1300 * f + 600, 7600, .05f); b.shatter(t + L * .35f, L * .5f, 22, a * k.glass * .5f, 1900, 8200, .04f); }
	if (k.fire > 0) { b.blaze(t, L, a * k.fire * .9f, die, 1.6f, 150 * V); b.hiss(t + L * .15f, L * .8f, a * k.fire * .35f, 4600, 1900, .5f, .3f, 1.5f); }
	if (k.ice > 0) { b.shatter(t, L * .7f, int(18 + 22 * L), a * k.ice * .55f, 700 * f + 300, 4400, .03f); once(6, 1, [&](float q, float x, float u) { b.pew(q, 300 * f * (.8f + 1.8f * u), a * k.ice * .6f * (1 - .4f * x), .05f * S); }); b.crack(t, L * .3f, 9, a * k.ice * .3f); }
	if (k.sand > 0) { b.rustle(t, L, a * k.sand * .8f, die, 4600, .5f, 40); b.hiss(t, L, a * k.sand * .4f, 2600, 1300, .5f, .1f, 1.2f); }
	if (k.leaf > 0) { b.rustle(t, L, a * k.leaf * .8f, die, 3500, .8f, 18); b.splinters(t, L * .5f, 8, a * k.leaf * .35f, 760); }
	if (k.cloth > 0) { b.tear(t, L * .4f, a * k.cloth * .55f, 160, 420, 1300, 2600); b.crinkle(t + L * .2f, L * .7f, a * k.cloth * .5f, die, 2000, 60); }
	if (k.gear > 0) once(int(10 + 9 * L), 1.4f, [&](float q, float x, float u) { b.strike(q, kBarM, 1100 * V * (.7f + 1.5f * u), a * k.gear * .4f * (1 - .6f * x), .03f + .05f * u, .9f, .02f); b.tick(q, 5200, a * k.gear * .2f, .003f); });
	if (k.spark > 0) { b.zap(t, L, a * k.spark * .8f, [](float x) { return fall(x, .02f, 1.4f) * (std::sin(x * 47) > .1f ? 1.f : .15f); }, 120, 2900); b.crack(t, L * .5f, 8, a * k.spark * .25f); }
	if (k.bone > 0) once(int(7 + 7 * L), 1.3f, [&](float q, float x, float u) { b.strike(q, kShellM, 470 * f * (.8f + .9f * u), a * k.bone * .65f * (1 - .6f * x), .016f * S, .9f, .03f); });
	if (k.wind > 0) b.air(t, L, a * k.wind * .6f, 1.8f, die, [=](float x) { return (900 - 640 * x) * V; });
}

// ------------------------------------------------------------------ Kehlen
namespace {
const Vow kPKurz[] = {kOe, kA, kO}, kPWeh[] = {kE, kA, kOe}, kPLaut[] = {kM, kO, kA, kA, kO, kU}, kPAus[] = {kA, kO, kU, kM}, kPAuf[] = {kM, kU, kO, kA, kO}, kPLuft[] = {kU, kOe, kA}; const Vow* const kPath[6] = {kPKurz, kPWeh, kPLaut, kPAus, kPAuf, kPLuft}; const int kPathN[6] = {3, 3, 6, 4, 5, 3};
float tune(Cry c, float x) { // Melodie des Lauts, 1 = Grundton
	switch (c) { case Kurz: return .92f + .42f * hump(x, .22f, 1) - .22f * x; case Weh: return 1.55f - .75f * x + .12f * hump(x, .12f, 1); case Laut: return .74f + .44f * smooth(0, .28f, x) - .36f * smooth(.62f, 1, x); case Aus: return 1.16f - .66f * std::pow(x, .8f); case Auf: return .56f + .5f * smooth(0, .75f, x) - .1f * smooth(.85f, 1, x); default: return .8f + .3f * x; } }
float loud(Cry c, float x) {
	switch (c) { case Kurz: return std::min(1.f, x / .07f) * std::pow(1 - x, 1.2f); case Weh: return std::min(1.f, x / .035f) * std::pow(1 - x, 1.1f); case Laut: return smooth(0, .09f, x) * (1 - smooth(.66f, 1, x)); case Aus: return smooth(0, .06f, x) * std::pow(1 - x, 1.25f); case Auf: return smooth(0, .75f, x) * (1 - smooth(.86f, 1, x)); default: return std::pow(x, 1.3f) * smooth(1.f, .9f, x); } }
void shape(Bench& u, Cry c) { const size_t n = u.s.size(); float e = 0; for (size_t i = 0; i < n; ++i) { if ((i & 31) == 0) e = loud(c, float(i) / float(n)); u.s[i] *= e; } }
void crow(Bench& b, float t, float a, float p, float L) { Say q; q.size = .60f; q.rough = 1; q.breath = .4f; q.growl = .5f; q.growlHz = 78; q.bright = .9f; q.a = a; b.say(t, L, q, [=](float x) { return p * (1.06f - .22f * x + .1f * hump(x, .2f, 1)); }, [](float x) { return std::min(1.f, x / .10f) * std::pow(1 - x, .8f); }, {kE, kA, kA, kOe}); }
}

void cry(Bench& b, const VoiceKit& k, Cry c, float t, float L, float a, int v) {
	const float S = k.size, p = k.pitch * (1 + .055f * float(v - 1) + .012f * b.n()); const Vow* P = kPath[c]; const int N = kPathN[c]; auto hz = [=](float x) { return p * tune(c, x); }; auto am = [=](float x) { return loud(c, x); }; const bool big = c == Laut || c == Aus || c == Auf;
	Say q; q.rough = k.rough; q.breath = k.breath; q.a = a;
	if (c == Luft) { // Einatmen: Luft durch denselben Rachen
		if (k.throat == Throat::Pipes) { b.air(t, L, a * .6f, .8f, am, [](float x) { return 900 + 500 * x; }); return; } if (k.throat == Throat::Bell) return;
		q.whisper = 1; q.size = k.throat == Throat::Squeak ? .5f : k.throat == Throat::Woman || k.throat == Throat::Moth ? .85f : .8f + .4f * S; q.a = a * 1.6f; b.say(t, L, q, [=](float) { return 90.f; }, am, P, N); return; }
	switch (k.throat) {
	case Throat::Giant: q.size = 1.1f + .40f * S; q.half = .5f; q.growl = .32f * k.rough; q.growlHz = b.r.range(18, 23); q.bright = .5f; b.say(t, L, q, hz, am, P, N); q.a = a * .55f; q.growl = .5f; b.say(t + .012f, L, q, [=](float x) { return .5f * hz(x); }, am, P, N); b.sub(t, p * .95f, p * .5f, L * .8f, a * .3f, .05f, 1.4f); break;
	case Throat::Beast: q.size = .9f + .36f * S; q.half = .6f; q.growl = c == Weh ? .25f : .75f; q.growlHz = b.r.range(24, 31); q.bright = .65f; b.say(t, L, q, hz, am, P, N); q.a = a * .5f; q.growlHz *= .73f; b.say(t + .02f, L, q, [=](float x) { return 1.49f * hz(x); }, am, P, N); b.air(t, L, a * .30f, 1.1f, am, [=](float x) { return (900 + 700 * hump(x, .35f)) / q.size; }); break;
	case Throat::Man: q.size = 1.05f; q.vib = .010f; q.bright = c == Laut ? .8f : .5f; b.say(t, L, q, hz, am, P, N); break;
	case Throat::Woman: q.size = .80f + .05f * S; q.vib = big ? .022f : .008f; q.bright = .62f; b.say(t, L, q, [=](float x) { return c == Aus ? p * (1.26f - .5f * x) : c == Laut ? p * (.9f + .6f * smooth(.05f, .4f, x) - .18f * smooth(.7f, 1, x)) : hz(x); }, am, P, N);
		if (S > 1.5f && big) { q.a = a * .45f; q.size *= .96f; q.vibHz = 4.6f; b.say(t + .04f, L, q, [=](float x) { return 1.4983f * p * (.9f + .6f * smooth(.05f, .4f, x) - .18f * smooth(.7f, 1, x)) * (c == Aus ? 1 - .3f * x : 1.f); }, am, {kU, kO, kA, kO}); q.a = a * .4f; q.size = 1.5f; q.rough = .5f; b.say(t, L, q, [=](float x) { return .5f * hz(x); }, am, {kM, kO, kO}); } break;
	case Throat::Choir: { static constexpr float h[3] = {1, 1.4983f, 2.3784f}; q.n = 5; q.spread = .010f; q.size = 1.05f; q.vib = .010f; q.bright = .5f; for (int i = 0; i < (big ? 3 : 2); ++i) { q.a = a * (i == 0 ? .8f : .5f); const float m = h[i] * (i == 2 && c == Aus ? .944f : 1.f); b.say(t + .03f * float(i), L, q, [=](float x) { return m * p * (.94f + .06f * tune(c, x)); }, am, P, N); } q.n = 1; q.a = a * .5f; q.size = 1.3f + .3f * S; q.half = .5f; b.say(t, L, q, hz, am, P, N); break; }
	case Throat::Squeak: { const int m = c == Kurz ? 2 : c == Weh ? 1 : c == Laut ? 7 : c == Aus ? 5 : 4; q.size = .42f; q.bright = .9f; q.breath = .25f; float s = t; for (int i = 0; i < m; ++i) { const float x = float(i) / float(m), len_ = L / float(m) * (c == Aus ? .5f + x : .82f), u = p * (c == Aus ? 1.25f - .6f * x : c == Laut ? 1 + .28f * float(i % 3) : 1 + .15f * x) * b.r.range(.95f, 1.06f); q.a = a * (c == Aus ? 1 - .7f * x : 1.f); const float dir = c == Weh ? -.9f : i % 2 ? .55f : -.35f; b.say(s, len_, q, [=](float y) { return u * (1.2f + dir * (y - .3f) + .2f * hump(y, .25f, 1)); }, [](float y) { return std::min(1.f, y / .08f) * std::pow(1 - y, .9f); }, {kI, kE, kA}); s += L / float(m); }
		q.size = .62f; q.a = a * .35f; q.growl = .5f; q.growlHz = 34; q.rough = .7f; b.say(t, L, q, [=](float x) { return .36f * hz(x); }, am, P, N); break; } // unter dem Quieken grollt es doch
	case Throat::Frog: { const int m = c == Kurz ? 1 : c == Weh ? 1 : c == Laut ? 3 : 2; q.size = 1.75f; q.bright = .35f; for (int i = 0; i < m; ++i) { const float s = t + L * float(i) / float(m), len_ = L / float(m) * .82f, u = p * (c == Aus ? 1 - .2f * float(i) : 1 + .06f * float(i)); q.a = a; q.rough = .1f; q.growl = 0; b.say(s, len_, q, [=](float x) { return u * (.86f + .3f * hump(x, .3f, 1)); }, [=](float x) { return hump(x, .3f, .8f); }, {kU, kO, kU}); // Schallblase: runder Ton
			b.series(s, len_, a * .5f, [=](float x) { return 2 * u * (.86f + .3f * hump(x, .3f, 1)); }, [](float x) { return hump(x, .35f, 1); }, {1, .2f}); q.a = a * .65f; q.size = 1.2f; q.rough = .8f; q.growl = 1; q.growlHz = 29 + 5 * float(v); b.say(s + len_ * .55f, len_ * .5f, q, [=](float) { return u * 1.5f; }, [](float x) { return hump(x, .2f, 1.2f); }, {kOe, kA, kOe}); q.size = 1.75f; } break; }
	case Throat::Wolf: q.size = .95f + .18f * S; q.bright = .7f;
		if (c == Laut || c == Aus) for (int i = 0; i < 2; ++i) { const float m = i ? 1.1892f : 1.f, d = i ? L * .16f : 0.f, dn = c == Aus ? .5f : .3f; q.a = a * (i ? .75f : 1.f); q.rough = .12f; q.vib = .008f; b.say(t + d, L - d, q, [=](float x) { return m * p * (.62f + .72f * smooth(0, .22f, x) - .10f * smooth(.3f, .5f, x) + .05f * hump(x, .6f, 1) - dn * smooth(.72f, 1, x)); }, [](float x) { return smooth(0, .12f, x) * (1 - smooth(.7f, 1, x)); }, {kU, kO, kO, kU}); } // zwei Stimmen, kleine Terz
		else if (c == Weh) { q.rough = .3f; b.say(t, L * .6f, q, [=](float x) { return p * (2.3f - 1.4f * x); }, am, {kI, kE, kOe}); b.say(t + L * .55f, L * .4f, q, [=](float x) { return p * (1.6f - .8f * x); }, am, {kE, kOe}); }
		else { q.rough = 1; q.growl = .85f; q.growlHz = b.r.range(27, 36); q.size *= 1.1f; b.say(t, L, q, [=](float x) { return .42f * p * (1 + .25f * x); }, am, {kE, kE, kA}); q.a = a * .6f; q.growlHz *= 1.21f; b.say(t + .04f, L, q, [=](float x) { return .55f * p * (1 + .2f * x); }, am, {kOe, kE, kA}); b.air(t, L, a * .35f, 1.5f, am, [](float) { return 1900.f; }); }
		break;
	case Throat::Horse: q.size = 1.25f; q.bright = .75f; q.breath = .7f;
		if (c == Kurz) { b.air(t, L, a, .9f, [=](float x) { return am(x) * (.55f + .45f * std::sin(x * L * 150)); }, [](float x) { return 1300 - 700 * x; }); b.sub(t, 120, 60, L * .6f, a * .4f, .01f, 1.3f); } // Schnauben mit flatternden Lippen
		else { const float top = c == Laut ? 2.2f : c == Weh ? 2.6f : 1.7f, low = c == Auf ? 1.f : .72f, w = c == Laut ? .11f : .07f; b.say(t, L, q, [=](float x) { return p * mix(top, low, std::pow(x, .7f)) * (1 + w * std::sin(x * L * 62)) * smooth(-.25f, .10f, x); }, [=](float x) { return am(x) * (.68f + .32f * std::sin(x * L * 62 + 1)); }, {kI, kE, kA, kO}); q.a = a * .4f; q.whisper = .8f; b.say(t, L, q, [=](float x) { return p * mix(top, low, x); }, am, {kI, kE, kA}); } break;
	case Throat::Stag: q.size = 1.1f + .38f * S; q.half = .35f; q.bright = .62f; q.growl = .25f; q.growlHz = 31;
		b.say(t, big ? L * .74f : L, q, [=](float x) { return p * (c == Weh ? 1.7f - .8f * x : .70f + .62f * hump(x, .42f, .8f)); }, am, {kO, kA, kA, kOe}); q.a = a * .5f; b.say(t, big ? L * .74f : L, q, [=](float x) { return .5f * p * (.70f + .62f * hump(x, .42f, .8f)); }, am, {kO, kA, kOe});
		if (c == Laut) for (int i = 0; i < 3; ++i) { q.a = a * (.6f - .14f * float(i)); q.rough = .9f; b.say(t + L * (.76f + .085f * float(i)), L * .075f, q, [=](float x) { return p * (.85f - .1f * float(i)) * (1.1f - .3f * x); }, [](float x) { return fall(x, .1f, 1); }, {kO, kOe}); } break; // Knoeren am Schluss
	case Throat::Whale: q.size = 1.35f; q.bright = .4f; q.rough *= .5f; { const float up = c == Kurz ? .8f : c == Weh ? -.45f : c == Aus ? -.55f : 1.f; for (int i = 0; i < (big ? 2 : 1); ++i) { const float m = i ? 1.4983f : 1.f, d = i ? L * .22f : 0.f; q.a = a * (i ? .5f : .9f); auto g = [=](float x) { return m * p * (1 + up * smooth(.10f, .50f, x) - (c == Laut || c == Auf ? .62f : 0.f) * smooth(.58f, .96f, x)); }; b.say(t + d, L - d, q, g, am, {kU, kO, kOe, kU}); b.series(t + d, L - d, a * (i ? .25f : .5f), g, am, {1, .5f, .22f, .1f, .06f}, .5f, .01f); } } b.air(t, L, a * .12f, .8f, am, [](float x) { return 1400 + 700 * x; }); break;
	case Throat::Bird: { const float top = c == Laut ? 1.9f : c == Weh ? 2.1f : 1.4f; auto g = [=](float x) { return p * (.8f + (top - .8f) * hump(x, c == Laut ? .3f : .16f, .8f) - (c == Aus ? .4f * x : 0.f)); }; q.size = .30f; q.rough = .55f; q.bright = 1; q.growl = .5f; q.growlHz = 88; b.say(t, L, q, g, am, {kI, kE, kA, kE}); b.series(t, L, a * .30f, [=](float x) { return g(x) * 1.476f; }, am, {1, .4f, .3f, .1f}, .4f, .05f); b.series(t, L, a * .22f, [=](float x) { return g(x) * .5f; }, am, {1, .7f, .5f, .4f, .3f}, .6f, .04f); break; }
	case Throat::Crow: { const int m = c == Kurz ? 2 : c == Weh ? 2 : c == Laut ? 6 : c == Aus ? 5 : 5; for (int i = 0; i < m; ++i) { const float x = float(i) / float(m); crow(b, t + L * x * .85f + .02f * b.r.f(), a * (c == Auf ? .4f + .6f * x : c == Aus ? 1 - .7f * x : 1.f) * b.r.range(.6f, 1.f), p * (c == Aus ? 1 - .25f * x : 1.f) * b.r.range(.8f, 1.18f), std::min(.34f, L / float(m) * 1.5f)); } q.size = 1.5f; q.rough = 1; q.growl = .8f; q.growlHz = 23; q.a = a * .6f; b.say(t, L, q, [=](float x) { return .19f * hz(x); }, am, P, N); break; } // darunter der Strohleib
	case Throat::Moth: { const int m = std::max(2, int(L * 9)); for (int i = 0; i < m; ++i) { const float x = float(i) / float(m), F = 2750 + 160 * float((i * 5 + v) % 4), e = loud(c, x + .04f); b.series(t + L * x, L / float(m) * .7f, a * .34f * e, [=](float y) { return F * (1 + .05f * y); }, [=](float y) { return hump(y, .4f, 1) * (.5f + .5f * std::sin(y * L / float(m) * 340)); }, {1, .4f, .15f}); }
		q.size = .82f; q.whisper = .45f; q.breath = .9f; q.vib = .03f; q.vibHz = 7; b.say(t, L, q, [=](float x) { return p * (c == Aus ? 1.2f - .4f * x : .95f + .25f * hump(x, .4f, 1)); }, [=](float x) { return am(x) * (.75f + .25f * std::sin(x * L * 88)); }, {kU, kO, kU}); break; }
	case Throat::Pipes: { static constexpr float h[6] = {.5f, 1, 1.1892f, 1.4983f, 2, 2.9966f}; const int m = c == Kurz ? 4 : 6; for (int i = 0; i < m; ++i) { const float d = c == Auf ? L * .13f * float(i) : .006f * float(i), len_ = L - d, bend = c == Weh ? -.13f : c == Aus ? -.10f : 0.f, w = c == Weh && i ? 1.0595f : 1.f; const float F = p * h[i] * w; b.series(t + d, len_, a * (i == 0 ? .42f : .30f), [=](float x) { return F * (1 + bend * x * x); }, [=](float x) { return c == Kurz ? smooth(0, .10f, x) * (1 - smooth(.72f, 1, x)) : smooth(0, .05f, x) * (1 - smooth(c == Aus ? .25f : .86f, 1, x)) * (c == Aus ? .85f + .15f * std::sin(x * L * 38 * (1 - .4f * x)) : 1.f); }, {1, .72f, .46f, .40f, .16f, .20f, .08f, .14f}); b.hiss(t + d, .045f, a * .12f, F * 5, F * 3, 1.2f, .1f, 1.6f); } b.air(t, L, a * .07f, .7f, am, [](float) { return 2400.f; }); break; }
	case Throat::Bell: { const int m = c == Kurz ? 1 : c == Weh ? 2 : c == Laut ? 3 : c == Aus ? 2 : 3; for (int i = 0; i < m; ++i) { const float s = t + L * (c == Auf ? .9f * std::sqrt(float(i) / float(m)) : float(i) / float(m) * .8f), g = c == Aus ? 1 - .3f * float(i) : c == Auf ? .5f + .25f * float(i) : 1.f, tau = c == Kurz ? .55f : c == Weh ? .32f : 1.15f, F = p * (c == Weh ? 1.06f : c == Aus && i ? .944f : 1.f); b.strike(s, kBellM, F, a * .55f * g, tau, .95f, 0); b.strike(s, kBellM, F * 1.012f, a * .34f * g, tau * .9f, .9f, .002f); b.strike(s, kPlateM, F * 2.9f, a * .16f * g, .10f, .9f, .02f); b.thud(s, F * .5f, a * .4f * g, .3f, .5f); } // leicht verstimmt: Gruenspan
		q.size = 1.8f; q.whisper = .55f; q.rough = .8f; q.a = a * .5f; b.say(t, L, q, [=](float x) { return .5f * hz(x); }, am, P, N); break; }
	case Throat::Snake: { const int heads = S > 2.5f ? 5 : 2; for (int i = 0; i < heads; ++i) { const float d = L * .07f * float(i), F = 3300 + 900 * float((i * 3) % 5), w = 17 + 5 * float(i); b.air(t + d, L - d, a * .42f / std::sqrt(float(heads)), 1.8f, [=](float x) { return loud(c, x) * (.7f + .3f * std::sin(x * L * w)); }, [=](float x) { return F * (1 + .25f * hump(x, .3f)); }); q.size = 1.1f + .22f * float(i); q.half = .4f; q.growl = .55f; q.growlHz = 22 + 3.7f * float(i); q.a = a * .75f / std::sqrt(float(heads)); static constexpr float h[5] = {1, 1.1892f, 1.4983f, 1.7818f, 2.2449f}; b.say(t + d, L - d, q, [=](float x) { return h[i] * hz(x); }, am, P, N); } break; }
	case Throat::Hollow: { Bench u(b.r.next()); q.size = 1.25f; q.half = .3f; q.bright = .7f; q.a = 1; u.say(0, L, q, hz, am, P, N); q.a = .5f; q.size = 1.5f; u.say(.02f, L, q, [=](float x) { return .5f * hz(x); }, am, P, N); u.tube(196, .74f, .8f); u.tube(311, .5f, .4f); u.level(1); b.add(u, t, a); break; }
	case Throat::Whisper: { const int m = big ? 4 : 2; q.whisper = S > 2 ? .92f : .85f; q.breath = 1; for (int i = 0; i < m; ++i) { q.size = (.9f + .25f * float(i)) * (S > 2 ? 1.35f : 1.f); q.a = a * (i ? .7f : 1.1f) * 1.4f; const float d = L * .09f * float(i), w = 8 + 2.3f * float(i); b.say(t + d, L - d, q, [=](float x) { return p * tune(c, x); }, [=](float x) { return loud(c, x) * (.45f + .55f * std::pow(.5f + .5f * std::sin(x * L * w + float(i)), 1.5f)); }, i % 2 ? std::initializer_list<Vow>{kI, kA, kU, kE, kO, kI, kA} : std::initializer_list<Vow>{kU, kI, kO, kA, kE, kU, kO}); } break; }
	default: { // der Stoff spricht: reibt, knarrt oder pfeift durch einen Mund
		Bench u(b.r.next()); VoiceKit h = k; h.glass *= .4f; strain(u, h, 0, L * .62f, 1); { Bench w(b.r.next()); strain(w, h, 0, L * .62f, 1); w.flip(); u.add(w, L * .38f, .9f); } knock(u, h, .01f, .4f, .1f); u.cut(L, .04f); u.mouth(P, N, .95f + .3f * S, .72f); u.level(1); shape(u, c); u.level(1); b.add(u, t, a);
		b.series(t, L, a * .34f, hz, am, {1, .8f, .6f, .5f, .35f, .3f, .2f, .15f, .1f}, .7f, .05f + .25f * k.rough); break; }
	}
}
} // namespace aether::syn
