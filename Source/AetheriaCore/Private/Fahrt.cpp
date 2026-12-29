#include "Aether/Fahrt.h"
#include "Aether/Collision.h"

namespace aether {
static float stuetz(const float* x, const float* h, float v) { // stueckweise gerade, aussen bleibt der Randwert
	const float s = x[1] > x[0] ? 1.f : -1.f; if ((v - x[0]) * s <= 0) return 0; for (int i = 1; i < kFahrtK; ++i) if ((v - x[i]) * s <= 0) return mix(h[i - 1], h[i], (v - x[i - 1]) / (x[i] - x[i - 1])); return h[kFahrtK - 1];
}
float Fahrt::hub(const FahrtLage& l, V3 r) { return r.x < kFahrtVorn ? stuetz(kFahrtX, l.schwanz, r.x) : stuetz(kFahrtY, l.flosse, std::fabs(r.y)); }
static V3 rein(const FahrtLage& l, V3 w) { V3 r = l.x.toLocal(w); r.z -= Fahrt::hub(l, r); return r; }
static V3 raus(const FahrtLage& l, V3 r) { r.z += Fahrt::hub(l, r); return l.x.at(r); }
V3 Fahrt::innen(V3 w) const { return rein(jetzt, w); }
V3 Fahrt::aussen(V3 r) const { return raus(jetzt, r); }
V3 Fahrt::tempo(V3 w) const { return on() ? (raus(bald, rein(jetzt, w)) - w) * (1 / vor) : V3{}; }
bool Fahrt::nah(V3 w, float m) const { if (!on()) return false; const V3 r = innen(w); return r.x > lo.x - m && r.y > lo.y - m && r.z > lo.z - m && r.x < hi.x + m && r.y < hi.y + m && r.z < hi.z + m; }
bool Fahrt::unter(V3 w, float tief) const { if (!on()) return false; RayHit h; h.t = tief; ray(w, {0, 0, -1}, h, false); return h.hit; }

void Fahrt::ray(V3 o, V3 d, RayHit& r, bool camera) const {
	if (!on()) return; const V3 a = jetzt.x.toLocal(o), v = rot(jetzt.x.q.inv(), d); float m = 0; for (int i = 0; i < kFahrtK; ++i) m = std::max(m, std::max(std::fabs(jetzt.schwanz[i]), std::fabs(jetzt.flosse[i])));
	float t0 = 0, t1 = r.t; { const float A[3] = {a.x, a.y, a.z}, V[3] = {v.x, v.y, v.z}, L[3] = {lo.x, lo.y, lo.z - m}, H[3] = {hi.x, hi.y, hi.z + m}; for (int k = 0; k < 3; ++k) { if (std::fabs(V[k]) < 1e-7f) { if (A[k] < L[k] || A[k] > H[k]) return; continue; } float p = (L[k] - A[k]) / V[k], q = (H[k] - A[k]) / V[k]; if (p > q) std::swap(p, q); t0 = std::max(t0, p); t1 = std::min(t1, q); } }
	if (t0 >= t1) return; float cut[3 * kFahrtK + 3]; int n = 0; cut[n++] = t0; const auto teil = [&](float t) { if (t > t0 + 1e-4f && t < t1 - 1e-4f) cut[n++] = t; };
	if (std::fabs(v.x) > 1e-6f) { teil((kFahrtVorn - a.x) / v.x); for (float x : kFahrtX) teil((x - a.x) / v.x); } if (std::fabs(v.y) > 1e-6f) for (float y : kFahrtY) { teil((y - a.y) / v.y); teil((-y - a.y) / v.y); }
	std::sort(cut, cut + n); cut[n++] = t1;
	for (int i = 0; i + 1 < n; ++i) { // zwischen zwei Stuetzstellen bleibt der Strahl auch in Ruhelage gerade
		V3 p = a + v * cut[i], q = a + v * cut[i + 1]; const V3 e = (q - p) * std::min(.5f, 1e-3f / std::max(1e-6f, len(q - p))); p.z -= hub(jetzt, p + e); q.z -= hub(jetzt, q - e); const float l = len(q - p); if (l < 1e-6f) continue; const V3 w = (q - p) * (1 / l);
		const float vorn = i ? .02f : 0.f, hinten = i + 2 < n ? .02f : 0.f; /* die Stuecke ueberlappen, sonst schluepft ein Strahl genau durch die Fuge */ const RayHit h = c->ray(p - w * vorn, w, l + vorn + hinten, camera); if (!h.hit) continue; r.hit = true; r.t = cut[i] + (cut[i + 1] - cut[i]) * ((h.t - vorn) / l); r.n = rot(jetzt.x.q, h.n); r.mat = h.mat; r.flags = h.flags; return;
	}
}
void Fahrt::capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const {
	if (!on()) return; const V3 m = jetzt.x.toLocal((a + b) * .5f); const float h = hub(jetzt, m), g = len(b - a) * .5f + r + .5f; if (m.x < lo.x - g || m.y < lo.y - g || m.z - h < lo.z - g || m.x > hi.x + g || m.y > hi.y + g || m.z - h > hi.z + g) return;
	V3 p = jetzt.x.toLocal(a), q = jetzt.x.toLocal(b); p.z -= h; q.z -= h; const size_t n0 = out.size(); c->capsule(p, q, r, out); for (size_t i = n0; i < out.size(); ++i) { out[i].n = rot(jetzt.x.q, out[i].n); out[i].p.z += h; out[i].p = jetzt.x.at(out[i].p); }
}
} // namespace aether
