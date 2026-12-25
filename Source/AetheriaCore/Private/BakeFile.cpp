// Behaelter der gebackenen Dateien: Kopf, Abschnitte, Umordnung der Bytes, Pruefsumme. Web/bild/aew.js liest dasselbe.
#include "Aether/Bake.h"
#include <cstring>

namespace aether {

static_assert(sizeof(BakeHead) == 32 && sizeof(BakePart) == 32);

uint32_t bakeCheck(const uint8_t* d, size_t n) {
	constexpr uint32_t P = 16777619u; uint32_t h[4] = {2166136261u, 2166136262u, 2166136263u, 2166136264u}, q[4]; size_t i = 0;
	for (; i + 16 <= n; i += 16) { std::memcpy(q, d + i, 16); for (int k = 0; k < 4; ++k) h[k] = (h[k] ^ q[k]) * P; }
	for (; i + 4 <= n; i += 4) { std::memcpy(q, d + i, 4); h[i / 4 % 4] = (h[i / 4 % 4] ^ q[0]) * P; }
	for (; i < n; ++i) h[i % 4] = (h[i % 4] ^ d[i]) * P;
	uint32_t r = uint32_t(n); for (const uint32_t k : h) { r = (r ^ k) * P; r ^= r >> 15; } return r;
}

// Zahlen zu B Byte, K je Satz: Unterschied zum Satz davor, Vorzeichen nach unten, dann Byte fuer Byte in eigene Bahnen
template <class T> static void split(const uint8_t* in, size_t n, size_t stride, uint8_t* out, bool delta) {
	constexpr size_t B = sizeof(T); constexpr int S = int(B) * 8 - 1; const size_t K = stride / B;
	for (size_t f = 0; f < K; ++f) { T was = 0; uint8_t* o = out + f * B * n; for (size_t i = 0; i < n; ++i) { T v; std::memcpy(&v, in + i * stride + f * B, B); T z = v; if (delta) { const T d = T(v - was); was = v; z = T(T(d << 1) ^ T(-T(d >> S))); } for (size_t b = 0; b < B; ++b) o[b * n + i] = uint8_t(z >> (8 * b)); } }
}
template <class T> static void merge(const uint8_t* in, size_t n, size_t stride, uint8_t* out, bool delta) {
	constexpr size_t B = sizeof(T); const size_t K = stride / B;
	for (size_t f = 0; f < K; ++f) { T was = 0; const uint8_t* o = in + f * B * n; for (size_t i = 0; i < n; ++i) { T z = 0; for (size_t b = 0; b < B; ++b) z = T(z | T(T(o[b * n + i]) << (8 * b))); if (delta) { was = T(was + T(T(z >> 1) ^ T(-T(z & 1)))); z = was; } std::memcpy(out + i * stride + f * B, &z, B); } }
}
// Ecken als "Zahl der bisherigen - Ecke": 0 ist eine neue Ecke, kleine Zahlen sind eben benutzte. Lauter Einsen: hier faengt ein Bereich an, seine erste Ecke ist 0
template <class T> static void newest(uint8_t* d, size_t n, const std::vector<uint32_t>& starts) {
	T hi = 0; size_t s = 0; for (size_t i = 0; i < n; ++i) { T v; std::memcpy(&v, d + i * sizeof(T), sizeof(T)); T o = T(hi - v); while (s < starts.size() && starts[s] < i) ++s; if (i && s < starts.size() && starts[s] == i && v == 0) { o = T(~T(0)); hi = 1; } else if (v >= hi) hi = T(v + 1); std::memcpy(d + i * sizeof(T), &o, sizeof(T)); }
}
template <class T> static void oldest(uint8_t* d, size_t n) {
	T hi = 0; for (size_t i = 0; i < n; ++i) { T c; std::memcpy(&c, d + i * sizeof(T), sizeof(T)); T v = 0; if (c == T(~T(0))) hi = 1; else { v = T(hi - c); if (v >= hi) hi = T(v + 1); } std::memcpy(d + i * sizeof(T), &v, sizeof(T)); }
}

void BakeWriter::add(const char* name, const void* d, size_t n, size_t stride, BakeCode code, uint32_t a, uint32_t b, const std::vector<uint32_t>& starts) {
	BakePart p; std::memcpy(p.name, name, std::min<size_t>(4, std::strlen(name))); p.a = a; p.b = b; p.code = uint32_t(code); p.n = uint32_t(n); p.stride = uint32_t(stride); p.bytes = uint32_t(n * stride); const uint8_t* s = static_cast<const uint8_t*>(d); std::vector<uint8_t> o(n * stride);
	switch (code) {
		case BakeCode::Raw: if (!o.empty()) std::memcpy(o.data(), s, o.size()); break;
		case BakeCode::Step8: split<uint8_t>(s, n, stride, o.data(), true); break;
		case BakeCode::Step16: split<uint16_t>(s, n, stride, o.data(), true); break;
		case BakeCode::Step32: split<uint32_t>(s, n, stride, o.data(), true); break;
		case BakeCode::Index: { std::vector<uint8_t> t(s, s + n * stride); newest<uint16_t>(t.data(), n * stride / 2, starts); split<uint16_t>(t.data(), n, stride, o.data(), false); break; }
		case BakeCode::Index32: { std::vector<uint8_t> t(s, s + n * stride); newest<uint32_t>(t.data(), n * stride / 4, starts); split<uint32_t>(t.data(), n, stride, o.data(), false); break; }
	}
	parts.push_back(p); body.push_back(std::move(o));
}

std::vector<uint8_t> BakeWriter::file(BakeKind kind) const {
	BakeHead h; h.kind = uint32_t(kind); h.count = uint32_t(parts.size()); std::vector<BakePart> t = parts; size_t at = sizeof(BakeHead) + t.size() * sizeof(BakePart); for (BakePart& p : t) { p.at = uint32_t(at); at += (size_t(p.bytes) + 3) & ~size_t(3); } h.bytes = uint32_t(at);
	std::vector<uint8_t> o(at, 0); if (!t.empty()) std::memcpy(o.data() + sizeof h, t.data(), t.size() * sizeof(BakePart)); for (size_t i = 0; i < t.size(); ++i) if (!body[i].empty()) std::memcpy(o.data() + t[i].at, body[i].data(), body[i].size());
	h.check = bakeCheck(o.data() + sizeof h, at - sizeof h); std::memcpy(o.data(), &h, sizeof h); return o;
}

bool bakeRead(const uint8_t* d, size_t n, BakeKind kind, std::vector<BakeData>& out) {
	out.clear(); BakeHead h; const BakeHead want; if (!d || n < sizeof h) return false; std::memcpy(&h, d, sizeof h); if (std::memcmp(h.magic, want.magic, 4) != 0 || h.kind != uint32_t(kind) || h.bytes > n || h.bytes < sizeof h || h.count > (h.bytes - sizeof h) / sizeof(BakePart)) return false;
	if (bakeCheck(d + sizeof h, h.bytes - sizeof h) != h.check) return false;
	out.resize(h.count); for (uint32_t i = 0; i < h.count; ++i) {
		BakeData& q = out[i]; BakePart& p = q.head; std::memcpy(&p, d + sizeof h + i * sizeof(BakePart), sizeof p); const uint64_t all = uint64_t(p.n) * p.stride; if (all != p.bytes || uint64_t(p.at) + p.bytes > h.bytes) { out.clear(); return false; }
		const uint32_t unit = p.code == uint32_t(BakeCode::Step16) || p.code == uint32_t(BakeCode::Index) ? 2 : p.code == uint32_t(BakeCode::Step32) || p.code == uint32_t(BakeCode::Index32) ? 4 : 1; if (p.stride % unit) { out.clear(); return false; }
		q.v.resize(size_t(all)); const uint8_t* s = d + p.at; if (q.v.empty()) continue;
		switch (BakeCode(p.code)) {
			case BakeCode::Raw: std::memcpy(q.v.data(), s, q.v.size()); break;
			case BakeCode::Step8: merge<uint8_t>(s, p.n, p.stride, q.v.data(), true); break;
			case BakeCode::Step16: merge<uint16_t>(s, p.n, p.stride, q.v.data(), true); break;
			case BakeCode::Step32: merge<uint32_t>(s, p.n, p.stride, q.v.data(), true); break;
			case BakeCode::Index: merge<uint16_t>(s, p.n, p.stride, q.v.data(), false); oldest<uint16_t>(q.v.data(), size_t(all) / 2); break;
			case BakeCode::Index32: merge<uint32_t>(s, p.n, p.stride, q.v.data(), false); oldest<uint32_t>(q.v.data(), size_t(all) / 4); break;
			default: out.clear(); return false;
		}
	}
	return true;
}

} // namespace aether
