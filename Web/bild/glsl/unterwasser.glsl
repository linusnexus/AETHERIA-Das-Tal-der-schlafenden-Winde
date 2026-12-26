// Unter Wasser: Licht verliert mit dem Weg erst Rot, dann Gruen; Lichtnetze wandern ueber alles Feste, Strahlen fallen von der Sonne her ein.
// Muster einmal je Bildpunkt, Schwund je Wert: so rechnet die Glaettung mit neun Werten, ohne neunmal zu rauschen.
#include <rauschen>
vec2 wasserMuster(vec3 ort, vec3 blick) {             // blick: vom Auge weg, Laenge 1
	vec2 p = ort.xy - uLicht.xy * (ort.z / max(uLicht.z, 0.3)); float t = uZeit;
	float a = abs(AeNoise(p * 1.6 + vec2(t * 0.41, t * 0.16)) - AeNoise(p * 1.85 + vec2(7.3 - t * 0.33, t * 0.21))), b = abs(AeNoise(p * 3.4 + vec2(-t * 0.29, 3.1)) - AeNoise(p * 3.9 + vec2(t * 0.24, 5.7 + t * 0.36)));
	vec3 L = normalize(vec3(uLicht.xy * 0.45, max(uLicht.z, 0.35))), e = normalize(cross(L, vec3(0.31, 0.93, 0.1))), f = cross(L, e); vec2 w = vec2(dot(blick, e), dot(blick, f)); w /= length(w) + 1e-4; // Richtung um das Licht: Strahlen drehen nicht mit dem Kopf
	float s = AeNoise(w * 4.6 + vec2(t * 0.05, 11.0)) * AeNoise(w * 10.7 + vec2(3.0, -t * 0.09)) * smoothstep(-0.75, 0.9, dot(blick, L));
	float unten = smoothstep(0.16, -0.06, blick.z);      // nur auf dem, was unter dem Auge liegt, nicht auf dem Wasserspiegel darueber
	return vec2((smoothstep(0.13, 0.0, a) * 0.62 + smoothstep(0.10, 0.0, b) * 0.4) * unten, smoothstep(0.16, 0.62, s));
}
vec3 unterwasser(vec3 c, float z, vec2 m) {           // z Abstand in m
	vec3 d = exp(-z * vec3(0.105, 0.044, 0.040)), tief = vec3(0.026, 0.118, 0.158) * (1.0 + m.y * 1.1);
	return mix(c, c * vec3(0.78, 0.95, 0.98) * (1.0 + m.x * 0.85 * d.g) * d + tief * (1.0 - d * vec3(0.9, 1.0, 1.0)), uUnter);
}
