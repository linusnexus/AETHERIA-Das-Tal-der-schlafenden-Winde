// Wolkenkarte: Halbkugel achteckig gefaltet. Je Punkt ein Gang durch gewoelbte Haufenwolken: r Licht der Sonne, g Hoehe in der Wolke, b Ferne, a Deckung.
// Gemalt wird erst in himmelsbild.glsl, darum bleibt hier nur die Form.
uniform sampler3D uWStoff;
#ifndef HMISCH
#define HMISCH
uint hMisch(uint h) { h ^= h >> 15u; h *= 0x2C1B3C6Du; h ^= h >> 12u; h *= 0x297A2D39u; h ^= h >> 15u; return h; }
#endif
uniform vec4 uWForm;               // Untergrenze ueber dem Auge (m), naechste Wolke (m), Hoehe der Tuerme 0..1, Dichte
uniform vec4 uWRand;               // Bedeckung nah, Bedeckung fern, Beginn der Tuerme (m), volle Tuerme (m)
const float WR = 1. / 130000., WHOCH = 4300.; // Woelbung: ferne Wolken sinken hinter den Horizont
vec2 kartenOrt(vec3 d) { d.z = max(d.z, 0.) ; d /= abs(d.x) + abs(d.y) + d.z; return vec2(d.x + d.y, d.x - d.y) * .5 + .5; }
vec3 kartenRichtung(vec2 q) { q = q * 2. - 1.; vec2 p = vec2(q.x + q.y, q.x - q.y) * .5; return normalize(vec3(p, max(1. - abs(p.x) - abs(p.y), 0.))); }

float dichte(vec3 p, out float h, float fein) { // p relativ zum Auge, z ueber dem Auge
	float r2 = dot(p.xy, p.xy), r = sqrt(r2), z = p.z + r2 * WR - uWForm.x; vec2 q = p.xy + uWZug.xy; h = 0.; if (z <= 0. || r < uWForm.y) return 0.;
	float fern = hstufe(uWRand.z, uWRand.w, r); vec4 w = textureLod(uMuster, q / 19000., 0.); float gross = textureLod(uMuster, q / 47000. + .21, 0.).r;
	float deck = mix(uWRand.x, uWRand.y, fern) + (w.r - .5) * 1.25 + (gross - .5) * .55; if (deck <= .02) return 0.; deck = min(deck, 1.);
	float H = mix(520., 1250., clamp(deck * 1.1, 0., 1.)) * (.75 + .5 * w.g) + uWForm.z * fern * 3100. * hstufe(.34, .95, deck) * (.45 + .75 * w.g);
	h = z / H; if (h >= 1.) return 0.;
	vec4 n = textureLod(uWStoff, vec3(q, z * 1.2) / 4300., 0.); float quell = n.r * .60 + n.g * .40;
	float d = quell - mix(1., .22, deck) * 1. - h * h * .34; d = clamp(d / .30, 0., 1.) * hstufe(0., .055, h) * hstufe(1., .86, h); if (d <= 0. || fein < .5) return d;
	vec4 e = textureLod(uWStoff, vec3(q + w.rg * 90., z * 1.1) / 980. + .13, 0.); float biss = mix(e.b * .62 + e.g * .38, 1. - e.a, .22 * (1. - h)); return clamp((d - (1. - biss) * .52) / .48, 0., 1.);
}
float zurSonne(vec3 p) { float t = 0., s = 70., h; for (int i = 0; i < 6; i++) { t += dichte(p + uHLicht * s * .62, h, i < 2 ? 1. : 0.) * s; p += uHLicht * s; s *= 1.75; } return t; }

vec4 karte(vec3 d, vec2 px) {
	float k = (1. - d.z * d.z) * WR, a = uWForm.x; float t0 = a > 0. ? 2. * a / (d.z + sqrt(d.z * d.z + 4. * k * a)) : uWForm.y; float b = a + min(WHOCH, 1565. + 3720. * uWForm.z), /* hoeher wird keine Wolke (H in dichte): so fallen alle Schritte in die Schicht, und duenne Stellen werden nicht mal getroffen und mal verfehlt */ t1 = min(2. * b / (d.z + sqrt(d.z * d.z + 4. * k * b)), 30000.); t0 = max(t0, uWForm.y); if (t0 >= t1) return vec4(0.);
	const int N = 112; float weit = t1 - t0, T = 1., li = 0., hm = 0., tm = 0., leer = .6, vor = (float((int(px.x) & 1) * 2 + ((int(px.x) ^ int(px.y)) & 1)) + .5) * .25; /* Versatz in Vierergruppen: wolkenstoff() mittelt genau eine Gruppe, das zaehlt wie viermal so viele Schritte */ // nah kleine, fern grosse Schritte, in der Wolke je drei feine
	for (int i = 0; i < N; i++) {
		float x = (float(i) + vor) / float(N), t = t0 + weit * x * (.30 + .70 * x), ds = weit * (.30 + 1.40 * x) / float(N), h; if (dichte(d * t, h, 0.) <= 0.) continue;
		for (int j = 0; j < 3; j++) {
			float tj = t + ds * (float(j) / 3. - .5); vec3 p = d * tj; float r = dichte(p, h, 1.); if (r <= .003) continue;
			float o = 1. - exp(-r * uWForm.w * ds * .004), w = T * o; if (w > .015) { float s = zurSonne(p); leer = max(exp(-s * uWForm.w * .0085), .55 * exp(-s * uWForm.w * .0021)); } li += w * leer * mix(1., 1. - exp(-r * 6. - .35), .55); hm += w * h; tm += w * tj; T *= 1. - o; if (T < .015) break;
		}
		if (T < .015) break;
	}
	float A = 1. - T; return A < .002 ? vec4(0.) : vec4(li / A, hm / A, sqrt(tm / A / 30000.), min(A * 1.015, 1.));
}
