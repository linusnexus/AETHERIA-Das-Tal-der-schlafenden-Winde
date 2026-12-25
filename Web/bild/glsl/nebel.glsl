// Dunst: vec3 nebel(vec3 c, vec3 ort). Effekte benutzen nebelNur (ohne die verdeckte Insel), sonst verschwinden sie vor dem Himmel.
#include <himmel>
vec4 dunst(vec3 ort) { // rgb Farbe, a Anteil; wie AeFog, die Himmelsfarbe kommt aus der Tafel
	vec3 d = ort - uAuge; float L = max(length(d), 0.001); d /= L; vec3 f = dunstfarbe(normalize(vec3(d.xy, 0.03))); f = mix(f, vec3(0.50, 0.66, 0.86) * (1.0 - uNacht * 0.93), 0.45 * (1.0 - uWelt.x));
	float K = mix(mix(0.00095 + 0.0016 * uWolken, 0.00055, uWelt.x), 0.0042, uWelt.y); float k = 1.0 - exp(-L * K);
	k = max(k, (1.0 - exp(-L * 0.02)) * AeStep(6.0, -16.0, ort.z) * 0.75 * (1.0 - uWelt.x) * (1.0 - uWelt.y)); k = max(k, (1.0 - exp(-L * 0.006)) * AeStep(266.0, 226.0, ort.z) * 0.55 * uWelt.x);
	if (uWelt.y > 0.001) { float red = 0.0; for (int i = 0; i < 4; i++) { vec3 p = mix(ort, uAuge, 0.06 + 0.24 * float(i)); red += AeStep(0.50, 0.78, AeNoise(p.xy * 0.011 + 3.0)) * AeStep(-352.0, -399.0, p.z) * 0.36; } red = saturate(red); f = mix(f, mix(mix(vec3(0.016, 0.017, 0.050), vec3(0.036, 0.050, 0.118), AeStep(-290.0, -392.0, ort.z)), vec3(0.130, 0.020, 0.050), red * 0.85), uWelt.y); }
	float w = 1.0 - exp(-L * 0.11 * uWelt.z); f = mix(f, mix(vec3(1.02, 0.98, 0.95), vec3(0.09, 0.11, 0.19), uNacht), saturate(w * 1.3 * uWelt.z)); return vec4(f, max(k, w));
}
#include <AeHidden>
vec3 nebelNur(vec3 c, vec3 ort) { vec4 f = dunst(ort); return mix(c, f.rgb, f.a); }
vec3 nebel(vec3 c, vec3 ort) { c = nebelNur(c, ort); vec2 h = AeHidden(ort, uAuge, uWelt); if (h.x > 0.0) c = mix(c, mix(himmelWeich(normalize(ort - uAuge), 0.0), mix(vec3(1.10, 0.98, 0.84), vec3(0.26, 0.30, 0.52), uNacht), h.y * 0.72), h.x); return c; }
