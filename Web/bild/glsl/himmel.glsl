// Himmel zum Nachschlagen, fuer jeden Stoff: Verlauf ohne Wolken (Nebel), Himmelstafel (Spiegelung), Wolkenschatten.
// Die Farben rechnet himmel.js je Bild aus Tageszeit, Wetter und Stimmung des Gebiets, hier wird nur gemischt.
#ifndef HIMMEL
#define HIMMEL
#include <rauschen>
uniform vec3 uHZenit, uHSaum, uHBand, uHGlut, uHGegen, uHBoden, uHHof;
uniform vec3 uHSonne;              // wahre Sonne, auch unter dem Horizont
uniform vec4 uHArt;                // Abendroete, Exponent des Verlaufs, Finsternis, Helle des Bodens
uniform sampler2D uMuster;         // kachelbar: r weiches Rauschen, g zweites, b Quellen (Zellen), a Pinsel laengs x
uniform vec4 uWZug;                // Zug der Wolken in Metern xy, Bedeckung, Staerke des Wolkenschattens
uniform vec3 uHLicht;              // Richtung zu Sonne oder Mond, wie das Licht im Land
uniform sampler2D uHimmelTafel;
uniform vec3 uHOben, uHUnten;      // Streulicht von oben und von unten
float hsq(float x) { return x * x; }
float hstufe(float a, float b, float x) { float t = clamp((x - a) / (b - a), 0., 1.); return t * t * (3. - 2. * t); } // a > b erlaubt

// Farbe der Luft in Richtung d, ohne Wolken, Scheibe und Sterne
vec3 verlauf(vec3 d) {
	float h = max(d.z, 0.), s = dot(d, uHSonne), g = .5 + .5 * s, rot = uHArt.x;
	vec3 saum = mix(uHSaum, uHGlut, rot * (.10 + .90 * g * g * g * g)), c = mix(saum, uHZenit, pow(h, uHArt.y));
	c = mix(c, uHBand, rot * exp(-hsq((h - .17) / .13)) * (.20 + .55 * g * g));                                    // Pfirsich bis Rosa ueber der Glut
	float v = hstufe(.55, .02, g); c = mix(c, uHGegen, rot * v * exp(-hsq((h - .155) / .075)) * .75); c = mix(c, uHGegen * vec3(.52, .62, .92), rot * v * hstufe(.10, .0, h) * .55); // gegenueber: Venusguertel, darunter der Schatten der Erde
	c += uHHof * (pow(max(s, 0.), 6.) * .10 + pow(max(s, 0.), 40.) * .34) * (1. - .7 * h);
	return mix(c, uHBoden, hstufe(.01, -.30, d.z) * uHArt.w);
}

// Ganze Kugel, achteckig gefaltet
vec2 tafelOrt(vec3 d) { d /= abs(d.x) + abs(d.y) + abs(d.z); vec2 p = d.z >= 0. ? d.xy : (1. - abs(d.yx)) * vec2(d.x >= 0. ? 1. : -1., d.y >= 0. ? 1. : -1.); return p * .5 + .5; }
vec3 tafelRichtung(vec2 q) { q = q * 2. - 1.; vec3 d = vec3(q, 1. - abs(q.x) - abs(q.y)); if (d.z < 0.) d.xy = (1. - abs(d.yx)) * vec2(d.x >= 0. ? 1. : -1., d.y >= 0. ? 1. : -1.); return normalize(d); }
vec3 himmelWeich(vec3 d, float rau) { return textureLod(uHimmelTafel, tafelOrt(d), rau * 6.).rgb; } // mit Wolken, ohne Scheiben und Sterne. rau 0 glatt .. 1 matt

vec3 himmelslicht(float oben) { return mix(uHUnten, uHOben, oben * .5 + .5); } // Streulicht nach Neigung, -1..1
// 1 in der Sonne, darunter im Schatten ziehender Wolken. Gehoert auf das direkte Licht
float wolkenSchatten(vec3 ort) {
	if (uWZug.w < .01) return 1.;
	vec2 q = ort.xy + uHLicht.xy / max(uHLicht.z, .25) * (900. - ort.z) + uWZug.xy; float w = textureLod(uMuster, q / 2900., 1.).r * .72 + textureLod(uMuster, q / 830. + .37, 0.).b * .28;
	return 1. - uWZug.w * hstufe(.60 - uWZug.z * .30, .74 - uWZug.z * .22, w);
}
#endif
