// Der gemalte Himmel in voller Schaerfe. Mit H_WEICH fuer die Tafel: ohne Scheiben, Sterne und Feines.
#include <nebel>
#include <wolken>
#include <quellen>
uniform sampler2D uWolkeA, uWolkeB;
uniform vec3 uWHell, uWMitte, uWDunkel, uWSaum;   // Toene der Wolken: Licht, Halbton, Schatten, Silberrand
uniform vec4 uHMond;                              // Richtung, Staerke
uniform vec4 uHNacht;                             // Sterne, Polarlicht, Uhr, Bildpunkt in Bogenmass
uniform vec4 uHFeder;                             // Federwolken: Deckung, Zug x, Zug y, Mischung der beiden Karten
uniform vec4 uHBlitz, uHBlitz2;                   // Richtung und Helle; Saat, Entfernung 0..1, Wetterleuchten, Regen in der Ferne
uniform vec4 uHSchein;                            // Scheibe der Sonne: Helle, Halbmesser; Ferne Berge: Deckung, Augenhoehe
uniform vec3 uHBerg, uHBergLicht;
uniform vec4 uHRiss;                              // Loch in der Sonne: Halbmesser in Sonnen; Naht, Knopf (0..1)
uniform vec4 uHMeer;                              // Wolkenmeer unter dem Horizont: Hoehe, Deckung

vec4 wolkenstoff(vec3 d) { // vier Proben im halben Kartenpunkt: gleicht den Versatz in karte() aus, sonst zerfallen duenne Schichten in Laub
	vec2 q = kartenOrt(d), e = .5 / vec2(textureSize(uWolkeA, 0)); vec4 a = vec4(0.), b = a; for (int i = 0; i < 4; i++) { vec2 z = q + vec2((i & 1) * 2 - 1, (i & 2) - 1) * e; a += textureLod(uWolkeA, z, 0.); b += textureLod(uWolkeB, z, 0.); } return mix(a, b, uHFeder.w) * .25;
}
float winkel(vec3 a, vec3 b) { return 2. * asin(clamp(length(a - b) * .5, 0., 1.)); }

// Haufenwolken: die Karte gibt die Form, der Pinsel die Kante und drei Toene
vec4 haufen(vec3 d, vec3 grund) {
	if (d.z < -.03) return vec4(0.); vec2 e = d.xy / (max(d.z, 0.) + .42);
	vec4 m = textureLod(uMuster, e * 1.35 + uHFeder.yz * .5, 0.), f = textureLod(uMuster, e * 4.1 - uHFeder.yz * .3, 0.);
	vec3 dd = normalize(d + vec3(m.r - .5, m.g - .5, (f.r - .5) * .8) * .016); vec4 k = wolkenstoff(dd); if (k.a < .01) return vec4(0.);
	float tupf = (m.b * .6 + f.b * .4 - .42), saum = 4. * k.a * (1. - k.a), A = hstufe(.20, .52, k.a + tupf * .55 * saum), s = max(dot(d, uHSonne), 0.), ferne = k.b * k.b;
	float L = k.r + tupf * .34 + (f.a - .5) * .10 + (k.g - .45) * .16;                                        // Quellen als Tupfer, dazu der Zug des Pinsels
	float t1 = hstufe(.17, .33, L), t2 = hstufe(.44, .62, L), t3 = hstufe(.70, .90, L);
	vec3 c = mix(uWDunkel * (.80 + .34 * k.g + .55 * tupf + .16 * (f.a - .5)), uWMitte, t1); c = mix(c, uWHell * .90, t2); c = mix(c, uWHell * 1.10, t3); c *= .955 + .09 * f.a;
	c += uWSaum * (pow(s, 5.) * .35 + pow(s, 26.) * 1.5) * (1. - hstufe(.30, .98, k.a)) * (.4 + .6 * L);     // Silberrand vor der Sonne
	c = mix(c, grund, clamp(ferne * .78 * (1. - .35 * t3) * hstufe(.62, .0, d.z), 0., .88));                            // Luft davor
	return vec4(c, A * hstufe(-.028, .012, d.z));
}
// Geschlossene Decke bei schlechtem Wetter: schwere weiche Wuelste, tief haengende Fetzen davor, am Horizont hell und verregnet
float wulst(vec2 p, vec2 z, out float fein) { vec4 g = textureLod(uMuster, p * .055 + z * .5, 2.), m = textureLod(uMuster, p * .15 + (g.rg - .5) * .16 + z, 1.), f = textureLod(uMuster, p * .41 + (m.rg - .5) * .12 + z * 1.6, 1.); fein = f.b * .6 + f.r * .4; return g.r * .46 + m.r * .34 + m.b * .10 + f.r * .10; }
vec3 decke(vec3 d) {
	vec2 p = d.xy / (max(d.z, 0.) + .13), z = uHFeder.yz * 1.4; float f, f2, h = wulst(p, z, f), q = wulst(p + uHLicht.xy * .22, z, f2) - h, fern = hstufe(.30, .0, d.z);
	float L = (h - .5) * 1.9 - q * 3.4 + (f - .42) * .34; vec3 c = mix(uWDunkel * (.92 + .5 * f), uWMitte, hstufe(-.34, .10, L)); c = mix(c, uWHell * .92, hstufe(.16, .52, L) * .85);
	float fetzen = hstufe(.60, .76, textureLod(uMuster, p * .23 + z * 2.6 + .3, 1.).r * .7 + f * .3); c = mix(c, uWDunkel * (.80 + .3 * f), fetzen * .55 * hstufe(.02, .16, d.z)); return mix(c, verlauf(vec3(d.xy, max(d.z, .02))), fern * .72);
}
// Federwolken: wenige breite Pinselzuege, nur ihr Rand franst in Haare aus
float federn(vec3 d) {
	if (d.z < .01 || uHFeder.x < .01) return 0.; vec2 p = d.xy / (d.z + .24); vec2 a = vec2(dot(p, vec2(.86, .51)), dot(p, vec2(-.51, .86)));
	vec4 g = textureLod(uMuster, a * vec2(.040, .055) + uHFeder.yz * .06, 2.); a.y += (g.r - .5) * .95;                            // sanfte Boegen, nie gefaltet
	float leib = textureLod(uMuster, a * vec2(.060, .190) + uHFeder.yz * .08 + .17, 1.).r, breit = textureLod(uMuster, a * vec2(.13, .52) + uHFeder.yz * .10 + .61, 1.).g, haar = textureLod(uMuster, a * vec2(.050, .16) + uHFeder.yz * .12 + .4, 1.).a;
	float v = leib * .62 + breit * .38, ab = .60 - .18 * uHFeder.x, kern = hstufe(ab, ab + .36, v + (haar - .5) * .34 * hstufe(ab + .34, ab, v)); return kern * (.80 + .20 * haar) * hstufe(.03, .26, d.z);   // innen satt und ruhig, nur am Ende trocknet der Pinsel aus
}

#ifndef H_WEICH
float grat(float x, float n) { // Gratlinie eines Hochgebirges, x 0..1 rundum: spitze Rippen, die kommen und gehen
	float h = 0., a = .56, f = 3. + n; for (int i = 0; i < 4; i++) { float r = 1. - abs(textureLod(uMuster, vec2(x * f, .137 * n + .23 * float(i) + .06), 0.).r * 2. - 1.) * 1.55; h += max(r, 0.) * max(r, 0.) * a; f = floor(f * 2.6) + 1.; a *= .43; }
	return h * (.34 + .72 * hstufe(.36, .66, textureLod(uMuster, vec2(x * 2., .41 + n * .19), 1.).g));
}
// Bergketten weit draussen: drei Lagen, jede blasser, am Fuss loesen sie sich im Dunst
vec4 fernberge(vec3 d, float luftig) {
	if (uHSchein.z < .01 || d.z > .16 || d.z < -.03) return vec4(0.); float x = atan(d.y, d.x) / (2. * PI) + .5, w = d.z; vec4 o = vec4(0.); vec2 quer = vec2(-d.y, d.x); float zug = clamp(dot(quer, uHSonne.xy) * 2.4, -1., 1.);
	for (int i = 2; i >= 0; i--) {
		float n = float(i), D = 5200. + 5200. * n, ab = .006 * n - .012 - uHSchein.w / D, mass = .062 + .012 * n, xn = x + n * .137, hoch = mass * grat(xn, n) + ab, k = hstufe(-1.2, 1.2, (hoch - w) / uHNacht.w); if (k <= 0.) continue;
		float tief = clamp((hoch - w) / mass, 0., 1.); vec4 m = textureLod(uMuster, vec2(x * 11. + n * .3, w * 5.), 0.); float xs = xn + (m.g - .5) * .010 * tief, e = .0011, dx = grat(xs + e, n) - grat(xs - e, n);
		float strich = textureLod(uMuster, vec2(w * 9. + x * 31. * sign(dx), x * 9. - w * 3. * sign(dx)), 0.).a - .5, hang = hstufe(-.05, .06, dx * zug + strich * .07 + .012 - tief * .02);                     // jede Rippe hat eine Sonnenseite und eine Schattenseite
		vec3 c = mix(uHBerg, uHBergLicht, hang * (.55 + .45 * abs(zug))); float firn = hstufe(.30, .20, tief + (m.r - .5) * .42 + strich * .2) * hstufe(.022, .040, hoch - ab); c = mix(c, uHBergLicht * (.75 + .85 * hang) + uHBerg * .9, firn * .85);
		float fern = .30 + .21 * n; c = mix(c, verlauf(normalize(vec3(d.xy, .02))), clamp(fern + hstufe(.020, -.006, w - ab - .012) * .62 + luftig, 0., 1.)); o = mix(o, vec4(c, 1.), k * uHSchein.z);
	}
	return o;
}

vec3 sternenlicht(vec3 d, float N, float dicht, float px) {
	vec2 q = kartenOrt(d) * N, c = floor(q); uint h = hMisch(uint(int(c.x)) * 0x9E3779B1u + uint(int(c.y)) * 0x85EBCA77u + uint(int(N))); float a = float(h & 1023u) / 1023., b = float((h >> 10u) & 1023u) / 1023., e = float((h >> 20u) & 1023u) / 1023.; if (a > dicht) return vec3(0.);
	vec3 s = kartenRichtung((c + .22 + .56 * vec2(b, e)) / N); float g = pow(fract(a * 71.3 + e * 3.7), 13.), w = length(d - s) / px, r = .60 + .75 * g; float I = exp(-w * w / (r * r)) * (.10 + 2.6 * g) + g * g * .10 * exp(-w * .55);
	I *= .72 + .28 * sin(uHNacht.z * (1.3 + 3. * b) + e * 40.) * (1.3 - d.z); return mix(mix(vec3(1., .80, .60), vec3(1.), hstufe(0., .4, b)), vec3(.66, .80, 1.15), hstufe(.55, 1., b)) * I;
}
vec3 nachthimmel(vec3 d, float px) {
	vec3 T = normalize(vec3(.42, .78, .46)), B = normalize(cross(T, vec3(.8, -.45, .4))), N = cross(B, T); float y = dot(d, B) + .02, x = atan(dot(d, N), dot(d, T)) / PI;
	vec4 m = textureLod(uMuster, vec2(x * 1.0, y * .72 + .3), 0.), f = textureLod(uMuster, vec2(x * 3.0 + .2, y * 2.3), 0.); float band = exp(-hsq((y + (m.g - .5) * .10) / .17)), wolk = hstufe(.32, .80, m.r * .55 + f.r * .45), kluft = hstufe(.44, .66, f.g * .5 + m.g * .5) * exp(-hsq((y - .012) / .055));
	vec3 c = mix(vec3(.10, .13, .30), vec3(.38, .30, .36), exp(-hsq(y / .07))) * band * wolk * (1. - .82 * kluft) * .30;                                                     // Milchstrasse mit dunklen Rissen
	c += sternenlicht(d, 74., .52, px) + sternenlicht(d, 173., .40 + .5 * band * wolk, px * .8) * .34; return c * uHNacht.x * hstufe(-.01, .22, d.z);
}
// Nordlicht: stehende Vorhaenge, unten scharf und gruen, oben violett verwehend
vec3 nordlicht(vec3 d, float ruck) {
	if (uHNacht.y < .01 || d.z < .03) return vec3(0.); vec3 o = vec3(0.); float t = uHNacht.z; const int N = 22;
	for (int i = 0; i < N; i++) {
		float k = (float(i) + ruck) / float(N), z = 1. + 1.55 * k * k; vec2 p = d.xy / (d.z + .10) * z * .5; p.y += t * .0022;
		vec2 w = textureLod(uMuster, p * .085 + t * .0009, 0.).rg - .5; float zug = p.x * .26 + p.y * .10 + w.x * .95 + w.y * .22; float v = abs(fract(zug * 1.15 + .25) - .5) * 2.;
		float saum = pow(clamp(1. - v * 1.9, 0., 1.), 3.), falte = textureLod(uMuster, vec2(p.x * .55 + w.y * 2.4, .37 + t * .004) , 0.).r, faden = textureLod(uMuster, vec2(p.x * 2.6 + w.x * 6., .7 + t * .011), 0.).r;
		vec3 farbe = mix(vec3(.10, .95, .55), vec3(.16, .55, .85), hstufe(.05, .45, k)); farbe = mix(farbe, vec3(.62, .22, .85), hstufe(.35, 1., k));
		o += farbe * saum * (.25 + 1.5 * hstufe(.35, .8, falte) * (.45 + .9 * faden)) * exp(-k * 2.6) * hstufe(0., .05, k + .02);
	}
	return o * (3.4 / float(N)) * uHNacht.y * hstufe(.04, .30, d.z);
}
vec3 mondbild(vec3 d, vec3 c, float decke) {
	float w = winkel(d, uHMond.xyz), R = .034; if (uHMond.w < .004) return c;
	c += vec3(.42, .54, .80) * uHMond.w * (exp(-w * w * 260.) * .34 + .030 / (1. + w * w * 90.)) * (1. - .7 * decke);
	if (w > R * 1.05) return c; vec3 a = normalize(cross(uHMond.xyz, vec3(.2, .1, 1.))), b = cross(uHMond.xyz, a); vec2 q = vec2(dot(d, a), dot(d, b)) / R; float r2 = dot(q, q), z = sqrt(max(1. - r2, 0.));
	vec4 m = textureLod(uMuster, q * .16 + .42, 0.), n = textureLod(uMuster, q * .55 + .2, 0.); float meer = hstufe(.46, .60, m.r * .75 + n.r * .25), krat = hstufe(.62, .80, n.b); vec3 o = mix(vec3(.96, .94, .86), vec3(.56, .62, .74), meer * .78) * (.80 + .24 * n.r + .16 * krat) * (.62 + .38 * z);
	return mix(c, o * 1.9 * uHMond.w, hstufe(1.0, .955, sqrt(r2)) * (1. - decke));
}
// Was die Geschichte dem Himmel antut: ein Loch in der Sonne, dahinter Nacht. Spaeter ist es mit rotem Faden vernaeht oder mit einem Knopf verschlossen. q: Bogenmass um die Sonne, rechts und oben
vec3 rissbild(vec2 q, vec3 c, float R, float phi, float frei) {
	float r = length(q) / R, px = uHNacht.w / R, k = uHRiss.x;
	if (k > .01 && r < 1.4) { // derselbe Umriss wie am Tuch im Dorf (Saga/Bau.cpp), ein paar Faeden haengen hinein
		float a = phi * 2. * PI; k *= 1. + .10 * sin(a * 7.) + .07 * sin(a * 13. + 1.) + .04 * sin(a * 23. + 2.);
		vec2 z = q / R * 5.2, e = floor(z); uint h = hMisch(uint(int(e.x) + 64) * 0x9E3779B1u + uint(int(e.y) + 64) * 0x85EBCA77u); vec2 o = .25 + .5 * vec2(float(h & 1023u), float((h >> 10u) & 1023u)) / 1023.; float g = float((h >> 20u) & 1023u) / 1023., st = length(fract(z) - o) / max(px * 5.2 * .8, .07);
		vec3 nacht = vec3(.008, .012, .034) + vec3(.80, .88, 1.1) * exp(-st * st) * (.25 + 1.5 * g * g) * step(.35, g); float zu = hstufe(k + px * .8, k - px * .8, r), fx = fract(q.x / (uHRiss.x * R) * 3.5 + .3) - .5, fi = floor(q.x / (uHRiss.x * R) * 3.5 + .3), fl = fract(sin(fi * 12.9898) * 43758.5453);
		zu *= 1. - .85 * hstufe(.10 + px * 2., .05, abs(fx + .10 * sin(q.y / R * 9. + fl * 6.))) * hstufe(.02, .05, q.y / R - uHRiss.x * (.15 + .7 * fl)); c = mix(c, nacht, zu * frei);
	}
	if (uHRiss.y > .003 && abs(q.x) < .40 && abs(q.y) < .10) { // die Naht laeuft quer ueber den Himmel, mitten durch die Sonne, und verliert sich
		float s = .0175, d = max(.0015, uHNacht.w * .9), y = q.y - .020 * sin(q.x * 8.) - .06 * q.x, i = floor(q.x / s), a = fract(sin(i * 12.9898) * 43758.5453), x = (fract(q.x / s) - .5) * s, l = .0085 * (.75 + .5 * a);
		float faden = hstufe(d * 1.5, d * .5, abs(y)) * .6, stich = hstufe(d * 1.9, d * .8, abs(x - y * (.25 + .3 * a))) * hstufe(l, l - d, abs(y)), weg = hstufe(.40, .06, abs(q.x)); c = mix(c, vec3(.92, .17, .07) * (.75 + .5 * a), min(1., max(faden, stich) * 1.2) * weg * uHRiss.y * frei);
	}
	if (uHRiss.z > .003 && r < 1.) { // vier Loecher, ein Kreuz aus rotem Faden, rundum bleibt ein Rand Sonne
		float A = hstufe(.70 + px, .70 - px, r) * uHRiss.z * frei; vec4 m = textureLod(uMuster, vec2(q.x, q.y * .2) / R * .5 + .3, 0.); vec3 holz = vec3(.60, .33, .15) * (.62 + .5 * m.r) * (1. - .40 * hstufe(.09, .03, abs(r - .56))) * (1. + .35 * hstufe(.60, .68, r));
		vec2 p = abs(q / R); holz = mix(holz, vec3(3.2, 2.5, 1.5), hstufe(.085 + px * .5, .085 - px * .5, length(p - .19))); holz = mix(holz, vec3(.85, .13, .06), hstufe(.045 + px * .5, .045 - px * .4, abs(p.x - p.y) * .7071) * hstufe(.20, .18, max(p.x, p.y))); c = mix(c, holz, A);
	}
	return c;
}
// Sonne, dazu Mond davor, Kranz und Perle bei der Finsternis
vec3 sonnenbild(vec3 d, vec3 c, float decke) {
	float F = uHArt.z, w = winkel(d, uHSonne), R = uHSchein.y; if (uHSchein.x < .003) return c; vec3 a = normalize(cross(uHSonne, vec3(0., 0., 1.))), b = cross(a, uHSonne); vec2 q = vec2(dot(d, a), dot(d, b)); float phi = atan(q.y, q.x) / (2. * PI);
	vec4 s = textureLod(uMuster, vec2(phi * 3., .21 + uHNacht.z * .0010), 0.); vec3 glut = mix(vec3(1., .93, .80), uHGlut, uHArt.x * .7); float frei = 1. - decke;
	c += glut * uHSchein.x * frei * (1. - F) * (1. - .60 * uHRiss.x) * (.42 * exp(-w * 17.) + .16 * exp(-w * 6.) * (.55 + .9 * s.r) ); float rad = w / R;
	if (F > .004) { // der Mond schiebt sich von rechts oben vor die Scheibe: erst fehlt nur ein Stueck Sonne, schwarz steht er erst vor dem Kranz
		vec2 m = q - vec2(.93, .36) * R * 2.75 * (1. - hstufe(0., 1., F)); float rm = length(m) / (R * 1.012), voll = hstufe(.93, .999, F), pm = atan(m.y, m.x) / (2. * PI);
		float strahl = textureLod(uMuster, vec2(pm * 2., .43), 0.).r * .6 + textureLod(uMuster, vec2(pm * 7., .66 + uHNacht.z * .0006), 0.).r * .4, lang = .30 + 2.6 * pow(strahl, 3.2);
		float kranz = exp(-max(rm - 1., 0.) / lang * 1.7) * (.35 + 1.1 * strahl) * hstufe(.97, 1.03, rm); c += vec3(.72, .84, 1.12) * kranz * voll * .85 * frei; c += vec3(1.25, .42, .46) * exp(-hsq((rm - 1.02) / .028)) * voll * hstufe(.52, .72, textureLod(uMuster, vec2(pm * 9., .12), 0.).r) * 1.3; // Kranz, Protuberanzen
		float sch = hstufe(1.02, .97, rad) * hstufe(.985, 1.015, rm); c = mix(c, vec3(.010, .012, .024), hstufe(1.01, .985, rm) * frei * voll); c += vec3(6.5, 5.2, 3.6) * sch * frei * (1. - .25 * F);
		vec2 pe = vec2(-.93, -.36) * R; float dia = exp(-hsq((F - .955) / .030)); float wp = length(q - pe) / R; c += vec3(1.6, 1.5, 1.35) * dia * frei * (exp(-wp * 5.) * 4. + .10 / (.02 + abs(q.x - pe.x) / R * 7.) * exp(-wp * 2.2) * .5); return c;      // Perle
	}
	float sch = hstufe(1.06, .94, rad); c = mix(c, mix(vec3(1., .96, .86), glut, .45 * uHArt.x) * (3.2 + 4.8 * hstufe(1., .3, rad)) * min(uHSchein.x, 1.2) * (1. - .62 * hstufe(0., .30, uHRiss.x + uHRiss.y)), sch * frei);   // blendet weniger, sonst ueberstrahlt der Lichthof das Loch
	if (uHRiss.x + uHRiss.y + uHRiss.z > .001 && w < .42) c = rissbild(q, c, R, phi, frei); return c;
}
// Blitz: verzweigter Strang zwischen Wolke und Horizont, daneben leuchtet das Gewoelk von innen
vec3 blitzbild(vec3 d, vec3 c, float decke, float tupf) {
	if (uHBlitz.w < .004 && uHBlitz2.z < .004) return c; float w = winkel(d, uHBlitz.xyz); vec3 l = vec3(.78, .84, 1.25);
	c += l * uHBlitz.w * (exp(-w * w * 9.) * (.18 + 1.35 * decke * (.35 + .9 * tupf)) + .05); if (uHBlitz2.z > .004) { float n = textureLod(uMuster, d.xy * .6 + uHBlitz2.x, 0.).r; c += l * uHBlitz2.z * decke * hstufe(.52, .75, n) * hstufe(.5, .05, d.z) * .7; }
	vec2 a = normalize(uHBlitz.xy), q = vec2(dot(d.xy, vec2(-a.y, a.x)), d.z); if (dot(d.xy, a) < 0. || q.y < -.02) return c; float oben = mix(.42, .15, uHBlitz2.y), sa = uHBlitz2.x, gl = 0.;
	for (int i = 0; i < 5; i++) { float n = float(i), y0 = i == 0 ? oben : oben * (.92 - .17 * n), y1 = i == 0 ? -.01 : y0 - oben * (.28 + .09 * fract(sa * 7.3 + n * .37)); if (q.y > y0 || q.y < y1) continue;
		#define ZACK(y) ((textureLod(uMuster, vec2(sa * .61, (y) * 1.1 / oben * .42), 0.).r - .5) * .55 + (textureLod(uMuster, vec2(sa * .37 + .2, (y) * 2.1 / oben * .42), 0.).g - .5) * .16) * oben * .9
		float x = ZACK(q.y); if (i > 0) x += (y0 - q.y) * (mod(n, 2.) < .5 ? 1. : -1.) * (.45 + .5 * fract(sa * 3.1 + n * .61)) + (textureLod(uMuster, vec2(sa + n * .19, q.y * 1.6), 0.).r - .5) * .05 * hstufe(y0, y0 - .03, q.y);
		float b = abs(q.x - x), dick = (i == 0 ? 1. : .5) * mix(.0021, .0011, uHBlitz2.y); gl += (exp(-hsq(b / max(dick, uHNacht.w * .7))) * 3.4 + .10 * exp(-b * 130.)) * (i == 0 ? 1. : .55 * hstufe(y1, mix(y1, y0, .5), q.y)); }
	return c + l * gl * min(uHBlitz.w, 1.5) * 1.6;
}
#endif

// Ringplanet ueber Elysara: Baender, Schattenseite, Ring mit Luecke, Schatten des Rings auf der Kugel
vec3 ringplanet(vec3 d, vec3 c, float nacht) {
	vec3 P = normalize(vec3(.50, .62, .42)), Tn = normalize(vec3(-.62, .50, .16)); Tn = normalize(Tn - P * dot(Tn, P)); vec3 Bn = cross(P, Tn); if (dot(d, P) < .7) return c; vec2 q = vec2(dot(d, Tn), dot(d, Bn)) / .160; float r = length(q), da = mix(.55, .96, nacht); vec3 l = normalize(vec3(-.62, .30, -.72));
	float e = length(q * vec2(1., 4.2)); vec4 m = textureLod(uMuster, vec2(e * .55, .31), 0.); float ring = hstufe(1.34, 1.40, e) * hstufe(2.28, 2.18, e) * (.35 + .75 * hstufe(.35, .62, m.r)) * hstufe(.022, .045, abs(e - 1.80)), wurf = hstufe(.90, 1.02, length(q - l.xy * dot(q, l.xy) / dot(l.xy, l.xy))) + step(0., dot(q, -l.xy) * -1.); ring *= .22 + .78 * clamp(wurf, 0., 1.);
	if (r < 1.02) { vec3 n = vec3(q, -sqrt(max(1. - r * r, 0.))); float lit = hstufe(-.18, .62, dot(n, l)), y = q.y * 1.02 + .10 * q.x * q.x; vec4 b = textureLod(uMuster, vec2(q.x * .10 + .2, y * .50 + (textureLod(uMuster, q * .35, 0.).g - .5) * .06), 0.), f = textureLod(uMuster, vec2(q.x * .30, y * 1.6), 0.);
		vec3 o = mix(vec3(.60, .42, .58), vec3(1.02, .84, .68), hstufe(.36, .64, b.r * .7 + f.a * .3)); o = mix(o, vec3(1.02, .95, .86), hstufe(.58, .74, f.r) * .5); o *= .13 + 1.05 * lit; float rs = length((q + l.xy * .20) * vec2(1., 4.2)); o *= 1. - .42 * hstufe(1.36, 1.42, rs) * hstufe(2.26, 2.18, rs) * step(0., q.y + l.y * .2);
		o += vec3(.45, .55, .95) * pow(clamp(1. + n.z, 0., 1.), 3.) * (.10 + .55 * lit); c = mix(c, mix(c, o, .92) + c * .25 * (1. - nacht), da * hstufe(1.0, .982, r)); }
	if (r < 1. && q.y > 0.) ring = 0.; return mix(c, vec3(.98, .90, .82) * mix(1.05, .80, nacht), ring * da * .80);
}
// Umbrael: Dunkel mit Adern aus Licht, oben Kristalle an der Decke, unten rote Glut
vec3 abgrund(vec3 d) {
	if (uAuge.z < -900. || uAuge.x > 425. || uAuge.x < -128. || abs(uAuge.y) > 450.) { // hinter den Portalen hat jeder Ort sein eigenes Dunkel, ohne Violett und Glut
		vec2 p = d.xy / (.35 + abs(d.z)); vec4 a = textureLod(uMuster, p * .17 + .3, 0.), b = textureLod(uMuster, p * .52 + a.rg * .10, 0.); float hoch = clamp(d.z, 0., 1.), rand = hstufe(.62, .02, abs(d.z)), schlier = hstufe(.42, .80, a.r * .55 + b.g * .45);
		if (uAuge.z < -900.) { // die Leere: Schwarz, ferne Knoten, lose Faeden
			vec3 c = mix(vec3(.030, .032, .040), vec3(.005, .006, .010), hstufe(.0, .7, abs(d.z))) * (.7 + .6 * a.r);
#ifndef H_WEICH
			float w = atan(d.y, d.x); for (int i = 0; i < 3; i++) { float k = float(i), n = 9. + 7. * k, x = w * n / 3.14159 + sin(d.z * (2.1 + k) + k * 2.) * .8 + k * .37, z = floor(x), h = float(hMisch(uint(int(z) + 64) * 0x9E3779B1u + uint(i) * 77u) & 1023u) / 1023.; float br = .012 + .010 * h, f = hstufe(br, br * .25, abs(fract(x) - .5) * 2.) * step(.45, h); c += mix(vec3(.30, .27, .21), vec3(.34, .24, .10), step(.86, h)) * f * (.35 - .09 * k) * hstufe(.95, .5, abs(d.z)) * (.45 + .55 * b.r); }
			vec2 q = d.xy / (.25 + abs(d.z)) * 30. + (d.z < 0. ? 91. : 0.), z = floor(q); uint h = hMisch(uint(int(z.x)) * 0x9E3779B1u + uint(int(z.y)) * 0x85EBCA77u); float s = float(h & 1023u) / 1023., g = float((h >> 10u) & 1023u) / 1023.; if (s < .10) c += mix(vec3(.75, .80, .95), vec3(1., .82, .55), g) * hstufe(.10 + .06 * g, .0, length(fract(q) - .5)) * hstufe(.10, .4, abs(d.z)) * (.5 + .5 * sin(uHNacht.z * .5 + g * 40.));
#endif
			return c;
		}
		// ---- gerippe: hinter der Haut steht warmes Licht, oben hell, in Adern gebrochen
		if (uAuge.y < -450.) return mix(vec3(.46, .20, .085), vec3(.95, .50, .20), hstufe(-.1, .8, d.z)) * (.45 + .75 * a.r) * mix(1., .45, hstufe(.03, .008, abs(b.g - .5))) * hstufe(-.7, .25, d.z);
		// ---- archiv: staubiges Papierlicht, oben verliert es sich zwischen den Regalen
		if (uAuge.y > 450.) {
			float hell = hstufe(-.10, .16, d.z) * hstufe(.95, .10, d.z); vec3 c = mix(vec3(.020, .019, .022), vec3(.150, .122, .085), hell * (.55 + .7 * a.r)) + vec3(.10, .075, .045) * schlier * rand; // unten und oben dunkel, dazwischen steht der Staub im Lampenlicht
#ifndef H_WEICH
			float w = atan(d.y, d.x), l = max(length(d.xy), .02), e = d.z / l; for (int i = 0; i < 4; i++) { float k = float(i), n = 15. - 3. * k, x = (w + k * .7) * n / 3.14159, z = floor(x), u = fract(x), h = float(hMisch(uint(int(z) + 64) * 0x9E3779B1u + uint(i) * 91u) & 1023u) / 1023., fern = 1. - k / 3.; // ferne Regale, vier Reihen hintereinander: hinten blass im Dunst, vorn dunkel mit Lampen in den Faechern
				float hoch2 = 1.9 - .42 * k + .9 * h, br = .26 + .20 * fract(h * 7.3), da = hstufe(br, br - .010, abs(u - .5)) * hstufe(hoch2, hoch2 - .5, e) * hstufe(-.35, -.05, e), zei = 13. - 2.5 * k, fach = fract(e * zei + h), bt = u * (70. - 15. * k), bz = floor(bt), bh = float(hMisch(uint(int(bz) + int(z) * 97) * 0x85EBCA77u + uint(int(floor(e * zei + h)) + 40)) & 1023u) / 1023.;
				float buch = step(.12, fach) * step(fach, .62 + .30 * bh) * step(.10, fract(bt)), kante = hstufe(.06, .0, br - abs(u - .5)), schein = hstufe(1.1, .0, e) * (.55 + .45 * h); vec3 f = mix(vec3(.022, .018, .016), mix(vec3(.080, .055, .036), vec3(.040, .048, .044), bh) * (.5 + .7 * bh), buch) * (.35 + 1.3 * schein) + vec3(.10, .070, .036) * kante * schein * .5;
				c = mix(c, mix(f, vec3(.130, .106, .074) * (.45 + .75 * schein), .72 * fern), da * (.78 + .20 * (1. - fern))); if (bh > .982 && fach > .2 && fach < .55) c += vec3(.95, .56, .20) * da * hstufe(.5, .05, abs(fract(bt) - .5)) * (.75 + .25 * sin(uHNacht.z * 3. + bh * 900.)) * (1.1 - .6 * fern); }
			for (int i = 0; i < 6; i++) { float k = float(i), az = k * 1.047 + .35 + .06 * sin(uHNacht.z * .11 + k * 2.1), g = 1.25 + .55 * fract(k * .618), qx = sin(w - az), vorn = step(0., cos(w - az)), tief = g - e, breit = .022 + .16 * max(tief, 0.), q2 = (qx + .10 * tief * (fract(k * .37) - .5)) / breit, da = vorn * exp(-3.2 * q2 * q2) * .55 * hstufe(0., .05, tief) * hstufe(g + .35, g - .7, tief); // Lichtkegel: haengende Lampen hoch oben, der Staub darin zieht
				float staub = .55 + .9 * textureLod(uMuster, vec2(w * .8 + k * .3, e * .5 - uHNacht.z * .006), 0.).r; c += vec3(.62, .40, .19) * da * staub * (.55 + .35 * fract(k * .73)) * .62; c += vec3(2.6, 1.8, .95) * vorn * hstufe(.030, .006, length(vec2(qx, (e - g) * .55))); c = mix(c, vec3(.010, .016, .013), vorn * hstufe(.060, .052, length(vec2(qx, max(e - g - .02, -.0) * 1.1))) * step(g + .012, e)); c = mix(c, vec3(.03, .024, .018), vorn * hstufe(.0035, .0015, abs(qx)) * step(g + .05, e) * .8); }
			for (int i = 0; i < 2; i++) { float k = float(i); vec2 q = vec2(w * (7. + 5. * k) + uHNacht.z * (.05 + .03 * k), e * (6. + 4. * k) - uHNacht.z * .04), z = floor(q); uint h = hMisch(uint(int(z.x) + 99) * 0x9E3779B1u + uint(int(z.y) + 99) * 0x85EBCA77u + uint(i)); float s = float(h & 1023u) / 1023., t = float((h >> 10u) & 1023u) * .00614 + uHNacht.z * (.4 + s); vec2 r = fract(q) - .5; r = mat2(cos(t), -sin(t), sin(t), cos(t)) * r; if (s < .22) c = mix(c, vec3(.42, .35, .25) * (.45 + .55 * sin(t * 1.7)), hstufe(.09, .07, abs(r.x)) * hstufe(.12, .10, abs(r.y) / max(abs(sin(t * 1.7)), .15)) * .6 * hstufe(1.6, .4, abs(e))); } // ziehende Blaetter
			c *= mix(1., .25, hstufe(1.6, 5., e)); // senkrecht darueber verliert es sich
#endif
			return c;
		}
		// ----
		if (uAuge.x > 0.) return mix(vec3(.030, .085, .125), vec3(.006, .018, .036), hstufe(.0, .75, abs(d.z))) * (.7 + .7 * a.r) + vec3(.030, .110, .125) * schlier * rand + vec3(.02, .05, .07) * hstufe(.3, 1., hoch); // Kristallabgrund: tiefes Blaugruen
		return mix(vec3(.120, .092, .062), vec3(.030, .027, .026), hstufe(.0, .7, abs(d.z))) * (.7 + .7 * a.r) + vec3(.10, .065, .030) * schlier * rand; // Vergessene Stadt: Staub im letzten Licht
	}
	vec2 p = d.xy / (.35 + abs(d.z)); vec4 a = textureLod(uMuster, p * .21 + .1, 0.), b = textureLod(uMuster, p * .66 + a.rg * .12, 0.); vec3 c = mix(vec3(.048, .046, .125), vec3(.011, .010, .034), clamp(abs(d.z) * 1.3, 0., 1.));
	c *= .70 + .75 * hstufe(.35, .75, a.r * .6 + b.r * .4); c += vec3(.075, .010, .024) * hstufe(.10, -.60, d.z) * (.6 + .8 * a.g); c += vec3(.10, .055, .24) * hstufe(.57, .80, a.g * .5 + b.r * .5) * hstufe(.75, .05, abs(d.z)) * .7;
#ifndef H_WEICH
	if (d.z > .05) { float ader = hstufe(.030, .004, abs(b.g - .5)) * hstufe(.50, .72, a.r); c += vec3(.20, .15, .55) * ader * hstufe(.10, .5, d.z) * .55; vec2 q = d.xy / (.25 + d.z) * 34., z = floor(q); uint h = hMisch(uint(int(z.x)) * 0x9E3779B1u + uint(int(z.y)) * 0x85EBCA77u); float s = float(h & 1023u) / 1023., g = float((h >> 10u) & 1023u) / 1023.;
		if (s < .055) { vec2 k = abs(fract(q) - .5); float w = k.x * 1.9 + k.y; c += mix(vec3(.62, .36, 1.), vec3(.30, .80, .95), g * g) * (hstufe(.20, .03, w) * 1.1 + .10 * hstufe(.5, .0, w)) * hstufe(.22, .6, d.z) * (.55 + .45 * sin(uHNacht.z * .6 + g * 40.)); } }
#endif
	return c;
}

// ---- mond: ueber dem Mondgarten haengt die ganze Insel als Erde. Schwarzer Himmel, viele Sterne, kein Blau
vec3 mondhimmel(vec3 d) {
	vec3 c = mix(vec3(.030, .036, .054), vec3(.005, .007, .014), hstufe(.0, .55, abs(d.z)));
#ifndef H_WEICH
	if (d.z > -.05) c += nachthimmel(d, uHNacht.w) * .8 / max(uHNacht.x, .25);
#endif
	vec3 P = normalize(vec3(.76, .27, .59)), T = normalize(cross(vec3(0., 0., 1.), P)), B = cross(P, T); float w = winkel(d, P); const float R = .285;
	c += vec3(.10, .22, .46) * (.55 * exp(-max(w - R, 0.) * 26.) + .16 * exp(-max(w - R, 0.) * 6.)); if (w > R * 1.02) return c;
	vec2 q = vec2(dot(d, T), dot(d, B)) / sin(R); float r = length(q), z = sqrt(max(1. - r * r, 0.)), dreh = uHNacht.z * .0016; vec3 l = normalize(vec3(-.58, .46, .52)); float licht = dot(vec3(q, z), l), tag = hstufe(-.12, .55, licht);
	vec2 k = q * (1. + .32 * (1. - z)) / .82; vec4 g = textureLod(uMuster, k * .31 + .13, 0.), f = textureLod(uMuster, k * .92 + .41, 0.), h = textureLod(uMuster, k * 2.7 + .07, 0.);   // Karte der Insel: Mitte das Tal, ringsum acht Laender
	float a = atan(k.y, k.x) + (g.g - .5) * .9, e = length(k), kueste = e + (g.r - .5) * .42 + (f.r - .5) * .22 + (h.r - .5) * .07 - .70, land = hstufe(.012, -.012, kueste);
	vec3 meer = mix(vec3(.020, .085, .175), vec3(.05, .30, .36), hstufe(.16, .0, kueste)) * (.8 + .4 * f.g); meer += vec3(.85, .92, 1.) * pow(max(dot(reflect(-l, vec3(q, z)), vec3(0., 0., 1.)), 0.), 26.) * .55 * (1. - land);
	float n = mod(a / 6.28318 * 8. + 8.5, 8.); int i = int(n); vec3 L = i == 0 ? vec3(.17, .13, .12) : i == 1 ? vec3(.24, .42, .40) : i == 2 ? vec3(.78, .84, .92) : i == 3 ? vec3(.10, .25, .20) : i == 4 ? vec3(.20, .38, .30) : i == 5 ? vec3(.40, .46, .16) : i == 6 ? vec3(.10, .20, .07) : vec3(.62, .46, .22); // Asche, Glas, Frost, Nebel, Kueste, Gras, Dorn, Uhren
	L = mix(L, vec3(.20, .36, .13), hstufe(.40, .24, e + (f.g - .5) * .2)); L = mix(L, vec3(.05, .20, .30), hstufe(.055, .03, length(k - vec2(.07, .03)) + (h.r - .5) * .04)); float berg = f.b * .6 + h.b * .4, dx = textureLod(uMuster, (k + vec2(.03, -.024)) * .92 + .41, 0.).b * .6 + textureLod(uMuster, (k + vec2(.012, -.01)) * 2.7 + .07, 0.).b * .4 - berg;
	L *= .62 + .62 * h.g; L *= clamp(1. + dx * 5., .35, 1.8); L = mix(L, vec3(.92, .95, 1.), hstufe(.60, .72, berg) * hstufe(.25, .5, e) * .9); if (i == 0) L += vec3(1.3, .36, .06) * hstufe(.70, .80, h.r) * hstufe(.42, .55, e) * .6;
	vec3 o = mix(meer, L, land); vec2 kw = k * .52 + vec2(dreh, .3 * dreh); vec4 wa = textureLod(uMuster, kw + (g.rg - .5) * .20, 0.), wb = textureLod(uMuster, kw * 3.1 + wa.rg * .25, 0.); float wolke = hstufe(.50, .70, wa.r * .62 + wb.r * .38), ws = hstufe(.50, .70, textureLod(uMuster, kw + vec2(.014, -.011) + (g.rg - .5) * .20, 0.).r * .62 + wb.r * .38);
	o *= 1. - .45 * ws * (1. - wolke); o = mix(o, vec3(.92, .95, 1.) * (.72 + .40 * wb.g), wolke * .88); o *= .012 + 1.18 * tag; o += vec3(1., .62, .25) * hstufe(.74, .80, h.g) * land * hstufe(.12, -.10, licht) * (1. - wolke) * .55; // Lichter der Doerfer auf der Nachtseite
	float gold = 0.; if (uHRiss.x > .01) { // das Loch im Himmel, von der anderen Seite: der Himmel ist Tuch, die Zipfel stehen nach aussen, durch die Luecke faellt das Licht des Tals ins Dunkel
		vec2 u = (k - vec2(.10, .12)) * vec2(1., 1.45); float lr = .23 * uHRiss.x, aw = atan(u.y, u.x), rr = length(u) / lr; vec4 m = textureLod(uMuster, vec2(cos(aw), sin(aw)) * .19 + .37, 0.), st = textureLod(uMuster, k * 9., 0.); float zk = fract(aw * 2.2281692 + m.b), saum = .70 + .55 * (m.r - .5) + .26 * abs(zk - .5) * 2., aus = saum + .34 + .5 * m.g * (1. - abs(zk - .5) * 1.6);
		float innen = hstufe(saum + .05, saum - .05, rr), lappen = hstufe(aus + .05, aus - .05, rr) * (1. - innen), falte = .5 + .5 * sin(aw * 28. + 6. * m.g + rr * 3.); o *= 1. - .62 * hstufe(aus + .75, aus, rr) * (1. - lappen) * (1. - innen); // Schatten der Zipfel auf den Wolken
		vec3 tuch = mix(vec3(.16, .26, .56), vec3(.030, .048, .125), hstufe(saum, aus, rr)) * (.45 + .85 * falte) + vec3(1., .74, .36) * .9 * hstufe(saum + .16, saum, rr); tuch += vec3(.8, .88, 1.) * hstufe(.80, .88, st.b) * .8; o = mix(o, tuch, lappen);
		vec3 tal = L * 1.5 + vec3(1.05, .74, .34) * (.35 + .9 * hstufe(.9, .1, rr)); tal = mix(tal, vec3(.10, .13, .26), hstufe(.10, .03, abs(fract(aw * 3.5014087 + m.r * 2.) - .5)) * hstufe(saum - .55 * m.b, saum, rr) * .9); o = mix(o, tal, innen); gold = exp(-rr * .85) * uHRiss.x; }
	if (uHRiss.y + uHRiss.z > .003) { vec2 u = k - vec2(.10, .12); u = vec2(u.x + .3 * u.y, u.y - .3 * u.x); float y = u.y - .016 * sin(u.x * 21.), in1 = hstufe(.27, .22, abs(u.x)), fx = abs(fract(u.x * 24.) - .5) / 24.; o *= 1. - .5 * in1 * hstufe(.05, .0, abs(y)); o = mix(o, vec3(.86, .15, .06), max(hstufe(.009, .005, abs(y)), hstufe(.0085, .004, abs(fx - .35 * abs(y))) * hstufe(.042, .034, abs(y))) * in1 * min(1., uHRiss.y + uHRiss.z)); } // vernaeht: von hier sieht man die Rueckseite der Stiche
	o += vec3(.20, .46, .95) * pow(1. - z, 2.6) * (.10 + 1.0 * tag); o = mix(o, vec3(.95, .55, .30) * .5, hstufe(.16, .0, abs(licht - .02)) * pow(1. - z, 1.2) * .5); o += vec3(1., .70, .32) * gold * .34; return mix(c, o, hstufe(1.006, .992, w / R));
}
// ----
// Wolkenmeer bis zum Horizont, hinter dem Netz
vec3 weite(vec3 d, vec3 c) {
	if (uHMeer.y < .01 || d.z > -.0004) return c; float h0 = uAuge.z - uHMeer.x; if (h0 < 4.) return c; float t = min(h0 / -d.z, 60000.), l = clamp(log2(max(t, 1.) * .0032), 0., 6.), h; vec3 p = quellengang(uAuge + d * t, d, l, h);
	return mix(c, nebelNur(quellenton(p.xy, h, vec2(0.), d, t, l, uWHell, uWMitte, uWDunkel, uWSaum), p), uHMeer.y);
}

vec3 himmelsbild(vec3 d, vec2 px) {
	if (uAuge.z > 640. && uAuge.y < -700.) return mondhimmel(d); // mond
	float himmel = uNWelt.y, tiefe = uNWelt.z; if (tiefe > .999) return abgrund(d);
	vec3 grund = verlauf(d), c = grund; float nacht = clamp(uHNacht.x, 0., 1.);
#ifndef H_WEICH
	if (uHNacht.x > .01 && d.z > -.02) c += nachthimmel(d, uHNacht.w) * (1. - .92 * uWZug.z * uWZug.z);
	c += nordlicht(d, raster(px));
#endif
	if (himmel > .003) c = mix(c, ringplanet(d, c, nacht), himmel);
	c = weite(d, c); float f = federn(d), zu = hstufe(.55, .92, uWZug.z); vec4 w = haufen(d, grund); if (zu > .003 && d.z > -.03) w = mix(w, vec4(decke(d), hstufe(-.028, .012, d.z)), zu);
#ifndef H_WEICH
	float decke = clamp(w.a + f * .45, 0., 1.); c = mondbild(d, c, decke); c = sonnenbild(d, c, decke);
#endif
	float s = max(dot(d, uHSonne), 0.); c = mix(c, uWHell * .86 + uWSaum * pow(s, 8.) * .5, f * .72 * (1. - .5 * uHArt.z)); c = mix(c, w.rgb, w.a);
	if (uHBlitz2.w > .01) { float x = atan(d.y, d.x) / (2. * PI); vec4 v = textureLod(uMuster, vec2(x * 7. + d.z * .25, .4), 1.), r = textureLod(uMuster, vec2(d.z * .5 + uHNacht.z * .02, x * 9.), 0.); c = mix(c, uWDunkel * 1.05, uHBlitz2.w * hstufe(.44, .70, v.r) * hstufe(.30, .04, d.z) * (.45 + .3 * r.a)); } // Regenschleier unter fernen Wolken
#ifndef H_WEICH
	vec4 b = fernberge(d, uWZug.z * uWZug.z * .30); b.a *= hstufe(-.0165, .001, d.z); c = mix(c, b.rgb, b.a); c = blitzbild(d, c, w.a * (1. - b.a), w.a > .01 ? textureLod(uMuster, d.xy * 1.9, 0.).b : 0.); if (uNBogen.x > .002) c += regenbogen(-dot(d, uHSonne)) * uNBogen.x * hstufe(-.06, .02, d.z) * hstufe(.75, .30, d.z);
#endif
	if (uNWelt.x > .001) c = mix(c, uNBodenC, uNWelt.x); return tiefe > .001 ? mix(c, abgrund(d), tiefe) : c;
}
