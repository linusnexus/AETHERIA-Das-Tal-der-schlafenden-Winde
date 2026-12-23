#include "Aether/Ui.h"

namespace aether {

#include "FontWidths.inc"
static uint32_t nextCp(const std::string& t, size_t& i) { const uint8_t c = uint8_t(t[i++]); if (c < 0x80) return c; uint32_t v = c >= 0xF0 ? c & 7u : c >= 0xE0 ? c & 15u : c & 31u; while (i < t.size() && (uint8_t(t[i]) & 0xC0) == 0x80) v = v << 6 | (uint8_t(t[i++]) & 63u); return v; }
float Ui::width(const std::string& t, float size, bool bold) {
	const short* w = bold ? kWidthB : kWidthM; int n = 0; for (size_t i = 0; i < t.size();) { const uint32_t c = nextCp(t, i); if (c >= 32 && c < 127) { n += w[c - 32]; continue; } int e = 640; for (size_t k = 0; k < std::size(kExtra); ++k) if (kExtra[k] == c) e = w[95 + k]; n += e; } return float(n) * size * .001f;
}
void Ui::tri(V2 a, V2 b, V2 c, Col q) { q.a *= alpha; if (cmd.empty() || cmd.back().count == 0 || cmd.back().first + cmd.back().count != int(v.size())) { UiCmd k; k.first = int(v.size()); cmd.push_back(k); } v.push_back({a.x, a.y, q}); v.push_back({b.x, b.y, q}); v.push_back({c.x, c.y, q}); cmd.back().count += 3; }
void Ui::quad(V2 a, V2 b, V2 c, V2 d, Col q) { tri(a, b, c, q); tri(a, c, d, q); }
void Ui::quad(V2 a, V2 b, V2 c, V2 d, Col ca, Col cb, Col cc, Col cd) { tri(a, b, c, ca); const size_t n = v.size(); ca.a *= alpha; cb.a *= alpha; cc.a *= alpha; cd.a *= alpha; v[n - 3].c = ca; v[n - 2].c = cb; v[n - 1].c = cc; tri(a, c, d, ca); const size_t m = v.size(); v[m - 3].c = ca; v[m - 2].c = cc; v[m - 1].c = cd; }
void Ui::rect(float x, float y, float W, float H, Col c) { quad({x, y}, {x + W, y}, {x + W, y + H}, {x, y + H}, c); }
void Ui::round(float x, float y, float W, float H, float r, Col c) { r = std::min(r, std::min(W, H) * .5f); std::vector<V2> p; for (int k = 0; k < 4; ++k) { const V2 o{k == 1 || k == 2 ? x + W - r : x + r, k >= 2 ? y + H - r : y + r}; const float a0 = kPi + kPi * .5f * float(k); for (int i = 0; i <= 5; ++i) { const float a = a0 + kPi * .5f * float(i) / 5; p.push_back(o + V2{std::cos(a) * r, std::sin(a) * r}); } } const V2 m{x + W * .5f, y + H * .5f}; for (size_t i = 0; i < p.size(); ++i) tri(m, p[i], p[(i + 1) % p.size()], c); }
void Ui::circle(V2 o, float r, Col c, int n) { for (int i = 0; i < n; ++i) { const float a = kTau * float(i) / float(n), b = kTau * float(i + 1) / float(n); tri(o, o + V2{std::cos(a) * r, std::sin(a) * r}, o + V2{std::cos(b) * r, std::sin(b) * r}, c); } }
void Ui::ring(V2 o, float r, float t, float a0, float a1, Col c, int n) { n = std::max(2, int(float(n) * std::fabs(a1 - a0) / kTau) + 1); for (int i = 0; i < n; ++i) { const float a = mix(a0, a1, float(i) / float(n)), b = mix(a0, a1, float(i + 1) / float(n)); const V2 u{std::cos(a), std::sin(a)}, w2{std::cos(b), std::sin(b)}; quad(o + u * (r - t * .5f), o + u * (r + t * .5f), o + w2 * (r + t * .5f), o + w2 * (r - t * .5f), c); } }
void Ui::line(V2 a, V2 b, float t, Col c) { V2 d = b - a; const float l = std::max(1e-4f, len(d)); const V2 n{-d.y / l * t * .5f, d.x / l * t * .5f}; quad(a + n, b + n, b - n, a - n, c); }
void Ui::stroke(const std::vector<V2>& p, float t, Col c, bool taper) { const size_t n = p.size(); if (n < 2) return; V2 l0, r0; for (size_t i = 0; i < n; ++i) { const V2 d = p[std::min(i + 1, n - 1)] - p[i ? i - 1 : 0]; const float l = std::max(1e-4f, len(d)); const float k = float(i) / float(n - 1), q = t * .5f * (taper ? .15f + .85f * std::sin(kPi * std::pow(k, .7f)) : 1.f); const V2 m{-d.y / l * q, d.x / l * q}; const V2 a = p[i] + m, b = p[i] - m; if (i) quad(l0, a, b, r0, c); l0 = a; r0 = b; } }
void Ui::brush(float x, float y, float W, float H, uint32_t seed, Col c) { // lasierter Tuschestrich: weiche Enden, leicht bewegter Rand
	const int n = 18; Col z = c; z.a = 0; const float f = std::min(H * .30f, 20 * s), e = std::min(W * .24f, H * 1.5f); V2 p[4]; Col q0 = z; for (int i = 0; i <= n; ++i) { const float u = float(i) / n, xx = x + W * u, k = smooth(0, e, std::min(xx - x, x + W - xx)), j = (hash2(i, 1, seed) - .5f) * f * .5f, l = (hash2(i, 2, seed) - .5f) * f * .5f, sq = (1 - k) * H * .16f; const V2 r[4] = {{xx, y + sq + j - f * .3f}, {xx, y + sq + f + j}, {xx, y + H - sq - f + l}, {xx, y + H - sq + l + f * .3f}}; Col q1 = c; q1.a *= k; if (i) { quad(p[0], r[0], r[1], p[1], z, z, q1, q0); quad(p[1], r[1], r[2], p[2], q0, q1, q1, q0); quad(p[2], r[2], r[3], p[3], q0, q1, z, z); } for (int m = 0; m < 4; ++m) p[m] = r[m]; q0 = q1; }
}
void Ui::cloth(float x, float y, float W, float H, float a, bool hang) {
	const Col c = srgb(ink::Cloth, a), d = srgb(ink::Deep, a), lin = srgb(ink::Linen, .045f * a), red = srgb(ink::Red, .95f * a); const V2 p0{x, y}, p1{x + W, y}, p2{x + W, y + H}, p3{x, y + H};
	quad(p0, p1, p2, p3, c, c, d, d); for (float yy = y + 9 * s; yy < y + H - 4 * s; yy += 9 * s) rect(x, yy, W, std::max(1.f, s), lin); // Schussfaeden
	rect(x + 9 * s, y, 2.5f * s, H, red); rect(x + 15 * s, y, std::max(1.f, 1.2f * s), H, srgb(ink::Linen, .35f * a)); // Webkante
	if (!hang) return; const float st = 11 * s; const int n = std::max(1, int(W / st)); for (int i = 0; i <= n; ++i) { const float u = float(i) / float(n), xx = x + 2 * s + (W - 4 * s) * u, L = (15 + 9 * hash2(i, 3, uint32_t(W))) * s, sw = (hash2(i, 5, uint32_t(H)) - .5f) * 5 * s; line({xx, y + H - s}, {xx + sw, y + H + L}, 2.2f * s, i % 6 == 1 ? red : srgb(0x33505f, a)); }
}
void Ui::thread(const std::vector<V2>& p, float t, Col c) { Col dk = c; dk.r *= .55f; dk.g *= .5f; dk.b *= .5f; dk.a *= .8f; std::vector<V2> q = p; for (V2& k : q) k = k + V2{t * .35f, t * .45f}; stroke(q, t * 1.05f, dk); stroke(p, t, c); }
void Ui::knot(V2 o, float r, Col c) { Col dk = c; dk.r *= .6f; dk.g *= .55f; dk.b *= .55f; circle(o + V2{r * .18f, r * .22f}, r, dk, 16); circle(o, r, c, 16); Col li = mix(c, srgb(0xffffff), .35f); li.a = c.a * .8f; ring(o, r * .52f, r * .22f, kPi * .9f, kPi * 1.75f, li, 12); }
void Ui::text(const std::string& t, float x, float y, float size, Col c, int align, bool bold, bool shadow) { if (t.empty()) return; if (shadow) { UiCmd k; k.text = t; k.x = x + std::max(1.f, size * .06f); k.y = y + std::max(1.f, size * .06f); k.size = size; k.c = srgb(ink::Deep, .8f * c.a * alpha); k.align = align; k.bold = bold; cmd.push_back(k); } UiCmd k; k.text = t; k.x = x; k.y = y; k.size = size; k.c = c; k.c.a *= alpha; k.align = align; k.bold = bold; cmd.push_back(k); }
float Ui::wrap(const std::string& t, float x, float y, float W, float size, Col c, float lead, bool draw, bool mid) {
	float yy = y; std::string l; size_t i = 0; auto flush = [&] { if (draw) text(l, mid ? x + W * .5f : x, yy, size, c, mid ? 1 : 0, false, mid); yy += size * lead; l.clear(); };
	while (i < t.size()) { if (t[i] == '\n') { flush(); ++i; continue; } size_t e = i; while (e < t.size() && t[e] != ' ' && t[e] != '\n') ++e; const std::string word = t.substr(i, e - i); if (!l.empty() && width(l + " " + word, size) > W) flush(); if (!l.empty()) l += ' '; l += word; i = e; while (i < t.size() && t[i] == ' ') ++i; } if (!l.empty()) flush(); return yy - y;
}
float Ui::key(const std::string& label, float x, float y, float size, bool mid) { // Holzknebel mit eingebranntem Zeichen
	const float W = std::max(size * 1.4f, width(label, size * .86f, true) + size * .8f), H = size * 1.4f; if (mid) x -= W * .5f; round(x, y + size * .11f, W, H, size * .34f, srgb(ink::Deep, .75f)); round(x, y, W, H, size * .34f, srgb(0xc59a63)); round(x + size * .08f, y + size * .06f, W - size * .16f, H - size * .2f, size * .28f, srgb(0xe8cd9f)); text(label, x + W * .5f, y + H * .5f - size * .49f, size * .86f, srgb(0x2a2019), 1, true); return W;
}
void Ui::icon(Power p, V2 o, float r, Col c) {
	auto arc = [&](V2 q, float R, float a0, float a1, float t) { std::vector<V2> l; for (int i = 0; i <= 14; ++i) { const float a = mix(a0, a1, float(i) / 14); l.push_back(q + V2{std::cos(a) * R, std::sin(a) * R}); } stroke(l, t, c, true); }; const float t = r * .20f;
	switch (p) {
	case Power::Wind: arc(o + V2{-r * .1f, r * .1f}, r * .75f, kPi * .9f, kTau * .98f, t * 1.3f); arc(o + V2{r * .1f, r * .25f}, r * .42f, kPi * 1.05f, kTau * 1.18f, t); break;
	case Power::Water: { std::vector<V2> l; for (int i = 0; i <= 20; ++i) { const float a = kTau * float(i) / 20; const float k = std::pow(.5f - .5f * std::cos(a), .8f); l.push_back(o + V2{std::sin(a) * r * .52f * k, -std::cos(a) * r * .72f + r * .05f}); } for (size_t i = 0; i + 1 < l.size(); ++i) tri(o + V2{0, r * .25f}, l[i], l[i + 1], c); break; }
	case Power::Root: line(o + V2{0, r * .75f}, o + V2{0, -r * .1f}, t * 1.2f, c); arc(o + V2{r * .62f, r * .05f}, r * .62f, kPi, kPi * 1.6f, t); arc(o + V2{-r * .62f, r * .05f}, r * .62f, kTau, kPi * 1.4f, t); line(o + V2{0, 0}, o + V2{0, -r * .8f}, t * .8f, c); break;
	case Power::Frost: for (int i = 0; i < 6; ++i) { const float a = kTau * float(i) / 6 + kPi / 6; const V2 d{std::cos(a), std::sin(a)}, n{-d.y, d.x}; line(o, o + d * (r * .82f), t * .6f, c); line(o + d * (r * .5f), o + d * (r * .68f) + n * (r * .2f), t * .45f, c); line(o + d * (r * .5f), o + d * (r * .68f) - n * (r * .2f), t * .45f, c); } break;
	case Power::Thread: { std::vector<V2> l; for (int i = 0; i <= 16; ++i) { const float k = float(i) / 16; l.push_back(o + V2{mix(-r * .8f, r * .55f, k), mix(r * .7f, -r * .55f, k) + std::sin(k * kPi) * r * .28f}); } stroke(l, t * .7f, c); ring(o + V2{r * .58f, -r * .58f}, r * .2f, t * .6f, 0, kTau, c); break; }
	case Power::Stone: { V2 q[6]; for (int i = 0; i < 6; ++i) { const float a = kTau * float(i) / 6 + .25f; q[i] = o + V2{std::cos(a) * r * .72f, std::sin(a) * r * .6f + r * .12f}; } for (int i = 1; i < 5; ++i) tri(q[0], q[i], q[i + 1], c); line(o + V2{-r * .5f, -r * .75f}, o + V2{0, -r * .95f}, t * .6f, c); line(o + V2{r * .5f, -r * .75f}, o + V2{0, -r * .95f}, t * .6f, c); break; }
	case Power::Ember: for (float sg : {-1.f, 1.f}) { tri(o, o + V2{sg * r * .85f, -r * .65f}, o + V2{sg * r * .7f, r * .12f}, c); tri(o + V2{0, r * .05f}, o + V2{sg * r * .6f, r * .2f}, o + V2{sg * r * .3f, r * .72f}, c); } break;
	default: arc(o + V2{-r * .5f, 0}, r * .35f, -kPi * .32f, kPi * .32f, t * .8f); arc(o + V2{-r * .5f, 0}, r * .78f, -kPi * .32f, kPi * .32f, t * .9f); arc(o + V2{-r * .5f, 0}, r * 1.2f, -kPi * .32f, kPi * .32f, t); circle(o + V2{-r * .5f, 0}, r * .12f, c, 12); break;
	}
}

} // namespace aether
