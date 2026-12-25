// Schuss und Gegenschuss: Die Kamera bleibt immer auf derselben Seite der Linie zwischen beiden Koepfen, das Gesicht steht im oberen Drittel, unten bleibt Platz fuer die Zeile.
#include "Aether/Show.h"

namespace aether {
bool TalkCam::frame(const World& w, const TalkShot& in, TalkCut cut, float side, float drift, V3& pos, Quat& rot_, float& fov) {
	const bool back = cut == TalkCut::Back; const V3 A = back ? in.you : in.me, B = back ? in.me : in.you; V3 f = flat(B - A); const float d = len(f); if (d < .25f) return false; f = f * (1 / d); const float s = back ? -side : side; const V3 r{-f.y, f.x, 0};
	const float dz = B.z - A.z, dv = clampf(drift, 0, 1); V3 look; // dz: der eine sitzt, der andere steht
	auto clear = [&](V3 p, V3 subj) {
		const V3 v = p - subj; const float n = len(v); if (n < .3f || w.col.ray(subj, v * (1 / n), n + .16f, true).hit) return false; if (w.terrain.height(p.x, p.y) > p.z - .22f && p.z < 236 && p.z > -60) return false;
		for (const V3& e : {V3{0, 0, -1}, V3{0, 0, 1}, V3{1, 0, 0}, V3{-1, 0, 0}, V3{0, 1, 0}, V3{0, -1, 0}}) if (w.col.ray(p, e, .15f, true).hit) return false;
		for (const V3& o : in.others) { const V3 q = o - subj; const float a = clampf(dot(q, v) / (n * n), 0, 1); if (len(q - v * a) < .34f) return false; } return true; };
	if (cut == TalkCut::Near) { // nah: von der eigenen Seite her, ein Viertel um das Gesicht herum
		for (const float az : {.46f, .30f, .62f}) { const V3 g = f * -std::cos(az) + r * (s * std::sin(az)); const float D = mix(1.34f, 1.24f, dv); pos = B + g * D + V3{0, 0, .02f - dz * .10f}; if (!clear(pos, B)) continue; look = B + V3{0, 0, -.085f} + r * (s * .02f); fov = 38; rot_ = lookQuat(norm(look - pos)); return true; }
		return false;
	}
	if (cut == TalkCut::Side) { const V3 m = (A + B) * .5f; for (const float D : {2.15f, 1.75f}) { pos = m + r * (s * mix(D, D - .12f, dv)) - f * .18f + V3{0, 0, -.06f}; if (!clear(pos, A) || !clear(pos, B)) continue; look = m + V3{0, 0, -.20f}; fov = 44; rot_ = lookQuat(norm(look - pos)); return true; } return false; }
	// ueber die Schulter: Kopf und Schulter des Zuhoerenden angeschnitten am Rand, das Gesicht gegenueber auf der anderen Seite der Mitte
	static const V3 at[] = {{.84f, .47f, .05f}, {.62f, .52f, .04f}, {.98f, .36f, .10f}, {.30f, .60f, .02f}};
	for (const V3& q : at) { const float D = d + q.x; pos = A - f * (q.x - .09f * dv) + r * (s * (q.y + .015f * dv)) + V3{0, 0, q.z - dz * .22f}; if (!clear(pos, B)) continue; const float half = std::tan(rad(20.f)) * D; look = B + V3{0, 0, -.115f * D / 2.4f} + r * (s * half * .24f); fov = 40; rot_ = lookQuat(norm(look - pos)); return true; }
	return false;
}

void TalkCam::tick(float dt, const World& w, const TalkShot& in, const Options& o, CamState& out, bool& hideLocal) {
	const bool want = in.on && o.autoCam && in.cut != TalkCut::None; t += dt;
	if (want) {
		const bool start = k < .02f, cut = in.no != no || start; if (cut) { no = in.no; t = 0; a = in.me; b = in.you; } else { a = damp(a, in.me, 4.5f, dt); b = damp(b, in.you, 4.5f, dt); } TalkShot q = in; q.me = a; q.you = b;
		if (start) { // Seite waehlen, auf der alle Einstellungen Platz haben; bei Gleichstand die, auf der die Kamera schon steht
			float best = -1; const V3 f = flat(q.you - q.me); const float now = dot(out.p - q.me, V3{-f.y, f.x, 0}) < 0 ? -1.f : 1.f; for (const float s : {now, -now}) { float n = 0; V3 p; Quat r; float v; for (const TalkCut c : {TalkCut::Over, TalkCut::Near, TalkCut::Back}) n += frame(w, q, c, s, 0, p, r, v) ? (c == TalkCut::Over ? 1.5f : 1.f) : 0.f; if (n > best + .01f) { best = n; side = s; } } }
		const float drift = o.reduced ? 0.f : 1 - std::exp(-t * .22f); V3 p; Quat r; float v = fov; bool ok = false; TalkCut got = TalkCut::None; for (const TalkCut c : {cut ? in.cut : shown, in.cut, TalkCut::Over, TalkCut::Near, TalkCut::Side}) if (c != TalkCut::None && (ok = frame(w, q, c, side, drift, p, r, v))) { got = c; break; }
		if (ok) { shown = got; pos = p; rot = r; fov = v; } k = o.reduced ? (ok ? 1.f : 0.f) : damp(k, ok ? 1.f : 0.f, 7.5f, dt); if (ok && k > .996f) k = 1;
	} else { k = o.reduced ? 0.f : damp(k, 0.f, 8.f, dt); if (k < .004f) { k = 0; shown = TalkCut::None; } }
	if (k <= 0) return; const float e = smooth(0, 1, k); const V3 eye = in.on ? in.me : a; out.p = mix(out.p, pos, e); out.q = slerp(out.q, rot, e).normalized(); out.fov = mix(out.fov, fov, e); if (k > .35f) hideLocal = dist(out.p, eye) < .34f;
}
} // namespace aether
