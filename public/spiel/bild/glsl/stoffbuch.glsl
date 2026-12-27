// Stoffbuch: Oberflaechen fuer Koerper. Anleitung mit Bildern der Werte: Docs/Oberflaechen.md
// Alles rechnet in Ruhelage (i.p, i.pn): Muster kleben am Koerper, auch wenn er sich biegt. Laengen in Metern der Ruhelage.
// Muster des Aufrufs: stoffX(s, i, [Richtung,] gr, alt). gr = Groesse der mittleren Struktur, alt = 0 neu .. 1 verwittert.
// Jede Flaeche nimmt s.c als Grundton und legt Struktur, Glanz und Relief darueber. Erst Farbe setzen, dann rufen. Mehrere mischen: stoffMische.
#ifndef STOFFBUCH
#define STOFFBUCH
#ifdef FARBE
#include <licht>
vec3 umsicht(vec3 d, float rau) { vec3 u = umgebung(-0.4) * vec3(0.60, 0.58, 0.54) + uSonneC * vec3(0.17, 0.16, 0.145); return mix(u, himmelWeich(normalize(vec3(d.xy, max(d.z, 0.02))), rau), smoothstep(-0.22, 0.16, d.z)); } // Himmel oben, Boden unten: fuer Glas und Eis
#else
struct Surf { vec3 c; vec3 n; float rau; float metall; vec3 glut; float ao; float haut; float fell; float klar; vec3 schimmer; float a; float glanz; vec3 durch; }; // im Eckenprogramm nur, damit die Hautdatei uebersetzt
Surf surf() { Surf s; s.c = vec3(0.5); s.n = vec3(0.0, 0.0, 1.0); s.rau = 0.8; s.metall = 0.0; s.glut = vec3(0.0); s.ao = 1.0; s.haut = 0.0; s.fell = 0.0; s.klar = 0.0; s.schimmer = vec3(0.0); s.a = 1.0; s.glanz = 0.5; s.durch = vec3(1.0); return s; }
vec3 umsicht(vec3 d, float rau) { return vec3(0.0); }
#define dFdx(x) ((x) * 0.0)
#define dFdy(x) ((x) * 0.0)
#ifndef fwidth
#define fwidth(x) 0.0
#endif
#endif
uniform highp sampler3D uKorn;  // rgb Steigung, a Wert: weiches Rauschen, 8 Wellen je Kachel
uniform highp sampler3D uZelle; // r Abstand zur Mitte der Zelle, g Abstand zu ihrer Grenze, b Kennung, a feine Koerner; 8 Zellen je Kachel

struct SkinIn {
	vec3 p; vec3 wp; vec3 n; vec3 v; vec2 uv; vec4 c; int look; vec4 arg; float zeit; vec3 pn;
	int mat;     // Stoff des Teils, Nummer aus Mat
	mat3 dreh;   // Ruhelage -> Welt, ohne Groesse. Welt -> Ruhelage: vektor * i.dreh
	float kante; // -1 Fuge .. 0 flach .. 1 Kante, aus der Kruemmung des Netzes
	float px;    // Breite eines Bildpunkts in Metern der Ruhelage
	float saat;  // 0..1, je Koerper verschieden
};

// ------------------------------------------------------------------ Werkzeug
float satt(float x) { return clamp(x, 0.0, 1.0); }
float stufe(float a, float b, float x) { float t = clamp((x - a) / (b - a), 0.0, 1.0); return t * t * (3.0 - 2.0 * t); } // a > b: faellt
vec3 ton(int h) { return pow(vec3(float(h >> 16 & 255), float(h >> 8 & 255), float(h & 255)) / 255.0, vec3(2.2)); } // ton(0xd8c7a0)
float hell(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
vec3 tusche(vec3 c, float k) { return mix(c, c * vec3(0.17, 0.15, 0.20), k); }                       // dunkles Eigenviolett, nie Schwarz
vec3 warm(vec3 c, float n, float k) { return c * mix(vec3(1.0), mix(vec3(0.86, 0.93, 1.12), vec3(1.13, 1.03, 0.86), n), k); } // n 0 kuehl .. 1 warm
float feld(in SkinIn i, float gr) { return stufe(1.6, 5.0, gr / max(i.px, 1e-6)); }                   // 1: Struktur der Groesse gr ist deutlich zu sehen, 0: kleiner als ein Bildpunkt
void hub(inout Surf s, in SkinIn i, vec3 g) { g -= i.pn * dot(g, i.pn); s.n = normalize(s.n - i.dreh * g); } // Relief: g = Steigung (Hoehe je Meter) in Ruhelage
float puls(float t) { t = fract(t); return exp(-t * 7.0) + 0.6 * exp(-abs(t - 0.24) * 16.0); }        // Herzschlag, zwei Stoesse je Einheit
uvec3 wuerfelU(uvec3 v) { v = v * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return v; }
vec3 wuerfel(ivec3 k) { return vec3(wuerfelU(uvec3(k)) >> 8u) * (1.0 / 16777215.0); }
vec3 richt(float id) { return normalize(sin(vec3(25.1, 37.7, 50.3) * id + vec3(0.3, 2.1, 4.2)) + 1e-3); } // je Zelle eine feste Richtung; stetig in id, damit an gefilterten Zellgrenzen keine Linien entstehen

vec4 korn(vec3 p) { vec4 t = texture(uKorn, p * 0.125); return vec4((t.xyz - 0.5) * 4.8, t.w); }      // p in Wellen: w 0..1, xyz Steigung von w je Welle
const mat3 DR1 = mat3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);
vec4 wolke(vec3 p) { // drei Lagen, gegeneinander verdreht; Steigung stimmt
	vec4 a = korn(p); vec3 q = DR1 * p; vec4 b = korn(q * 2.03 + 17.1), c = korn((DR1 * q) * 4.07 + 5.3);
	return vec4(a.xyz * 0.56 + (b.xyz * 2.03 * 0.29 + (c.xyz * 4.07 * 0.15) * DR1) * DR1, a.w * 0.56 + b.w * 0.29 + c.w * 0.15);
}
vec4 zelle(vec3 p) { vec4 t = texture(uZelle, p * 0.125); return vec4(t.x, t.y * 0.625, t.z, t.w); }     // p in Zellen: x Mitte, y Rand (0 auf der Grenze), z Kennung, w Koerner
vec4 zelleGenau(vec3 p) { // wie zelle, mit scharfer Grenze und fester Kennung: fuer die Hauptstruktur in der Naehe (27 Zellen). w zweite Kennung
	ivec3 z = ivec3(floor(p)); float d1 = 9.0, d2 = 9.0, id = 0.0; vec3 r1 = vec3(0.0), r2 = r1; for (int k = 0; k < 27; k++) { ivec3 c = z + ivec3(k % 3, (k / 3) % 3, k / 9) - 1; vec3 h = wuerfel(c), r = vec3(c) + 0.5 + (h - 0.5) * 0.92 - p; float d = dot(r, r); if (d < d1) { d2 = d1; r2 = r1; d1 = d; r1 = r; id = h.x; } else if (d < d2) { d2 = d; r2 = r; } }
	return vec4(sqrt(d1), (d2 - d1) / max(2.0 * length(r2 - r1), 1e-3), id, fract(id * 57.31));
}
vec4 zelleNah(vec3 p, float f) { if (f > 0.0) return zelleGenau(p); return vec4(0.5, 0.5, 0.5, 0.5); } // f = feld(...): was man nicht sieht, wird nicht gerechnet
float grat(float w, float b) { float B = max(max(b, 1e-5), 1.4 * fwidth(w)); return stufe(B, 0.0, abs(w - 0.5)) * (b / B); } // Linie dort, wo Rauschen seine Mitte kreuzt: Falten, Risse, Adern. Aus der Ferne nie schmaler als ein Bildpunkt, dafuer schwaecher, sonst funkelt sie
vec3 streck(vec3 p, vec3 a, float k) { return p - a * dot(p, a) * (1.0 - 1.0 / k); }                  // zieht Muster k-fach entlang der festen Achse a
float pinsel(vec3 p, vec3 a, float gr) { return korn(streck(p, a, 9.0) / gr).w * 0.62 + korn(streck(p, a, 14.0) / (gr * 0.41) + 9.0).w * 0.38; } // gerichtete Pinselstriche

float abrieb(in SkinIn i, float alt) { // 0..1: blanke, bestossene Kante
	float n = korn(i.p * 23.0).w * 0.6 + korn(i.p * 71.0).w * 0.4; return stufe(0.42, 0.62, i.kante * (0.55 + 0.75 * alt) + (n - 0.5) * 0.9 * alt) * satt(alt * 1.6 + 0.12);
}
float schmutz(in SkinIn i, float alt) { // 0..1: Schmutz und Tusche in Fugen
	float n = korn(i.p * 17.0 + 4.0).w; return satt(stufe(0.10, 0.60, -i.kante + (n - 0.5) * 0.35) + stufe(0.72, 0.25, i.c.a) * 0.55) * (0.35 + 0.65 * alt);
}

// Ziegel, Schuppen, Federn, Locken: Zellen im Raum, deren Blatt auf der Haut liegt, das hintere unter dem vorderen
struct Blatt { float lang; float quer; float id; float zwei; float rand; float frei; vec3 s; vec3 t; }; // lang 0 Wurzel .. 1 Spitze, quer -1..1, rand Abstand zum Umriss 0..1, frei 0 im Schatten des Nachbarn .. 1 offen
#ifndef BLATT_NACHBARN
#define BLATT_NACHBARN 3
#endif
Blatt blaetter(in SkinIn i, vec3 strich, float gr, float lang, float form, float zaus) { // form 0 Schild, 1 Locke mit gespaltener Spitze, 2 Rundblatt; zaus 0 geordnet .. 1 struppig
	vec3 n = i.pn, f = strich - n * dot(strich, n); f = dot(f, f) > 1e-5 ? normalize(f) : normalize(cross(n, vec3(0.31, 0.95, 0.07))); vec3 b = cross(n, f), q = i.p / gr, m = q - f * (lang * 0.52); // sichtbar sind die Blaetter, deren Mitte hinter dem Punkt liegt
	ivec3 z = ivec3(floor(BLATT_NACHBARN == 3 ? m : m - 0.5)); Blatt o; o.lang = 0.0; o.quer = 0.0; o.id = 0.5; o.zwei = 0.5; o.rand = 0.0; o.frei = 1.0; o.s = f; o.t = b; float top = -9.0, dun = 0.0;
	for (int k = 0; k < BLATT_NACHBARN * BLATT_NACHBARN * BLATT_NACHBARN; k++) {
		ivec3 c = z + ivec3(k % BLATT_NACHBARN, (k / BLATT_NACHBARN) % BLATT_NACHBARN, k / (BLATT_NACHBARN * BLATT_NACHBARN)) - (BLATT_NACHBARN == 3 ? 1 : 0); vec3 h = wuerfel(c), d = q - (vec3(c) + 0.5 + (h - 0.5) * 0.8); float dn = abs(dot(d, n)); if (dn > 0.70) continue;
		float w = (h.x - 0.5) * (0.35 + 1.1 * zaus), g = 1.0 + 0.26 * (h.y - 0.5); vec3 f1 = f + b * w, b1 = b - f * w; float u = dot(d, f1) / (lang * g) * 0.5 + 0.5, t = dot(d, b1) / g; if (u < -0.5 || u > 1.5) continue;
		float us = form > 0.5 && form < 1.5 ? u + abs(fract(t * 2.1 + h.z * 7.0) - 0.5) * 0.46 * satt(u) : u;
		float br = form < 0.5 ? 0.66 * sqrt(satt((1.02 - u) * 3.4)) * mix(0.75, 1.0, satt(u * 3.0)) : form < 1.5 ? 0.54 * pow(satt(1.0 - us), 0.62) * mix(0.55, 1.0, satt(u * 4.0)) + 0.010 : 0.62 * sqrt(satt((1.0 - u) * 5.0)) * mix(0.6, 1.0, satt(u * 2.2));
		float e = min(br - abs(t), (1.0 - us) * 1.4) - stufe(0.44, 0.70, dn) * 0.75; if (e > 0.0 && u > 0.0) { float hoch = u + (h.z - 0.5) * 0.22; if (hoch > top) { top = hoch; o.lang = u; o.quer = t / max(br, 0.05); o.id = h.x; o.zwei = h.y; o.rand = e; o.s = f1; o.t = b1; } }
		else if (u > 0.35) dun = max(dun, stufe(-0.34, 0.0, e) * step(0.35, u)); // knapp unter der Spitze des oberen Blatts
	}
	if (top < -8.0) { o.lang = 0.02; o.rand = 0.0; dun = 1.0; } o.frei = 1.0 - dun; return o;
}
vec4 delle(vec3 q) { // naechste Zelle: xyz Weg von ihrer Mitte, w Kennung. Acht Nachbarn genuegen fuer Dellen
	ivec3 z = ivec3(floor(q - 0.5)); vec4 o = vec4(0.0); float best = 9.0; for (int k = 0; k < 8; k++) { ivec3 c = z + ivec3(k & 1, k >> 1 & 1, k >> 2); vec3 h = wuerfel(c), d = q - (vec3(c) + 0.5 + (h - 0.5) * 0.55); float l = dot(d, d); if (l < best) { best = l; o = vec4(d, h.x); } } return o;
}
vec3 glutfarbe(float t) { t = satt(t); return mix(mix(vec3(0.0), vec3(0.34, 0.060, 0.012), satt(t * 4.0)), mix(vec3(1.5, 0.44, 0.06), mix(vec3(3.6, 1.55, 0.28), vec3(6.4, 4.3, 1.9), satt(t * 4.0 - 3.0)), satt(t * 4.0 - 2.0)), stufe(0.22, 0.52, t)); } // Bernstein, nicht Zinnober
Surf stoffMische(in Surf a, in Surf b, float k) { Surf s = a; s.glanz = mix(a.glanz, b.glanz, k); s.durch = mix(a.durch, b.durch, k); s.c = mix(a.c, b.c, k); s.n = normalize(mix(a.n, b.n, k)); s.rau = mix(a.rau, b.rau, k); s.metall = mix(a.metall, b.metall, k); s.glut = mix(a.glut, b.glut, k); s.ao = mix(a.ao, b.ao, k); s.haut = mix(a.haut, b.haut, k); s.fell = mix(a.fell, b.fell, k); s.klar = mix(a.klar, b.klar, k); s.schimmer = mix(a.schimmer, b.schimmer, k); s.a = mix(a.a, b.a, k); return s; }

#if defined(FARBE) || defined(HAUT_ECKEN)
// ------------------------------------------------------------------ Lebendiges
void stoffHaut(inout Surf s, in SkinIn i, float gr, float alt) { // gr Hautfeld (Mensch .004, Riese .03): Blut und Fett in Wolken, Flecken, Falten, bei alt Schildmuster wie beim Dickhaeuter, Poren
	vec4 a = wolke(i.p / (gr * 26.0) + 2.0), b = wolke(i.p / (gr * 7.0)), e = korn(i.p / (gr * 9.0) + a.xyz * 0.25 + 11.0); float rot = stufe(0.50, 0.68, a.w), blau = stufe(0.48, 0.32, a.w), f0 = feld(i, gr * 0.3), f1 = feld(i, gr), f2 = feld(i, gr * 2.0);
	s.c *= mix(vec3(1.0), vec3(1.08, 0.76, 0.70), rot * 0.60) * mix(vec3(1.0), vec3(0.74, 0.86, 0.96), blau * 0.62) * (0.76 + 0.46 * b.w); s.c = mix(s.c, s.c * vec3(0.60, 0.44, 0.40), stufe(0.58, 0.72, korn(i.p / (gr * 2.6) + 7.0).w) * stufe(0.50, 0.66, a.w) * 0.40 * f1);
	vec4 z = zelleNah(i.p / gr, f1); float fal = stufe(0.15, 0.0, z.y) * f1, gro = max(grat(e.w, 0.030 + 0.020 * alt), grat(b.w, 0.016 + 0.014 * alt) * 0.7) * f2; s.c = mix(s.c, s.c * vec3(0.62, 0.46, 0.48), satt(fal * (0.04 + 0.60 * alt) + gro * (0.10 + 0.70 * alt)));
	hub(s, i, korn(i.p / gr).xyz * 0.07 * f0 + korn(i.p / (gr * 3.1)).xyz * 0.13 * (0.4 + alt) * f1 + richt(z.z) * f1 * 0.10 * alt + a.xyz * 0.10 - e.xyz * sign(e.w - 0.5) * grat(e.w, 0.08) * 0.10 * (0.3 + alt) * f2); s.c = tusche(s.c, satt(schmutz(i, 0.7) * 0.62 + gro * alt * 0.35)); s.c *= 1.0 + 0.16 * stufe(0.1, 0.6, i.kante);
	s.rau = 0.50 + 0.18 * alt - 0.18 * (b.w - 0.5) + fal * 0.2; s.haut = 0.80 - 0.45 * alt; s.ao *= 1.0 - 0.3 * gro * alt; s.metall = 0.0;
}
void stoffFell(inout Surf s, in SkinIn i, vec3 strich, float gr, float zaus) { // gr Breite einer Locke (Fuchs .03, Riese .12): grosse Locken, darin Straehnen, darin Haare
	Blatt a = blaetter(i, strich, gr, 1.55, 1.0, 0.20 + zaus); float f1 = feld(i, gr * 0.9), f2 = feld(i, gr * 0.20), f3 = feld(i, gr * 0.07), x = a.quer + sin(a.lang * 2.4 + a.id * 9.0) * 0.22 * a.lang;
	float s0 = korn(vec3(x * 1.15 + a.id * 60.0, a.lang * 0.5, a.zwei * 30.0)).w, s1 = korn(vec3(x * 2.6 + a.id * 40.0, a.lang * 0.6, a.zwei * 20.0)).w, s2 = korn(vec3(x * 6.5 + a.id * 70.0, a.lang * 0.9 + a.zwei * 5.0, a.id * 30.0)).w, s3 = korn(vec3(x * 19.0 + a.id * 50.0, a.lang * 1.3, a.zwei * 40.0)).w, gross = wolke(i.p / (gr * 7.0)).w;
	vec3 c = s.c * mix(0.70, 1.12, stufe(0.15, 0.95, a.lang)) * (1.0 + (s0 - 0.5) * 0.80) * (1.0 + (s1 - 0.5) * 0.85 * f2) * (1.0 + (s2 - 0.5) * 0.62 * f2) * (1.0 + (s3 - 0.5) * 0.55 * f3) * (0.92 + 0.16 * a.zwei); c = warm(c, a.lang * 0.6 + s1 * 0.4, 0.40);
	c = mix(c, c * vec3(0.44, 0.38, 0.40), satt((1.0 - a.frei) * 0.62 + stufe(0.07, 0.0, a.rand) * 0.16 * (1.0 - a.lang))); s.c = mix(s.c * 0.92, c, f1) * (0.80 + 0.40 * gross);
	hub(s, i, (-a.s * 0.30 * a.lang + a.t * a.quer * 0.42 + a.t * (s0 - 0.5) * 1.2 + a.t * ((s1 - 0.5) * 1.6 + (s2 - 0.5) * 1.5) * f2 + a.t * (s3 - 0.5) * 0.9 * f3) * f1); s.ao *= mix(1.0, 0.60 + 0.40 * a.frei, f1); s.rau = 0.82 - 0.10 * a.lang; s.fell = 1.0; s.haut = 0.10; s.metall = 0.0;
}
void stoffFedern(inout Surf s, in SkinIn i, vec3 strich, float gr, float alt) { // gr Breite einer Feder: Fahne mit schraegen Aesten, Schaft, dunkler Fuss, heller Saum, einzelne Kerben
	Blatt a = blaetter(i, strich, gr, 1.65, 2.0, 0.10 + 0.5 * alt); float f1 = feld(i, gr), f2 = feld(i, gr * 0.12), q = abs(a.quer); float ast = a.lang * 15.0 - q * 3.4, zack = sin(ast * 6.2831); float ker = stufe(0.72, 0.86, korn(vec3(a.lang * 5.0, a.id * 30.0, step(0.0, a.quer) * 9.0)).w) * alt * f2;
	vec3 c = s.c * mix(0.62, 1.12, stufe(0.05, 0.75, a.lang)) * (0.88 + 0.26 * a.zwei); c *= 1.0 + zack * 0.09 * f2; c = mix(c, c * 1.55 + 0.012, stufe(0.16, 0.02, a.rand) * 0.55 * a.lang); c = mix(c, c * 0.45, ker); c = mix(c, c * 1.75 + 0.015, stufe(0.085, 0.03, q) * 0.6 * f2 * stufe(1.0, 0.7, a.lang));
	c = tusche(c, (1.0 - a.frei) * 0.70); s.c = mix(s.c * 0.92, c, f1); hub(s, i, (-a.s * 0.30 + a.t * a.quer * 0.50 + a.t * sign(a.quer) * stufe(0.12, 0.0, q) * 0.5 * f2 + (a.s - a.t * sign(a.quer)) * cos(ast * 6.2831) * 0.10 * f2) * f1);
	s.ao *= mix(1.0, 0.50 + 0.50 * a.frei, f1); s.rau = 0.52 + 0.10 * zack * f2 + 0.15 * alt; s.fell = 0.45; s.haut = 0.12; s.schimmer += s.c * vec3(0.10, 0.16, 0.26) * (1.0 - alt); s.metall = 0.0;
}
void stoffSchuppen(inout Surf s, in SkinIn i, vec3 strich, float gr, float alt) { // gr Breite einer Schuppe: Kiel, Zuwachsringe, blanke Spitze, Dunkel im Schuppengrund
	Blatt a = blaetter(i, strich, gr, 1.15, 0.0, 0.08 + 0.35 * alt); float f1 = feld(i, gr), f2 = feld(i, gr * 0.12); float ring = sin((a.lang + a.quer * a.quer * 0.24) * 34.0 + a.id * 6.0), br = korn(i.p / (gr * 0.33)).w, bruch = stufe(0.66, 0.80, korn(vec3(a.lang * 4.0 + a.id * 9.0, a.quer * 3.0, a.zwei * 20.0)).w) * alt;
	vec3 c = s.c * mix(0.55, 1.10, stufe(0.0, 0.7, a.lang)) * (0.84 + 0.34 * a.zwei); c = warm(c, a.id, 0.38); c *= 1.0 + ring * 0.07 * f2; c = mix(c, c * 1.45 + 0.02, stufe(0.20, 0.04, a.rand) * stufe(0.35, 0.8, a.lang) * 0.6); c = mix(c, c * vec3(0.52, 0.46, 0.44), bruch * 0.8);
	c = tusche(c, max((1.0 - a.frei) * 0.80, stufe(0.05, 0.0, a.rand) * 0.6)); s.c = mix(s.c * 0.86, c, f1); hub(s, i, (-a.s * 0.55 + a.t * a.quer * 0.75 + a.t * sign(a.quer) * stufe(0.14, 0.02, abs(a.quer)) * 0.35 + a.s * cos((a.lang + a.quer * a.quer * 0.24) * 34.0 + a.id * 6.0) * 0.09 * f2) * f1);
	s.ao *= mix(1.0, 0.45 + 0.55 * a.frei, f1); s.rau = mix(0.34, 0.60, alt) + (br - 0.5) * 0.16 - 0.10 * a.lang; s.schimmer += s.c * (0.5 + 0.5 * cos(vec3(0.0, 2.1, 4.2) + a.id * 6.28 + dot(i.v, i.n) * 5.0)) * 0.22 * (1.0 - alt); s.metall = 0.0; s.haut = 0.08;
}
void stoffHorn(inout Surf s, in SkinIn i, float lang, float gr, float alt) { // lang: Meter ab der Wurzel (i.uv.y oder dot(i.p, achse)), gr Abstand der Jahresringe. Wuelste, Laengsrillen, polierte Spitze, abgestossene Kante
	vec4 w = wolke(i.p / (gr * 5.0)), k = korn(i.p / (gr * 0.8)); float t = lang / gr + (w.w - 0.5) * 1.5, r = fract(t), wulst = stufe(0.0, 0.28, r) * stufe(1.0, 0.45, r); float f1 = feld(i, gr), f2 = feld(i, gr * 0.12); float rille = korn(vec3(atan(i.pn.y, i.pn.x) * 5.0, atan(i.pn.z, i.pn.x) * 5.0, lang / (gr * 14.0))).w, fein = korn(streck(i.p, i.pn.yzx, 1.0) / (gr * 0.13)).w;
	float id = fract(sin(floor(t) * 12.9898) * 43758.5); s.c *= (0.84 + 0.30 * wulst * f1) * (0.92 + 0.16 * id * f1 + 0.08 * (1.0 - f1)) * (0.80 + 0.40 * rille); s.c = warm(s.c, w.w, 0.6); s.c = mix(s.c, s.c * vec3(0.50, 0.42, 0.40), stufe(0.13, 0.02, min(r, 1.0 - r)) * 0.62 * f1); s.c = mix(s.c, s.c * 0.62, stufe(0.60, 0.78, k.w) * alt * 0.7);
	float ab = abrieb(i, 0.3 + alt); s.c = mix(s.c, mix(s.c * 1.7, vec3(0.72, 0.62, 0.46), 0.4), ab * 0.6); s.c = tusche(s.c, schmutz(i, 0.4 + alt) * 0.7); hub(s, i, k.xyz * 0.06 * f1 + w.xyz * 0.10);
	s.rau = 0.30 + 0.24 * (1.0 - wulst) * f1 + 0.22 * alt + 0.10 * (fein - 0.5) * f2; s.haut = 0.30; s.klar = 0.10; s.metall = 0.0;
}
void stoffKnochen(inout Surf s, in SkinIn i, vec3 achse, float gr, float alt) { // gr Abstand der Laengsrisse: Elfenbein, Poren an den Enden, Risse mit dunklem Grund, gelbe Flecken
	vec4 w = wolke(i.p / (gr * 6.0)), z = zelle(streck(i.p, achse, 7.0) / gr + w.xyz * 0.10), k = zelle(i.p / (gr * 0.45)); float f1 = feld(i, gr * 0.6), f2 = feld(i, gr * 0.3);
	float riss = stufe(0.060 * (0.3 + alt), 0.0, z.y) * stufe(0.52, 0.74, z.z + (w.w - 0.5) * 0.7 + alt * 0.18), pore = stufe(0.26, 0.10, k.x) * stufe(0.45, 0.75, w.w) * f2; s.c *= mix(vec3(0.66, 0.54, 0.40), vec3(1.05, 1.03, 0.99), stufe(0.28, 0.62, w.w)) * (0.84 + 0.32 * pinsel(i.p, achse, gr * 0.5));
	s.c = tusche(s.c * mix(vec3(1.0), vec3(0.72, 0.60, 0.46), satt(riss * 0.8 + pore * 0.6)), satt(riss * 0.72 * f1 + pore * 0.45 + schmutz(i, 0.5 + alt) * 0.75)); s.c = mix(s.c, s.c * 1.22 + 0.02, abrieb(i, 0.5) * 0.7);
	hub(s, i, w.xyz * 0.12 + korn(i.p / (gr * 0.5)).xyz * 0.10 * f1); s.ao *= 1.0 - 0.45 * riss * f1; s.rau = 0.44 + 0.22 * alt + 0.2 * riss - 0.12 * stufe(0.2, 0.7, i.kante); s.haut = 0.34; s.metall = 0.0;
}
void stoffAuge(inout Surf s, in SkinIn i, vec2 uv, int pupille, float glimm) { // uv -1..1 auf der Augenscheibe, Mitte = Blick. pupille 0 rund, 1 Schlitz, 2 Balken (Ziege), 3 Stern. s.c Iris, glimm eigenes Leuchten
	vec2 ux = dFdx(uv), uy = dFdy(uv); vec3 wx = dFdx(i.wp), wy = dFdy(i.wp); float det = ux.x * uy.y - ux.y * uy.x; vec3 T = (wx * uy.y - wy * ux.y), B = (wy * ux.x - wx * uy.x); T = dot(T, T) > 0.0 ? normalize(T * sign(det)) : vec3(1.0, 0.0, 0.0); B = dot(B, B) > 0.0 ? normalize(B * sign(det)) : vec3(0.0, 0.0, 1.0);
	float r0 = length(uv); vec2 sicht = vec2(dot(i.v, T), dot(i.v, B)) / max(0.35, dot(i.v, i.n)); vec2 q = uv - sicht * 0.17 * stufe(1.05, 0.3, r0); float r = length(q); vec2 d = q / max(r, 1e-3); // die Iris liegt hinter der Hornhaut
	float fa = korn(vec3(d * 5.5, r * 1.1 + 3.0)).w, fb = korn(vec3(d * 15.0, r * 1.7 + 9.0)).w, krypta = stufe(0.62, 0.80, korn(vec3(d * 3.6 + 20.0, r * 3.6)).w); vec3 iris = s.c * (0.30 + 1.05 * fa * fa * 1.2 + 0.56 * fb); float kra = stufe(0.07, 0.0, abs(r - 0.46 - 0.06 * (fa - 0.5)));
	iris = mix(iris, mix(s.c, vec3(1.0, 0.86, 0.55) * hell(s.c) * 1.6, 0.35) * (0.8 + 0.7 * fb), kra * 0.45 + stufe(0.52, 0.30, r) * 0.28); iris *= 1.0 - 0.55 * krypta * stufe(0.36, 0.6, r); iris *= mix(1.55, 0.42, stufe(-0.60, 0.62, q.y)); iris = mix(iris, s.c * 0.045, stufe(0.74, 0.97, r)); // unten faengt sie Licht, oben liegt der Lidschatten
	float pw = pupille == 1 ? length(vec2(q.x / 0.17, q.y / 0.76)) * (1.0 + 0.05 * fa) : pupille == 2 ? max(abs(q.x) / 0.66, abs(q.y) / (0.23 + 0.05 * cos(q.x * 6.0))) : pupille == 3 ? r / (0.24 + 0.20 * pow(abs(cos(atan(q.y, q.x) * 2.0)), 6.0)) : r / (0.42 + 0.02 * fa); float pu = stufe(1.12, 0.92, pw); vec3 c = mix(iris, vec3(0.004, 0.004, 0.007), pu);
	vec3 weiss = mix(vec3(0.060, 0.046, 0.042), s.c * 0.10, 0.5); c = mix(c, weiss, stufe(0.98, 1.06, r0)); // Tierauge: rundum dunkel, kein Weiss
	float gl = max(stufe(0.21, 0.13, length(uv - vec2(-0.28, 0.40))), 0.22 * stufe(0.17, 0.06, length(uv - vec2(0.32, -0.36)))); s.c = c; s.glut += vec3(0.62, 0.70, 0.80) * gl * 0.80 + (iris * 1.8 + s.c * 0.4) * glimm * (1.0 - pu) * stufe(1.02, 0.80, r0); s.rau = 0.06; s.ao = mix(0.50, 1.0, stufe(1.30, 0.8, r0)) * (1.0 - 0.35 * stufe(0.35, 1.0, uv.y)); s.metall = 0.0; s.haut = 0.0; s.klar = 0.20;
}
void stoffMembran(inout Surf s, in SkinIn i, vec3 strich, float gr, float alt) { // Flughaut, Flosse, Ohr. gr Abstand der Hauptadern; strich laeuft von der Wurzel zum Rand. Loecher am Rand bei alt > .3 (SKIN_LOCH)
	vec4 w = wolke(i.p / (gr * 1.6)), a = zelle(streck(i.p + w.xyz * gr * 0.18, strich, 3.4) / gr), b = zelle(streck(i.p + w.xyz * gr * 0.10, strich, 1.8) / (gr * 0.34)), k = korn(streck(i.p, strich, 6.0) / (gr * 0.14)); float f1 = feld(i, gr * 0.4), f2 = feld(i, gr * 0.14);
	float ha = stufe(0.085, 0.015, a.y), fa = stufe(0.075, 0.01, b.y) * f2; float ader = satt(ha + fa * 0.55); s.c *= (0.80 + 0.36 * w.w) * (0.90 + 0.20 * k.w * f2 + 0.10 * (1.0 - f2)); s.c = mix(s.c, s.c * vec3(0.46, 0.24, 0.24), ader * 0.75 * f1); s.c = mix(s.c, s.c * vec3(1.20, 0.92, 0.80), stufe(0.20, 0.0, a.y) * 0.4);
	hub(s, i, k.xyz * 0.16 * f2 + w.xyz * 0.22); s.klar = mix(0.95, 0.28, satt(ha + fa * 0.35)); s.haut = 0.55; s.rau = 0.46 + 0.16 * k.w; s.ao *= 1.0 - 0.2 * ha; s.metall = 0.0;
	float loch = stufe(0.30, 0.22, a.x) * step(0.72, a.z + alt * 0.35 - 0.2) * step(0.3, alt); s.a *= 1.0 - loch; s.c = mix(s.c, s.c * 0.35, stufe(0.42, 0.28, a.x) * step(0.72, a.z + alt * 0.35 - 0.2) * step(0.3, alt));
}

// ------------------------------------------------------------------ Stein, Holz, Erde
float stoffStein(inout Surf s, in SkinIn i, float gr, float alt) { // gr Groesse der Bruchflaechen. Rueckgabe: Riss 0..1, fuer Glut oder Licht darin
	float f1 = feld(i, gr * 0.5), f2 = feld(i, gr * 0.13), f3 = feld(i, gr * 0.045); vec4 w = wolke(i.p / (gr * 2.6)), v = wolke(i.p / (gr * 0.55) + 3.0), a = zelleNah(i.p / gr + w.xyz * 0.12 + (v.xyz - 0.0) * 0.030, f1), b = zelle(i.p / (gr * 0.29) + w.xyz * 0.2 + 3.7), k = korn(i.p / (gr * 0.075)), kk = korn(i.p / (gr * 0.022) + 2.0); vec3 na = richt(a.z), nb = richt(b.z);
	float br = pinsel(i.p, normalize(vec3(0.62, 0.35, -0.70)), gr * 0.13), br2 = pinsel(i.p + 5.0, normalize(vec3(-0.40, 0.72, 0.56)), gr * 0.34); float offen = step(0.30 - alt * 0.3, a.w), riss = stufe(0.060 * (0.35 + alt) * (0.4 + 1.2 * v.w), 0.004, a.y) * offen, haar = grat(v.w, 0.010) * stufe(0.45, 0.62, w.w) * f2;
	s.c *= (0.72 + 0.38 * a.z * f1 + 0.19 * (1.0 - f1)) * (0.76 + 0.30 * br * f2 + 0.15 * (1.0 - f2) + 0.22 * br2) * (0.90 + 0.20 * b.z); s.c = warm(s.c, w.w * 0.7 + a.w * 0.3, 0.60); s.c *= 1.0 + (k.w - 0.5) * 0.44 * f3; s.c = mix(s.c, s.c * 1.55 + 0.010, stufe(0.66, 0.80, kk.w) * 0.34 * f3); s.c = mix(s.c, s.c * 0.55, stufe(0.36, 0.22, kk.w) * 0.34 * f3);
	float ab = abrieb(i, 0.35 + 0.65 * alt); s.c = mix(s.c, s.c * 1.55 + 0.02, ab * 0.75); s.c = mix(s.c, s.c * 1.30, stufe(0.12, 0.05, a.y) * (1.0 - riss) * 0.55 * f1 * offen); s.c = tusche(s.c, satt(riss * 0.92 * f1 + haar * 0.50 + schmutz(i, 0.45 + 0.55 * alt) * 0.85));
	hub(s, i, (na - i.pn * dot(na, i.pn)) * 0.34 * f1 * stufe(0.0, 0.05, a.y) + (nb - i.pn * dot(nb, i.pn)) * 0.16 * f2 * stufe(0.0, 0.08, b.y) + v.xyz * 0.10 * f2 + k.xyz * 0.10 * f3 + w.xyz * 0.12); s.ao *= 1.0 - 0.6 * riss * f1; s.rau = 0.86 - 0.16 * ab + 0.08 * br; s.haut = 0.0; s.metall = 0.0; return riss * f1;
}
void stoffMarmor(inout Surf s, in SkinIn i, float gr, float alt) { // gr Abstand der Adern: gewolkter Grund, schraege Hauptadern mit feinen Aesten, polierte Flaeche, Bruch an der Kante
	vec3 zug = normalize(vec3(0.42, 0.55, 0.72)); vec4 w = wolke(streck(i.p, zug, 2.6) / gr), u = wolke(streck(i.p, zug, 1.7) / (gr * 0.45) + w.xyz * 0.5 + 8.0), v = wolke(i.p / (gr * 1.8) + 3.0); float f2 = feld(i, gr * 0.06); float a1 = grat(w.w + (u.w - 0.5) * 0.30, 0.030), a2 = grat(u.w + (w.w - 0.5) * 0.2, 0.016) * f2, a3 = grat(w.w + (u.w - 0.5) * 0.30 + 0.05, 0.10);
	s.c *= (0.74 + 0.44 * v.w) * (0.86 + 0.28 * u.w); s.c = warm(s.c, v.w, 0.45); s.c = mix(s.c, s.c * vec3(0.70, 0.70, 0.76), a3 * 0.55); s.c = mix(s.c, s.c * vec3(0.30, 0.28, 0.34), a1 * 0.80 * stufe(0.30, 0.60, u.w + 0.1) + a2 * 0.40); s.c = mix(s.c, s.c * vec3(1.05, 0.84, 0.56), grat(w.w + (u.w - 0.5) * 0.30 - 0.045, 0.014) * 0.55);
	float ab = abrieb(i, alt); s.c = mix(s.c, s.c * 0.90 + 0.05, ab); s.c = tusche(s.c, schmutz(i, 0.3 + alt * 0.7) * 0.8); hub(s, i, korn(i.p / (gr * 0.12)).xyz * 0.05 * (ab + alt) * f2); s.rau = 0.18 + 0.34 * alt + 0.40 * ab + 0.08 * u.w; s.haut = 0.42; s.metall = 0.0;
}
void stoffHolz(inout Surf s, in SkinIn i, vec3 achse, float gr, float alt) { // gr Abstand der Jahrringe: Maserung aus echten Ringen um die Achse, Aeste, Trockenrisse, Handhobel
	vec4 w = wolke(streck(i.p, achse, 5.0) / (gr * 9.0)); vec3 q = i.p - achse * dot(i.p, achse); vec4 as = zelle(streck(i.p, achse, 1.6) / (gr * 14.0)); float ast = stufe(0.30, 0.02, as.x) * step(0.62, as.z); float r = (length(q + richt(0.37) * gr * 3.0) + (w.w - 0.5) * gr * 7.0 + ast * gr * 3.2) / gr, t = fract(r), f1 = feld(i, gr * 0.7), f2 = feld(i, gr * 0.2);
	float ring = stufe(0.0, 0.75, t) * stufe(1.0, 0.86, t), fas = korn(streck(i.p, achse, 22.0) / (gr * 0.28)).w, hob = korn(streck(i.p, achse, 4.0) / (gr * 3.0) + 7.0).w; { float r5 = r * 0.19 + (w.w - 0.5) * 0.6, t5 = fract(r5), breit = stufe(0.0, 0.8, t5) * stufe(1.0, 0.88, t5); s.c *= mix(1.16, 0.62, breit * feld(i, gr * 2.4)) * mix(0.94, 1.0, f1); } s.c *= mix(0.88, mix(1.16, 0.46, ring), f1 * 0.90) * (0.70 + 0.60 * fas) * (0.76 + 0.48 * hob); s.c = warm(s.c, 1.0 - ring * 0.7, 0.45); s.c = mix(s.c, s.c * vec3(0.40, 0.30, 0.26), ast * 0.72);
	vec4 z = zelle(streck(i.p, achse, 12.0) / (gr * 5.0)); float riss = stufe(0.030 * alt, 0.0, z.y) * step(0.45, z.z) * f1; s.c = mix(s.c, vec3(hell(s.c)) * vec3(0.94, 0.97, 1.04), alt * 0.45); s.c = mix(s.c, s.c * 1.35, abrieb(i, alt) * 0.7); s.c = tusche(s.c, satt(riss * 0.85 + schmutz(i, 0.3 + 0.7 * alt) * 0.75));
	vec3 rr = normalize(q + 1e-5); hub(s, i, rr * (t - 0.5) * 0.22 * f1 + korn(streck(i.p, achse, 22.0) / (gr * 0.28)).xyz * 0.07 * f2); s.rau = 0.62 + 0.18 * alt + 0.10 * ring; s.metall = 0.0; s.haut = 0.05;
}
float stoffRinde(inout Surf s, in SkinIn i, vec3 achse, float gr, float alt) { // gr Breite einer Borkenleiste: laengs gerissene Leisten, quer gebrochen, Fasern, blaettrige Schuppen, Moos in den Furchen bei alt > .5. Rueckgabe: Furche
	float f1 = feld(i, gr * 0.5), f2 = feld(i, gr * 0.16), f3 = feld(i, gr * 0.05); vec4 w = wolke(i.p / (gr * 3.4)), a = korn(streck(i.p + w.xyz * gr * 0.22, achse, 5.0) / (gr * 2.0)), b = korn(streck(i.p, achse, 4.0) / (gr * 0.85) + 5.0), k = korn(streck(i.p, achse, 3.0) / (gr * 0.22)), kk = korn(streck(i.p, achse, 7.0) / (gr * 0.060) + 3.0), z = zelleNah(streck(i.p + w.xyz * gr * 0.3 + k.xyz * gr * 0.012, achse, 2.2) / (gr * 0.95), f1);
	float ra = abs(a.w - 0.5) * 3.2, rb = abs(b.w - 0.5) * 3.2, hoch = satt(ra) * 0.70 + satt(rb) * 0.30 + (k.w - 0.5) * 0.30, fur = stufe(0.26, 0.12, hoch), quer = stufe(0.050, 0.0, z.y) * stufe(0.24, 0.40, hoch) * f1; s.c *= mix(0.42, 1.12, stufe(0.12, 0.62, hoch)) * (0.76 + 0.48 * z.z * f1 + 0.24 * (1.0 - f1)) * (0.72 + 0.56 * k.w) * (1.0 + (kk.w - 0.5) * 0.70 * f3); s.c = warm(s.c, w.w, 0.70); s.c = mix(s.c, vec3(hell(s.c)) * vec3(1.44, 1.36, 1.32), stufe(0.45, 0.90, hoch) * stufe(0.35, 0.7, z.w) * 0.60);
	s.c = mix(s.c, s.c * 1.5, stufe(0.12, 0.05, z.y) * (1.0 - quer) * (1.0 - fur) * 0.40 * f1); s.c = tusche(s.c, satt(fur * 0.90 + quer * 0.70 + schmutz(i, 0.6) * 0.5)); float mo = satt(alt * 1.9 - 0.95) * stufe(0.48, 0.60, w.w + fur * 0.14 + (k.w - 0.5) * 0.12 + i.pn.z * 0.14); s.c = mix(s.c, mix(ton(0x242a1c), ton(0x565d3e), kk.w) * (0.7 + 0.5 * z.z), mo * 0.85); vec3 g = a.xyz * sign(a.w - 0.5) * 0.62 * f1 + b.xyz * sign(b.w - 0.5) * 0.44 * f1; g -= achse * dot(g, achse) * 0.8;
	hub(s, i, g * stufe(1.2, 0.8, hoch) + richt(z.z) * 0.18 * f1 + k.xyz * 0.22 * f2 + kk.xyz * 0.10 * f3); s.ao *= 1.0 - 0.68 * fur; s.rau = 0.90; s.fell = mo * 0.5; s.metall = 0.0; return fur * f1;
}
void stoffSand(inout Surf s, in SkinIn i, float gr, float rinnt) { // gr Abstand der Rippel, rinnt 0 fest .. 1 laeuft an der Haut herab: Rippel, Rinnsale, einzelne blitzende Koerner
	float z0 = i.zeit * rinnt * 0.35, ph = fract(z0), ph2 = fract(z0 + 0.5), mi = abs(ph * 2.0 - 1.0); vec3 ab = vec3(0.0, 0.0, 1.0); vec4 r1 = korn(streck(i.p + ab * ph * gr * 3.0, ab, 5.0) / (gr * 0.5)), r2 = korn(streck(i.p + ab * ph2 * gr * 3.0 + 3.1, ab, 5.0) / (gr * 0.5)), rin = mix(r1, r2, mi), w = wolke(i.p / (gr * 5.0)); float f1 = feld(i, gr * 0.5), f3 = feld(i, gr * 0.035);
	float t = i.p.z / gr + (w.w - 0.5) * 4.0 + i.p.x / gr * 0.35, rip = sin(t * 6.2831) * 0.5 + 0.5; s.c *= (0.80 + 0.22 * rip * f1 + 0.11 * (1.0 - f1)) * (0.82 + 0.36 * mix(0.5, rin.w, satt(rinnt * 0.8 + 0.2))) * (0.92 + 0.16 * w.w); s.c = warm(s.c, rip * 0.6 + w.w * 0.4, 0.5); vec4 g = zelle(i.p / (gr * 0.05)); s.c *= 1.0 + (g.z - 0.5) * 0.5 * f3;
	vec3 gn = richt(g.z); float blitz = pow(satt(dot(normalize(i.dreh * gn), normalize(i.v + vec3(0.2, 0.3, 0.8)))), 60.0) * f3; s.glut += s.c * blitz * 5.0; s.c = tusche(s.c, schmutz(i, 0.8) * 0.6); hub(s, i, vec3(0.35, 0.0, 1.0) * cos(t * 6.2831) * 0.26 * f1 + rin.xyz * 0.12 * f1 + gn * 0.18 * f3); s.rau = 0.94; s.fell = 0.18; s.metall = 0.0;
}
void stoffMoos(inout Surf s, in SkinIn i, float gr, float menge) { // legt Moos auf jede Flaeche: Oberseiten und Fugen zuerst. menge 0..1
	vec4 w = wolke(i.p / (gr * 4.0)), z = zelle(i.p / (gr * 0.30)), k = korn(i.p / (gr * 0.08)); float m = stufe(0.0, 0.10, menge * 1.25 - 0.62 + (w.w - 0.5) * 1.1 + i.pn.z * 0.30 - i.kante * 0.25 - z.x * 0.14); if (m <= 0.0) return; Surf o = s; o.c = mix(ton(0x1d2117), ton(0x565c3c), satt((1.0 - z.x) * 1.0 + (k.w - 0.5) * 0.9 - 0.16)) * (0.70 + 0.60 * w.w); o.c = mix(o.c, o.c * vec3(1.7, 1.35, 0.9), stufe(0.86, 0.96, z.z) * 0.5);
	hub(o, i, (k.xyz * 0.5 + korn(i.p / (gr * 0.3)).xyz * 0.55) * feld(i, gr * 0.2)); o.rau = 1.0; o.fell = 0.85; o.klar = 0.15; o.metall = 0.0; o.glut = vec3(0.0); o.schimmer = vec3(0.0); o.ao = s.ao * (0.6 + 0.4 * (1.0 - z.x)); s = stoffMische(s, o, m);
}

// ------------------------------------------------------------------ Handwerk
void stoffMetall(inout Surf s, in SkinIn i, float gr, float alt) { // gr Hammerschlag (0 = glatt gewalzt). s.c Metallfarbe: Himmel hell, Boden dunkel gespiegelt, blanke Kanten, Kratzer, Anlauf in den Fugen
	float h = max(gr, 1e-4), f1 = gr > 0.0 ? feld(i, gr * 0.8) : 0.0; vec4 d = gr > 0.0 ? delle(i.p / h) : vec4(0.0), w = wolke(i.p * 5.0), v = wolke(i.p * 17.0 + 3.0); float k1 = korn(streck(i.p, normalize(vec3(0.7, 0.2, 0.6)), 26.0) * 260.0).w, k2 = korn(streck(i.p, normalize(vec3(-0.3, 0.8, 0.5)), 34.0) * 170.0 + 5.0).w; float kra = (stufe(0.70, 0.82, k1) + stufe(0.74, 0.84, k2)) * feld(i, 0.0022) * (0.25 + 0.75 * alt);
	float ab = abrieb(i, 0.45 + 0.4 * alt), sm = schmutz(i, 0.45 + 0.55 * alt), anlauf = satt(stufe(0.46, 0.66, w.w + (v.w - 0.5) * 0.5) * alt); hub(s, i, d.xyz * 0.40 * f1 * (0.6 + 0.8 * d.w) + korn(i.p * 60.0).xyz * 0.018 * (0.3 + alt) + v.xyz * 0.03 * alt); vec3 R = reflect(-i.v, s.n); float boden = stufe(0.22, -0.30, R.z + (v.w - 0.5) * 0.12);
	s.c *= (0.72 + 0.44 * w.w) * (0.90 + 0.20 * v.w) * (1.0 + (d.w - 0.5) * 0.20 * f1); s.c = mix(s.c, s.c * vec3(0.46, 0.47, 0.54), anlauf * 0.60); s.c *= mix(1.0, 0.42, boden); s.ao *= mix(1.0, 0.45, boden); s.c = mix(s.c, min(s.c * 1.9 + 0.03, vec3(1.0)), satt(ab * 0.80 + kra * 0.35)); s.c = tusche(s.c, sm * 0.85);
	s.metall = 1.0 - 0.75 * sm; s.rau = clamp(0.24 + 0.18 * alt + 0.22 * (w.w - 0.5) + 0.12 * anlauf + 0.35 * sm - 0.12 * ab + kra * 0.10, 0.08, 0.95); s.haut = 0.0;
}
void stoffRost(inout Surf s, in SkinIn i, float gr, float menge) { // frisst sich ueber s: Pusteln, Laufspuren nach unten, abgeplatzte Schalen. gr Groesse der Flecken
	vec4 w = wolke(i.p / (gr * 1.5)), z = zelle(i.p / (gr * 0.16)), l = korn(streck(i.p, vec3(0.0, 0.0, 1.0), 9.0) / (gr * 0.22)), k = korn(i.p / (gr * 0.04)); float m = menge * 1.35 - 0.68 + (w.w - 0.5) * 1.5 + schmutz(i, 1.0) * 0.35 + (l.w - 0.5) * 0.5; float r = stufe(0.0, 0.10, m), tief = stufe(0.10, 0.55, m); if (r <= 0.0) return;
	Surf o = s; vec3 c = mix(ton(0x5a3826), ton(0x885a3a), z.z); c = mix(c, ton(0x2f2220), tief * stufe(0.30, 0.65, w.w)); c = mix(c, ton(0xa87c50), stufe(0.72, 0.9, k.w) * 0.45); o.c = c * (0.72 + 0.56 * (1.0 - z.x)); o.metall = 0.0; o.rau = 0.95; hub(o, i, (richt(z.z) * 0.34 + k.xyz * 0.25) * feld(i, gr * 0.12)); o.c = tusche(o.c, stufe(0.06, 0.0, z.y) * 0.5 * feld(i, gr * 0.1)); o.schimmer = vec3(0.0); s = stoffMische(s, o, r); s.c = mix(s.c, s.c * 0.45, stufe(0.0, 0.05, m) * stufe(0.14, 0.05, m) * 0.7);
}
void stoffLeder(inout Surf s, in SkinIn i, float gr, float alt) { // gr Narbenkorn (Riemen .004, Schildbezug .02): Narben in zwei Groessen, Knickfalten, Kratzer, speckige Kanten
	float f0 = feld(i, gr * 0.35), f1 = feld(i, gr), f2 = feld(i, gr * 2.0); vec4 w = wolke(i.p / (gr * 26.0)), v = wolke(i.p / (gr * 8.0) + 4.0), a = zelleNah(i.p / gr + v.xyz * 0.15, f1), k = korn(i.p / (gr * 0.4)); float nar = stufe(0.16, 0.0, a.y) * f1, fal = max(grat(v.w, 0.022), grat(w.w, 0.010)) * stufe(0.40, 0.60, korn(i.p / (gr * 15.0) + 8.0).w) * f2, kra = stufe(0.74, 0.84, korn(streck(i.p, normalize(vec3(0.5, -0.4, 0.75)), 22.0) / (gr * 0.55)).w) * f0;
	s.c *= (0.70 + 0.52 * w.w) * (0.88 + 0.24 * v.w) * (0.95 + 0.10 * a.z * f1); s.c = warm(s.c, w.w, 0.55); s.c = mix(s.c, vec3(hell(s.c)) * vec3(1.10, 0.98, 0.88), stufe(0.52, 0.72, v.w) * alt * 0.30); float ab = abrieb(i, 0.4 + 0.6 * alt); s.c = mix(s.c, s.c * vec3(1.80, 1.62, 1.42) + 0.012, satt(ab * 0.65 + stufe(0.60, 0.80, w.w) * alt * 0.35 + kra * alt * 0.35));
	s.c = tusche(s.c, satt(nar * 0.16 + fal * 0.60 * (0.35 + alt) + schmutz(i, 0.4 + 0.6 * alt) * 0.85)); hub(s, i, k.xyz * 0.07 * f0 + richt(a.z) * 0.06 * f1 + v.xyz * 0.16 * f2 + w.xyz * 0.12); s.rau = 0.50 + 0.18 * alt - 0.22 * ab + 0.16 * nar + 0.16 * (w.w - 0.5) + 0.10 * fal; s.haut = 0.05; s.metall = 0.0; s.schimmer += s.c * 0.10;
}
void stoffTuch(inout Surf s, in SkinIn i, vec2 uv, float gr, float alt) { // uv in Metern laengs und quer zum Faden, gr Fadenabstand (Leinen .003, Riese .02): Kette und Schuss, ungleiche Faeden, Flusen, blanke Falten
	vec2 q = uv / gr, z = floor(q), t = fract(q) - 0.5; float f1 = feld(i, gr), f2 = feld(i, gr * 7.0); float ueber = mod(z.x + z.y, 2.0), kd = korn(vec3(z.x * 0.37, 3.0, q.y * 0.05)).w, sd = korn(vec3(z.y * 0.37, 9.0, q.x * 0.05)).w; float ho = ueber > 0.5 ? 1.0 - 4.0 * t.x * t.x : 1.0 - 4.0 * t.y * t.y, luft = satt(1.0 - (1.0 - 4.0 * t.x * t.x) - (1.0 - 4.0 * t.y * t.y) * 0.5); vec4 w = wolke(i.p / (gr * 60.0));
	float streif = korn(vec3(q.x * 0.06, q.y * 0.010, 4.0)).w * 0.5 + korn(vec3(q.x * 0.010, q.y * 0.06, 14.0)).w * 0.5; s.c *= (1.0 + (mix(kd, sd, 1.0 - ueber) - 0.5) * 0.42 * f1) * (0.76 + 0.30 * ho * f1 + 0.15 * (1.0 - f1)) * (0.62 + 0.76 * streif * f2 + 0.38 * (1.0 - f2)) * (0.74 + 0.52 * w.w); s.c = warm(s.c, w.w, 0.35);
	s.c = tusche(s.c, satt(luft * 0.45 * f1 + schmutz(i, 0.3 + 0.7 * alt) * 0.7)); s.c = mix(s.c, mix(s.c * 1.35, vec3(hell(s.c)) * 1.25, 0.5), satt(abrieb(i, alt) * 0.8 + stufe(0.60, 0.78, w.w) * alt * 0.45)); vec3 a = normalize(cross(i.pn, vec3(0.21, 0.11, 0.97))), b = cross(i.pn, a); hub(s, i, (ueber > 0.5 ? a * t.x : b * t.y) * 0.8 * f1 + w.xyz * 0.12);
	s.rau = 0.92; s.fell = 0.32 + 0.25 * alt; s.klar = 0.10; s.metall = 0.0; s.schimmer += s.c * 0.10;
}
void stoffSeide(inout Surf s, in SkinIn i, vec2 uv, float gr, float alt) { // wie Tuch, aber glatt: laengs gezogener Glanz, Farbe kippt am Rand (changeant), feine Fadenzuege
	vec2 q = uv / gr; float f1 = feld(i, gr * 2.0), f2 = feld(i, gr * 12.0), z1 = korn(vec3(q.x * 0.5, q.y * 0.012, 2.0)).w, z2 = korn(vec3(q.x * 0.07, q.y * 0.006, 8.0)).w; vec4 w = wolke(i.p / (gr * 90.0)); float nv = satt(dot(i.n, i.v)); s.c *= (0.90 + 0.20 * z1 * f1 + 0.10 * (1.0 - f1)) * (0.62 + 0.76 * z2 * f2 + 0.38 * (1.0 - f2)) * (0.80 + 0.40 * w.w); vec3 kipp = s.c.brg * 0.40 + s.c * 0.80; s.c = mix(s.c, kipp, stufe(0.75, 0.15, nv) * 0.45);
	s.c = tusche(s.c, schmutz(i, 0.25 + 0.6 * alt) * 0.55); vec3 a = normalize(cross(i.pn, vec3(0.21, 0.11, 0.97))); hub(s, i, a * ((z1 - 0.5) * 0.34 * f1 + (z2 - 0.5) * 0.55 * f2) + w.xyz * 0.16); s.rau = 0.34 + 0.25 * alt + 0.10 * z1; s.fell = 0.10; s.klar = 0.30; s.metall = 0.0; s.schimmer += (s.c * 0.7 + 0.05) * (0.45 + 0.55 * z2);
}
void stoffGlasur(inout Surf s, in SkinIn i, float gr, float alt) { // gebrannte Glasur: Farbe laeuft in den Fugen zusammen, bricht an der Kante auf den Scherben durch, feine Haarrisse. gr Maschenweite der Haarrisse
	vec4 w = wolke(i.p / (gr * 5.0)), z = zelle(i.p / gr), k = zelle(i.p / (gr * 0.22)); s.c *= (0.80 + 0.36 * w.w); s.c = mix(s.c, s.c * s.c * 0.8, stufe(0.0, 0.7, -i.kante) * 0.7); float br = stufe(0.36, 0.72, i.kante + (w.w - 0.5) * 0.3); s.c = mix(s.c, mix(ton(0x9a6a44), s.c, 0.25), br * 0.8); s.c = tusche(s.c, stufe(0.022, 0.0, z.y) * alt * 0.8 * feld(i, gr * 0.4)); s.c = mix(s.c, s.c * 0.6, stufe(0.14, 0.05, k.x) * step(0.8, k.z) * 0.7); hub(s, i, w.xyz * 0.05); s.rau = 0.10 + 0.35 * br + 0.08 * alt; s.metall = 0.0; s.klar = 0.15;
}

// ------------------------------------------------------------------ Klares
void stoffKristall(inout Surf s, in SkinIn i, float gr, vec3 kern) { // gr Groesse der Bruchflaechen. kern: Licht aus der Tiefe (0 = keines). Schichten und Schleier in der Tiefe, wenige grosse Bruchflaechen, Lichtsaum an den Graten der Form
	vec3 vr = i.v * i.dreh, q = i.p / gr, ax = normalize(vec3(0.28, 0.17, 0.94)); vec4 z = zelleGenau(streck(q, ax, 2.4) * 0.72); vec3 fa = richt(z.z); float f1 = feld(i, gr * 0.4), f2 = feld(i, gr * 0.12), offen = stufe(0.45, 0.60, z.w), kan = stufe(0.035, 0.0, z.y) * f1 * offen; hub(s, i, (fa - i.pn * dot(fa, i.pn)) * 0.46 * f1 + korn(q * 2.1).xyz * 0.05 * f1); vec3 rb = refract(-vr, normalize(i.pn + fa * 0.22), 0.62); float tief = 0.0, sprung = 0.0, schl = 0.0;
	for (int k = 1; k <= 3; k++) { float t = float(k) * 0.42; vec3 o = q * 0.9 + rb * t; vec4 w = korn(streck(o, ax, 4.0) * 1.1 + float(k) * 3.13), y = zelle(streck(o, ax, 3.0) * 0.55 + float(k) * 5.1); tief += w.w / 3.0; schl += stufe(0.56, 0.78, w.w) * (1.15 - 0.25 * float(k)); float g = satt(dot(richt(y.z), -rb)); sprung += pow(g, 14.0) * stufe(0.50, 0.58, y.z) * 1.6 / float(k); }
	float nv = satt(dot(s.n, i.v)), saum = pow(1.0 - nv, 2.2), innen = satt(tief * 1.5 - 0.42); vec3 c = s.c; s.c = c * mix(0.10, 0.62, innen) * (0.80 + 0.40 * z.z); s.c = mix(s.c, sqrt(c) * 0.55, satt(schl * 0.34 + saum * 0.45)); s.c = warm(s.c, z.w, 0.50); s.c = mix(s.c, sqrt(c) * 0.80, satt(kan * 0.50 + stufe(0.20, 0.65, i.kante) * 0.65));
	s.glut += kern * (0.05 + 0.70 * innen * innen * nv + 0.30 * satt(schl) + 0.55 * satt(sprung) + 0.30 * stufe(0.3, 0.8, i.kante)); s.rau = 0.06 + 0.10 * z.z; s.klar = 0.60; s.haut = 0.0; s.metall = 0.0; s.schimmer += c * (0.5 + 0.5 * cos(vec3(0.0, 2.1, 4.2) + nv * 6.0 + z.z * 6.28)) * 0.24; s.ao *= mix(0.80, 1.0, z.z);
}
void stoffEis(inout Surf s, in SkinIn i, float gr, float alt) { // gr Abstand der Sprungflaechen: blaue Tiefe, weisse Spruenge und Blasen darin, Reif auf Kanten und Oberseiten. alt = Reif
	vec3 vr = i.v * i.dreh, q = i.p / gr; vec4 w = wolke(i.p / (gr * 2.2)); float f1 = feld(i, gr * 0.3), f2 = feld(i, gr * 0.09); hub(s, i, w.xyz * 0.26 + korn(q * 2.3).xyz * 0.12 * f1); vec3 rb = refract(-vr, i.pn, 0.76); float weiss = 0.0, fl = 0.0;
	for (int k = 1; k <= 3; k++) { float t = float(k) * 0.50; vec3 o = q * (0.62 + 0.26 * float(k)) + rb * t + float(k) * 5.7; vec4 y = zelle(o + w.xyz * 0.15); float da = stufe(0.42, 0.50, y.z); weiss += (stufe(0.045, 0.0, y.y) * da * 0.8 * f1 + stufe(0.80, 0.95, y.w) * 0.45 * f2) / float(k); fl += satt(dot(richt(y.z), -rb)) * da / float(k); }
	float nv = satt(dot(s.n, i.v)); s.c = mix(s.c * vec3(0.020, 0.105, 0.21), s.c * vec3(0.30, 0.56, 0.74), satt(pow(1.0 - nv, 1.5) * 0.9 + 0.42 * w.w * w.w + fl * 0.30)); s.c = mix(s.c, vec3(0.46, 0.60, 0.70), satt(weiss) * 0.55); vec4 r = zelle(i.p / (gr * 0.13)), ra = zelle(i.p / (gr * 0.42) + w.xyz * 0.2);
	float reif = stufe(0.0, 0.30, alt * 1.25 - 0.92 + i.pn.z * 0.34 + max(i.kante, 0.0) * 0.55 + (w.w - 0.5) * 1.1 + (0.35 - ra.x) * 0.45 + (r.z - 0.5) * 0.30 * f2); s.c = mix(s.c, vec3(0.50, 0.57, 0.65) * (0.82 + 0.26 * r.z * f2 + 0.13 * (1.0 - f2)), reif * 0.92); hub(s, i, (richt(r.z) * 0.38 * f2 + richt(ra.z) * 0.20 * f1) * reif);
	s.c = tusche(s.c, schmutz(i, 0.3) * 0.35); s.glut += vec3(0.10, 0.32, 0.55) * (0.10 + 0.20 * fl) * (1.0 - reif) * 0.35; s.rau = mix(0.06, 0.74, reif); s.klar = mix(0.60, 0.25, reif); s.haut = 0.20; s.metall = 0.0;
}
void stoffGlas(inout Surf s, in SkinIn i, float dicke) { // dicke 0 duenn .. 1 massiv: bricht Himmel und Boden wie eine Linse, Farbe sammelt sich am Rand, Schlieren, Luftblasen. Duennes Glas laesst zusaetzlich durch (s.a, Punktraster)
	vec4 w = wolke(i.p * 9.0), z = zelle(i.p * 46.0), y = zelle(i.p * 17.0 + 3.0); hub(s, i, w.xyz * 0.07); float nv = satt(dot(s.n, i.v)), blase = stufe(0.16, 0.10, z.x) * step(0.88, z.z) * feld(i, 0.006) + stufe(0.12, 0.09, y.x) * step(0.90, y.z); vec3 rb = refract(-i.v, s.n, 0.66), c = s.c, tr = pow(c, vec3(mix(0.35, 1.5, dicke) * (0.6 + 1.7 * (1.0 - nv)))); rb = normalize(rb - s.n * (0.35 + 0.5 * nv)); // zweite Flaeche der Linse
	vec3 hinten = umsicht(rb, 0.25); s.glut += hinten * tr * (0.80 - 0.25 * dicke) * (1.0 - 0.6 * pow(1.0 - nv, 3.0)) * (0.86 + 0.28 * w.w) * (1.0 - 0.4 * blase); s.c = c * mix(0.05, 0.22, pow(1.0 - nv, 2.0)) + blase * 0.10; s.glut += s.c * 0.0 + tr * uSonneC * (0.42 * pow(satt(dot(rb, uLicht)), 10.0) + 0.16 * pow(satt(0.55 - dot(i.n, uLicht)), 2.0) * stufe(0.2, 0.9, w.w + 0.25)); s.rau = 0.04; s.klar = 0.8; s.metall = 0.0; s.schimmer += vec3(0.05, 0.07, 0.08); s.a *= mix(mix(0.45, 1.0, stufe(0.10, 0.5, dicke)), 1.0, pow(1.0 - nv, 1.6));
}
void stoffPerlmutt(inout Surf s, in SkinIn i, float gr, float alt) { // gr Abstand der Wachstumslinien: Farbe wandert mit dem Blick
	vec4 w = wolke(i.p / (gr * 6.0)); float nv = satt(dot(s.n, i.v)), l = i.p.z / gr + (w.w - 0.5) * 7.0, li = sin(l * 6.2831) * feld(i, gr * 0.6); vec3 far = 0.5 + 0.5 * cos(vec3(0.0, 2.1, 4.2) + nv * 6.5 + w.w * 7.0 + li * 0.35); s.c = mix(s.c, s.c * (0.55 + 0.70 * far), 0.40) * (0.80 + 0.30 * w.w) * (0.95 + 0.05 * li); s.schimmer += far * 0.20 * (1.0 - alt * 0.7); s.c = tusche(s.c, schmutz(i, 0.2 + alt) * 0.6); hub(s, i, w.xyz * 0.08); s.rau = 0.22 + 0.3 * alt; s.haut = 0.5; s.metall = 0.0;
}

// ------------------------------------------------------------------ Heisses, Fliessendes
void stoffGlut(inout Surf s, in SkinIn i, float gr, float hitze) { // gr Schollen der Kruste, hitze 0 kalt .. 1 fast fluessig. Kruste schwimmt auf Glut, Spalten pulsen, Raender gluehen durch
	vec4 w = wolke(i.p / (gr * 2.4) + vec3(0.0, 0.0, i.zeit * 0.02)), a = zelleGenau(i.p / gr + w.xyz * 0.20), b = zelle(i.p / (gr * 0.31) + 2.7), k = korn(i.p / (gr * 0.09)); float f1 = feld(i, gr * 0.35), f2 = feld(i, gr * 0.1); float takt = 0.78 + 0.22 * sin(i.zeit * 1.3 + w.w * 12.0 + i.saat * 6.28) + 0.18 * (korn(i.p / (gr * 1.2) + vec3(0.0, 0.0, -i.zeit * 0.30)).w - 0.5);
	float br = 0.012 + 0.190 * hitze * stufe(0.22, 0.78, w.w * 0.6 + korn(i.p / (gr * 5.5) + 4.0).w * 0.5), sp = stufe(br, br * 0.30, a.y), fein = stufe(0.050 * hitze + 0.010, 0.0, b.y) * step(0.40, b.z + hitze * 0.3) * f2, hof = exp(-max(a.y - br * 0.4, 0.0) * 13.0 / (0.35 + hitze)); float heiss = satt((sp * 0.95 + fein * 0.52 + hof * 0.36 * hitze) * takt * (0.35 + 0.9 * hitze) + hitze * hitze * 0.22 * (w.w - 0.2));
	Surf o = s; o.c = s.c * (0.55 + 0.50 * a.z) * (0.72 + 0.56 * k.w * f2 + 0.28 * (1.0 - f2)); o.c = mix(o.c, vec3(hell(o.c)) * vec3(1.5, 1.45, 1.42) + 0.012, stufe(0.58, 0.82, b.z) * 0.45 * (1.0 - hitze)); o.c = tusche(o.c, stufe(br * 1.8, br * 0.6, a.y) * 0.8); s = o; hub(s, i, (richt(a.z) * 0.30 * f1 + richt(b.z) * 0.24 * f2 + k.xyz * 0.12 * f2) * (1.0 - sp)); s.glut += glutfarbe(heiss); s.ao *= mix(1.0, 0.7, sp); s.rau = mix(0.92, 0.55, sp); s.metall = 0.0; s.haut = 0.0;
}
void stoffAdern(inout Surf s, in SkinIn i, float gr, vec3 farbe, float kraft) { // leuchtende Adern ueber jeder Flaeche: Hauptstraenge, Verzweigung, ein Pulsschlag, der entlanglaeuft. gr Maschenweite
	vec4 w = wolke(i.p / (gr * 1.3)), u = wolke(i.p / (gr * 0.50) + 7.7); float a1 = abs(w.w - 0.5 + (u.w - 0.5) * 0.20), a2 = abs(u.w - 0.5 + (w.w - 0.5) * 0.35); float f1 = feld(i, gr * 0.15); float h1 = stufe(0.020, 0.004, a1), h2 = stufe(0.014, 0.002, a2) * stufe(0.14, 0.02, a1), hof = exp(-a1 * 26.0) * 0.30 + exp(-a2 * 40.0) * 0.10 * stufe(0.14, 0.02, a1); float welle = 0.55 + 0.75 * puls(i.zeit * 0.55 - dot(i.p, vec3(0.0, 0.0, 1.0)) * 0.35 - w.w * 0.8 + i.saat);
	s.c = mix(s.c, s.c * 0.45, satt(h1 + h2) * 0.6 * f1); s.glut += farbe * kraft * welle * ((h1 + h2 * 0.7) * mix(0.55, 1.0, f1) + hof * 0.55);
}
void stoffTinte(inout Surf s, in SkinIn i, float gr, float fluss) { // gr Groesse der Schwaden, fluss 0 still .. 1 wallt: schwarzviolett, nass, Schwaden ziehen in der Tiefe, Oelhaut am Rand, Tropfnasen
	vec3 vr = i.v * i.dreh, q = i.p / gr; float t = i.zeit * (0.05 + 0.25 * fluss); vec4 a = wolke(q * 0.7 + vec3(0.0, 0.0, t)), b = wolke(q * 1.3 + a.xyz * 0.55 - vr * 0.35 + vec3(t * 0.6, 0.0, -t)), c = korn(streck(i.p + vec3(0.0, 0.0, i.zeit * 0.05 * fluss), vec3(0.0, 0.0, 1.0), 4.0) / (gr * 0.35)); float nv = satt(dot(i.n, i.v)); float schw = stufe(0.46, 0.70, b.w), saum = stufe(0.035, 0.0, abs(b.w - 0.52));
	vec3 g = s.c; s.c = g * mix(0.30, 1.25, schw) + g * vec3(0.9, 1.0, 1.5) * saum * 0.7; s.c = tusche(s.c, stufe(0.45, 0.25, b.w) * 0.6); hub(s, i, c.xyz * 0.24 + a.xyz * 0.14); s.schimmer += (0.5 + 0.5 * cos(vec3(0.4, 2.3, 4.4) + nv * 8.0 + a.w * 6.0)) * vec3(0.20, 0.16, 0.34) * (0.4 + 0.6 * pow(1.0 - nv, 2.0)); s.rau = 0.13 + 0.10 * c.w; s.klar = 0.20; s.metall = 0.0; s.haut = 0.0;
}

// ------------------------------------------------------------------ Alte Fellkarten (FurUv in Pelt.h) und Haar mit eigener Karte
float fellBueschel(inout Surf s, in SkinIn i, float x, float h, float saat) { // Haarbueschel auf einer Karte: x -1..1 quer, h 0 Wurzel .. 1 Spitze. Rueckgabe Deckung
	float bend = (korn(vec3(saat * 5.3 + 1.0, h * 1.6, 0.0)).w - 0.5) * 0.9 * h, ln = (x + bend) * 3.4 + saat * 0.37, id = floor(ln), c = abs(ln - id - 0.5) * 2.0, rnd = wuerfel(ivec3(int(id) + 40, int(saat) + 3, 1)).x, L = 0.62 + 0.38 * rnd - 0.16 * abs(x); float fw = fwidth(ln), far = satt(fw * 1.5 - 0.10), lg = (x + bend) * 1.35 + saat * 0.61, ig = floor(lg), cg = abs(lg - ig - 0.5) * 2.0, rg = wuerfel(ivec3(int(ig) + 9, int(saat) + 17, 2)).x, LG = 0.68 + 0.32 * rg - 0.18 * abs(x), far2 = satt(fw * 0.72 - 0.45);
	float str = min(satt((1.0 - h / L) * 1.9 + 0.02) - c, (h - 0.24 * rnd) * 6.0), loc = min(satt((1.0 - h / LG) * 1.6 + 0.06) - cg, (h - 0.20 * rg) * 6.0), keil = min((1.0 - h * h) * 1.05 - abs(x + bend * 0.5), h * 6.0 - abs(x)); float a = satt(0.5 + mix(mix(str, loc, far), keil, far2) * 4.0) * stufe(1.0, 0.86, abs(x)); float haar = korn(vec3((x + bend) * 11.0 + saat * 3.0, h * 1.2, saat)).w;
	s.c *= mix(mix(0.78 + 0.44 * rnd, 0.86 + 0.28 * rg, far), 1.0, far2) * (0.90 + 0.20 * wuerfel(ivec3(int(saat) + 3, 5, 3)).x) * (0.86 + 0.26 * h) * (1.0 - 0.16 * mix(c, cg, far) * (1.0 - far2)) * (0.92 + 0.16 * haar); s.ao *= mix(0.80, 1.0, stufe(0.0, 0.5, h)); s.fell = 1.0; s.haut = 0.16; s.klar = 0.20; s.rau = 0.76; s.metall = 0.0; return a;
}
float federKarte(inout Surf s, in SkinIn i, float x, float h, float saat, float alt) { // eine Feder auf einer Karte: Umriss, Schaft, Aeste, Saum. Rueckgabe Deckung
	float ax = abs(x), wv = min(1.0, sqrt(satt((1.0 - h) * 4.2))) * mix(0.62, 1.0, stufe(0.0, 0.22, h)), ker = stufe(0.80, 0.95, korn(vec3(h * 9.0 + saat * 3.0, step(0.0, x) * 5.0 + saat, 1.0)).w) * (0.25 + 0.3 * alt); float a = satt(0.5 + (wv - ker * stufe(0.35, 0.9, ax) - ax) * 9.0), br = h * 34.0 - ax * 6.0, bf = satt(1.0 - fwidth(br) * 1.2); s.c *= (1.0 + 0.16 * sin(br * 6.2831) * bf) * (0.88 + 0.22 * korn(vec3(h * 6.0, saat * 7.0 + x, 3.0)).w) * (0.95 + 0.10 * sin(br * 1.7 + saat));
	s.c = mix(s.c, s.c * 1.65 + 0.012, stufe(wv - 0.34, wv, ax) * stufe(0.35, 0.9, h) * 0.55); s.c = mix(s.c, s.c * 1.7 + 0.02, stufe(0.09, 0.03, ax) * 0.55 * satt(1.0 - fwidth(x) * 6.0)); s.ao *= mix(0.60, 1.0, stufe(0.0, 0.5, h)); s.rau = 0.60; s.fell = 0.35; s.klar = 0.30; s.haut = 0.10; s.schimmer += s.c * vec3(0.10, 0.15, 0.24); s.metall = 0.0; return a;
}
void haarStrang(inout Surf s, in SkinIn i, float quer, float lang) { // Haarstraehne mit eigener Karte (Mat::Hair): quer 0..1, lang 0..1. Straehnen, Glanzband, dunkle Wurzel
	float a = korn(vec3(quer * 9.0, lang * 1.4, 2.0)).w, b = korn(vec3(quer * 34.0, lang * 2.2, 5.0)).w, band = stufe(0.16, 0.0, abs(lang - 0.34 - (a - 0.5) * 0.16)) + 0.5 * stufe(0.10, 0.0, abs(lang - 0.72 - (a - 0.5) * 0.2)); s.c *= (0.66 + 0.56 * a) * (0.80 + 0.40 * b) * mix(0.70, 1.08, stufe(0.0, 0.25, lang)); s.schimmer += (s.c * 1.6 + 0.02) * band * (0.4 + 0.8 * b); s.rau = 0.44; s.fell = 0.55; s.haut = 0.10; s.klar = 0.15; s.metall = 0.0;
}

// ------------------------------------------------------------------ Voreinstellung je Stoff
void stoffVorbelegen(inout Surf s, in SkinIn i) { // nur Zahlen, keine Struktur
	int m = i.mat; s = surf(); s.c = i.c.rgb; s.n = i.n; s.rau = 0.85; s.ao = i.c.a;
	if (m == 8) { s.metall = 1.0; s.rau = 0.32; } else if (m == 9) { s.metall = 1.0; s.rau = 0.46; } else if (m == 10) { s.ao = 1.0; s.fell = 0.3; s.rau = 0.92; } else if (m == 13) { s.rau = 0.05; s.klar = 1.0; } else if (m == 19) { s.haut = 0.8; s.rau = 0.5; } else if (m == 20) { s.fell = 0.5; s.rau = 0.45; } else if (m == 22 || m == 23) { s.glut = i.c.rgb * 2.2; s.ao = 1.0; } else if (m == 24) s.rau = 0.55; else if (m == 26) s.rau = 0.12; else if (m == 27) { s.rau = 0.24; s.haut = 0.4; } else if (m == 28) { s.rau = 0.10; s.klar = 0.7; s.ao = 1.0; } else if (m == 29) { s.fell = 1.0; s.rau = 0.85; } else if (m == 16 || m == 17) { s.klar = 0.6; s.rau = 0.7; }
}
void stoffFellkarte(inout Surf s, in SkinIn i) { // Mat::Fur mit den Feldern aus FurUv: Bueschel, Unterfell, Horn, Nase, Auge, Feder
	float art = floor((i.uv.x + 2.0) * 0.25), saat = floor((i.uv.y + 2.0) * 0.25), x = i.uv.x - art * 4.0, y = i.uv.y - saat * 4.0, h = y * 0.5 + 0.5; bool licht = saat > 7.5;
	if (art < 0.5) { s.a *= fellBueschel(s, i, x, h, saat); if (licht) { vec3 zug = mix(s.c, s.c.brg, 0.35 + 0.35 * sin(i.zeit * 1.3 - dot(i.wp, vec3(2.0, 2.0, -3.0)))); s.c = zug * 0.8; s.glut += zug * 0.35 * (0.75 + 0.35 * h); s.ao = 1.0; } }
	else if (art < 1.5) { float f1 = korn(vec3(y * 46.0, x * 260.0, 1.0)).w, f2 = korn(vec3(y * 150.0, x * 900.0, 7.0)).w; s.c *= 0.90 + (f1 - 0.5) * 0.42 + (f2 - 0.5) * 0.34; s.fell = 1.0; s.rau = 0.88; }
	else if (art < 2.5) { stoffHorn(s, i, y * 0.05 + dot(i.p, vec3(0.4, 0.2, 0.9)), 0.012, 0.25); }
	else if (art < 3.5) { vec4 z = zelle(i.p * 420.0); s.c = tusche(s.c, stufe(0.14, 0.0, z.y) * 0.45 * feld(i, 0.0024)); hub(s, i, richt(z.z) * 0.12 * feld(i, 0.0024)); s.rau = 0.24; s.haut = 0.2; s.fell = 0.0; s.metall = 0.0; }
	else if (art < 4.5) { stoffAuge(s, i, vec2(x, y), i.c.a < 0.25 ? 0 : i.c.a < 0.6 ? 1 : 2, saat > 0.5 ? 1.4 : 0.0); s.ao = 0.9; s.fell = 0.0; }
	else { s.a *= federKarte(s, i, x, h, saat, 0.2); if (licht) { s.glut += i.c.rgb * i.c.a * (0.35 + 0.65 * h) * (0.45 + 1.1 * stufe(0.30, 0.02, abs(x))); s.ao = 1.0; } else if (saat < 1.5) s.c *= 1.0 - 0.42 * stufe(0.25, 0.65, sin(h * 24.0 + abs(x) * 2.2 + saat) * 0.5 + 0.5) * stufe(0.80, 0.55, h); }
}
#ifndef MAT_FEST
#define MAT_FEST i.mat
#endif
void stoffMat(inout Surf s, in SkinIn i) { // volle Oberflaeche nach dem Stoff des Teils, wenn die Hautdatei nichts Eigenes will
	int m = MAT_FEST; const vec3 hoch = vec3(0.0, 0.0, 1.0);
	if (m == 19) stoffHaut(s, i, 0.006, 0.2); else if (m == 29) stoffFellkarte(s, i); else if (m == 20) haarStrang(s, i, i.uv.x, i.uv.y); else if (m == 21) stoffAuge(s, i, i.uv, 0, 0.0);
	else if (m == 0 || m == 1 || m == 5 || m == 4) stoffStein(s, i, 0.16, 0.45); else if (m == 27) stoffMarmor(s, i, 0.22, 0.25); else if (m == 18) stoffRinde(s, i, hoch, 0.05, 0.3); else if (m == 2 || m == 3 || m == 6 || m == 7 || m == 11) stoffHolz(s, i, hoch, 0.012, 0.35);
	else if (m == 8) stoffMetall(s, i, 0.022, 0.35); else if (m == 9) stoffMetall(s, i, 0.016, 0.55); else if (m == 10 || m == 14 || m == 12) stoffTuch(s, i, i.uv, 0.004, 0.25); else if (m == 24) stoffLeder(s, i, 0.004, 0.45); else if (m == 13) stoffGlas(s, i, 0.3); else if (m == 26) stoffGlasur(s, i, 0.03, 0.4);
	else if (m == 28) stoffKristall(s, i, 0.12, s.c * i.c.a * 0.6); else if (m == 22 || m == 23) s.glut *= 0.85 + 0.3 * wolke(i.p * 6.0 + vec3(0.0, 0.0, -i.zeit * 0.4)).w; else if (m == 16 || m == 17) { s.c *= 0.75 + 0.5 * korn(i.p * 12.0).w; }
}
#endif
#endif
