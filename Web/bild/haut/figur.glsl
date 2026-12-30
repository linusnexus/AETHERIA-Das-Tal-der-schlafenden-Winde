// Menschenkoerper (Body.h): Haut, Augen, Mund, Wimpern, Naegel, schlichtes Unterkleid. Netz aus bodyMesh, Zustand aus bodyFx.
// Fassung (i.look): 0 Haut, 1 Auge, 2 Mund, 3 Wimper, 4 Nagel, 7 Unterkleid, 8 Hauer. Bemalung, Narben, Sommersprossen, Brauen und die Zeichen der Voelker malt die Haut selbst.
// Haut: uv ist die feste Gesichtskarte in Metern (x Bogen um den Kopf, 0 an der Nase; y Hoehe ueber der Augenlinie), sie wandert mit jedem Regler und jeder Miene mit.
//       c.rgb Hautton mit Lippen, Lidern und Roete, c.a ueber .5 Haarwuchs (geschorener Kopf, Bartschatten), unter .5 Lippe
// arg.x 64 * Braue 0..3 + 256 * Haar gruen + 65536 * Haar blau.   arg.w Bemalung 0..6 + 16 * Narbe 0..4 + 256 * Volk 0..6
// arg.y vier Staerken 0..15 in 16er-Stellen: Bemalung, Narbe, Sommersprossen, Alter; + 65536 * Haar rot.   arg.z Farbe der Bemalung, rot * 65536 + gruen * 256 + blau (Farben als Wurzel in 0..255)
struct Figur { float bemalung; float narbe; float sprossen; float alt; float braue; int malart; int narbenart; int volk; vec3 haar; vec3 farbe; };
Figur figur(vec4 a) {
	Figur f; float x = floor(a.x + 0.25), y = floor(a.y + 0.25), z = floor(a.z + 0.25), w = floor(a.w + 0.25); // ganze Zahlen bis 2^24: ein halber Schritt dazu wuerde ungerade Zahlen ueber 2^23 aufrunden
	f.malart = int(mod(w, 16.0)); w = floor(w / 16.0); f.narbenart = int(mod(w, 16.0)); f.volk = int(floor(w / 16.0)); x = floor(x / 64.0); f.braue = mod(x, 4.0) / 3.0; x = floor(x / 4.0); float hg = mod(x, 256.0), hb = floor(x / 256.0);
	f.bemalung = mod(y, 16.0) / 15.0; y = floor(y / 16.0); f.narbe = mod(y, 16.0) / 15.0; y = floor(y / 16.0); f.sprossen = mod(y, 16.0) / 15.0; y = floor(y / 16.0); f.alt = mod(y, 16.0) / 15.0; float hr = floor(y / 16.0);
	vec3 h = vec3(hr, hg, hb) / 255.0, m = vec3(floor(z / 65536.0), mod(floor(z / 256.0), 256.0), mod(z, 256.0)) / 255.0; f.haar = h * h; f.farbe = m * m; return f;
}
float strecke(vec2 p, vec2 a, vec2 b) { vec2 d = b - a; float t = clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0); return length(p - a - d * t); }
float strich(vec2 p, vec2 a, vec2 b, float breit) { vec2 d = b - a; float t = clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0); return stufe(breit, breit * 0.55, length(p - a - d * t) / max(0.25, sin(t * 3.1416))); } // Pinselstrich: in der Mitte breit, an den Enden spitz

void menschenhaut(inout Surf s, in SkinIn i, float alt) { // leise Wolken von Blut und Schatten, Poren, im Alter Flecken
	vec4 a = wolke(i.p / 0.11 + 3.0), b = wolke(i.p / 0.027), e = korn(i.p / 0.0040); float f1 = feld(i, 0.0040);
	s.c = mix(vec3(dot(s.c, vec3(0.30, 0.55, 0.15))), s.c, 0.80) * vec3(0.99, 1.0, 1.07); // warme Sonne und Streulicht saettigen die Haut von selbst: etwas zuruecknehmen, sonst wird sie orange
	s.c *= mix(vec3(1.0), vec3(1.05, 0.95, 0.93), stufe(0.48, 0.78, a.w) * 0.40) * mix(vec3(1.0), vec3(0.94, 0.98, 1.03), stufe(0.50, 0.26, a.w) * 0.40) * (0.965 + 0.07 * b.w);
	s.c *= 1.0 - 0.075 * stufe(0.56, 0.80, e.w) * f1;
	float fleck = stufe(0.64, 0.78, korn(i.p / 0.012 + 5.0).w) * stufe(0.45, 0.7, a.w) * alt * feld(i, 0.006); s.c = mix(s.c, s.c * vec3(0.72, 0.58, 0.52), fleck * 0.35);
	hub(s, i, e.xyz * (0.055 + 0.05 * alt) * f1 + b.xyz * (0.03 + 0.05 * alt));
	s.rau = 0.62 + 0.08 * alt - 0.10 * (b.w - 0.5); s.haut = 0.62 - 0.22 * alt; s.metall = 0.0; s.glanz = 0.34;
}
float falten(vec2 k, float n) { // Linien des Alters auf der Gesichtskarte: Stirn, Kraehenfuesse, Falte von der Nase zum Mund, Saum unter dem Auge
	float u = abs(k.x), v = k.y, d = 0.0;
	float w = v + 0.0016 * sin(k.x / 0.017) + (n - 0.5) * 0.0012; d = stufe(0.11, 0.02, abs(fract(w / 0.0078) - 0.5)) * stufe(0.024, 0.030, v) * stufe(0.060, 0.050, v) * stufe(0.058, 0.040, u) * 0.8;
	vec2 q = vec2(u - 0.0445, v + 0.0015); float r = length(q), wi = atan(q.y, q.x); d = max(d, stufe(0.14, 0.03, abs(fract(wi / 0.42 + 0.5) - 0.5)) * stufe(0.0035, 0.0060, r) * stufe(0.0170, 0.0100, r) * step(0.0, q.x) * stufe(1.15, 0.85, abs(wi)));
	d = max(d, stufe(0.0016, 0.0004, strecke(vec2(u, v), vec2(0.0165, -0.0340), vec2(0.0300, -0.0700)) + (n - 0.5) * 0.0006) * 0.9);
	float bogen = -0.0128 - 0.0042 * (1.0 - pow((u - 0.0290) / 0.0150, 2.0)); d = max(d, stufe(0.0012, 0.0003, abs(v - bogen)) * stufe(0.0150, 0.0110, abs(u - 0.0290)) * 0.7);
	return d;
}
float braue(vec2 k, float staerke, out float strang) { // Bogen auf dem Wulst ueber dem Auge, innen voll, aussen spitz; einzelne Haare schraeg nach aussen
	float u = abs(k.x), t = (u - 0.0120) / 0.0385, tc = clamp(t, 0.0, 1.0), mitte = 0.0146 + 0.0062 * sin(tc * 2.3) - 0.0075 * tc * tc, breit = (0.0024 + 0.0020 * staerke) * (1.0 - 0.70 * tc * tc) * stufe(-0.07, 0.12, t);
	float d = abs(k.y - mitte) / max(breit, 1e-5); strang = korn(vec3(u / 0.0010 - k.y / 0.0030, k.y / 0.0012 + u / 0.005, 2.0)).w;
	return stufe(1.0, 0.70, d + (strang - 0.5) * 0.25) * stufe(-0.07, 0.02, t) * stufe(1.05, 0.93, t) * step(0.001, staerke);
}
void bemalung(inout Surf s, vec2 k, Figur f, float n) {
	float u = abs(k.x), v = k.y, d = 0.0;
	if (f.malart == 0) { for (int j = 0; j < 3; j++) { float o = float(j) * 0.0105; d = max(d, strich(vec2(u, v), vec2(0.024, -0.020 - o), vec2(0.062 - float(j) * 0.004, -0.006 - o * 0.8), 0.0024)); } }                   // Windstriche: drei Schwuenge ueber jede Wange
	else if (f.malart == 1) { float l = 0.0400 + 0.0040 * cos(k.x / 0.028); d = stufe(0.0013, 0.0007, abs(v - l)) * stufe(0.074, 0.066, u); d = max(d, stufe(1.0, 0.86, u / 0.0058 + abs(v - 0.0345) / 0.0098));
		d = max(d, stufe(0.0021, 0.0014, length(vec2(u - 0.030, v - 0.0335))) + stufe(0.0017, 0.0011, length(vec2(u - 0.050, v - 0.0355)))); }                                                                       // Stirnfaden: Linie mit Raute und Punkten
	else if (f.malart == 2) { float band = 0.0150 * (1.0 - 0.45 * (u / 0.075) * (u / 0.075)); d = stufe(band, band * 0.82, abs(v - 0.0015)) * stufe(0.082, 0.070, u);
		d = max(d, stufe(0.0052, 0.0036, abs(u - 0.0300) / stufe(-0.056, -0.012, v)) * stufe(-0.058, -0.050, v) * step(v, 0.0)); }                                                                                 // Falkenmaske: Band ueber die Augen, darunter der Bartstreif des Falken
	else if (f.malart == 3) { for (int j = -1; j < 2; j++) d = max(d, strich(vec2(k.x, v), vec2(float(j) * 0.0085, -0.0790), vec2(float(j) * 0.0105, -0.1010 + abs(float(j)) * 0.004), 0.0017)); }                                  // Kinnlinien
	else if (f.malart == 4) { // Blattranken: ein Stiel von der Schlaefe um das Auge auf die Wange, daran Blaetter
		for (int j = 0; j < 7; j++) { float t = float(j) / 6.0, a = mix(1.95, -1.15, t); vec2 m = vec2(0.034, -0.001) + vec2(cos(a) * 0.029, sin(a) * 0.027), q = vec2(-sin(a), cos(a)), w = vec2(cos(a), sin(a)); float b = mix(1.95, -1.15, min(1.0, t + 1.0 / 6.0)); vec2 m2 = vec2(0.034, -0.001) + vec2(cos(b) * 0.029, sin(b) * 0.027);
			d = max(d, stufe(0.0010, 0.0005, strecke(vec2(u, v), m, m2))); vec2 bl = m + (w * 0.0066 - q * 0.0035) * (mod(float(j), 2.0) < 0.5 ? 1.0 : -0.62), r = vec2(u, v) - bl, l = normalize(w * (mod(float(j), 2.0) < 0.5 ? 1.0 : -1.0) - q * 0.6); vec2 e = vec2(dot(r, l), dot(r, vec2(-l.y, l.x))); float blatt = stufe(1.0, 0.80, length(vec2(e.x / 0.0062, e.y / (0.0026 * (1.0 - 0.5 * e.x / 0.0062))))); d = max(d, blatt * (1.0 - 0.8 * stufe(0.0004, 0.0001, abs(e.y)))); } }
	else if (f.malart == 5) { // Kriegsstreifen: mit drei Fingern quer ueber das Gesicht gezogen, am Rand ausgefranst
		float zug = (korn(vec3(k.x / 0.030, v / 0.0014, 3.0)).w - 0.5) * 0.0032; for (int j = 0; j < 3; j++) { float o = 0.0065 - float(j) * 0.0125 + k.x * 0.10 + 0.0022 * sin(k.x / 0.021 + float(j)); d = max(d, stufe(0.0044, 0.0030, abs(v - o) + zug) * stufe(0.078, 0.052 - float(j) * 0.004, u + zug * 5.0)); } d = max(d, stufe(0.0062, 0.0045, abs(k.x) + zug) * stufe(-0.108, -0.100, v) * stufe(-0.066, -0.074, v)); d *= 0.55 + 0.45 * stufe(0.30, 0.52, korn(vec3(k.x / 0.016, v / 0.0011, 8.0)).w); }
	else { // Runenkanten: gebrochene Linien und Rauten, streng gespiegelt
		float w = 0.0009; d = stufe(w * 1.7, w, strecke(vec2(u, v), vec2(0.018, -0.026), vec2(0.040, -0.026))); d = max(d, stufe(w * 1.7, w, strecke(vec2(u, v), vec2(0.040, -0.026), vec2(0.054, -0.010)))); d = max(d, stufe(w * 1.7, w, strecke(vec2(u, v), vec2(0.022, -0.033), vec2(0.042, -0.033)))); d = max(d, stufe(w * 1.7, w, strecke(vec2(u, v), vec2(0.042, -0.033), vec2(0.060, -0.013))));
		for (int j = 0; j < 3; j++) { vec2 r = abs(vec2(u - 0.024 - float(j) * 0.0085, v + 0.0405)); float q = r.x + r.y; d = max(d, stufe(0.0036, 0.0030, q) * stufe(0.0014, 0.0020, q)); } vec2 r = abs(vec2(u, v - 0.040)); float q = r.x + r.y * 0.62; d = max(d, stufe(0.0088, 0.0080, q) * stufe(0.0052, 0.0060, q)); d = max(d, stufe(0.0026, 0.0020, q)); d = max(d, stufe(w * 1.7, w, strecke(vec2(u, v), vec2(0.0095, 0.040), vec2(0.044, 0.040)))); d = max(d, stufe(w * 1.7, w, strecke(vec2(u, v), vec2(0.044, 0.040), vec2(0.054, 0.028)))); }
	d *= f.bemalung * (0.66 + 0.34 * stufe(0.22, 0.50, n)); s.c = mix(s.c, f.farbe * (0.85 + 0.3 * n), d * 0.88); s.rau = mix(s.rau, 0.78, d); // die Haut streut weiter, sonst steht die Farbe im Halbschatten wie ein Aufkleber
}
void look(inout Surf s, in SkinIn i) {
	Figur f = figur(i.arg); int l = i.look; s.ao = 1.0; // die Deckung der Ecke traegt hier Haar und Lippe, keine Verdeckung
	if (l == 1) { // Auge: Iris und Pupille aus dem Stoffbuch, darum das Weiss mit feinen Adern, oben der Schatten des Lids
		float r0 = length(i.uv); bool tief = f.volk == 2, elf = f.volk == 4, ork = f.volk == 5; s.c = i.c.rgb * (tief ? 1.9 : elf ? 1.45 : ork ? 1.30 : 1.0) + (tief ? 0.02 : 0.0); stoffAuge(s, i, i.uv, 0, tief ? 0.30 : 0.0);
		vec3 weiss = tief ? vec3(0.105, 0.13, 0.165) : ork ? vec3(0.60, 0.52, 0.33) : vec3(0.74, 0.72, 0.69); float ader = grat(korn(vec3(i.uv * 2.2, 4.0)).w, 0.05) * stufe(1.5, 2.6, r0); weiss *= mix(vec3(1.0), vec3(1.0, 0.72, 0.70), ader * 0.5 + stufe(1.8, 3.2, r0) * 0.35);
		s.c = mix(s.c, weiss, stufe(0.96, 1.05, r0)); s.c *= 1.0 - 0.42 * stufe(0.55, 1.9, i.uv.y); s.rau = 0.07; s.glanz = 1.0; s.ao = mix(1.0, 0.62, stufe(1.2, 2.8, r0)); s.klar = 0.0; return; }
	if (l == 2) { // Mund: Zaehne (c.a 1), Zunge (0), Rachen (.5); uv.x Meter hinter den Lippen, nach hinten dunkel
		float tiefe = stufe(0.004, 0.036, i.uv.x); s.c = i.c.rgb;
		if (i.c.a > 0.75) { s.c *= mix(0.80, 0.26, tiefe) * (0.93 + 0.14 * korn(i.p / 0.004).w); s.rau = 0.30; s.glanz = 0.7; s.haut = 0.3; }
		else if (i.c.a < 0.25) { vec4 k = korn(i.p / 0.0016); s.c *= mix(1.0, 0.35, tiefe) * (0.85 + 0.3 * k.w); hub(s, i, k.xyz * 0.10 * feld(i, 0.0016)); s.rau = 0.30; s.haut = 0.6; }
		else { s.c *= mix(0.75, 0.16, tiefe); s.rau = 0.40; s.haut = 0.5; }
		s.ao *= mix(0.42, 0.14, tiefe); return; }
	if (l == 3) { s.c = i.c.rgb * mix(1.0, 1.6, i.uv.x); s.rau = 0.55; s.ao = 0.8; return; } // Wimper: uv.x 0 Wurzel .. 1 Spitze
	if (l == 7) { // Unterkleid: grobes Leinen, uv.x Meter vom Saum. Der Saum ist umgelegt und doppelt genaeht
		float d = i.uv.x; s.c = i.c.rgb; stoffTuch(s, i, vec2(i.p.y + i.p.x * 0.35, i.p.z), 0.0032, 0.35); float um = stufe(0.0115, 0.0100, d), naht = stufe(0.0016, 0.0008, abs(d - 0.0102)) + stufe(0.0010, 0.0005, abs(d - 0.0035)) * step(0.5, fract(i.p.y / 0.006 + i.p.x / 0.006));
		s.c *= (1.0 + 0.06 * um) * (1.0 - 0.38 * satt(naht)) * (0.92 + 0.14 * wolke(i.p / 0.06).w); s.ao *= 1.0 - 0.25 * stufe(0.0018, 0.0, d); return; }
	if (l == 8) { // Hauer: Elfenbein, an der Wurzel dunkel und fleckig, Rillen laengs, die Spitze blank
		float t = i.uv.x; vec4 b = korn(i.p / 0.0035); s.c = i.c.rgb * mix(vec3(0.62, 0.50, 0.36), vec3(1.08, 1.06, 1.02), stufe(0.05, 0.62, t)) * (0.90 + 0.20 * b.w); s.c *= 1.0 - 0.22 * stufe(0.30, 0.10, abs(fract(i.uv.y * 9.0 + b.w * 0.6) - 0.5)) * (1.0 - t); s.rau = mix(0.46, 0.26, t); s.glanz = 0.7; s.haut = 0.25; s.ao *= mix(0.55, 1.0, stufe(0.0, 0.30, t)); return; }
	vec2 k = i.uv; float haar = satt((i.c.a - 0.5) * 2.0), lippe = satt((0.5 - i.c.a) * 2.0), u = abs(k.x), kopf = stufe(-0.150, -0.125, k.y); s.c = i.c.rgb;
	if (l == 4) { float n = i.c.a; menschenhaut(s, i, f.alt * 0.5); s.c = mix(s.c, s.c * vec3(1.06, 0.98, 0.97) + 0.012, n); s.rau = mix(s.rau, 0.20, n); s.glanz = mix(0.55, 0.95, n); return; }
	menschenhaut(s, i, f.alt); vec4 fein = korn(i.p / 0.0030 + 7.0);
	if (f.alt > 0.0 && kopf > 0.0) { float d = falten(k, fein.w) * kopf * stufe(0.0, 0.75, f.alt) * mix(0.55, 1.0, feld(i, 0.0012)); s.c = mix(s.c, s.c * vec3(0.62, 0.50, 0.48), d * 0.62); s.rau = mix(s.rau, 0.75, d); }
	if (f.sprossen > 0.0) { // Sommersprossen: ueber Nase und Wangen dicht, an Stirn und Schultern locker
		float wo = exp(-(pow((u - 0.026) / 0.034, 2.0) + pow((k.y + 0.020) / 0.017, 2.0))) * kopf + 0.35 * exp(-pow((k.y - 0.03) / 0.03, 2.0)) * stufe(0.08, 0.05, u) * kopf + 0.30 * stufe(-0.30, -0.22, k.y) * (1.0 - kopf) * stufe(0.45, 0.65, wolke(i.p / 0.15).w);
		vec4 z = zelle(i.p / 0.0042), z2 = zelle(i.p / 0.0023 + 9.0); float p1 = stufe(0.30, 0.12, z.x) * step(1.0 - 0.75 * wo * f.sprossen, z.z), p2 = stufe(0.30, 0.14, z2.x) * step(1.0 - 0.55 * wo * f.sprossen, z2.z);
		s.c = mix(s.c, s.c * vec3(0.62, 0.42, 0.33), satt(p1 * 0.75 + p2 * 0.5) * feld(i, 0.0016)); s.c = mix(s.c, s.c * vec3(0.90, 0.80, 0.74), wo * f.sprossen * 0.25 * (1.0 - feld(i, 0.0016))); }
	if (lippe > 0.0) { float riefe = korn(vec3(k.x / 0.0011, k.y / 0.010, 1.0)).w; s.c *= 1.0 - 0.16 * lippe * stufe(0.55, 0.75, riefe) * feld(i, 0.0011); s.rau = mix(s.rau, 0.44, lippe); s.glanz = mix(s.glanz, 0.60, lippe); }
	if (haar > 0.0) { // geschorenes Haar und Bartschatten: dichte kurze Stoppeln, aus der Ferne ein Schatten in der Haarfarbe
		vec4 z = zelle(i.p / 0.00115); float nah = feld(i, 0.0006), stoppel = mix(0.62, stufe(0.44, 0.16, z.x) * 1.25, nah), d = satt(haar * (0.66 + 0.38 * stoppel)); s.c = mix(s.c, mix(f.haar, s.c, 0.12), d * 0.94); s.rau = mix(s.rau, 0.92, d); s.glanz = mix(s.glanz, 0.05, d); s.haut *= 1.0 - 0.95 * d; } // Haar glaenzt hier nicht: sonst hellt der Glanz der Haut es auf
	if (f.braue > 0.0 && kopf > 0.0) { float st; float b = braue(k, f.braue, st) * kopf; b *= mix(0.88, 0.55 + 0.70 * stufe(0.30, 0.62, st), feld(i, 0.0005)); s.c = mix(s.c, mix(f.haar, s.c, 0.10) * (0.7 + 0.5 * st), satt(b) * 0.95);  s.rau = mix(s.rau, 0.92, satt(b)); s.glanz = mix(s.glanz, 0.05, satt(b)); }
	if (f.narbe > 0.0 && kopf > 0.0) { // Narbe: helle, glatte Linie mit dunklem Rand, die Braue bleibt dort kahl
		float d = f.narbenart == 0 ? strecke(k, vec2(0.0305, -0.0150), vec2(0.0465, -0.0540)) : f.narbenart == 1 ? strecke(k, vec2(-0.0325, 0.0345), vec2(-0.0270, -0.0260)) : f.narbenart == 2 ? strecke(k, vec2(-0.0150, -0.0105), vec2(0.0165, -0.0135)) : f.narbenart == 3 ? min(strecke(k, vec2(0.0130, -0.0480), vec2(0.0175, -0.0720)), strecke(k, vec2(0.0175, -0.0720), vec2(0.0120, -0.0960))) : min(min(strecke(k, vec2(-0.0560, 0.0260), vec2(-0.0220, -0.0360)), strecke(k, vec2(-0.0640, 0.0120), vec2(-0.0330, -0.0480))), strecke(k, vec2(-0.0680, -0.0060), vec2(-0.0450, -0.0540)));
		d += (fein.w - 0.5) * 0.0010; float kern = stufe(0.0012, 0.0005, d), rand = stufe(0.0030, 0.0014, d) - kern; s.c = mix(s.c, s.c * vec3(1.22, 1.02, 1.0) + vec3(0.03, 0.012, 0.012), kern * f.narbe * 0.85); s.c = mix(s.c, s.c * vec3(0.78, 0.62, 0.62), rand * f.narbe * 0.5); s.rau = mix(s.rau, 0.28, kern * f.narbe); }
	if (f.bemalung > 0.0 && kopf > 0.0) bemalung(s, k, f, fein.w);
	if (f.volk == 1) { // Himmelsgeborene: Linien wie vom Wind gezogen, links und rechts gleich; blass im Licht, im Streiflicht schimmern sie
		vec3 q = vec3(i.p.x, abs(i.p.y), i.p.z); vec4 w = wolke(q / 0.19 + 1.5); float mitte = kopf * stufe(0.058, 0.044, u) * stufe(0.034, 0.020, k.y) * stufe(-0.105, -0.090, k.y), wo = stufe(0.47, 0.58, wolke(q / 0.42 + 7.0).w) * (1.0 - mitte);
		float linie = grat(fract(w.w * 3.0), 0.085) * wo, kern = grat(fract(w.w * 3.0), 0.030) * wo; linie *= mix(0.6, 1.0, feld(i, 0.003));
		s.c = mix(s.c, mix(s.c, vec3(0.70, 0.83, 1.0), 0.45) * 1.10, linie * 0.55 + kern * 0.35); s.schimmer += vec3(0.50, 0.72, 1.0) * linie * (0.75 + 0.25 * sin(i.zeit * 0.9 + w.w * 20.0)); s.rau = mix(s.rau, 0.25, linie); }
	if (f.volk == 2) { // Tiefenvolk: Sprenkel, die im Dunkeln glimmen
		vec4 z = zelle(i.p / 0.0115); float wo = stufe(0.48, 0.60, wolke(i.p / 0.26 + 3.0).w) * (1.0 - kopf * stufe(0.034, 0.020, u) * stufe(0.030, 0.012, abs(k.y + 0.03)) * 0.0), punkt = stufe(0.20, 0.09, z.x) * step(0.60, z.z) * wo;
		float wang = kopf * exp(-(pow((u - 0.046) / 0.016, 2.0) + pow((k.y + 0.016) / 0.012, 2.0))); vec4 z3 = zelle(i.p / 0.0060 + 4.0); punkt = max(punkt, stufe(0.24, 0.10, z3.x) * step(0.45, z3.z) * wang * 1.6);
		vec3 glimm = vec3(0.30, 0.95, 0.82) * (0.55 + 0.45 * sin(i.zeit * 0.7 + z.z * 40.0)); s.c = mix(s.c, s.c * vec3(1.25, 1.75, 1.75) + 0.02, satt(punkt) * 0.8); s.glut += glimm * satt(punkt) * 0.22; }
	if (f.volk == 4) { // Elfen: Adern wie in einem Blatt an Schlaefen, Schultern und Armen, dazu helle Tupfen ueber den Wangen, die nachts golden stehen
		vec3 q = vec3(i.p.x, abs(i.p.y), i.p.z); vec4 z = zelle(q / 0.030), z2 = zelle(q / 0.0088 + 3.0); float mitte = kopf * stufe(0.056, 0.042, u) * stufe(0.050, 0.030, k.y), wo = stufe(0.44, 0.60, wolke(q / 0.30 + 11.0).w) * (1.0 - mitte), ader = max(stufe(0.10, 0.025, z.y - z.x), 0.55 * stufe(0.12, 0.03, z2.y - z2.x) * stufe(0.35, 0.10, z.y - z.x)) * wo * mix(0.55, 1.0, feld(i, 0.0025));
		s.c = mix(s.c, s.c * vec3(0.74, 0.90, 0.66), ader * 0.50); s.schimmer += vec3(0.62, 0.80, 0.34) * ader * 0.40; s.rau = mix(s.rau, 0.42, ader * 0.6);
		vec4 t = zelle(vec3(u, k.y, 0.0) / 0.0064 + 2.0); float wang = kopf * exp(-(pow((u - 0.050) / 0.015, 2.0) + pow((k.y + 0.010) / 0.013, 2.0))), punkt = stufe(0.26, 0.10, t.x) * step(0.62, t.z) * satt(wang * 1.8); s.c = mix(s.c, s.c * 1.20 + vec3(0.05, 0.04, 0.01), punkt * 0.7); s.glut += vec3(0.95, 0.72, 0.26) * punkt * 0.10 * (0.7 + 0.3 * sin(i.zeit * 0.8 + t.z * 30.0)); }
	if (f.volk == 5) { // Orks: dicke, gefleckte Haut mit Schwielen, dunkle Streifen ueber Schultern, Ruecken und Armen, alte Kerben
		vec4 g = wolke(i.p / 0.060 + 2.0), z = zelle(i.p / 0.0074); float leib = 1.0 - kopf, streif = stufe(0.52, 0.66, wolke(vec3(i.p.x / 0.20, i.p.y / 0.20, i.p.z / 0.040) + 5.0).w) * mix(0.35, 1.0, leib) * (1.0 - kopf * stufe(0.060, 0.040, u) * stufe(0.055, 0.035, k.y));
		s.c = mix(s.c, s.c * vec3(1.20, 1.04, 0.78), stufe(0.54, 0.72, g.w) * 0.40); s.c = mix(s.c, s.c * vec3(0.56, 0.62, 0.62), streif * 0.62); s.c *= 1.0 - 0.14 * stufe(0.10, 0.02, z.y - z.x) * feld(i, 0.004); s.rau = min(0.85, s.rau + 0.08); s.haut *= 0.75;
		vec4 n = korn(vec3(i.p.x / 0.10, i.p.y / 0.10, i.p.z / 0.05) + 4.0); float kerbe = leib * grat(fract(n.w * 2.0), 0.016) * stufe(0.62, 0.70, wolke(i.p / 0.16 + 21.0).w); s.c = mix(s.c, s.c * vec3(1.30, 1.20, 1.15) + 0.012, kerbe * 0.7); s.rau = mix(s.rau, 0.36, kerbe); }
	if (f.volk == 6) { // Zwerge: rosige, wettergegerbte Haut; in den Poren sitzt Erzstaub, der im Licht funkelt
		vec4 z = zelle(i.p / 0.0052), g = wolke(i.p / 0.085 + 6.0); float wo = stufe(0.50, 0.66, g.w) * (1.0 - 0.75 * kopf), korn2 = stufe(0.20, 0.08, z.x) * step(0.70, z.z) * wo, russ = stufe(0.55, 0.75, wolke(i.p / 0.12 + 15.0).w) * (1.0 - kopf); float nase = kopf * exp(-(pow(k.x / 0.016, 2.0) + pow((k.y + 0.030) / 0.013, 2.0)));
		s.c = mix(s.c, s.c * vec3(1.13, 0.84, 0.80), nase * 0.55); s.c = mix(s.c, s.c * vec3(0.80, 0.76, 0.74), russ * 0.30); s.c = mix(s.c, vec3(0.86, 0.62, 0.26), korn2 * 0.55 * feld(i, 0.0026)); s.metall = max(s.metall, korn2 * 0.7); s.rau = mix(s.rau, 0.24, korn2); s.schimmer += vec3(1.0, 0.72, 0.30) * korn2 * 0.35; }
	float ohr = stufe(0.104, 0.118, u) * stufe(0.156, 0.140, u) * stufe(-0.058, -0.046, k.y) * stufe(0.030, 0.012, k.y) * kopf; s.klar = 0.30 * ohr; s.durch = vec3(1.0, 0.22, 0.14); // duenne Haut: das Ohr leuchtet im Gegenlicht rot
	s.ao *= 1.0 - 0.30 * stufe(-0.15, -0.85, i.kante);
}
