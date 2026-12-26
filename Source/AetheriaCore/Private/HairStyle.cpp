// Frisuren, Baerte und Brauen: jede Frisur ist eine Kaemmrichtung, eine Laenge je Stelle und die Form ihrer Straehnen.
// Laengen gelten fuer einen Kopf von 21.5 cm, Head::k rechnet um. Richtungen: polar(Winkel um den Kopf, 0 vorn; Hoehenwinkel).
#include "HairGrow.h"
#include <algorithm>
#include <cmath>

namespace aether::hair {
namespace {
struct Lay { // eine Lage: Wurzeln ueber die Kopfhaut, je Wurzel eine Straehne samt schmaler Nachbarn
	float gap = .0125f, margin = .001f, split = .5f, fluff = 0, seglen = .011f, lift0 = .003f, lift1 = .008f;
	std::function<float(V3 d, V3 p)> len /* Laenge an dieser Stelle, 0: keine */, top /* 1 liegt zuoberst */; std::function<void(V3 d, V3 p, float top, Way& w, Band& b)> tune; Flow flow; Way way; Band band;
};
void lay(Coat& c, const Lay& l, uint32_t seed, const std::vector<V3>* roots = nullptr) {
	const Head& h = c.h; const std::vector<V3> own = roots ? std::vector<V3>{} : c.scalp(l.gap, l.margin, seed);
	for (const V3& d : roots ? *roots : own) {
		const V3 p = h.point(d); const float L = l.len ? l.len(d, p) : l.way.len; if (L <= 0) continue; const float top = l.top ? sat(l.top(d, p)) : .5f;
		Way w = l.way; Band b = l.band; w.len = L * c.r(.86f, 1.08f); w.lift = mix(l.lift0, l.lift1, top) + c.pm(.0012f); w.phase = c.r(0, kTau); b.w *= c.r(.82f, 1.18f); b.shade = mix(.80f, 1.f, top) * c.r(.94f, 1.f); b.seg = std::clamp(int(w.len / l.seglen + .5f), 3, 44);
		if (l.tune) l.tune(d, p, top, w, b);
		const Path path = grow(h, d, w, l.flow); c.lock(path, b, l.split); if (l.fluff > 0 && c.rng.f() < l.fluff) c.fluff(path, b.group, .010f);
	}
}
Flow toward(V3 goal) { return [=](V3 p, V3 n, float) { return norm(across(goal - p, n), {0, 0, -1}); }; }

// ------------------------------------------------------------------ Frisuren
void kurz(Coat& c) { // vom Wirbel am Hinterkopf nach allen Seiten, vorn ein kurzer Schwung zur Seite
	const Head& h = c.h; const float k = h.k; const V3 src = h.point(polar(kPi - .35f, 1.02f));
	Lay l; l.gap = .0125f; l.split = .35f; l.fluff = .15f; l.seglen = .013f; l.lift0 = .0025f; l.lift1 = .0075f;
	l.len = [&](V3 d, V3) { return mix(.030f, .060f, smooth(-.25f, .7f, d.z)) + .012f * smooth(.2f, .8f, d.x) * smooth(.3f, .7f, d.z); };
	l.top = [&](V3 d, V3) { return smooth(-.3f, .9f, d.z); };
	l.flow = [&](V3 p, V3 n, float) { const V3 v = norm(across(p - src, n), {-1, 0, 0}); const float front = smooth(.01f * k, .07f * k, p.x - h.c.x) * smooth(.03f * k, .06f * k, p.z - h.c.z); return norm(v + cross(n, v) * .25f + V3{0, .7f, 0} * front, v); };
	l.way.rise = .55f; l.way.fall = 5; l.way.hug = .35f; l.way.ends = 1.5f; l.way.grip = 70;
	l.band.w = .0135f; l.band.bulge = .20f; l.band.root = .55f; l.band.full = .2f; l.band.thin = .55f; l.band.tip = .45f;
	lay(c, l, 11);
}
void scheitel(Coat& c) { // Scheitel links, das Deckhaar faellt zur anderen Seite, Seiten und Nacken kurz nach hinten
	const Head& h = c.h; const float k = h.k, y0 = -.030f * k; const V3 whorl = h.point(polar(kPi - .2f, .95f));
	auto crown = [&](V3 p) { return smooth(.032f * k, .062f * k, p.z - h.c.z); };
	Lay l; l.gap = .013f; l.split = .35f; l.fluff = .12f; l.seglen = .013f; l.lift0 = .003f; l.lift1 = .013f;
	l.len = [&](V3 d, V3 p) { const float t = crown(p), far = std::fabs(p.y - y0) / k; return mix(mix(.024f, .038f, smooth(-.3f, .3f, d.z)), p.y > y0 ? clampf(.108f - far * .62f, .050f, .108f) : clampf(.066f - far * .5f, .04f, .066f), t); };
	l.top = [&](V3, V3 p) { return crown(p) * (1 - .55f * sat(std::fabs(p.y - y0) / (.08f * k))); };
	l.flow = [&](V3 p, V3 n, float) { const float t = crown(p), side = p.y > y0 ? 1.f : -1.f, back = smooth(whorl.x + .03f * k, whorl.x - .01f * k, p.x), front = smooth(.02f * k, .07f * k, p.x - h.c.x);
		const V3 over = norm(V3{-.30f + .62f * front, side, 0}), rad = norm(across(p - whorl, n), {-1, 0, 0}); return norm(mix(V3{-.55f, 0, -.8f}, mix(over, rad, back), t), {0, 0, -1}); };
	l.tune = [&](V3, V3, float top, Way& w, Band&) { w.rise = mix(.4f, 1.f, top); };
	l.way.fall = 9; l.way.hug = .3f; l.way.ends = 1.25f; l.way.grip = 60;
	l.band.w = .0150f; l.band.bulge = .20f; l.band.root = .5f; l.band.full = .2f; l.band.thin = .6f; l.band.tip = .42f;
	lay(c, l, 23);
}
void locken(Coat& c) { // halblange Locken rund um den Kopf
	const Head& h = c.h; const V3 src = h.point(polar(kPi, 1.2f));
	Lay l; l.gap = .0185f; l.split = .22f; l.fluff = .3f; l.seglen = .0078f; l.lift0 = .006f; l.lift1 = .015f;
	l.len = [&](V3 d, V3) { return mix(.060f, .112f, smooth(-.4f, .5f, d.z)); };
	l.top = [&](V3 d, V3) { return smooth(-.3f, .9f, d.z); };
	l.flow = [&](V3 p, V3 n, float) { return norm(across(p - src, n), {-1, 0, 0}); };
	l.tune = [&](V3, V3, float, Way& w, Band& b) { w.clen = c.r(.030f, .040f); w.curl = c.r(.0070f, .0095f); b.roll = c.pm(.5f); };
	l.way.wave = .003f; l.way.wlen = .06f; l.way.curl0 = .3f; l.way.fall = 12; l.way.rise = .9f; l.way.hug = .15f; l.way.ends = 1.6f; l.way.grip = 50;
	l.band.w = .013f; l.band.bulge = .3f; l.band.root = .55f; l.band.full = .15f; l.band.thin = .65f; l.band.tip = .3f;
	lay(c, l, 37);
}
void offen(Coat& c) { // Mittelscheitel, lang ueber Schultern und Ruecken; zwei Straehnen fallen vorn ueber das Schluesselbein
	const Head& h = c.h; const float k = h.k, y0 = .004f * k, chinZ = h.f.chin.z, ridge = h.f.bone(BodyBone::UpperArmL).p.x; const V3 whorl = h.point(polar(kPi, .85f));
	auto crown = [&](V3 p) { return smooth(.030f * k, .060f * k, p.z - h.c.z); }; bool front = false;
	Lay l; l.gap = .022f; l.split = .15f; l.fluff = .12f; l.seglen = .029f; l.lift0 = .004f; l.lift1 = .011f;
	l.len = [&](V3 d, V3) { return mix(.33f, .50f, smooth(-.2f, .8f, d.z)); };
	l.top = [&](V3 d, V3) { return smooth(-.3f, .9f, d.z); };
	l.flow = [&](V3 p, V3 n, float) { const float t = crown(p), side = p.y > y0 ? 1.f : -1.f, back = smooth(whorl.x + .035f * k, whorl.x - .01f * k, p.x), in = p.y > 0 ? -1.f : 1.f;
		const V3 over = norm(V3{front ? .05f : -.22f, side, 0}), rad = norm(across(p - whorl, n), {-1, 0, 0}); V3 v = mix(front ? V3{.04f, 0, -1} : V3{-.50f, 0, -.86f}, mix(over, rad, back), t); // unter dem Oberkopf hinter die Ohren und den Ruecken hinunter, nur die vorderen Straehnen fallen vor dem Ohr
		const float sh = smooth(chinZ + .01f * k, chinZ - .05f * k, p.z); if (sh > 0) { const float fore = front ? 1.f : smooth(ridge, ridge + .016f * k, p.x); v = mix(v, V3{mix(-.7f, .28f, fore), in * .15f, -.8f}, sh); } return norm(v, {0, 0, -1}); }; // auf der Schulter nie seitwaerts hinaus: was vor dem Schulterkamm landet, faellt nach vorn, der Rest den Ruecken hinunter
	l.way.fall = 18; l.way.grip = 45; l.way.rise = .6f; l.way.hug = .3f; l.way.wave = .003f; l.way.wlen = .12f;
	l.band.w = .027f; l.band.bulge = .17f; l.band.root = .4f; l.band.full = .08f; l.band.thin = .72f; l.band.tip = .30f;
	lay(c, l, 31);
	std::vector<V3> part; for (int i = 0; i < 26; ++i) { const float a = mix(.70f, 2.25f, (float(i) + .5f) / 26), sd = i & 1 ? 1.f : -1.f; const V3 d = norm(V3{std::cos(a), sd * .055f + y0 / (.09f * k), std::sin(a)}); if (h.edge(d) > .004f * k) part.push_back(d); } // dichte Reihe beidseits des Scheitels: dort sieht man auf den Ansatz
	Lay q = l; q.split = .25f; q.fluff = .3f; q.top = [&](V3, V3) { return 1.f; }; q.len = [&](V3, V3) { return .47f; }; q.band.w = .022f; lay(c, q, 32, &part);
	front = true; std::vector<V3> lock; for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i < 3; ++i) { const float a = .86f + .13f * float(i); const V3 d = norm(V3{std::cos(a), float(sd) * .10f, std::sin(a)}); if (h.edge(d) > .003f * k) lock.push_back(d); }
	Lay f = l; f.split = .6f; f.len = [&](V3, V3) { return .34f; }; f.top = [&](V3, V3) { return 1.f; }; f.band.w = .019f; lay(c, f, 33, &lock);
}
void gather(Coat& c, V3 G, uint32_t seed) { // alles Haar straff zu einem Punkt gekaemmt
	const Head& h = c.h; const float k = h.k; std::vector<V3> roots = c.brim(.0135f, -kPi, kPi, .004f, seed); const size_t rim = roots.size(); for (const V3& d : c.scalp(.025f, .012f, seed + 1)) roots.push_back(d);
	for (size_t i = 0; i < roots.size(); ++i) {
		const V3 d = roots[i], p = h.point(d); const float far = dist(p, G) / k; if (far < .022f) continue;
		Way w; w.goal = G; w.stop = .013f; w.len = far * 1.7f + .02f; w.lift = .002f + .004f * sat(far / .2f) + c.pm(.0008f); w.rise = .25f; w.hug = .7f; w.grip = 90; w.ramp = .02f;
		Band b; b.w = (i < rim ? .019f : .024f) * c.r(.85f, 1.15f); b.bulge = .14f; b.root = .45f; b.full = .12f; b.thin = .8f; b.tip = .7f; b.seg = std::clamp(int(far / .015f), 4, 16); b.shade = mix(.84f, 1.f, sat(far / .2f)) * c.r(.95f, 1.f);
		c.lock(grow(h, d, w, toward(G)), b, i < rim ? .3f : .1f);
	}
}
void zopf(Coat& c) { // straff nach hinten, ein langer geflochtener Zopf den Ruecken hinunter
	const Head& h = c.h; const float k = h.k; const V3 gd = polar(kPi, -.55f), G = h.point(gd, .005f * k); gather(c, G, 41);
	std::vector<V3> q{G + V3{.004f, 0, .004f} * k, G + V3{-.016f, 0, -.014f} * k}; const float neck = h.f.bone(BodyBone::Neck).p.z; for (int i = 0; i < 6; ++i) { const float z = G.z - (.045f + .070f * float(i)) * k; q.push_back(h.behind(z, 0, (z < neck ? .034f : .024f) * k)); }
	const Path w = arc(q, &h, 8); c.braid(w, .037f, .037f, 1, .03f, .88f, .62f); V3 a, b, n; w.at(.07f, a, n); w.at(.11f, b, n); c.tie(a, norm(b - a), .0185f, .014f, 1);
	w.at(.875f, a, n); w.at(.905f, b, n); c.tie(a, norm(b - a), .0125f, .016f, 1); c.tuft(b, norm(b - a), n, .075f, .017f, 8, 1);
}
void knoten(Coat& c) { // alles hinauf zu einem Knoten auf dem Oberkopf
	const Head& h = c.h; const float k = h.k; const V3 gd = polar(kPi, 1.0f), G = h.point(gd, .004f * k), up = h.normal(gd), e1 = norm(across({1, 0, 0}, up)), e2 = cross(up, e1); gather(c, G, 43);
	Path w; const int N = 44; for (int i = 0; i <= N; ++i) { const float t = float(i) / float(N), a = t * 2.4f * kTau, e = mix(-.25f, 1.5f, t), r = .030f * k * std::cos(e) + .004f * k, z = .024f * k * std::sin(e); const V3 o = e1 * std::cos(a) + e2 * std::sin(a); w.p.push_back(G + up * (.024f * k + z) + o * r); w.n.push_back(norm(o * std::cos(e) + up * std::sin(e))); } // um eine Kugel gewickelt
	Band b; b.w = .030f; b.depth = .8f; b.root = .85f; b.full = .1f; b.thin = .9f; b.tip = .6f; b.look = 6; b.seg = N; b.cross = 8; b.blend = .15f; b.keep = 2; b.group = 1; c.tube(w, b);
	c.tie(G + up * (.006f * k), up, .0235f, .010f, 1);
}

// ------------------------------------------------------------------ Baerte: Wurzeln auf der Haut, jede Straehne haengt an den Knochen ihrer Wurzel (Kiefer, Lippe)
void hair(Coat& c, const Root& r, V3 dir, float len, float lift, float fall, const Band& b, float split, int steps = 4) { SkinVertex hold; spotWeights(r.s, hold); c.hold = hold; c.lock(sprout(c.h, r, dir, len, lift, fall, steps), b, split); c.hold = SkinVertex{}; c.hold.b[0] = uint8_t(BodyBone::Head); }
void schnauz(Coat& c, float size) {
	const Head& h = c.h; const BodyFit& f = h.f; const float k = h.k, z0 = f.mouth.z + .0075f * k, z1 = f.nose.z - .0105f * k, half = .027f * k; const BodySkin& S = bodySkin();
	for (int row = 0; row < 3; ++row) for (int i = -7; i <= 7; ++i) {
		const float y = (float(i) + c.pm(.3f)) / 7.5f * half, z = mix(z0, z1, (float(row) + .5f + c.pm(.25f)) / 3); Root r; r.s = skinRay(f, {f.nose.x + .05f, y, z}, {-1, 0, 0}, .2f, zoneBit(Zone::Kopf)); if (!r.s.ok() || S.lip[r.s.a] * r.s.u + S.lip[r.s.b] * r.s.v + S.lip[r.s.c] * r.s.w > .3f) continue; r.p = r.s.p; r.n = r.s.n;
		const float sy = y >= 0 ? 1.f : -1.f, out = std::fabs(y) / half; Band b; b.w = .0064f * size; b.bulge = .28f; b.root = .6f; b.full = .2f; b.thin = .45f; b.tip = .15f; b.seg = 4; b.shade = .78f + .1f * float(row); b.group = 2;
		hair(c, r, norm(V3{.05f, sy * (.35f + .9f * out), -.75f + .3f * out}), (.013f + .012f * out) * size * c.r(.85f, 1.1f), .0020f + .0012f * float(row), 0, b, .4f);
	}
}
void vollbart(Coat& c, float len) { // Wangen, Kinn, Oberlippe
	const Head& h = c.h; const BodyFit& f = h.f; const float k = h.k; const BodySkin& S = bodySkin();
	for (const Root& r : c.skinRoots(S.beard, .0106f, 77)) {
		const float up = (r.p.z - f.chin.z) / k, side = std::fabs(r.p.y) / k, sy = r.p.y >= 0 ? 1.f : -1.f; const bool lip = r.p.z > f.mouth.z + .004f * k && side < .032f && r.p.x > f.mouth.x - .022f * k;
		Band b; b.w = .0125f; b.bulge = .24f; b.root = .6f; b.full = .2f; b.thin = .4f; b.tip = .15f; b.seg = 4; b.group = 2; b.shade = mix(.72f, .95f, sat(up / .06f)) * c.r(.9f, 1.f);
		if (lip) { const float out = side / .027f; b.w = .0068f; hair(c, r, norm(V3{.05f, sy * (.35f + .9f * out), -.75f + .3f * out}), (.013f + .011f * out) * c.r(.85f, 1.1f), .0022f, 0, b, .4f); continue; }
		const float L = mix(.026f, .012f, smooth(.0f, .065f, up)) * len * c.r(.8f, 1.1f); hair(c, r, norm(V3{.30f * smooth(.035f, .0f, side), sy * .10f, -1}), L, .0025f + .0035f * sat(up / .06f), 5, b, .3f, L > .03f ? 6 : 4);
	}
}
} // namespace

void style(Coat& c, int id, bool /*helm*/) {
	c.cap = id >= 2;
	switch (id) { case 2: kurz(c); break; case 3: scheitel(c); break; case 6: locken(c); break; case 8: knoten(c); break; case 10: zopf(c); break; case 13: offen(c); break; default: break; }
}
void beard(Coat& c, int id) { switch (id) { case 2: schnauz(c, 1); break; case 4: vollbart(c, 1); break; default: break; } }
void brows(Coat&, int) {}
} // namespace aether::hair
