// Wiese: Farbe des Bodens unter dem Gras und Wuchs in Flecken. Gras nimmt in der Ferne den Bodenton an, darum gibt es keine Kante, wo die Halme enden.
// Gleiche Zahlen wie AeSurface(0) in Shaders/AetherSurface.ush, ohne Pinselstrich: Mittel ueber die Flaeche, die ein Bueschel deckt.
#include <rauschen>
// Mittlerer Bodenton der Gebiete um das Tal, von den Bodenfunktionen in AetherSurface.ush abgelesen; Mitten wie in AeLand. w: 0 im Tal .. 1 draussen
vec3 landton(vec2 p, float mid, out float w) {
	w = smoothstep(300.0, 380.0, length(p)); if (w <= 0.0) return vec3(0.0); float d[8] = float[8](distance(p, vec2(-640.0, 560.0)), distance(p, vec2(-820.0, -20.0)), distance(p, vec2(-600.0, -620.0)), distance(p, vec2(20.0, -820.0)), distance(p, vec2(600.0, 640.0)), distance(p, vec2(-40.0, 820.0)), distance(p, vec2(760.0, 40.0)), distance(p, vec2(640.0, -600.0)));
	const vec3 F[8] = vec3[8](vec3(0.058, 0.082, 0.028), vec3(0.185, 0.175, 0.090), vec3(0.150, 0.130, 0.050), vec3(0.075, 0.048, 0.032), vec3(0.105, 0.130, 0.110), vec3(0.420, 0.480, 0.550), vec3(0.100, 0.086, 0.076), vec3(0.300, 0.190, 0.100)); float nah = min(min(min(d[0], d[1]), min(d[2], d[3])), min(min(d[4], d[5]), min(d[6], d[7]))); vec3 c = vec3(0.0); float s = 0.0; for (int i = 0; i < 8; i++) { float g = max(0.0, 1.0 - (d[i] - nah) / 60.0); g *= g; c += F[i] * g; s += g; }
	return c / s * (0.75 + 0.5 * mid); }
vec3 bodenton(vec3 p) {
	float hv = step(200.0, p.z), ab = step(p.z, -40.0), big = AeFbm(p.xy * 0.045), mid = AeFbm(p.xy * 0.35 + 7.0);
	vec3 g1 = mix(mix(vec3(0.235, 0.345, 0.155), vec3(0.120, 0.235, 0.165), hv), vec3(0.050, 0.070, 0.092), ab), g2 = mix(mix(vec3(0.415, 0.475, 0.225), vec3(0.255, 0.375, 0.225), hv), vec3(0.085, 0.120, 0.130), ab), g3 = mix(mix(vec3(0.125, 0.225, 0.135), vec3(0.110, 0.180, 0.205), hv), vec3(0.040, 0.034, 0.080), ab);
	vec3 g = mix(g1, g2, AeStep(0.34, 0.70, big * 0.6 + mid * 0.4)); g = mix(g, g3, AeStep(0.52, 0.76, AeFbm(p.xy * 0.11 + 31.0)) * 0.7);
	if (hv + ab > 0.5) return g; float w; vec3 l = landton(p.xy, mid, w); return mix(g, l, w);
}
// x: Hoehe der Halme gegen die Vorgabe, y: Ton -1 kuehl und saftig .. 1 trocken und warm
vec2 wuchs(vec2 p) { float a = AeNoise(p * 0.055 + 3.7), b = AeNoise(p * 0.19 + 11.0), c = AeNoise(p * 0.62 + 27.0); return vec2(0.62 + 0.75 * smoothstep(0.2, 0.85, a * 0.55 + b * 0.45) + 0.28 * (c - 0.5), clamp((a - 0.5) * 1.9 + (b - 0.5) * 1.1, -1.0, 1.0)); }
