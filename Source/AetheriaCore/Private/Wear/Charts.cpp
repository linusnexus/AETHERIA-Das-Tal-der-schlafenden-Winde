// Karten des Koerpers: Strahlen aus dem Innern, auf denen Kleider als Abstand liegen
#include "Build.h"
#include <cstring>

namespace aether {
Bind mixBind(const Bind* k, const float* w, int n) {
	uint8_t id[32]; float a[32]; int m = 0;
	for (int i = 0; i < n; ++i) for (int q = 0; q < 4; ++q) { const float x = w[i] * k[i].w[q]; if (x <= 1e-5f) continue; int f = 0; while (f < m && id[f] != k[i].b[q]) ++f; if (f == m) { if (m == 32) continue; id[m] = k[i].b[q]; a[m++] = 0; } a[f] += x; }
	Bind r; r.w[0] = 0; float s = 0; for (int q = 0; q < 4 && m > 0; ++q) { int b = 0; for (int i = 1; i < m; ++i) if (a[i] > a[b]) b = i; if (a[b] <= 1e-5f) break; r.b[q] = id[b]; r.w[q] = a[b]; s += a[b]; a[b] = -1; }
	if (s <= 0) { r.b[0] = uint8_t(BodyBone::Pelvis); r.w[0] = 1; return r; } for (float& x : r.w) x /= s; return r;
}
Bind skinBind(const SkinSpot& s) { SkinVertex v; spotWeights(s, v); Bind k; for (int q = 0; q < 4; ++q) { k.b[q] = v.b[q] >= kWearBones ? uint8_t(BodyBone::Head) : v.b[q]; k.w[q] = v.w[q]; } const float one = 1; return mixBind(&k, &one, 1); }

float ChartMap::pick(const std::vector<float>& f, float u, float v) const {
	const float a = (u - std::floor(u)) * float(nu), b = rowOf(v); const int i = int(a), j = std::min(int(b), nv - 2); const float x = a - float(i), y0 = b - float(j); float row[4];
	auto cub = [](float p, float q, float r1, float s, float t) { return q + .5f * t * (r1 - p + t * (2 * p - 5 * q + 4 * r1 - s + t * (3 * (q - r1) + s - p))); };
	for (int e = 0; e < 4; ++e) { const int J = std::clamp(j + e - 1, 0, nv - 1); row[e] = cub(f[at(i - 1, J)], f[at(i, J)], f[at(i + 1, J)], f[at(i + 2, J)], x); }
	return cub(row[0], row[1], row[2], row[3], y0);
}
template <class F> static auto lerp4(const ChartMap& M, float u, float v, F f) { const float a = (u - std::floor(u)) * float(M.nu), b = M.rowOf(v); const int i = int(a), j = std::min(int(b), M.nv - 2); const float x = a - float(i), y = b - float(j); return mix(mix(f(M.at(i, j)), f(M.at(i + 1, j)), x), mix(f(M.at(i, j + 1)), f(M.at(i + 1, j + 1)), x), y); }
V3 ChartMap::origin(float u, float v) const { return lerp4(*this, u, v, [&](size_t i) { return o[i]; }); }
V3 ChartMap::dir(float u, float v) const { return norm(lerp4(*this, u, v, [&](size_t i) { return d[i]; })); }
Bind ChartMap::bind(float u, float v) const { const float a = (u - std::floor(u)) * float(nu), b = rowOf(v); const int i = int(a), j = std::min(int(b), nv - 2); const float x = a - float(i), z = b - float(j); const Bind q[4] = {k[at(i, j)], k[at(i + 1, j)], k[at(i, j + 1)], k[at(i + 1, j + 1)]}; const float w[4] = {(1 - x) * (1 - z), x * (1 - z), (1 - x) * z, x * z}; return mixBind(q, w, 4); }

namespace {
constexpr uint32_t zb(Zone z) { return zoneBit(z); }
constexpr uint32_t kTrunkZ = zb(Zone::Brust) | zb(Zone::Bauch) | zb(Zone::Huefte), kThighZ = zb(Zone::OberschenkelL) | zb(Zone::OberschenkelR), kArmZ[2] = {zb(Zone::OberarmL) | zb(Zone::UnterarmL) | zb(Zone::HandL), zb(Zone::OberarmR) | zb(Zone::UnterarmR) | zb(Zone::HandR)}, kLegZ[2] = {zb(Zone::OberschenkelL) | zb(Zone::UnterschenkelL) | zb(Zone::FussL), zb(Zone::OberschenkelR) | zb(Zone::UnterschenkelR) | zb(Zone::FussR)};
void setup(ChartMap& M, int nu, int nv, float v0, float v1) { M.nu = nu; M.nv = nv; M.v0 = v0; M.v1 = v1; const size_t n = size_t(nu * nv); M.o.resize(n); M.d.resize(n); M.r.assign(n, -1); M.k.resize(n); }
void fillGaps(ChartMap& M, float least) { // Strahlen ohne Treffer: aus den Nachbarn der Zeile
	for (int j = 0; j < M.nv; ++j) { int hit = -1; for (int i = 0; i < M.nu; ++i) if (M.r[M.at(i, j)] > 0) hit = i; if (hit < 0) { for (int i = 0; i < M.nu; ++i) { M.r[M.at(i, j)] = j ? M.r[M.at(i, j - 1)] : least; M.k[M.at(i, j)] = j ? M.k[M.at(i, j - 1)] : solid(1); } continue; }
		for (int i = 0; i < M.nu; ++i) { if (M.r[M.at(i, j)] > 0) continue; int a = i, b = i; while (M.r[M.at(a, j)] <= 0) --a; while (M.r[M.at(b, j)] <= 0) ++b; const float t = float(i - a) / float(b - a), ra = M.r[M.at(a, j)], rb = M.r[M.at(b, j)]; M.r[M.at(i, j)] = -mix(ra, rb, t); M.k[M.at(i, j)] = mixBind(M.k[M.at(a, j)], M.k[M.at(b, j)], t); }
		for (int i = 0; i < M.nu; ++i) M.r[M.at(i, j)] = std::fabs(M.r[M.at(i, j)]); }
}
void smoothBind(ChartMap& M, int times) { for (int t = 0; t < times; ++t) { const std::vector<Bind> q = M.k; for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) { const Bind b[5] = {q[M.at(i, j)], q[M.at(i - 1, j)], q[M.at(i + 1, j)], q[M.at(i, std::max(0, j - 1))], q[M.at(i, std::min(M.nv - 1, j + 1))]}; const float w[5] = {.4f, .15f, .15f, .15f, .15f}; M.k[M.at(i, j)] = mixBind(b, w, 5); } } }
void measure(ChartMap& M) { M.y.assign(size_t(M.nv), 0); M.g.assign(size_t(M.nv), 0); for (int j = 0; j < M.nv; ++j) { float s = 0, c = 0; for (int i = 0; i < M.nu; ++i) { const size_t a = M.at(i, j), b = M.at(i + 1, j); const V3 p = M.o[a] + M.d[a] * M.r[a]; c += dist(p, M.o[b] + M.d[b] * M.r[b]); if (j) { const size_t e = M.at(i, j - 1); s += dist(p, M.o[e] + M.d[e] * M.r[e]); } } M.g[size_t(j)] = c; M.y[size_t(j)] = j ? M.y[size_t(j - 1)] + s / float(M.nu) : 0; } }
float smin(float a, float b, float k) { const float h = sat(.5f + .5f * (b - a) / k); return mix(b, a, h) - k * h * (1 - h); }
}

std::shared_ptr<const WearCharts> WearCharts::of(const std::shared_ptr<const BodyFit>& f) {
	static std::vector<std::pair<std::weak_ptr<const BodyFit>, std::shared_ptr<const WearCharts>>> memo;
	for (size_t i = 0; i < memo.size(); ++i) { if (memo[i].first.expired()) { memo.erase(memo.begin() + long(i)); --i; continue; } if (memo[i].first.lock() == f) return memo[i].second; }
	auto C = std::make_shared<WearCharts>(); const BodyFit& F = *f; auto B = [&](BodyBone b) { return F.bone(b).p; }; C->size = F.height / 1.68f; const float S = C->size;
	const V3 pel = B(BodyBone::Pelvis), sp1 = B(BodyBone::Spine1), sp3 = B(BodyBone::Spine3), nk = B(BodyBone::Neck), hd = B(BodyBone::Head);
	{ const SkinSpot s = skinRay(F, {pel.x, 0, pel.z - .30f * S}, {0, 0, 1}, .4f * S, kTrunkZ | kThighZ); C->crotch = s.ok() ? s.p.z : pel.z - .1f * S; }
	C->waist = mix(pel.z, sp3.z, .36f); if (C->waist < sp1.z) C->waist = sp1.z + .01f * S;
	for (int s = 0; s < 2; ++s) { // Achselhoehle und Schulterhoehe spannen die Ebene des Armlochs auf
		const V3 J = B(onSide(BodyBone::UpperArmL, s)); const float sy = s ? 1.f : -1.f; V3 A{J.x, J.y - sy * .02f * S, J.z - .09f * S}; float best = 0; for (int i = -1; i <= 1; ++i) for (int k = 0; k < 28; ++k) { const SkinSpot h = skinRay(F, {J.x + float(i) * .018f * S, J.y + sy * (float(k) * .005f - .07f) * S, J.z - .24f * S}, {0, 0, 1}, .3f * S, kTrunkZ | kArmZ[s]); if (h.ok() && h.n.z < 0 && h.p.z > best) { best = h.p.z; A = h.p; } }
		SkinSpot t = skinRay(F, J - V3{0, sy * .012f * S, 0}, {0, 0, 1}, .2f * S); const V3 T = t.ok() ? t.p : J + V3{0, 0, .05f * S}; const V3 a = A - V3{0, sy * .006f, 0}, up = norm(T - V3{T.x - a.x, 0, 0} - a); V3 n = cross(V3{0, 0, 0} - V3{1, 0, 0}, up) * -sy; n = norm(n); if (n.y * sy < 0) n = -n; C->armN[s] = n; C->armA[s] = mix(a, T, .52f); C->armA[s].x = mix(J.x, (a.x + T.x) * .5f, .3f); C->armO[s] = up; C->armF[s] = norm(V3{1, 0, 0} - n * n.x); C->pit = s ? std::min(C->pit, A.z - .018f * S) : A.z - .018f * S; }
	{ // Mitte des Rumpfs je Hoehe
		const int n = int(C->pit / .02f) + 2; C->axis.assign(size_t(n), pel.x); const V3 kn = B(BodyBone::CalfL), an = B(BodyBone::FootL), hp = B(BodyBone::ThighL); for (int i = 0; i < n; ++i) { const float z = float(i) * .02f; if (z < C->crotch + .02f) { C->axis[size_t(i)] = z > kn.z ? mix(kn.x, hp.x, (z - kn.z) / (hp.z - kn.z)) : mix(an.x, kn.x, sat((z - an.z) / (kn.z - an.z))); continue; } const float x0 = mix(pel.x, sp3.x, sat((z - pel.z) / (sp3.z - pel.z))); const SkinSpot a = skinRay(F, {x0, 0, z}, {1, 0, 0}, .5f, kTrunkZ, true), b = skinRay(F, {x0, 0, z}, {-1, 0, 0}, .5f, kTrunkZ, true); C->axis[size_t(i)] = a.ok() && b.ok() ? (a.p.x + b.p.x) * .5f : x0; }
		for (int t = 0; t < 12; ++t) { std::vector<float> q = C->axis; for (size_t i = 1; i + 1 < q.size(); ++i) C->axis[i] = q[i] * .5f + (q[i - 1] + q[i + 1]) * .25f; }
	}
	auto shoot = [&](ChartMap& M, size_t i, uint32_t zones, bool last, float reach = .6f) { const SkinSpot s = skinRay(F, M.o[i], M.d[i], reach, zones, last); if (s.ok()) { M.r[i] = s.d; M.k[i] = skinBind(s); } };
	auto neckDir = [&](float u, float tilt) { const float a = u * kTau; return norm(V3{std::cos(a), std::sin(a), -std::tan(tilt) * std::cos(a)}); };
	{ // Rumpf: bis zur Achsel waagrecht, darueber ein Faecher zum Halsansatz
		ChartMap& M = C->m[size_t(Chart::Trunk)]; setup(M, 72, 58, 0, 1); const V3 O{C->mid(C->pit), 0, C->pit}; std::vector<V3> N(72); for (int i = 0; i < 72; ++i) { const V3 d = neckDir(float(i) / 72, rad(24) + rad(9) * smooth(.3f, .95f, std::cos(float(i) / 72 * kTau))); const SkinSpot s = skinRay(F, nk, d, .3f, kTrunkZ | zb(Zone::Hals)); N[size_t(i)] = s.ok() ? s.p : nk + d * .06f * S; }
		for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) { const float v = M.vOf(j), a = float(i) / float(M.nu) * kTau; const size_t q = M.at(i, j); const V3 h{std::cos(a), std::sin(a), 0}; if (v <= kPitV) { const float z = C->trunkZ(v); M.o[q] = {C->mid(z), 0, z}; M.d[q] = h; M.o[q].z = std::max(z, C->crotch + .006f); shoot(M, q, kTrunkZ | kThighZ, true); M.o[q].z = z; continue; }
			const float t = (v - kPitV) / (1 - kPitV); const V3 e = norm(N[size_t(i)] - O); const float w = std::acos(clampf(dot(h, e), -1, 1)), sw = std::sin(w); M.o[q] = O; M.d[q] = sw > 1e-4f ? norm(h * (std::sin((1 - t) * w) / sw) + e * (std::sin(t * w) / sw)) : h; if (j == M.nv - 1) { M.r[q] = dist(N[size_t(i)], O); M.k[q] = skinBind(skinNear(F, N[size_t(i)])); } else shoot(M, q, kTrunkZ | kArmZ[0] | kArmZ[1] | zb(Zone::Hals), false);
			for (int s = 0; s < 2; ++s) { const float c = dot(M.d[q], C->armN[s]); if (c > .05f && M.r[q] > 0) { const float lim = dot(C->armA[s] - O, C->armN[s]) / c + .012f; M.r[q] = smin(M.r[q], lim, .012f); } } }
		fillGaps(M, .1f); for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) M.r[M.at(i, j)] += .012f * S * smooth(.88f, 1, M.vOf(j)) * smooth(.4f, .95f, std::cos(float(i) / float(M.nu) * kTau)); // vorn am Halsausschnitt Luft fuer die Kehle
		smoothBind(M, 2); for (int j = 0; j < M.nv; ++j) if (const float w = .9f * smooth(.88f, .97f, M.vOf(j)); w > 0) for (int i = 0; i < M.nu; ++i) { const size_t q = M.at(i, j); M.k[q] = mixBind(M.k[q], skinBind(skinNear(F, M.o[q] + M.d[q] * M.r[q])), w); } // der Ausschnitt geht mit dem Hals mit
	 measure(M);
	}
	{ // Rock: waagrecht um beide Beine, Taille bis Boden
		ChartMap& M = C->m[size_t(Chart::Skirt)]; setup(M, 72, 41, 0, 1); for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) { const float z = std::max(.012f, C->waist * (1 - M.vOf(j))), a = float(i) / float(M.nu) * kTau; const size_t q = M.at(i, j); M.o[q] = {C->mid(z), 0, z}; M.d[q] = {std::cos(a), std::sin(a), 0}; shoot(M, q, kTrunkZ | kLegZ[0] | kLegZ[1], true, .8f); }
		fillGaps(M, .1f); smoothBind(M, 6); measure(M);
	}
	for (int s = 0; s < 2; ++s) { // Arme
		ChartMap& M = C->m[size_t(armOf(s))]; setup(M, 36, 47, 0, 1.12f); const V3 a = C->armA[s], e = B(onSide(BodyBone::LowerArmL, s)), w = B(onSide(BodyBone::HandL, s)), mid = mix(B(onSide(BodyBone::UpperArmL, s)), e, .5f), h = w + norm(w - e) * .24f * dist(w, e); const float sy = s ? 1.f : -1.f;
		auto way = [&](float v) { if (v < .25f) return catmull(a * 2 - mid, a, mid, e, v / .25f); if (v < .5f) return catmull(a, mid, e, mix(e, w, .5f), (v - .25f) / .25f); if (v < .75f) return catmull(mid, e, mix(e, w, .5f), w, (v - .5f) / .25f); if (v < 1) return catmull(e, mix(e, w, .5f), w, w + (w - e) * .5f, (v - .75f) / .25f); return mix(w, h, (v - 1) / .12f); };
		for (int j = 0; j < M.nv; ++j) { const float v = M.vOf(j); const V3 c = way(v), t0 = norm(way(std::min(1.12f, v + .03f)) - way(std::max(0.f, v - .03f))), t = norm(mix(C->armN[s], t0, smooth(0, .3f, v))); const V3 fr = norm(V3{1, 0, 0} - t * t.x), out = norm(cross(t, fr)) * sy * -1.f; const V3 ou = dot(out, V3{0, sy, 1}) < 0 ? -out : out; for (int i = 0; i < M.nu; ++i) { const float A = float(i) / float(M.nu) * kTau; const size_t q = M.at(i, j); M.o[q] = c; M.d[q] = fr * std::cos(A) + ou * std::sin(A); shoot(M, q, v < .3f ? kArmZ[s] | kTrunkZ : kArmZ[s], false, .2f * S); if (v < .3f && M.r[q] > 0) M.r[q] = std::min(M.r[q], .125f * S); } }
		fillGaps(M, .05f); if (s == 0 || true) smoothBind(M, 2); measure(M);
	}
	for (int s = 0; s < 2; ++s) { // Beine
		ChartMap& M = C->m[size_t(legOf(s))]; setup(M, 36, 47, 0, 1); const V3 h = B(onSide(BodyBone::ThighL, s)), k = B(onSide(BodyBone::CalfL, s)), an = B(onSide(BodyBone::FootL, s)); const float sy = s ? 1.f : -1.f; const V3 a = mix(h, k, sat((h.z - C->crotch) / (h.z - k.z)));
		auto way = [&](float v) { return v < .5f ? catmull(a * 2 - k, a, k, an, v * 2) : catmull(a, k, an, an * 2 - k, v * 2 - 1); };
		for (int j = 0; j < M.nv; ++j) { const float v = M.vOf(j); const V3 c = way(v), t0 = norm(way(std::min(1.f, v + .03f)) - way(std::max(0.f, v - .03f))), t = norm(mix(V3{0, 0, -1}, t0, smooth(0, .2f, v) * (1 - smooth(.88f, 1, v)))); const V3 fr = norm(V3{1, 0, 0} - t * t.x); V3 ou = norm(cross(t, fr)); if (ou.y * sy < 0) ou = -ou; for (int i = 0; i < M.nu; ++i) { const float A = float(i) / float(M.nu) * kTau; const size_t q = M.at(i, j); M.o[q] = c; M.d[q] = fr * std::cos(A) + ou * std::sin(A); shoot(M, q, kLegZ[s] | zb(Zone::Huefte), false, .25f * S); } }
		fillGaps(M, .07f); smoothBind(M, 2); measure(M);
	}
	{ // Hals
		ChartMap& M = C->m[size_t(Chart::Neck)]; setup(M, 48, 13, 0, 1); const float kinn = clampf((F.chin.z - .012f * S - nk.z) / std::max(.02f, hd.z - nk.z) / .64f, .3f, 1); // vorn endet jeder Kragen unter dem Kinn
		 for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) { const float v = M.vOf(j); const size_t q = M.at(i, j); M.o[q] = mix(nk, hd, v * mix(kinn, 1.f, smooth(-.1f, .75f, .5f - .5f * std::cos(float(i) / float(M.nu) * kTau)))); M.d[q] = neckDir(float(i) / float(M.nu), mix(rad(24) + rad(9) * smooth(.3f, .95f, std::cos(float(i) / float(M.nu) * kTau)), rad(-4), v)); shoot(M, q, kTrunkZ | zb(Zone::Hals) | zb(Zone::Kopf), false, .2f * S); }
		for (int j = 1; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) { float& r = M.r[M.at(i, j)]; const float w = M.r[M.at(i, j - 1)]; r = clampf(r, w * .90f, w * 1.10f); }
		for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) M.r[M.at(i, j)] += .007f * S * smooth(.2f, .9f, std::cos(float(i) / float(M.nu) * kTau)); // Kehlkopf und Kinnboden schieben sich beim Aufschauen vor // Strahlen in den Mund oder ans Kinn zaehlen nicht
		fillGaps(M, .06f); smoothBind(M, 2); measure(M);
	}
	{ // Kopf: Ring ueber Brauen und Ohren bis in den Nacken, von dort zum Scheitel
		ChartMap& M = C->m[size_t(Chart::Head)]; setup(M, 48, 25, 0, 1); const float hr = F.headR, nz = F.nape.z + hr * .55f; float nx = F.nape.x; for (const V3& e : F.p) if (std::fabs(e.z - nz) < .012f * S && std::fabs(e.y) < .02f * S) nx = std::min(nx, e.x); // die Marke am Nacken liegt im Kopf, der Rand gehoert auf die Haut dahinter
		const V3 br = F.brow + V3{0, 0, hr * .22f}, na{nx, 0, nz}, c{(br.x + na.x) * .5f, 0, mix((br.z + na.z) * .5f, F.crown.z, .22f)}; const float ef = std::atan2(br.z - c.z, br.x - c.x), eb = std::atan2(na.z - c.z, c.x - na.x);
		for (int i = 0; i < M.nu; ++i) { const float A = float(i) / float(M.nu) * kTau, ca = std::cos(A), e0 = mix(ef, eb, .5f - .5f * ca) + .10f * sqr(std::sin(A)); for (int j = 0; j < M.nv; ++j) { const float e = mix(e0, kPi * .5f, M.vOf(j)); const size_t q = M.at(i, j); M.o[q] = c; M.d[q] = {ca * std::cos(e), std::sin(A) * std::cos(e), std::sin(e)}; shoot(M, q, zb(Zone::Kopf), true, .3f); M.k[q] = solid(int(BodyBone::Head)); } }
		fillGaps(M, hr); for (int t = 0; t < 3; ++t) { const std::vector<float> q = M.r; for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) M.r[M.at(i, j)] = std::min(q[M.at(i, j)], (q[M.at(i - 3, j)] + q[M.at(i + 3, j)]) * .5f + .004f); } measure(M);
	}
	C->fit = f; if (memo.size() > 48) memo.erase(memo.begin()); memo.emplace_back(f, C); return C;
}

void WearWork::hull(float k) { // spannt je Zeile ueber Mulden: obere Einhuellende der Sehnen
	if (k <= 0) return; std::vector<float> q(size_t(M.nu));
	for (int j = 0; j < M.nv; ++j) { std::vector<V2> p(size_t(M.nu)); for (int i = 0; i < M.nu; ++i) { const float a = float(i) / float(M.nu) * kTau, r = R[M.at(i, j)]; p[size_t(i)] = {std::cos(a) * r, std::sin(a) * r}; }
		std::vector<int> h; int s = 0; for (int i = 1; i < M.nu; ++i) if (p[size_t(i)].x > p[size_t(s)].x) s = i; int c = s; do { h.push_back(c); int n = (c + 1) % M.nu; for (int i = 0; i < M.nu; ++i) { const V2 a = p[size_t(n)] - p[size_t(c)], b = p[size_t(i)] - p[size_t(c)]; const float x = a.x * b.y - a.y * b.x; if (x < -1e-9f || (std::fabs(x) <= 1e-9f && dot(b, b) > dot(a, a))) n = i; } c = n; } while (c != s && int(h.size()) <= M.nu);
		for (int i = 0; i < M.nu; ++i) q[size_t(i)] = R[M.at(i, j)]; for (size_t e = 0; e < h.size(); ++e) { const int a = h[e], b = h[(e + 1) % h.size()]; const int n = (b - a + M.nu) % M.nu; const V2 A = p[size_t(a)], D = p[size_t(b)] - A; for (int i = 1; i < n; ++i) { const float g = float(a + i) / float(M.nu) * kTau; const V2 d{std::cos(g), std::sin(g)}; const float den = d.x * D.y - d.y * D.x; if (std::fabs(den) < 1e-9f) continue; const float t = (A.x * D.y - A.y * D.x) / den; float& w = q[size_t((a + i) % M.nu)]; w = std::max(w, t); } }
		for (int i = 0; i < M.nu; ++i) R[M.at(i, j)] = mix(R[M.at(i, j)], q[size_t(i)], k); }
}
void WearWork::blur(int n, const std::vector<float>& low) { for (int t = 0; t < n; ++t) { const std::vector<float> q = R; for (int j = 0; j < M.nv; ++j) for (int i = 0; i < M.nu; ++i) { const size_t a = M.at(i, j); R[a] = std::max(low[a], q[a] * .4f + (q[M.at(i - 1, j)] + q[M.at(i + 1, j)] + q[M.at(i, std::max(0, j - 1))] + q[M.at(i, std::min(M.nv - 1, j + 1))]) * .15f); } } }
} // namespace aether
