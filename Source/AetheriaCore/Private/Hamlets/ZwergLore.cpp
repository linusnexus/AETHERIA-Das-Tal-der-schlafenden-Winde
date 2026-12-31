// Die Lorenbahn von Hallgrund: eine Schleife aus dem Bahnhof hinaus, quer durch den grossen Schacht ueber den Fluss, durch die Blausteingrotte und zurueck.
// Fahrplan allein aus der Spielzeit (im Koop bei allen gleich). Drei Loren hintereinander; wer darin steht, faehrt mit. Rahmen: Mitte des Schachts, Boden der Stadt.
#include "Zwerg.h"
#include "../TurmKit.h"
#include "Aether/Game.h"

namespace aether::zwerg {
using namespace carve;
namespace {
constexpr float kFahrt = 8.5f, kRampe = 4.f, kHalt = 14.f, kAbstand = 2.15f, kBett = .20f; constexpr int kLoren = 3;
// Halt bei Nummer 1. Zwischen den Punkten laeuft ein Catmull-Rom-Bogen, die Schleife ist geschlossen
const V3 kPunkte[] = {{-6.4f, 26.4f, -8.f}, {0, 26.4f, -8.f}, {6.4f, 26.4f, -8.f}, {12.8f, 25.4f, -8.9f}, {16.0f, 21.2f, -10.2f}, {13.0f, 16.6f, -11.7f}, {8.9f, 12.6f, -12.6f}, {6.7f, 7.f, -12.8f}, {6.2f, 0, -12.8f}, {7.2f, -8.f, -12.8f}, {8.8f, -15.2f, -12.8f}, {9.4f, -21.f, -12.5f}, {6.0f, -28.f, -12.1f}, {-3.f, -33.5f, -11.8f}, {-15.f, -33.0f, -11.3f}, {-25.f, -25.f, -10.8f}, {-30.5f, -13.f, -10.2f}, {-31.5f, 1.f, -9.6f}, {-28.f, 14.f, -8.9f}, {-20.5f, 22.8f, -8.2f}, {-13.f, 26.1f, -8.f}};
constexpr int kN = int(sizeof kPunkte / sizeof *kPunkte), kFein = 24;
struct Spur { std::vector<V3> p; std::vector<float> s; float L = 0, s0 = 0; };
const Spur& spur() {
	static const Spur S = [] { Spur q; for (int i = 0; i < kN; ++i) for (int j = 0; j < kFein; ++j) { const V3 &a = kPunkte[(i + kN - 1) % kN], &b = kPunkte[i], &c = kPunkte[(i + 1) % kN], &d = kPunkte[(i + 2) % kN]; const float t = float(j) / kFein, t2 = t * t, t3 = t2 * t; q.p.push_back((b * 2.f + (c - a) * t + (a * 2.f - b * 5.f + c * 4.f - d) * t2 + (b * 3.f - a - c * 3.f + d) * t3) * .5f); }
		float s = 0; for (size_t i = 0; i < q.p.size(); ++i) { q.s.push_back(s); s += dist(q.p[i], q.p[(i + 1) % q.p.size()]); } q.L = s; q.s0 = q.s[size_t(kFein)]; return q; }(); return S;
}
V3 ort(float s) { const Spur& S = spur(); s = std::fmod(s, S.L); if (s < 0) s += S.L; const size_t i = size_t(std::upper_bound(S.s.begin(), S.s.end(), s) - S.s.begin()) - 1, j = (i + 1) % S.p.size(); const float e = j ? S.s[j] : S.L; return mix(S.p[i], S.p[j], (s - S.s[i]) / std::max(1e-4f, e - S.s[i])); }
Xf auf(float s) { const V3 v = norm(ort(s + .55f) - ort(s - .55f)); return {ort(s), lookQuat(v, kUp)}; } // +X in Fahrtrichtung
bool imSchacht(V3 p) { for (int i = 0; i < 12; ++i) if (dot(p, yawDir(float(i) * kPi / 6)) > kSchR) return false; return true; }
bool imBahnhof(V3 p) { return std::fabs(p.x) < 6.42f && p.y > 20.f; }
float weite(V3 p) { return 1.55f + 3.1f * smooth(17.f, 6.f, dist(p, V3{-31.f, -7.f, p.z})); } // Grotte
float weg(double t) { const Spur& S = spur(); const float T = S.L / kFahrt + kRampe, P = T + kHalt; float u = float(std::fmod(t, double(P))); if (u < 0) u += P; u -= kHalt; if (u <= 0) return 0; const auto R = [](float x) { return x * x * x * (1 - .5f * x); }; /* Weg waehrend des Anfahrens: Integral von 3x^2 - 2x^3 */ const float a = kRampe; if (u < a) return kFahrt * a * R(u / a); if (u > T - a) return S.L - kFahrt * a * R((T - u) / a); return kFahrt * (a * .5f + u - a); }
Bogen rohr(V3 p) { const float w = weite(p); return {w, 1.7f + (w - 1.55f) * .55f, 2.8f + (w - 1.55f) * .95f, .46f}; }
}
bool loreHaelt(double t) { return weg(t) <= .01f || weg(t) >= spur().L - .01f; }
float loreTempo(double t) { return std::fabs(weg(t + .05) - weg(t - .05)) > spur().L * .5f ? 0.f : (weg(t + .05) - weg(t - .05)) * 10.f; }
Xf loreLage(int i, double t) { return auf(spur().s0 + weg(t) + kAbstand * float(1 - i)); }
int loren() { return kLoren; }
float loreLaenge() { return spur().L; }

static void drusenAn(Kit& r, V3 m, V3 d, float s, Col c) { const V3 u = norm(cross(d, std::fabs(d.z) < .9f ? kUp : V3{1, 0, 0})), w = cross(d, u); for (int i = 0; i < 5; ++i) { const float a = 2.4f * float(i), t = float(i) / 5; const V3 o = u * std::cos(a) + w * std::sin(a); crystal(r, m + o * (s * .30f * t), norm(d + o * (.15f + .8f * t)), s * (1.1f - .6f * t), s * .15f, c); } }

// Eine Lore: genieteter Kasten auf vier Raedern, die Bordwand zum Bahnsteig (rechts, -Y) ist niedriger. Die erste traegt Laterne und Glocke
void lore(Kit& k, int nr) {
	const Dry dry(k); const float X = .95f, Y = .60f; const Col holz = nr == 0 ? kPetrol : nr == 1 ? hex(0x7a5634, .4f) : kPflaume; k.box(Mat::Timber, {0, 0, kBett - .02f}, {X, Y, .035f}, hex(0x5a4028, .4f)); for (const float s : {-1.f, 1.f}) { k.box(Mat::Iron, {0, s * .42f, .13f}, {X + .08f, .05f, .06f}, kEisen * 1.4f); for (const float e : {-1.f, 1.f}) k.lathe(Mat::Iron, {e * .58f, s * .42f - .03f, .15f}, {{0, 0}, {.05f, 0}, {.05f, .015f}, {.13f, .015f}, {.15f, 0}, {.15f, .05f}, {.12f, .06f}, {0, .06f}}, 12, kEisen * 2.f, lookQuat(kUp, {0, 1, 0})); }
	for (const float s : {-1.f, 1.f}) { const float h = s > 0 ? .82f : .58f; k.box(Mat::Planks, {0, s * Y, kBett + h * .5f}, {X, .035f, h * .5f}, holz * .9f); k.box(Mat::Brass, {0, s * Y, kBett + h}, {X + .02f, .05f, .025f}, kMess, .01f); for (int i = 0; i < 4; ++i) { const float x = -X + .08f + float(i) * (2 * X - .16f) / 3; k.box(Mat::Iron, {x, s * (Y + .04f), kBett + h * .5f}, {.035f, .015f, h * .5f}, kEisen * 1.5f); for (const float z : {.14f, h - .12f}) k.sphere(Mat::Brass, {x, s * (Y + .058f), kBett + z}, {.018f, .010f, .018f}, 5, kMess); } }
	for (const float e : {-1.f, 1.f}) { k.box(Mat::Planks, {e * X, 0, kBett + .41f}, {.035f, Y, .41f}, holz); k.box(Mat::Brass, {e * X, 0, kBett + .82f}, {.05f, Y + .03f, .025f}, kMess, .01f); k.box(Mat::Iron, {e * (X + .07f), 0, .17f}, {.09f, .09f, .05f}, kEisen * 1.3f); k.box(Mat::Brass, {e * (X + .04f), 0, kBett + .45f}, {.012f, .16f, .16f}, kMess, 0, Quat::axis({1, 0, 0}, kPi * .25f)); }
	k.box(Mat::Planks, {-X + .22f, 0, kBett + .24f}, {.18f, Y - .05f, .03f}, hex(0x8a6238, .4f), .01f); if (nr == 0) { k.tube(Mat::Brass, {X, .0f, kBett + .84f}, {X, 0, kBett + 1.28f}, .022f, .018f, 6, kMess); k.lathe(Mat::Brass, {X + .02f, 0, kBett + 1.24f}, {{.09f, 0}, {.10f, .03f}, {.10f, .05f}, {.07f, .05f}}, 6, kMess); k.lathe(Mat::Glow, {X + .02f, 0, kBett + 1.29f}, {{.07f, 0}, {.08f, .09f}, {.055f, .17f}}, 6, kGlut * .9f); k.lathe(Mat::Brass, {X + .02f, 0, kBett + 1.46f}, {{.10f, 0}, {.05f, .06f}, {0, .08f}}, 6, kMess); k.tube(Mat::Iron, {.55f, .52f, kBett + .1f}, {.50f, .52f, kBett + 1.12f}, .02f, .016f, 5, kEisen * 2.f); k.sphere(Mat::Brass, {.50f, .52f, kBett + 1.14f}, {.045f, .045f, .045f}, 7, kMess); } // die Bremse, die Fulbert nicht braucht
	else if (nr == 2) for (int i = 0; i < 5; ++i) k.sphere(Mat::Stone, {-.62f + .11f * float(i % 3), -.30f + .15f * float(i), kBett + .36f}, {.13f, .12f, .10f}, 5, i & 1 ? kDunkel : kGrau);
}
// Gleis und Bettung. Die Schwellen liegen in der Bahn, nicht im Bahnhof, dort liegen sie schon
void lorenbahn(Kit& K, const HouseArgs& a) {
	HousePlan& p = a.plan; Kit k = K.sub({kSchachtX, 0, kF}), r = a.room.sub({kSchachtX, 0, kF}); const Spur& S = spur(); const int n = int(S.L / 1.45f); const float ds = S.L / float(n); const Col fels = kDunkel * 1.15f, eis = kEisen * 2.1f;
	struct Schnitt { V3 p, q; }; const auto schnitt = [&](int i) { const Xf X = auf(S.s0 + ds * float(i)); return Schnitt{X.p, norm(flat(rot(X.q, V3{0, 1, 0})))}; };
	for (int i = 0; i < n; ++i) { const Schnitt A = schnitt(i), B = schnitt(i + 1); const V3 m = (A.p + B.p) * .5f, v = norm(B.p - A.p); const bool halle = imBahnhof(m), offen = imSchacht(m) || imSchacht(A.p) || imSchacht(B.p);
		if (halle) continue; { const Dry dry(r); for (const float s : {-1.f, 1.f}) r.beam(Mat::Iron, A.p + A.q * (s * .42f) + kUp * .07f, B.p + B.q * (s * .42f) + kUp * .07f, .07f, .12f, eis, 0); for (const float t : {.25f, .75f}) { const V3 o = mix(A.p, B.p, t); r.box(Mat::Timber, o + kUp * .02f, {.12f, .74f, .05f}, r.vary(hex(0x4a3322, .4f), .12f), 0, lookQuat(v, kUp)); } }
		if (offen) continue; const Bogen u = rohr(A.p), w = rohr(B.p); const std::vector<V2> P = u.punkte(), Q = w.punkte(); static const float ton[] = {.92f, .74f, .60f, .74f, .92f}; const auto a0 = [&](V2 c, int j) { const float h = .16f * (hash2(j % n, int(c.x * 7) + 3) - .5f) * (c.y > .1f); return (j == i ? A.p + A.q * (c.x * (1 + h)) : B.p + B.q * (c.x * (1 + h))) + kUp * (c.y * (1 + h) - .02f); };
		for (size_t j = 0; j + 1 < P.size(); ++j) r.quad(Mat::Stone, a0(P[j], i), a0(Q[j], i + 1), a0(Q[j + 1], i + 1), a0(P[j + 1], i), fels * (ton[j] * r.rng.range(.90f, 1.08f))); r.quad(Mat::Stone, A.p - A.q * u.b, B.p - B.q * w.b, B.p + B.q * w.b, A.p + A.q * u.b, kDunkel * .62f);
		if (i % 4 == 0 && u.b < 2.2f) { const Dry dry(r); Kit f = r.sub(A.p, yawOf(v)); f.rng = r.rng; const Bogen R{u.b - .16f, u.zs - .06f, u.H - .18f, u.kappe}; const auto T = R.punkte(); for (size_t j = 0; j + 1 < T.size(); ++j) f.beam(Mat::Timber, {0, T[j].x, T[j].y}, {0, T[j + 1].x, T[j + 1].y}, .24f, .20f, f.vary(kHolz * .9f, .1f), 0, {1, 0, 0}); r.rng = f.rng; }
		if (i % 8 == 4 && u.b < 2.2f) { const float s = i % 16 == 4 ? 1.f : -1.f; wandleuchte(r, p, A.p + A.q * (s * (u.b - .05f)) + kUp * 1.75f, A.q * -s, .5f, 7.f, true, 1.0f); }
		if (u.b > 2.4f) { const Dry dry(r); for (const float s : {-1.f, 1.f}) if (hash2(i, int(s) + 5) > .15f) { const float h = r.rng.range(.6f, 1.7f); drusenAn(r, A.p + A.q * (s * (u.b - r.rng.range(.25f, .9f))), norm(A.q * -s * .5f + kUp), h, i % 3 == 0 ? Col{.55f, .82f, .98f, .5f} : Col{.36f, .58f, .96f, .5f}); if (i % 2) drusenAn(r, A.p + A.q * (s * (u.b * .72f)) + kUp * (u.H * .86f), norm(A.q * -s * .6f - kUp), h * .7f, {.45f, .70f, .98f, .5f}); } if (i % 3 == 1) p.lamps.push_back({r.xf.at(A.p + A.q * (i % 2 ? 2.f : -2.f) + kUp * 1.2f), hex(0x6fb0ff), 8.f, 1.7f, false, true}); }
	}
	// Muendungen in der Schachtwand: Rahmen und ein Schild aus Messing. Die Waende selbst schneidet schacht() aus
	// Geruest ueber dem Fluss: drei Boecke, Laufbohlen, Gelaenderseil
	int bock = 0; for (int i = 0; i < n; ++i) { const Schnitt A = schnitt(i), B = schnitt(i + 1); const V3 m = (A.p + B.p) * .5f, v = norm(B.p - A.p); if (imBahnhof(m) || !(imSchacht(m) || imSchacht(A.p) || imSchacht(B.p))) continue; const Quat q = lookQuat(v, kUp); r.box(Mat::Planks, m - kUp * .10f, {ds * .5f + .02f, 1.02f, .06f}, r.vary(kHolz * 1.05f, .08f), 0, q); const Dry dry(r); for (const float s : {-1.f, 1.f}) { r.beam(Mat::Timber, A.p + A.q * (s * .78f) - kUp * .32f, B.p + B.q * (s * .78f) - kUp * .32f, .22f, .34f, kHolz * .75f, 0); r.box(Mat::Timber, m + B.q * (s * .98f) + kUp * .38f, {.045f, .045f, .46f}, kHolz * .8f); r.rope(A.p + A.q * (s * .98f) + kUp * .78f, B.p + B.q * (s * .98f) + kUp * .78f, .05f, .02f, hex(0x8a7048, .4f), 3); }
		const float rad = len(V2{m.x, m.y}); if (rad < 11.2f && std::fabs(m.y - (bock == 0 ? 8.6f : bock == 1 ? .4f : -7.8f)) < ds * .55f && bock < 3) { ++bock; for (const float s : {-1.f, 1.f}) { const V3 o = m + B.q * (s * .75f) - kUp * .5f, f = m + B.q * (s * 2.0f) + kUp * (kGrund + .2f - m.z); r.tube(Mat::Timber, f, o, .24f, .17f, 7, kHolz * .7f); r.tube(Mat::Iron, mix(f, o, .52f), mix(f, o, .56f), .24f, .24f, 7, kEisen * 1.5f); } for (const float t : {.45f, .78f}) { const V3 l = mix(m + B.q * 2.0f + kUp * (kGrund + .2f - m.z), m + B.q * .75f - kUp * .5f, t), h = mix(m - B.q * 2.0f + kUp * (kGrund + .2f - m.z), m - B.q * .75f - kUp * .5f, t); r.beam(Mat::Timber, l, h, .18f, .20f, kHolz * .7f, 0); if (t < .5f) r.beam(Mat::Timber, l, m - B.q * .75f - kUp * .6f, .14f, .14f, kHolz * .65f, 0); } const V3 L = m + B.q * 1.05f + kUp * .95f; r.lathe(Mat::Glow, L, {{0, 0}, {.07f, .02f}, {.08f, .13f}, {.05f, .2f}}, 6, kGlut * .7f); r.lathe(Mat::Brass, L + kUp * .19f, {{.10f, 0}, {.03f, .06f}, {0, .08f}}, 6, kMess); p.lamps.push_back({r.xf.at(L + kUp * .4f), lampenfarbe(), 7.f, 1.3f, false, true}); } }
	K.rng = k.rng; a.room.rng = r.rng;
}

// ---- Spiel: mitfahren, Bordwaende, Klang. Gerufen aus Fahrwerk.cpp
static Xf rahmen0() { static const Xf X = [] { const auto& H = hamlets(); size_t i = 0; while (i + 1 < H.size() && H[i].id != std::string("hallgrund")) ++i; return hamletPlan(i).at * Xf{{kSchachtX, 0, kF}, {}}; }(); return X; }
void lorenTick(Game& g, float dt) {
	const Xf F = rahmen0(); bool nah = false; for (const Player& p : g.players) nah |= p.used && bergKasten(p.m.p.x, p.m.p.y); if (!nah) return; g.touchBoxes(); const double t0 = g.time - double(dt); if (weg(t0) == weg(g.time)) return; const bool los = loreHaelt(t0) && !loreHaelt(g.time), an = !loreHaelt(t0) && loreHaelt(g.time); if (los) g.emit(EvKind::Sound, -1, F.at({0, 26.4f, -7.f}), "gondel.los"); if (an) g.emit(EvKind::Sound, -1, F.at({0, 26.4f, -7.f}), "gondel.halt");
	for (int i = 0; i < kLoren; ++i) { const Xf a = F * loreLage(i, t0), b = F * loreLage(i, g.time); for (Player& p : g.players) if (p.used) { const V3 q = a.toLocal(p.m.p); if (std::fabs(q.x) < 1.02f && std::fabs(q.y) < .66f && q.z > -.1f && q.z < 2.2f) p.m.ride(a, b); } }
}
void lorenBoxen(const Game& g, std::vector<DynBox>& B) {
	const Xf F = rahmen0(); bool nah = false; for (const Player& p : g.players) nah |= p.used && bergKasten(p.m.p.x, p.m.p.y); if (!nah) return; const bool halt = loreHaelt(g.time);
	for (int i = 0; i < kLoren; ++i) { const Xf X = F * loreLage(i, g.time); const auto put = [&](V3 c, V3 h) { DynBox x; x.c = X.at(c); x.h = h; x.q = X.q; x.mat = uint8_t(Mat::Floor); x.flags = kTriThin | kTriNoClimb | kTriMoving; B.push_back(x); }; put({0, 0, kBett - .06f}, {.95f, .60f, .075f}); put({0, .60f, kBett + .55f}, {.95f, .04f, .55f}); if (!halt) put({0, -.60f, kBett + .55f}, {.95f, .04f, .55f}); for (const float e : {-1.f, 1.f}) put({e * .95f, 0, kBett + .55f}, {.04f, .60f, .55f}); }
}
} // namespace aether::zwerg
