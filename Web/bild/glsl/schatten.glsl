// Schatten von Sonne und Mond in vier Feldern, Schatten von bis zu vier Lampen. Werte liefert Web/bild/schatten.js.
//   float schatten(vec3 ort, vec3 n)                    0..1: Anteil des Lichts von Sonne oder Mond, der hier ankommt
//   vec3  schattenlicht(vec3 ort, vec3 n)               dasselbe farbig: gruengolden unter Laub, warm unter Tuch und Papier, blaeulich im Mondschatten. Mit uSonneC malnehmen
//   float lampenSchatten(vec3 lampe, vec3 ort, vec3 n)  1, wenn die Lampe an diesem Ort keinen eigenen Schatten hat
//   float schattenNah(vec3 ort)                         1 im nahen Feld, 0 dahinter: wo Gras nicht mehr wirft, dunkelt der Boden selbst
// Der Schatten ziehender Wolken kommt aus himmel.glsl (wolkenSchatten) und steckt hier nicht drin; beleuchte() in licht.glsl nimmt beides mal.
// n ist die Normale der Flaeche. vec3(0) fuer Laub, Halme, Rauch und alles ohne Flaeche.
// Nur ausserhalb von Verzweigungen rufen (nimmt Ableitungen, um vier Nachbarpunkte zu mitteln).
#include <viererfeld>
uniform highp sampler2DShadow uSchatten;   // Tiefe aller Felder und Lampen
// Im Eckenshader nie textureLod auf eine Schattenkarte: Direct3D (Chrome und Edge unter Windows) macht daraus SampleCmp, und das braucht Ableitungen, die es dort nicht gibt.
// Der erste Zug scheitert dann mit X4532, und der ganze Grafikprozess stuerzt ab. texture() wird dort zu SampleCmpLevelZero. Im Farbshader bleibt textureLod: mit LevelZero uebersetzt Direct3D zehnmal so lange.
uniform highp sampler2D uSchBild;          // Uebersicht je 16 x 16 Texel: hoechster Werfer, tiefster Grund, Werfer im Mittel (Meter ueber der Feldmitte), Laub +, Tuch -
uniform highp sampler2D uSchFein;          // je 4 x 4 Texel: Hoehe der oberen Lage mal Anteil, Anteil
uniform mat4 uSchM[4];                     // Welt -> Feld: xy -1..1 (das Raster liegt auf dem Boden fest, siehe raster() in schatten.js), z Meter zur Sonne hin
uniform mat3 uSchN[4];                     // Zeilen: Welt je Rastermeter in x und y, Richtung zur Sonne. Mal n: Neigung der Flaeche im Feld
uniform vec4 uSchK[4];                     // xyz: Kreis quer zur Sonne -> Ellipse im Raster; w: Saum am Rand des Feldes
uniform vec4 uSchF[4], uSchT[4], uSchV[4]; // Platz im Atlas; Texel m, 1 / halbe Breite, Tiefe je Meter, Tiefe der Mitte; Wanderung der Sonne je Meter Abstand (xy), Hoehe der Mitte, groesste Weichheit in Texeln
uniform vec4 uSchS;                        // 1 / Sonnenhoehe, Weichheit je Meter Abstand, Proben im nahen Feld, Anteil des Lichts (Daemmerung)
uniform vec3 uSchU, uSchLaub, uSchTuch;    // Restlicht im Schatten (nachts blau), Farbe unter Laub, unter Tuch
uniform vec4 uSchL[4], uSchLP[4];          // Lampen: Ort, Reichweite (0 = frei); Ecke des Platzes im Atlas, Seitenlaenge eines Bildes, Anteil

// Punkt i von n im Einheitskreis fuer Nachbarpunkt j (0..3). Jeder Satz deckt den Kreis fuer sich gut, alle vier zusammen fast fehlerfrei (Winkel und Versatz ausgerechnet)
vec2 schSpirale(int i, int j, float n) { float a = float(i) * 2.3999632 + float(j) * 1.7; return vec2(cos(a), sin(a)) * sqrt((float(i) + .3125 + .125 * float(j)) / n); }

vec2 schRund(vec4 K, vec2 o) { return vec2(K.x * o.x + K.y * o.y, K.y * o.x + K.z * o.y); }

#ifdef ECKEN
// Je Ecke (Funken, Effektformen) reicht eine Abfrage mit vier Proben: kein Halbschatten, keine Nachbarpunkte, schnell uebersetzt
vec2 schSonne(vec3 ort, vec3 n) {
	for (int k = 0; k < min(4, uViel); k++) {
		vec4 F = uSchF[k], T = uSchT[k]; vec3 l = (uSchM[k] * vec4(ort, 1.)).xyz; float tief = T.w - (l.z + T.x * 2.) * T.z; if (max(abs(l.x), abs(l.y)) + uSchK[k].w > .97 || tief > 1.) continue;
		vec2 b = l.xy * F.xy + F.zw, o = T.y * F.xy * 1.2; vec4 g = textureLod(uSchBild, b, 0.); if (g.x < ort.z - uSchV[k].z + .03 + T.x * .4) return vec2(1., 0.);
		return vec2((texture(uSchatten, vec3(b + o, tief)) + texture(uSchatten, vec3(b - o, tief)) + texture(uSchatten, vec3(b.x + o.x, b.y - o.y, tief)) + texture(uSchatten, vec3(b.x - o.x, b.y + o.y, tief))) * .25, g.w);
	}
	return vec2(1., 0.);
}
#else
// Feld k: x Licht, y Laubanteil, z Weichheit in Metern. l Ort im Feld, m Normale im Feld (uSchN mal n), h Hoehe ueber der Feldmitte
vec3 schFeld(int k, vec3 l, vec3 m, float h, vec2 wind, int j) {
	vec4 F = uSchF[k], T = uSchT[k], V = uSchV[k], K = uSchK[k]; vec2 b = l.xy * F.xy + F.zw; vec4 g = textureLod(uSchBild, b, 0.);
	if (g.x < h + .03 + T.x * .4) return vec3(1., 0., 0.); if (g.y > h + .08 + T.x) return vec3(0.); // ueber allem oder unter allem: keine Probe noetig
	float t = clamp((g.z - h) * uSchS.x, 0., 160.); vec2 s = -m.xy / max(m.z, .12); s *= min(1., 3.5 / max(length(s), 1e-4));
	if (uSchS.z > 10.) { // wer wirft hier wirklich? Im groessten moeglichen Halbschatten zaehlt nur, was ueber der Flaeche liegt: ein Zaun neben einem Haus bleibt scharf
		float W = clamp((g.x - h) * uSchS.x * uSchS.y, T.x * 3., T.x * max(V.w, 6.)); vec2 a = m.z > .9999 ? vec2(0.) : s * uSchN[k][2].z + uSchN[k][2].xy, S = vec2(0.); // a: Welthoehe der Flaeche je Rastermeter
		for (int i = 0; i < 8; i++) { vec2 o = schRund(K, schSpirale(i, 1, 8.)) * W, f = textureLod(uSchFein, b + (o + V.xy * t) * T.y * F.xy, 0.).xy; float u = dot(a, o); S += vec2(f.x - u * f.y, f.y) * smoothstep(0., .08, f.x / max(f.y, 1e-3) - h - u - T.x * 1.5); }
		t = mix(t, clamp((S.x / max(S.y, 1e-3) - h) * uSchS.x, 0., 160.), smoothstep(0., .8, S.y));
	}
	float R = clamp(t * uSchS.y, T.x * 1.15, T.x * V.w); vec2 v = V.xy * t + wind * min(abs(g.w) * 4., 1.) * smoothstep(.4, 3., t);
	float z = l.z + T.x * .1 + R * .2, n = k < 2 ? uSchS.z : 4. + step(12., uSchS.z) * 4., sum = 0.; bool loch = abs(g.w) > .03;
	for (int i = 0; i < int(n); i++) {
		vec2 o = schRund(K, schSpirale(i, j, n)) * R / T.x; if (loch) { vec2 p = vec2(i & 1, (i >> 1) & 1); o = p + 2. * floor((o - p) * .5 + .5); } // im Lochmuster je vier Proben auf die vier Punkte der Masche
		o = o * T.x + v; sum += textureLod(uSchatten, vec3(b + o * T.y * F.xy, T.w - (z + dot(s, o)) * T.z), 0.);
	}
	return vec3(min(sum * 1.04 / n, 1.), g.w, R); // der knappe Vorhalt laesst die Flaeche im Mittel um vier Hundertstel dunkeln, das kommt hier zurueck
}
// x Licht, y Laubanteil aus allen Feldern, Uebergaenge weich
vec2 schSonne(vec3 ort, vec3 n) {
	vec3 c = vec3(0.); vec2 q = viererPlatz(); int j = uSchQ.x > 1.5 ? 1 : int(q.x + q.y * 2. + .5); float rest = 1.; vec3 wind = vec3(uWind.xy, 0.) * (uWind.z * (sin(uZeit * 1.9 + ort.x * .35 + ort.y * .3) * .055 + sin(uZeit * 4.3 + ort.x * 1.1) * .022)); // Laub steht in den Karten still und wiegt sich erst hier, im Takt von AeWindOffset
	for (int k = 0; k < min(4, uViel); k++) {
		vec4 T = uSchT[k]; vec3 l = (uSchM[k] * vec4(ort, 1.)).xyz; float e = max(abs(l.x), abs(l.y)), w = smoothstep(.985, k == 3 ? .80 : .88, e + uSchK[k].w) * smoothstep(1., .98, T.w - l.z * T.z); if (w <= 0.) continue;
		vec3 m = uSchN[k] * n; bool flach = dot(n, n) > .25; float seit = flach ? T.x * (k < 2 ? .4 : .2) + T.x * .75 * length(m.xy) : 0.; l += mat3(uSchM[k]) * n * seit; // seitlich von der Flaeche weg, bei streifendem Licht mehr. So knapp wie moeglich: was hier dazukommt, fehlt den Schatten in der Ferne an Laenge
		if (!flach) { m = vec3(0., 0., 1.); l.z += T.x * 1.5; }
		c += schFeld(k, l, m, ort.z + n.z * seit - uSchV[k].z, k < 2 ? (mat3(uSchM[k]) * wind).xy / T.y : vec2(0.), j) * (w * rest); rest *= 1. - w; if (rest < .004) break;
	}
	c.x += rest; float px = sqrt(length(dFdx(ort)) * length(dFdy(ort))), mittel = viererMittel(c.x, q); // vier Nachbarpunkte zusammen: die Spirale wird rund, ohne Rauschen. Wo die Kante schmaler ist als der Bildpunkt, bleibt jeder fuer sich und sie damit scharf
	return vec2(clamp(mix(c.x, mittel, smoothstep(.8, 2.5, c.z / max(px, 1e-5))), 0., 1.), c.y);
}
#endif
float schattenNah(vec3 ort) { vec3 l = (uSchM[0] * vec4(ort, 1.)).xyz; return smoothstep(.95, .72, max(abs(l.x), abs(l.y))); }
float schatten(vec3 ort, vec3 n) { float s = schSonne(ort, n).x; return mix(dot(uSchU, vec3(.3, .4, .3)), 1., s) * uSchS.w; }
vec3 schattenlicht(vec3 ort, vec3 n) {
	vec2 s = schSonne(ort, n); float g = clamp(abs(s.y) * 1.7, 0., 1.) * smoothstep(1., .45, s.x); vec3 f = mix(vec3(1.), s.y > 0. ? uSchLaub : uSchTuch, g);
	return mix(uSchU, f, s.x) * uSchS.w;
}
// Wuerfel einer Lampe: sechs Bilder, drei nebeneinander, zwei uebereinander
float schLampe(int k, vec3 ort, vec3 n) {
	vec4 L = uSchL[k], P = uSchLP[k]; vec3 d = ort + n * (.02 + .012 * distance(ort, L.xyz)) - L.xyz, a = abs(d); vec2 p; float w, s;
	if (a.x >= a.y && a.x >= a.z) { w = a.x; p = d.yz; s = d.x > 0. ? 0. : 1.; } else if (a.y >= a.z) { w = a.y; p = d.xz; s = d.y > 0. ? 2. : 3.; } else { w = a.z; p = d.xy; s = d.z > 0. ? 4. : 5.; }
	if (w > L.w) return 1.; p /= w; vec2 g = vec2(1., 2.) * P.z, e = P.xy + (vec2(mod(s, 3.), floor(s / 3.)) + .5) * g; float N = .05 + .018 * L.w, v = max(w * .985 - .01, N + .001), t = L.w * (v - N) / (v * (L.w - N)), sum = 0.; // Tiefe wie im Bild mit 90 Grad; N wie nahL in schatten.js
	float R = .010 + .024 * min(w / L.w, 1.); // erst vier Proben am Rand; nur wo sie sich nicht einig sind, liegt eine Kante
#ifdef ECKEN
#define SCH_PROBE(v) texture(uSchatten, vec3(e + clamp(p + (v) * R, -.985, .985) * .5 * g, t))
#else
#define SCH_PROBE(v) textureLod(uSchatten, vec3(e + clamp(p + (v) * R, -.985, .985) * .5 * g, t), 0.)
#endif
	sum = SCH_PROBE(vec2(.85, .35)) + SCH_PROBE(vec2(-.35, .85)) + SCH_PROBE(vec2(-.85, -.35)) + SCH_PROBE(vec2(.35, -.85));
#ifndef ECKEN
	if (sum > .01 && sum < 3.99) { for (int i = 0; i < 12; i++) sum += SCH_PROBE(schSpirale(i, 1, 12.) * .92); sum *= .25; }
#endif
	return mix(1., sum * .25, P.w);
}
float lampenSchatten(vec3 lampe, vec3 ort, vec3 n) { int w = -1; for (int k = 0; k < 4; k++) if (uSchL[k].w > 0. && dot(lampe - uSchL[k].xyz, lampe - uSchL[k].xyz) < .25) w = k; return w < 0 ? 1. : schLampe(w, ort, n); }
