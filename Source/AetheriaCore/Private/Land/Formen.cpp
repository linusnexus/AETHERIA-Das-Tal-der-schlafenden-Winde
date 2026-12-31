#include "Land.h"
#include "Aether/Layout.h"
#include "Aether/Terrain.h"

namespace aether::land {
Cell cells(float x, float y, float size, uint32_t seed, float jitter) {
	const float gx = x / size, gy = y / size; const int ix = int(std::floor(gx)), iy = int(std::floor(gy)); Cell o;
	for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { const int a = ix + i, b = iy + j; const V2 c{(float(a) + .5f + jitter * (hash2(a, b, seed) - .5f)) * size, (float(b) + .5f + jitter * (hash2(a, b, seed + 1) - .5f)) * size}; const float d = len(V2{x - c.x, y - c.y}); if (d < o.d1) { o.d2 = o.d1; o.d1 = d; o.c = c; o.q = hash2(a, b, seed + 2); o.p = hash2(a, b, seed + 3); } else o.d2 = std::min(o.d2, d); }
	return o;
}
LineHit along(const V3* p, int n, float x, float y) {
	LineHit h; float s = 0; for (int k = 0; k + 1 < n; ++k) { const V2 a = p[k].xy(), u = p[k + 1].xy() - a; const float L = std::max(1e-3f, len(u)), t = sat(((x - a.x) * u.x + (y - a.y) * u.y) / (L * L)), d = len(V2{x - a.x - u.x * t, y - a.y - u.y * t}); if (d < h.d) h = {d, s + L * t, mix(p[k].z, p[k + 1].z, t)}; s += L; }
	return h;
}

// ------------------------------------------------------------------ Nebelwald: Mulden, Moor, Wurzelruecken, einzelne Felskoepfe
float nebel(float x, float y) {
	const float wx = x + 16.f * fbm(x * .013f, y * .013f, 2, 401), wy = y + 16.f * fbm(x * .013f + 5.f, y * .013f, 2, 402);
	float H = 45.f + 11.f * fbm(x * .0052f, y * .0052f, 3, 403) + 2.2f * fbm(x * .021f, y * .021f, 3, 404) + 12.f * smooth(620, 1050, y);
	{ const Cell c = cells(wx, wy, 104.f, 410); const float r = 27.f + 21.f * c.q; H -= (4.f + 5.f * c.p) * (1.f - smooth(.15f * r, r, c.d1)); }
	const float moor = 1.f - smooth(70, 170, len(V2{wx + 511, (wy - 690) * 1.15f})); H = mix(H, 40.f + .7f * fbm(x * .05f, y * .05f, 2, 405), moor);
	{ const float k = smooth(.84f, 1.f, crest(wx * .0105f, wy * .0105f, 2, 406)); H += 3.4f * k * k * (1 - .8f * moor); } // Wurzelruecken
	{ const Cell c = cells(wx, wy, 172.f, 414); if (c.q > .52f) { const float r = 11.f + 9.f * c.p, e = c.d1 + 3.2f * fbm(x * .11f, y * .11f, 2, 407); H += (9.f + 13.f * c.p) * (1.f - smooth(r * .55f, r, e)) * (1 - moor); } } // Felskoepfe
	return H;
}

// ------------------------------------------------------------------ Versunkene Kueste: Strand, Sandbaenke, Brandungspfeiler, versunkene Terrassen
float shore(float x, float y) {
	return x + 862.f - 110.f * std::exp(-sqr((y - 285.f) / 75.f)) + 70.f * std::exp(-sqr((y + 205.f) / 60.f)) + 260.f * smooth(430, 640, y) + 240.f * smooth(-440, -640, y) + 30.f * std::sin(y / 95.f + 1.f) + 18.f * fbm(x * .02f, y * .02f, 2, 311);
}
float kueste(float x, float y) {
	const float s = shore(x, y), rough = fbm(x * .03f, y * .03f, 3, 421); float H;
	if (s < 0) { H = kSeaZ - 13.5f * (1.f - std::exp(s * .0085f)) - .35f; const float bar = fbm(x * .009f, y * .022f, 3, 422); H = mix(H, kSeaZ + .55f + .8f * rough, smooth(.18f, .42f, bar) * smooth(-240, -150, s) * (1.f - smooth(-26, -6, s) * .4f)); }
	else {
		const float dune = 3.3f * smooth(24, 44, s) * (1.f - smooth(64, 100, s)) * (.55f + .7f * fbm(x * .035f, y * .012f, 2, 423)); // Duenenkamm hinter dem Strand
		const float up = 4.1f * std::max(0.f, (s - 86.f) / 120.f + .55f * fbm(x * .008f, y * .008f, 2, 424)); H = kSeaZ - .35f + std::min(s, 46.f) * .055f + std::max(0.f, dune) + mix(up, steps(up, 4.1f, .40f, .60f), .8f) + .55f * rough;
	}
	if (s > -200 && s < 26) { const Cell c = cells(x, y, 62.f, 430); if (c.q > .6f) { const float r = 4.5f + 6.f * c.p, e = c.d1 + 1.7f * fbm(x * .17f, y * .17f, 2, 425); H = std::max(H, mix(H, kSeaZ + 7.f + 17.f * c.p + 1.2f * rough, 1.f - smooth(r * .72f, r * 1.12f, e))); } } // Brandungspfeiler
	return H;
}

// ------------------------------------------------------------------ Grasmeer: lange Wellen quer zum Wind, einzelne Windhoecker
float gras(float x, float y) {
	const float p = .94f * x + .34f * y, q = -.34f * x + .94f * y, w = fbm(x * .0042f, y * .0042f, 2, 441);
	float H = 31.f + 6.f * fbm(x * .0032f, y * .0032f, 3, 442) + 4.8f * std::sin(p * (kTau / 128.f) + 2.6f * w) + 1.1f * std::sin(p * (kTau / 43.f) + 5.f * w + .8f * std::sin(q * .021f)) + .5f * fbm(x * .04f, y * .04f, 2, 443);
	const Cell c = cells(p / 2.1f, q, 118.f, 444); if (c.q > .5f) { const float r = 24.f + 16.f * c.p; H += (8.f + 9.f * c.p) * sqr(1.f - smooth(0, r, c.d1)) * 1.25f; } return H;
}

// ------------------------------------------------------------------ Dornenwald: Hohlwege und Kessel in weichem Lehm
float dorn(float x, float y) {
	const float wx = x + 20.f * fbm(x * .011f, y * .011f, 2, 451), wy = y + 20.f * fbm(x * .011f + 5.f, y * .011f, 2, 452); float H = 41.f + 13.f * fbm(x * .0062f, y * .0062f, 4, 453) + 1.3f * fbm(x * .035f, y * .035f, 2, 454);
	{ const Cell c = cells(wx, wy, 134.f, 455); if (c.q > .42f) { const float r = 23.f + 17.f * c.p; H += 3.2f * std::exp(-sqr((c.d1 - r * 1.12f) / (r * .26f))) - (6.f + 6.f * c.p) * (1.f - smooth(r * .55f, r, c.d1)); } }
	{ const float l = std::fabs(fbm(wx * .0082f + 3.f, wy * .0082f, 2, 456)); H += -5.6f * (1.f - smooth(.022f, .052f, l)) + 1.1f * std::exp(-sqr((l - .064f) / .014f)); } return H; // Hohlwege mit Wall
}

// ------------------------------------------------------------------ Glasgrat: gekippte Grate, Kerben, ebene Kanzeln
float glas(float x, float y) {
	const float c = std::cos(.72f), s = std::sin(.72f), u = c * x + s * y, v = -s * x + c * y, w = 22.f * fbm(x * .008f, y * .008f, 2, 461), a = crest((u + w) * .0026f, (v + w) * .0062f, 3, 462), b = crest((u - w) * .009f, v * .017f, 2, 463), f = fbm(x * .05f, y * .05f, 3, 464);
	float H = 92.f + 70.f * a * a + 15.f * b * b * smooth(.2f, .7f, a) + 7.f * fbm(x * .006f, y * .006f, 2, 465); H = mix(H, steps(H + 2.f * f, 15.f, .30f, .62f), .82f) + .7f * f; return H - 6.f * smooth(.9f, .98f, crest(u * .008f, v * .003f, 2, 466)) * smooth(110, 135, H); // Kerben quer durch die Grate
}

// ------------------------------------------------------------------ Frostgipfel: Kar, Gletscherzunge mit Spalten, runde Schultern
const V3 kGlacier[5] = {{-103, 1010, 140}, {-96, 935, 132}, {-52, 860, 119}, {-104, 768, 104}, {-157, 682, 94}};
float glacierAt(float x, float y) { return 1.f - smooth(kGlacierW * .8f, kGlacierW * 1.25f, along(kGlacier, 5, x, y).d + 5.f * fbm(x * .03f, y * .03f, 2, 478)); }
float frost(float x, float y) {
	const float w = 26.f * fbm(x * .006f, y * .006f, 2, 471), a = crest((x + w) * .0046f, (y - w) * .0046f, 4, 472), f = fbm(x * .04f, y * .04f, 3, 473); float H = 86.f + 62.f * a * a + 14.f * smooth(640, 1000, y) + 9.f * fbm(x * .0055f, y * .0055f, 2, 474) + 1.3f * f;
	{ const V2 d{x + 103.f, y - 990.f}; const float r = len(d), n = .5f + .5f * d.y / std::max(1.f, r); H += 58.f * smooth(58, 98, r) * (1.f - smooth(112, 210, r)) * smooth(.2f, .75f, n + .12f * f); } // Karwand hinter dem Firnvater
	const LineHit g = along(kGlacier, 5, x, y); if (g.d < 78.f) {
		const float ice = glacierAt(x, y), t = g.at / 21.f + .35f * fbm(x * .02f, y * .02f, 2, 475), k = std::fabs(t - std::floor(t) - .5f); float G = g.z + 1.9f * (1.f - sqr(g.d / kGlacierW)) + .35f * f; if (g.at > 60 && g.at < 330) G -= 5.5f * (1.f - smooth(.030f, .075f, k)) * smooth(.02f, .2f, fbm(x * .017f, y * .017f, 2, 476)); // Spalten quer zum Fluss
		const float wall = g.z - 3.f + sqr(std::max(0.f, g.d - kGlacierW * .85f)) * .034f; H = mix(std::min(H, wall), H, smooth(56, 78, g.d)); H = mix(H, G, ice); }
	return H;
}

// ------------------------------------------------------------------ Aschelande: Vulkan, Basaltstufen, Schlackenfelder
float asche(float x, float y) {
	const float f = fbm(x * .05f, y * .05f, 3, 481); float H = 75.f + 12.f * fbm(x * .0058f, y * .0058f, 3, 482) + 1.8f * f;
	{ const float m = smooth(.04f, .22f, fbm(x * .0075f, y * .0075f, 2, 483)); if (m > 0) { const Cell c = cells(x, y, 9.5f, 484, .55f); const float top = 75.f + 12.f * fbm(c.c.x * .0058f, c.c.y * .0058f, 3, 482) + 9.f * m + 5.f * c.q; H = mix(H, steps(top, 2.6f, .49f, .51f), m); } } // Basaltsaeulen in Stufen
	{ const Cell c = cells(x, y, 47.f, 487); if (c.q > .62f) H += (2.f + 5.f * c.p) * sqr(1.f - smooth(0, 9.f + 8.f * c.p, c.d1 + 2.f * f)); } // Schlackenkegel
	const V2 d{x - kKrater.x, y - kKrater.y}; const float a = std::atan2(d.y, d.x), r = len(d) + 9.f * fbm(std::cos(a) * 2.f, std::sin(a) * 2.f, 3, 485) + 2.f * f;
	if (r < 330) { const float rill = crest(std::cos(a) * 3.1f, std::sin(a) * 3.1f, 3, 486); float V = r < 62 ? kKraterFloor : r < 86 ? mix(kKraterFloor, kKraterTop, smooth(62, 86, r)) : kKraterTop - (r - 86.f) * .50f + sqr(std::max(0.f, r - 86.f)) * .00055f - 5.f * rill * rill * smooth(90, 150, r) + 1.2f * f; H = r < 86 ? V : std::max(H, V); }
	return H;
}

static uint32_t aeMix(uint32_t h) { h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15; return h; }
static float aeHash(float x, float y) { return float(aeMix(uint32_t(int(x)) * 0x9E3779B1u + uint32_t(int(y)) * 0x85EBCA77u + 0x27D4EB2Fu) >> 8) / 16777216.f; }
static float aeNoise(float x, float y) { const float i = std::floor(x), j = std::floor(y); float u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); return mix(mix(aeHash(i, j), aeHash(i + 1, j), u), mix(aeHash(i, j + 1), aeHash(i + 1, j + 1), u), v); }
Scholle scholle(float x, float y) {
	const float cx = std::floor(x), cy = std::floor(y); V2 a{9, 9}, b{9, 9}; float ad = 99, bd = 99, id = 0;
	for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { const float gx = cx + float(i), gy = cy + float(j), h = aeHash(gx, gy); const V2 r{gx + .12f + .76f * h - x, gy + .12f + .76f * aeHash(gx + 71, gy + 71) - y}; const float d = r.x * r.x + r.y * r.y; if (d < ad) { bd = ad; b = a; ad = d; a = r; id = h; } else if (d < bd) { bd = d; b = r; } }
	const V2 u = b - a; const float q = id * 7.31f; return {((a.x + b.x) * u.x + (a.y + b.y) * u.y) / (2 * std::max(len(u), .001f)), q - std::floor(q), a};
}
float ascheDecke(float x, float y) { return smooth(.43f, .63f, aeNoise(x * .021f + 7, y * .021f + 7) * .62f + aeNoise(x * .067f + 2, y * .067f + 2) * .38f); }
bool rauchloch(float x, float y, V2& p) { const Scholle s = scholle(x / 9.f, y / 9.f); p = V2{x, y} + s.r * 9.f; return s.q <= .42f && ascheDecke(p.x, p.y) > .7f && glutnetz(p.x, p.y) > .7f; }
Ader ader(float x, float y) {
	const float qx = x + (aeNoise(x * .09f, y * .09f) - .5f) * 12.f + (aeNoise(x * .37f + 4, y * .37f + 4) - .5f) * 2.4f, qy = y + (aeNoise(x * .09f + 19, y * .09f + 19) - .5f) * 12.f + (aeNoise(x * .37f + 27, y * .37f + 27) - .5f) * 2.4f;
	const float h = smooth(.50f, .66f, aeNoise(x * .014f + 5, y * .014f + 5) * .72f + aeNoise(x * .047f + 11, y * .047f + 11) * .28f); Ader o{scholle(qx / 38.f, qy / 38.f).d * 38.f, h, .25f + 1.35f * h};
	const float kx = x - kGipfel.x, ky = y - kGipfel.y, r = std::sqrt(kx * kx + ky * ky); // Stroeme, die vom Gipfel des Feuerbergs herunterlaufen
	if (r > 5.f && r < 250.f) { const float a = std::atan2(ky, kx) * 1.1140846f + 7.f + (aeNoise(x * .031f + 40, y * .031f + 40) - .5f) * .55f + (aeNoise(x * .11f + 50, y * .11f + 50) - .5f) * .10f; float n = std::floor(a); const float d = std::fabs(a - n - .5f) * .8976f * r; n -= 7.f * std::floor(n / 7.f); const float z = aeHash(n, 83), w = 3.8f - .010f * r, t = 1 - smooth(60.f + 110.f * z, 100.f + 140.f * z, r); if (t > .01f && d - w * t < o.d - o.halb) o = {d, std::max(t, o.heiss * smooth(6.f, 9.f, d)), w * t}; }
	return o;
}
float freiland(float x, float y) {
	static const V3 grund[] = {{-517, 370, 26}, {-678, -87, 26}, {-587, -411, 26}, {-73, -573, 26}, {538, 554, 26}, {-15, 523, 26}, {572, -58, 26}, {637, -381, 26}}; // Grundstuecke zum Kaufen bleiben eben
	const WayHit h = wayAt(x, y); float k = smooth(2.2f, 7.5f, h.d - h.w); if (k <= 0) return 0;
	const auto& orte = landSites(); const size_t nOrte = orte.size() - (ohneNeu() ? kNeuOrte : 0); for (size_t i = 0; i < nOrte; ++i) if (const LandSite& s = orte[i]; sqr(x - s.p.x) + sqr(y - s.p.y) < sqr(s.r + 30.f)) { const float rand = s.saum > 0 ? s.saum : s.kind[0] == 'd' ? 26.f : s.kind[0] == 'a' ? 12.f : 9.f; k *= smooth(s.r + rand * .35f, s.r + rand, len(V2{x - s.p.x, y - s.p.y})); } for (const V3& g : grund) if (sqr(x - g.x) + sqr(y - g.y) < sqr(g.z + 14.f)) k *= smooth(g.z, g.z + 14.f, len(V2{x - g.x, y - g.y})); return k;
}
float glutnetz(float x, float y) { const float s = smooth(24.f, 40.f, len(V2{x - kSims.x, y - kSims.y})); return s > 0 ? s * freiland(x, y) : 0; }
float feuerberg(float x, float y) { // Wahrzeichen: ein zerrissener Kegel hinter dem Krater, bleibt unter der Wolkendecke (236)
	const V2 d{x - kGipfel.x, y - kGipfel.y}; const float r0 = len(d); if (r0 > 175) return -1e9f; const float a = std::atan2(d.y, d.x), r = r0 * (1 + .16f * fbm(std::cos(a) * 2.3f, std::sin(a) * 2.3f, 3, 511)) + 3.f * fbm(x * .06f, y * .06f, 2, 512);
	const float rill = crest(std::cos(a) * 2.7f, std::sin(a) * 2.7f, 3, 513), zahn = 15.f * fbm(std::cos(a) * 3.3f, std::sin(a) * 3.3f, 2, 514); const float V = 94.f + 152.f * std::exp(-std::max(0.f, r - 12.f) / 62.f) + (7.f * rill - 3.f) * smooth(14, 40, r) + zahn * smooth(4, 14, r) * smooth(46, 20, r) - 13.f * (1 - smooth(4, 13, r)); return std::min(V, 233.f) - 60.f * smooth(120, 175, r0);
}
float ascheRelief(float x, float y, float netz) {
	const float zu = ascheDecke(x, y); float H = 0;
	{ const float kx = x + (aeNoise(x * .55f, y * .55f) - .5f) * 1.5f, ky = y + (aeNoise(x * .55f + 13, y * .55f + 13) - .5f) * 1.5f; const Scholle s = scholle(kx / 6.4f, ky / 6.4f); const float a = s.q * kTau * 3.f; H += (1 - zu) * ((s.q - .45f) * 1.5f + (s.r.x * std::cos(a) + s.r.y * std::sin(a)) * 1.25f - .55f * (1 - smooth(0, .12f, s.d))); } // gekippte Platten
	{ const float p = (.71f * x + .50f * y) / .868f + 7.f * fbm(x * .021f, y * .021f, 2, 504), g = p / 21.f, t = g - std::floor(g), s = t < .72f ? std::pow(t / .72f, 1.4f) : 1 - smooth(.72f, 1.f, t); H += zu * 2.1f * s * smooth(-.4f, .3f, fbm(x * .016f, y * .016f, 2, 505)); } // Wehen, vom Wind quer gelegt
	{ const float c = crest(x * .0098f, y * .0098f, 4, 501), wo = smooth(.02f, .24f, fbm(x * .0062f, y * .0062f, 2, 502)), z = .55f + .45f * aeNoise(x * .16f, y * .16f); H += wo * netz * (15.f * sqr(smooth(.62f, 1.f, c)) * z + 3.f * smooth(.4f, .8f, c)); } // schroffe Grate
	H *= 1 - .88f * smooth(.56f, .70f, aeNoise(x * .024f + 7, y * .024f + 7)); // ebene Aschefelder von rund 20 m dazwischen: Platz zum Kaempfen und zum Lagern
	const Ader a = ader(x, y); const float b = std::max(.2f, a.halb), t = a.d - b; // Spalte: Sohle abgesenkt, Kruste am Rand aufgeworfen
H = mix(H, H * .35f, netz * a.heiss * (1 - smooth(2.f, 9.f, t))); H += netz * ((.25f + .55f * a.heiss) * std::exp(-sqr((t - 4.4f) / 2.2f)) * (.6f + .8f * aeNoise(x * .3f, y * .3f)) - (.30f + .85f * a.heiss) * (1 - smooth(-.5f, 3.6f, t))); /* breit genug fuer Zellen von 2.5 m, das Schroffe malt der Shader */ return H;
}

// Frostgipfel, rauer Boden: Wehen quer zum Wind, blankes Eis in Platten, Felsrippen durch den Schnee, Gletscherspalten. Rauschen hoechstens mit .1 je m: darueber wiederholt sich die Tafel im Browser bei Guete leicht und Bild und Regel laegen auseinander
V2 wehe(float x, float y) { const float g = (.8f * x + .6f * y + 11.f * (aeNoise(x * .045f + 3, y * .045f + 3) - .5f) + 5.f * (aeNoise(x * .1f + 8, y * .1f + 8) - .5f)) / 19.f; return {g - std::floor(g), smooth(.28f, .66f, aeNoise(x * .031f + 21, y * .031f + 21))}; }
float eisfeld(float x, float y) { return smooth(.55f, .63f, aeNoise(x * .019f + 33, y * .019f + 33) * .72f + aeNoise(x * .07f + 37, y * .07f + 37) * .28f); }
Ader spalte(float x, float y) {
	const float o = smooth(.50f, .64f, aeNoise(x * .016f + 45, y * .016f + 45) * .72f + aeNoise(x * .057f + 51, y * .057f + 51) * .28f); if (o <= 0) return {}; // zugefroren: nur noch ein Haarriss im Bild
	const float qx = x + (aeNoise(x * .052f + 61, y * .052f + 61) - .5f) * 15.f + (aeNoise(x * .1f + 67, y * .1f + 67) - .5f) * 5.f, qy = y + (aeNoise(x * .052f + 71, y * .052f + 71) - .5f) * 15.f + (aeNoise(x * .1f + 77, y * .1f + 77) - .5f) * 5.f; return {scholle(qx / 52.f, qy / 52.f).d * 52.f, o, .06f + o * (.45f + 2.3f * aeNoise(x * .1f + 83, y * .1f + 83))};
}
float frostRelief(float x, float y, float netz) {
	const float eis = eisfeld(x, y); float H = 0;
	{ const V2 w = wehe(x, y); H += (1 - eis) * 2.3f * w.y * (w.x < .74f ? std::pow(w.x / .74f, 1.5f) : 1 - smooth(.74f, 1.f, w.x)); }
	if (eis > 0) { const Scholle s = scholle(x / 8.5f, y / 8.5f); const float a = s.q * kTau * 3.f; H += eis * ((s.q - .5f) * .7f + (s.r.x * std::cos(a) + s.r.y * std::sin(a)) * .8f - .5f); } // aufgeschobene Eisplatten in einer flachen Senke
	{ const float c = crest(x * .0105f, y * .0105f, 4, 521), wo = smooth(-.02f, .20f, fbm(x * .0061f, y * .0061f, 2, 522)), z = .5f + .5f * aeNoise(x * .16f, y * .16f); H += wo * netz * (14.f * sqr(smooth(.64f, 1.f, c)) * z + 2.4f * smooth(.42f, .8f, c)); } // Felsrippen
	H *= 1 - .88f * smooth(.58f, .72f, aeNoise(x * .023f + 87, y * .023f + 87)); // ebene Schneefelder dazwischen
	const Ader a = spalte(x, y); if (a.heiss > .02f) { const float t = a.d - a.halb; H = mix(H, H * .4f, netz * a.heiss * (1 - smooth(2.f, 8.f, t))); H += netz * a.heiss * (.55f * std::exp(-sqr((t - 3.6f) / 1.9f)) - 2.6f * (1 - smooth(-.6f, 2.6f, t))); } return H; // Rand aufgewoelbt, dahinter bricht es ab
}

// Nebelwald, rauer Boden: Steilstufen aus Erde und Wurzeln, Wurzelstraenge, Moosbuckel (die schwarzen Tuempel sind Seen, siehe lakes)
float wurzelzug(float x, float y) { const float n = aeNoise(x * .047f + 11, y * .047f + 11) * .75f + aeNoise(x * .1f + 17, y * .1f + 17) * .25f; return (1 - smooth(.012f, .060f, std::fabs(n - .5f))) * smooth(.38f, .56f, aeNoise(x * .022f + 131, y * .022f + 131)); }
static float stufe(float x, float y, float lage) { const float n = aeNoise(x * .026f + lage, y * .026f + lage) * .8f + aeNoise(x * .1f + lage, y * .1f + lage) * .2f; return smooth(.470f, .530f, n); }
float nebelRelief(float x, float y, float netz) {
	float H = 2.7f * (stufe(x, y, 141) - .5f) * smooth(.36f, .54f, aeNoise(x * .015f + 151, y * .015f + 151)) + 1.8f * (stufe(x, y, 161) - .5f); // an manchen Stellen bricht der Hang ab
	H += 1.0f * wurzelzug(x, y) + .75f * smooth(.45f, .80f, aeNoise(x * .1f + 171, y * .1f + 171)); return H * (.35f + .65f * netz);
}

// Dornenwald, rauer Boden: aufgewuehlte Schollen, Wurzelwaelle, Erdbrueche, Dornicht
float dornranke(float x, float y) { const float n = aeNoise(x * .043f + 191, y * .043f + 191) * .75f + aeNoise(x * .1f + 197, y * .1f + 197) * .25f; return (1 - smooth(.022f, .052f, std::fabs(n - .5f))) * smooth(.46f, .58f, aeNoise(x * .021f + 203, y * .021f + 203)); }
float wurzelwall(float x, float y) { const float n = aeNoise(x * .036f + 211, y * .036f + 211) * .7f + aeNoise(x * .1f + 217, y * .1f + 217) * .3f; return (1 - smooth(.006f, .062f, std::fabs(n - .5f))) * smooth(.38f, .54f, aeNoise(x * .018f + 223, y * .018f + 223)); }
float dornRelief(float x, float y, float netz) {
	float H = 1.9f * wurzelwall(x, y) + 2.6f * (stufe(x, y, 233) - .5f) + .45f * dornranke(x, y);
	if (const float a = smooth(.40f, .58f, aeNoise(x * .027f + 229, y * .027f + 229)); a > 0) { const Scholle s = scholle((x + (aeNoise(x * .1f + 239, y * .1f + 239) - .5f) * 5.f) / 5.4f, y / 5.4f); const float w = s.q * kTau * 3.f; H += a * ((s.q - .5f) * .7f + (s.r.x * std::cos(w) + s.r.y * std::sin(w)) * .8f - .35f * (1 - smooth(0, .14f, s.d))); }
	return H * (.30f + .70f * netz);
}

// Glasgrat, rauer Boden: gekippte Glasplatten mit Bruchkanten, Rinnen, dunkle Felsrippen, Kaemme aus stehenden Scherben
Scholle glasplatte(float x, float y) { Scholle s = scholle((x + (aeNoise(x * .1f + 243, y * .1f + 243) - .5f) * 7.f) / 9.5f, (y + (aeNoise(x * .1f + 247, y * .1f + 247) - .5f) * 7.f) / 9.5f); s.d *= 9.5f; return s; }
float glasfeld(float x, float y) { return smooth(.42f, .56f, aeNoise(x * .019f + 241, y * .019f + 241) * .74f + aeNoise(x * .073f + 249, y * .073f + 249) * .26f); }
float rinne(float x, float y) { const float n = aeNoise(x * .024f + 251, y * .024f + 251) * .75f + aeNoise(x * .1f + 257, y * .1f + 257) * .25f; return (1 - smooth(.006f, .040f, std::fabs(n - .5f))) * smooth(.36f, .50f, aeNoise(x * .015f + 259, y * .015f + 259)); }
Ader scherben(float x, float y) {
	const float o = smooth(.50f, .63f, aeNoise(x * .017f + 261, y * .017f + 261) * .72f + aeNoise(x * .06f + 267, y * .06f + 267) * .28f); if (o <= 0) return {};
	const float qx = x + (aeNoise(x * .055f + 271, y * .055f + 271) - .5f) * 13.f + (aeNoise(x * .1f + 277, y * .1f + 277) - .5f) * 4.f, qy = y + (aeNoise(x * .055f + 281, y * .055f + 281) - .5f) * 13.f + (aeNoise(x * .1f + 287, y * .1f + 287) - .5f) * 4.f; return {scholle(qx / 36.f, qy / 36.f).d * 36.f, o, .10f + o * (.35f + 1.1f * aeNoise(x * .1f + 291, y * .1f + 291))};
}
float glasRelief(float x, float y, float netz) {
	float H = 0; if (const float f = glasfeld(x, y); f > 0) { const Scholle s = glasplatte(x, y); const float a = s.q * kTau * 3.f; H += f * ((s.q - .45f) * 1.3f + (s.r.x * std::cos(a) + s.r.y * std::sin(a)) * 1.3f - .7f * (1 - smooth(.1f, 1.1f, s.d))); }
	{ const float c = crest(x * .0125f, y * .0125f, 4, 531), wo = smooth(-.02f, .20f, fbm(x * .0065f, y * .0065f, 2, 532)); H += wo * netz * (8.f * sqr(smooth(.66f, 1.f, c)) * (.5f + .5f * aeNoise(x * .16f, y * .16f)) + 1.6f * smooth(.45f, .8f, c)); } // Felsrippen
	H -= 1.9f * rinne(x, y); if (const Ader a = scherben(x, y); a.heiss > .02f) H += netz * a.heiss * 1.0f * (1 - smooth(a.halb, a.halb + 1.4f, a.d)); return H * (.30f + .70f * netz);
}

// Kueste, rauer Boden: Felsbaenke mit Gezeitentuempeln am Strand, abgebrochene Duenenkanten, dahinter Abbrueche und Buckel
float riff(float x, float y) { return smooth(.49f, .57f, aeNoise(x * .026f + 301, y * .026f + 301) * .72f + aeNoise(x * .09f + 307, y * .09f + 307) * .28f); }
float rippelfeld(float x, float y) { if (shore(x, y) > 78) return 0; return smooth(.36f, .52f, aeNoise(x * .12f + 4, y * .12f + 4) * .6f + aeNoise(x * .35f + 7, y * .35f + 7) * .4f); }
float kuesteRelief(float x, float y, float netz) {
	const float s = shore(x, y); if (s < -30) return 0; float H = 0; const float strand = smooth(-14, 4, s) * smooth(78, 52, s), hinten = smooth(56, 92, s);
	if (const float f = riff(x, y) * strand; f > 0) { const Scholle c = scholle(x / 5.5f, y / 5.5f); const float a = c.q * kTau * 3.f; H += f * (.75f + (c.q - .5f) * 1.1f + (c.r.x * std::cos(a) + c.r.y * std::sin(a)) * .9f - .5f * (1 - smooth(0, .14f, c.d))); }
	H += 2.6f * smooth(.482f, .514f, aeNoise(x * .026f + 311, y * .026f + 311) * .8f + aeNoise(x * .1f + 311, y * .1f + 311) * .2f) * (.35f + .65f * smooth(.35f, .55f, aeNoise(x * .04f + 313, y * .04f + 313))) * smooth(16, 24, s) * (1 - hinten); // das Meer hat die Duene angebrochen
	if (hinten > 0) { H += hinten * (2.6f * (stufe(x, y, 317) - .5f) + 1.6f * (stufe(x, y, 319) - .5f)); const float c = crest(x * .0125f, y * .0125f, 4, 541), wo = smooth(0.f, .22f, fbm(x * .0068f, y * .0068f, 2, 542)); H += hinten * wo * netz * 7.f * sqr(smooth(.64f, 1.f, c)) * (.5f + .5f * aeNoise(x * .16f, y * .16f)); }
	return H * (.25f + .75f * netz);
}

// Uhrenwueste, rauer Boden: Salz- und Tonpfannen, vom Sand geschliffene Ruecken laengs zum Wind, kleine Duenen mit steilem Lee
float pfanne(float x, float y) { return smooth(.55f, .61f, aeNoise(x * .017f + 341, y * .017f + 341) * .75f + aeNoise(x * .08f + 347, y * .08f + 347) * .25f); }
float windkante(float x, float y) { const float p = .8f * x - .6f * y, q = .6f * x + .8f * y; return smooth(.55f, .66f, aeNoise(p * .024f + 351, q * .092f + 351) * .8f + aeNoise(p * .1f + 353, q * .1f + 353) * .2f) * smooth(.44f, .58f, aeNoise(x * .014f + 357, y * .014f + 357)); }
float uhrRelief(float x, float y, float netz) {
	const float w = pfanne(x, y), k = windkante(x, y), g = (.8f * x - .6f * y + 9.f * (aeNoise(x * .05f + 361, y * .05f + 361) - .5f)) / 15.f, t = g - std::floor(g);
	const float kamm = 1.7f * smooth(.35f, .62f, aeNoise(x * .033f + 367, y * .033f + 367)) * (t < .76f ? std::pow(t / .76f, 1.5f) : 1 - smooth(.76f, 1.f, t));
	return ((1 - w) * (1 - k) * kamm - .9f * w + k * (1 - w) * (1.7f + 2.1f * aeNoise(x * .06f + 371, y * .06f + 371))) * (.25f + .75f * netz);
}

// Grasmeer, rauer Boden: Steinruecken, die das Gras durchbrechen, Mulden, nasse Stellen
float steinzug(float x, float y) { const float n = aeNoise(x * .021f + 381, y * .021f + 381) * .78f + aeNoise(x * .1f + 383, y * .1f + 383) * .22f; return (1 - smooth(.008f, .034f, std::fabs(n - .5f))) * smooth(.44f, .56f, aeNoise(x * .016f + 387, y * .016f + 387)); }
float sumpf(float x, float y) { return smooth(.57f, .64f, aeNoise(x * .019f + 391, y * .019f + 391) * .76f + aeNoise(x * .087f + 393, y * .087f + 393) * .24f) * (1 - steinzug(x, y)); }
float grasRelief(float x, float y, float netz) {
	const float r = steinzug(x, y), n = sumpf(x, y); float H = -1.5f * smooth(.56f, .74f, aeNoise(x * .045f + 397, y * .045f + 397)) * (1 - r) - .8f * n + .8f * (1 - n) * smooth(.45f, .8f, aeNoise(x * .1f + 399, y * .1f + 399));
	if (r > 0) { const Scholle c = scholle(x / 4.6f, y / 4.6f); const float a = c.q * kTau * 3.f; H += r * (1.5f + 1.5f * c.q + (c.r.x * std::cos(a) + c.r.y * std::sin(a)) * 1.1f - .6f * (1 - smooth(0, .14f, c.d))); } return H * (.25f + .75f * netz);
}

// ------------------------------------------------------------------ Wueste der Uhren: Duenen mit flachem Luv und steilem Lee, Zeugenberge
float uhr(float x, float y) {
	const float p = .8f * x - .6f * y + 26.f * fbm(x * .0085f, y * .0085f, 2, 491), q = .6f * x + .8f * y; float H = 57.f + 8.f * fbm(x * .0038f, y * .0038f, 3, 492);
	{ const float g = p / 92.f, t = g - std::floor(g), s = t < .74f ? std::pow(t / .74f, 1.35f) : sqr(1.f - (t - .74f) / .26f) * (1.f + .6f * (t - .74f) / .26f), amp = (3.2f + 7.2f * smooth(-.35f, .45f, fbm(x * .007f, q * .004f, 2, 493))) * (1 - .88f * pfanne(x, y)); H += amp * s + .13f * std::sin(p * 1.55f + 3.f * fbm(x * .06f, y * .06f, 2, 494)); }
	{ const Cell c = cells(x, y, 196.f, 495); if (c.q > .5f) { const float r = 20.f + 24.f * c.p, e = c.d1 + 6.f * fbm(x * .035f, y * .035f, 3, 496), h = 21.f + 17.f * c.p, f = fbm(x * .02f, y * .02f, 2, 497); H = std::max(H, mix(H, 57.f + h * .52f + f, 1.f - smooth(r + 5.f, r + 12.f, e))); H = std::max(H, mix(H, 57.f + h + f, 1.f - smooth(r - 6.f, r, e))); } } // Zeugenberge mit einem Absatz
	return H;
}

// ------------------------------------------------------------------ Mischung: am Rand die weitergeschriebene Talform, jenseits von rund 430 m allein das Land
float form(float x, float y) { float w[kLands]; landMix(x, y, w); return form(x, y, w); }
float form(float x, float y, const float w[kLands]) {
	static float (*const f[kLands])(float, float) = {nullptr, nebel, kueste, gras, dorn, glas, frost, asche, uhr}; float H = 0, s = 0; for (size_t k = 1; k < kLands; ++k) if (w[k] > 1e-4f) { H += w[k] * f[k](x, y); s += w[k]; } const float r = std::sqrt(x * x + y * y);
	if (s > 1e-3f) H /= s; else { H = landDef(Land::Nebel).base; float d = 1e9f; for (size_t k = 1; k < kLands; ++k) { const V2 m = landDef(Land(k)).mid; const float q = len(V2{x - m.x, y - m.y}); if (q < d) { d = q; H = f[k](x, y); } } }
	const float sh = shore(x, y), t = smooth(306, 436, r); if (t < 1) H = mix(std::min(Terrain::natural(x, y), 122.f), H, t);
	if (sh < 95.f && w[size_t(Land::Kueste)] < .999f) H = mix(kueste(x, y), H, smooth(-2, 95, sh)); // das Meer endet nicht an der Grenze der Laender
	if (sh > 30.f) { const float lo = 10.4f + 1.1f * fbm(x * .03f, y * .03f, 2, 306); if (H < lo + 3.f) H = lo + 3.f * std::exp((H - lo - 3.f) / 3.f); }
	return std::min(H, 192.f);
}
} // namespace aether::land
