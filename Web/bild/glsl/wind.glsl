// Wind fuer alles, was waechst, weht oder liegt: Gras, Laub, Staub. Laengen in Metern, Zeit uZeit.
// boe ist dasselbe Feld wie aether::Wind::gust im Kern (Segel, Drachen, Klang): lange Wellen, die mit dem Wind ueber das Land ziehen.
#include <rauschen>
float boe(vec2 p, float t) { return AeGust(p, uWind.xy, t); }
// Boe ueber der Wiese: dieselben langen Wellen, darin schmale Fronten quer zum Wind, 10 bis 20 m hintereinander. Neigung und Licht der Halme nehmen beide diesen Wert
float wiesenboe(vec2 p, float t) { float s = dot(p, uWind.xy), c = p.y * uWind.x - p.x * uWind.y, f = AeNoise(vec2(s * 0.115 - t * 1.05, c * 0.038 + 5.0)); return (0.10 + boe(p, t)) * uWind.z * (0.25 + 1.45 * smoothstep(0.30, 0.78, f)); }
// Kleine Wirbel in der Boe, zwei bis vier Meter lang, laufen schneller als sie. -1..1
float wirbel(vec2 p, float t) { float s = dot(p, uWind.xy), c = p.y * uWind.x - p.x * uWind.y; return sin(s * 1.55 - t * 3.4 + sin(c * 0.9 + t * 0.4) * 1.3) * 0.62 + sin(s * 3.7 - t * 6.6 + c * 1.3) * 0.38; }

// Druckwellen (Schlaege, Hueter, Landung): die Front laeuft hinaus und wird langsamer, dahinter federt alles gedaempft zurueck.
// xy Auslenkung nach aussen (rund -0.6..1.6), z wie stark es hier gerade ruettelt 0..1
vec3 druckwelle(vec3 p, float vor) { // vor: so viele Sekunden zurueckrechnen (voriges Bild)
	vec3 o = vec3(0.0);
	for (int i = 0; i < 8; i++) { float a = uDruck[i].w - vor; if (a < 0.0 || a > 5.0) continue;
		vec2 e = p.xy - uDruck[i].xy; float R = length(e), weit = max(uDruckK[i].x, 0.5); if (R > weit) continue;
		float kraft = uDruckK[i].y, v = 13.0 + 5.0 * kraft, an = -weit / v * log(max(1.0 - R / weit, 0.02)), q = a - an; if (q < 0.0) continue;
		float h = kraft * pow(1.0 - R / weit, 0.6) * saturate(1.4 - abs(p.z - uDruck[i].z) * 0.3); // Kraft an dieser Stelle
		float s = smoothstep(0.0, 0.05, q) * exp(-q * 2.1) * cos(q * 7.5 - 0.25) * 1.25; o += vec3(e / max(R, 0.05) * (h * s), h * smoothstep(0.0, 0.05, q) * exp(-q * 2.4)); }
	return vec3(o.xy, saturate(o.z));
}

// Trittspur: Feld aus gedaempften Federn um die Kamera (pflanzen/tritt.js). xy Auslenkung, laenge 1 = flach am Boden
uniform sampler2D uTritt; uniform vec4 uTrittK; // K: Mitte xy, halbe Kante, 1 / Kante
vec2 tritt(vec3 p) { vec2 e = abs(p.xy - uTrittK.xy); float r = max(e.x, e.y); if (r > uTrittK.z) return vec2(0.0); vec4 f = textureLod(uTritt, p.xy * uTrittK.w, 0.0); return f.xy * smoothstep(uTrittK.z, uTrittK.z * 0.85, r) * step(abs(p.z - f.w), 1.6); }

// Halm oder Stengel: Neigung der Spitze im Bogenmass, waagrecht. saat 0..1 je Bueschel
vec2 halmwind(vec3 p, float saat, float vor) {
	float t = uZeit - vor, g = wiesenboe(p.xy, t), w = wirbel(p.xy, t); vec2 d = uWind.xy, q = vec2(-d.y, d.x);
	vec2 n = d * (0.06 * uWind.z + 0.88 * g + 0.24 * w * (0.18 + g)) + q * (sin(t * 2.3 + saat * 6.28 + dot(p.xy, vec2(0.7, 0.9))) * (0.05 + 0.12 * g));
	n /= 1.0 + 0.72 * length(n); // auch im Sturm bleibt Gras stehen, flach legt es nur ein Schlag oder ein Fuss
	return n + sin(t * vec2(11.3, 9.7) + saat * 25.0 + p.yx * 5.0) * (0.02 + 0.035 * g);
}
// Punkt auf Hoehe L ueber dem Fuss, um n geneigt: die Laenge bleibt erhalten, der Halm wird nicht gestreckt
vec3 neige(vec3 hoch, vec2 n, float anteil) { float a = length(n), w = min(a, 1.45) * anteil; vec2 r = n / max(a, 1e-4); return vec3(hoch.xy + r * (hoch.z * sin(w)), hoch.z * cos(w)); }

// Baum oder Strauch: Versatz eines Punktes. p im Baum (m, z ueber dem Fuss), fuss Standort, H Hoehe, saat 0..1 je Baum, blatt Beweglichkeit des Laubs 0..1
// Stamm biegt sich mit der Boe und schwingt nach, Aeste wippen um so mehr, je weiter sie hinausreichen, Blaetter flirren
vec3 baumwind(vec3 p, vec3 fuss, float H, float saat, float blatt, float vor) {
	float t = uZeit - vor, s = uWind.z, g = boe(fuss.xy, t) * s, h = saturate(p.z / H); vec2 d = uWind.xy; float ph = saat * 40.0, eigen = 1.25 * sqrt(14.0 / max(H, 2.0));
	float bieg = H * h * h * (0.010 * s + 0.040 * g + (0.004 + 0.014 * g) * sin(t * eigen + ph)); vec3 o = vec3(d * bieg + vec2(-d.y, d.x) * (H * h * h * (0.003 + 0.007 * g) * sin(t * eigen * 0.83 + ph * 1.7)), -bieg * bieg / max(H, 1.0) * 0.6);
	float r = length(p.xy), ga = boe(fuss.xy + p.xy, t) * s, a = min(r, 6.0) * smoothstep(0.0, 0.25, h) * (0.010 + 0.042 * ga), q = dot(p.xy, vec2(0.9, 0.7)) * 0.8 + p.z * 0.9 + ph;
	o += vec3(d * (a * (0.7 + 0.8 * sin(t * 1.5 + q * 0.7))), a * sin(t * 2.1 + q)); vec3 u = p * 7.3 + ph;
	o += vec3(sin(t * 7.1 + u.x + u.z), sin(t * 8.3 + u.y - u.z), sin(t * 9.7 + u.x + u.y)) * (blatt * (0.006 + 0.030 * ga));
	vec3 w = druckwelle(fuss + p, vor); o += vec3(w.xy * (0.10 + 0.55 * blatt) * min(1.0, h * 3.0 + blatt), -abs(w.z) * 0.10 * blatt); return o;
}
