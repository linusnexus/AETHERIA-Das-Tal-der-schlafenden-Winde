// Tiefenunschaerfe wie durch ein Objektiv. ART 0: Schaerfeabstand messen (ein Bildpunkt, traege), 1: halbieren mit Zerstreuungskreis, 2: Kreise sammeln, 3: Luecken schliessen
#include <tiefe>
#include <tonwert>
uniform sampler2D uQuell, uMessT; uniform vec4 uFeldK; // x fester Abstand in m (0: messen), y groesster Halbmesser in halben Bildpunkten, z Blende (1: Hintergrund in Unendlich ganz unscharf), w Traegheit
uniform vec4 uHalb;
#if ART == 0
void main() { // Mitte des Bildes, etwas unter der Mitte steht meist ein Koerper; das Nahe gewinnt
	float s = 0.0, n = 0.0; for (int i = 0; i < 9; i++) { vec2 p = vec2(0.5, 0.52) + vec2(float(i % 3 - 1) * 0.05, float(i / 3 - 1) * 0.09); float z = szene(p), w = 1.0 / (0.3 + z); s += log2(1.0 + min(z, 600.0)) * w; n += w; }
	float alt = texelFetch(uMessT, ivec2(0), 0).r, soll = uFeldK.x > 0.0 ? log2(1.0 + uFeldK.x) : s / n; o = vec4(mix(alt > 0.0 ? alt : soll, soll, uFeldK.w), 0.0, 0.0, 1.0);
}
#else
float kreis(float z) { float f = max(exp2(texelFetch(uMessT, ivec2(0), 0).r) - 1.0, 0.15); return clamp((z - f) / z * uFeldK.z, -1.0, 1.0); } // negativ: vor der Schaerfe
 #if ART == 1
void main() {
	vec3 c = vec3(0.0); float n = 0.0, k = 0.0, nah = 1.0; for (int i = 0; i < 4; i++) { vec2 p = q + (vec2(i & 1, i >> 1) - 0.5) * uHalb.zw * 0.5; float r = kreis(szene(p)); vec3 x = min(textureLod(uQuell, p, 0.0).rgb * uBelichtung, 24.0); float w = 1.0 / (1.0 + spitze(x)); c += x * w; n += w; k += r * 0.25; nah = min(nah, r); }
	o = vec4(c / n, nah < 0.0 ? nah : k);
}
 #elif ART == 2
void main() { // goldener Winkel, gleichmaessige Dichte. Wer hinter der Mitte liegt, darf nicht ueber sie laufen
	vec4 m = texelFetch(uQuell, ivec2(gl_FragCoord.xy), 0); float R = uFeldK.y, cm = abs(m.a) * R; vec3 s = m.rgb; float n = 1.0, vorn = 0.0; float dreh = raster(gl_FragCoord.xy) * 6.2831853;
	for (int i = 1; i < 44; i++) {
		float r = sqrt(float(i) / 44.0) * R, a = float(i) * 2.39996323 + dreh; vec4 t = textureLod(uQuell, q + vec2(cos(a), sin(a)) * r * uHalb.zw, 0.0); float ct = abs(t.a) * R; if (t.a > m.a + 0.04) ct = min(ct, cm * 1.6 + 0.4);
		float w = smoothstep(r - 1.0, r + 1.0, ct); s += mix(s / n, t.rgb, w); n += 1.0; if (t.a < -0.08 && t.a < m.a - 0.05) vorn += w;
	}
	o = vec4(s / n, clamp(max(smoothstep(0.35, 1.6, cm), vorn / 14.0), 0.0, 1.0));
}
 #else
void main() { vec4 s = vec4(0.0); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += textureLod(uQuell, q + vec2(x, y) * uHalb.zw * 0.75, 0.0) * (x == 0 && y == 0 ? 4.0 : x == 0 || y == 0 ? 2.0 : 1.0); o = s / 16.0; }
 #endif
#endif
