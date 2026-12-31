// Frisuren, Baerte und Brauen: jede Frisur ist eine Kaemmrichtung, eine Laenge je Stelle und die Form ihrer Straehnen.
// Laengen gelten fuer einen Kopf von 21.5 cm, Head::k rechnet um. Richtungen: polar(Winkel um den Kopf, 0 vorn; Hoehenwinkel).
#include "BodyData.h"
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
int hang(Coat& c, const Path& w, int group, float fromZ, float stiff, float air = 1, float mass = 1, float seg = .055f) { // Kette entlang eines Wegs, ab der Hoehe fromZ bis zur Spitze
	const size_t n = w.p.size(); if (n < 3) return -1; size_t i0 = 0; while (i0 + 1 < n && w.p[i0].z > fromZ) ++i0; const float u0 = float(i0) / float(n - 1), L = w.length() * (1 - u0); if (L < .035f * c.k) return -1; return c.chain(w, u0, 1, std::clamp(int(L / (seg * c.k) + .5f), 2, 7), group, stiff, air, mass);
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
using Pick = std::function<bool(V3 d, V3 p)>;
Flow drape(const Head& h, float y0, const bool* front) { // Mittelscheitel: ueber den Oberkopf zur Seite, hinter die Ohren und den Ruecken hinunter; *front: faellt vor dem Ohr
	const float k = h.k, chinZ = h.f.chin.z, ridge = h.f.bone(BodyBone::UpperArmL).p.x; const V3 whorl = h.point(polar(kPi, .85f));
	return [=, &h](V3 p, V3 n, float) { const bool fr = front && *front; const float t = smooth(.030f * k, .060f * k, p.z - h.c.z), side = p.y > y0 ? 1.f : -1.f, back = smooth(whorl.x + .035f * k, whorl.x - .01f * k, p.x), in = p.y > 0 ? -1.f : 1.f;
		const V3 over = norm(V3{fr ? .05f : -.22f, side, 0}), rad = norm(across(p - whorl, n), {-1, 0, 0}); V3 v = mix(fr ? V3{.04f, 0, -1} : V3{-.30f, 0, -.95f}, mix(over, rad, back), t);
		const float sh = smooth(chinZ + .01f * k, chinZ - .05f * k, p.z); if (sh > 0) { const float fore = fr ? 1.f : smooth(ridge, ridge + .016f * k, p.x); v = mix(v, V3{mix(-.55f, .28f, fore), in * .22f * smooth(.055f * k, .10f * k, std::fabs(p.y)), -.84f}, sh); }
		if (fr || p.x > h.c.x + .03f * k) { const float low = smooth(h.c.z + .068f * k, h.c.z + .035f * k, p.z) * smooth(h.c.x + .005f * k, h.c.x + .03f * k, p.x), wo = mix(.082f, .074f, smooth(chinZ + .05f * k, chinZ, p.z)) * k; v.y += low * side * clampf((wo - std::fabs(p.y)) / (.022f * k), p.z < chinZ + .02f * k ? -.18f : 0.f, 2.2f); } return norm(v, {0, 0, -1}); }; // vorn bleiben Gesicht und Hals frei: die Straehnen fallen neben ihm ueber das Schluesselbein
		// auf der Schulter nie seitwaerts hinaus: was vor dem Schulterkamm landet, faellt nach vorn, der Rest den Ruecken hinunter
}
void lang(Coat& c, float len0, float len1, bool locks, const Pick& only = {}, float blunt = .30f, float weit = 1 /* lichter, dafuer breitere Straehnen */) { // Mittelscheitel, offen: lang ueber Schultern und Ruecken oder als Bob bis zum Kinn
	const Head& h = c.h; const float k = h.k, y0 = .004f * k, chinZ = h.f.chin.z; const bool bob = len1 < .25f; bool front = bob; // der Bob faellt vor den Ohren und rahmt das Gesicht
	Lay l; l.gap = (bob ? .0202f : .0190f) * weit; l.split = bob ? .15f : .08f; l.fluff = .12f; l.seglen = bob ? .018f : .034f; l.lift0 = .005f; l.lift1 = bob ? .012f : .016f;
	l.len = [&](V3 d, V3 p) { if (only && !only(d, p)) return 0.f; return bob ? clampf(.045f + 1.22f * (p.z - chinZ) / k + .03f * smooth(.03f * k, .06f * k, p.z - h.c.z) + .035f * smooth(-.3f, -.75f, d.x), len0, len1) : mix(len0, len1, smooth(-.2f, .8f, d.z)); };
	l.top = [&](V3 d, V3 p) { return smooth(-.3f, .9f, d.z) * mix(.3f, 1.f, smooth(.008f * k, .050f * k, std::fabs(p.y - y0))); };
	l.flow = drape(h, y0, &front); if (!bob) l.tune = [&](V3 d, V3, float, Way&, Band&) { front = locks && std::fabs(std::atan2(d.y, d.x)) < 1.30f && c.rng.f() < .5f; }; // vorn faellt die Haelfte vor die Schulter
	l.way.fall = 18; l.way.grip = 45; l.way.rise = .6f; l.way.hug = .07f; l.way.wave = .003f; l.way.wlen = .12f;
	l.band.w = (bob ? .020f : .0225f) * weit; l.band.bulge = .17f; l.band.root = .4f; l.band.full = .08f; l.band.thin = .72f; l.band.tip = blunt;
	if (only) l.fluff = 0, l.lift1 = .008f; // unter gebundenem Deckhaar liegt der Rest an, sonst stehen Schlaufen ueber den Ohren ab
	lay(c, l, 31);
	std::vector<V3> part; for (int i = 0; i < 26; ++i) { const float a = mix(.70f, 2.25f, (float(i) + .5f) / 26), sd = i & 1 ? 1.f : -1.f; const V3 d = norm(V3{std::cos(a), sd * .055f + y0 / (.09f * k), std::sin(a)}); if (h.edge(d) > .004f * k) part.push_back(d); } // dichte Reihe beidseits des Scheitels: dort sieht man auf den Ansatz
	Lay q = l; q.split = .25f; q.fluff = only ? 0.f : .3f; q.way.rise = .3f; q.lift1 = .0085f; q.top = [&](V3, V3) { return 1.f; }; q.len = [&](V3 d, V3 p) { return l.len(d, p) > 0 ? (bob ? std::min(len1, l.len(d, p) + .01f) : len1 - .03f) : 0.f; }; q.band.w = bob ? .018f : .019f; lay(c, q, 32, &part);
	{ std::vector<V3> wh; const V3 wd = polar(kPi, .85f), e1 = norm(across({0, 1, 0}, wd)), e2 = cross(wd, e1); for (int i = 0; i < 9; ++i) { const float a = kTau * (float(i) + .5f) / 9; wh.push_back(norm(wd + (e1 * std::cos(a) + e2 * std::sin(a)) * .09f)); } Lay v = q; v.split = 0; v.fluff = 0; v.band.root = 1; v.band.w = .026f; lay(c, v, 34, &wh); } // der Wirbel am Hinterkopf: breite Ansaetze decken seine Mitte
	{ int prev = -1; const float az[7] = {kPi, kPi - .55f, kPi + .55f, kPi - 1.1f, kPi + 1.1f, 1.80f, -1.80f}; for (int i = 0; i < 7; ++i) { V3 d = polar(az[i], i < 5 ? -.20f : .25f); for (int t = 0; t < 8 && h.edge(d) < .006f * k; ++t) d = norm(d + V3{0, 0, .12f}); front = bob; Way w = l.way; w.len = l.len(d, h.point(d)); if (w.len <= 0) continue; w.lift = .008f; const bool keep = front; if (i >= 5) front = bob; // Ketten: Ruecken, Seiten
		const int id = hang(c, grow(h, d, w, l.flow), 0, (i < 5 ? h.f.nape.z : h.f.chin.z + .035f * k), bob ? .45f : .16f, 1, 1, bob ? .045f : .058f); front = keep; if (id >= 0 && prev >= 0 && i < 5) c.rope[size_t(prev)].next = id; if (id >= 0 && i < 5) prev = id; } }
	if (!locks) return;
	front = true; std::vector<V3> lock; for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i < 3; ++i) { const float a = .86f + .13f * float(i); const V3 d = norm(V3{std::cos(a), float(sd) * .10f, std::sin(a)}); if (h.edge(d) > .003f * k) lock.push_back(d); }
	Lay f = l; f.tune = nullptr; f.split = .6f; f.len = [&](V3, V3) { return bob ? len1 * .9f : len1 * .68f; }; f.top = [&](V3, V3) { return 1.f; }; f.band.w = .019f; lay(c, f, 33, &lock);
	for (size_t i = 1; i < lock.size(); i += 3) { Way w = f.way; w.len = f.len(lock[i], {}); w.lift = .008f; hang(c, grow(h, lock[i], w, f.flow), 0, h.f.chin.z + .045f * k, .22f, 1, .8f); } // je Seite eine Kette fuer die vorderen Straehnen
}
void comb(Coat& c, const std::function<V3(V3 p)>& goal, uint32_t seed, const Pick& only = {}, float skip = .022f, float thin = 1, float loft = 0) { // alles Haar zu einem Ziel gekaemmt, loft: so weit bauscht es sich dazwischen
	const Head& h = c.h; const float k = h.k; std::vector<V3> roots = c.brim(.0135f * thin, -kPi, kPi, .004f, seed); const size_t rim = roots.size(); for (const V3& d : c.scalp(.025f * thin, .012f, seed + 1)) roots.push_back(d);
	for (size_t i = 0; i < roots.size(); ++i) {
		const V3 d = roots[i], p = h.point(d); if (only && !only(d, p)) continue; const V3 G = goal(p); const float far = dist(p, G) / k; if (far < skip) continue;
		Way w; w.goal = G; w.stop = .013f; w.len = far * 1.7f + .02f; w.lift = .002f + .004f * sat(far / .2f) + c.pm(.0008f) + loft * smooth(.03f, .13f, far) * smooth(-.35f, .45f, d.z) * c.r(.75f, 1.1f); w.rise = .25f + 18 * loft; if (loft > 0) w.ends = .35f; w.hug = .7f; w.grip = 90; w.ramp = .02f;
		Band b; b.w = (i < rim ? .019f : .024f) * c.r(.85f, 1.15f); b.bulge = .14f; b.root = .45f; b.full = .12f; b.thin = .8f; b.tip = .7f; b.seg = std::clamp(int(far / .015f), 4, 16); b.shade = mix(.84f, 1.f, sat(far / .2f)) * c.r(.95f, 1.f);
		c.lock(grow(h, d, w, toward(G)), b, i < rim ? .3f : .1f);
	}
}
void gather(Coat& c, V3 G, uint32_t seed, const Pick& only = {}, float thin = 1, float loft = 0) { comb(c, [G](V3) { return G; }, seed, only, .022f, thin, loft); }
V3 freeOf(const Head& h, V3 p, float gap) { for (int i = 0; i < 6; ++i) { V3 n; float d = h.body(p, n); if (d < gap) p += n * (gap - d); d = h.clear(p, n, true); if (d < gap) p += n * (gap - d); } return p; } // schiebt einen Punkt aus Kopf, Hals und Rumpf
void tail(Coat& c, const std::vector<V3>& pts, int n, float spread, float wide, int group, float open = 1.6f) { // loser Schweif entlang einer Kurve
	const Path mid = arc(pts, &c.h, 6); const size_t m = mid.p.size(); if (m < 2) return;
	for (int i = 0; i < n; ++i) { const float a = kTau * (float(i) + c.r(-.3f, .3f)) / float(n), q = std::sqrt(c.rng.f()), cut = c.r(.84f, 1.f); Path s = mid;
		for (size_t j = 0; j < m; ++j) { const float u = float(j) / float(m - 1); const V3 T = norm(mid.p[std::min(j + 1, m - 1)] - mid.p[j ? j - 1 : 0]), B = norm(cross(mid.n[j], T), {0, 1, 0}), o = mid.n[j] * (.8f * std::fabs(std::cos(a))) + B * std::sin(a); s.p[j] += o * (spread * c.k * q * mix(.45f, open, std::sin(std::min(1.f, u * 1.6f) * kPi * .5f) * (1 - .35f * u * u))); s.n[j] = norm(o + mid.n[j] * .6f); }
		Band b; b.w = wide * c.r(.8f, 1.2f); b.bulge = .2f; b.root = .5f; b.full = .15f; b.thin = .6f; b.tip = .12f; b.seg = std::clamp(int(mid.length() / (.022f * c.k)), 5, 16); b.group = group; b.keep = i % 3 == 0 ? 2.f : 0.f; b.shade = .8f + .2f * q; c.band(s.cut(0, cut), b); }
}
void zopf(Coat& c) { // straff nach hinten, ein langer geflochtener Zopf den Ruecken hinunter
	const Head& h = c.h; const float k = h.k; const V3 gd = polar(kPi, -.55f), G = h.point(gd, .005f * k); gather(c, G, 41);
	std::vector<V3> q{G + V3{.010f, 0, .004f} * k, G + V3{-.010f, 0, -.012f} * k}; const float neck = h.f.bone(BodyBone::Neck).p.z; for (int i = 0; i < 6; ++i) { const float z = G.z - (.045f + .070f * float(i)) * k; q.push_back(h.behind(z, 0, (z < neck ? .034f : .022f) * k)); }
	const Path w = arc(q, &h, 8); c.braid(w, .046f, .046f, 1, 0, .88f, .58f); V3 a, b, n; w.at(.045f, a, n); w.at(.085f, b, n); c.tie(a, norm(b - a), .0205f, .013f, 1);
	w.at(.875f, a, n); w.at(.905f, b, n); c.tie(a, norm(b - a), .0125f, .016f, 1); c.tuft(a, norm(b - a), n, .095f, .015f, 10, 1);
	c.chain(w, .09f, 1, 6, 1, .30f, .6f, 1.8f);
}
void knoten(Coat& c) { // alles hinauf zu einem Knoten auf dem Oberkopf
	const Head& h = c.h; const float k = h.k; const V3 gd = polar(kPi, 1.0f), G = h.point(gd, .004f * k), up = h.normal(gd), e1 = norm(across({1, 0, 0}, up)), e2 = cross(up, e1); gather(c, G, 43);
	for (int s = 0; s < 5; ++s) { Path w; const int N = 30; const float a0 = kTau * float(s) / 5, tilt = .35f + .22f * float(s % 3); const V3 ax = norm(up + (e1 * std::cos(a0) + e2 * std::sin(a0)) * tilt), u1 = norm(across(e1, ax)), u2 = cross(ax, u1); // fuenf Straenge, jeder um eine andere Achse gewickelt: ein gedrehter Knoten, kein Ball
		for (int i = 0; i <= N; ++i) { const float t = float(i) / float(N), a = a0 + t * 1.25f * kTau, e = mix(-.75f, 1.05f, t) + .12f * std::sin(a * 2), r = (.0265f + .0035f * float(s % 2)) * k; const V3 o = (u1 * std::cos(a) + u2 * std::sin(a)) * std::cos(e) + ax * std::sin(e); w.p.push_back(G + up * (.025f * k) + o * r); w.n.push_back(o); }
		Band b; b.w = .021f; b.depth = .62f; b.root = .6f; b.full = .15f; b.thin = .75f; b.tip = .35f; b.look = 6; b.seg = N; b.cross = 6; b.blend = .12f; b.keep = 2; b.group = 1; b.shade = c.r(.86f, 1.f); c.tube(w, b); if (s % 2) c.fluff(w, 1, .006f); }
	for (const V3& d : c.brim(.042f, 1.0f, kTau - 1.0f, .003f, 47)) { Way w; w.len = c.r(.025f, .05f); w.lift = .004f; w.rise = .7f; w.fall = 14; c.fluff(grow(h, d, w, [](V3 p, V3, float) { return norm(V3{-.35f, p.y * 2, -1}); }), 0, .010f); } // feine lose Haare am Ansatz
	c.tie(G + up * (.006f * k), up, .0235f, .010f, 1);
}

void undercut(Coat& c) { // Seiten und Nacken geschoren, das lange Deckhaar nach hinten und zur Seite gelegt
	const Head& h = c.h; const float k = h.k; c.capKeep = [&h, k](V3 p) { return smooth(.036f * k, .050f * k, p.z - h.c.z); };
	Lay l; l.gap = .0108f; l.split = .5f; l.fluff = .15f; l.seglen = .014f; l.lift0 = .005f; l.lift1 = .016f;
	l.len = [&](V3, V3 p) { return p.z - h.c.z > .046f * k ? mix(.085f, .125f, smooth(-.02f * k, .06f * k, p.x - h.c.x)) : 0.f; };
	l.top = [&](V3 d, V3) { return smooth(.5f, 1.f, d.z); };
	l.flow = [&](V3 p, V3, float) { const float front = smooth(.0f, .07f * k, p.x - h.c.x); return norm(V3{-.85f, .34f + .25f * front, -.12f}); };
	l.tune = [&](V3 d, V3, float, Way& w, Band&) { w.rise = mix(.5f, 1.25f, smooth(.2f, .7f, d.x)); };
	l.way.fall = 9; l.way.hug = .3f; l.way.ends = 1.3f; l.way.grip = 45; l.way.wave = .002f; l.way.wlen = .08f;
	l.band.w = .0150f; l.band.bulge = .2f; l.band.root = .5f; l.band.full = .2f; l.band.thin = .6f; l.band.tip = .35f;
	lay(c, l, 51);
}
void wuschel(Coat& c) { // zerzaust: Bueschel in wechselnde Richtungen, die Spitzen stehen ab
	const Head& h = c.h; const float k = h.k; const V3 src = h.point(polar(kPi - .3f, 1.05f));
	Lay l; l.gap = .0147f; l.split = .4f; l.fluff = .35f; l.seglen = .012f; l.lift0 = .005f; l.lift1 = .016f;
	l.len = [&](V3 d, V3) { return mix(.042f, .085f, smooth(-.3f, .7f, d.z)); };
	l.top = [&](V3 d, V3) { return smooth(-.3f, .9f, d.z); };
	l.flow = [&](V3 p, V3 n, float) { const V3 v = norm(across(p - src, n), {-1, 0, 0}), q = p * (1 / k); const float a = 1.25f * std::sin(q.x * 47 + q.z * 31 + 1.7f * std::sin(q.y * 53)); return norm(v * std::cos(a) + cross(n, v) * std::sin(a), v); };
	l.tune = [&](V3, V3, float, Way& w, Band& b) { w.rise = c.r(.6f, 1.3f); w.ends = c.r(1.4f, 2.6f); b.roll = c.pm(.35f); };
	l.way.fall = 6; l.way.hug = .2f; l.way.grip = 55; l.way.wave = .0035f; l.way.wlen = .05f;
	l.band.w = .0135f; l.band.bulge = .24f; l.band.root = .55f; l.band.full = .2f; l.band.thin = .55f; l.band.tip = .22f;
	lay(c, l, 53);
}
void krause(Coat& c) { // enge Locken als runde Wolke
	const Head& h = c.h; const V3 src = h.c + V3{0, 0, -.02f} * h.k;
	Lay l; l.gap = .0168f; l.split = .2f; l.fluff = .25f; l.seglen = .0074f; l.lift0 = .004f; l.lift1 = .014f;
	l.len = [&](V3 d, V3) { return mix(.046f, .064f, smooth(-.4f, .5f, d.z)); };
	l.top = [&](V3 d, V3) { return smooth(-.3f, .9f, d.z); };
	l.flow = [&](V3 p, V3 n, float) { const V3 q = p * (1 / h.k), v = norm(across(p - src, n), {-1, 0, 0}); const float a = 2.4f * std::sin(q.x * 61 + q.z * 43 + 1.9f * std::sin(q.y * 57)); return norm(v * std::cos(a) + cross(n, v) * std::sin(a), v); };
	l.tune = [&](V3, V3, float, Way& w, Band& b) { w.clen = c.r(.0150f, .0200f); w.curl = c.r(.0058f, .0076f); w.rise = c.r(.5f, 1.1f); b.roll = c.pm(.8f); };
	l.way.curl0 = .9f; l.way.fall = 1; l.way.hug = .1f; l.way.ends = 2.1f; l.way.grip = 40;
	l.band.w = .0175f; l.band.bulge = .3f; l.band.root = .7f; l.band.full = .15f; l.band.thin = .7f; l.band.tip = .4f;
	lay(c, l, 59);
}
void kapuze(Coat& c) { // flach anliegend, wie unter Helm und Kapuze: nichts steht ab, im Nacken kurz
	const Head& h = c.h; const float k = h.k; const V3 src = h.point(polar(0, 1.15f));
	Lay l; l.gap = .0128f; l.split = .35f; l.seglen = .014f; l.lift0 = .0018f; l.lift1 = .0034f;
	l.len = [&](V3 d, V3) { return mix(.034f, .074f, smooth(-.3f, .7f, d.z)); };
	l.top = [&](V3 d, V3) { return smooth(-.3f, .9f, d.z); };
	l.flow = [&](V3 p, V3 n, float) { return norm(mix(norm(across(p - src, n), {-1, 0, 0}), V3{-.5f, 0, -.86f}, smooth(.05f * k, .0f, p.z - h.c.z)), {0, 0, -1}); };
	l.way.rise = .1f; l.way.fall = 6; l.way.hug = .9f; l.way.ends = 1; l.way.grip = 80; l.way.ramp = .012f;
	l.band.w = .0155f; l.band.bulge = .12f; l.band.root = .55f; l.band.full = .2f; l.band.thin = .6f; l.band.tip = .4f;
	lay(c, l, 61);
}
void irokese(Coat& c) { // ein stehender Kamm von der Stirn bis in den Nacken, die Seiten geschoren
	const Head& h = c.h; const float k = h.k; c.capKeep = [k](V3 p) { return smooth(.034f * k, .020f * k, std::fabs(p.y)); };
	for (int i = 0; i < 60; ++i) for (int j = -2; j <= 2; ++j) {
		const float a = mix(.55f, 3.75f, (float(i) + c.r(.2f, .8f)) / 60), y = (float(j) + c.pm(.35f)) * .085f; const V3 d = norm(V3{std::cos(a), y, std::sin(a)}); if (h.edge(d) < .003f * k) continue;
		const V3 n = h.normal(d), p0 = h.point(d) - n * (.0016f * k), up = norm(n + V3{-.22f, y * 1.2f, .25f} + V3{c.pm(.12f), c.pm(.10f), 0}); const float L = mix(.060f, .105f, std::sin(sat((a - .55f) / 3.2f) * kPi)) * (1 - .16f * std::fabs(float(j))) * c.r(.85f, 1.1f) * k;
		Path w; const V3 side = norm(across(V3{0, j >= 0 ? 1.f : -1.f, 0}, up), {0, 1, 0}), fore = norm(across(V3{1, 0, 0}, up), {1, 0, 0}), flat = norm(side + fore * c.pm(.9f), side); for (int e = 0; e <= 5; ++e) { const float u = float(e) / 5; w.p.push_back(p0 + up * (L * u) + V3{-.16f, 0, -.05f} * (L * u * u)); w.n.push_back(flat); }
		Band b; b.w = .0125f * c.r(.8f, 1.2f); b.bulge = .2f; b.root = .65f; b.full = .25f; b.thin = .5f; b.tip = .10f; b.seg = 5; b.blend = .2f; b.shade = (.80f + .2f * std::fabs(float(j)) / 2) * c.r(.92f, 1.f); c.lock(w, b, .45f); if (c.rng.f() < .12f) c.fluff(w, 0, .008f);
	}
}
void kranz(Coat& c) { // das Haar zu einem geflochtenen Kranz um den Kopf gelegt
	const Head& h = c.h; const float k = h.k; const int N = 72; Path ring; std::vector<V3> on;
	for (int i = 0; i <= N; ++i) { const float a = kTau * float(i) / float(N), e = mix(.98f, .22f, std::pow(.5f - .5f * std::cos(a), .8f)); const V3 d = polar(a, e); ring.p.push_back(h.point(d, .0125f * k)); ring.n.push_back(h.normal(d)); on.push_back(h.point(d, .004f * k)); }
	comb(c, [&](V3 p) { V3 best = on[0]; float bd = 1e9f; for (const V3& q : on) { const float dq = dist(p, q); if (dq < bd) { bd = dq; best = q; } } return best; }, 67, {}, .012f);
	c.braid(ring, .031f, .033f, 1, 0, 1, 1);
}
void zoepfe(Coat& c) { // Mittelscheitel, zwei geflochtene Zoepfe fallen vorn ueber die Schultern
	const Head& h = c.h; const float k = h.k; const BodyFit& f = h.f;
	for (int sd = -1; sd <= 1; sd += 2) { const float s = float(sd); const V3 G = h.point(polar(s * 2.25f, -.42f), .005f * k); gather(c, G, sd < 0 ? 71u : 73u, [s](V3, V3 p) { return p.y * s >= 0; }, 1.17f);
		for (int i = 0; i < 17; ++i) { const float a = mix(.75f, 3.75f, (float(i) + .5f) / 17); const V3 d = norm(V3{std::cos(a), s * .035f, std::sin(a)}); if (h.edge(d) < .004f * k) continue; const V3 p = h.point(d); const float far = dist(p, G) / k; // Reihe am Scheitel bis in den Nacken, sonst bleibt dort die blosse Kappe stehen
			Way w; w.goal = G; w.stop = .013f; w.len = far * 1.7f + .02f; w.lift = .0052f; w.rise = .2f; w.hug = .7f; w.grip = 90; w.ramp = .005f; Band b; b.w = .029f * c.r(.9f, 1.1f); b.bulge = .14f; b.root = .75f; b.full = .1f; b.thin = .8f; b.tip = .6f; b.seg = std::clamp(int(far / .021f), 4, 10); b.shade = c.r(.93f, 1.f); c.lock(grow(h, d, w, toward(G)), b, 0); }
		std::vector<V3> q{G + V3{.004f, 0, .004f} * k, G + V3{.0f, s * .008f, -.020f} * k}; const float z0 = G.z - .040f * k, z1 = f.chin.z - .285f * k; for (int i = 0; i < 6; ++i) { const float u = float(i) / 5, z = mix(z0, z1, u); q.push_back(freeOf(h, {mix(G.x + .012f * k, h.c.x + .055f * k, smooth(0, .45f, u)), s * mix(.066f, .074f, u) * k, z}, .024f * k)); }
		const Path w = arc(q, &h, 8); c.braid(w, .030f, .040f, 1, .04f, .86f, .64f); V3 a, b, n; w.at(.07f, a, n); w.at(.11f, b, n); c.tie(a, norm(b - a), .0150f, .012f, 1); w.at(.875f, a, n); w.at(.905f, b, n); c.tie(a, norm(b - a), .0105f, .014f, 1); c.tuft(b, norm(b - a), n, .060f, .014f, 7, 1); c.chain(w, .10f, 1, 5, 1, .30f, .6f, 1.6f); }
}
void pony(Coat& c) { // Stirnfransen, der Rest zu einem hohen Schweif gebunden
	const Head& h = c.h; const float k = h.k; const V3 gd = polar(kPi, .32f), G = h.point(gd, .006f * k), out = h.normal(gd); gather(c, G, 79, {}, 1.24f, .013f);
	std::vector<V3> q{G, G + out * (.030f * k) + V3{0, 0, .008f} * k}; for (int i = 0; i < 5; ++i) { const float z = G.z - (.030f + .058f * float(i)) * k; q.push_back(h.behind(z, 0, (.050f - .005f * float(i)) * k)); } tail(c, q, 22, .025f, .024f, 1); c.tie(G + out * (.012f * k), out, .0165f, .012f, 1); c.chain(arc(q, &h, 6), .16f, 1, 5, 1, .30f, .9f, 1.2f);
	{ bool front = true; const Flow fl = drape(h, 0, &front); std::vector<V3> lose; for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i < 3; ++i) { V3 d = polar(float(sd) * (1.20f + .11f * float(i)), .42f - .07f * float(i)); for (int t = 0; t < 10 && h.edge(d) < .005f * k; ++t) d = norm(d + V3{-.03f, 0, .06f}); lose.push_back(d); } // lose Straehnen vor den Ohren
		Lay s; s.split = .5f; s.fluff = .5f; s.seglen = .014f; s.lift0 = .008f; s.lift1 = .012f; s.len = [&](V3, V3) { return c.r(.095f, .155f); }; s.top = [&](V3, V3) { return 1.f; }; s.flow = fl; s.way.fall = 16; s.way.grip = 45; s.way.rise = .6f; s.way.hug = .15f; s.way.wave = .0045f; s.way.wlen = .085f; s.band.w = .0125f; s.band.bulge = .22f; s.band.root = .5f; s.band.full = .1f; s.band.thin = .7f; s.band.tip = .15f; lay(c, s, 85, &lose); }
	std::vector<V3> roots = c.brim(.0300f, -1.05f, 1.05f, .007f, 81); for (const V3& d : c.brim(.0400f, -.95f, .95f, .020f, 82)) roots.push_back(d); // brim setzt dichter, als der Abstand sagt (die Linie zittert)
	Lay l; l.split = .3f; l.fluff = .15f; l.seglen = .012f; l.lift0 = .0045f; l.lift1 = .0075f; l.len = [&](V3 d, V3 p) { return clampf((p.z - h.f.brow.z) / k * 1.05f - .004f + .012f * std::fabs(d.y), .022f, .062f); }; l.top = [&](V3, V3) { return c.rng.f(); };
	l.flow = [&](V3 p, V3, float) { return norm(V3{.55f, p.y / k * 1.6f, -1}); }; l.way.rise = .5f; l.way.fall = 10; l.way.hug = .5f; l.way.grip = 70; l.way.ends = .8f; l.way.ramp = .016f;
	l.band.w = .0120f; l.band.bulge = .22f; l.band.root = .55f; l.band.full = .25f; l.band.thin = .6f; l.band.tip = .3f; lay(c, l, 83, &roots);
}
void halb(Coat& c) { // das Deckhaar am Hinterkopf zusammengebunden, darunter offen und lang
	const Head& h = c.h; const float k = h.k; auto topOf = [&h, k](V3, V3 p) { return p.z - h.c.z > .034f * k; }; lang(c, .31f, .46f, false, [&](V3 d, V3 p) { return !topOf(d, p); });
	const V3 gd = polar(kPi, .50f), G = h.point(gd, .007f * k), out = h.normal(gd); gather(c, G, 87, topOf);
	std::vector<V3> q{G, G + out * (.020f * k)}; for (int i = 0; i < 4; ++i) { const float z = G.z - (.030f + .050f * float(i)) * k; q.push_back(h.behind(z, 0, (.036f - .004f * float(i)) * k)); } tail(c, q, 15, .016f, .019f, 1, 1.3f); c.tie(G + out * (.008f * k), out, .0125f, .010f, 1); c.chain(arc(q, &h, 6), .2f, 1, 3, 1, .35f, .9f, 1);
}
void dreads(Coat& c) { // verfilzte Straenge, schulterlang
	const Head& h = c.h; const float k = h.k; const Flow fl = drape(h, .004f * k, nullptr);
	std::vector<V3> roots; { const V3 wd = polar(kPi, .85f), e1 = norm(across({0, 1, 0}, wd)), e2 = cross(wd, e1); for (int i = 0; i < 6; ++i) { const float a = kTau * (float(i) + .5f) / 6; roots.push_back(norm(wd + (e1 * std::cos(a) + e2 * std::sin(a)) * .08f)); } for (int i = 0; i < 14; ++i) { const float a = mix(.72f, 2.1f, float(i) / 13); roots.push_back(norm(V3{std::cos(a), i & 1 ? .07f : -.04f, std::sin(a)})); } } // Wirbel und Scheitel dicht besetzt
	for (const V3& d : c.scalp(.0290f, .006f, 89)) { bool near = false; for (size_t i = 0; i < 20; ++i) near = near || dot(d, roots[i]) > .988f; if (!near) roots.push_back(d); }
	for (const V3& d : roots) { if (h.edge(d) < .004f * k) continue; Way w; w.len = mix(.20f, .34f, smooth(-.2f, .8f, d.z)) * c.r(.85f, 1.1f); w.lift = .0085f + c.pm(.0015f); w.fall = 18; w.grip = 45; w.rise = .7f; w.hug = .3f; w.wave = .004f; w.wlen = .09f; w.phase = c.r(0, kTau); w.step = .012f;
		Band b; b.w = .0118f * c.r(.85f, 1.15f); b.depth = 1; b.lump = .22f; b.root = .75f; b.full = .1f; b.thin = .85f; b.tip = .6f; b.look = 6; b.cross = 5; b.blend = .12f; b.closed = true; b.seg = std::clamp(int(w.len / .021f), 6, 18); b.shade = mix(.8f, 1.f, smooth(-.3f, .9f, d.z)); b.keep = c.rng.f() < .4f ? 2.f : 0.f; c.tube(grow(h, d, w, fl), b); }
	int prev = -1; const float az[7] = {kPi, kPi - .6f, kPi + .6f, kPi - 1.2f, kPi + 1.2f, 1.85f, -1.85f}; for (int i = 0; i < 7; ++i) { V3 d = polar(az[i], i < 5 ? -.15f : .3f); for (int t = 0; t < 8 && h.edge(d) < .006f * k; ++t) d = norm(d + V3{0, 0, .12f}); Way w; w.len = .30f; w.lift = .0085f; w.fall = 18; w.grip = 45; w.rise = .7f; w.hug = .3f; w.step = .012f;
		const int id = hang(c, grow(h, d, w, fl), 0, i < 5 ? h.f.nape.z : h.f.chin.z + .03f * k, .30f, .7f, 1.5f); if (id >= 0 && prev >= 0 && i < 5) c.rope[size_t(prev)].next = id; if (id >= 0 && i < 5) prev = id; }
}
void reihen(Coat& c) { // eng am Kopf geflochtene Reihen von der Stirn in den Nacken, die Enden haengen frei
	const Head& h = c.h; const float k = h.k; const V3 A = polar(0, .50f), U{-A.z, 0, A.x}; // Pole der Reihen: vorn ueber der Stirn, hinten im Nacken
	for (int i = -5; i <= 5; ++i) { const float phi = float(i) * .245f; std::vector<V3> q; V3 last; for (int j = 0; j <= 44; ++j) { const float t = mix(.20f, 2.95f, float(j) / 44); const V3 d = norm(A * std::cos(t) + (V3{0, std::sin(phi), 0} + U * std::cos(phi)) * std::sin(t)); if (h.edge(d) < .005f * k) { if (q.empty()) continue; break; } last = h.point(d, .0058f * k); q.push_back(last); }
		if (q.size() < 6) continue; const float y = last.y * .9f; q.push_back(h.behind(last.z - .034f * k, y, .016f * k)); c.wheat(arc(q, &h, 3), .0150f, .0125f, 1, .7f); }
}
// ------------------------------------------------------------------ Frisuren der Elfen, Orks und Zwerge
V3 drin(const Head& h, V3 d) { for (int t = 0; t < 12 && h.edge(d) < .005f * h.k; ++t) d = norm(d + V3{-.05f, 0, .05f}); return d; } // rueckt eine Wurzel hinter den Haaransatz
void schweif(Coat& c, V3 G, V3 out, float len, int n, float wide) { // schmaler Schweif am Hinterkopf, haengt ueber dem offenen Haar
	const Head& h = c.h; const float k = h.k; std::vector<V3> q{G, G + out * (.012f * k)}; for (int i = 0; i < 5; ++i) { const float z = G.z - (.025f + len * .22f * float(i)) * k; q.push_back(h.behind(z, 0, (.034f - .003f * float(i)) * k)); } tail(c, q, n, .008f, wide, 1, 1.2f); c.chain(arc(q, &h, 6), .2f, 1, 3, 1, .35f, .9f, 1);
}
void fluss(Coat& c) { // Elfen: lang und glatt hinter den Ohren, zwei feine Zoepfe laufen von den Schlaefen nach hinten zusammen
	const Head& h = c.h; const float k = h.k; const auto vorn = [&h, k](V3 d, V3 p) { return p.z - h.c.z > .040f * k || d.x > -.50f; }; lang(c, .36f, .57f, false, [&](V3 d, V3 p) { return !vorn(d, p); }, .16f, 1.12f); const V3 gd = polar(kPi, .46f), G = h.point(gd, .0026f * k), out = h.normal(gd); gather(c, G, 91, vorn); // Ohren bleiben frei
	for (int row = 0; row < 2; ++row) for (int sd = -1; sd <= 1; sd += 2) { std::vector<V3> q; const float e0 = row ? .92f : .62f; for (int i = 0; i <= 10; ++i) { const float t = float(i) / 10; q.push_back(h.point(drin(h, polar(float(sd) * mix(row ? .75f : 1.0f, kPi, t), mix(e0, .46f, t) - .12f * std::sin(t * kPi) * (row ? .2f : 1.f))), mix(.0025f, .0125f + .001f * float(row), smooth(0, .22f, t)) * k)); } c.wheat(arc(q, &h, 4), row ? .0100f : .0135f, row ? .0120f : .0130f, 1, .9f); }
	c.tie(G + out * (.0085f * k), out, .0115f, .010f, 1, true); schweif(c, G, out, .22f, 7, .013f);
}
void blaetter(Coat& c) { // Elfen: hochgesteckt, die Enden stehen als Kranz schmaler Blaetter ueber dem Knoten
	const Head& h = c.h; const float k = h.k; const V3 gd = polar(kPi, .78f), G = h.point(gd, .005f * k), up = h.normal(gd), e1 = norm(across({1, 0, 0}, up)), e2 = cross(up, e1); gather(c, G, 143, {}, 1.1f, .006f); c.tie(G + up * (.006f * k), up, .0195f, .012f, 1, true);
	for (int ring = 0; ring < 2; ++ring) for (int i = 0; i < 9; ++i) { const float a = kTau * (float(i) + .5f * float(ring)) / 9 + c.pm(.05f); const V3 r = e1 * std::cos(a) + e2 * std::sin(a); const float L = (ring ? .062f : .088f) * mix(.80f, 1.12f, .5f - .5f * std::cos(a)) * c.r(.93f, 1.07f) * k, out = ring ? .34f : .62f; Path w; // hinten laenger, vorn kuerzer
		for (int e = 0; e <= 8; ++e) { const float u = float(e) / 8; const V3 p = G + up * (.008f * k + L * (u - .22f * u * u)) + r * (.012f * k + L * out * std::pow(u, 1.5f)); w.p.push_back(p); w.n.push_back(norm(r * -1.f + up * (.35f + .5f * u))); }
		Band b; b.w = .021f * c.r(.9f, 1.1f); b.bulge = .24f; b.root = .35f; b.full = .45f; b.thin = .55f; b.tip = .03f; b.seg = 8; b.cross = 3; b.group = 1; b.keep = 2; b.blend = .2f; b.shade = c.r(.88f, 1.f); c.band(w, b); }
	bool front = true; const Flow fl = drape(h, 0, &front); std::vector<V3> lose; for (int sd = -1; sd <= 1; sd += 2) lose.push_back(drin(h, polar(float(sd) * 1.12f, .52f))); // je eine Straehne neben dem Gesicht
	Lay s; s.split = .7f; s.seglen = .014f; s.lift0 = .006f; s.lift1 = .009f; s.len = [&](V3, V3) { return c.r(.20f, .25f); }; s.top = [&](V3, V3) { return 1.f; }; s.flow = fl; s.way.fall = 16; s.way.grip = 45; s.way.rise = .5f; s.way.hug = .12f; s.way.wave = .003f; s.way.wlen = .11f; s.band.w = .0125f; s.band.bulge = .22f; s.band.root = .45f; s.band.full = .1f; s.band.thin = .7f; s.band.tip = .08f; lay(c, s, 145, &lose);
	for (const V3& d : lose) { Way w = s.way; w.len = .22f; w.lift = .008f; hang(c, grow(h, d, w, fl), 0, h.f.chin.z + .05f * k, .22f, 1, .8f); }
}
void strang(Coat& c) { // Orks: Seiten geschoren, oben ein dicker, mit Leder gewickelter Strang, der nach hinten faellt
	const Head& h = c.h; const float k = h.k; auto oben = [&h, k](V3, V3 p) { return p.z - h.c.z > .046f * k; }; c.capKeep = [&h, k](V3 p) { return smooth(.036f * k, .048f * k, p.z - h.c.z); };
	const V3 gd = polar(kPi, 1.12f), G = h.point(gd, .005f * k), up = h.normal(gd); gather(c, G, 151, oben, 1.f, .004f);
	std::vector<V3> q{G, G + up * (.030f * k), G + up * (.060f * k) + V3{-.022f, 0, 0} * k, G + up * (.066f * k) + V3{-.060f, 0, -.012f} * k}; for (int i = 0; i < 5; ++i) { const float z = G.z - (.030f + .062f * float(i)) * k; q.push_back(h.behind(z, 0, (.040f - .003f * float(i)) * k)); }
	const Path w = arc(q, &h, 8); c.braid(w, .046f, .040f, 1, .10f, .88f, .62f); V3 a, b, n; for (float u : {.035f, .070f, .105f, .36f, .62f, .87f}) { w.at(u, a, n); w.at(std::min(1.f, u + .03f), b, n); c.tie(a, norm(b - a), mix(.0225f, .0135f, u), u < .12f ? .013f : .012f, 1, u > .3f); } w.at(.87f, a, n); w.at(.90f, b, n); c.tuft(b, norm(b - a), n, .085f, .017f, 15, 1); c.chain(w, .30f, 1, 5, 1, .30f, .6f, 2.f);
	for (int sd = -1; sd <= 1; sd += 2) { std::vector<V3> z; const float s = float(sd); for (int i = 0; i <= 4; ++i) z.push_back(h.point(polar(s * mix(2.25f, 2.62f, float(i) / 4), mix(.86f, -.10f, float(i) / 4)), mix(.002f, .009f, smooth(0, .4f, float(i) / 4)) * k)); for (int i = 0; i < 4; ++i) z.push_back(h.behind(z[4].z - (.018f + .040f * float(i)) * k, s * .052f * k, .016f * k)); const Path y = arc(z, &h, 6); c.braid(y, .0150f, .0290f, 1, 0, .94f, .8f); y.at(.93f, a, n); y.at(.97f, b, n); c.tie(a, norm(b - a), .0085f, .011f, 1, true); } // zwei duenne Zoepfe hinter den Ohren
}
void maehne(Coat& c) { // Orks: ein breiter Kamm, der nach hinten faellt und als Maehne den Nacken hinunter waechst
	const Head& h = c.h; const float k = h.k; c.capKeep = [k](V3 p) { return smooth(.046f * k, .030f * k, std::fabs(p.y)); };
	for (int i = 0; i < 58; ++i) for (int j = -3; j <= 3; ++j) {
		const float t = (float(i) + c.r(.1f, .9f)) / 58, a = mix(.62f, 3.80f, t), y = (float(j) + c.pm(.4f)) * .090f; const V3 d = norm(V3{std::cos(a), y, std::sin(a)}); if (h.edge(d) < .003f * k) continue;
		const V3 n = h.normal(d), p0 = h.point(d) - n * (.0016f * k), up = norm(n + V3{-.45f, y * .8f, .12f} + V3{c.pm(.14f), c.pm(.12f), 0}); const float L = mix(.105f, .205f, smooth(.1f, .85f, t)) * (1 - .10f * std::fabs(float(j))) * c.r(.80f, 1.12f) * k;
		Path w; const V3 side = norm(across(V3{c.pm(.5f), j >= 0 ? 1.f : -1.f, 0}, up), {0, 1, 0}); V3 p = p0, v = up; const int N = 7; for (int e = 0; e <= N; ++e) { const float u = float(e) / float(N); w.p.push_back(e ? freeOf(h, p, (.004f + .012f * u) * k) : p0); w.n.push_back(norm(side + n * .6f)); v = norm(v + V3{-.16f, 0, -.42f} * (.6f + u)); p += v * (L / float(N)); }
		w.smooth(1); Band b; b.w = .0205f * c.r(.7f, 1.2f); b.bulge = .2f; b.root = .6f; b.full = .25f; b.thin = .55f; b.tip = .08f; b.seg = 7; b.blend = .3f; b.group = 1; b.shade = (.78f + .22f * std::fabs(float(j)) / 3) * c.r(.92f, 1.f); c.band(w, b); if (c.rng.f() < .10f) c.fluff(w, 1, .010f);
	}
	{ std::vector<V3> q; const V3 r = h.point(polar(kPi, -.35f), .010f * k); q.push_back(r); for (int i = 0; i < 4; ++i) q.push_back(h.behind(r.z - (.04f + .045f * float(i)) * k, 0, .026f * k)); c.chain(arc(q, &h, 6), 0, 1, 4, 1, .40f, .8f, 1.3f); }
}
void schlaufen(Coat& c) { // Zwerge: Mittelscheitel, an jeder Seite ein dicker Zopf, zur Schlaufe hochgebunden
	const Head& h = c.h; const float k = h.k;
	for (int sd = -1; sd <= 1; sd += 2) { const float s = float(sd); const V3 G = h.point(polar(s * 2.02f, -.18f), .010f * k); gather(c, G, sd < 0 ? 161u : 163u, [s](V3, V3 p) { return p.y * s >= 0; }, 1.12f, .008f);
		for (int i = 0; i < 17; ++i) { const float a = mix(.75f, 3.75f, (float(i) + .5f) / 17); const V3 d = norm(V3{std::cos(a), s * .035f, std::sin(a)}); if (h.edge(d) < .004f * k) continue; const V3 p = h.point(d); const float far = dist(p, G) / k; // Reihe am Scheitel wie bei den Zoepfen
			Way w; w.goal = G; w.stop = .013f; w.len = far * 1.7f + .02f; w.lift = .0062f; w.rise = .3f; w.hug = .6f; w.grip = 90; w.ramp = .006f; Band b; b.w = .029f * c.r(.9f, 1.1f); b.bulge = .14f; b.root = .75f; b.full = .1f; b.thin = .8f; b.tip = .6f; b.seg = std::clamp(int(far / .021f), 4, 10); b.shade = c.r(.93f, 1.f); c.lock(grow(h, d, w, toward(G)), b, 0); }
		const V3 aus = norm(V3{-.10f, s, 0}); std::vector<V3> q; for (int i = 0; i <= 12; ++i) { const float u = float(i) / 12, a = u * kTau; q.push_back(freeOf(h, G + aus * ((.012f + .010f * std::sin(u * kPi)) * k) + V3{.030f * std::sin(a), 0, -.062f * (1 - std::cos(a))} * k, .014f * k)); } // eine Runde vom Knoten hinunter und zurueck
		const Path w = arc(q, &h, 5); c.braid(w, .0285f, .031f, 1, 0, 1, 1); c.tie(G + aus * (.012f * k), {0, 0, 1}, .0185f, .017f, 1, true); }
}
void nackenzopf(Coat& c) { // Zwerge: fuellig nach hinten gekaemmt, im Nacken ein kurzer dicker Zopf mit drei Ringen
	const Head& h = c.h; const float k = h.k; const V3 gd = polar(kPi, -.42f), G = h.point(gd, .007f * k); gather(c, G, 171, {}, 1.f, .017f);
	std::vector<V3> q{G + V3{.008f, 0, .004f} * k, G + V3{-.012f, 0, -.010f} * k}; for (int i = 0; i < 4; ++i) q.push_back(h.behind(G.z - (.040f + .050f * float(i)) * k, 0, .034f * k)); const Path w = arc(q, &h, 8); c.braid(w, .052f, .046f, 1, 0, .84f, .70f);
	V3 a, b, n; for (float u : {.06f, .45f, .83f}) { w.at(u, a, n); w.at(u + .05f, b, n); c.tie(a, norm(b - a), mix(.0245f, .0165f, u), .016f, 1, true); } w.at(.84f, a, n); w.at(.89f, b, n); c.tuft(b, norm(b - a), n, .055f, .017f, 9, 1); c.chain(w, .10f, 1, 4, 1, .35f, .6f, 1.9f);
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
void vollbart(Coat& c, float len, int cut = 0, float shag = 0, float weit = 1 /* lichter, dafuer breitere Straehnen: darunter faellt noch mehr */) { // Wangen, Kinn, Oberlippe; cut 1 nur Kinn und Mund, 2 nur Wangen, 3 nur die Kinnspitze, 4 wie 1 ohne Schnauz (neben Hauern)
	const Head& h = c.h; const BodyFit& f = h.f; const float k = h.k; const BodySkin& S = bodySkin();
	for (const Root& r : c.skinRoots(S.beard, (len > 2 ? .0097f : .0082f) * weit, 77)) {
		const float up = (r.p.z - f.chin.z) / k, side = std::fabs(r.p.y) / k, sy = r.p.y >= 0 ? 1.f : -1.f; if (((cut == 1 || cut == 4) && side > .036f + .012f * sat(-up / .02f)) || (cut == 2 && (side < .040f || up < -.012f)) || (cut == 3 && (side > .013f || up > .016f))) continue; const bool lip = r.p.z > f.mouth.z + .004f * k && side < .032f && r.p.x > f.mouth.x - .022f * k;
		Band b; b.w = .0098f * weit * c.r(.75f, 1.2f); b.bulge = .20f; b.root = .5f; b.full = .25f; b.thin = .5f; b.tip = .22f; b.seg = 3; b.group = 2; b.blend = .72f; b.shade = mix(.72f, .95f, sat(up / .06f)) * c.r(.9f, 1.f);
		if (lip) { if (cut == 2 || cut == 4) continue; const float out = side / .027f; b.w = .0078f; hair(c, r, norm(V3{.05f, sy * (.35f + .9f * out), -.75f + .3f * out}), (.013f + .011f * out) * c.r(.85f, 1.1f), .0022f, 0, b, .4f); continue; }
		const float L = mix(.034f, .019f, smooth(.0f, .065f, up)) * (1 + (len - 1) * smooth(.05f, .0f, up) * smooth(-.030f, -.006f, up) * smooth(.07f, .02f, side)) * (cut == 2 ? 1.5f : 1.f) * c.r(.8f, 1.1f) * (1 + shag * c.r(-.3f, .5f)); b.w *= mix(1.f, .62f, smooth(.035f, .060f, up)); if (L > .042f) { b.w *= 1.25f; b.thin = .6f; b.tip = .14f; b.seg = 5; }
		hair(c, r, norm(V3{.30f * smooth(.035f, .0f, side) + (len > 2 ? .22f : 0.f) + shag * c.pm(.3f), sy * (.10f + (cut == 2 ? .25f : 0.f)) + shag * c.pm(.35f), -1}), L, .0015f + .0030f * sat(up / .06f) * c.rng.f() + shag * c.r(0, .004f), 5, b, .12f + .1f * shag, L > .042f ? 5 : 3);
	}
}
} // namespace

void style(Coat& c, int id, bool helm) {
	c.cap = id >= 2;
	if (helm && id >= 2) { kapuze(c); return; } // unter Helm und Kapuze liegt jedes Haar flach
	switch (id) { case 2: kurz(c); break; case 3: scheitel(c); break; case 4: undercut(c); break; case 5: wuschel(c); break; case 6: locken(c); break; case 7: irokese(c); break; case 8: knoten(c); break; case 9: kranz(c); break; case 10: zopf(c); break; case 11: zoepfe(c); break;
		case 12: pony(c); break; case 13: lang(c, .33f, .50f, true); break; case 14: dreads(c); break; case 15: reihen(c); break; case 16: kapuze(c); break; case 17: lang(c, .10f, .215f, false, {}, .55f); break; case 18: halb(c); break; case 19: krause(c); break;
		case 20: fluss(c); break; case 21: blaetter(c); break; case 22: strang(c); break; case 23: maehne(c); break; case 24: schlaufen(c); break; case 25: nackenzopf(c); break; default: break; }
}
void kinnkette(Coat& c, float len, float stiff) { // langer Bart schwingt am Kinn: eine kurze Kette am Kiefer
	const Head& h = c.h; const BodyFit& f = h.f; const float k = h.k; const SkinSpot at = skinNear(f, f.chin + V3{-.006f, 0, -.004f} * k, zoneBit(Zone::Kopf)); if (!at.ok()) return; SkinVertex hold; spotWeights(at, hold); int top = 0; for (int q = 1; q < 4; ++q) if (hold.w[q] > hold.w[top]) top = q;
	Path w; for (int i = 0; i <= 4; ++i) { const float u = float(i) / 4; w.p.push_back(at.p + V3{.012f * u, 0, -.012f - len * u} * k); w.n.push_back({1, 0, 0}); } c.chain(w, 0, 1, len > .06f ? 3 : 2, 2, stiff, .6f, 1, int(hold.b[top]));
}
void flechtbart(Coat& c) { // kurzer Vollbart, am Kinn ein geflochtener Strang mit Spange
	vollbart(c, 1.5f); const Head& h = c.h; const BodyFit& f = h.f; const float k = h.k; const SkinSpot at = skinNear(f, f.chin + V3{-.004f, 0, -.004f} * k, zoneBit(Zone::Kopf)); if (!at.ok()) return; SkinVertex hold; spotWeights(at, hold); c.hold = hold;
	std::vector<V3> q; for (int i = 0; i < 5; ++i) { const float u = float(i) / 4; q.push_back(at.p + V3{.006f + .010f * u, 0, -.004f - .092f * u} * k); } Path w = arc(q, nullptr, 6); for (V3& n : w.n) n = {1, 0, 0};
	c.braid(w, .0170f, .0180f, 2, 0, .86f, .6f); V3 a, b, n; w.at(.84f, a, n); w.at(.90f, b, n); c.tie(a, norm(b - a), .0068f, .010f, 2, true); c.tuft(b, norm(b - a), {1, 0, 0}, .024f, .007f, 5, 2); kinnkette(c, .085f, .5f);
	c.hold = SkinVertex{}; c.hold.b[0] = uint8_t(BodyBone::Head);
}
// ------------------------------------------------------------------ Baerte der Zwerge, Orks und Elfen
int kieferAn(Coat& c, V3 ort, SkinVertex& hold, V3& p) { // naechste Hautstelle am Kinn oder Mundwinkel samt ihrem staerksten Knochen
	const SkinSpot at = skinNear(c.h.f, ort, zoneBit(Zone::Kopf)); if (!at.ok()) return -1; spotWeights(at, hold); int top = 0; for (int q = 1; q < 4; ++q) if (hold.w[q] > hold.w[top]) top = q; p = at.p; return int(hold.b[top]);
}
void lose(Coat& c) { c.hold = SkinVertex{}; c.hold.b[0] = uint8_t(BodyBone::Head); }
void bartstrang(Coat& c, V3 ort, V3 hin, float len, float wide, bool wickel, std::initializer_list<float> ringe, float quaste) { // ein geflochtener oder gewickelter Strang vom Kinn ueber die Brust, eigene Kette am Kiefer
	const Head& h = c.h; const float k = h.k; SkinVertex hold; V3 p; const int bone = kieferAn(c, ort, hold, p); if (bone < 0) return; c.hold = hold; std::vector<V3> q{p + V3{-.004f, 0, .006f} * k};
	for (int i = 1; i <= 7; ++i) { const float u = float(i) / 7; q.push_back(freeOf(h, p + V3{hin.x * smooth(0, .4f, u), hin.y * smooth(0, .6f, u), -len * u} * k, .026f * k)); } Path w = arc(q, nullptr, 6); for (V3& n : w.n) n = {1, 0, 0};
	if (wickel) { Band b; b.w = wide; b.depth = 1; b.lump = .20f; b.root = .8f; b.full = .1f; b.thin = .9f; b.tip = .5f; b.look = 6; b.cross = 6; b.blend = .12f; b.closed = true; b.seg = std::clamp(int(len / .014f), 6, 18); b.keep = 2; b.group = 2; c.tube(w, b); } else c.braid(w, wide, std::max(wide * 1.3f, .026f), 2, 0, .90f, .62f);
	V3 a, b, n; for (float u : ringe) { w.at(u, a, n); w.at(std::min(1.f, u + .05f), b, n); if (dist(a, b) < 1e-5f) { w.at(u - .05f, b, n); std::swap(a, b); } c.tie(a, norm(b - a), wide * mix(.50f, .34f, u), wide * .62f, 2, true); } if (quaste > 0) { w.at(.88f, a, n); w.at(.93f, b, n); c.tuft(b, norm(b - a), {1, 0, 0}, quaste, wide * .5f, 6, 2); }
	c.chain(w, .06f, 1, len > .12f ? 4 : 3, 2, .45f, .6f, 1.4f, bone); lose(c);
}
void brustbart(Coat& c, float len, float spitz) { // maechtiger Bart: von den Wangen an waechst er in Wellen bis auf die Brust und laeuft dort zusammen
	const Head& h = c.h; const BodyFit& f = h.f; const float k = h.k; const BodySkin& S = bodySkin(); vollbart(c, 1.5f, 2, 0, 1.25f); schnauz(c, 1.45f);
	const Flow fl = [&](V3 p, V3, float) { const float low = sat((f.chin.z + .02f * k - p.z) / (len * k)); return norm(V3{.34f * (1 - smooth(0, .30f, low)), -p.y / (.085f * k) * mix(-.10f, .75f, low) * spitz, -1}); };
	for (const Root& r : c.skinRoots(S.beard, .0165f, 177)) { const float up = (r.p.z - f.chin.z) / k, side = std::fabs(r.p.y) / k; if (up > .056f || (r.p.z > f.mouth.z - .004f * k && side < .034f)) continue; const float L = len * mix(1.f, .55f, smooth(0, .056f, up)) * mix(1.f, .74f, smooth(.015f, .062f, side)) * c.r(.80f, 1.06f);
		Way w; w.len = L; w.lift = .0078f + .020f * c.rng.f() * smooth(.056f, .0f, up); w.rise = .55f; w.fall = 20; w.grip = 42; w.hug = .10f; w.wave = .0042f; w.wlen = .062f; w.phase = c.r(0, kTau); w.cloth = .034f; w.ramp = .022f; w.step = .008f; w.ears = false;
		Band b; b.w = .0275f * c.r(.75f, 1.2f); b.bulge = .24f; b.root = .35f; b.full = .30f; b.thin = .70f; b.tip = .10f; b.seg = std::clamp(int(L / .024f), 4, 9); b.group = 2; b.blend = .55f; b.shade = mix(.74f, 1.f, c.rng.f()); SkinVertex hold; spotWeights(r.s, hold); c.hold = hold; const Path p = grow(h, h.dir(r.p), w, fl, &r.p, &r.n); c.lock(p, b, .34f); if (c.rng.f() < .10f) c.fluff(p, 2, .008f); lose(c); }
	int prev = -1; for (float y : {-.034f, 0.f, .034f}) { SkinVertex hold; V3 p; const int bone = kieferAn(c, f.chin + V3{-.006f, y, -.004f + std::fabs(y) * .25f} * k, hold, p); if (bone < 0) continue; Path w; for (int i = 0; i <= 6; ++i) { const float u = float(i) / 6; w.p.push_back(freeOf(h, p + V3{.022f * smooth(0, .3f, u), -y * .55f * u, -.010f - len * .92f * u} * k, .024f * k)); w.n.push_back({1, 0, 0}); } const int id = c.chain(w, 0, 1, 4, 2, .55f, .55f, 1.6f, bone); if (prev >= 0 && id >= 0) c.rope[size_t(prev)].next = id; prev = id; }
}
void doppelbart(Coat& c) { // voller Bart, am Kinn geteilt und zu zwei Zoepfen mit Spangen geflochten
	vollbart(c, 2.4f, 0, 0, 1.3f); schnauz(c, 1.35f); const V3 kinn = c.h.f.chin; const float k = c.h.k; for (float s : {-1.f, 1.f}) bartstrang(c, kinn + V3{-.008f, .017f * s, -.002f} * k, {.020f, .020f * s, 0}, .215f, .0265f, false, {.16f, .52f, .88f}, .040f);
}
void schnauzzoepfe(Coat& c) { // die Enden des Schnauzes sind lang geflochten und fallen neben dem Vollbart herab
	vollbart(c, 3.0f, 0, 0, 1.5f); schnauz(c, 1.6f); kinnkette(c, .060f, .6f); const BodyFit& f = c.h.f; const float k = c.h.k; for (float s : {-1.f, 1.f}) bartstrang(c, f.mouth + V3{-.004f, .029f * s, .006f} * k, {.030f, .026f * s, 0}, .195f, .0150f, false, {.30f, .88f}, .030f);
}
void dreistrang(Coat& c) { // Orks: nur am Kinn, drei dicke Straenge mit Ringen
	vollbart(c, 1.3f, 4); const V3 kinn = c.h.f.chin; const float k = c.h.k; for (int i = -1; i <= 1; ++i) bartstrang(c, kinn + V3{-.004f, .018f * float(i), -.002f} * k, {.016f, .018f * float(i), 0}, i ? .110f : .150f, .0150f, true, {i ? .45f : .35f, .80f}, 0);
}
void feinstrang(Coat& c) { // Elfen: ein einzelner feiner Zopf am Kinn
	const V3 kinn = c.h.f.chin; const float k = c.h.k; vollbart(c, .8f, 3); bartstrang(c, kinn + V3{-.003f, 0, -.002f} * k, {.010f, 0, 0}, .115f, .0105f, false, {.12f, .88f}, .022f);
}
void beard(Coat& c, int id) { switch (id) { case 2: schnauz(c, 1); break; case 3: vollbart(c, 1.6f, 1); break; case 4: vollbart(c, 1); break; case 5: vollbart(c, 3.6f); kinnkette(c, .070f, .6f); break; case 6: flechtbart(c); break; case 7: vollbart(c, 1, 2); break; case 8: vollbart(c, 2.5f, 0, 1); kinnkette(c, .050f, .6f); break;
	case 9: brustbart(c, .235f, 1); break; case 10: doppelbart(c); break; case 11: schnauzzoepfe(c); break; case 12: dreistrang(c); break; case 13: feinstrang(c); break; default: break; } }
void brows(Coat& c, int id) { // feine Haare auf der gemalten Braue: 1 natuerlich, 2 schmal, 3 buschig, 4 gerade, 5 steil, 6 mit Kerbe
	if (id <= 0) return; const BodySkin& S = bodySkin(); const BodyFit& f = c.h.f; const float k = c.h.k, thick = id == 3 ? 1.6f : id == 2 ? .75f : 1.f; const std::vector<V2>& card = bodyData().card; if (card.size() < f.p.size()) return;
	std::vector<float> mask(f.p.size(), 0.f); for (size_t i = 0; i < mask.size(); ++i) { const float u = std::fabs(card[i].x), v = card[i].y; if (S.zone[i] == Zone::Kopf && u < .075f && v > -.012f && v < .050f && f.p[i].x > f.eye[0].x - .02f * k) mask[i] = 1; } // Feld um die Brauen auf der Gesichtskarte
	for (const Root& r : c.skinRoots(mask, id == 3 ? .0018f : id == 2 ? .0024f : .0022f, 91)) {
		const float u = std::fabs(card[r.s.a].x * r.s.u + card[r.s.b].x * r.s.v + card[r.s.c].x * r.s.w), v = card[r.s.a].y * r.s.u + card[r.s.b].y * r.s.v + card[r.s.c].y * r.s.w, t = (u - .0120f) / .0385f, tc = clampf(t, 0, 1), sy = r.p.y >= 0 ? 1.f : -1.f; if (t < -.03f || t > .97f) continue; // derselbe Bogen wie braue() in figur.glsl
		const float mid = .0146f + .0062f * std::sin(tc * 2.3f) - .0075f * tc * tc + (id == 4 ? .0010f - .0030f * std::sin(tc * kPi) : id == 5 ? -.0016f + .0052f * tc : 0.f), wide = (id == 3 ? .0056f : id == 2 ? .0022f : .0038f) * (1 - .70f * tc * tc), off = (v - mid) / wide;
		if (std::fabs(off) > 1 || (id == 6 && sy > 0 && t > .60f && t < .70f)) continue; const float up = mix(.75f, -.30f, smooth(.0f, .45f, t)) - .25f * off; SkinVertex hold; spotWeights(r.s, hold); c.hold = hold; // innen stehen die Haare auf, aussen liegen sie zur Schlaefe; oben und unten kaemmen sie zur Mitte
		Band b; b.w = .0013f * std::sqrt(thick) * c.r(.8f, 1.2f); b.bulge = 0; b.root = .8f; b.tip = .2f; b.thin = .4f; b.seg = 2; b.cross = 1; b.look = 3; b.group = 3; b.shade = .85f;
		c.band(sprout(c.h, r, norm(V3{-.10f, sy * 1.f, up} + V3{0, c.pm(.12f), c.pm(.15f)}), (.0050f + .0022f * tc) * std::min(thick, 1.3f) * c.r(.8f, 1.15f), .0005f + (id == 3 ? .0010f : 0.f), 0, 2, (id == 3 ? .0036f : .0020f) * k), b); } // die Haare bleiben dicht an der Haut, auch wo die Schlaefe zurueckweicht
	c.hold = SkinVertex{}; c.hold.b[0] = uint8_t(BodyBone::Head);
}
} // namespace aether::hair
