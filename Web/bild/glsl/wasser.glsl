// Wasser: Wellen, Licht im Wasser, Schaum, Spiegelung, dazu die Verwandten Eis, Glut und Salz.
// Ecke: uv.x Laufzeit des Wassers (s), uv.y quer (m); Farbe r Gefaelle und Gischt, g Naehe zum Rand, b Deckung, darueber die Art (1.25 Glut, 1.4 Eis, 1.55 Salz), a Zeichnung.
#include <licht>
#include <nebel>
#include <tiefe>
uniform sampler2D uRinge; uniform vec4 uRingK;   // Ringe um Figuren: r Hoehe, b Hoehe der Quelle; K: Mitte xy, 1/Breite, an
uniform vec4 uMeer;                              // Spiegel, Wellenhoehe, Zug der Wellen xy
const float W_MEER = 9.;

struct Wasser { vec3 n; float schaum; float funkel; float matt; };
vec2 wMuster(vec2 p, float lod) { return textureLod(uMuster, p, lod).rg - .5; }
// Unschaerfe fuer eine Lage: streifend sieht ein Bildpunkt viele Wellen auf einmal, sonst flimmert es
float wStufe(vec2 a) { vec2 x = dFdx(a), y = dFdy(a); return .5 * log2(max(max(dot(x, x), dot(y, y)) * 262144., 1e-6)); }
// Neigung aus zwei gegeneinander ziehenden Lagen, naechste Naehe mit einer dritten. fuss: Stufe fuer ein Muster von 1 m
vec2 wNeigung(vec2 p, vec2 zug, float t, float w, float fuss) {
	float e = .11, l = clamp(fuss - 2.4, 1.6, 7.); vec2 k1 = vec2(.105, .125), k2 = vec2(.31, .27), a = p * k1 + zug * t * .055, b = p * k2 - zug.yx * t * .075 + .4;
	#define WH(q1, q2) (textureLod(uMuster, q1, l).r + textureLod(uMuster, q2, l).g * .36)
	float h = WH(a, b); vec2 s = vec2(WH(a + vec2(e * k1.x, 0.), b + vec2(e * k2.x, 0.)) - h, WH(a + vec2(0., e * k1.y), b + vec2(0., e * k2.y)) - h) / e;
	if (fuss < 4.) { float lf = max(fuss, 1.5); vec2 c = p * .92 + zug * t * .16; float d = textureLod(uMuster, c, lf).r, f = .05; s += vec2(textureLod(uMuster, c + vec2(f * .92, 0.), lf).r - d, textureLod(uMuster, c + vec2(0., f * .92), lf).r - d) / f * .085 * hstufe(4., 2., fuss); }
	return s * w;
}
// Regen: je Feld ein Tropfen, der Ring laeuft auseinander
vec2 wRegen(vec2 p, float t, float k, float fern) {
	vec2 s = vec2(0.); if (k < .02 || fern > 30.) return s;
	for (int i = 0; i < 2; i++) { float m = i == 0 ? 1.9 : 3.1; vec2 q = p * m + float(i) * 7.3, c = floor(q); uint h = uint(int(c.x)) * 0x9E3779B1u + uint(int(c.y)) * 0x85EBCA77u + uint(i) * 0x27D4EB2Fu; h ^= h >> 15u; h *= 0x2C1B3C6Du; h ^= h >> 12u; h *= 0x297A2D39u; h ^= h >> 15u;
		float a = float(h & 1023u) / 1023., b = float((h >> 10u) & 1023u) / 1023., d = float(h >> 20u) / 4096., u = fract(t * (.9 + .5 * a) + d); if (fract(d * 7. + floor(t * (.9 + .5 * a) + d) * .618) > k) continue; vec2 v = q - c - vec2(.3 + .4 * a, .3 + .4 * b); float r = length(v), x = (r - u * .42) * 26.; s += v / max(r, .02) * -sin(x) * exp(-x * x * .16) * (1. - u) * (1. - u) * hstufe(.5, .36, r); }
	return s * .55 * hstufe(30., 16., fern);
}
vec2 wRinge(vec3 ort) { if (uRingK.w < .5) return vec2(0.); vec2 q = (ort.xy - uRingK.xy) * uRingK.z + .5; if (any(lessThan(q, vec2(.01))) || any(greaterThan(q, vec2(.99)))) return vec2(0.); float e = 1. / float(textureSize(uRinge, 0).x); vec4 a = textureLod(uRinge, q, 0.); float nah = hstufe(1.6, .5, abs(a.b - ort.z)); return vec2(textureLod(uRinge, q + vec2(e, 0.), 0.).r - textureLod(uRinge, q - vec2(e, 0.), 0.).r, textureLod(uRinge, q + vec2(0., e), 0.).r - textureLod(uRinge, q - vec2(0., e), 0.).r) * uRingK.z / e * .5 * nah * vec2(1.); }

// Spiegelung: wachsende Schritte im Tiefenbild, dann eingrenzen. a: wie sicher
vec4 wSpiegel(vec3 ort, vec3 r, float ruhe) {
	float L = .16 + .012 * length(ort - uAuge), g = SUCHE > 20 ? 1.36 : SUCHE > 16 ? 1.46 : 1.62, alt = 0., t = L; vec4 o = vec4(0.); vec2 uv; bool da = false;
	for (int i = 0; i < SUCHE; i++) {
		vec3 p = ort + r * t; vec4 c = uSichtProj * vec4(p, 1.); if (c.w < .1) break; uv = c.xy / c.w * .5 + .5; if (any(lessThan(uv, vec2(0.))) || any(greaterThan(uv, vec2(1.)))) break;
		float s = szene(uv), z = c.w; if (s < z - .02 && s > z - (t - alt) * 1.6 - .6 && s < 2400.) { da = true; break; } alt = t; t *= g; if (t > 1500.) break;
	}
	if (!da) return o; float a = alt, b = t; for (int i = 0; i < 6; i++) { float m = .5 * (a + b); vec4 c = uSichtProj * vec4(ort + r * m, 1.); vec2 w = c.xy / c.w * .5 + .5; if (szene(w) < c.w) { b = m; uv = w; } else a = m; }
	vec2 k = smoothstep(vec2(0.), vec2(.10, .12), uv) * smoothstep(vec2(0.), vec2(.10, .16), 1. - uv); float v = uGroesse.w * (1.5 + 14. * ruhe * min(b, 12.) / 12. + 60. * ruhe / max(b, 4.)); vec3 c = textureLod(uKopie, uv, 0.).rgb * .4;   // senkrecht verwischt, wie ein breiter Pinsel
	vec4 cz = uSichtProj * vec4(ort + r * b, 1.); float dicht = 0., sp = .4 + .06 * cz.w; for (int i = 0; i < 4; i++) dicht += step(abs(szene(uv + uGroesse.zw * vec2(i < 2 ? -5. : 5., (i & 1) == 0 ? -3. : 3.)) - cz.w), sp); k.x *= smoothstep(.2, .9, dicht * .25);   // einzelne Halme spiegeln sich nicht: sie gaeben nur Punkte
	for (int i = 0; i < 2; i++) { vec2 w = uv + vec2(0., i == 0 ? v : -v); c += textureLod(uKopie, w, 0.).rgb * .3; } return vec4(min(c, vec3(6.)), k.x * k.y);
}
// Lichtnetze am Grund: der dunkle Rand zweier Zellbilder, gegeneinander verschoben
float wNetze(vec2 p, float t) { float a = textureLod(uMuster, p * .115 + vec2(t * .011, t * .006), 0.).b, b = textureLod(uMuster, p * .131 - vec2(t * .008, -t * .012) + .37, 0.).b; return pow(hstufe(.60, .22, max(a, b)), 1.6); }

const vec3 W_SCHLUCK = vec3(.62, .150, .115);     // je Meter: Rot geht zuerst
vec3 wGrund(vec2 uv, vec3 ort, vec3 n, float tMass, out float dick, out float tief, vec3 streu) { // Blick durch die Oberflaeche: gebrochen, geschluckt, unten Lichtnetze
	float z0 = abstand(ort), s0 = szene(uv); vec3 g0 = szenenOrt(uv); float d0 = max(s0 - z0, 0.); vec2 u2 = uv + n.xy * vec2(.10, .16) * min(d0, 1.6) / max(z0, 2.2) * tMass; float s = szene(u2); if (s < z0 + .02) { u2 = uv; s = s0; }
	vec3 g = szenenOrt(u2); dick = length(g - ort); tief = max(ort.z - min(g0.z, min(szenenOrt(uv + uGroesse.zw * vec2(1.5, .5)).z, szenenOrt(uv - uGroesse.zw * vec2(.5, 1.5)).z)), 0.);   // tiefster von dreien: ausgerastertes Gras macht sonst Schaumpunkte
	 vec2 wx = uGroesse.zw * (1. + 2. * min(d0, 1.)) * step(.05, d0); vec3 c = textureLod(uKopie, u2, 0.).rgb * .4 + (textureLod(uKopie, u2 + wx, 0.).rgb + textureLod(uKopie, u2 - wx, 0.).rgb + textureLod(uKopie, u2 + vec2(wx.x, -wx.y), 0.).rgb) * .2; float unter = max(ort.z - g.z, 0.);
	float netz = wNetze(g.xy + uLicht.xy / max(uLicht.z, .3) * unter, uZeit) * hstufe(0., .35, unter) * exp(-unter * .45) * hstufe(34., 9., z0); c *= 1. + netz * 1.5 * clamp(uSonneC * .42, 0., 1.4);
	vec3 T = exp(-dick * W_SCHLUCK); return c * T + streu * (1. - T);
}
