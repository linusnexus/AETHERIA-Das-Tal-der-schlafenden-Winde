// Haut aller Hueter aus dem Baukasten. Fassung: 8 + Stoff (BauLeib.h), ab 30 feste Teile, 48 + Stoff der gewachsene Leib. Farbe kommt aus der Ecke (c.rgb, linear), Glut aus arg (rgb, Staerke 0..2)
#define SKIN_LOCH
#define SKIN_DUAL
#define SKIN_LIFT
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) {
	if (fassung == 33) { float t = uv.x * uv.x, ph = p.y * 1.3 + p.x * 0.9; return p + n * (sin(zeit * 1.7 + ph) * 0.20 + sin(zeit * 3.9 + ph * 2.3) * 0.07) * t + vec3(sin(zeit * 0.9 + p.z * 0.4), cos(zeit * 0.8 + p.z * 0.5), 0.0) * 0.12 * t; }
	if (fassung == 39) { float w = atan(p.y, p.x); return p + n * (sin(w * 5.0 - p.z * 1.6 + zeit * 4.2) * 0.16 + sin(w * 9.0 + p.z * 2.7 - zeit * 6.1) * 0.07); }
	if (fassung == 42) return p + n * (sin(zeit * 1.1 + p.z * 2.1 + p.y * 1.4) * 0.05 + sin(zeit * 2.3 - p.z * 4.0 + p.x * 2.0) * 0.02); // Galle wabert
	if (fassung == 40) { float t = uv.x * uv.x, ph = p.y * 1.1 + p.x * 0.8 + p.z * 0.5; return p + (vec3(sin(zeit * 1.3 + ph), cos(zeit * 1.1 + ph * 1.3), 0.35 * sin(zeit * 2.1 + ph)) * 0.16 + n * 0.05 * sin(zeit * 4.3 + ph * 3.0)) * t; }
	if (fassung == 34) return p + n * sin(zeit * 2.3 + uv.x * 5.0) * 0.05 * uv.x;
	if (fassung == 38) return p + n * sin(zeit * 60.0) * 0.012 * arg.w;
	if (fassung == 37) return p + n * sin(zeit * 1.2 + p.x * 0.7 + p.y * 0.9) * 0.07 * uv.x;
	return p; }
#endif
float zuf(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
// Rand und Loecher des Fetzenstoffs, eineinhalb Bildpunkte weich statt hart geschnitten. Gross gemacht bleibt er scharf, fern franst er nicht zu Punkten aus
float fetzenrand(float x, float saum, float loch) { float a = clamp(1.5 * fwidth(x - saum), 0.004, 0.10), b = clamp(1.5 * fwidth(loch), 0.006, 0.10); return smoothstep(-a, a, saum - x) * (1.0 - smoothstep(0.74 - b, 0.74 + b, loch)); }
vec3 laengs(in SkinIn i) { vec2 ux = dFdx(i.uv), uy = dFdy(i.uv); vec3 px = dFdx(i.p), py = dFdy(i.p); vec3 a = (py * ux.x - px * uy.x) * sign(ux.x * uy.y - ux.y * uy.x); float l = length(a); return l > 1e-9 ? a / l : vec3(0.0, 0.0, 1.0); }
#ifdef ECKEN
void look(inout Surf s, in SkinIn i) {}
#elif defined(LOCH)
void look(inout Surf s, in SkinIn i) { // Tiefe und Schatten: nur die Loecher, dieselben wie unten im Farbbild
	int lk = i.look; if (lk < 33 || lk > 37 || lk == 35) return; float x = i.uv.x, v = wolke(i.p * 2.3 + 5.0).w;
	if (lk == 33) { float saum = 1.0 - 0.16 * zuf(vec2(floor(i.uv.y * 5.0), 3.0)) - 0.13 * wolke(i.p * 1.9).w - 0.06 * korn(i.p * 6.0).w; s.a *= fetzenrand(x, saum, v + 0.20 * x); }
	else if (lk == 34) s.a *= (1.0 - step(0.76, v + 0.12 * x)) * step(x, 1.0 - 0.14 * wolke(i.p * 1.6 + 9.0).w - 0.10 * abs(sin(i.uv.y * 14.0)));
	else if (lk == 36) { float q = abs(i.uv.y); s.a *= 1.0 - step(0.80, zuf(vec2(floor(x * 13.0 - q * 3.0), floor(i.c.r * 91.0)))) * step(0.45, q); }
	else s.a *= 1.0 - step(0.80, v + 0.10 * x); }
#else
void tiefe(inout Surf s, in SkinIn i, float k) { s.c *= mix(1.0 - k, 1.08, stufe(-0.7, 0.25, i.kante)); } // Fugen dunkel, Kanten frei
// Zonen des Leibs. uv.x = Masse (10 u) + Bauch 0..1, uv.y = Wesen + Glut 0..1. Bei Teilen gelten die Vorgaben
vec2 riss_ = vec2(0.0); float bU = 1.0, bBauch = 0.5, bZone = 0.0; int bWes = -1;
void beule(inout Surf s, in SkinIn i, float h) { vec3 px = dFdx(i.wp), py = dFdy(i.wp), a = cross(py, s.n), b = cross(s.n, px); float d = dot(px, a); vec3 g = sign(d) * (dFdx(h) * a + dFdy(h) * b); s.n = normalize(abs(d) * s.n - g * 0.9 + s.n * 1e-9); } // Relief aus einer Hoehe in Metern
void risse(inout Surf s, in SkinIn i, float gr, float breit, float menge) { // Glut des Wesens: ein paar grosse Risse mit feinen Aesten, nur wo bZone sie hinlaesst. Der Puls laeuft vom Kern nach aussen
	if (bZone < 0.02) return; vec3 q = i.p / (gr * bU); vec4 w = wolke(q * 0.62), f = wolke(q * 1.9 + 7.0); float wo = stufe(0.02, 0.75, bZone + (f.w - 0.5) * 0.7), b = breit * (0.4 + 1.7 * wo * bZone);
	float r = grat(w.w, b) * stufe(0.05, 0.25, wo), ast_ = grat(f.w, breit * 0.8) * stufe(0.45, 0.85, wo) * stufe(b * 7.0, b, abs(w.w - 0.5)), hof = grat(w.w, b * 5.0) * wo; r = max(r, ast_ * 0.8); float p = 0.30 + 0.85 * puls(i.zeit * 0.42 + bZone * 0.9), g = i.arg.w; vec3 gl = i.arg.rgb * i.arg.rgb;
	s.c = mix(s.c, s.c * 0.14, satt(hof * 0.75 + r)); s.glut += gl * wo * (r * (0.35 + 2.1 * g * p) + hof * hof * 0.10 * g * p); s.metall *= 1.0 - r; }
void grund(inout Surf s, in SkinIn i, int lk) {
	vec3 g = i.c.rgb; float glut_ = i.arg.w; vec4 w = wolke(i.p * 0.55), v = wolke(i.p * 2.3 + 5.0); s.c = g * (0.82 + 0.36 * w.w); riss_ = vec2(0.0);
	// Die teuren Stoffe stehen je einmal da, der Uebersetzer der Karte kopiert jeden Aufruf aus
	if (lk == 17 || lk == 33 || lk == 35 || lk == 41) { if (lk == 35) s.c = g * (0.5 + 0.7 * step(0.5, fract(i.uv.y * 9.0 + i.uv.x * 1.5))); stoffTuch(s, i, lk == 41 ? i.uv.yx : vec2(i.p.z, i.p.x + i.p.y), 0.019, 0.9); }
	else if (lk == 8 || lk == 30) { if (lk == 30) s.c = g; stoffKnochen(s, i, laengs(i), lk == 8 ? 0.12 : 0.08, lk == 8 ? 0.9 : 0.6); }
	else if (lk == 9 || lk == 38) stoffHaut(s, i, lk == 9 ? 0.09 : 0.05, 0.9);
	if (lk == 8) { s.c = mix(s.c, s.c * vec3(0.34, 0.26, 0.21), stufe(0.46, 0.72, v.w) * 0.75); s.c *= vec3(0.86, 0.84, 0.86); tiefe(s, i, 0.75); riss_ = vec2(1.3, 0.030); return; }
	if (lk == 9) { // Fleisch: gespannt, vernarbt, mit Adern, in denen das Wesen brennt
		vec4 f = wolke(i.p * vec3(2.6, 2.6, 0.8)); float faser = grat(f.w, 0.05) * stufe(0.40, 0.62, w.w); s.c = mix(s.c, s.c * vec3(0.34, 0.20, 0.22), faser * 0.75); float narbe = grat(wolke(i.p * 1.1 + 13.0).w, 0.012) * stufe(0.5, 0.62, v.w); s.c = mix(s.c, s.c * 1.7 + vec3(0.05, 0.03, 0.03), narbe * 0.6); s.c = mix(s.c, mix(s.c, g * g * 2.2, 0.6), stufe(0.50, 0.66, v.w) * 0.5); tiefe(s, i, 0.68); s.haut = 0.4; s.rau = mix(s.rau, 0.34, stufe(0.5, 0.7, f.w)); riss_ = vec2(1.5, 0.018); return; }
	if (lk == 10) { float f = stoffRinde(s, i, vec3(0.12, 0.05, 1.0), 0.17, 0.5); s.c = mix(s.c, g * 0.30, f * 0.7); stoffMoos(s, i, 0.08, 0.16); tiefe(s, i, 0.7); s.glut += i.arg.rgb * f * stufe(0.50, 0.70, w.w) * (0.08 + 0.9 * glut_); return; }
	if (lk == 11) { s.c = g * (0.85 + 0.3 * w.w); stoffMetall(s, i, 0.16, 0.85); stoffRost(s, i, 0.22, 0.42); s.c = mix(s.c, vec3(0.42, 0.38, 0.34), stufe(0.45, 0.9, i.kante) * 0.55); s.metall *= 0.85; tiefe(s, i, 0.65); riss_ = vec2(1.9, 0.020); return; }
	if (lk == 12) { stoffMetall(s, i, 0.14, 0.7); float gr = stufe(0.42, 0.70, v.w * 0.8 + 0.2 * w.w - i.kante * 0.2); s.c = mix(s.c, mix(ton(0x1f4a40), ton(0x6aa58c), v.w), gr * 0.7); s.metall *= 1.0 - 0.8 * gr; s.rau = mix(s.rau, 0.65, gr); tiefe(s, i, 0.65); riss_ = vec2(1.8, 0.022); return; }
	if (lk == 13) { stoffEis(s, i, 0.55, 0.6); s.c = mix(s.c, g, 0.35); s.c *= 0.50 + 0.65 * stufe(0.30, 0.68, v.w); s.c = mix(s.c, vec3(0.62, 0.72, 0.80), stufe(0.60, 0.74, w.w) * satt(s.n.z) * 0.5); s.klar = max(s.klar, 0.25); s.glut += g * 0.05; tiefe(s, i, 0.4); riss_ = vec2(1.6, 0.020); return; }
	if (lk == 14) { stoffKristall(s, i, 0.45, i.arg.rgb * (0.05 + 0.35 * glut_)); return; }
	if (lk == 15) { // Schlacke: erkaltete Schollen, blasig, mit Russ. Glut steht nur in den Fugen der Zone
		vec3 q = i.p / bU; vec4 z = zelleNah(q * 1.35 + w.xyz * 0.10, feld(i, 0.5 * bU)); float fuge = stufe(0.045 + 0.065 * v.w, 0.01, z.y), bl = stufe(0.62, 0.72, korn(q * 5.0).w); s.c = g * (0.42 + 0.75 * z.z) * (0.8 + 0.4 * v.w); s.c = mix(s.c, ton(0x6d665e) * 0.8, stufe(0.35, 0.8, z.x * 0.5 + v.w * 0.6) * 0.35); s.c *= 1.0 - 0.72 * fuge - 0.4 * bl; beule(s, i, bU * (0.10 * stufe(0.0, 0.22, z.y) + 0.05 * z.z - 0.03 * bl)); s.rau = mix(0.55, 0.9, v.w); s.c = mix(s.c, vec3(0.32, 0.30, 0.30), stufe(0.45, 0.9, i.kante) * 0.5); tiefe(s, i, 0.6);
		float h = stufe(0.12, 0.85, bZone + (w.w - 0.5) * 0.9), p = 0.35 + 0.8 * puls(i.zeit * 0.42 + bZone * 0.9); vec3 gl = i.arg.rgb * i.arg.rgb; float kern = stufe(0.018 + 0.055 * h * v.w, 0.004, z.y); s.glut += (gl * fuge * h * (0.16 + 0.75 * glut_ * p) + mix(gl, vec3(1.0, 0.72, 0.30), 0.45) * kern * h * (0.4 + 2.4 * glut_ * p) + gl * stufe(0.26, 0.02, z.y) * h * 0.09 * glut_ * p) * (0.45 + 0.75 * v.w); return; }
	if (lk == 16) { // Deckkraft der Ecke: 1 gewoehnlich, 0.7 feine blasse Haarrisse, 0.4 grobe Spruenge, in einzelnen steht Licht
		bool fein = abs(i.c.a - 0.7) < 0.04, grob = abs(i.c.a - 0.4) < 0.04; vec3 vorher = s.c; float r = stoffStein(s, i, fein ? 0.15 : grob ? 1.35 : 0.45, fein ? 0.30 : 0.85); if (fein) s.c = mix(s.c, vorher, 0.45); if (grob) { float an = stufe(0.50, 0.60, wolke(i.p * 0.33 + 21.0).w); s.c = mix(s.c, vorher, 0.30); s.glut += i.arg.rgb * r * an * (6.0 + 9.0 * glut_); }
	 s.c = mix(s.c, s.c * 1.5, stufe(0.35, 0.8, i.kante) * 0.5); if (!fein) { float pore = stufe(0.60, 0.70, wolke(i.p * 4.3 + 9.0).w) * stufe(0.42, 0.60, wolke(i.p * 0.9 + 33.0).w); s.c *= (1.0 - 0.62 * pore) * (0.80 + 0.34 * v.w); } /* Poren in Gruppen, dunkel bis auf den Grund */ tiefe(s, i, 0.65); s.glut += i.arg.rgb * r * (0.06 + 1.1 * glut_) * stufe(0.45, 0.65, w.w) * (bWes < 0 ? 1.0 : bZone * bZone); riss_ = vec2(2.1, 0.022); return; }
	if (lk == 17 || lk == 33) { // Tuch: Bahnen mit zerrissenem Saum und Loechern
		vec2 q = lk == 33 ? i.uv : vec2(i.p.z * 0.25, i.p.y + i.p.x); float falte = sin(q.y * 9.0 + w.w * 5.0 + q.x * 1.5); s.c *= 0.78 + 0.26 * falte; s.c = mix(s.c, s.c * 0.38, stufe(0.35, 1.0, q.x) * (0.35 + 0.5 * v.w));
		if (lk == 33) { float x = q.x, riss = zuf(vec2(floor(q.y * 5.0), 3.0)); float saum = 1.0 - 0.16 * riss - 0.13 * wolke(i.p * 1.9).w - 0.06 * korn(i.p * 6.0).w; s.a *= fetzenrand(x, saum, v.w + 0.20 * x); float rand_ = stufe(0.10, 0.0, saum - x) + stufe(0.68, 0.735, v.w + 0.20 * x); s.c = mix(s.c, s.c * 0.3, satt(rand_) * 0.8); s.glut += i.arg.rgb * stufe(0.05, 0.0, saum - x) * 0.35 * glut_; s.klar = 0.35; s.durch = s.c * 2.0; } return; }
	if (lk == 18) { stoffSand(s, i, 0.10, 0.8); tiefe(s, i, 0.5); riss_ = vec2(1.4, 0.026); return; }
	if (lk == 19 || lk == 39) { // Wasser: Straehnen laufen herab, Schaum auf den Kaemmen, unten Gischt
		float hoch = lk == 39 ? satt(i.p.z / 6.0) : 0.6; vec3 p = vec3(i.p.xy * 1.1, i.p.z * 0.25 + i.zeit * (lk == 39 ? 0.85 : 0.35)); vec4 a = wolke(p), b = wolke(p * vec3(2.9, 2.9, 1.7) + 4.0); float schaum = stufe(0.56, 0.74, a.w * 0.62 + b.w * 0.42 + (lk == 39 ? 0.18 * (1.0 - hoch) : 0.0)); vec3 tief = lk == 39 ? mix(ton(0x06262f), ton(0x1d7078), a.w) : mix(ton(0x031519), g * 0.55, a.w); s.c = mix(tief, tief * 2.0, stufe(0.45, 0.65, b.w) * 0.6); schaum *= lk == 39 ? 1.0 : 0.45; float ink = step(i.arg.b * 2.0, i.arg.r); if (ink > 0.5) { s.c = mix(ton(0x04060e), ton(0x15225c), a.w * a.w) * (0.7 + 0.8 * stufe(0.45, 0.65, b.w)); schaum *= 0.16; } s.c = mix(s.c, mix(ton(0xc3d6d0), ton(0x6f86c8), ink), schaum * 0.9); s.rau = mix(0.06, 0.55, schaum); s.klar = mix(0.3, 0.75, ink) * (1.0 - schaum); s.metall = 0.0; hub(s, i, a.xyz * 0.10 + b.xyz * 0.05); s.glut += i.arg.rgb * (0.01 + 0.10 * glut_) * stufe(0.46, 0.62, a.w) * (1.0 - schaum); return; }
	if (lk == 20) { vec3 ax = laengs(i); float f = pinsel(i.p, ax, 0.10); s.c = g * (0.45 + 1.1 * f); hub(s, i, korn(streck(i.p, ax, 9.0) / 0.10).xyz * 0.25); s.c = mix(s.c, s.c * 0.35, stufe(0.55, 0.75, v.w) * 0.5); s.rau = 0.72; tiefe(s, i, 0.75); riss_ = vec2(1.5, 0.020); return; }
	if (lk == 21) { // Papier: Fasern, Knicke, Tuschezeichen, Brandstellen
		float faser = pinsel(i.p, vec3(0.3, 0.9, 0.3), 0.05); s.c = g * (0.86 + 0.22 * faser); float knick = grat(wolke(i.p * 0.8 + 3.0).w, 0.020); s.c *= 1.0 - 0.35 * knick; vec4 z = zelle(i.p * 0.75); float ruhig = stufe(0.44, 0.52, g.r); float tu = (1.0 - 0.94 * ruhig) * step(0.30, z.z) * stufe(0.53, 0.57, wolke(i.p * vec3(2.6, 2.6, 1.1) + z.z * 30.0).w) * stufe(0.05, 0.12, z.y); s.c = mix(s.c, ton(0x120f14), tu * 0.88); s.c = mix(s.c, s.c * vec3(0.42, 0.26, 0.16), stufe(0.60, 0.74, v.w) * mix(0.7, 0.16, ruhig)); s.rau = 0.8; s.klar = 0.3; s.durch = s.c * 2.0; tiefe(s, i, 0.55); s.glut += i.arg.rgb * tu * (0.05 + 1.0 * glut_) * stufe(0.45, 0.6, w.w); return; }
	if (lk == 30) { float t = stufe(0.0, 0.8, abs(i.uv.y)); s.c = mix(s.c, s.c * vec3(0.36, 0.22, 0.16), stufe(0.50, 0.72, v.w) * 0.55); s.rau = 0.28; tiefe(s, i, 0.6); return; }
	if (lk == 31) { float f = 0.78 + 0.22 * korn(i.p * 3.0 + vec3(0.0, 0.0, -i.zeit * 1.3)).w; float n = satt(dot(s.n, i.v)); s.c = i.arg.rgb * 0.2; vec3 gq = i.arg.rgb * i.arg.rgb; vec4 st = wolke(i.p * 1.3 + vec3(0.0, 0.0, -i.zeit * 0.25)); f *= 0.42 + 0.75 * stufe(0.35, 0.62, st.w) + 0.35 * grat(st.w, 0.03); s.glut += mix(gq * 0.40, gq * 1.05 + i.arg.rgb * 0.10, n * n * n) * f * (0.50 + 0.9 * glut_) * min(g.x, 1.0); s.rau = 0.5; return; }
	if (lk == 32) { s.c = vec3(0.006, 0.004, 0.005); s.rau = 0.95; s.glut += i.arg.rgb * 0.05 * glut_ * stufe(0.45, 0.75, v.w); return; }
	if (lk == 34) { stoffMembran(s, i, laengs(i), 0.5, 0.8); float x = i.uv.x; float loch = step(0.76, v.w + 0.12 * x); float saum = 1.0 - 0.14 * wolke(i.p * 1.6 + 9.0).w - 0.10 * abs(sin(i.uv.y * 14.0)); s.a *= (1.0 - loch) * step(x, saum); s.c *= 0.85; s.klar = 0.5; s.durch = s.c * 2.0; riss_ = vec2(1.8, 0.016); return; }
	if (lk == 35) { s.rau = 0.85; tiefe(s, i, 0.6); return; }
	if (lk == 36) { // Feder: schmal, harte Spitze, Schaft, aussen gerissen
		float x = i.uv.x, q = abs(i.uv.y), sch = stufe(0.12, 0.04, q); float ast_ = sin((x * 34.0 - q * 9.0) + g.r * 20.0); s.c = g * (0.70 + 0.22 * ast_) * mix(1.15, 0.42, x); float kerbe = step(0.80, zuf(vec2(floor(x * 13.0 - q * 3.0), floor(g.r * 91.0)))) * step(0.45, q); s.a *= 1.0 - kerbe; s.c = mix(s.c, g * 1.9 + 0.04, sch * 0.8); s.rau = 0.34; s.schimmer = i.arg.rgb * 0.10; s.klar = 0.18; s.durch = s.c * 2.0; s.glut += i.arg.rgb * (sch * 0.10 + stufe(0.86, 1.0, x) * 0.55) * glut_; return; }
	if (lk == 37) { // Bluetenblatt: Adern zum Rand, dunkler Grund, angefressen
		float x = i.uv.x, q = i.uv.y; float ader = stufe(0.24, 0.02, abs(fract(q * 5.0 + sign(q) * x * 0.9) - 0.5)); s.c = g * mix(0.35, 1.35, x) * (0.85 + 0.3 * w.w); s.c = mix(s.c, s.c * 0.45, ader * 0.7); s.c = mix(s.c, ton(0x1a0a08), stufe(0.86, 1.0, x + 0.10 * v.w) * 0.8); s.a *= 1.0 - step(0.80, v.w + 0.10 * x); s.rau = 0.38; s.haut = 0.4; s.klar = 0.35; s.durch = s.c * 2.0; s.glut += i.arg.rgb * ader * (0.03 + 0.35 * glut_) * (1.0 - x); return; }
	if (lk == 42) { // Galle: zaeh und nass, Licht steht darin, Blasen steigen, dunkle Schlieren ziehen nach unten
		vec4 a = wolke(i.p * vec3(0.9, 0.9, 0.45) + vec3(0.0, 0.0, i.zeit * 0.05)), b = wolke(i.p * vec3(2.4, 2.4, 1.1) + a.xyz * 0.6 + vec3(0.0, 0.0, i.zeit * 0.11)); float n = satt(dot(s.n, i.v)); vec3 hin = i.p - i.v * 0.35; vec4 z = zelle(hin * 1.7 + vec3(0.0, 0.0, -i.zeit * 0.16)), zz = zelle(i.p * 4.3 + vec3(3.0, 1.0, -i.zeit * 0.24)); float da = step(0.45, z.z), ring = da * stufe(0.17, 0.25, z.x) * stufe(0.33, 0.26, z.x), innen = da * stufe(0.25, 0.10, z.x), perl = step(0.62, zz.z) * stufe(0.24, 0.14, zz.x);
		float dick = stufe(0.30, 0.72, a.w * 0.6 + b.w * 0.45), schl = grat(b.w, 0.045) * stufe(0.35, 0.6, a.w), pul = 0.55 + 0.45 * puls(i.zeit * 0.36 + a.w * 0.5); vec3 gl = i.arg.rgb * i.arg.rgb; s.c = mix(g * vec3(1.10, 0.95, 0.70), g * vec3(0.22, 0.12, 0.08), dick * 0.85); s.c = mix(s.c, s.c * 0.25, schl * 0.7); s.c = mix(s.c, ton(0xf2c878), (ring * 0.45 + perl * 0.35) * (0.4 + 0.6 * n));
		s.glut += gl * (pow(n, 1.6) * (1.0 - 0.85 * dick) * 0.62 * pul + innen * 0.30 * pul + ring * 0.12 + (1.0 - n) * 0.05) * (0.35 + 0.75 * glut_); s.rau = mix(0.05, 0.20, b.w); s.metall = 0.0; s.klar = 0.55; s.durch = g * 1.6; hub(s, i, a.xyz * 0.16 + b.xyz * 0.10 + (ring + perl) * i.pn * 0.0); return; }
	if (lk == 38) { // Trommelfell: gespannt, Abdruecke der Schlaege, in der Mitte durchgeschlagen und gluehend
		vec4 f = wolke(i.p * 0.9 + 2.0); s.c = g * (0.62 + 0.6 * f.w); float r = grat(wolke(i.p * 1.2).w, 0.02) * stufe(0.45, 0.6, f.w); s.c = mix(s.c, s.c * 0.2, r); s.c = mix(s.c, s.c * vec3(0.45, 0.28, 0.22), stufe(0.50, 0.66, v.w) * 0.7); s.klar = 0.4; s.durch = s.c * 2.0; s.haut = 0.5; s.glut += i.arg.rgb * (r * (0.15 + 1.6 * glut_) + 0.05 * glut_); return; }
	if (lk == 40) { float x = satt(i.uv.x), f = korn(vec3(i.uv.x * 3.0, i.uv.y * 9.0, g.r * 40.0)).w; s.c = g * mix(0.45, 1.35, x) * (0.6 + 0.8 * f); s.rau = 0.45; s.fell = 0.4; s.haut = 0.2; tiefe(s, i, 0.5); s.c = mix(s.c, mix(ton(0xcfd8e2), ton(0x5b5652), step(0.0, i.arg.r - i.arg.b)), stufe(0.7, 1.0, x) * 0.45); return; } // Straehnen: Wurzel dunkel, Spitze bereift oder versengt
	if (lk == 41) { float x = i.uv.y; s.c = mix(s.c, s.c * vec3(0.32, 0.20, 0.14), stufe(0.48, 0.70, v.w)); float rand_ = stufe(0.55, 1.0, abs(i.uv.x)); s.c *= 1.0 - 0.55 * rand_; tiefe(s, i, 0.75); return; } // Bandage, Riemen: fleckig
	s.c = g; s.rau = 0.7;
}
// Was nur der Leib hat: Rueckenschwarte, Bauchfalten, Narben, Schmutz, Belag des Wesens
void look(inout Surf s, in SkinIn i) {
	int lk = i.look; if (lk == 0) lk = i.mat == 22 || i.mat == 21 ? 31 : 9; vec3 g = i.c.rgb; float kalt = stufe(0.12, 0.35, i.arg.b - i.arg.r), heiss = stufe(0.25, 0.5, i.arg.r - i.arg.b); float ob = i.pn.z;
	bool leib = lk >= 48; if (leib) { bU = max(0.3, floor(i.uv.x) * 0.1); bBauch = satt((fract(i.uv.x) - 0.01) / 0.98); bWes = int(floor(i.uv.y)); bZone = satt((fract(i.uv.y) - 0.01) / 0.98); lk -= 40; }
	grund(s, i, lk); // nur ein Aufruf: der Uebersetzer kopiert ihn sonst zweimal aus
	if (!leib) { if (lk <= 30) { s.glut *= lk == 14 ? 0.8 : 0.22; vec4 n = wolke(i.p * 1.7 + 3.0); float o = stufe(0.30, 0.75, ob + (n.w - 0.5) * 1.1); if (lk < 30) s.c = mix(s.c, mix(ton(0xb8bfca), ton(0x6e6862), heiss), o * (0.62 * kalt * (lk <= 16 ? 1.0 : 0.0) + 0.30 * heiss)); s.c = mix(s.c, s.c * vec3(0.55, 0.50, 0.48), stufe(0.56, 0.72, n.w) * 0.6); } return; } // Teile: leichter Belag, kein Riss
	vec3 q = i.p / bU; vec4 w = wolke(q * 0.55 + 2.0), v = wolke(q * 2.1), k = korn(q * 7.0); float rk = 1.0 - bBauch; bool hart = lk == 13 || lk == 14 || lk == 15 || lk == 16 || lk == 19;
	if (riss_.y > 0.0) risse(s, i, riss_.x, riss_.y, 0.0); vec3 vor = s.c;
	if (!hart) { // Ruecken: Schwarte aus Hoeckern, dunkel in den Fugen. Bauch: gespannt, hell, quer gefaltet
		vec4 z = zelleNah(q * 1.9 + v.xyz * 0.06, feld(i, 0.35 * bU)); float hoeck = stufe(0.0, 0.26, z.y), da = stufe(0.35, 0.75, rk + (w.w - 0.5) * 0.5); s.c = mix(s.c, s.c * mix(vec3(0.22, 0.20, 0.24), vec3(1.05 + 0.5 * z.z), hoeck), da * 0.85); beule(s, i, bU * da * (0.11 * hoeck * (0.4 + z.z) + 0.02 * k.w));
		float f = abs(sin(q.z * 4.6 + w.w * 5.0 + q.y * q.y * 0.35)), fa = stufe(0.30, 0.02, f) * bBauch; s.c = mix(s.c, s.c * vec3(1.45, 1.36, 1.25) + 0.012, bBauch * 0.55); s.c = mix(s.c, s.c * vec3(0.30, 0.22, 0.22), fa * 0.75); beule(s, i, bU * bBauch * 0.05 * stufe(0.0, 0.5, f)); }
	{ vec3 a = normalize(vec3(0.5, 0.35, -0.8)); float n = grat(korn(streck(q, a, 5.0) * 1.1 + 31.0).w, 0.020) * stufe(0.60, 0.70, wolke(q * 0.35 + 11.0).w); s.c = mix(s.c, vor * vec3(1.9, 1.5, 1.4) + vec3(0.05, 0.03, 0.03), n * (hart ? 0.25 : 0.8)); } // alte Schnitte
	float o = stufe(0.20, 0.62, ob + (v.w - 0.5) * 1.2 + (w.w - 0.5) * 0.5), saum = stufe(0.0, 0.5, o) * stufe(1.0, 0.5, o);
	if (bWes == 0) { s.c = mix(s.c, ton(0x8d857c) * (0.6 + 0.5 * k.w), o * 0.70); s.rau = mix(s.rau, 0.95, o); s.glut *= 1.0 - 0.6 * o; } // Asche
	else if (bWes == 1) { vec3 reif = ton(0xdfe8f0) * (0.72 + 0.30 * k.w); s.c = mix(s.c, reif, o * 0.92); s.rau = mix(s.rau, 0.75, o); s.klar *= 1.0 - o; beule(s, i, bU * 0.10 * o); float z = stufe(0.62, 0.80, v.w) * stufe(0.2, -0.6, ob); s.c = mix(s.c, reif, z * 0.35); s.glut += vec3(0.25, 0.45, 0.65) * saum * 0.04; } // Schnee und Reif
	else if (bWes == 2 || bWes == 3) { float nass = stufe(0.42, 0.70, wolke(vec3(q.xy * 2.2, q.z * 0.35 + i.zeit * 0.12)).w); s.c *= 1.0 - 0.35 * nass; s.rau = mix(s.rau, 0.10, nass * 0.85); s.glanz = max(s.glanz, 0.5 + 0.5 * nass); if (bWes == 3) s.c = mix(s.c, ton(0xa8a894), stufe(0.66, 0.76, v.w) * 0.55 * rk); } // Regen, Meerwasser, Salz und Pocken
	else if (bWes == 4) { s.c = mix(s.c, mix(ton(0x2f3d1c), ton(0x6b7a34), k.w), o * 0.75 + 0.35 * stufe(0.60, 0.74, w.w) * rk); s.rau = mix(s.rau, 0.95, o); } // Moos und Flechte
	else if (bWes == 5) { float r = sin(q.x * 9.0 + q.y * 5.0 + v.w * 7.0) * 0.5 + 0.5; s.c = mix(s.c, ton(0xcda870) * (0.62 + 0.45 * r), o * 0.85); s.rau = mix(s.rau, 0.95, o); beule(s, i, bU * 0.03 * r * o); } // Sandwehen
	else if (bWes == 9) { vec3 rost = mix(ton(0x4a2412), ton(0x9a5626), k.w); s.c = mix(s.c, rost, stufe(0.55, 0.72, v.w * 0.7 + w.w * 0.3) * 0.7); s.metall *= 0.7; } // Rost
	else if (bWes == 7 || bWes == 6) { s.schimmer = i.arg.rgb * 0.18; s.c = mix(s.c, s.c * 1.5 + 0.02, o * 0.4); }
	else s.c = mix(s.c, ton(0x77705f) * (0.6 + 0.5 * k.w), o * 0.45); // Staub
}
#endif
