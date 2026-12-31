// Haar, Bart und Brauen (Kern: Aether/Hair.h). Das Netz traegt keine Farben, sondern Daten:
//   uv.x = Nummer der Straehne + quer 0..1 (mal .96 + .02)   uv.y = Breite (0..15, je 3 mm) + 16 * Laenge (0..15, je 6 cm) + laengs 0..1 (mal .98)
//   c.rgb = Faserrichtung in Ruhelage (0..1)                 c.a = Verdeckung: am Ansatz und in den unteren Lagen dunkel
//   look: 0 Straehne (franst an Spitze und Rand aus), 1 Kappe auf der Kopfhaut (laengs = Maske, der Haaransatz franst aus), 3 feines Haar, 4 Band, 5 Spange (bleibt Metall), 6 Rohr (Zopf, Knoten: deckt ganz)
// arg (hairFx): x Ansatz, y Spitze, z helle Straehnen als 0xRRGGBB (Wurzel der Farbe), w = Grau 0..63 + 64 * Anteil heller Straehnen 0..63 + 4096 * Bandfarbe 0xRGB
#define SKIN_LOCH
#define SKIN_DOPPELT
vec3 haarF(float q) { q = floor(q + 0.25); vec3 c = vec3(floor(q / 65536.0), mod(floor(q / 256.0), 256.0), mod(q, 256.0)) / 255.0; return c * c; }
float haarZ(float n, float k) { return fract(sin(mod(n, 4096.0) * 12.9898 + k * 78.233) * 43758.5453); }
// Glanz quer zur Faser: hell, wo die Faser senkrecht auf dem Halbwinkel steht
float haarBand(vec3 T, vec3 H, float p) { float c = dot(T, H); return pow(max(1.0 - c * c, 0.0), p * 0.5) * smoothstep(-1.0, 0.0, c); }

#ifndef NURTIEFE
#define KOERPER_SONNE haarSonne // der Schattenfilter ist das Teuerste im Programm: einmal rechnen, fuer Flaeche und Glanz (unter Windows uebersetzt jeder weitere Aufruf Sekunden laenger)
float haarSonne = 1.0;
#endif
void look(inout Surf s, in SkinIn i) {
#ifndef NURTIEFE
	haarSonne = schatten(i.wp + uLicht * 0.03, i.n);
#endif
	if (i.look == 5) { stoffMat(s, i); return; }
	float w = floor(i.arg.w + 0.25), grau = mod(w, 64.0) / 63.0, anteil = mod(floor(w / 64.0), 64.0) / 63.0, bf = floor(w / 4096.0);
	if (i.look == 4) { vec3 b = vec3(floor(bf / 256.0), mod(floor(bf / 16.0), 16.0), mod(bf, 16.0)) / 15.0; s.c = b * b; stoffTuch(s, i, vec2(i.p.y + i.p.x * 0.35, i.p.z), 0.0016, 0.3); s.ao = 1.0; return; }
	vec3 ansatz = haarF(i.arg.x), spitze = haarF(i.arg.y), helle = haarF(i.arg.z);
	float nr = floor(i.uv.x), x = clamp((i.uv.x - nr - 0.02) / 0.96, 0.0, 1.0), q = floor(i.uv.y), v = clamp((i.uv.y - q) / 0.98, 0.0, 1.0), breit = (mod(q, 16.0) + 1.0) * 0.003, lang = (floor(q / 16.0) + 1.0) * 0.06;
	float z0 = haarZ(nr, 3.0), z1 = haarZ(nr, 11.0), z2 = haarZ(nr, 23.0), xm = x * breit, lm = v * lang, rand = abs(x * 2.0 - 1.0);
	// Buendel von rund 3 mm, darin einzelne Haare; beides laeuft leicht gewellt mit der Straehne
	float f1 = feld(i, 0.0030), f2 = feld(i, 0.0009), well = (korn(vec3(lm / 0.06, nr * 0.71, 3.0)).w - 0.5) * 0.0016;
	vec4 kb = korn(vec3((xm + well) / 0.0034 + z0 * 37.0, lm / 0.11, nr * 0.37)), kf = korn(vec3((xm + well) / 0.0009 + z1 * 53.0, lm / 0.05, nr * 0.61 + 5.0));
	float buendel = mix(0.5, kb.w, f1), fein = mix(0.5, kf.w, f2);

	// Farbe: dunkler Ansatz, hellere Spitze, einzelne helle Straehnen, graue Haare
	float kurz = stufe(0.20, 0.07, lang), straehne = mix(0.5, korn(vec3((xm + well) / 0.0075 + z2 * 29.0, lm / 0.16, nr * 0.19 + 2.0)).w, feld(i, 0.0065)); // kurzes Haar: kaum Verlauf, sonst liest sich jede Straehne als Schuppe
	float g = mix(stufe(0.05, 0.95, v + (z0 - 0.5) * 0.24 + (buendel - 0.5) * 0.30), 0.34 + 0.22 * v + (buendel - 0.5) * 0.60 + (z0 - 0.5) * 0.16, kurz); vec3 c = mix(ansatz, spitze, satt(g));
	float str = stufe(0.74 - anteil * 0.5, 0.88 - anteil * 0.4, straehne * 0.55 + buendel * 0.45 + (z1 - 0.5) * 0.14); c = mix(c, helle, str * stufe(0.03, 0.35, v) * 0.70); // helle Haare laufen in schmalen Zuegen, nie als ganze Straehne
	float alt = stufe(1.02 - grau * 1.04, 1.10 - grau * 1.04, fein * 0.50 + z2 * 0.35 + buendel * 0.25) * step(0.004, grau); c = mix(c, vec3(0.56, 0.55, 0.53) * (0.8 + 0.4 * fein), alt * 0.92);
	c *= (0.96 + 0.08 * z2) * (0.62 + 0.32 * buendel + 0.16 * fein + 0.24 * straehne);
	c = mix(vec3(dot(c, vec3(0.30, 0.55, 0.15))), c, 0.84) * vec3(0.97, 1.0, 1.07); // die warme Sonne saettigt von selbst

	// Deckung: jedes Buendel endet anders, die Raender der Straehne sind ausgefranst. Fast nur ganz oder gar nicht, damit das Raster nicht koernt
	float a = 1.0;
	if (i.look == 0) {
		float bb = clamp(i.px * 6.0, 0.0026, max(0.0026, breit * 0.5)), px = i.px / bb; /* ein Buendel ist nie schmaler als sechs Bildpunkte, sonst zerfaellt die Spitze in Punkte */ float bx = xm / bb + z0 * 7.0, bi = floor(bx), bq = abs(fract(bx) * 2.0 - 1.0), kg = korn(vec3(xm / 0.0060 + z0 * 43.0, nr * 0.29, 4.0)).w, kr = korn(vec3(lm / 0.014 + z0 * 17.0, nr * 0.83, 2.0)).w;
		float frei = min(0.50, 0.075 / lang), ende = 1.0 - frei * (0.75 * haarZ(bi + nr * 3.0, 5.0) + 0.45 * kg + 0.20 * rand * rand), spitz = stufe(ende - min(0.34, 0.045 / lang), ende, v), seite = 1.0 - 0.16 * kr * stufe(0.04, 0.30, v); // jedes Buendel laeuft fuer sich spitz aus, langes Haar nur auf den letzten Zentimetern
		float zacke = (1.0 - spitz) * 1.10; zacke = zacke < min(1.1 * px, 0.40) ? -1.0 : zacke; /* duenner als ein Bildpunkt: Schluss, aber nie mehr als die letzte Spitze */ float w0 = max(0.05, px); a = (1.0 - stufe(-w0, w0, bq - zacke)) * (1.0 - stufe(seite - 0.04, seite + 0.04, rand)); a = stufe(0.30, 0.70, a); // harte Kante, das Raster bleibt auf einen Bildpunkt beschraenkt
	} else if (i.look == 3) { a = 1.0 - 0.8 * stufe(0.5, 1.0, v); c = mix(ansatz, spitze, 0.30 * v) * (0.85 + 0.3 * z1); } // Brauen und Flaum dunkel wie der Ansatz, sonst leuchten sie auf der Haut
	else if (i.look == 1) { vec4 kk = korn(i.p / 0.0050), kl = korn(i.p / 0.0016 + 3.0); a = stufe(0.30, 0.52, v + (kk.w - 0.5) * 0.45 + (kl.w - 0.5) * 0.25); { vec3 u = mix(ansatz, spitze, 0.30); c = mix(vec3(dot(u, vec3(0.30, 0.55, 0.15))), u, 0.84) * (0.66 + 0.30 * kl.w * feld(i, 0.0016)); } buendel = 0.5; fein = 0.5; kb = vec4(0.0); kf = vec4(0.0); }
	float innen = VORN ? 1.0 : 0.62;
	s.c = c; s.a = a; s.ao = i.c.a * mix(0.72, 1.0, buendel) * innen; s.rau = 0.70; s.metall = 0.0; s.haut = 0.0; s.fell = 1.0; s.glanz = 0.06; s.klar = 0.0;

	// Rundung je Buendel, dann zwei Glanzbaender: vorn schmal und fast lichtfarben, dahinter breit und in Haarfarbe; buendelweise versetzt wie ein Pinselzug
	vec3 n = i.n, T = i.dreh * (i.c.rgb * 2.0 - 1.0); T = normalize(T - n * dot(T, n) + n * 1e-4); vec3 S = cross(n, T);
	s.n = normalize(n - S * (kb.x * 0.30 * f1 + kf.x * 0.10 * f2));
#ifndef NURTIEFE
	vec3 L = uLicht, V = i.v, H = normalize(L + V); float riss = (buendel - 0.5) * 0.24 + (z0 - 0.5) * 0.14 + (fein - 0.5) * 0.06, mx = max(c.r, max(c.g, c.b)); vec3 cn = c / max(mx, 1e-3);
	float b1 = haarBand(normalize(T + s.n * (-0.08 + riss)), H, 130.0), b2 = haarBand(normalize(T + s.n * (0.16 + riss)), H, 42.0), kappe = i.look == 1 ? 0.3 : 1.0;
	float licht = stufe(-0.30, 0.35, dot(n, L)) * haarSonne * s.ao * stufe(0.0, 0.12, v);
	s.glut += uSonneC * licht * kappe * (b1 * 0.048 * (0.5 + buendel) * mix(vec3(1.0), cn, 0.35) + b2 * (0.018 + 0.17 * mx) * mix(vec3(1.0), cn, 0.8));
	s.glut += s.c * uSonneC * (max(haarSonne - schatten(i.wp, s.n), 0.0) * 0.7 * stufe(-0.45, 0.75, dot(s.n, L)) * s.ao); // Straehnen werfen aufeinander harte Schatten: als Masse steht das Haar im Licht
	s.glut += umgebung(1.0) * haarBand(normalize(T + s.n * (0.10 + riss)), normalize(vec3(0.0, 0.0, 1.0) + V), 24.0) * kappe * (0.006 + 0.07 * mx) * s.ao * mix(vec3(1.0), cn, 0.7); // Schimmer vom Himmel: auch im Schatten ein weicher Ring
#endif
}
