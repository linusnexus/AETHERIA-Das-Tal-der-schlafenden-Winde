// Bahnen der Schlaege: glattes Lesen der Schluesselbilder, Tempo der Schneide, Schnittebenen. Dazu die Buecher der acht Waffenarten.
#include "Aether/Arms.h"
#include "Arms/List.h"
#include <cstddef>
#include <cstring>

namespace aether {
namespace {
constexpr int kN = int(sizeof(StrikeKey) / sizeof(float)); static_assert(sizeof(StrikeKey) == 43 * sizeof(float), "nur floats: at() liest das Bild als Zahlenreihe");
constexpr int at3(size_t o) { return int(o / sizeof(float)); }
constexpr int kVec[] = {at3(offsetof(StrikeKey, hand)), at3(offsetof(StrikeKey, off)), at3(offsetof(StrikeKey, elbow)), at3(offsetof(StrikeKey, elbow2)), at3(offsetof(StrikeKey, dir)), at3(offsetof(StrikeKey, dir2)), at3(offsetof(StrikeKey, hip)), at3(offsetof(StrikeKey, foot)), at3(offsetof(StrikeKey, foot)) + 3};
struct Row { float f[kN]; };
Row row(const StrikeKey& k) { Row r; std::memcpy(&r, &k, sizeof r); return r; }
V3 vec(const Row& r, int i) { return {r.f[i], r.f[i + 1], r.f[i + 2]}; }
float slope(float d0, float d1, float h0, float h1) { if (d0 * d1 <= 0) return 0; const float w0 = 2 * h1 + h0, w1 = h1 + 2 * h0; return (w0 + w1) / (w0 / d0 + w1 / d1); }
V3 slope(V3 d0, V3 d1, float h0, float h1) { // laeuft glatt durch; wo der Weg umkehrt, haelt er an
	const float l0 = len(d0), l1 = len(d1); if (l0 < 1e-5f || l1 < 1e-5f) return {}; const float c = dot(d0, d1) / (l0 * l1), k = smooth(-.35f, .35f, c); return clampLen((d0 * h1 + d1 * h0) * (k / (h0 + h1)), 2.6f * std::min(l0, l1));
}
template <class T> T hermite(T a, T b, T ma, T mb, float h, float u) { const float u2 = u * u, u3 = u2 * u; return a * (2 * u3 - 3 * u2 + 1) + ma * (h * (u3 - 2 * u2 + u)) + b * (3 * u2 - 2 * u3) + mb * (h * (u3 - u2)); }
constexpr int kRun = 32, kPlane = 16; // Schritte je Schnitt, Normalen je Phase
V3 edgeOf(V3 dir, V3 want) { V3 e = want - dir * dot(want, dir); if (len2(e) < 1e-4f) e = V3{0, 0, -1} - dir * -dir.z; return norm(e, {0, 0, -1}); }
V3 restEdge(V3 dir) { return edgeOf(dir, norm(V3{.25f, 0, -1})); } // in Ruhe schaut die Schneide nach unten und vorn
}

StrikeKey StrikeAnim::at(float f) const {
	StrikeKey out_; const int n = int(key.size()); if (n == 0) return out_; if (n == 1 || f <= key.front().f) return key.front().k; if (f >= key.back().f) return key.back().k;
	int i = 0; while (i + 2 < n && f >= key[size_t(i) + 1].f) ++i; const At &A = key[size_t(i)], &B = key[size_t(i) + 1]; const float h = std::max(1e-4f, B.f - A.f), u = sat((f - A.f) / h); const bool l = i > 0, r = i + 2 < n; const Row a = row(A.k), b = row(B.k), p = l ? row(key[size_t(i) - 1].k) : a, q = r ? row(key[size_t(i) + 2].k) : b; const float hl = l ? std::max(1e-4f, A.f - key[size_t(i) - 1].f) : 1, hr = r ? std::max(1e-4f, key[size_t(i) + 2].f - B.f) : 1; Row o;
	for (int c = 0; c < kN; ++c) { const float d = (b.f[c] - a.f[c]) / h, ma = l ? slope((a.f[c] - p.f[c]) / hl, d, hl, h) : 0.f, mb = r ? slope(d, (q.f[c] - b.f[c]) / hr, h, hr) : 0.f; o.f[c] = hermite(a.f[c], b.f[c], ma, mb, h, u); }
	for (int v : kVec) { const V3 x = vec(a, v), y = vec(b, v), d = (y - x) * (1 / h), ma = l ? slope((x - vec(p, v)) * (1 / hl), d, hl, h) : V3{}, mb = r ? slope(d, (vec(q, v) - y) * (1 / hr), h, hr) : V3{}; V3 z = hermite(x, y, ma, mb, h, u);
		if (v == kVec[4] || v == kVec[5]) { const V3 nx = norm(x), ny = norm(y); if (dot(nx, ny) < -.35f) { V3 ax = cross(nx, ny); if (len2(ax) < 1e-4f) ax = {0, 0, 1}; z = rot(Quat::axis(ax, std::acos(clampf(dot(nx, ny), -1, 1)) * smooth(0, 1, u)), nx); } z = norm(z, nx); } o.f[v] = z.x; o.f[v + 1] = z.y; o.f[v + 2] = z.z; }
	std::memcpy(&out_, &o, sizeof o); return out_;
}
void StrikeAnim::seal() {
	auto tip = [&](float f) { const StrikeKey k = at(f); return rot(qYaw(k.spin), rot(qYaw(k.coil), k.hand * .5f) + k.dir * .8f); }; run.clear(); cutN.clear();
	// Tempo: Weg der Spitze ueber den Schnitt, neu verteilt auf eine Kurve, die anzieht, durchschiesst und auslaeuft
	for (V2 c : cut) {
		float way[kRun + 1] = {0}, goal[kRun + 1] = {0}; V3 last = tip(c.x); const float s = sat(snap - 1), tail = mix(1.f, .34f / std::max(1.f, snap - 1), s);
		for (int k = 1; k <= kRun; ++k) { const float q = float(k) / kRun, m = (float(k) - .5f) / kRun; const V3 p = tip(mix(c.x, c.y, q)); way[k] = way[k - 1] + dist(p, last); last = p; goal[k] = goal[k - 1] + mix(1.f, .30f + .70f * smooth(0, .30f, m), s) * mix(1.f, tail, smooth(.42f, 1.f, m)); }
		int j = 0; for (int k = 0; k <= kRun; ++k) { const float q = float(k) / kRun, want = way[kRun] * goal[k] / std::max(1e-5f, goal[kRun]); while (j + 1 < kRun && way[j + 1] < want) ++j; const float f = way[kRun] < .05f ? q : (float(j) + sat((want - way[j]) / std::max(1e-5f, way[j + 1] - way[j]))) / kRun; run.push_back(mix(c.x, c.y, mix(q, f, .8f))); } }
	{ const float v0 = run.size() > 1 ? (run.back() - run[run.size() - 2]) * kRun / std::max(.1f, cut.back().y - cut.back().x) : 1.f; out = clampf(v0 * recover / std::max(.02f, active), .7f, 2.4f); } // so schnell laeuft der Schnitt in den Ausklang
	// Schnittebenen
	const int N = 3 * kPlane + 1; std::vector<V3> e(size_t(N), V3{}); std::vector<bool> has(size_t(N), false); const float h = .03f;
	for (int k = 0; k < N; ++k) { const float f = float(k) / kPlane; bool in = false; for (V2 c : cut) in |= f >= c.x - .01f && f <= c.y + .01f; if (!in) continue; float lo = f - h, hi = f + h; for (V2 c : cut) if (f >= c.x - .01f && f <= c.y + .01f) { lo = std::max(lo, c.x); hi = std::min(hi, c.y); } const Quat back = qYaw(-at(f).spin); const V3 d = at(f).dir, v = rot(back, tip(hi) - tip(lo)) * (1 / std::max(.01f, hi - lo)); const V3 w = v - d * dot(v, d); if (len(w) < .25f * len(v) || len(w) < .35f) continue; e[size_t(k)] = norm(w); has[size_t(k)] = true; }
	int first = -1, end = -1; for (int k = 0; k < N; ++k) if (has[size_t(k)]) { if (first < 0) first = k; end = k; }
	for (int k = 0; k < N; ++k) { const float f = float(k) / kPlane; const V3 d = at(f).dir, r = restEdge(d); V3 w = r; if (first >= 0) { if (k < first) w = norm(mix(r, edgeOf(d, e[size_t(first)]), smooth(.05f, .7f, f / std::max(.2f, float(first) / kPlane))), r); else if (k > end) w = norm(mix(edgeOf(d, e[size_t(end)]), r, smooth(2.35f, 2.95f, f)), r); else if (has[size_t(k)]) { V3 sum = e[size_t(k)] * 2; if (k > first && has[size_t(k) - 1]) sum += e[size_t(k) - 1]; if (k < end && has[size_t(k) + 1]) sum += e[size_t(k) + 1]; w = edgeOf(d, norm(sum, e[size_t(k)])); } else { int a = k, b = k; while (!has[size_t(a)]) --a; while (!has[size_t(b)]) ++b; w = edgeOf(d, norm(mix(e[size_t(a)], e[size_t(b)], smooth(float(a), float(b), float(k))), r)); } } cutN.push_back(norm(cross(d, w), {0, 1, 0})); }
}
V3 StrikeAnim::plane(float f) const { if (cutN.empty()) return {0, 1, 0}; const float x = clampf(f * kPlane, 0, float(cutN.size() - 1)); const size_t i = std::min(cutN.size() - 1, size_t(x)), j = std::min(cutN.size() - 1, i + 1); const V3 m = mix(cutN[i], cutN[j], x - float(i)); return norm(m, cutN[i]); }
float StrikeAnim::path(float p) const {
	if (p <= 0) return 0; if (p < 1) return 1 - std::pow(1 - p, tense);
	for (size_t c = 0; c < cut.size(); ++c) if (p >= cut[c].x && p <= cut[c].y && run.size() >= (c + 1) * (kRun + 1)) { const float q = sat((p - cut[c].x) / std::max(1e-4f, cut[c].y - cut[c].x)) * kRun; const size_t i = std::min(size_t(kRun - 1), size_t(q)), o = c * (kRun + 1); return mix(run[o + i], run[o + i + 1], q - float(i)); }
	if (p < 2) return p; const float r = std::min(1.f, p - 2); return 2 + hermite(0.f, 1.f, out, .5f, 1.f, r);
}

const char* armKey(Arm a) { static const char* const k[] = {"sword", "great", "twin", "spear", "hammer", "bow", "staff", "scythe"}; return a < Arm::Count ? k[size_t(a)] : ""; }
const char* blowKey(Blow b) { static const char* const k[] = {"", "l1", "l2", "l3", "l4", "l5", "heavy", "charged", "sprint", "leap", "roll", "f1", "f2", "f3"}; return b < Blow::Count ? k[size_t(b)] : ""; }

namespace {
Grip grip(float root, float tip, float butt, float second, float lay, float curl, Holster rest, float slide = 0) { Grip g; g.on = true; g.root = root; g.tip = tip; g.butt = butt; g.second = second; g.lay = lay; g.curl = curl; g.rest = rest; g.slide = slide; return g; }
std::vector<ArmBook> books() {
	std::vector<ArmBook> b(size_t(Arm::Count)); armSword(b[0]); b[0].own = true;
	void (*const make[size_t(Arm::Count)])(ArmBook&) = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}; // hier traegt sich eine neue Waffenart ein: armGreat, armTwin ...
	for (size_t i = 1; i < b.size(); ++i) { b[i] = b[0]; b[i].own = false; ArmHold& H = b[i].hold; Grip &L = H.grip[0], &R = H.grip[1];
		switch (Arm(i)) { // Griffe, solange die eigene Datei fehlt
		case Arm::Great: R = grip(.24f, 1.52f, -.36f, -.27f, .5f, .92f, Holster::Back, .10f); H.weight = 1.6f; break;
		case Arm::Twin: R = grip(.10f, .76f, -.12f, -.09f, .55f, .97f, Holster::HipR); L = grip(.10f, .76f, -.12f, -.09f, .55f, .97f, Holster::HipL); H.weight = .75f; break;
		case Arm::Spear: R = grip(1.02f, 1.42f, -.95f, .55f, .75f, .90f, Holster::Back, .30f); H.weight = 1.15f; break;
		case Arm::Hammer: R = grip(.62f, .92f, -.42f, -.33f, .5f, .88f, Holster::Back, .10f); H.weight = 2.f; break;
		case Arm::Bow: L = grip(-.70f, .70f, -.70f, 0, .2f, .90f, Holster::BackL); R = {}; H.main = 0; break;
		case Arm::Staff: R = grip(.78f, 1.02f, -.88f, -.45f, .4f, .92f, Holster::Back, .20f); break;
		case Arm::Scythe: R = grip(.70f, 1.06f, -.92f, -.50f, .4f, .90f, Holster::Back, .20f); H.weight = 1.35f; break;
		default: break; }
		if (make[i]) { make[i](b[i]); b[i].own = true; } }
	return b;
}
}
const ArmBook& armBook(Arm a) { static const std::vector<ArmBook> b = books(); return b[a < Arm::Count ? size_t(a) : 0]; }
const StrikeAnim& strikeAnim(Arm a, Blow b) { const ArmBook& B = armBook(a); const StrikeAnim& s = B.blow[b < Blow::Count ? size_t(b) : 0]; return s.ok() || b == Blow::None ? s : armBook(Arm::Sword).blow[size_t(b)]; }
} // namespace aether
