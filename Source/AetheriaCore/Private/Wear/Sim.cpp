// Bewegung von Rock, Schoss, Umhang, Schalenden und Schnueren: Ketten im Rahmen des Beckens, Beine als Kapseln, Rumpf als flache Kapsel
#include "Build.h"

namespace aether {
namespace {
struct Cap { V3 a, b, side /* Achse, laengs der der Rumpf breiter ist */; float ra = .1f, rb = .1f; bool trunk = false; };
constexpr float kFlat = .66f; // der Rumpf ist seitlich breiter: diese Richtung zaehlt weniger
V3 rel(const Xf& rest, const Xf& now, V3 p) { return now.at(rot(rest.q.inv(), p - rest.p)); }
V3 relDir(const Xf& rest, const Xf& now, V3 d) { return rot(now.q, rot(rest.q.inv(), d)); }
V3 node(const WearMesh& m, const WearChain& c, int j) { return j < int(c.n) ? m.bones[size_t(c.first + j)].rest.p : c.tip; }
int b(BodyBone x) { return int(x); }
void caps(const WearMesh& m, const std::vector<Xf>& at, Cap* k) { // vier Beinkapseln, zwei fuer den Rumpf
	for (int s = 0; s < 2; ++s) { const V3 h = at[size_t(b(onSide(BodyBone::ThighL, s)))].p, kn = at[size_t(b(onSide(BodyBone::CalfL, s)))].p, an = at[size_t(b(onSide(BodyBone::FootL, s)))].p; k[s * 2] = {h, kn, {}, m.legR[0], m.legR[1], false}; k[s * 2 + 1] = {kn, an, {}, m.legR[1] * .98f, m.legR[2], false}; }
	const Xf& P = at[size_t(b(BodyBone::Pelvis))]; const Xf& S = at[size_t(b(BodyBone::Spine3))]; const Xf& N = at[size_t(b(BodyBone::Neck))]; const V3 side = rot(P.q, {0, 1, 0}), side2 = rot(S.q, {0, 1, 0}); const float r = m.trunkR; const V3 up = norm(S.p - P.p), f1 = rot(P.q, {1, 0, 0}), f2 = rot(S.q, {1, 0, 0}); (void)up; const float dx = .012f; k[4] = {P.p - f1 * dx, S.p - f2 * dx, side, r, r, true}; k[5] = {S.p - f2 * dx, mix(S.p, N.p, .72f) - f2 * dx, side2, r, r * .86f, true};
}
float over(const Cap& c, V3 p, V3& n) { // Abstand zur Kapsel, n zeigt hinaus
	const V3 d = c.b - c.a; const float t = clampf(dot(p - c.a, d) / std::max(1e-9f, len2(d)), 0, 1); V3 v = p - (c.a + d * t); if (c.trunk) v = v - c.side * (dot(v, c.side) * (1 - kFlat)); const float l = len(v); n = l > 1e-5f ? v * (1 / l) : V3{0, 0, 1}; return l - mix(c.ra, c.rb, t);
}
// Wohin jeder Knoten von selbst will: am Rumpf, und wo ein Schenkel nach aussen drueckt, mit ihm
void goals(const WearMesh& m, const std::vector<Xf>& at, float floor, std::vector<V3>& goal, std::vector<V3>& lead) {
	goal.clear(); lead.clear(); const auto R = [&](int k) -> const Xf& { return m.bones[size_t(k)].rest; }; const float zk = R(b(BodyBone::CalfL)).p.z;
	for (const WearChain& c : m.chain) { const Xf& r0 = R(c.root); const Xf& r1 = at[c.root]; V3 prev; for (int j = 0; j <= int(c.n); ++j) { const V3 r = node(m, c, j); V3 g = rel(r0, r1, r); const V3 q = node(m, c, std::max(j, 1)); V3 o = norm(V3{q.x - r0.p.x, q.y, 0}, {-1, 0, 0}); if (c.kind != 1) o = norm(V3{std::min(-.05f, q.x - r0.p.x), q.y * .2f, 0}); V3 out = relDir(r0, r1, o);
			if (c.kind == 1 && j > 0) { const float side = smooth(-.07f, .07f, r.y); V3 w, dir; for (int s = 0; s < 2; ++s) { const float k = s ? side : 1 - side; if (k <= 0) continue; const int th = b(onSide(BodyBone::ThighL, s)); V3 h = rel(R(th), at[size_t(th)], {r.x, r.y, std::max(r.z, zk)}); if (r.z < zk) h.z -= zk - r.z; w += h * k; dir += relDir(R(th), at[size_t(th)], o) * k; } const float push = dot(w - g, out), t = smooth(0, .05f, push) * smooth(r0.p.z + .05f, r0.p.z - .12f, r.z); g = mix(g, w, t); out = norm(mix(out, dir, t), out);
				const float want = dist(node(m, c, j), node(m, c, j - 1)); g = prev + norm(g - prev, {0, 0, -1}) * want; if (g.z < floor + .012f) g.z = floor + .012f; }
			goal.push_back(g); lead.push_back(out); prev = g; } }
}
void write(const WearMesh& m, const std::vector<Xf>& at, const std::vector<V3>& p, std::vector<Xf>& out) {
	out.resize(m.bones.size()); for (size_t k = 0; k < size_t(kWearBones) && k < at.size(); ++k) out[k] = at[k]; size_t o = 0;
	for (const WearChain& c : m.chain) { const Xf& r0 = m.bones[c.root].rest; const Xf& r1 = at[c.root]; const Quat turn = (r1.q * r0.q.inv()).normalized(); Quat q = turn; for (int j = 0; j < int(c.n); ++j) { const V3 d = norm(node(m, c, j + 1) - node(m, c, j), {0, 0, -1}), was = rot(q, d), now = norm(p[o + size_t(j) + 1] - p[o + size_t(j)], was); q = (Quat::between(was, now) * q).normalized(); out[size_t(c.first + j)] = {p[o + size_t(j)], q}; } o += size_t(c.n) + 1; }
}
float moved(const Xf& a, const Xf& c) { return std::max(dist(a.p, c.p), .4f * std::max(dist(rot(a.q, {1, 0, 0}), rot(c.q, {1, 0, 0})), dist(rot(a.q, {0, 0, 1}), rot(c.q, {0, 0, 1})))); }
const BodyBone kWatch[] = {BodyBone::Pelvis, BodyBone::Spine3, BodyBone::ThighL, BodyBone::ThighR, BodyBone::CalfL, BodyBone::CalfR};
}

void wearRest(const WearMesh& m, const std::vector<Xf>& body, float floor, std::vector<Xf>& out) { std::vector<V3> g, l; if (body.size() < size_t(kWearBones)) return; goals(m, body, floor, g, l); write(m, body, g, out); }

void WearSim::tick(const WearMesh& m, const std::vector<Xf>& body, V3 wind, float floor, float dt, std::vector<Xf>& out) {
	if (body.size() < size_t(kWearBones)) return; if (m.chain.empty()) { out.assign(body.begin(), body.begin() + kWearBones); out.resize(m.bones.size()); return; }
	size_t n = 0; for (const WearChain& c : m.chain) n += size_t(c.n) + 1; const Xf root = body[size_t(b(BodyBone::Pelvis))]; if (of != &m || p.size() != n || dist(root.p, last) > 1.5f || !(dt >= 0)) on = false;
	if (!on) { goals(m, body, floor, goal, lead); p = goal; q = p; vel.assign(n, V3{}); going = {}; still = 0; on = true; of = &m; last = root.p; was.assign(body.begin(), body.begin() + kWearBones); write(m, body, p, out); return; }
	if (dt < 1e-5f) { write(m, body, p, out); return; }
	if (asleep()) { bool wake = dist(wind, breeze) > .15f; for (BodyBone k : kWatch) wake = wake || moved(body[size_t(b(k))], bed[size_t(b(k))]) > .003f; if (!wake) { const V3 d = root.p - last; for (V3& e : p) e += d; last = root.p; was.assign(body.begin(), body.begin() + kWearBones); write(m, body, p, out); return; } still = 0; }
	const std::vector<V3> before = p; const float span = std::min(dt, .1f); const int want = std::clamp(int(std::ceil(span * 90 - .01f)), 1, 9); const float h = span / float(want); const V3 shift = root.p - last, speed = shift * (1 / dt); const V3 kick = clampLen((going - speed) * .8f, 4.f); going = speed; for (size_t i = 0; i < n; ++i) { p[i] += shift; vel[i] += kick; }
	std::vector<Xf> at(body.begin(), body.begin() + kWearBones); const std::vector<Xf> from = was;
	for (int s = 0; s < want; ++s) { // Beine und Rumpf wandern gleichmaessig ueber die Schritte
		const float t = float(s + 1) / float(want); for (BodyBone k : {BodyBone::Pelvis, BodyBone::Spine3, BodyBone::Neck, BodyBone::ThighL, BodyBone::ThighR, BodyBone::CalfL, BodyBone::CalfR, BodyBone::FootL, BodyBone::FootR}) { const size_t i = size_t(b(k)); at[i] = {mix(from[i].p + shift, body[i].p, t), slerp(from[i].q, body[i].q, t)}; } if (want > 1 || s == 0) goals(m, at, floor, goal, lead); Cap K[6]; caps(m, at, K); clock += h; q = p; const float damp = std::exp(-h * 3.4f); const float loose = 1 - .86f * smooth(.8f, 4.5f, len(going - wind)); // im Fahrtwind haelt der Schnitt nicht mehr dagegen
		size_t o = 0; for (const WearChain& c : m.chain) { p[o] = goal[o]; const float grip = std::min(.5f, (c.kind == 2 ? 2.6f : c.kind == 0 ? 2.4f : 2.2f) * h); for (int j = 1; j <= int(c.n); ++j) { const size_t i = o + size_t(j); V3& w = vel[i]; w = w * damp; const V3 gust = wind * (1 + .32f * std::sin(clock * 2.1f + float(i) * .37f) + .2f * std::sin(clock * 5.3f + float(i) * .9f)); w += (gust - going * .75f - w) * grip; w.z -= 9.81f * h; w = clampLen(w, 6); p[i] += w * h; } o += size_t(c.n) + 1; }
		for (int it = 0; it < 4; ++it) { o = 0; for (size_t ci = 0; ci < m.chain.size(); ++ci) { const WearChain& c = m.chain[ci]; for (int j = 1; j <= int(c.n); ++j) { const size_t i = o + size_t(j); const float L = dist(node(m, c, j), node(m, c, j - 1)); p[i] += (goal[i] - p[i]) * std::min(.5f, sat(c.stiff) * .06f * loose * (1.6f - float(j) / float(c.n)));
					const V3 d = p[i] - p[i - 1]; const float l = len(d); if (l > 1e-6f) p[i] = p[i - 1] + d * (L / l); const float sag = c.wide * c.wide * .5f / .11f; // zwischen zwei Ketten liegt der Stoff als Sehne an
					for (int k = 0; k < 6; ++k) { if ((c.kind == 1 && k == 5)) continue; V3 nn; const float need = c.thick + (k < 4 ? std::min(.034f, sag) + (c.kind == 1 ? .022f * smooth(.10f, .30f, std::fabs(K[k].a.z - K[k].b.z) < 1e-3f ? 1.f : std::hypot(K[k].b.x - K[k].a.x, K[k].b.y - K[k].a.y)) : .02f) : 0), rest0 = need; float dd = over(K[k], p[i], nn); if (dd >= rest0) continue; if (dot(nn, lead[i]) < -.1f) { nn = lead[i]; } p[i] += nn * std::min(rest0 - dd, .03f); }
					if (p[i].z < floor + .012f) p[i].z = floor + .012f; }
				o += size_t(c.n) + 1; }
			o = 0; for (size_t ci = 0; ci < m.chain.size(); ++ci) { const WearChain& c = m.chain[ci]; if (c.right >= 0) { size_t o2 = 0; for (int e = 0; e < int(c.right); ++e) o2 += size_t(m.chain[size_t(e)].n) + 1; const WearChain& e = m.chain[size_t(c.right)]; for (int j = 1; j <= std::min(int(c.n), int(e.n)); ++j) { const float D = dist(node(m, c, j), node(m, e, j)); const V3 d = p[o2 + size_t(j)] - p[o + size_t(j)]; const float l = len(d); const float w = l > D * 1.12f ? l - D * 1.12f : l < D * .62f ? l - D * .62f : 0; if (l > 1e-6f && w != 0) { const V3 f = d * (w / l * .4f); p[o + size_t(j)] += f; p[o2 + size_t(j)] -= f; } } } o += size_t(c.n) + 1; } }
		o = 0; for (const WearChain& c : m.chain) { for (int j = 1; j <= int(c.n); ++j) { const size_t i = o + size_t(j); const float L = dist(node(m, c, j), node(m, c, j - 1)); const V3 d = p[i] - p[i - 1]; const float l = len(d); if (l > 1e-6f) p[i] = p[i - 1] + d * (L / l); } o += size_t(c.n) + 1; } // zuletzt gilt die Laenge
		for (size_t i = 0; i < n; ++i) vel[i] = clampLen((p[i] - q[i]) * (1 / h), 5); }
	last = root.p; float stir = 0; for (BodyBone k : kWatch) stir = std::max(stir, moved(body[size_t(b(k))], was[size_t(b(k))])); for (size_t i = 0; i < n; ++i) stir = std::max(stir, dist(p[i], before[i])); was.assign(body.begin(), body.begin() + kWearBones); still = stir < .0004f && len(wind) < .4f ? still + 1 : 0; if (asleep()) { bed = was; breeze = wind; } write(m, body, p, out);
}
void WearSim::settle(const WearMesh& m, const std::vector<Xf>& body, float floor, std::vector<Xf>& out, float seconds) { reset(); tick(m, body, {}, floor, 0, out); for (int k = 0; k < int(seconds * 60); ++k) tick(m, body, {}, floor, 1 / 60.f, out); }
} // namespace aether
