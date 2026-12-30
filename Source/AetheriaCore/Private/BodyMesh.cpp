// Menschenkoerper: das Netz zum Zeichnen. Drei Stufen, Haut mit eingebrannten Toenen, Augen, Mund, Wimpern, Naegel, schlichtes Unterkleid.
#include "BodyData.h"
#include <mutex>
#include <unordered_map>

namespace aether {
namespace {
struct Piece { // ein Teil mit eigener Fassung, Ecken nur fuer sich
	std::vector<SkinVertex> v; std::vector<uint32_t> i;
	void tri(uint32_t a, uint32_t b, uint32_t c) { i.push_back(a); i.push_back(b); i.push_back(c); }
	void normals() { for (SkinVertex& q : v) q.n = {}; for (size_t t = 0; t + 2 < i.size(); t += 3) { const V3 n = cross(v[i[t + 1]].p - v[i[t]].p, v[i[t + 2]].p - v[i[t]].p); v[i[t]].n += n; v[i[t + 1]].n += n; v[i[t + 2]].n += n; } for (SkinVertex& q : v) q.n = norm(q.n); }
};
void put(SkinLod& L, const Piece& p, Mat mat, SkinLook look) {
	if (p.i.empty()) return; const uint32_t v0 = uint32_t(L.v.size()), i0 = uint32_t(L.i.size()); L.v.insert(L.v.end(), p.v.begin(), p.v.end()); for (uint32_t k : p.i) L.i.push_back(v0 + k); L.parts.push_back({mat, i0, uint32_t(p.i.size()), uint8_t(look)});
}
void bones(const BodyData& D, uint32_t point, SkinVertex& v) {
	float s = 0; for (size_t q = 0; q < 4; ++q) { v.b[q] = D.bone[point][q]; v.w[q] = float(D.weight[point][q]) / 255; s += v.w[q]; } if (s < 1e-4f) { v.b[0] = uint8_t(BodyBone::Head); v.w[0] = 1; v.w[1] = v.w[2] = v.w[3] = 0; return; } for (float& w : v.w) w /= s;
}
void onBone(int bone, SkinVertex& v) { v.b[0] = uint8_t(bone); v.b[1] = v.b[2] = v.b[3] = 0; v.w[0] = 1; v.w[1] = v.w[2] = v.w[3] = 0; }
void blendBones(const SkinVertex& a, const SkinVertex& b, float t, SkinVertex& o) { // Gewichte zweier Ecken mischen, die staerksten vier bleiben
	float w[kRigBones] = {}; for (int q = 0; q < 4; ++q) { w[a.b[q]] += a.w[q] * (1 - t); w[b.b[q]] += b.w[q] * t; } float s = 0;
	for (int k = 0; k < 4; ++k) { int top = 0; for (int q = 1; q < kRigBones; ++q) if (w[q] > w[top]) top = q; o.b[k] = uint8_t(top); o.w[k] = std::max(0.f, w[top]); s += o.w[k]; w[top] = -1; } for (float& q : o.w) q /= std::max(s, 1e-6f);
}
V3 rgb(Col c) { return {c.r, c.g, c.b}; } Col col(V3 c, float a = 1) { return {sat(c.x), sat(c.y), sat(c.z), a}; }
// Hauer der Orks: zwei gebogene Zaehne aus dem Unterkiefer, sie stehen ueber der Oberlippe und gehen mit dem Kiefer auf und zu. u laeuft von der Wurzel (0) zur Spitze (1)
void hauer(Piece& P, const BodyFit& f, const BodyLook& l, int st) {
	const Xf* face = f.more + kHelpBones; const float S = f.faceScale, lang = (.026f + .009f * l[Shape8::Unterkiefer] + .005f * l[Shape8::Geschlecht]) * S * (1 - .8f * l.kid), dick = (.0052f + .0007f * l[Shape8::Geschlecht]) * S * (1 - .4f * l.kid); const int ns = st == 0 ? 12 : st == 1 ? 6 : 3, nr = st == 0 ? 10 : st == 1 ? 5 : 2;
	for (int s = 0; s < 2; ++s) { // Knochen: 15, 16 Mundwinkel, 17, 18 Oberlippe, 19, 20 Unterlippe
		const float sd = s ? 1.f : -1.f; const V3 ecke = face[15 + s].p, unten = face[19 + s].p, oben = face[17 + s].p; const float y = mix(f.mouth.y, ecke.y, .64f), spalt = mix(mix(unten.z, oben.z, .5f), ecke.z, .5f);
		auto haut = [&](float z) { const SkinSpot q = skinRay(f, {f.mouth.x + .06f, y, z}, {-1, 0, 0}, .12f, zoneBit(Zone::Kopf)); return q.ok() ? q.p.x : f.mouth.x; };
		const float x0 = haut(spalt - .004f * S) - dick * .55f, vorn = std::max(haut(spalt + .006f * S), haut(spalt + .013f * S)) + dick * .55f; const V3 a{x0, y, spalt - .008f * S}, b{std::max(vorn, x0 + dick * .6f) + .001f * S, y + sd * .0025f * S, spalt + lang * .38f}, c{std::max(vorn, x0 + dick * .6f) - .001f * S, y + sd * .0065f * S, spalt + lang}; const uint32_t v0 = uint32_t(P.v.size());
		auto bahn = [&](float t) { return a * sqr(1 - t) + b * (2 * t * (1 - t)) + c * (t * t); };
		for (int j = 0; j <= nr; ++j) { const float t = float(j) / float(nr), r = dick * std::pow(1 - t, .62f) * (1 + .18f * bump(t, 0, .22f, .55f)) + .0002f; const V3 m = bahn(t), d = norm(bahn(std::min(1.f, t + .02f)) - bahn(std::max(0.f, t - .02f))), q = norm(cross(d, {0, 1, 0}), {1, 0, 0}), w = cross(q, d); for (int i = 0; i < ns; ++i) { const float g = kTau * float(i) / float(ns); SkinVertex v; v.p = m + (q * std::cos(g) + w * std::sin(g)) * r; v.c = Col{.72f, .64f, .47f, 1}; v.u = t; v.v = float(i) / float(ns); onBone(kBodyBones + kHelpBones, v); P.v.push_back(v); } }
		for (int j = 0; j < nr; ++j) for (int i = 0; i < ns; ++i) { const uint32_t p = v0 + uint32_t(j * ns + i), n = v0 + uint32_t(j * ns + (i + 1) % ns); P.tri(p, n, n + uint32_t(ns)); P.tri(p, n + uint32_t(ns), p + uint32_t(ns)); }
	}
	P.normals();
}
uint64_t mixKey2(uint64_t h, uint64_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); return h * 0xff51afd7ed558ccdull; }
std::mutex gMeshLock; std::vector<std::pair<uint64_t, std::shared_ptr<const SkinMesh>>> gMeshes;
const uint32_t kCloth[size_t(Volk::Count)] = {0xcbbf9f, 0xd9dcda, 0x9a917c, 0x8f7c60, 0xb9c0a2, 0x84725a, 0xa58d70}; // Leinen, gebleicht, Hanf, Loden, Nesseltuch, Leder, Wolle
} // namespace

void bodyMeshClear() { std::lock_guard<std::mutex> g(gMeshLock); gMeshes.clear(); }
std::shared_ptr<const SkinMesh> bodyMesh(const BodyLook& look, uint32_t hide) {
	const BodyData& D = bodyData(); if (!D.ok) return nullptr; BodyLook l = look; clampBody(l); const uint64_t key = mixKey2(l.key(), hide);
	{ std::lock_guard<std::mutex> g(gMeshLock); for (size_t k = 0; k < gMeshes.size(); ++k) if (gMeshes[k].first == key) { auto hit = gMeshes[k]; gMeshes.erase(gMeshes.begin() + ptrdiff_t(k)); gMeshes.insert(gMeshes.begin(), hit); return hit.second; } }
	const std::shared_ptr<const BodyFit> fit = bodyFit(l); if (!fit) return nullptr; const BodyFit& f = *fit; const BodySkin& S = D.skin;
	auto M = std::make_shared<SkinMesh>(); M->id = "figur"; M->skin = "figur"; M->bones = bodyRig(f);
	const bool under = !(hide & kNoUnder), shortsOn = under && !(hide & zoneBit(Zone::Huefte)), bandOn = under && l[Shape8::Geschlecht] < .3f && !(hide & zoneBit(Zone::Brust));
	auto hidden = [&](uint32_t p) { return (hide >> uint32_t(S.zone[p])) & 1u; }; const bool headOff = (hide & zoneBit(Zone::Kopf)) != 0;
	// Hauttoene je Punkt: Lippen, Lider, Roete. Deckung traegt Haar (ueber .5) und Lippe (unter .5) fuer die Hautdatei
	const auto &mLip = D.m("lip"), &mLid = D.m("lid"), &mRed = D.m("roete"), &mIn = D.m("mundinnen"), &mNail = D.m("nagel"); const V3 skin = rgb(l.skin), lip = rgb(l.lip); const bool deep = l.folk == uint8_t(Volk::Tiefenvolk);
	std::vector<uint8_t> seam(D.nh, 0); { const std::vector<uint32_t>& T0 = D.skinTri[0]; auto in = [&](uint32_t p) { return p < mIn.size() && mIn[p] > 128; }; // Lippenspalt: Lippenpunkte gleich neben dem Mundinnern werden dunkel
		for (size_t t = 0; t + 2 < T0.size(); t += 3) { const bool a = in(T0[t]), b = in(T0[t + 1]), c = in(T0[t + 2]); if ((a || b || c) && !(a && b && c)) for (int k = 0; k < 3; ++k) if (!in(T0[t + size_t(k)])) seam[T0[t + size_t(k)]] = 1; } }
	const V3 blush = deep ? V3{.92f, .80f, 1.10f} : l.folk == uint8_t(Volk::Orks) ? V3{1.04f, .84f, .80f} : V3{1.16f, .74f, .72f}; std::vector<Col> tone(D.nh);
	for (uint32_t k = 0; k < D.nh; ++k) {
		auto m = [&](const std::vector<uint8_t>& q) { return k < q.size() ? float(q[k]) / 255 : 0.f; }; const float li = smooth(.2f, .8f, m(mLip)), red = m(mRed) * l.blush;
		V3 c = skin * mix(V3{1, 1, 1}, blush, sat(red * .85f)); c = c * mix(V3{1, 1, 1}, V3{.88f, .78f, .80f}, m(mLid) * .5f); c = mix(c, lip, li * .82f); if (seam[k]) c = c * V3{.50f, .40f, .40f}; c = mix(c, c * V3{.42f, .20f, .20f}, m(mIn));
		const float hair = std::max(S.scalp[k] * l.crop, l.stubble < 1 ? S.beard[k] * l.stubble * .85f : sat(S.beard[k] * 1.6f) /* unter dem Vollbart geschlossen */); tone[k] = col(c, clampf(.5f + .5f * hair * (1 - li) - .5f * li, 0, 1));
	}
	const V3 cloth = rgb(hex(kCloth[l.folk])); const float mouthX = f.mouth.x;
	std::vector<uint32_t> lidPoints; for (uint32_t k = 0; k < D.nh && k < mLid.size(); ++k) if (mLid[k] > 60) lidPoints.push_back(k);
	for (int st = 0; st < 3; ++st) {
		SkinLod L; L.upTo = st == 0 ? 9.f : st == 1 ? 32.f : 1e9f; const std::vector<uint32_t>& T = D.skinTri[st]; const std::vector<uint8_t>& deck = D.deck[st];
		Piece haut, nagel, mund, auge, wimper, kleid; std::vector<int32_t> at(D.nh);
		auto skinPiece = [&](Piece& P, int kind /* 0 Haut, 1 Nagel, 2 Mund, 3 gemaltes Kleid */) {
			std::fill(at.begin(), at.end(), -1);
			for (size_t t = 0; t < deck.size(); ++t) {
				const uint32_t a = T[t * 3], b = T[t * 3 + 1], c = T[t * 3 + 2]; const uint8_t bits = deck[t]; if (hidden(a) && hidden(b) && hidden(c)) continue;
				const bool covered = ((bits & 1) && shortsOn) || ((bits & 2) && bandOn); const int is = (bits & 8) ? 2 : (bits & 4) ? 1 : covered ? (st == 2 ? 3 : -1) : 0; if (is != kind) continue;
				uint32_t id[3] = {a, b, c}; for (uint32_t& p : id) {
					if (at[p] < 0) { at[p] = int32_t(P.v.size()); SkinVertex v; v.p = f.p[p]; v.n = f.n[p]; v.u = D.card[p].x; v.v = D.card[p].y; v.c = tone[p]; bones(D, p, v);
						if (kind == 1) { v.c = col(rgb(tone[p]) * V3{1.10f, .96f, .95f} + V3{.02f, .015f, .015f}, float(mNail[p]) / 255); }
						else if (kind == 2) { v.u = mouthX - v.p.x; v.v = 0; v.c.a = .5f; }
						else if (kind == 3) { v.c = col(cloth); v.u = .05f; v.v = 0; }
						P.v.push_back(v); }
					p = uint32_t(at[p]); }
				P.tri(id[0], id[1], id[2]);
			}
		};
		skinPiece(haut, 0); skinPiece(nagel, 1); skinPiece(mund, 2); if (st == 2) skinPiece(kleid, 3);
		if (st < 2 && !headOff) { // Zunge und Zaehne, Wimpern
			const uint32_t i0 = D.ab[kPartTongue][0]; auto inner = [&](Piece& P, const std::vector<uint32_t>& tri, int part, Col c, bool both) {
				const uint32_t a0 = D.ab[part][0], n = D.ab[part][1] - a0, v0 = uint32_t(P.v.size()); for (uint32_t k = 0; k < n; ++k) { SkinVertex v; v.p = f.inner[a0 - i0 + k]; v.c = c; v.u = mouthX - v.p.x; bones(D, a0 + k, v); P.v.push_back(v); }
				Piece tmp; tmp.v.assign(P.v.begin() + v0, P.v.end()); for (size_t t = 0; t + 2 < tri.size(); t += 3) tmp.tri(tri[t] - a0, tri[t + 1] - a0, tri[t + 2] - a0); tmp.normals();
				for (uint32_t k = 0; k < n; ++k) P.v[v0 + k].n = tmp.v[k].n; for (uint32_t k : tmp.i) P.i.push_back(v0 + k);
				if (both) { const uint32_t v1 = uint32_t(P.v.size()); for (uint32_t k = 0; k < n; ++k) { SkinVertex v = P.v[v0 + k]; v.n = -v.n; P.v.push_back(v); } for (size_t t = 0; t + 2 < tmp.i.size(); t += 3) P.tri(v1 + tmp.i[t], v1 + tmp.i[t + 2], v1 + tmp.i[t + 1]); }
			};
			inner(mund, D.tongue, kPartTongue, col(V3{.42f, .10f, .09f}, 0), false); inner(mund, D.teeth, kPartTeeth, col(V3{.80f, .74f, .62f}, 1), false);
			inner(wimper, D.lash, kPartLash, col(rgb(l.hair) * .35f, 1), true);
			// Die Wimpern der Vorlage sind breite Karten fuer ein Bild mit Loechern. Ohne Bild waeren sie schwarze Keile: zum Lidrand hin kuerzen, unten staerker. u traegt die Laenge 0 Wurzel .. 1 Spitze
			const Col unten = col(rgb(l.hair) * (.35f * .28f) + rgb(l.skin) * (.50f * .72f), 1);
			for (SkinVertex& v : wimper.v) { float best = 1e9f; V3 root = v.p; for (uint32_t k : lidPoints) { const float d = len2(f.p[k] - v.p); if (d < best) { best = d; root = f.p[k]; } }
				const bool upper = v.p.z > f.eye[v.p.y < 0 ? 0 : 1].z; v.u = sat(std::sqrt(best) / .005f); v.v = upper ? 1.f : 0.f; v.p = root + (v.p - root) * (upper ? .40f : .10f); if (!upper) v.c = unten; } // unten nur ein Hauch: sonst liegt bei dunklem Haar ein schwarzer Balken unter dem Auge
		}
		if (!headOff) for (int s = 0; s < 2; ++s) { // Augaepfel: Kugel mit flacher Woelbung ueber der Iris, uv ist die Augenscheibe
			const int ns = st == 0 ? 24 : st == 1 ? 14 : 8, nr = st == 0 ? 12 : st == 1 ? 7 : 4; const uint32_t v0 = uint32_t(auge.v.size()); const float iris = .47f;
			for (int j = 0; j <= nr; ++j) { const float a = std::pow(float(j) / float(nr), 1.15f) * 1.85f; for (int i = 0; i < ns; ++i) { const float b = float(i) / float(ns) * kTau; const V3 d{std::cos(a), std::sin(a) * std::cos(b), std::sin(a) * std::sin(b)};
				const float sn = a < kPi * .5f ? std::sin(a) : 1.f; SkinVertex v; v.p = f.eye[s] + d * f.eyeR * (1 + .04f * std::max(0.f, 1 - sqr(sn / iris))); v.n = d; v.u = a < kPi * .5f ? d.y / iris : d.y / iris * 3; v.v = a < kPi * .5f ? d.z / iris : d.z / iris * 3; v.c = col(rgb(l.eye), 1); onBone(kBodyBones + kHelpBones + 1 + s, v); auge.v.push_back(v); } }
			for (int j = 0; j < nr; ++j) for (int i = 0; i < ns; ++i) { const uint32_t a = v0 + uint32_t(j * ns + i), b = v0 + uint32_t(j * ns + (i + 1) % ns); auge.tri(a, b + uint32_t(ns), b); auge.tri(a, a + uint32_t(ns), b + uint32_t(ns)); }
		}
		if (st < 2) { // Unterkleid aus der Huelle, am Saum auf die Haut gelegt und dort sauber abgeschnitten
			const uint32_t t0 = D.ab[kPartTights][0]; auto garment = [&](const std::vector<uint32_t>& tri, const std::vector<float>& hem) {
				std::unordered_map<uint32_t, uint32_t> pointAt; std::unordered_map<uint64_t, uint32_t> edgeAt;
				auto pointV = [&](uint32_t k) { const auto it = pointAt.find(k); if (it != pointAt.end()) return it->second; SkinVertex v; const uint32_t np = D.near[k]; const V3 sp = f.p[np], sn = f.n[np]; const float h = dot(f.tights[k] - sp, sn), want = mix(.0022f, std::max(h, .0045f), smooth(0, .03f, hem[k]));
					v.p = f.tights[k] + sn * (want - h); v.u = hem[k]; v.v = 0; v.c = col(cloth); bones(D, t0 + k, v); const uint32_t id = uint32_t(kleid.v.size()); kleid.v.push_back(v); pointAt[k] = id; return id; };
				auto edgeV = [&](uint32_t a, uint32_t b) { const uint64_t e = a < b ? uint64_t(a) << 32 | b : uint64_t(b) << 32 | a; const auto it = edgeAt.find(e); if (it != edgeAt.end()) return it->second; const uint32_t ia = pointV(a), ib = pointV(b); const float t = hem[a] / (hem[a] - hem[b]);
					SkinVertex v = kleid.v[ia]; const SkinVertex& q = kleid.v[ib]; v.p = mix(v.p, q.p, t); v.u = 0; blendBones(kleid.v[ia], q, t, v); const uint32_t id = uint32_t(kleid.v.size()); kleid.v.push_back(v); edgeAt[e] = id; return id; };
				for (size_t t = 0; t + 2 < tri.size(); t += 3) {
					const uint32_t p[3] = {tri[t] - t0, tri[t + 1] - t0, tri[t + 2] - t0}; if (hidden(D.near[p[0]]) && hidden(D.near[p[1]]) && hidden(D.near[p[2]])) continue;
					uint32_t poly[4]; int n = 0; for (int e = 0; e < 3; ++e) { const uint32_t a = p[e], b = p[(e + 1) % 3]; const bool ia = hem[a] >= 0, ib = hem[b] >= 0; if (ia) poly[n++] = pointV(a); if (ia != ib) poly[n++] = edgeV(a, b); }
					if (n >= 3) kleid.tri(poly[0], poly[1], poly[2]); if (n == 4) kleid.tri(poly[0], poly[2], poly[3]);
				}
			};
			if (shortsOn) garment(D.shorts, D.hemShorts); if (bandOn) garment(D.band, D.hemBand); kleid.normals();
		}
		put(L, haut, Mat::Skin, SkinLook::Haut); put(L, nagel, Mat::Skin, SkinLook::Nagel); put(L, mund, Mat::Skin, SkinLook::Mund); put(L, auge, Mat::Eye, SkinLook::Auge); put(L, wimper, Mat::Hair, SkinLook::Wimper); put(L, kleid, Mat::Cloth, SkinLook::Unterkleid);
		if (l.folk == uint8_t(Volk::Orks) && !headOff) { Piece h; hauer(h, f, l, st); put(L, h, Mat::Skin, SkinLook::Hauer); }
		if (L.parts.empty()) { SkinVertex v; v.p = f.rest[size_t(BodyBone::Pelvis)].p; v.n = {0, 0, 1}; onBone(int(BodyBone::Pelvis), v); L.v.assign(3, v); L.i = {0, 1, 2}; L.parts.push_back({Mat::Skin, 0, 3, 0}); } // alles verdeckt: ein Punkt, damit das Netz gueltig bleibt
		M->lod.push_back(std::move(L));
	}
	M->bound(); M->mid = {0, 0, f.height * .5f}; M->radius = std::max(M->radius, f.height * .62f);
	std::lock_guard<std::mutex> g(gMeshLock); gMeshes.insert(gMeshes.begin(), {key, M}); if (gMeshes.size() > 32) gMeshes.pop_back(); return M;
}

void bodyFx(const BodyLook& look, const Face&, BodyFx& fx) {
	BodyLook l = look; clampBody(l); auto n16 = [](float v) { return float(std::clamp(int(std::lround(v * 15)), 0, 15)); }; auto c8 = [](float v) { return float(std::clamp(int(std::lround(std::sqrt(sat(v)) * 255)), 0, 255)); };
	fx.arg[3] = float(l.paintKind) + 16 * float(l.scarKind) + 256 * float(l.folk); fx.arg[0] = 64 * float(std::clamp(int(std::lround(l.browInk * 3)), 0, 3)) + 256 * c8(l.hair.g) + 65536 * c8(l.hair.b);
	fx.arg[1] = n16(l.paint) + 16 * n16(l.scar) + 256 * n16(l.freckle) + 4096 * n16(l[Shape8::Alter] * (1 - l.kid)) + 65536 * c8(l.hair.r);
	fx.arg[2] = c8(l.paintC.r) * 65536 + c8(l.paintC.g) * 256 + c8(l.paintC.b);
}
} // namespace aether
