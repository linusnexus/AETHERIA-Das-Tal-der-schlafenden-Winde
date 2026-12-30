// Menschenkoerper: Koerperdatei lesen, Formen mischen, Ruhelage der Knochen, Suche auf der Haut.
#include "BodyData.h"
#include <mutex>

namespace aether {
namespace {
BodyData gData;
struct Rd { // liest die Datei Stueck fuer Stueck, ohne je ueber das Ende zu greifen
	const uint8_t* p; size_t n, at = 0; bool bad = false;
	template <class T> T get() { T v{}; if (at + sizeof(T) > n) { bad = true; at = n; return v; } std::memcpy(&v, p + at, sizeof(T)); at += sizeof(T); return v; }
	template <class T> bool fill(std::vector<T>& o, size_t count) { if (bad || count > (n - at) / sizeof(T)) { bad = true; return false; } o.resize(count); if (count) std::memcpy(o.data(), p + at, count * sizeof(T)); at += count * sizeof(T); return true; }
	std::string text(size_t k) { if (at + k > n) { bad = true; return {}; } std::string s(reinterpret_cast<const char*>(p + at), k); at += k; while (!s.empty() && s.back() == 0) s.pop_back(); return s; }
};
const char* const kBoneNames[kRigBones] = {
	"root", "pelvis", "spine_01", "spine_02", "spine_03", "neck_01", "head",
	"clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "thumb_01_l", "thumb_02_l", "thumb_03_l", "index_01_l", "index_02_l", "index_03_l", "middle_01_l", "middle_02_l", "middle_03_l", "ring_01_l", "ring_02_l", "ring_03_l", "pinky_01_l", "pinky_02_l", "pinky_03_l",
	"clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "thumb_01_r", "thumb_02_r", "thumb_03_r", "index_01_r", "index_02_r", "index_03_r", "middle_01_r", "middle_02_r", "middle_03_r", "ring_01_r", "ring_02_r", "ring_03_r", "pinky_01_r", "pinky_02_r", "pinky_03_r",
	"thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r",
	"upperarm_twist_l", "lowerarm_twist_l", "elbow_l", "shoulder_l", "thigh_twist_l", "knee_l", "hip_l", "upperarm_twist_r", "lowerarm_twist_r", "elbow_r", "shoulder_r", "thigh_twist_r", "knee_r", "hip_r",
	"jaw", "eye_l", "eye_r", "lid_up_l", "lid_up_r", "lid_lo_l", "lid_lo_r", "brow_in_l", "brow_in_r", "brow_out_l", "brow_out_r", "cheek_l", "cheek_r", "nose_l", "nose_r", "corner_l", "corner_r", "lip_up_l", "lip_up_r", "lip_lo_l", "lip_lo_r", "tongue"};
struct Ids { int head[kBodyBones], tail[kBodyBones], crown, brow, nape, chin, eye[2], ball[2], ear[2], mouth, nose, jaw, lidUp[2], lidLo[2]; bool ok = false; } gIds;
std::mutex gLock; std::vector<std::pair<uint64_t, std::shared_ptr<const BodyFit>>> gFits;

bool parse(const uint8_t* d, size_t n, BodyData& D) {
	Rd r{d, n}; if (n < 8 || std::memcmp(d, "AEK1", 4) != 0) return false; r.at = 4; std::vector<uint16_t> q16; bool head = false; float lo[3] = {}, sp[3] = {}; std::map<std::string, std::vector<uint32_t>> tri;
	while (!r.bad && r.at + 8 <= n) {
		const std::string tag = r.text(4); const uint32_t len = r.get<uint32_t>(); if (r.bad || len > n - r.at) return false; Rd c{d + r.at, len}; r.at += (size_t(len) + 3) / 4 * 4; if (r.at > n) r.at = n;
		if (tag == "KOPF") { if (c.get<uint32_t>() != 1) return false; D.np = c.get<uint32_t>(); D.ne = c.get<uint32_t>(); D.nh = c.get<uint32_t>(); for (auto& a : D.ab) { a[0] = c.get<uint32_t>(); a[1] = c.get<uint32_t>(); } for (float& v : lo) v = c.get<float>(); for (float& v : sp) v = c.get<float>(); D.headSize = c.get<float>(); D.lidOpen = c.get<float>(); head = !c.bad && D.np + D.ne < 65536 && D.nh <= D.np && D.nh > 0; if (!head) return false; for (auto& a : D.ab) if (a[0] > a[1] || a[1] > D.np) return false; }
		else if (!head) return false;
		else if (tag == "ORTE") { if (!c.fill(q16, size_t(D.np + D.ne) * 3)) return false; D.p.resize(D.np + D.ne); for (size_t k = 0; k < D.p.size(); ++k) D.p[k] = {lo[0] + float(q16[k * 3]) / 65535 * sp[0], lo[1] + float(q16[k * 3 + 1]) / 65535 * sp[1], lo[2] + float(q16[k * 3 + 2]) / 65535 * sp[2]}; }
		else if (tag == "SPIE") { if (!c.fill(D.mirror, D.np + D.ne)) return false; for (uint16_t m : D.mirror) if (m >= D.np + D.ne) return false; }
		else if (tag == "GEWI") { if (!c.fill(D.bone, D.np) || !c.fill(D.weight, D.np)) return false; for (const auto& b : D.bone) for (uint8_t k : b) if (k >= kRigBones) return false; }
		else if (tag == "DREI") { const uint32_t lists = c.get<uint32_t>(); for (uint32_t k = 0; k < lists && !c.bad; ++k) { const std::string nm = c.text(8); const uint32_t t = c.get<uint32_t>(); std::vector<uint16_t> ix; if (!c.fill(ix, size_t(t) * 3)) return false; if (t * 6 % 4) c.get<uint16_t>(); std::vector<uint32_t>& o = tri[nm]; o.assign(ix.begin(), ix.end()); for (uint32_t v : o) if (v >= D.np) return false; } }
		else if (tag == "DECK") { for (auto& k : D.deck) { const uint32_t t = c.get<uint32_t>(); if (!c.fill(k, t)) return false; c.at += (4 - t % 4) % 4; } }
		else if (tag == "MASK") { const uint32_t cnt = c.get<uint32_t>(); for (uint32_t k = 0; k < cnt && !c.bad; ++k) { const std::string nm = c.text(12); if (!c.fill(D.mask[nm], D.nh)) return false; } }
		else if (tag == "KART") { std::vector<int16_t> v; if (!c.fill(v, size_t(D.nh) * 2)) return false; D.card.resize(D.nh); for (size_t k = 0; k < D.nh; ++k) D.card[k] = {float(v[k * 2]) * 1e-4f, float(v[k * 2 + 1]) * 1e-4f}; }
		else if (tag == "UVQU") { std::vector<uint16_t> v; if (!c.fill(v, size_t(D.nh) * 2)) return false; D.skin.uv.resize(D.nh); for (size_t k = 0; k < D.nh; ++k) D.skin.uv[k] = {float(v[k * 2]) / 65535, float(v[k * 2 + 1]) / 65535}; }
		else if (tag == "ZONE") { std::vector<uint8_t> v; if (!c.fill(v, D.nh)) return false; D.skin.zone.resize(D.nh); for (size_t k = 0; k < D.nh; ++k) { if (v[k] >= uint8_t(Zone::Count)) return false; D.skin.zone[k] = Zone(v[k]); } }
		else if (tag == "SAUM") { const size_t t = D.ab[kPartTights][1] - D.ab[kPartTights][0]; std::vector<int16_t> a, b; if (!c.fill(a, t) || !c.fill(b, t) || !c.fill(D.near, t)) return false; D.hemShorts.resize(t); D.hemBand.resize(t); for (size_t k = 0; k < t; ++k) { D.hemShorts[k] = float(a[k]) * 1e-4f; D.hemBand[k] = float(b[k]) * 1e-4f; if (D.near[k] >= D.nh) return false; } }
		else if (tag == "ZUSA") { const uint32_t cnt = c.get<uint32_t>(); for (uint32_t k = 0; k < cnt && !c.bad; ++k) { const uint8_t l = c.get<uint8_t>(); D.extra.push_back(c.text(l)); } }
		else if (tag == "FORM") { const uint32_t cnt = c.get<uint32_t>(); for (uint32_t k = 0; k < cnt && !c.bad; ++k) {
			BodyForm f; const uint8_t l = c.get<uint8_t>(); f.name = c.text(l); const uint8_t wide = c.get<uint8_t>(); f.step = c.get<float>(); const uint32_t cn = c.get<uint32_t>(), vb = c.get<uint32_t>(); if (c.bad || vb > c.n - c.at || cn > D.np + D.ne) return false;
			const size_t stop = c.at + vb; uint32_t at = 0; f.at.reserve(cn); for (uint32_t e = 0; e < cn; ++e) { uint32_t g = 0; int sh = 0; for (;;) { if (c.at >= stop) return false; const uint8_t by = c.p[c.at++]; g |= uint32_t(by & 127) << sh; sh += 7; if (!(by & 128)) break; if (sh > 28) return false; } at += g; if (at >= D.np + D.ne) return false; f.at.push_back(uint16_t(at)); }
			c.at = stop; if (wide == 1) { std::vector<int8_t> v; if (!c.fill(v, size_t(cn) * 3)) return false; f.d.assign(v.begin(), v.end()); } else if (!c.fill(f.d, size_t(cn) * 3)) return false;
			D.form.push_back(std::move(f)); } }
		else if (tag == "MIMI") { if (c.get<uint32_t>() != uint32_t(kFaceChannels) || c.get<uint32_t>() != uint32_t(kFaceBones)) return false; for (auto& ch : D.mimic) for (auto& b : ch) for (float& v : b) v = c.get<float>(); }
		else if (tag == "ANKE") { for (auto& b : D.anchor) for (uint16_t& v : b) { v = c.get<uint16_t>(); if (v >= D.nh) return false; } }
		if (c.bad) return false;
	}
	if (r.bad || D.p.empty() || D.mirror.empty() || D.bone.empty() || D.form.empty() || D.card.size() != D.nh || D.skin.zone.size() != D.nh || D.skin.uv.size() != D.nh || D.extra.size() != D.ne || D.near.empty()) return false;
	for (int k = 0; k < 3; ++k) { D.skinTri[k] = tri["haut" + std::to_string(k)]; if (D.skinTri[k].empty() || D.deck[k].size() != D.skinTri[k].size() / 3) return false; for (uint32_t v : D.skinTri[k]) if (v >= D.nh) return false; }
	D.tongue = tri["zunge"]; D.teeth = tri["zahn"]; D.lash = tri["wimper"]; D.shorts = tri["kurz"]; D.band = tri["band"];
	auto inPart = [&](const std::vector<uint32_t>& t, int part) { for (uint32_t v : t) if (v < D.ab[part][0] || v >= D.ab[part][1]) return false; return true; };
	if (!inPart(D.tongue, kPartTongue) || !inPart(D.teeth, kPartTeeth) || !inPart(D.lash, kPartLash) || !inPart(D.shorts, kPartTights) || !inPart(D.band, kPartTights) || !inPart(tri["hose"], kPartTights) || !inPart(tri["rock"], kPartSkirt) || !inPart(tri["kappe"], kPartCap)) return false;
	// was Kleider, Haar und Brauen von aussen sehen
	BodySkin& S = D.skin; S.tri = D.skinTri[0]; S.mirror.assign(D.mirror.begin(), D.mirror.begin() + D.nh); for (uint32_t m : S.mirror) if (m >= D.nh) return false;
	auto weights = [&](uint32_t a, uint32_t b, std::vector<std::array<uint8_t, 4>>& bo, std::vector<std::array<float, 4>>& we) { for (uint32_t k = a; k < b; ++k) { bo.push_back(D.bone[k]); std::array<float, 4> w{}; for (int q = 0; q < 4; ++q) w[size_t(q)] = float(D.weight[k][size_t(q)]) / 255; we.push_back(w); } };
	weights(0, D.nh, S.bone, S.weight); weights(D.ab[kPartTights][0], D.ab[kPartTights][1], S.tightsBone, S.tightsWeight); weights(D.ab[kPartSkirt][0], D.ab[kPartSkirt][1], S.skirtBone, S.skirtWeight);
	auto mask = [&](const char* nm, std::vector<float>& o) { const auto& m = D.m(nm); o.assign(D.nh, 0); for (size_t k = 0; k < m.size() && k < D.nh; ++k) o[k] = float(m[k]) / 255; };
	mask("kopfhaut", S.scalp); mask("bart", S.beard); mask("braue", S.brow); mask("lip", S.lip); mask("lid", S.lid);
	auto local = [&](const char* nm, int part, std::vector<uint32_t>& o) { o = tri[nm]; for (uint32_t& v : o) v -= D.ab[part][0]; }; local("hose", kPartTights, S.tightsTri); local("rock", kPartSkirt, S.skirtTri); local("kappe", kPartCap, S.capTri);
	return true;
}
bool findIds(const BodyData& D, Ids& I) {
	bool ok = true; auto ex = [&](const std::string& nm) { const int k = D.extraId(nm.c_str()); if (k < 0) ok = false; return k; };
	for (int b = 0; b < kBodyBones; ++b) { const std::string nm = b == 0 ? "Root" : kBoneNames[b]; I.head[b] = ex("k." + nm); I.tail[b] = ex("e." + nm); }
	I.crown = ex("scheitel"); I.brow = ex("stirn"); I.nape = ex("nacken"); I.chin = ex("kinn"); I.mouth = ex("mund"); I.nose = ex("nase"); I.jaw = ex("kiefer");
	for (int s = 0; s < 2; ++s) { const std::string e = s ? "_r" : "_l"; I.eye[s] = ex("auge" + e); I.ball[s] = ex("apfel" + e); I.ear[s] = ex("ohr" + e); I.lidUp[s] = ex("lidrand_o" + e); I.lidLo[s] = ex("lidrand_u" + e); }
	I.ok = ok; return ok;
}
// naechster Punkt auf einem Dreieck, mit Anteilen der Ecken
V3 closest(V3 p, V3 a, V3 b, V3 c, float& u, float& v, float& w) {
	const V3 ab = b - a, ac = c - a, ap = p - a; const float d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) { u = 1; v = w = 0; return a; }
	const V3 bp = p - b; const float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) { v = 1; u = w = 0; return b; }
	const float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) { v = d1 / (d1 - d3); u = 1 - v; w = 0; return a + ab * v; }
	const V3 cp = p - c; const float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) { w = 1; u = v = 0; return c; }
	const float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { w = d2 / (d2 - d6); u = 1 - w; v = 0; return a + ac * w; }
	const float va = d3 * d6 - d5 * d4; if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) { w = (d4 - d3) / ((d4 - d3) + (d5 - d6)); v = 1 - w; u = 0; return b + (c - b) * w; }
	const float den = 1 / (va + vb + vc); v = vb * den; w = vc * den; u = 1 - v - w; return a + ab * v + ac * w;
}
uint32_t triZones(const BodySkin& S, uint32_t t) { return zoneBit(S.zone[S.tri[t * 3]]) | zoneBit(S.zone[S.tri[t * 3 + 1]]) | zoneBit(S.zone[S.tri[t * 3 + 2]]); }
void spot(const BodyFit& f, const BodySkin& S, uint32_t t, float u, float v, float w, float d, SkinSpot& o) { o.a = S.tri[t * 3]; o.b = S.tri[t * 3 + 1]; o.c = S.tri[t * 3 + 2]; o.u = u; o.v = v; o.w = w; o.d = d; o.p = f.p[o.a] * u + f.p[o.b] * v + f.p[o.c] * w; o.n = norm(f.n[o.a] * u + f.n[o.b] * v + f.n[o.c] * w); }
} // namespace

const BodyData& bodyData() { return gData; }
const char* bodyRigName(int bone) { return bone >= 0 && bone < kRigBones ? kBoneNames[bone] : ""; }
const char* bodyBoneName(int bone) { return bodyRigName(bone); }
bool loadBody(const uint8_t* d, size_t n) {
	BodyData D; Ids I; const bool ok = d && parse(d, n, D) && findIds(D, I); if (!ok) return false; // kaputte Daten lassen einen schon geladenen Koerper stehen
	volkForms(D); bodyMeshClear(); std::lock_guard<std::mutex> g(gLock); gFits.clear(); D.ok = true; gData = std::move(D); gIds = I; return true;
}
bool bodyReady() { return gData.ok; }
const BodySkin& bodySkin() { return gData.skin; }

std::shared_ptr<const BodyFit> bodyFit(const BodyLook& l) {
	const BodyData& D = gData; if (!D.ok) return nullptr; const uint64_t key = bodyShapeKey(l);
	{ std::lock_guard<std::mutex> g(gLock); for (size_t k = 0; k < gFits.size(); ++k) if (gFits[k].first == key) { auto hit = gFits[k]; gFits.erase(gFits.begin() + ptrdiff_t(k)); gFits.insert(gFits.begin(), hit); return hit.second; } }
	std::vector<V3> P = D.p; std::vector<float> w; bodyBlend(l, w);
	for (size_t k = 0; k < D.form.size() && k < w.size(); ++k) if (std::fabs(w[k]) > 1e-4f) {
		const BodyForm& F = D.form[k]; const float s = F.step * w[k]; const int16_t* q = F.d.data();
		for (size_t e = 0; e < F.at.size(); ++e, q += 3) { const uint16_t i = F.at[e], m = D.mirror[i]; const V3 dv{float(q[0]) * s, float(q[1]) * s, float(q[2]) * s}; P[i] += dv; if (m != i) P[m] += V3{dv.x, -dv.y, dv.z}; }
	}
	const Ids& I = gIds; auto E = [&](int id) -> V3& { return P[D.np + size_t(id)]; };
	float z0 = 1e9f; for (uint32_t k = 0; k < D.nh; ++k) z0 = std::min(z0, P[k].z); // Sohle auf null, Fussmitte in den Ursprung
	const V3 shift{(E(I.head[int(BodyBone::FootL)]).x + E(I.head[int(BodyBone::FootR)]).x + E(I.head[int(BodyBone::BallL)]).x + E(I.head[int(BodyBone::BallR)]).x) * .25f, 0, z0}; for (V3& p : P) p -= shift;
	auto f = std::make_shared<BodyFit>(); f->folk = l.folk; f->p.assign(P.begin(), P.begin() + D.nh); f->inner.assign(P.begin() + D.ab[kPartTongue][0], P.begin() + D.ab[kPartLash][1]);
	f->tights.assign(P.begin() + D.ab[kPartTights][0], P.begin() + D.ab[kPartTights][1]); f->skirt.assign(P.begin() + D.ab[kPartSkirt][0], P.begin() + D.ab[kPartSkirt][1]); f->cap.assign(P.begin() + D.ab[kPartCap][0], P.begin() + D.ab[kPartCap][1]); f->extra.assign(P.begin() + D.np, P.end());
	f->n.assign(D.nh, V3{}); const std::vector<uint32_t>& T = D.skinTri[0]; for (size_t t = 0; t + 2 < T.size(); t += 3) { const V3 nn = cross(f->p[T[t + 1]] - f->p[T[t]], f->p[T[t + 2]] - f->p[T[t]]); f->n[T[t]] += nn; f->n[T[t + 1]] += nn; f->n[T[t + 2]] += nn; } for (V3& q : f->n) q = norm(q);
	// Ruhelage der Knochen aus den Gelenken
	const V3 fwd{1, 0, 0}; f->height = 0; for (const V3& q : f->p) f->height = std::max(f->height, q.z);
	for (int b = 0; b < kBodyBones; ++b) {
		const V3 h = E(I.head[b]), t = E(I.tail[b]); Xf& x = f->rest[b]; x.p = h; f->end[b] = t; const BodyBone bb = BodyBone(b);
		if (b == 0) { x = Xf{}; f->end[b] = E(I.head[int(BodyBone::Pelvis)]); }
		else if (bb <= BodyBone::Head) x.q = quatAxes(fwd, t - h);
		else if (bb == BodyBone::FootL || bb == BodyBone::FootR || bb == BodyBone::BallL || bb == BodyBone::BallR) x.q = quatAxes(flat(t - h), {0, 0, 1});
		else { const bool left = bb < BodyBone::ClavicleR || (bb >= BodyBone::ThighL && bb < BodyBone::ThighR); const BodyBone hand = left ? BodyBone::HandL : BodyBone::HandR; const bool finger = bb > hand && bb <= onSide(BodyBone::PinkyL3, left ? 0 : 1) && bb < BodyBone::ThighL; x.q = quatAxes(finger ? rot(f->rest[int(hand)].q, fwd) : fwd, h - t); }
	}
	f->crown = E(I.crown); f->brow = E(I.brow); f->nape = E(I.nape); f->chin = E(I.chin); f->mouth = E(I.mouth); f->nose = E(I.nose); f->jaw = E(I.jaw); float open = 0;
	for (int s = 0; s < 2; ++s) { f->eye[s] = E(I.eye[s]); f->ear[s] = E(I.ear[s]); f->lidEdge[s][0] = E(I.lidUp[s]); f->lidEdge[s][1] = E(I.lidLo[s]); const V3 a = f->lidEdge[s][0] - f->eye[s], b = f->lidEdge[s][1] - f->eye[s]; open += (std::atan2(a.z, a.x) - std::atan2(b.z, b.x)) * .5f; }
	f->eyeR = (dist(E(I.ball[0]), f->eye[0]) + dist(E(I.ball[1]), f->eye[1])) * .5f; f->headR = (dist(f->ear[0], f->ear[1]) * .5f + dist(f->brow, f->nape) * .5f) * .5f; f->faceScale = dist(f->brow, f->chin) / D.headSize; f->lidGain = clampf(open / D.lidOpen, .4f, 2.f);
	// Helfer und Gesicht: Ruhelage
	for (int s = 0; s < 2; ++s) { Xf* m = f->more + s * 7; m[0] = f->bone(onSide(BodyBone::UpperArmL, s)); m[1] = f->bone(onSide(BodyBone::LowerArmL, s)); m[2] = m[1]; m[3] = m[0]; m[4] = f->bone(onSide(BodyBone::ThighL, s)); m[5] = f->bone(onSide(BodyBone::CalfL, s)); m[6] = m[4]; }
	Xf* face = f->more + kHelpBones; for (int b = 0; b < kFaceBones; ++b) { V3 c; for (uint16_t a : D.anchor[b]) c += f->p[a]; face[b] = {c * (1.f / 6), {}}; }
	face[0].p = f->jaw; face[kFaceBones - 1].p = f->jaw; for (int s = 0; s < 2; ++s) { face[1 + s].p = f->eye[s]; face[3 + s].p = f->eye[s]; }
	// Suchgitter ueber die Dreiecke der Haut
	V3 lo = f->p[0], hi = lo; for (const V3& q : f->p) { lo = vmin(lo, q); hi = vmax(hi, q); } const float h = f->gridH; f->gridLo = lo - V3{h, h, h} * .5f; f->gx = int((hi.x - f->gridLo.x) / h) + 2; f->gy = int((hi.y - f->gridLo.y) / h) + 2; f->gz = int((hi.z - f->gridLo.z) / h) + 2;
	const size_t cells = size_t(f->gx) * size_t(f->gy) * size_t(f->gz); std::vector<uint32_t> cnt(cells + 1, 0);
	auto span = [&](size_t t, int* a, int* b) { V3 mn = f->p[T[t]], mx = mn; for (int q = 1; q < 3; ++q) { mn = vmin(mn, f->p[T[t + size_t(q)]]); mx = vmax(mx, f->p[T[t + size_t(q)]]); } a[0] = int((mn.x - f->gridLo.x) / h); a[1] = int((mn.y - f->gridLo.y) / h); a[2] = int((mn.z - f->gridLo.z) / h); b[0] = int((mx.x - f->gridLo.x) / h); b[1] = int((mx.y - f->gridLo.y) / h); b[2] = int((mx.z - f->gridLo.z) / h); };
	for (int pass = 0; pass < 2; ++pass) {
		for (size_t t = 0; t + 2 < T.size(); t += 3) { int a[3], b[3]; span(t, a, b); for (int z = a[2]; z <= b[2]; ++z) for (int y = a[1]; y <= b[1]; ++y) for (int x = a[0]; x <= b[0]; ++x) { const size_t c = (size_t(z) * size_t(f->gy) + size_t(y)) * size_t(f->gx) + size_t(x); if (!pass) ++cnt[c + 1]; else f->cellTri[cnt[c]++] = uint32_t(t / 3); } }
		if (!pass) { for (size_t c = 0; c < cells; ++c) cnt[c + 1] += cnt[c]; f->cell = cnt; f->cellTri.resize(cnt[cells]); }
	}
	std::lock_guard<std::mutex> g(gLock); gFits.insert(gFits.begin(), {key, f}); if (gFits.size() > 48) gFits.pop_back(); return f;
}

// ------------------------------------------------------------------ Orte auf der Haut
SkinSpot skinRay(const BodyFit& f, V3 o, V3 dir, float reach, uint32_t zones, bool last) {
	SkinSpot best; const BodySkin& S = gData.skin; if (f.cell.empty() || len2(dir) < 1e-12f) return best; dir = norm(dir); const float h = f.gridH; const int dim[3] = {f.gx, f.gy, f.gz}; const float og[3] = {(o.x - f.gridLo.x) / h, (o.y - f.gridLo.y) / h, (o.z - f.gridLo.z) / h}, dg[3] = {dir.x, dir.y, dir.z};
	float t0 = 0, t1 = reach / h; for (int a = 0; a < 3; ++a) { if (std::fabs(dg[a]) < 1e-9f) { if (og[a] < 0 || og[a] >= float(dim[a])) return best; continue; } float x0 = (0 - og[a]) / dg[a], x1 = (float(dim[a]) - og[a]) / dg[a]; if (x0 > x1) std::swap(x0, x1); t0 = std::max(t0, x0); t1 = std::min(t1, x1); } if (t0 > t1) return best;
	int c[3], st[3]; float tn[3], td[3]; for (int a = 0; a < 3; ++a) { const float p = og[a] + dg[a] * (t0 + 1e-4f); c[a] = std::clamp(int(std::floor(p)), 0, dim[a] - 1); st[a] = dg[a] > 0 ? 1 : -1; td[a] = std::fabs(dg[a]) < 1e-9f ? 1e30f : 1 / std::fabs(dg[a]); tn[a] = std::fabs(dg[a]) < 1e-9f ? 1e30f : ((dg[a] > 0 ? float(c[a] + 1) : float(c[a])) - og[a]) / dg[a]; }
	float bt = last ? -1.f : 1e30f; uint32_t bi = 0; float bu = 0, bv = 0;
	for (int guard = 0; guard < 4096; ++guard) {
		const size_t cell = (size_t(c[2]) * size_t(f.gy) + size_t(c[1])) * size_t(f.gx) + size_t(c[0]); const float tend = std::min(tn[0], std::min(tn[1], tn[2]));
		for (uint32_t k = f.cell[cell]; k < f.cell[cell + 1]; ++k) {
			const uint32_t t = f.cellTri[k]; if (!(triZones(S, t) & zones)) continue; const V3 a = f.p[S.tri[t * 3]], e1 = f.p[S.tri[t * 3 + 1]] - a, e2 = f.p[S.tri[t * 3 + 2]] - a, pv = cross(dir, e2); const float det = dot(e1, pv); if (std::fabs(det) < 1e-14f) continue;
			const V3 tv = o - a; const float u = dot(tv, pv) / det; if (u < -1e-5f || u > 1 + 1e-5f) continue; const V3 qv = cross(tv, e1); const float v = dot(dir, qv) / det; if (v < -1e-5f || u + v > 1 + 1e-5f) continue; const float tt = dot(e2, qv) / det; if (tt < 0 || tt > reach) continue;
			if (last ? tt > bt : tt < bt) { bt = tt; bi = t; bu = u; bv = v; }
		}
		if (!last && bt < 1e29f && bt / h <= tend + 1e-3f) break; // der Treffer liegt in dieser Zelle: naeher wird keiner
		if (tend > t1) break; const int a = tn[0] <= tn[1] && tn[0] <= tn[2] ? 0 : tn[1] <= tn[2] ? 1 : 2; c[a] += st[a]; if (c[a] < 0 || c[a] >= dim[a]) break; tn[a] += td[a];
	}
	if (last ? bt < 0 : bt > 1e29f) return best; spot(f, S, bi, 1 - bu - bv, bu, bv, bt, best); return best;
}
SkinSpot skinNear(const BodyFit& f, V3 p, uint32_t zones) {
	SkinSpot best; const BodySkin& S = gData.skin; if (f.cell.empty()) return best; const float h = f.gridH; const int dim[3] = {f.gx, f.gy, f.gz}; int c[3]; const float g[3] = {(p.x - f.gridLo.x) / h, (p.y - f.gridLo.y) / h, (p.z - f.gridLo.z) / h}; float out = 0;
	for (int a = 0; a < 3; ++a) { c[a] = std::clamp(int(std::floor(g[a])), 0, dim[a] - 1); out = std::max(out, std::max(-g[a], g[a] - float(dim[a]))); }
	float bd = 1e30f; uint32_t bi = 0; float bu = 0, bv = 0, bw = 0; const int most = std::max(dim[0], std::max(dim[1], dim[2]));
	for (int r = 0; r <= most; ++r) {
		for (int z = c[2] - r; z <= c[2] + r; ++z) { if (z < 0 || z >= dim[2]) continue; for (int y = c[1] - r; y <= c[1] + r; ++y) { if (y < 0 || y >= dim[1]) continue; const bool edge = std::abs(z - c[2]) == r || std::abs(y - c[1]) == r;
			for (int x = c[0] - r; x <= c[0] + r; x += edge ? 1 : std::max(1, 2 * r)) { if (x < 0 || x >= dim[0]) continue; const size_t cell = (size_t(z) * size_t(f.gy) + size_t(y)) * size_t(f.gx) + size_t(x);
				for (uint32_t k = f.cell[cell]; k < f.cell[cell + 1]; ++k) { const uint32_t t = f.cellTri[k]; if (!(triZones(S, t) & zones)) continue; float u, v, w; const V3 q = closest(p, f.p[S.tri[t * 3]], f.p[S.tri[t * 3 + 1]], f.p[S.tri[t * 3 + 2]], u, v, w); const float d = dist(q, p); if (d < bd) { bd = d; bi = t; bu = u; bv = v; bw = w; } } } } }
		if (bd < 1e29f && bd <= (float(r) + std::max(0.f, out)) * h) break;
	}
	if (bd > 1e29f) return best; spot(f, S, bi, bu, bv, bw, bd, best); return best;
}
namespace {
uint32_t boneZones(BodyBone b) { // Zonen, deren Haut um diesen Knochen liegt: der Ring soll nie einen anderen Koerperteil treffen
	auto z = [](Zone a) { return zoneBit(a); }; const int i = int(b);
	if (b == BodyBone::Pelvis || b == BodyBone::Spine1) return z(Zone::Huefte) | z(Zone::Bauch); if (b == BodyBone::Spine2) return z(Zone::Bauch) | z(Zone::Brust); if (b == BodyBone::Spine3 || b == BodyBone::ClavicleL || b == BodyBone::ClavicleR) return z(Zone::Brust);
	if (b == BodyBone::Neck) return z(Zone::Hals); if (b == BodyBone::Head) return z(Zone::Kopf);
	for (int side = 0; side < 2; ++side) { const uint32_t arm = side ? z(Zone::OberarmR) | z(Zone::UnterarmR) | z(Zone::HandR) : z(Zone::OberarmL) | z(Zone::UnterarmL) | z(Zone::HandL), leg = side ? z(Zone::OberschenkelR) | z(Zone::UnterschenkelR) | z(Zone::FussR) : z(Zone::OberschenkelL) | z(Zone::UnterschenkelL) | z(Zone::FussL);
		if (i >= int(onSide(BodyBone::UpperArmL, side)) && i <= int(onSide(BodyBone::PinkyL3, side))) return arm; if (i >= int(onSide(BodyBone::ThighL, side)) && i <= int(onSide(BodyBone::BallL, side))) return leg; }
	return kAllZones;
}
} // namespace
SkinSpot skinRound(const BodyFit& f, BodyBone b, float t, float angle) {
	const Xf& x = f.bone(b); const V3 o = mix(x.p, f.end[size_t(b)], t), d = x.dir({std::cos(angle), std::sin(angle), 0}); SkinSpot s = skinRay(f, o, d, .6f, boneZones(b), true); if (!s.ok()) s = skinRay(f, o, d, .6f); if (!s.ok()) s = skinNear(f, o + d * .05f); return s;
}
void spotWeights(const SkinSpot& s, SkinVertex& v) {
	const BodySkin& S = gData.skin; float w[kRigBones] = {}; if (S.bone.empty() || s.a >= S.bone.size() || s.b >= S.bone.size() || s.c >= S.bone.size()) return; const uint32_t id[3] = {s.a, s.b, s.c}; const float part[3] = {s.u, s.v, s.w};
	for (int k = 0; k < 3; ++k) for (size_t q = 0; q < 4; ++q) w[S.bone[id[k]][q]] += S.weight[id[k]][q] * part[k];
	float sum = 0; for (int k = 0; k < 4; ++k) { int top = 0; for (int q = 1; q < kRigBones; ++q) if (w[q] > w[top]) top = q; v.b[k] = uint8_t(top); v.w[k] = std::max(0.f, w[top]); sum += v.w[k]; w[top] = -1; }
	if (sum < 1e-6f) { v.b[0] = uint8_t(BodyBone::Pelvis); v.w[0] = 1; v.w[1] = v.w[2] = v.w[3] = 0; return; } for (float& q : v.w) q /= sum;
}
} // namespace aether
