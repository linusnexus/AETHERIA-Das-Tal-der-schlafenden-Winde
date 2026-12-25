// Kantenglaettung ohne Verlauf (SMAA 1x): Kanten finden, Kantenzug verfolgen, ueberdeckte Flaeche rechnen, mischen. Die Flaechen kommen aus der Geometrie des Kantenzugs statt aus einer Tafel. ART 0..2
#include <tonwert>
uniform sampler2D uQuell, uKant, uFlaeche; uniform vec4 uAus;
ivec2 halte(ivec2 p) { return clamp(p, ivec2(0), ivec2(uAus.xy) - 1); }
#if ART == 0
vec3 T(ivec2 p) { return texelFetch(uQuell, halte(p), 0).rgb; }
float D(vec3 a, vec3 b) { return spitze(abs(a - b)); }
void main() { // x: Kante zum linken Nachbarn, y: zum oberen
	ivec2 p = ivec2(gl_FragCoord.xy); vec3 c = T(p), l = T(p + ivec2(-1, 0)), b = T(p + ivec2(0, 1)); vec2 d = vec2(D(c, l), D(c, b)), e = step(vec2(0.055), d); if (e.x + e.y < 0.5) discard;
	float m = max(max(max(d.x, d.y), max(D(c, T(p + ivec2(1, 0))), D(c, T(p + ivec2(0, -1))))), max(D(l, T(p + ivec2(-2, 0))), D(b, T(p + ivec2(0, 2))))); o = vec4(e * step(vec2(0.5 * m), d), 0.0, 1.0); // schwache Kante neben starker zaehlt nicht
}
#elif ART == 1
const int WEIT = 24;
vec2 E(ivec2 p) { return texelFetch(uKant, halte(p), 0).xy; }
// Flaeche zwischen Kante und wahrer Linie im Feld x..x+1. Linie (0,a) -> (d,b); x: unterhalb, y: oberhalb der Kante
vec2 trapez(float a, float b, float d, float x) {
	float s = (b - a) / d, u = a + s * x, v = u + s; if (u * v >= 0.0) { float m = 0.5 * (u + v); return vec2(max(-m, 0.0), max(m, 0.0)); }
	float k = u / (u - v), f = 0.5 * abs(u) * k, g = 0.5 * abs(v) * (1.0 - k); return u < 0.0 ? vec2(f, g) : vec2(g, f);
}
vec2 schenkel(float a, float h, float x) { // Linie faellt von a zur Mitte h auf null
	if (x >= h) return vec2(0.0); if (x + 1.0 <= h) return trapez(a, 0.0, h, x); float f = 0.5 * abs(a) * (1.0 - x / h) * (h - x); return a < 0.0 ? vec2(f, 0.0) : vec2(0.0, f);
}
vec2 flaeche(float l, float r, vec2 q1, vec2 q2) {    // q: Querkante am linken und rechten Ende, x unterhalb, y oberhalb
	float d = l + r + 1.0, a = 0.5 * (q1.y - q1.x), b = 0.5 * (q2.y - q2.x); if (a == 0.0 && q1.x > 0.5) a = -b; if (b == 0.0 && q2.x > 0.5) b = -a; if (a == 0.0 && b == 0.0) return vec2(0.0);
	if (a * b < 0.0) return trapez(a, b, d, l); // Stufe
	vec2 f = vec2(0.0); if (a != 0.0) f += schenkel(a, d * 0.5, l); if (b != 0.0) f += schenkel(b, d * 0.5, r); // L und U
	if (a != 0.0 && b != 0.0) f = mix(sqrt(f * 2.0) * 0.5, f, clamp(d / 32.0, 0.0, 1.0)); return f;
}
void main() {
	ivec2 p = ivec2(gl_FragCoord.xy); vec2 e = E(p); if (e.x + e.y < 0.5) discard; o = vec4(0.0); int l, r;
	if (e.y > 0.5) { // waagrechter Zug: Kante oben
		for (l = 0; l < WEIT; l++) { if (E(p + ivec2(-l, 0)).x + E(p + ivec2(-l, 1)).x > 0.5 || E(p + ivec2(-l - 1, 0)).y < 0.5) break; } for (r = 0; r < WEIT; r++) { if (E(p + ivec2(r + 1, 0)).x + E(p + ivec2(r + 1, 1)).x > 0.5 || E(p + ivec2(r + 1, 0)).y < 0.5) break; }
		o.xy = flaeche(float(l), float(r), vec2(E(p + ivec2(-l, 0)).x, E(p + ivec2(-l, 1)).x), vec2(E(p + ivec2(r + 1, 0)).x, E(p + ivec2(r + 1, 1)).x)); }
	if (e.x > 0.5) { // senkrechter Zug: Kante links. Unterhalb heisst hier: im eigenen Feld (rechts der Kante)
		for (l = 0; l < WEIT; l++) { if (E(p + ivec2(0, -l - 1)).y + E(p + ivec2(-1, -l - 1)).y > 0.5 || E(p + ivec2(0, -l - 1)).x < 0.5) break; } for (r = 0; r < WEIT; r++) { if (E(p + ivec2(0, r)).y + E(p + ivec2(-1, r)).y > 0.5 || E(p + ivec2(0, r + 1)).x < 0.5) break; }
		o.zw = flaeche(float(l), float(r), vec2(E(p + ivec2(0, -l - 1)).y, E(p + ivec2(-1, -l - 1)).y), vec2(E(p + ivec2(0, r)).y, E(p + ivec2(-1, r)).y)); }
}
#else
vec3 L(ivec2 p) { return pow(texelFetch(uQuell, halte(p), 0).rgb, vec3(2.2)); }
void main() {
	ivec2 p = ivec2(gl_FragCoord.xy); vec4 a = texelFetch(uFlaeche, p, 0); float ob = a.x, li = a.z, un = texelFetch(uFlaeche, halte(p + ivec2(0, -1)), 0).y, re = texelFetch(uFlaeche, halte(p + ivec2(1, 0)), 0).w; vec3 c = L(p);
	if (ob + un + li + re > 0.002) c = max(ob, un) >= max(li, re) ? c * (1.0 - ob - un) + L(p + ivec2(0, 1)) * ob + L(p + ivec2(0, -1)) * un : c * (1.0 - li - re) + L(p + ivec2(-1, 0)) * li + L(p + ivec2(1, 0)) * re; o = vec4(anzeige(c), 1.0);
}
#endif
