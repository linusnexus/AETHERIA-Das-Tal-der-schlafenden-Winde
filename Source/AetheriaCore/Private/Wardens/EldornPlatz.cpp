// Eldorns Lichtung im Nebelwald: ein Ring toter Silberstaemme, die sich nach innen neigen, als haetten sie zugehoert. Im Boden laufen seine Wurzeln
// verzweigt zum Rand, an den Staemmen haengen die Geweihe, die er in jedem Winter abgeworfen hat. Zwei davon stehen als Tor ueber dem Weg.
#include "Aether/Arena.h"
#include "Aether/Outland.h"
#include "../Arch.h"
#include "Wardens.h"

namespace aether {
namespace {
constexpr V3 kUp{0, 0, 1};
const Col kSilber = hex(0xa9aca6), kKern = hex(0x4a4038), kMoos = hex(0x5f7040), kBein = hex(0xd8cdb4), kHarz = hex(0xffb04a), kFels = hex(0x868a86);
struct Lichtung {
	World& w; Kit k; const LandSite& s; const V3 c; std::vector<float> weg; // Richtungen, aus denen Wege kommen
	Lichtung(World& W, const LandSite& S) : w(W), k(W.geo("lichtung"), {}, 5113), s(S), c{S.p.x, S.p.y, 0} {
		for (const LandWay& l : landWays()) for (size_t i = 1; i < l.pts.size(); ++i) { const V2 a = l.pts[i - 1] - s.p, b = l.pts[i] - s.p; if ((len(a) < 30) != (len(b) < 30)) weg.push_back(yawOf(V3{b.x + a.x, b.y + a.y, 0})); }
	}
	float gz(V3 p) const { return w.terrain.height(p.x, p.y); } V3 at(float a, float r, float h = 0) const { V3 p = c + yawDir(a) * r; p.z = gz(p) + h; return p; }
	float frei(float a) const { float d = kPi; for (float g : weg) d = std::min(d, std::fabs(wrapPi(a - g))); return d; }
	template <class F> void still(F&& f) { const bool c0 = k.collide; k.collide = false; f(); k.collide = c0; }

	// Geweihstange: Hauptast mit Enden, die nach oben greifen. d: Richtung der Stange, u: wohin die Enden zeigen
	void stange(V3 p, V3 d, V3 u, float L, float r, int enden, Col f) {
		still([&] { const V3 q = norm(cross(d, u), {0, 1, 0}); std::vector<V3> v; for (int i = 0; i <= 9; ++i) { const float t = float(i) / 9; v.push_back(p + d * (L * (t - .16f * t * t)) + u * (L * .46f * t * t) + q * (L * .10f * std::sin(t * 2.6f))); } k.path(Mat::Glaze, v, r, 9, f, r * .22f);
			for (int i = 0; i < enden; ++i) { const float t = .10f + .80f * float(i) / float(std::max(1, enden - 1)); const int j = std::min(8, int(t * 9)); const V3 a = mix(v[size_t(j)], v[size_t(j + 1)], t * 9 - float(j)); const float l = L * (.34f - .16f * std::fabs(t - .45f)) * k.rng.range(.85f, 1.15f); const V3 e = norm(u + d * k.rng.range(.1f, .5f) + q * k.rng.range(-.45f, .45f)); std::vector<V3> z; for (int n = 0; n <= 5; ++n) { const float x = float(n) / 5; z.push_back(a + e * (l * x) + u * (l * .28f * x * x) - d * (l * .16f * x * x)); } k.path(Mat::Glaze, z, r * (.72f - .34f * t), 7, k.vary(f, .06f), r * .05f); }
			k.sphere(Mat::Glaze, p, V3{r * 1.5f, r * 1.5f, r * .8f}, 9, f * .82f); });
	}
	void harz(V3 p, float r, bool licht) { still([&] { Col f = kHarz; k.sphere(Mat::Glow, p, V3{r, r, r * 1.35f}, 9, f); for (int i = 0; i < 3; ++i) k.sphere(Mat::Glaze, p + V3{k.rng.range(-r, r), k.rng.range(-r, r), -r * (1.1f + .7f * float(i))}, V3{r * .34f, r * .34f, r * .6f}, 6, hex(0xb8701f)); }); if (licht) w.lights.push_back({p, kHarz, 11.f, 1.5f, true}); }

	void stamm(float a, float r, int i) { // tot, silbern, nach innen geneigt, oben gegabelt wie ein Geweih
		const V3 p = at(a, r, -.5f), ein = yawDir(a) * -1.f, q{-ein.y, ein.x, 0}; const float H = k.rng.range(13.f, 20.f), R = k.rng.range(.62f, .98f), neig = k.rng.range(.20f, .40f), dreh = k.rng.range(-.12f, .12f); auto P = [&](float t) { return p + kUp * (H * t * (1 - .12f * t)) + ein * (H * neig * t * t) + q * (H * dreh * t + .35f * std::sin(t * 7.f + float(i))); };
		const Col f = k.vary(kSilber, .10f); still([&] { std::vector<V3> v; for (int n = 0; n <= 13; ++n) v.push_back(P(float(n) / 13)); k.path(Mat::Bark, v, R, 13, f, R * .30f);
			for (int g = 0; g < 7; ++g) { const float t = .46f + .075f * float(g); const V3 b = P(t); const float s0 = (g & 1) ? 1.f : -1.f, l = H * k.rng.range(.20f, .34f) * (1.25f - t); const V3 e = norm(q * s0 + ein * k.rng.range(.1f, .9f) + kUp * k.rng.range(.15f, .7f)); std::vector<V3> z; for (int n = 0; n <= 6; ++n) { const float x = float(n) / 6; z.push_back(b + e * (l * x) + kUp * (l * .42f * x * x)); } k.path(Mat::Bark, z, R * (.42f - .22f * t), 7, f * .93f, R * .05f);
				for (int m = 0; m < 3; ++m) { const V3 b2 = z[size_t(2 + m)]; const V3 e2 = norm(e + kUp * .7f + q * k.rng.range(-.8f, .8f)); k.path(Mat::Bark, {b2, b2 + e2 * (l * .22f), b2 + e2 * (l * .40f) + kUp * (l * .08f)}, R * .09f, 5, f * .9f, R * .02f); }
				if (g % 2 == 0) { const V3 h = z[3]; for (int m = 0; m < 5; ++m) { const float hl = k.rng.range(.9f, 2.6f); const V3 o = mix(z[size_t(1 + m % 4)], h, .4f) + V3{k.rng.range(-.2f, .2f), k.rng.range(-.2f, .2f), 0}; Col b0 = k.vary(hex(0x8d9a78), .14f); Arch::cloth(k, o - q * .12f, o + q * .12f, V3{k.rng.range(-.1f, .1f), k.rng.range(-.1f, .1f), -hl}, 2, 5, b0, .06f); } } } // Bartflechte
			for (int n = 0; n < 6; ++n) { const float b = a + kPi + (float(n) - 2.5f) * .62f + k.rng.range(-.15f, .15f); const V3 d = yawDir(b); const float l = k.rng.range(2.2f, 4.2f) * (std::fabs(float(n) - 2.5f) < 1 ? .7f : 1.f); std::vector<V3> z; for (int m = 0; m <= 7; ++m) { const float x = float(m) / 7; V3 o = p + d * (R * .5f + l * x) + V3{-d.y, d.x, 0} * (.45f * std::sin(x * 4 + float(n))); o.z = gz(o) + .85f * sqr(1 - x) + .10f * std::sin(x * 6) - .16f * x; z.push_back(o); } k.path(Mat::Bark, z, R * .46f, 8, mix(f, kMoos, .35f), .05f); } // Wurzelanlaeufe
			for (int n = 0; n < 5; ++n) { const V3 o = P(.03f + .03f * float(n)) + yawDir(k.rng.f() * kTau) * (R * .82f); k.sphere(Mat::Foliage, o, V3{.34f, .34f, .22f} * k.rng.range(.7f, 1.3f), 7, [&] { Col m = k.vary(kMoos, .18f); m.a = 0; return m; }()); } });
		for (int n = 0; n < 4; ++n) { const V3 a0 = P(float(n) * .09f), b0 = P(float(n + 1) * .09f), m = (a0 + b0) * .5f; k.colBox(m, {R * .84f, R * .84f, len(b0 - a0) * .5f + .05f}, Mat::Bark, Quat::between(kUp, norm(b0 - a0))); }
		if (i % 3 == 1) { const V3 o = P(.17f) + ein * (R * .92f); for (float y : {-1.f, 1.f}) stange(o + q * (y * .10f), norm(q * y + kUp * .5f + ein * .25f), norm(kUp + ein * .5f), 1.5f, .055f, 5, k.vary(kBein, .10f)); still([&] { k.sphere(Mat::Glaze, o - kUp * .12f, V3{.17f, .15f, .26f}, 9, kBein * .9f); }); } // alte Geweihe
		if (i % 4 == 2) harz(P(.13f) + ein * (R * .95f), .15f, true); else if (i % 2 == 0) harz(P(.21f) + ein * (R * .90f), .09f, false);
	}
	void tor(float a) { // zwei riesige Stangen, ueber dem Weg verschraenkt
		const V3 u = yawDir(a), q{-u.y, u.x, 0}; for (float y : {-1.f, 1.f}) { const V3 p = at(a, 29.5f) + q * (y * 4.1f) - kUp * .5f; V3 o = p; o.z = gz(p) - .5f; stange(o, norm(kUp + q * (y * .16f)), norm(q * -y + kUp * .30f), 9.2f, .40f, 7, kBein); k.colBox(o + kUp * 1.6f, {.42f, .42f, 1.9f}, Mat::Glaze);
			still([&] { for (int i = 0; i < 9; ++i) { V3 e = o + yawDir(k.rng.f() * kTau) * k.rng.range(.5f, 1.2f); e.z = gz(e) + .05f; rock(k, e, V3{k.rng.range(.25f, .5f), k.rng.range(.2f, .45f), k.rng.range(.15f, .32f)}, uint32_t(700 + i)); } for (int i = 0; i < 5; ++i) { const V3 b = o + kUp * (2.2f + 1.1f * float(i)) + q * (y * .3f); Col m = k.vary(hex(0x7f8c66), .15f); Arch::cloth(k, b - u * .16f, b + u * .16f, V3{0, 0, -k.rng.range(.8f, 1.9f)}, 2, 5, m, .07f); } }); }
	}
	void ast(V3 p, float a, float l, float b, int tief) { // Wurzel im Boden: flach, verzweigt sich dreimal, in den Rissen steht Harz
		std::vector<V3> z; V3 q = p; float r = a; const int n = std::max(3, int(l / 1.15f)); for (int i = 0; i <= n; ++i) { V3 o = q; o.z = gz(q) - b * .42f + .015f; z.push_back(o); r += k.rng.range(-.16f, .16f); q += yawDir(r) * (l / float(n)); if (len(flat(q - c)) > 25.f) break; } if (z.size() < 3) return; k.path(Mat::Bark, z, b, 7, k.vary(mix(kSilber, kMoos, .30f), .10f), b * .55f);
		for (size_t i = 1; i + 1 < z.size(); i += 2) if (k.rng.f() < .30f) k.sphere(Mat::Glow, z[i] + V3{0, 0, b * .72f}, V3{.05f, .035f, .02f}, 5, kHarz); if (tief <= 0) return; for (float y : {-1.f, 1.f}) ast(z.back(), r + y * k.rng.range(.28f, .52f), l * .82f, b * .74f, tief - 1);
	}
	void boden() {
		still([&] { for (int i = 0; i < 9; ++i) ast(at(kTau * float(i) / 9 + .2f, 3.2f), kTau * float(i) / 9 + .2f, 7.5f, .125f, 2);
			for (int i = 0; i < 150; ++i) { const float a = k.rng.f() * kTau, r = 3.f + 22.f * std::sqrt(k.rng.f()); const V3 p = at(a, r); Col f = k.vary(mix(kFels, kMoos, k.rng.f() * .7f), .12f); k.sphere(Mat::Rock, p - kUp * .05f, V3{k.rng.range(.22f, .55f), k.rng.range(.18f, .42f), .085f}, 8, f); }
			for (int i = 0; i < 26; ++i) { const float a = k.rng.f() * kTau; const V3 p = at(a, k.rng.range(9.f, 24.f), .03f); stange(p, yawDir(k.rng.f() * kTau), kUp * .05f + yawDir(k.rng.f() * kTau), k.rng.range(.45f, .8f), .026f, 4, k.vary(kBein, .15f)); } }); // abgeworfene Spiesse
	}
	void rand() { // Findlinge zwischen den Staemmen
		for (int i = 0; i < 40; ++i) { const float a = kTau * float(i) / 40 + k.rng.range(-.06f, .06f); if (frei(a) < .20f) continue; V3 p = at(a, k.rng.range(28.6f, 34.f)); const V3 r{k.rng.range(.5f, 1.5f), k.rng.range(.5f, 1.2f), k.rng.range(.4f, 1.1f)}; still([&] { rock(k, p, r, uint32_t(5200 + i)); Col m = k.vary(kMoos, .15f); m.a = 0; k.sphere(Mat::Foliage, p + kUp * (r.z * .72f), V3{r.x * .62f, r.y * .62f, r.z * .24f}, 8, m); }); k.colBox(p + kUp * (r.z * .2f), r * .72f, Mat::Rock); }
	}
	void bau() { const int n = 26; for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + .5f) / float(n) + k.rng.range(-.05f, .05f); if (frei(a) < .22f) continue; stamm(a, k.rng.range(28.4f, 32.f), i); } for (float g : weg) tor(g); boden(); rand(); }
};
}
bool eldornArena(ArenaDef& a) { const LandSite* s = landSite("eldorn"); if (!s) return false; a = {"eldorn", "land.eldorn", s->p, s->z, 26.f, {1.9f, 1.3f, 1.25f}, s->yaw, "Im Nebelwald ist es auf einmal still. Auf der Lichtung hebt etwas den Kopf."}; return true; }
void eldornPlatz(World& w) { if (const LandSite* s = landSite("eldorn")) { Lichtung L(w, *s); L.bau(); } }
} // namespace aether
