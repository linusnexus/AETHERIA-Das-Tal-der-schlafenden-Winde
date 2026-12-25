// Eldorn: Fell, Rinde, Geweih aus lebendem Holz, Laerchen, Bartflechten, Farn, Bernstein. Netz aus EldornNetz.h
// arg: x Jahreszeit 0 Sommer, 1 Herbst, 2 Winter, 3 Fruehling, y Glut im Bernstein 0..1, z noch vom Wald ueberwachsen 0..1, w Art des Vergehens
#define SKIN_LOCH
#define SKIN_DUAL
#define SKIN_LIFT
#define SKIN_FELL 2
vec3 strich(vec3 n, vec2 uv) { const vec3 B = vec3(-0.94386, 0.0, -0.33035); vec3 a = normalize(B - n * dot(B, n)), b = cross(n, a), f = a * uv.x + b * uv.y; float l = length(uv); return l > 1e-5 ? f / l : a; } // Gegenstueck zu peltStroke im Kern
vec4 fell(vec3 p, vec3 n, vec4 c, vec2 uv, int fassung) { return fassung != 1 ? vec4(0.0) : vec4(strich(n, uv), min(length(uv), 0.40) * 0.55); }
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) { // Zweige, Flechten und Farn haengen im Wind, die Spitzen am meisten
	if (fassung != 3 && fassung != 4 && fassung != 10) return p; float t = uv.x * uv.x, ph = c.r * 6.2831853 + p.z * 0.9; return p + vec3(sin(zeit * 1.7 + ph), cos(zeit * 1.3 + ph * 1.7), 0.35 * sin(zeit * 2.3 + ph)) * (t * (fassung == 4 ? 0.050 : 0.022)) + n * (sin(zeit * 6.1 + ph * 5.0 + uv.y) * t * 0.006); }
#endif
vec3 jahr(float x, vec3 so, vec3 he, vec3 wi, vec3 fr) { return x < 1.0 ? mix(so, he, x) : x < 2.0 ? mix(he, wi, x - 1.0) : mix(wi, fr, x - 2.0); }
float jahr(float x, float so, float he, float wi, float fr) { return x < 1.0 ? mix(so, he, x) : x < 2.0 ? mix(he, wi, x - 1.0) : mix(wi, fr, x - 2.0); }
float zufall(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec3 laengs(in SkinIn i) { vec2 ux = dFdx(i.uv), uy = dFdy(i.uv); vec3 px = dFdx(i.p), py = dFdy(i.p); float det = ux.x * uy.y - ux.y * uy.x; vec3 a = (py * ux.x - px * uy.x) * sign(det); float l = length(a); return l > 1e-9 ? a / l : vec3(0.0, 0.0, 1.0); } // Richtung, in der v waechst: laengs am Ast
void schnee(inout Surf s, in SkinIn i, float menge) { // Schnee legt sich auf alles, was nach oben zeigt, mit weichem Rand und Glitzern
	if (menge < 0.01) return; vec4 w = wolke(i.p * 2.3), k = korn(i.p / 0.030); float d = stufe(0.62 - 0.55 * menge, 0.95 - 0.50 * menge, s.n.z * 0.72 + 0.28 + (w.w - 0.5) * 0.45 + (k.w - 0.5) * 0.16 - max(0.0, -i.kante) * 0.10); s.c = mix(s.c, mix(ton(0xb9cbe6), ton(0xf4f8ff), satt(s.n.z * 0.7 + 0.35)), d); s.rau = mix(s.rau, 0.72, d); s.fell *= 1.0 - d; s.metall *= 1.0 - d; s.n = normalize(mix(s.n, normalize(i.n + vec3(0.0, 0.0, 0.5)), d * 0.6));
	s.glut += vec3(0.75, 0.88, 1.0) * stufe(0.93, 0.99, korn(i.p / 0.011 + i.v * 0.7).w) * d * 0.35 * feld(i, 0.011);
}
void laub(inout Surf s, in SkinIn i, vec3 farbe, float klar) { s.c = farbe; s.rau = 0.78; s.klar = klar; s.durch = farbe * vec3(1.25, 1.15, 0.55); s.haut = 0.0; s.fell = 0.0; s.glanz = 0.30; }
// Laerchenzweig: Achse, haengende Seitentriebe, daran die Nadelbueschel einzeln wie kleine Sterne
float zweig(vec2 uv, float saat, float dicht, float fein, out float holz, out float id) { // fein: 1 kleiner Baum auf dem Geweih, 2.6 grosser Stamm
	float b = abs(uv.y), seite = uv.y < 0.0 ? 1.7 : 0.0, um = 1.0 - pow(uv.x, 2.2) * 0.92, q = uv.x * 8.0 * fein - b * 2.6 * fein + saat * 5.0 + seite, z = fract(q) - 0.5; id = zufall(vec2(floor(q), saat * 19.0 + seite)); float lang = um * (0.66 + 0.42 * id);
	holz = max(stufe(0.045, 0.020, b * fein), stufe(0.075, 0.030, abs(z)) * stufe(lang, lang * 0.8, b) * stufe(2.4, 1.4, fein));
	vec2 g = vec2(z * 1.55, fract(b * 8.0 * fein + id * 3.0) - 0.5); float r = length(g), w = atan(g.y, g.x), nad = abs(sin(w * 6.5 + id * 9.0 + floor(b * 8.0 * fein) * 2.3)); float stern = stufe(0.30, 0.62, nad + stufe(0.24, 0.05, r) * 0.7) * stufe(0.74, 0.50, r / (0.62 + 0.35 * dicht));
	return max(holz, stern * step(b, lang) * step(zufall(vec2(floor(b * 8.0 * fein + id * 3.0), floor(q) + saat * 7.0)), dicht));
}
void look(inout Surf s, in SkinIn i) {
	float x = clamp(i.arg.x, 0.0, 3.0), glut_ = i.arg.y, wild = i.arg.z, winter = stufe(1.35, 2.0, x) * stufe(2.65, 2.1, x); const vec3 BERN = vec3(1.0, 0.47, 0.07), HELL = vec3(1.0, 0.78, 0.30);
	int lk = i.look == 0 && i.mat != 29 ? (i.mat == 16 ? 3 : i.mat == 28 ? 5 : 2) : i.look; // starre Teile (stuerzende Laerche, Zapfen) haben keine Fassung
	if (lk == 0) { stoffFellkarte(s, i); vec3 st = s.c; s.c = mix(st, vec3(hell(st)) * vec3(0.92, 1.0, 1.14) * 1.35, winter * 0.45); { float oben = stufe(0.40, 0.92, i.pn.z + (wolke(i.p * 2.1).w - 0.5) * 0.5) * stufe(2.0, 3.0, i.p.z); vec3 mo = jahr(x, ton(0x56632c), ton(0x7a6a2c), ton(0x5d5a3c), ton(0x74903a)); s.c = mix(s.c, mo * (0.45 + 1.1 * hell(st) * 3.0), satt(oben * 0.75 + wild * 0.35)); } schnee(s, i, winter * 0.55); return; }
	if (i.look == 1) { float l = length(i.uv); stoffFell(s, i, strich(i.pn, i.uv), max(0.024, l * 0.42), 0.32); s.c = mix(s.c, vec3(hell(s.c)) * vec3(0.92, 1.0, 1.14) * 1.35, winter * 0.45); stoffMoos(s, i, 0.030, 0.55 * wild + 0.34); schnee(s, i, winter * 0.70); return; }
	if (lk == 2 || lk == 12) { // Rinde: Panzer und Aeste graubraun und tief gefurcht, das Geweih heller, poliert und von Bernstein durchzogen
		bool gew = i.look == 2 && i.mat == 18 && i.p.z > 4.10; vec3 ax = laengs(i); float dick = i.look == 12 ? 0.085 : gew ? 0.050 : 0.060; vec4 w = wolke(i.p * 1.4); s.c = gew ? mix(ton(0x6b5a45), ton(0xa8916b), stufe(0.25, 0.8, w.w)) : mix(ton(0x54483b), ton(0x7f705d), stufe(0.25, 0.8, w.w)); float furche = stoffRinde(s, i, ax, dick, i.look == 12 ? 0.75 : 0.55);
		s.c = mix(s.c, ton(0xcbb48c), stufe(0.30, 0.80, i.kante) * (gew ? 0.55 : 0.22)); if (gew) s.rau *= 0.82; float hell_ = stufe(0.60, 0.86, wolke(i.p * 4.2 + 9.0).w); s.c = mix(s.c, ton(0xa9b39a), hell_ * 0.22 * (1.0 - 0.7 * wild)); // Krustenflechten
		stoffMoos(s, i, 0.028, jahr(x, 0.46, 0.34, 0.10, 0.52) + 0.40 * wild); s.c *= (1.0 - 0.45 * furche) * mix(1.0, 0.52, stufe(0.05, -0.55, i.kante)); if (i.look == 12) s.c *= 0.78 + 0.34 * stufe(0.0, 0.6, i.kante); float puls_ = 0.62 + 0.38 * sin(i.zeit * 1.9 - i.p.z * 1.3); if (gew || i.p.x > 1.0 || i.look == 0) { stoffAdern(s, i, i.look == 0 ? 0.16 : gew ? 0.30 : 0.34, BERN * (0.10 + 1.2 * glut_), (0.15 + 0.62 * glut_) * stufe(0.42, 0.66, wolke(i.p * 0.9 + 3.0).w)); s.glut += mix(BERN, HELL, furche) * furche * furche * glut_ * puls_ * (i.look == 0 ? 0.9 : 0.55); } schnee(s, i, winter * 0.95); return; }
	if (lk == 3) { // Laerchennadeln
		float holz, id, d = jahr(x, 0.94, 0.86, 0.22, 0.90), a = zweig(i.uv, i.c.b, d, i.look == 0 ? 2.6 : 1.0, holz, id); s.a *= a; vec3 gruen = jahr(x, mix(ton(0x4d6b2c), ton(0x86a044), i.c.r), mix(ton(0xc07a18), ton(0xeab53c), i.c.r), ton(0x7d6a45), mix(ton(0x86b13c), ton(0xb9d765), i.c.r)); gruen *= 0.62 + 0.55 * id + 0.20 * i.uv.x; laub(s, i, gruen, 0.72); if (holz > 0.5) { s.c = ton(0x54402c); s.klar = 0.0; }
		if (x > 2.3 && id > 0.72 && holz < 0.5) { s.c = mix(s.c, ton(0xe58fb0), stufe(2.3, 2.9, x)); s.durch = ton(0xffb4cf); } s.ao *= mix(0.55, 1.0, satt(i.uv.x * 1.6)); s.c = mix(s.c, ton(0xeef4ff), winter * stufe(0.05, 0.5, i.n.z + (id - 0.5) * 0.5) * 0.85); return; }
	if (i.look == 4) { // Bartflechte: viele duenne Straehnen, ungleich lang, mit Seitenhaaren
		float a = 0.0, ton_ = 0.0; for (int k = 0; k < 2; ++k) { float n = k == 0 ? 5.0 : 9.0, y = (i.uv.y + 0.14 * sin(i.uv.x * 7.0 + i.c.r * 20.0 + float(k) * 2.0) * i.uv.x) * n + float(k) * 0.37, id = zufall(vec2(floor(y), i.c.b * 31.0 + float(k))), v = abs(fract(y) - 0.5), l = 0.35 + 0.65 * id; float haar = abs(fract(i.uv.x * 38.0 + v * 9.0 + id * 5.0) - 0.5), br = 0.34 * (1.0 - i.uv.x / l); float m = step(i.uv.x, l) * max(step(v, 0.10 * (1.2 - i.uv.x / l) + 0.02), step(haar, 0.17) * step(v, br)); if (m > a) { a = m; ton_ = id; } }
		s.a *= a; laub(s, i, mix(ton(0x8f9b6c), ton(0xc9d0a4), ton_) * (0.62 + 0.45 * i.uv.x), 0.55); s.c = mix(s.c, ton(0xe9f1ff), winter * (0.35 + 0.4 * ton_)); return; }
	if (lk == 5 || lk == 6) { // Bernstein: dunkler Honig, am Rand rot und tief, in der Mitte Licht, darin Blaeschen, Schlieren und eingeschlossene Nadeln
		float herz = i.look == 6 ? 1.0 : 0.0, gr = herz > 0.5 ? 0.24 : 0.075, p = 0.60 + 0.40 * pow(0.5 + 0.5 * sin(i.zeit * (1.6 + 1.4 * glut_)), 3.0), nv = satt(dot(i.n, i.v)); vec3 tief = i.p - i.v * gr * 0.9; vec4 w = wolke(tief / gr + vec3(0.0, 0.0, i.zeit * 0.06)), v = wolke(i.p / (gr * 0.45) + 7.0); float kern = satt(pow(nv, 1.6) * (0.55 + 0.9 * w.w));
		float nadel = stufe(0.030, 0.012, abs(korn(streck(tief, normalize(vec3(0.4, 0.7, 0.5)), 7.0) / (gr * 0.30)).w - 0.5)) * stufe(0.50, 0.70, v.w); vec4 z = zelle(tief / (gr * 0.42)); float blase = stufe(0.16, 0.10, z.x) * step(0.72, fract(z.w * 7.0));
		s.c = mix(ton(0x2a0b03), ton(0x7c3407), kern); vec3 licht_ = mix(vec3(0.85, 0.16, 0.012), mix(BERN, HELL, kern), kern); s.glut += licht_ * (0.10 + (0.75 + 0.55 * herz) * kern + (0.45 + (1.6 + 1.4 * herz) * kern) * glut_) * p * (1.0 + 0.5 * herz) * (1.0 - 0.75 * nadel); s.glut += HELL * blase * 0.5 * kern; s.rau = 0.08; s.klar = 0.85; s.durch = vec3(1.0, 0.42, 0.06); s.glanz = 0.8; s.metall = 0.0; return; }
	if (i.look == 7) { if (i.c.r < 0.5) { s.c = ton(0x120c08); s.rau = 0.4; return; } s.c = mix(ton(0xb87a24), ton(0xffbe4a), glut_ * 0.6); stoffAuge(s, i, i.uv * 1.05, 2, 0.35 + 1.6 * glut_); s.ao = max(s.ao, 0.9); return; }
	if (i.look == 8) { if (i.p.z > 2.6) { vec4 z = zelle(i.p / 0.014); s.c = ton(0x1d1815) * (0.8 + 0.5 * z.w); hub(s, i, richt(z.z) * 0.16 * feld(i, 0.014)); s.rau = 0.26; s.haut = 0.3; return; } stoffHorn(s, i, i.uv.y * 1.8, 0.022, 0.65); s.c *= 0.75; stoffMoos(s, i, 0.022, 0.18 + 0.4 * wild); return; }
	if (i.look == 9) { // Baumschwamm: Jahreszonen, heller Zuwachsrand, unten Poren
		float r = stufe(-0.02, 0.06, i.uv.y), ring = 0.5 + 0.5 * sin(i.kante * 5.0 + korn(i.p / 0.05).w * 3.0 + i.p.z * 60.0); s.c = mix(ton(0x6d4526), ton(0xc99a5c), ring); s.c = mix(s.c, ton(0xf0dfb6), stufe(0.15, 0.55, i.kante)); s.c *= 0.82 + 0.35 * korn(i.p / 0.012).w; s.rau = 0.74; s.haut = 0.35 * r; schnee(s, i, winter * 0.9); return; }
	if (i.look == 10) { // Farn und Gras auf dem Ruecken
		float b = abs(i.uv.y), um = sin(3.0 * pow(satt(i.uv.x * 0.97 + 0.05), 0.60)), q = i.uv.x * 15.0 - b * 1.8, z = abs(fract(q) - 0.5), a = step(b, um) * step(z, 0.46 * (1.0 - 0.75 * b / max(um, 0.01)) + 0.03); a = max(a, step(b, 0.05)); s.a *= a; vec3 g = jahr(x, mix(ton(0x3f6a2a), ton(0x7fa23e), i.c.r), mix(ton(0x8c5a22), ton(0xc58f3a), i.c.r), ton(0x6f5c40), mix(ton(0x6ea338), ton(0xa8cf58), i.c.r)); laub(s, i, g * (0.30 + 0.42 * i.uv.x) * (1.0 - 0.25 * step(b, 0.05)), 0.30); s.c = mix(s.c, ton(0xeaf2ff), winter * 0.6); return; }
	if (i.look == 11) { bool ohr = i.p.z > 4.02 && abs(i.uv.y) <= 1.001 && i.c.g > 0.15; vec3 st = normalize(vec3(-0.35, sign(i.p.y), 0.22)); stoffFell(s, i, st, 0.030, 0.30); if (dot(i.n, i.v) > 0.0 && ohr) s.c = mix(s.c, ton(0x8a6250), stufe(0.8, 0.2, abs(i.uv.y)) * 0.25); s.haut = 0.3; return; }
	stoffMat(s, i);
}
