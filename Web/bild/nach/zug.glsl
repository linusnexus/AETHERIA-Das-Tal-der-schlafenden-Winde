// Bewegungsunschaerfe, nur fuer Schnelles: Klingen und was sonst einen grossen Weg im Bild hat, dazu die Kamera beim Windsprung.
// ART 0: Weg je 4 x 4 Bildpunkte (groesster), 1: je Kachel 16, 2: groesster der Nachbarkacheln, 3: verwischen
#include <tiefe>
uniform sampler2D uQuell, uTempo, uWegT, uKachelT; uniform mat4 uRueck; uniform vec2 uVersatz; uniform vec4 uAus;
uniform vec4 uZug;                                    // x Verschlusszeit in Bildern, y Schwelle in Bildbreiten je Bild, z Anteil der Kamera, w laengster Weg in Bildbreiten
vec2 wegBei(ivec2 p) {
	int m = int(texelFetch(uGeo, p, 0).a * 255.0 + 0.5); vec2 g = vec2(1.0, uGroesse.y * uGroesse.z), w = vec2(0.0); // Laengen in Bildbreiten
	if ((m & MERK_BEWEGT) != 0) { w = texelFetch(uTempo, p, 0).xy * g; float l = length(w); w *= smoothstep(uZug.y, uZug.y * 2.2, l); }
	if (uZug.z > 0.0) { float d = texelFetch(uTiefe, p, 0).r; vec2 uv = (vec2(p) + 0.5 - uVersatz) * uGroesse.zw; vec4 v = uRueck * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0); vec2 k = (uv - (v.xy / v.w * 0.5 + 0.5)) * g * uZug.z; if (dot(k, k) > dot(w, w) && meter(d) > 2.2) w = k; }
	w *= uZug.x; float l = length(w); return w * min(1.0, uZug.w / max(l, 1e-6));
}
#if ART == 0
void main() { ivec2 b = ivec2(gl_FragCoord.xy) * 4, r = ivec2(uGroesse.xy) - 1; vec2 g = vec2(0.0); for (int i = 0; i < 4; i++) { vec2 w = wegBei(min(b + ivec2(i & 1, i >> 1) * 2 + 1, r)); if (dot(w, w) > dot(g, g)) g = w; } o = vec4(g, 0.0, 1.0); }
#elif ART == 1
void main() { ivec2 b = ivec2(gl_FragCoord.xy) * 4, r = textureSize(uWegT, 0) - 1; vec2 g = vec2(0.0); for (int i = 0; i < 16; i++) { vec2 w = texelFetch(uWegT, min(b + ivec2(i & 3, i >> 2), r), 0).xy; if (dot(w, w) > dot(g, g)) g = w; } o = vec4(g, 0.0, 1.0); }
#elif ART == 2
void main() { ivec2 b = ivec2(gl_FragCoord.xy), r = textureSize(uWegT, 0) - 1; vec2 g = vec2(0.0); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 w = texelFetch(uWegT, clamp(b + ivec2(x, y), ivec2(0), r), 0).xy; if (dot(w, w) > dot(g, g)) g = w; } o = vec4(g, 0.0, 1.0); }
#else
void main() {
	vec4 c = textureLod(uQuell, q, 0.0); ivec2 p = min(ivec2(q * uGroesse.xy), ivec2(uGroesse.xy) - 1); vec2 g = vec2(1.0, uGroesse.x * uGroesse.w), k = texelFetch(uKachelT, p >> 4, 0).xy; float lk = length(k) * uAus.x; if (lk < 1.0) { o = c; return; }
	vec2 w0 = wegBei(p); float l0 = length(w0) * uAus.x, z0 = meter(texelFetch(uTiefe, p, 0).r), r = raster(gl_FragCoord.xy + 3.7 * uBild) - 0.5; vec3 s = c.rgb / (1.0 + max(l0, 0.5)); float n = 1.0 / (1.0 + max(l0, 0.5));
	for (int i = 0; i < 12; i++) {
		float t = ((float(i) + 0.5 + r) / 12.0 - 0.5); vec2 uv = q + k * g * t; ivec2 a = clamp(ivec2(uv * uGroesse.xy), ivec2(0), ivec2(uGroesse.xy) - 1); float d = abs(t) * lk, la = length(wegBei(a)) * uAus.x, za = meter(texelFetch(uTiefe, a, 0).r);
		float vorn = clamp(1.0 - (za - z0) / (0.05 * z0 + 0.1), 0.0, 1.0), hint = clamp(1.0 - (z0 - za) / (0.05 * z0 + 0.1), 0.0, 1.0), w = vorn * clamp(1.0 - d / max(la, 0.01), 0.0, 1.0) + hint * clamp(1.0 - d / max(l0, 0.01), 0.0, 1.0) + (1.0 - smoothstep(0.95 * la, 1.05 * la + 0.01, d)) * (1.0 - smoothstep(0.95 * l0, 1.05 * l0 + 0.01, d)) * 2.0; w /= max(lk, 1.0) * 0.5; s += textureLod(uQuell, uv, 0.0).rgb * w; n += w; }
	o = vec4(s / n, c.a);
}
#endif
