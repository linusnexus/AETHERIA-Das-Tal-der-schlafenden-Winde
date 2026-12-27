// Wiese: Farbe des Bodens unter dem Gras und Wuchs in Flecken. Gras nimmt in der Ferne den Bodenton an, darum gibt es keine Kante, wo die Halme enden.
// Gleiche Zahlen wie AeSurface(0) in Shaders/AetherSurface.ush, ohne Pinselstrich: Mittel ueber die Flaeche, die ein Bueschel deckt.
#include <rauschen>
// Anteil der Aschelande, wie landMix im Kern: naeher an ihrer Mitte als an Glasgrat und Uhrenwueste, ausserhalb des Tals
float aschewert(vec2 p) { float d = min(distance(p, vec2(600.0, 640.0)), distance(p, vec2(640.0, -600.0))) - distance(p, vec2(760.0, 40.0)); return smoothstep(-76.0, 76.0, d) * smoothstep(300.0, 380.0, length(p)) * step(0.0, p.x); }
vec3 bodenton(vec3 p) {
	float hv = step(200.0, p.z), ab = step(p.z, -40.0), big = AeFbm(p.xy * 0.045), mid = AeFbm(p.xy * 0.35 + 7.0);
	vec3 g1 = mix(mix(vec3(0.235, 0.345, 0.155), vec3(0.205, 0.335, 0.325), hv), vec3(0.050, 0.070, 0.092), ab), g2 = mix(mix(vec3(0.415, 0.475, 0.225), vec3(0.400, 0.500, 0.450), hv), vec3(0.085, 0.120, 0.130), ab), g3 = mix(mix(vec3(0.125, 0.225, 0.135), vec3(0.145, 0.195, 0.330), hv), vec3(0.040, 0.034, 0.080), ab);
	vec3 g = mix(g1, g2, AeStep(0.34, 0.70, big * 0.6 + mid * 0.4)); g = mix(g, g3, AeStep(0.52, 0.76, AeFbm(p.xy * 0.11 + 31.0)) * 0.7);
	return mix(g, mix(vec3(0.060, 0.050, 0.046), vec3(0.150, 0.128, 0.112), AeStep(0.35, 0.65, mid)), aschewert(p.xy)); // Russ und Asche wie landTint
}
// x: Hoehe der Halme gegen die Vorgabe, y: Ton -1 kuehl und saftig .. 1 trocken und warm
vec2 wuchs(vec2 p) { float a = AeNoise(p * 0.055 + 3.7), b = AeNoise(p * 0.19 + 11.0), c = AeNoise(p * 0.62 + 27.0); return vec2(0.62 + 0.75 * smoothstep(0.2, 0.85, a * 0.55 + b * 0.45) + 0.28 * (c - 0.5), clamp((a - 0.5) * 1.9 + (b - 0.5) * 1.1, -1.0, 1.0)); }
