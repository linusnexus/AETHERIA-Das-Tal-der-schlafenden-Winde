// Verdeckung des Himmelslichts und kurze Kontaktschatten. ART 0: rechnen (halbe Groesse), 1: glaetten (zweimal, uRichtung), 2: auf das Bild rechnen (mal)
#include <tiefe>
uniform sampler2D uAoT; uniform vec4 uHalb;           // halbe Groesse und Kehrwerte
uniform vec4 uAo;                                     // x Halbmesser in m, y Staerke, z Laenge der Kontaktschatten in m, w Staerke der Kontaktschatten
uniform vec2 uRichtung; uniform float uTakt;          // Bildnummer im Umlauf der Glaettung, 0 ohne Glaettung
vec2 packe(float z) { float l = clamp(log2(1.0 + z) / 12.0, 0.0, 1.0) * 255.0; return vec2(floor(l), fract(l) * 255.0) / 255.0; }
float entpacke(vec2 v) { return exp2((v.x + v.y / 255.0) * 12.0) - 1.0; }
#if ART == 0
 #ifndef SCHEIBEN
 #define SCHEIBEN 2
 #endif
 #ifndef SCHRITTE
 #define SCHRITTE 5
 #endif
float tief(ivec2 p) { return meter(texelFetch(uTiefe, clamp(p, ivec2(0), ivec2(uGroesse.xy) - 1), 0).r); }
vec3 ort(ivec2 p, float z) { return strahl((vec2(p) + 0.5) * uGroesse.zw) * z; } // vom Auge aus, Achsen des Kerns
void main() {
	ivec2 p = ivec2(gl_FragCoord.xy) * 2; float d = texelFetch(uTiefe, min(p, ivec2(uGroesse.xy) - 1), 0).r, z = meter(d); if (d >= 1.0 || z > 260.0) { o = vec4(1.0, 1.0, packe(z)); return; }
	vec3 P = ort(p, z), V = -normalize(P), N = oktUm(texelFetch(uGeo, min(p, ivec2(uGroesse.xy) - 1), 0).xy * 2.0 - 1.0); P += N * (0.0025 * z); // Rundung der Normale (8 Bit) nicht als Schatten lesen
	float proMeter = 0.5 * uGroesse.y / length(uStrahlY), R = uAo.x * (1.0 + z * 0.012), rad = min(R * proMeter / z, uGroesse.y * 0.16), rausch = raster(gl_FragCoord.xy + 5.588238 * uTakt), rausch2 = raster(gl_FragCoord.yx * 1.37 + 17.3 + 3.217 * uTakt), hell = 0.0;
	vec3 X = normalize(uStrahlX), Y = normalize(uStrahlY);
	if (rad > 2.5) {
		for (int s = 0; s < SCHEIBEN; s++) {
			float phi = PI * (float(s) + rausch) / float(SCHEIBEN); vec2 w = vec2(cos(phi), sin(phi)); vec3 S = X * w.x + Y * w.y, O = S - V * dot(S, V), A = normalize(cross(S, V)), M = N - A * dot(N, A); float lm = length(M) + 1e-5, cn = clamp(dot(M, V) / lm, -1.0, 1.0), n = sign(dot(O, M)) * acos(cn);
			for (int k = 0; k < 2; k++) {
				float seite = k == 0 ? -1.0 : 1.0, tiefst = cos(n + seite * 1.5707963), hz = tiefst;
				for (int i = 0; i < SCHRITTE; i++) {
					float t = (float(i) + rausch2) / float(SCHRITTE); t = t * t * 0.9 + 0.1 * t; ivec2 g = p + ivec2(round(w * (seite * max(t * rad, float(i) + 1.0)))); if (g.x < 0 || g.y < 0 || g.x >= int(uGroesse.x) || g.y >= int(uGroesse.y)) break;
					vec3 D = ort(g, tief(g)) - P; float l = length(D), c = mix(tiefst, dot(D, V) / max(l, 1e-4), clamp((R - l) / (R * 0.55), 0.0, 1.0)); hz = c > hz ? c : mix(hz, max(c, tiefst), 0.08); // duenne Dinge verdecken nicht alles dahinter
				}
				float h = n + clamp(seite * acos(clamp(hz, -1.0, 1.0)) - n, -1.5707963, 1.5707963); hell += lm * 0.25 * (cn + 2.0 * h * sin(n) - cos(2.0 * h - n));
			}
		}
		hell = clamp(hell / float(SCHEIBEN), 0.0, 1.0); hell = mix(1.0, hell, smoothstep(2.5, 7.0, rad));
	} else hell = 1.0;
	// Kontaktschatten: kurzer Weg zum Licht durch das Tiefenbild
	float k = 1.0, nl = dot(N, uLicht), weitK = uAo.w * smoothstep(60.0, 25.0, z) * smoothstep(0.02, 0.18, nl);
	if (weitK > 0.01) {
		float L = uAo.z * (0.55 + 0.05 * z); vec4 a = uSichtProj * vec4(uAuge + P, 1.0), b = uSichtProj * vec4(uAuge + P + uLicht * L, 1.0);
		if (b.w > 0.05) for (int i = 0; i < 9; i++) {
			float t = (float(i) + 0.35 + 0.65 * rausch) / 9.0; t *= 0.35 + 0.65 * t; vec4 c = mix(a, b, t); vec2 uv = c.xy / c.w * 0.5 + 0.5; if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) break; // Mischung vor der Teilung: im Raum gleichmaessig
			float dz = c.w - tief(ivec2(uv * uGroesse.xy)); if (dz > 0.006 + 0.0022 * z && dz < 0.10 + 0.55 * L) { k = smoothstep(0.35, 1.0, t); break; }
		}
		k = mix(1.0, k, weitK);
	}
	o = vec4(hell, k, packe(z));
}
#elif ART == 1
void main() {
	ivec2 p = ivec2(gl_FragCoord.xy), r = ivec2(uHalb.xy) - 1, e = ivec2(uRichtung); vec4 m = texelFetch(uAoT, p, 0); float z = entpacke(m.zw), n = 1.0; vec2 s = m.xy;
	for (int i = -3; i <= 3; i++) { if (i == 0) continue; vec4 t = texelFetch(uAoT, clamp(p + e * i, ivec2(0), r), 0); float w = exp(-float(i * i) * 0.16) * max(0.0, 1.0 - abs(entpacke(t.zw) - z) / (0.035 * z + 0.03)); s += t.xy * w; n += w; }
	o = vec4(s / n, m.zw);
}
#else
void main() {
	ivec2 p = ivec2(gl_FragCoord.xy); float d = texelFetch(uTiefe, p, 0).r; if (d >= 1.0) discard; float z = meter(d); vec2 h = (vec2(p) - 0.5) * 0.5, f = fract(h); ivec2 b = ivec2(floor(h)), r = ivec2(uHalb.xy) - 1; vec2 s = vec2(0.0); float n = 0.0;
	for (int i = 0; i < 4; i++) { ivec2 e = ivec2(i & 1, i >> 1); vec4 t = texelFetch(uAoT, clamp(b + e, ivec2(0), r), 0); vec2 g = mix(1.0 - f, f, vec2(e)); float w = g.x * g.y * (1.0 / (0.02 + abs(entpacke(t.zw) - z) / (0.02 * z + 0.02))) + 1e-5; s += t.xy * w; n += w; }
	s /= n; int m = int(texelFetch(uGeo, p, 0).a * 255.0 + 0.5); float himmel = 0.70, sonne = 0.55; if (m >> 3 != 0) { himmel = float((m >> 3) & 7) / 7.0; sonne = float(m >> 6) / 3.0; } // Anteile des Himmels- und Sonnenlichts, siehe fest() in kopf.glsl
	if ((m & MERK_LEUCHTET) != 0) himmel = sonne = 0.0; if ((m & MERK_OHNE_TUSCHE) != 0) { himmel *= 0.75; sonne *= 0.6; }
	float a = 1.0 - (1.0 - s.x) * uAo.y * smoothstep(260.0, 140.0, z); vec3 schatten = mix(vec3(0.20, 0.17, 0.29), vec3(1.0), a);  // Verdeckung kippt ins Eigenviolett der Tusche, nie ins Schwarz
	vec3 c = mix(vec3(1.0), schatten, himmel) * mix(vec3(1.0), vec3(0.46, 0.44, 0.58), (1.0 - s.y) * sonne); if (min(c.r, c.b) > 0.997) discard; o = vec4(c, 1.0);
}
#endif
