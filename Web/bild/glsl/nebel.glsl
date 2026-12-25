// Luft zwischen Auge und Ort: Dunst mit Hoehe, Bodennebel, Streuung zur Sonne, Wolkendecke, Tiefe, Wasser. nebel(c, ort) gehoert ans Ende jeder Farbe,
// nebelNur ohne die verdeckte Insel (Effekte), nebelSchein nur daempfend (reines Leuchten).
#ifndef NEBEL
#define NEBEL
#include <himmel>
uniform vec4 uNLuft;               // Dichte je Meter am Boden, Abfall je Meter Hoehe, Bezugshoehe, Mindestdichte in der Hoehe
uniform vec4 uNBoden;              // Bodennebel: Staerke, Oberkante (m), Zug, Dicke des Uebergangs
uniform vec3 uNBodenC, uNBlau;     // Farbe des Bodennebels, Farbe der ersten Ferne
uniform vec4 uNWelt;               // Wolkendecke, Himmel, Tiefe, Auge unter Wasser
uniform vec4 uNWasser;             // Farbe des Wassers, Spiegelhoehe
uniform vec4 uNBogen;              // Regenbogen: Staerke, Regen, Blitz; Halbmesser des Tals, wenn der Bodennebel nur dort steht (0: ueberall)
uniform vec3 uNGlut;               // Schwaden in der Tiefe

float nMittel(float a, float b, float k, float z0) { // mittlere Dichte e^(-k (z - z0)) zwischen den Hoehen a und b
	float ea = exp(-k * max(a - z0, -60.)), eb = exp(-k * max(b - z0, -60.)), d = (b - a) * k; return abs(d) < .02 ? .5 * (ea + eb) : (ea - eb) / d;
}
vec3 regenbogen(float c) { // c Kosinus zum Gegenpunkt der Sonne
	float w = degrees(acos(clamp(c, -1., 1.))); vec3 o = vec3(0.);
	vec3 t = (w - vec3(42.3, 41.2, 40.2)) / vec3(.85, .80, .85); o += exp(-t * t) * vec3(1., .82, 1.05);          // Hauptbogen: aussen rot, innen violett
	t = (w - vec3(50.4, 51.8, 53.2)) / vec3(1.3, 1.3, 1.4); o += exp(-t * t) * vec3(.24, .22, .26);              // Nebenbogen verkehrt herum
	return o * .5 + vec3(.075, .085, .10) * hstufe(42.4, 36., w) - vec3(.035) * hstufe(42.8, 44., w) * hstufe(50.6, 49.5, w);  // innen heller, dazwischen das dunkle Band
}
// rgb zugestreutes Licht, a was von der Farbe dahinter bleibt
vec4 luft(vec3 ort) {
	vec3 v = ort - uAuge; float L = max(length(v), .001); vec3 d = v / L;
	if (uNWelt.w > .5) { float w = 1. - exp(-L * .085); return vec4(uNWasser.rgb * (.55 + .45 * clamp(.5 + d.z, 0., 1.)) * w, 1. - w); }
	float tau = L * (uNLuft.x * nMittel(uAuge.z, ort.z, uNLuft.y, uNLuft.z) + uNLuft.w); tau /= 1. + .18 * tau;                                        // weit draussen langsamer: Ketten bleiben getrennt
	vec3 fern = verlauf(normalize(vec3(d.xy, .035 + max(d.z, 0.) * .55)));
	float t = 1. - exp(-tau); vec3 c = mix(mix(uNBlau, fern, .35), fern, hstufe(.10, .85, t)) * t; float T = 1. - t;    // erst blau, dann bleich: so trennen sich die Bergketten
	if (uNBoden.x > .001) { // Bodennebel: eine Schicht mit weicher Oberkante, sie zieht und reisst auf
		float o = uNBoden.y, s = uNBoden.w, za = min(uAuge.z, ort.z), zb = max(uAuge.z, ort.z);
		float drin = clamp((o - za) / max(zb - za, .5), 0., 1.) * hstufe(o + s, o - s, za);
		vec2 q = ort.xy + uWZug.xy * .22; float n = textureLod(uMuster, q / 230. , 1.).r * .55 + textureLod(uMuster, q / 71. - uNBoden.z, 1.).g * .45;
		float w = 1. - exp(-L * drin * uNBoden.x * .023 * (.16 + .84 * hstufe(.34, .66, n + .14 * hstufe(o, o - 2.5 * s, ort.z))));
		w *= hstufe(1., 14., L); if (uNBogen.w > 0.) w *= hstufe(uNBogen.w * 1.3, uNBogen.w, length(ort.xy)); vec3 b = uNBodenC * mix(vec3(.80, .86, .96), vec3(1.10, 1.08, 1.04), hstufe(o - 2.2 * s, o + .3 * s, ort.z + (n - .5) * 9.)) * (1. + .55 * uHHof * pow(max(dot(d, uHSonne), 0.), 5.)); c = mix(c, b, w); T *= 1. - w;
	}
	if (uNWelt.x > .001) { float w = 1. - exp(-L * .11 * uNWelt.x); w = max(w, w * uNWelt.x); c = mix(c, uNBodenC, w); T *= 1. - w; }                            // mitten in der Wolkendecke
	if (uNWelt.z > .001) { // Umbrael: blauvioletter Dunst, in den Senken gluehen Schwaden, ueber die Sichtlinie gemittelt
		float r = 0.; for (int i = 0; i < 3; i++) { vec3 q = mix(ort, uAuge, .08 + .30 * float(i)); r += hstufe(.50, .76, textureLod(uMuster, q.xy * .0019 + .31, 0.).r) * hstufe(-352., -399., q.z); }
		float w = 1. - exp(-L * .0042); vec3 a = mix(mix(vec3(.016, .017, .050), vec3(.036, .050, .118), hstufe(-290., -392., ort.z)), uNGlut, clamp(r * .44, 0., .85)); c = mix(c, a * w, uNWelt.z); T = mix(T, 1. - w, uNWelt.z);
	}
	if (uNBogen.x > .002) c += regenbogen(-dot(d, uHSonne)) * uNBogen.x * hstufe(60., 700., L) * hstufe(-.06, .04, d.z + .03);
	return vec4(c, T);
}
vec3 nebelNur(vec3 c, vec3 ort) { vec4 f = luft(ort); return c * f.a + f.rgb; }
#include <rauschen>
#include <AeHidden>
vec3 nebel(vec3 c, vec3 ort) { // Elysara tritt beim ersten Mal aus dem Dunst: verdeckt sieht man den Himmel dahinter, am Saum durchleuchtet
	c = nebelNur(c, ort); vec2 h = AeHidden(ort, uAuge, uWelt); if (h.x > 0.) c = mix(c, mix(himmelWeich(normalize(ort - uAuge), 0.), uNBodenC * 1.15, h.y * .72), h.x); return c;
}
vec3 nebelSchein(vec3 c, vec3 ort) { return c * luft(ort).a; }
#endif
