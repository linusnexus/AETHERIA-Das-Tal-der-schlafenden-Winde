// Haut aller Hueter aus dem Baukasten. Fassung: 8 + Stoff (BauLeib.h), ab 30 feste Teile. Farbe kommt aus der Ecke (c.rgb, linear), Glut aus arg (rgb, Staerke 0..2)
#define SKIN_LOCH
#define SKIN_DUAL
#define SKIN_LIFT
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) {
	if (fassung == 33) { float t = uv.x * uv.x, ph = p.y * 1.3 + p.x * 0.9; return p + n * (sin(zeit * 1.7 + ph) * 0.20 + sin(zeit * 3.9 + ph * 2.3) * 0.07) * t + vec3(sin(zeit * 0.9 + p.z * 0.4), cos(zeit * 0.8 + p.z * 0.5), 0.0) * 0.12 * t; }
	if (fassung == 39) { float w = atan(p.y, p.x); return p + n * (sin(w * 5.0 - p.z * 1.6 + zeit * 4.2) * 0.16 + sin(w * 9.0 + p.z * 2.7 - zeit * 6.1) * 0.07); }
	if (fassung == 34) return p + n * sin(zeit * 2.3 + uv.x * 5.0) * 0.05 * uv.x;
	if (fassung == 38) return p + n * sin(zeit * 60.0) * 0.012 * arg.w;
	if (fassung == 37) return p + n * sin(zeit * 1.2 + p.x * 0.7 + p.y * 0.9) * 0.07 * uv.x;
	return p; }
#endif
float zuf(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec3 laengs(in SkinIn i) { vec2 ux = dFdx(i.uv), uy = dFdy(i.uv); vec3 px = dFdx(i.p), py = dFdy(i.p); vec3 a = (py * ux.x - px * uy.x) * sign(ux.x * uy.y - ux.y * uy.x); float l = length(a); return l > 1e-9 ? a / l : vec3(0.0, 0.0, 1.0); }
void tiefe(inout Surf s, in SkinIn i, float k) { s.c *= mix(1.0 - k, 1.08, stufe(-0.7, 0.25, i.kante)); } // Fugen dunkel, Kanten frei
void risse(inout Surf s, in SkinIn i, float gr, float breit, float menge) { // Risse, aus denen die Glut des Wesens kommt; sie wandert von innen nach aussen
	vec4 w = wolke(i.p / gr), v = wolke(i.p / gr * 0.31 + 7.0); float wo = stufe(0.74 - menge, 0.88 - menge, v.w); float r = grat(w.w, breit) * wo, hof = grat(w.w, breit * 4.0) * wo; float p = 0.45 + 0.55 * puls(i.zeit * 0.55 - i.p.z * 0.09); float g = i.arg.w;
	s.c = mix(s.c, s.c * 0.10, r); vec3 gl = i.arg.rgb * i.arg.rgb; s.glut += gl * (r * (0.10 + 1.5 * g * p) + hof * 0.07 * g * p); }
void look(inout Surf s, in SkinIn i) {
	int lk = i.look; vec3 g = i.c.rgb; float glut_ = i.arg.w; if (lk == 0) lk = i.mat == 22 || i.mat == 21 ? 31 : 9; vec4 w = wolke(i.p * 0.55), v = wolke(i.p * 2.3 + 5.0); s.c = g * (0.82 + 0.36 * w.w);
	if (lk == 8) { stoffKnochen(s, i, laengs(i), 0.12, 0.9); s.c = mix(s.c, s.c * vec3(0.42, 0.30, 0.22), stufe(0.52, 0.75, v.w) * 0.6); tiefe(s, i, 0.65); risse(s, i, 1.3, 0.030, 0.14); return; }
	if (lk == 9) { // Fleisch: gespannt, vernarbt, mit Adern, in denen das Wesen brennt
		stoffHaut(s, i, 0.09, 0.9); vec4 f = wolke(i.p * vec3(2.6, 2.6, 0.8)); float faser = grat(f.w, 0.05) * stufe(0.40, 0.62, w.w); s.c = mix(s.c, s.c * vec3(0.34, 0.20, 0.22), faser * 0.75); float narbe = grat(wolke(i.p * 1.1 + 13.0).w, 0.012) * stufe(0.5, 0.62, v.w); s.c = mix(s.c, s.c * 1.7 + vec3(0.05, 0.03, 0.03), narbe * 0.6); s.c = mix(s.c, mix(s.c, g * g * 2.2, 0.6), stufe(0.50, 0.66, v.w) * 0.5); tiefe(s, i, 0.68); s.haut = 0.4; s.rau = mix(s.rau, 0.34, stufe(0.5, 0.7, f.w)); risse(s, i, 1.5, 0.018, 0.20); return; }
	if (lk == 10) { float f = stoffRinde(s, i, vec3(0.12, 0.05, 1.0), 0.17, 0.5); s.c = mix(s.c, g * 0.30, f * 0.7); stoffMoos(s, i, 0.08, 0.16); tiefe(s, i, 0.7); s.glut += i.arg.rgb * f * stufe(0.50, 0.70, w.w) * (0.08 + 0.9 * glut_); return; }
	if (lk == 11) { s.c = g * (0.85 + 0.3 * w.w); stoffMetall(s, i, 0.16, 0.85); stoffRost(s, i, 0.22, 0.42); s.c = mix(s.c, vec3(0.42, 0.38, 0.34), stufe(0.45, 0.9, i.kante) * 0.55); s.metall *= 0.85; tiefe(s, i, 0.65); risse(s, i, 1.9, 0.020, 0.10); return; }
	if (lk == 12) { stoffMetall(s, i, 0.14, 0.7); float gr = stufe(0.42, 0.70, v.w * 0.8 + 0.2 * w.w - i.kante * 0.2); s.c = mix(s.c, mix(ton(0x1f4a40), ton(0x6aa58c), v.w), gr * 0.7); s.metall *= 1.0 - 0.8 * gr; s.rau = mix(s.rau, 0.65, gr); tiefe(s, i, 0.65); risse(s, i, 1.8, 0.022, 0.12); return; }
	if (lk == 13) { stoffEis(s, i, 0.55, 0.6); s.c = mix(s.c, g, 0.35); s.klar = max(s.klar, 0.25); s.glut += g * 0.05; tiefe(s, i, 0.4); risse(s, i, 1.6, 0.020, 0.16); return; }
	if (lk == 14) { stoffKristall(s, i, 0.45, i.arg.rgb * (0.05 + 0.35 * glut_)); return; }
	if (lk == 15) { stoffGlut(s, i, 0.42, 0.12 + 0.30 * glut_); s.c = mix(s.c, g, 0.25); tiefe(s, i, 0.5); return; }
	if (lk == 16) { float r = stoffStein(s, i, 0.45, 0.85); s.c = mix(s.c, s.c * 1.5, stufe(0.35, 0.8, i.kante) * 0.5); tiefe(s, i, 0.65); s.glut += i.arg.rgb * r * (0.06 + 1.1 * glut_) * stufe(0.45, 0.65, w.w); risse(s, i, 2.1, 0.022, 0.12); return; }
	if (lk == 17 || lk == 33) { // Tuch: Bahnen mit zerrissenem Saum und Loechern
		vec2 q = lk == 33 ? i.uv : vec2(i.p.z * 0.25, i.p.y + i.p.x); stoffTuch(s, i, vec2(i.p.z, i.p.x + i.p.y), 0.018, 0.9); float falte = sin(q.y * 9.0 + w.w * 5.0 + q.x * 1.5); s.c *= 0.78 + 0.26 * falte; s.c = mix(s.c, s.c * 0.38, stufe(0.35, 1.0, q.x) * (0.35 + 0.5 * v.w));
		if (lk == 33) { float x = q.x, riss = zuf(vec2(floor(q.y * 5.0), 3.0)); float saum = 1.0 - 0.16 * riss - 0.13 * wolke(i.p * 1.9).w - 0.06 * korn(i.p * 6.0).w; s.a *= step(x, saum); float loch = stufe(0.735, 0.745, v.w + 0.20 * x); s.a *= 1.0 - step(0.5, loch); float rand_ = stufe(0.10, 0.0, saum - x) + stufe(0.68, 0.735, v.w + 0.20 * x); s.c = mix(s.c, s.c * 0.3, satt(rand_) * 0.8); s.glut += i.arg.rgb * stufe(0.05, 0.0, saum - x) * 0.35 * glut_; s.klar = 0.35; s.durch = s.c * 2.0; } return; }
	if (lk == 18) { stoffSand(s, i, 0.10, 0.8); tiefe(s, i, 0.5); risse(s, i, 1.4, 0.026, 0.18); return; }
	if (lk == 19 || lk == 39) { // Wasser: Straehnen laufen herab, Schaum auf den Kaemmen, unten Gischt
		float hoch = lk == 39 ? satt(i.p.z / 6.0) : 0.6; vec3 p = vec3(i.p.xy * 1.1, i.p.z * 0.25 + i.zeit * (lk == 39 ? 0.85 : 0.35)); vec4 a = wolke(p), b = wolke(p * vec3(2.9, 2.9, 1.7) + 4.0); float schaum = stufe(0.56, 0.74, a.w * 0.62 + b.w * 0.42 + (lk == 39 ? 0.18 * (1.0 - hoch) : 0.0)); vec3 tief = lk == 39 ? mix(ton(0x06262f), ton(0x1d7078), a.w) : mix(ton(0x031519), g * 0.55, a.w); s.c = mix(tief, tief * 2.0, stufe(0.45, 0.65, b.w) * 0.6); schaum *= lk == 39 ? 1.0 : 0.45; s.c = mix(s.c, ton(0xc3d6d0), schaum * 0.9); s.rau = mix(0.06, 0.55, schaum); s.klar = 0.3 * (1.0 - schaum); s.metall = 0.0; hub(s, i, a.xyz * 0.10 + b.xyz * 0.05); s.glut += i.arg.rgb * (0.01 + 0.10 * glut_) * stufe(0.46, 0.62, a.w) * (1.0 - schaum); return; }
	if (lk == 20) { vec3 ax = laengs(i); float f = pinsel(i.p, ax, 0.10); s.c = g * (0.45 + 1.1 * f); hub(s, i, korn(streck(i.p, ax, 9.0) / 0.10).xyz * 0.25); s.c = mix(s.c, s.c * 0.35, stufe(0.55, 0.75, v.w) * 0.5); s.rau = 0.72; tiefe(s, i, 0.75); risse(s, i, 1.5, 0.020, 0.16); return; }
	if (lk == 21) { // Papier: Fasern, Knicke, Tuschezeichen, Brandstellen
		float faser = pinsel(i.p, vec3(0.3, 0.9, 0.3), 0.05); s.c = g * (0.86 + 0.22 * faser); float knick = grat(wolke(i.p * 0.8 + 3.0).w, 0.020); s.c *= 1.0 - 0.35 * knick; vec4 z = zelle(i.p * 0.75); float tu = step(0.45, z.z) * stufe(0.56, 0.60, wolke(i.p * vec3(2.6, 2.6, 1.1) + z.z * 30.0).w) * stufe(0.05, 0.12, z.y); s.c = mix(s.c, ton(0x120f14), tu * 0.88); s.c = mix(s.c, s.c * vec3(0.42, 0.26, 0.16), stufe(0.60, 0.74, v.w) * 0.7); s.rau = 0.8; s.klar = 0.3; s.durch = s.c * 2.0; tiefe(s, i, 0.55); s.glut += i.arg.rgb * tu * (0.05 + 1.0 * glut_) * stufe(0.45, 0.6, w.w); return; }
	if (lk == 30) { float t = stufe(0.0, 0.8, abs(i.uv.y)); s.c = g; stoffKnochen(s, i, laengs(i), 0.08, 0.6); s.c = mix(s.c, s.c * vec3(0.36, 0.22, 0.16), stufe(0.50, 0.72, v.w) * 0.55); s.rau = 0.28; tiefe(s, i, 0.6); return; }
	if (lk == 31) { float f = 0.78 + 0.22 * korn(i.p * 3.0 + vec3(0.0, 0.0, -i.zeit * 1.3)).w; float n = satt(dot(s.n, i.v)); s.c = i.arg.rgb * 0.2; vec3 gq = i.arg.rgb * i.arg.rgb; s.glut += mix(gq * 0.7, gq * 1.5 + 0.12, n * n * n) * f * (0.35 + 1.3 * glut_); s.rau = 0.5; return; }
	if (lk == 32) { s.c = vec3(0.006, 0.004, 0.005); s.rau = 0.95; s.glut += i.arg.rgb * 0.05 * glut_ * stufe(0.45, 0.75, v.w); return; }
	if (lk == 34) { stoffMembran(s, i, laengs(i), 0.5, 0.8); float x = i.uv.x; float loch = step(0.76, v.w + 0.12 * x); float saum = 1.0 - 0.14 * wolke(i.p * 1.6 + 9.0).w - 0.10 * abs(sin(i.uv.y * 14.0)); s.a *= (1.0 - loch) * step(x, saum); s.c *= 0.85; s.klar = 0.5; s.durch = s.c * 2.0; risse(s, i, 1.8, 0.016, 0.18); return; }
	if (lk == 35) { s.c = g * (0.5 + 0.7 * step(0.5, fract(i.uv.y * 9.0 + i.uv.x * 1.5))); stoffTuch(s, i, vec2(i.p.z, i.p.x + i.p.y), 0.02, 0.9); s.rau = 0.85; tiefe(s, i, 0.6); return; }
	if (lk == 36) { // Feder: schmal, harte Spitze, Schaft, aussen gerissen
		float x = i.uv.x, q = abs(i.uv.y), sch = stufe(0.12, 0.04, q); float ast_ = sin((x * 34.0 - q * 9.0) + g.r * 20.0); s.c = g * (0.70 + 0.22 * ast_) * mix(1.15, 0.42, x); float kerbe = step(0.80, zuf(vec2(floor(x * 13.0 - q * 3.0), floor(g.r * 91.0)))) * step(0.45, q); s.a *= 1.0 - kerbe; s.c = mix(s.c, g * 1.9 + 0.04, sch * 0.8); s.rau = 0.34; s.schimmer = i.arg.rgb * 0.10; s.klar = 0.18; s.durch = s.c * 2.0; s.glut += i.arg.rgb * (sch * 0.10 + stufe(0.86, 1.0, x) * 0.55) * glut_; return; }
	if (lk == 37) { // Bluetenblatt: Adern zum Rand, dunkler Grund, angefressen
		float x = i.uv.x, q = i.uv.y; float ader = stufe(0.24, 0.02, abs(fract(q * 5.0 + sign(q) * x * 0.9) - 0.5)); s.c = g * mix(0.35, 1.35, x) * (0.85 + 0.3 * w.w); s.c = mix(s.c, s.c * 0.45, ader * 0.7); s.c = mix(s.c, ton(0x1a0a08), stufe(0.86, 1.0, x + 0.10 * v.w) * 0.8); s.a *= 1.0 - step(0.80, v.w + 0.10 * x); s.rau = 0.38; s.haut = 0.4; s.klar = 0.35; s.durch = s.c * 2.0; s.glut += i.arg.rgb * ader * (0.03 + 0.35 * glut_) * (1.0 - x); return; }
	if (lk == 38) { // Trommelfell: gespannt, Abdruecke der Schlaege, in der Mitte durchgeschlagen und gluehend
		stoffHaut(s, i, 0.05, 0.9); vec4 f = wolke(i.p * 0.9 + 2.0); s.c = g * (0.62 + 0.6 * f.w); float r = grat(wolke(i.p * 1.2).w, 0.02) * stufe(0.45, 0.6, f.w); s.c = mix(s.c, s.c * 0.2, r); s.c = mix(s.c, s.c * vec3(0.45, 0.28, 0.22), stufe(0.50, 0.66, v.w) * 0.7); s.klar = 0.4; s.durch = s.c * 2.0; s.haut = 0.5; s.glut += i.arg.rgb * (r * (0.15 + 1.6 * glut_) + 0.05 * glut_); return; }
	stoffMat(s, i);
}
