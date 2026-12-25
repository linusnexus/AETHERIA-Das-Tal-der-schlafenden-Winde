// Schlussbild: Verzerrung, Schaerfe, Unschaerfe, Lichthof, Stimmung, Tonwert, Blenden. Ausgang: Anzeigewerte
#include <tiefe>
#include <rauschen>
#include <tonwert>
#include <unterwasser>
uniform sampler2D uBildT, uHofT, uSchweifT, uWarpT, uFeldT; uniform vec4 uAus;
uniform vec4 uMass;                                   // x Lichthof, y Schweif, z Schaerfe, w Tiefenunschaerfe an
uniform vec4 uStich, uLage, uBlitzC;                  // Farbstich (a Staerke); Saettigung, Kontrast, Finsternis, Schwarzblende; Blitz (a Staerke)
uniform vec4 uGefuehl;                                // x Wunde, y Traum, z Herzschlag, w Verzerrung an

vec3 hole(vec2 uv) { return stauche(min(max(textureLod(uBildT, uv, 0.0).rgb, 0.0) * uBelichtung, 60.0)); }
vec3 scharf(vec2 uv) {
	vec2 e = uAus.zw; vec3 m = hole(uv), a = hole(uv + vec2(e.x, 0.0)), b = hole(uv - vec2(e.x, 0.0)), c = hole(uv + vec2(0.0, e.y)), d = hole(uv - vec2(0.0, e.y)), lo = min(m, min(min(a, b), min(c, d))), hi = max(m, max(max(a, b), max(c, d)));
	float k = uMass.z * (1.0 - 0.7 * smoothstep(0.12, 0.55, spitze(hi - lo))); return entstauche(clamp(m + (m * 4.0 - a - b - c - d) * (k * 0.25), max(lo - 0.010, 0.0), min(hi + 0.010, 0.985))); // nie heller oder dunkler als die Nachbarn: keine Saeume
}
// Wellen und Hitze: Das Licht zerlegt sich am Rand der Verzerrung, hoechstens so weit wie ein paar Bildpunkte
vec3 gebrochen(vec2 uv, vec2 w, float saum) {
	vec2 d = w * min(saum, 0.0045 / max(length(w), 1e-6)); if (dot(d, d) * uAus.x * uAus.x < 0.16) return entstauche(hole(uv + w)); vec3 s = hole(uv + w) * vec3(0.24, 0.44, 0.24);
	s += hole(uv + w + d) * vec3(0.44, 0.03, 0.0) + hole(uv + w + d * 0.5) * vec3(0.30, 0.25, 0.02) + hole(uv + w - d * 0.5) * vec3(0.02, 0.25, 0.30) + hole(uv + w - d) * vec3(0.0, 0.03, 0.44); return entstauche(s);
}
// Tinte auf nassem Papier: gefiederter Rand, grosse Zungen mit feinen Fasern
float tinte(vec2 p) { vec2 w = vec2(AeNoise(p * 2.3 + 3.0), AeNoise(p * 2.3 + 17.0)) - 0.5; float a = AeFbm(p * 2.6 + w * 1.8), b = AeFbm(p * 12.0 + w * 7.0 + a * 3.0); return a * 0.62 + b * 0.38; }
float streu(float n) { return fract(sin(n * 91.345) * 47453.5453); }

// Rueckblende: Das Bild franst am Rand in Leinen aus, Faden fuer Faden
vec4 leinen(vec2 p, vec2 a, float k) {                // p in Bildpunkten bei 1080 Zeilen, a 0 Mitte .. 1 Rand
	vec2 f = p / max(5.0, 4.0 * 1080.0 * uAus.w), z = floor(f), g = f - z - 0.5; float qu = 0.5 + 0.5 * cos(g.y * 6.2831853), le = 0.5 + 0.5 * cos(g.x * 6.2831853), oben = mod(z.x + z.y, 2.0), welle = 0.5 + 0.5 * cos((f.x + z.y) * 3.14159265), welle2 = 0.5 + 0.5 * cos((f.y + z.x + 1.0) * 3.14159265);
	float s = streu(z.y + 3.0), t = streu(z.x + 71.0), rau = AeNoise(p * 0.011) - 0.5, ab = 1.06 - 0.34 * k, r = length(pow(a, vec2(3.4))); r = pow(r, 1.0 / 3.4) + rau * 0.10;
	float ds = smoothstep(ab, ab + 0.05, r + (s - 0.5) * 0.17 * smoothstep(0.2, 0.9, a.x)), dt = smoothstep(ab, ab + 0.05, r + (t - 0.5) * 0.17 * smoothstep(0.2, 0.9, a.y)); // Schussfaeden ragen von links und rechts herein, Kettfaeden von oben und unten
	float hs = qu * (0.55 + 0.45 * welle), ht = le * (0.55 + 0.45 * welle2); bool vs = ds * hs > dt * ht; float h = vs ? hs : ht, ton = (vs ? s : t) * 0.10 + AeNoise(p * vec2(vs ? 0.05 : 0.6, vs ? 0.6 : 0.05)) * 0.10; vec3 c = mix(vec3(0.60, 0.52, 0.41), vec3(0.93, 0.88, 0.78), smoothstep(0.05, 0.75, h)) * (0.90 + ton);
	float ganz = min(ds, dt); return vec4(c, max(ganz, max(ds * smoothstep(0.12, 0.42, hs), dt * smoothstep(0.12, 0.42, ht))) * smoothstep(0.0, 0.25, k));
}
void main() {
	vec2 seite = vec2(uAus.x * uAus.w, 1.0), uv = q; float saum = 0.0; vec2 w = vec2(0.0);
	if (uUnter > 0.004) uv += vec2(sin(q.y * 19.0 + uZeit * 1.55) + 0.5 * sin(q.y * 43.0 - uZeit * 2.1), cos(q.x * 23.0 + uZeit * 1.25)) * (0.0016 * uUnter) * smoothstep(0.0, 0.08, min(min(q.x, 1.0 - q.x), min(q.y, 1.0 - q.y)));
	if (uGefuehl.w > 0.5) { w = textureLod(uWarpT, q, 0.0).xy; float l = length(w); if (l > 1e-5) { w /= 1.0 + l / 0.011; // mehrere Wellen uebereinander: die Summe bleibt klein, sonst faltet sich das Bild
		 vec2 rd = min(uv, 1.0 - uv); w *= smoothstep(0.0, 0.03, min(rd.x, rd.y)); vec2 e = uGroesse.zw * 6.0; // am Rand der Welle bricht das Licht auf
		saum = 0.06 + 0.60 * smoothstep(0.0, 0.006, length(textureLod(uWarpT, q + vec2(e.x, 0.0), 0.0).xy - textureLod(uWarpT, q - vec2(e.x, 0.0), 0.0).xy) + length(textureLod(uWarpT, q + vec2(0.0, e.y), 0.0).xy - textureLod(uWarpT, q - vec2(0.0, e.y), 0.0).xy)); } else w = vec2(0.0); }
	vec3 c; if (dot(w, w) > 1e-9) c = gebrochen(uv, w, saum); else c = scharf(uv); uv += w;
	float z = szene(uv); vec3 sr = strahl(uv);
#ifdef WASSER_HIER
	if (uUnter > 0.004) c = unterwasser(c / uBelichtung, z, wasserMuster(uAuge + sr * z, normalize(sr))) * uBelichtung;
#endif
	if (uMass.w > 0.0) { vec4 f = textureLod(uFeldT, uv, 0.0); c = mix(c, f.rgb, f.a * uMass.w); }
	vec3 hof = textureLod(uHofT, uv, 0.0).rgb, zieh = textureLod(uSchweifT, uv, 0.0).rgb; c += hof * uMass.x + zieh * uMass.y;
	vec2 v = q - 0.5; float r2 = dot(v, v), rand = length(v * vec2(1.12, 1.0)) * 1.62, fleck = 0.5; vec3 blei = vec3(0.060, 0.050, 0.085);
	if (uGefuehl.x > 0.003 || uLage.w > 0.003) fleck = tinte(q * seite * 1.15 + 7.0);

	// Stimmung im belichteten Licht
	float T = uGefuehl.y, D = uLage.z, W = uGefuehl.x; c += uBlitzC.rgb * uBlitzC.a * (0.42 + 1.1 * exp(-r2 * 5.0)) * (0.35 + 0.65 * smoothstep(0.0, 0.6, spitze(c) + 0.25)); // Blitz hebt an, das Bild bleibt darunter lesbar
	if (T > 0.003) { float l = hell(c); c = mix(c, vec3(l) * vec3(1.07, 1.0, 0.89), 0.52 * T); c = mix(c, c * 0.80 + hof * 0.55 + vec3(0.050, 0.044, 0.036), T); }
	if (D > 0.003) { float l = hell(c), s = 1.0 - boden(c) / (spitze(c) + 1e-5), bleibt = smoothstep(0.45, 0.85, s) * smoothstep(0.10, 0.60, spitze(c)); c = mix(c, vec3(l) * vec3(0.78, 0.86, 1.18) * 0.62, D * 0.78 * (1.0 - bleibt)); }
	float wm = 0.0; if (W > 0.003) { wm = smoothstep(1.02 - 0.50 * W, 1.24 - 0.30 * W, rand + (fleck - 0.5) * 0.80 + 0.05 * uGefuehl.z); }
	float l0 = max(hell(c), 1e-4); c *= clamp(pow(l0 / 0.18, uLage.y * (1.0 + 0.16 * D - 0.10 * T) - 1.0), 0.25, 4.0); c = max(mix(vec3(hell(c)), c, uLage.x * (1.0 - W * (0.30 + 0.55 * wm))), 0.0); c *= mix(vec3(1.0), uStich.rgb, uStich.a);
	if (W > 0.003) c *= mix(vec3(1.0), blei, wm * 0.93) * (1.0 - 0.16 * W * smoothstep(0.0, 0.10, wm) * smoothstep(0.30, 0.10, wm)); // Tusche laeuft vom Rand herein, vorn steht der dunklere Trocknungssaum
	float schwarz = clamp(uLage.w * 1.9 - 0.9 * (1.0 - min(rand + (fleck - 0.5) * 0.5, 1.0)), 0.0, 1.0); c *= (1.0 - schwarz) * (1.0 - schwarz);

	vec3 b = tonwert(c); vec2 px = q * uAus.xy; float mass = 1080.0 * uAus.w;
	b *= 1.0 - r2 * (0.28 + 0.34 * D + 0.20 * uUnter); b *= 0.985 + 0.03 * (AeNoise(px * mass * 0.40) * 0.5 + AeNoise(px * mass * 0.18) * 0.5);
	if (T > 0.003) { vec4 f = leinen(px * mass, abs(v) * 2.0, T); b = mix(b, f.rgb * f.rgb * (1.0 - schwarz), f.a); }
	b *= 1.0 - smoothstep(0.90, 1.0, uLage.w); vec3 a = anzeige(b); o = vec4(a + (raster(px + 5.588238 * mod(uBild, 64.0)) + raster(px.yx + 31.7 + 3.11 * mod(uBild, 64.0)) - 1.0) / 255.0, 1.0); // Dreiecksrauschen gegen Streifen in Himmel und Nacht
}
