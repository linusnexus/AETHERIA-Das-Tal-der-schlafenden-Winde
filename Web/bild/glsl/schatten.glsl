// Schatten von Sonne und Mond in vier Feldern, Schatten der Wolken, Schatten von bis zu vier Lampen. Werte liefert Web/bild/schatten.js.
//   float schatten(vec3 ort, vec3 n)                    0..1: Anteil des Lichts von Sonne oder Mond, der hier ankommt
//   vec3  schattenlicht(vec3 ort, vec3 n)               dasselbe farbig: gruengolden unter Laub, warm unter Tuch und Papier, blaeulich im Mondschatten. Mit uSonneC malnehmen
//   float lampenSchatten(vec3 lampe, vec3 ort, vec3 n)  1, wenn die Lampe an diesem Ort keinen eigenen Schatten hat
//   Der Schatten ziehender Wolken (wolkenSchatten aus himmel.glsl) steckt in den ersten beiden schon drin
//   float schattenNah(vec3 ort)                         1 im nahen Feld, 0 dahinter: wo Gras nicht mehr wirft, dunkelt der Boden selbst
// n ist die Normale der Flaeche. vec3(0) fuer Laub, Halme, Rauch und alles ohne Flaeche.
// Nur ausserhalb von Verzweigungen rufen (nimmt Ableitungen, um vier Nachbarpunkte zu mitteln).
#include <himmel>
#ifndef SCHATTEN_GLSL
#define SCHATTEN_GLSL
uniform highp sampler2DShadow uSchatten;   // Tiefe aller Felder und Lampen
uniform highp sampler2D uSchBild;          // Uebersicht je 16 x 16 Texel: hoechster Werfer, tiefster Grund, Werfer im Mittel (Meter ueber der Feldmitte), Laub +, Tuch -
uniform mat4 uSchM[4];                     // Welt -> Feld: xy -1..1, z Meter zur Sonne hin
uniform vec4 uSchF[4], uSchT[4], uSchV[4]; // Platz im Atlas; Texel m, 1 / halbe Breite, Tiefe je Meter, Tiefe der Mitte; Wanderung der Sonne je Meter Abstand (xy), Hoehe der Mitte, groesste Weichheit
uniform vec4 uSchS;                        // 1 / Sonnenhoehe, Weichheit je Meter Abstand, frei, Anteil des Lichts (Daemmerung)
uniform vec3 uSchU, uSchLaub, uSchTuch;    // Restlicht im Schatten (nachts blau), Farbe unter Laub, unter Tuch
uniform vec4 uSchL[4], uSchLP[4];          // Lampen: Ort, Reichweite (0 = frei); Ecke des Platzes im Atlas, Seitenlaenge eines Bildes, Anteil

#ifndef SCHATTEN_PROBEN
#define SCHATTEN_PROBEN 8
#endif

// Punkt n einer Spirale mit SCHATTEN_PROBEN * 4 Punkten: vier Nachbarpunkte des Bildes nehmen je ein Viertel davon
vec2 schSpirale(int i, int j) { float n = float(i * 4 + j), a = n * 2.3999632; return vec2(cos(a), sin(a)) * sqrt((n + .5) / float(SCHATTEN_PROBEN * 4)); }

// Feld k: x Licht, y Laubanteil. l Ort im Feld, m Normale im Lichtraum (z zur Sonne), h Hoehe ueber der Feldmitte
vec2 schFeld(int k, vec3 l, vec3 m, float h) {
	vec4 F = uSchF[k], T = uSchT[k], V = uSchV[k]; vec2 b = l.xy * F.xy + F.zw; vec4 g = textureLod(uSchBild, b, 0.);
	if (g.x < h + .03 + T.x * .4) return vec2(1., 0.); if (g.y > h + .08 + T.x) return vec2(0., 0.); // ueber allem oder unter allem: keine Probe noetig
	float t = clamp((g.z - h) * uSchS.x, 0., 160.), R = clamp(t * uSchS.y, T.x * 1.15, T.x * V.w); vec2 v = V.xy * t, s = -m.xy / max(m.z, .12); s *= min(1., 3.5 / max(length(s), 1e-4));
	float z = l.z + T.x * .3 + R * .22, sum = 0.; ivec2 q = ivec2(gl_FragCoord.xy) & 1; int j = q.x + q.y * 2; bool loch = abs(g.w) > .03;
	for (int i = 0; i < SCHATTEN_PROBEN; i++) {
		vec2 o = schSpirale(i, j) * R / T.x; if (loch) { vec2 p = vec2(i & 1, (i >> 1) & 1); o = p + 2. * floor((o - p) * .5 + .5); } // im Lochmuster je vier Proben auf die vier Punkte der Masche
		o = o * T.x + v; sum += textureLod(uSchatten, vec3(b + o * T.y * F.xy, T.w - (z + dot(s, o)) * T.z), 0.);
	}
	return vec2(sum / float(SCHATTEN_PROBEN), g.w);
}
// xy: Licht und Laubanteil aus allen Feldern, Uebergaenge weich
vec2 schSonne(vec3 ort, vec3 n) {
	vec2 c = vec2(0.); float rest = 1.;
	for (int k = 0; k < 4; k++) {
		vec4 T = uSchT[k]; vec3 l = (uSchM[k] * vec4(ort, 1.)).xyz; float e = max(abs(l.x), abs(l.y)), w = smoothstep(.985, k == 3 ? .80 : .88, e + uSchV[k].w * T.x * T.y); if (w <= 0.) continue;
		vec3 m = mat3(uSchM[k]) * n; m.xy /= T.y; float seit = dot(n, n) > .25 ? T.x * (1.1 + 1.2 * length(m.xy)) : 0.; l += vec3(m.xy * T.y, m.z) * seit; // seitlich von der Flaeche weg, bei streifendem Licht mehr
		if (dot(n, n) < .25) { m = vec3(0., 0., 1.); l.z += T.x * 1.5; }
		c += schFeld(k, l, m, ort.z + n.z * seit - uSchV[k].z) * w * rest; rest *= 1. - w; if (rest < .004) break;
	}
	c.x += rest; float a = c.x; // vier Nachbarpunkte mitteln: die Spirale wird rund, ohne Rauschen
	c.x -= dFdx(a) * (float(int(gl_FragCoord.x) & 1) - .5); c.x -= dFdy(a) * (float(int(gl_FragCoord.y) & 1) - .5); c.x = clamp(c.x, 0., 1.); return c;
}
#ifdef HIMMEL
float schWolken(vec3 ort) { return wolkenSchatten(ort); }
#else
float schWolken(vec3 ort) { return 1.; }
#endif
float schattenNah(vec3 ort)                         1 im nahen Feld, 0 dahinter: wo Gras nicht mehr wirft, dunkelt der Boden selbst
// n ist die Normale der Flaeche. vec3(0) fuer Laub, Halme, Rauch und alles ohne Flaeche.
// Nur ausserhalb von Verzweigungen rufen (nimmt Ableitungen, um vier Nachbarpunkte zu mitteln).
#include <himmel>
#ifndef SCHATTEN_GLSL
#define SCHATTEN_GLSL
uniform highp sampler2DShadow uSchatten;   // Tiefe aller Felder und Lampen
uniform highp sampler2D uSchBild;          // Uebersicht je 16 x 16 Texel: hoechster Werfer, tiefster Grund, Werfer im Mittel (Meter ueber der Feldmitte), Laub +, Tuch -
uniform mat4 uSchM[4];                     // Welt -> Feld: xy -1..1, z Meter zur Sonne hin
uniform vec4 uSchF[4], uSchT[4], uSchV[4]; // Platz im Atlas; Texel m, 1 / halbe Breite, Tiefe je Meter, Tiefe der Mitte; Wanderung der Sonne je Meter Abstand (xy), Hoehe der Mitte, groesste Weichheit
uniform vec4 uSchS;                        // 1 / Sonnenhoehe, Weichheit je Meter Abstand, frei, Anteil des Lichts (Daemmerung)
uniform vec3 uSchU, uSchLaub, uSchTuch;    // Restlicht im Schatten (nachts blau), Farbe unter Laub, unter Tuch
uniform vec4 uSchL[4], uSchLP[4];          // Lampen: Ort, Reichweite (0 = frei); Ecke des Platzes im Atlas, Seitenlaenge eines Bildes, Anteil

#ifndef SCHATTEN_PROBEN
#define SCHATTEN_PROBEN 8
#endif

// Punkt n einer Spirale mit SCHATTEN_PROBEN * 4 Punkten: vier Nachbarpunkte des Bildes nehmen je ein Viertel davon
vec2 schSpirale(int i, int j) { float n = float(i * 4 + j), a = n * 2.3999632; return vec2(cos(a), sin(a)) * sqrt((n + .5) / float(SCHATTEN_PROBEN * 4)); }

// Feld k: x Licht, y Laubanteil. l Ort im Feld, m Normale im Lichtraum (z zur Sonne), h Hoehe ueber der Feldmitte
vec2 schFeld(int k, vec3 l, vec3 m, float h) {
	vec4 F = uSchF[k], T = uSchT[k], V = uSchV[k]; vec2 b = l.xy * F.xy + F.zw; vec4 g = textureLod(uSchBild, b, 0.);
	if (g.x < h + .03 + T.x * .4) return vec2(1., 0.); if (g.y > h + .08 + T.x) return vec2(0., 0.); // ueber allem oder unter allem: keine Probe noetig
	float t = clamp((g.z - h) * uSchS.x, 0., 160.), R = clamp(t * uSchS.y, T.x * 1.15, T.x * V.w); vec2 v = V.xy * t, s = -m.xy / max(m.z, .12); s *= min(1., 3.5 / max(length(s), 1e-4));
	float z = l.z + T.x * .3 + R * .22, sum = 0.; ivec2 q = ivec2(gl_FragCoord.xy) & 1; int j = q.x + q.y * 2; bool loch = abs(g.w) > .03;
	for (int i = 0; i < SCHATTEN_PROBEN; i++) {
		vec2 o = schSpirale(i, j) * R / T.x; if (loch) { vec2 p = vec2(i & 1, (i >> 1) & 1); o = p + 2. * floor((o - p) * .5 + .5); } // im Lochmuster je vier Proben auf die vier Punkte der Masche
		o = o * T.x + v; sum += textureLod(uSchatten, vec3(b + o * T.y * F.xy, T.w - (z + dot(s, o)) * T.z), 0.);
	}
	return vec2(sum / float(SCHATTEN_PROBEN), g.w);
}
// xy: Licht und Laubanteil aus allen Feldern, Uebergaenge weich
vec2 schSonne(vec3 ort, vec3 n) {
	vec2 c = vec2(0.); float rest = 1.;
	for (int k = 0; k < 4; k++) {
		vec4 T = uSchT[k]; vec3 l = (uSchM[k] * vec4(ort, 1.)).xyz; float e = max(abs(l.x), abs(l.y)), w = smoothstep(.985, k == 3 ? .80 : .88, e + uSchV[k].w * T.x * T.y); if (w <= 0.) continue;
		vec3 m = mat3(uSchM[k]) * n; m.xy /= T.y; float seit = dot(n, n) > .25 ? T.x * (1.1 + 1.2 * length(m.xy)) : 0.; l += vec3(m.xy * T.y, m.z) * seit; // seitlich von der Flaeche weg, bei streifendem Licht mehr
		if (dot(n, n) < .25) { m = vec3(0., 0., 1.); l.z += T.x * 1.5; }
		c += schFeld(k, l, m, ort.z + n.z * seit - uSchV[k].z) * w * rest; rest *= 1. - w; if (rest < .004) break;
	}
	c.x += rest; float a = c.x; // vier Nachbarpunkte mitteln: die Spirale wird rund, ohne Rauschen
	c.x -= dFdx(a) * (float(int(gl_FragCoord.x) & 1) - .5); c.x -= dFdy(a) * (float(int(gl_FragCoord.y) & 1) - .5); c.x = clamp(c.x, 0., 1.); return c;
}
float wolkenSchatten(vec3 ort) {
	if (uSchWR.z <= 0. || ort.z > uSchW.w) return 1.; vec2 p = (ort.xy + uSchWR.xy * (uSchW.w - ort.z) - uSchW.xy) * uSchW.z + .5; vec2 r = min(p, 1. - p); float in_ = smoothstep(0., .06, min(r.x, r.y));
	p = clamp(p, .004, .996); return 1. - uSchWR.z * textureLod(uSchBild, vec2(p.x * uSchWR.w, 1. - (1. - p.y) * (1. - uSchS.z)), 0.).x * in_;
}
float schattenNah(vec3 ort) { vec3 l = (uSchM[0] * vec4(ort, 1.)).xyz; return smoothstep(.95, .72, max(abs(l.x), abs(l.y))); }
float schatten(vec3 ort, vec3 n) { float s = schSonne(ort, n).x; return mix(dot(uSchU, vec3(.3, .4, .3)), 1., s) * schWolken(ort) * uSchS.w; }
vec3 schattenlicht(vec3 ort, vec3 n) {
	vec2 s = schSonne(ort, n); float g = clamp(abs(s.y) * 1.7, 0., 1.) * smoothstep(1., .45, s.x); vec3 f = mix(vec3(1.), s.y > 0. ? uSchLaub : uSchTuch, g);
	return mix(uSchU, f, s.x) * schWolken(ort) * uSchS.w;
}
// Wuerfelbild einer Lampe: sechs Seiten nebeneinander, 3 x 2
float schLampe(int k, vec3 ort, vec3 n) {
	vec3 d = ort + n * (.02 + .012 * distance(ort, uSchL[k].xyz)) - uSchL[k].xyz, a = abs(d); vec4 P = uSchLP[k]; vec2 p; float w, s;
	if (a.x >= a.y && a.x >= a.z) { w = a.x; p = vec2(d.y, d.z); s = d.x > 0. ? 0. : 1.; } else if (a.y >= a.z) { w = a.y; p = vec2(d.x, d.z); s = d.y > 0. ? 2. : 3.; } else { w = a.z; p = vec2(d.x, d.y); s = d.z > 0. ? 4. : 5.; }
	if (w > uSchL[k].w) return 1.; vec2 g = vec2(1., 2.) * P.z, e = P.xy + (vec2(mod(s, 3.), floor(s / 3.)) + .5) * g; float r = uSchL[k].w, t, sum = 0.; { float v = w * .985 - .01; t = r * (v - .03) / (v * (r - .03)); } // Tiefe wie im Bild mit 90 Grad, nah .03 und fern r
	p /= w; ivec2 q = ivec2(gl_FragCoord.xy) & 1; int j = q.x + q.y * 2; float R = .010 + .012 * min(w / r, 1.) * 2.; for (int i = 0; i < 4; i++) { float b = float(i * 4 + j) * 2.3999632, l = sqrt((float(i * 4 + j) + .5) / 16.); vec2 o = clamp(p + vec2(cos(b), sin(b)) * l * R, -.985, .985); sum += textureLod(uSchatten, vec3(e + o * .5 * g, t), 0.); }
	return mix(1., sum * .25, P.w);
}
float lampenSchatten(vec3 lampe, vec3 ort, vec3 n) { for (int k = 0; k < 4; k++) if (uSchL[k].w > 0. && dot(lampe - uSchL[k].xyz, lampe - uSchL[k].xyz) < .01) return schLampe(k, ort, n); return 1.; }
#endif
