// Landkarte: legt Fluesse und Wege ins Land um das Tal (Private/Land/Ways.inl) und zeichnet eine schattierte Karte.
// aether_landkarte --wege <Ways.inl>   rechnet die Linien neu     --dazu <Ways.inl> legt nur die Wege, die in kRoads hinten dazugekommen sind, und laesst jede alte Zeile stehen
//    aether_landkarte <karte.ppm> [plaetze.txt] [x0 y0 halb]   zeichnet
#include "../../Source/AetheriaCore/Private/Land/Land.h"
#include "Aether/Outer.h"
#include "Aether/Terrain.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
#include <string>
using namespace aether; using namespace aether::land;

static constexpr int N = 512, W = N + 1; static constexpr float C = 5.f; // Raster der Wegsuche
static float X(int i) { return float(i) * C - kLandHalf; }
static int I(float x) { return std::clamp(int(std::lround((x + kLandHalf) / C)), 0, N); }
struct Net { std::vector<float> H = std::vector<float>(size_t(W * W)), wet = std::vector<float>(size_t(W * W), 0); std::vector<uint8_t> way = std::vector<uint8_t>(size_t(W * W), 0), shut = std::vector<uint8_t>(size_t(W * W), 0); };
static size_t K(int i, int j) { return size_t(j * W + i); }
template <class F> static std::vector<V2> route(V2 a, V2 b, F&& cost) { // Dijkstra mit 16 Richtungen
	static const int D[16][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}, {2, 1}, {1, 2}, {-2, 1}, {-1, 2}, {2, -1}, {1, -2}, {-2, -1}, {-1, -2}}; std::vector<float> c(size_t(W * W), 1e9f); std::vector<int> prev(size_t(W * W), -1); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> q;
	const int s = int(K(I(a.x), I(a.y))), t = int(K(I(b.x), I(b.y))); c[size_t(s)] = 0; q.push({0, s}); while (!q.empty()) { const auto [d, k] = q.top(); q.pop(); if (d > c[size_t(k)]) continue; if (k == t) break; const int i = k % W, j = k / W; for (const auto& e : D) { const int x = i + e[0], y = j + e[1]; if (x < 0 || y < 0 || x > N || y > N) continue; const float n = d + cost(k, int(K(x, y)), C * std::sqrt(float(e[0] * e[0] + e[1] * e[1]))); if (n < c[K(x, y)]) { c[K(x, y)] = n; prev[K(x, y)] = k; q.push({n, int(K(x, y))}); } } }
	std::vector<V2> o; for (int k = t; k >= 0; k = prev[size_t(k)]) o.push_back({X(k % W), X(k / W)}); std::reverse(o.begin(), o.end()); o.front() = a; o.back() = b; return o;
}
static std::vector<V2> soft(std::vector<V2> p, float step) { // runde Kurven, gleiche Abstaende
	for (int it = 0; it < 14; ++it) { std::vector<V2> q = p; for (size_t k = 1; k + 1 < p.size(); ++k) q[k] = (p[k - 1] + p[k] * 2.f + p[k + 1]) * .25f; p = q; } std::vector<V2> o{p[0]}; float L = 0; for (size_t k = 1; k < p.size(); ++k) L += len(p[k] - p[k - 1]); const int n = std::max(1, int(std::lround(L / step))); const float d = L / float(n); float need = d; for (size_t k = 1; k < p.size(); ++k) { V2 a = p[k - 1]; float l = len(p[k] - a); while (l >= need && int(o.size()) < n) { a = a + (p[k] - a) * (need / l); o.push_back(a); l = len(p[k] - a); need = d; } need -= l; } o.push_back(p.back()); return o;
}
static float at(const std::vector<float>& f, float x, float y) { const float gx = clampf((x + kLandHalf) / C, 0, N - .001f), gy = clampf((y + kLandHalf) / C, 0, N - .001f); const int i = int(gx), j = int(gy); const float u = gx - float(i), v = gy - float(j); return mix(mix(f[K(i, j)], f[K(i + 1, j)], u), mix(f[K(i, j + 1)], f[K(i + 1, j + 1)], u), v); }

static std::vector<float> alt(const char* file, const char* name, std::string& text) { // Zahlen einer Tabelle aus Ways.inl
	if (text.empty()) if (FILE* f = fopen(file, "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) text.append(b, n); fclose(f); } std::vector<float> o; size_t i = text.find(std::string(name) + "[]"); if (i == std::string::npos) return o; i = text.find('{', i) + 1; if (const size_t z = text.find("//", i); z < text.find_first_of("0123456789", i)) i = text.find('\n', i);
	const size_t e = text.find('}', i); while (i < e) { char* q = nullptr; const float v = strtof(text.c_str() + i, &q); if (q == text.c_str() + i) { ++i; continue; } o.push_back(v); i = size_t(q - text.c_str()); while (i < e && text[i] != ',') ++i; ++i; } return o;
}
static int lines(const char* file, bool dazu) {
	std::vector<int> rn; std::vector<float> rp; Net g; lay({}, {}, {}, {}); for (int j = 0; j <= N; ++j) for (int i = 0; i <= N; ++i) g.H[K(i, j)] = shaped(X(i), X(j), false);
	struct R { V2 a, b; float w0, w1; }; const R rs[] = {{{-214, 652}, {-850, 372}, 2.2f, 5.5f}, {{-196, -664}, {-906, -334}, 2.f, 5.f}, {{232, -560}, {30, -1196}, 1.8f, 4.f}};
	std::string text; std::vector<int> wa; std::vector<float> wv; if (dazu) { for (float v : alt(file, "kRiverLen", text)) rn.push_back(int(v)); rp = alt(file, "kRiverPts", text); for (float v : alt(file, "kWayLen", text)) wa.push_back(int(v)); wv = alt(file, "kWayPts", text); int n = 0; for (int k : wa) n += k * 3; printf("%zu Fluesse, %zu Wege, %d von %zu Zahlen\n", rn.size(), wa.size(), n, wv.size()); if (n != int(wv.size())) return 1; }
	if (!dazu) for (const R& r : rs) {
		std::vector<V2> p = soft(route(r.a, r.b, [&](int a, int b, float ds) { const float h = g.H[size_t(b)], up = h - g.H[size_t(a)]; float c = ds * (1.f + .045f * std::max(0.f, h - 9.f)) + 7.f * std::max(0.f, up); for (const LandSite& s : landSites()) if (s.r > 9 && len(V2{X(b % W), X(b / W)} - s.p) < s.r + 16) c += ds * 30; return c; }), 9.f); float z = at(g.H, p[0].x, p[0].y) - .8f; const int n = int(p.size()); std::vector<float> zs; for (V2 q : p) { z = std::min(z - .012f, at(g.H, q.x, q.y) - .9f); zs.push_back(std::max(z, kSeaZ)); } for (int it = 0; it < 30; ++it) for (int k = 1; k + 1 < n; ++k) zs[size_t(k)] = std::min(zs[size_t(k)], (zs[size_t(k - 1)] + zs[size_t(k + 1)]) * .5f + .02f);
		for (int k = n - 2; k >= 0; --k) zs[size_t(k)] = std::max(zs[size_t(k)], zs[size_t(k + 1)] + (zs[size_t(k + 1)] > kSeaZ ? .01f : 0)); rn.push_back(n); for (int k = 0; k < n; ++k) for (float v : {p[size_t(k)].x, p[size_t(k)].y, zs[size_t(k)], mix(r.w0, r.w1, float(k) / float(n - 1))}) rp.push_back(v); printf("Fluss: %d Punkte, %.0f bis %.0f m\n", n, double(zs[0]), double(zs.back()));
	}
	lay(rn, rp, wa, wv); Terrain t; t.generate();
	for (int j = 0; j <= N; ++j) for (int i = 0; i <= N; ++i) { const float x = X(i), y = X(j); const size_t k = K(i, j); const bool in = std::fabs(x) < 319 && std::fabs(y) < 319; g.H[k] = in ? t.height(x, y) : shaped(x, y, dazu); if (dazu) if (const WayHit q = wayAt(x, y); q.d < q.w + 1.8f) g.way[k] = 1; const float w = in && x * x + y * y < 260 * 260 ? -1e9f : seaAt(x, y); if (w > -1e8f && w > g.H[k]) g.wet[k] = w - g.H[k]; if (in) for (const auto& l : t.streams) if (const PolyHit q = Terrain::nearest(l, x, y); q.d < q.w + 1.5f) g.shut[k] = 1; if (g.H[k] < 4 && !in) g.shut[k] = 1; if (lavaAt(x, y) > g.H[k]) g.shut[k] = 1; }
	std::vector<int> wn; std::vector<float> wp; int bad = 0; float total = 0;
	size_t nr = 0; for (const auto& via : roads()) { if (nr++ < wa.size()) continue;
		std::vector<V3> line; for (size_t s = 1; s < via.size(); ++s) {
			const LandSite &A = *landSite(via[s - 1]), &B = *landSite(via[s]);
			const std::vector<V2> p = soft(route(A.p, B.p, [&](int a, int b, float ds) { const float sl = std::fabs(g.H[size_t(b)] - g.H[size_t(a)]) / ds, x = X(b % W), y = X(b / W), in = x * x + y * y < 262 * 262; float c = ds * (1.f + 2.6f * sqr(sl / .25f) + 34.f * std::max(0.f, sl - .33f)); if (in > 0 && sl > .36f) c += ds * 400 * (sl - .30f); if (g.way[size_t(b)]) c *= .42f; if (g.shut[size_t(b)]) c += ds * 300; if (g.wet[size_t(b)] > 0) c += ds * (g.wet[size_t(b)] > 1.6f ? 160.f : 14.f); for (const LandSite& q : landSites()) if (q.r > 13 && &q != &A && &q != &B && len(V2{x, y} - q.p) < q.r + 12) c += ds * 8; return c; }), 7.f);
			const int n = int(p.size()); std::vector<float> d(size_t(n), 0), z, fix(size_t(n), 1e9f); for (int k = 1; k < n; ++k) d[size_t(k)] = d[size_t(k - 1)] + len(p[size_t(k)] - p[size_t(k - 1)]);
			for (V2 q : p) z.push_back(at(g.H, q.x, q.y)); for (int it = 0; it < 5; ++it) { std::vector<float> o = z; for (int k = 1; k + 1 < n; ++k) o[size_t(k)] = (z[size_t(k - 1)] + 2 * z[size_t(k)] + z[size_t(k + 1)]) * .25f; z = o; }
			for (int k = 0; k < n; ++k) { const V2 q = p[size_t(k)]; if (dot(q, q) < 258 * 258) fix[size_t(k)] = at(g.H, q.x, q.y); else if (at(g.wet, q.x, q.y) > .05f) { const float w = seaAt(q.x, q.y); if (w > -1e8f) fix[size_t(k)] = w - .22f; } } if (A.r > 0) fix[0] = A.z; if (B.r > 0) fix[size_t(n - 1)] = B.z;
			float lim = .29f; for (int i = 0; i < n; ++i) for (int k = i + 1; k < n; ++k) if (fix[size_t(i)] < 1e8f && fix[size_t(k)] < 1e8f && dot(p[size_t(i)], p[size_t(i)]) > 258 * 258) lim = std::max(lim, std::fabs(fix[size_t(i)] - fix[size_t(k)]) / (d[size_t(k)] - d[size_t(i)]) + .005f); if (lim > .345f) { ++bad; printf("STEIL %.2f  %s - %s (%.0f m)\n", double(lim), A.id, B.id, double(d.back())); } lim = std::min(lim, .6f);
			for (int pass = 0; pass < 2; ++pass) for (int k = 0; k < n; ++k) { float lo = -1e9f, hi = 1e9f; for (int i = 0; i < n; ++i) if (fix[size_t(i)] < 1e8f) { const float s2 = lim * std::fabs(d[size_t(k)] - d[size_t(i)]); lo = std::max(lo, fix[size_t(i)] - s2); hi = std::min(hi, fix[size_t(i)] + s2); } z[size_t(k)] = lo > hi ? (lo + hi) * .5f : clampf(z[size_t(k)], lo, hi); }
			std::vector<float> lo = z, hi = z; for (int k = 1; k < n; ++k) { const float s2 = lim * (d[size_t(k)] - d[size_t(k - 1)]); lo[size_t(k)] = std::min(lo[size_t(k)], lo[size_t(k - 1)] + s2); hi[size_t(k)] = std::max(hi[size_t(k)], hi[size_t(k - 1)] - s2); } for (int k = n - 2; k >= 0; --k) { const float s2 = lim * (d[size_t(k + 1)] - d[size_t(k)]); lo[size_t(k)] = std::min(lo[size_t(k)], lo[size_t(k + 1)] + s2); hi[size_t(k)] = std::max(hi[size_t(k)], hi[size_t(k + 1)] - s2); }
			total += d.back(); for (int k = line.empty() ? 0 : 1; k < n; ++k) line.push_back({p[size_t(k)].x, p[size_t(k)].y, (lo[size_t(k)] + hi[size_t(k)]) * .5f});
			for (int j = 0; j <= N; ++j) for (int i = 0; i <= N; ++i) { const V2 q{X(i), X(j)}; bool near = false; for (int k = 0; k < n && !near; k += 6) near = std::fabs(p[size_t(k)].x - q.x) < 80 && std::fabs(p[size_t(k)].y - q.y) < 80; if (!near || dot(q, q) < 258 * 258) continue; Band b; float best = 1e9f; for (int k = 0; k + 1 < n; ++k) { const V2 u = p[size_t(k + 1)] - p[size_t(k)]; const float tt = sat(dot(q - p[size_t(k)], u) / std::max(1e-4f, dot(u, u))), e = len(q - p[size_t(k)] - u * tt); if (e < 58) b.cone(std::max(0.f, e - 2.4f), mix((lo[size_t(k)] + hi[size_t(k)]) * .5f, (lo[size_t(k + 1)] + hi[size_t(k + 1)]) * .5f, tt), .8f, 48.f); best = std::min(best, e); } if (best < 58) g.H[K(i, j)] = b.in(g.H[K(i, j)]); if (best < 3.6f) g.way[K(i, j)] = 1; }
		}
		wn.push_back(int(line.size())); for (V3 q : line) { wp.push_back(q.x); wp.push_back(q.y); wp.push_back(q.z); }
	}
	if (dazu) { // hinten anhaengen, der alte Text bleibt Zeichen fuer Zeichen
		char b[64]; std::string l, p; for (int n : wn) l += ", " + std::to_string(n); for (size_t k = 0; k < wp.size(); ++k) { snprintf(b, sizeof b, "%s%.2ff,%s", k % 18 == 0 ? "\t" : "", double(wp[k]), k % 18 == 17 || k + 1 == wp.size() ? "\n" : " "); p += b; } text.insert(text.rfind("};"), p); text.insert(text.find("};", text.find("kWayLen[]")), l);
		FILE* f = fopen(file, "wb"); if (!f) return 1; fwrite(text.data(), 1, text.size(), f); fclose(f); printf("%zu Wege dazu, %.0f m, %d zu steil\n", wn.size(), double(total), bad); return 0; }
	FILE* f = fopen(file, "w"); if (!f) return 1; fprintf(f, "// Erzeugt von Tests/tools/landkarte.cpp (aether_landkarte --wege). Nicht von Hand aendern.\n"); auto put = [&](const char* name, const std::vector<int>& n, const char* pts, const std::vector<float>& p, int per, const char* what) { fprintf(f, "static const int %s[] = {", name); for (size_t k = 0; k < n.size(); ++k) fprintf(f, "%s%d", k ? ", " : "", n[k]); fprintf(f, "};\nstatic const float %s[] = { // %s\n", pts, what); for (size_t k = 0; k < p.size(); ++k) fprintf(f, "%s%.2ff,%s", k % size_t(per * 6) == 0 ? "\t" : "", double(p[k]), k % size_t(per * 6) == size_t(per * 6 - 1) || k + 1 == p.size() ? "\n" : " "); fprintf(f, "};\n"); };
	put("kRiverLen", rn, "kRiverPts", rp, 4, "x, y, Spiegel, halbe Breite"); put("kWayLen", wn, "kWayPts", wp, 3, "x, y, Hoehe"); fclose(f); printf("%zu Wege, %.1f km, %d zu steil\n", wn.size(), double(total / 1000), bad); return 0;
}

int main(int c, char** v) {
	if (c > 2 && !strcmp(v[1], "--wege")) return lines(v[2], false); if (c > 2 && !strcmp(v[1], "--dazu")) return lines(v[2], true); if (c < 2) return 2; const float x0 = c > 5 ? float(atof(v[3])) : 0, y0 = c > 5 ? float(atof(v[4])) : 0, half = c > 5 ? float(atof(v[5])) : kLandHalf; const int P = 1400; const float m = 2 * half / float(P); Terrain t; t.generate(); std::vector<float> h(size_t((P + 2) * (P + 2))); auto Hh = [&](float x, float y) { return outerAt(x, y) ? outland(x, y) : t.height(x, y); };
	for (int j = 0; j < P + 2; ++j) for (int i = 0; i < P + 2; ++i) h[size_t(j * (P + 2) + i)] = Hh(x0 - half + float(i) * m, y0 + half - float(j) * m); FILE* f = fopen(v[1], "wb"); fprintf(f, "P6 %d %d 255\n", P, P); const V3 L = norm(V3{-.55f, .6f, .62f});
	for (int j = 0; j < P; ++j) for (int i = 0; i < P; ++i) {
		const float x = x0 - half + (float(i) + .5f) * m, y = y0 + half - (float(j) + .5f) * m, a = h[size_t(j * (P + 2) + i)], b = h[size_t(j * (P + 2) + i + 1)], d = h[size_t((j + 1) * (P + 2) + i)]; const V3 n = norm({a - b, d - a, m}); Col q = landTint(x, y, a, n); if (!outerAt(x, y) && x * x + y * y < 270 * 270) q = mix(hex(0x7d9458), hex(0x8a8f98), 1 - smooth(.64f, .8f, n.z)); const float s = .35f + .85f * std::max(0.f, dot(n, L)); q = q * s; const float w = seaAt(x, y), l = lavaAt(x, y); if (w > a && x * x + y * y > 262 * 262) q = mix(hex(0x4fa3a8), hex(0x1d4f6b), sat((w - a) / 5)); if (l > a) q = hex(0xff7a1e); if (a < 0) q = hex(0xdfe8f2); if (const WayHit k = wayAt(x, y); k.d < k.w + .8f) q = mix(q, hex(0xf2e2b8), .8f);
		auto B = [](float e) { return uint8_t(255.f * std::pow(sat(e), 1.f / 2.2f)); }; const uint8_t o[3] = {B(q.r), B(q.g), B(q.b)}; fwrite(o, 1, 3, f); }
	fclose(f); if (c > 2) { f = fopen(v[2], "w"); for (const LandSite& s : landSites()) fprintf(f, "%s %s %.1f %.1f %.1f %.1f\n", s.id, s.kind, double((s.p.x - x0 + half) / m), double((y0 + half - s.p.y) / m), double(s.r / m), double(s.z)); fclose(f); } return 0;
}
