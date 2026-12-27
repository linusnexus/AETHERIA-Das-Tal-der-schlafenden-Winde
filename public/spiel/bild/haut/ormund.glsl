// Ormund: Wasserleiche, versunkenes Mauerwerk, Gruenspan, Wrackholz, Rost, Seepocken, Tang. Netz aus OrmundNetz.h und OrmundLeib.h
// arg: x Verfall 0 Turm steht .. 3 zerbrochen, y Glut im Leib 0..1, z Nachhall des letzten Glockenschlags 0..1, w Lider offen 0..1 (im Vergehen: Art)
#define SKIN_LOCH
#define SKIN_DUAL
#define SKIN_LIFT
const vec3 FAHL = vec3(0.42, 1.0, 0.80);
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) { // Tang und Netz schwanken wie unter Wasser, die Glocken zittern nach dem Schlag
	if (fassung == 7 || fassung == 15) { float t = uv.x * uv.x, ph = c.r * 6.283 + p.z * 0.8; return p + vec3(sin(zeit * 1.3 + ph), cos(zeit * 1.1 + ph * 1.7), 0.0) * t * 0.16 + n * sin(zeit * 3.1 + uv.x * 9.0 + ph) * 0.035 * uv.x; }
	if (fassung == 3) return p + n * sin(zeit * 95.0 + p.z * 5.0) * 0.022 * arg.z; if (fassung == 1) { float b = 0.5 + 0.5 * sin(zeit * 1.1); vec3 m = p - vec3(-0.1, 0.1, 5.2); return p + n * b * 0.06 * exp(-dot(m, m) * 0.35); } return p; }
#endif
float zuf(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec3 achse(in SkinIn i) { vec2 ux = dFdx(i.uv), uy = dFdy(i.uv); vec3 px = dFdx(i.p), py = dFdy(i.p); float det = ux.x * uy.y - ux.y * uy.x; vec3 a = (py * ux.x - px * uy.x) * sign(det); float l = length(a); return l > 1e-9 ? a / l : vec3(0.0, 0.0, 1.0); }
void nass(inout Surf s, in SkinIn i, float menge) { // Wasser laeuft in Bahnen herab: dunkler, blank, mit wandernden Glanzlichtern
	vec4 w = wolke(vec3(i.p.xy * 1.9, i.p.z * 0.30)); float lauf = stufe(0.50, 0.68, w.w + 0.10 * korn(vec3(i.p.xy * 7.0, i.p.z * 0.9 + i.zeit * 0.35)).w); float d = satt(menge * (0.35 + 0.65 * lauf)); s.c *= 1.0 - 0.34 * d; s.rau = mix(s.rau, 0.14, d * 0.85); s.klar = max(s.klar, 0.55 * d);
}
void algen(inout Surf s, in SkinIn i, float menge) { // gruener Belag in Fugen und auf allem, was unten hing
	vec4 w = wolke(i.p * 0.9 + 4.0), k = korn(i.p / 0.09); float d = stufe(0.72 - 0.5 * menge, 0.95 - 0.35 * menge, w.w * 0.7 + 0.25 * k.w - i.kante * 0.22); s.c = mix(s.c, mix(ton(0x24382a), ton(0x4d6a3a), k.w), d * 0.85); s.rau = mix(s.rau, 0.5, d); s.metall *= 1.0 - d; }
void pocken(inout Surf s, in SkinIn i, float gr, float menge) { // feiner Bewuchs, der als Netz zu klein waere
	vec4 z = zelle(i.p / gr); float da = step(1.0 - menge, fract(z.w * 3.7)) * feld(i, gr) * stufe(0.45, 0.60, wolke(i.p * 0.7 + 11.0).w); float ring_ = stufe(0.42, 0.30, z.x), loch = stufe(0.16, 0.10, z.x); s.c = mix(s.c, mix(ton(0xa89c94), ton(0xd9cfc4), z.w), ring_ * da); s.c = mix(s.c, ton(0x1a1416), loch * da); s.metall *= 1.0 - ring_ * da; s.rau = mix(s.rau, 0.75, ring_ * da); }
void look(inout Surf s, in SkinIn i) {
	float x = i.arg.x, glut_ = i.arg.y, hall = i.arg.z; int lk = i.look;
	if (lk == 0) lk = i.mat == 5 ? 2 : i.mat == 8 ? 3 : i.mat == 9 ? 5 : i.mat == 6 ? 12 : i.mat == 2 || i.mat == 3 ? 4 : i.mat == 16 ? 7 : i.mat == 22 || i.mat == 21 ? 9 : 10;
	if (lk == 1) { // Fleisch: Haut in Fetzen, Adern, aufgeplatzte Stellen, an den Wundraendern roh
		vec3 g = i.c.rgb; float bein = stufe(0.07, 0.20, g.r - g.b); float wund = stufe(0.16, 0.05, hell(g)) ; s.c = g; stoffHaut(s, i, 0.075, 0.75); vec4 w = wolke(i.p * 1.3), v = wolke(i.p * 3.7 + 5.0); float riss = grat(wolke(i.p * vec3(2.1, 2.1, 0.9)).w - 0.5, 0.030) * stufe(0.42, 0.62, w.w); s.c = mix(s.c, g * (0.80 + 0.32 * v.w), bein * 0.85); s.c = mix(s.c, ton(0x2a1620), riss * 0.9); // der Schaedel ist blanker, gesprungener Knochen hub(s, i, -s.n * riss * 0.0);
		float ader = grat(wolke(i.p * 1.7 + 20.0).w - 0.5, 0.018) * stufe(0.50, 0.70, v.w) * (1.0 - bein); s.c = mix(s.c, ton(0x2c4650), ader * 0.75); s.glut += FAHL * ader * (0.03 + 0.55 * glut_ * glut_) * (0.35 + 0.65 * puls(i.zeit * 0.9 - i.p.z * 0.12)); float fetz = stufe(0.60, 0.72, v.w * 0.6 + w.w * 0.45); s.c = mix(s.c, s.c * 1.35 + 0.02, fetz * 0.5); // abgeloeste Haut heller
		s.c *= mix(0.50, 1.08, stufe(-0.7, 0.3, i.kante)) * mix(0.62, 1.0, satt(i.c.a * 1.2)); s.c *= mix(1.0, 0.45, bein * stufe(0.05, -0.55, i.kante)); algen(s, i, (0.30 * stufe(5.5, 1.0, i.p.z) + 0.16) * (1.0 - 0.5 * bein)); pocken(s, i, 0.13, 0.30 - 0.18 * bein); s.haut = 0.35 * (1.0 - bein); nass(s, i, 0.8); s.c = mix(s.c, s.c * vec3(1.25, 0.72, 0.85), wund * 0.5); return; }
	if (lk == 2) { // Mauer: jeder Quader eigen, Fugen dunkel, Wasserlinien
		if (i.c.b > 0.5) { s.c = ton(0x14181a); s.rau = 0.9; return; } s.c = mix(ton(0x575852), ton(0x8d8a7c), i.c.r); s.c = mix(s.c, ton(0x6f6a72), step(0.8, i.c.g) * 0.6); float ri = stoffStein(s, i, 0.42, 0.85); s.c *= mix(0.42, 1.0, stufe(-0.5, 0.1, i.kante)); s.c = mix(s.c, ton(0xb9b7a8), stufe(0.35, 0.8, i.kante) * 0.45); algen(s, i, 0.44); pocken(s, i, 0.15, 0.34); nass(s, i, 0.75); s.glut += FAHL * ri * (0.05 + 0.7 * hall + 0.45 * stufe(1.2, 2.2, x) * (0.4 + glut_)); return; }
	if (lk == 12) { s.c = mix(ton(0x2e3a40), ton(0x55606a), i.c.r); stoffStein(s, i, 0.30, 0.5); s.c = mix(s.c, ton(0x8fa09c), stufe(0.3, 0.8, i.kante) * 0.4); algen(s, i, 0.34); nass(s, i, 0.9); return; }
	if (lk == 3) { // Glocke: Bronze unter Gruenspan, Schriftband, ein Sprung, aus dem es leuchtet
		float in_ = 1.0 - step(0.5, i.c.g), zz = i.uv.y; s.c = ton(0x8a6a3c); stoffMetall(s, i, 0.10, 0.7); vec4 w = wolke(i.p * vec3(2.2, 2.2, 0.8)), k = korn(i.p / 0.10); float gr = stufe(0.30, 0.62, w.w * 0.8 + 0.25 * k.w - i.kante * 0.15); s.c = mix(s.c, mix(ton(0x2e6e5e), ton(0x86c8ae), k.w), gr); s.metall *= 1.0 - 0.85 * gr; s.rau = mix(s.rau, 0.62, gr);
		float a = i.uv.x * 2.0, spr = abs(a - 1.9 + 0.16 * sin(zz * 9.0) + 0.07 * sin(zz * 31.0)); float sp = stufe(0.050, 0.015, spr) * stufe(1.9, 1.2, zz) * (1.0 - in_); s.c = mix(s.c, ton(0x05090a), sp); s.glut += FAHL * (stufe(0.16, 0.02, spr) * stufe(1.9, 1.2, zz) * (1.0 - in_) * (0.25 + 1.6 * glut_ + 2.4 * hall) + in_ * (0.05 + 0.5 * glut_ + 1.1 * hall)); if (in_ > 0.5) s.c *= 0.35; nass(s, i, 0.5); return; }
	if (lk == 4) { vec3 ax = i.mat == 2 ? achse(i) : achse(i); s.c = mix(ton(0x2b2521), ton(0x5d5042), i.c.r); float f = stoffRinde(s, i, vec3(0.8, 0.0, 0.6), 0.10, 0.25); s.c *= 1.0 - 0.4 * f; s.c = mix(s.c, ton(0xa39780), stufe(0.25, 0.75, i.kante) * 0.55 + step(0.7, i.c.r) * 0.28); algen(s, i, 0.36); pocken(s, i, 0.12, 0.30); nass(s, i, 0.8); return; }
	if (lk == 5) { s.c = ton(0x4a4a4c); stoffMetall(s, i, 0.09, 0.8); stoffRost(s, i, 0.16, 0.72); s.c = mix(s.c, ton(0xb2aaa0), stufe(0.45, 0.9, i.kante) * 0.5); s.metall *= 0.7; algen(s, i, 0.18); pocken(s, i, 0.11, 0.22); nass(s, i, 0.6); return; }
	if (lk == 6) { // Seepocke
		float r = i.uv.y; s.c = mix(ton(0x7f7674), ton(0xe2d6cc), stufe(0.0, 0.5, r)) * (0.8 + 0.35 * i.c.r); s.c = mix(s.c, ton(0xcf8f92), step(0.62, i.c.g) * 0.45); s.c *= 0.72 + 0.4 * abs(sin(i.uv.x * 6.0 + i.c.r * 9.0)); s.c = mix(s.c, ton(0x120d10), stufe(0.62, 1.0, r)); s.rau = 0.7; s.glut += FAHL * stufe(1.0, 1.6, r) * (0.02 + 0.5 * glut_ * i.c.g); return; }
	if (lk == 7) { // Tang: Blaetter mit welligem Rand, Rippe, Blasen
		float b = abs(i.uv.y), rand_ = (0.62 + 0.24 * sin(i.uv.x * 21.0 + i.c.r * 30.0) + 0.14 * sin(i.uv.x * 47.0 + i.c.g * 20.0)) * stufe(1.0, 0.80, i.uv.x) * stufe(-0.02, 0.06, i.uv.x); float schlitz = step(0.80, zuf(vec2(floor(i.uv.y * 4.0 + i.c.b * 9.0), 3.0))) * step(0.35, i.uv.x); s.a *= step(b, rand_) * (1.0 - schlitz); float rip = stufe(0.10, 0.04, b); vec3 t = i.c.g > 0.72 ? mix(ton(0x4a1f2a), ton(0x8a3d48), i.uv.x) : mix(ton(0x1d2a18), ton(0x59682e), i.uv.x * 0.8 + 0.2 * i.c.b); s.c = mix(t, t * 1.7, rip) * (0.75 + 0.35 * sin(i.uv.x * 34.0 + b * 5.0)); s.rau = 0.18; s.klar = 0.6; s.durch = t * vec3(1.2, 1.5, 0.6); s.haut = 0.0; return; }
	if (lk == 15) { vec2 q = i.uv * vec2(17.0, 7.0); q = vec2(q.x + q.y, q.x - q.y) * 0.5; vec2 f = abs(fract(q) - 0.5); float ma = max(stufe(0.42, 0.45, f.x), stufe(0.42, 0.45, f.y)); float loch = stufe(0.62, 0.70, wolke(vec3(i.uv * vec2(4.0, 1.4), i.c.r * 9.0)).w + 0.25 * i.uv.x); s.a *= ma * (1.0 - loch); s.c = ton(0x5b5442) * (0.6 + 0.6 * i.c.g); s.rau = 0.8; return; }
	if (lk == 8 || lk == 10 || lk == 13) { // Zahn, Rippe, Wirbel
		vec3 ax = lk == 8 ? vec3(0.4, 0.0, -0.9) : achse(i); s.c = lk == 8 ? mix(ton(0xb5a884), ton(0xeee4c4), i.c.r) : mix(ton(0xa39a80), ton(0xd8cfb2), i.c.r); stoffKnochen(s, i, ax, lk == 8 ? 0.05 : 0.12, 0.8); s.c *= mix(0.45, 1.0, stufe(-0.6, 0.2, i.kante)); if (lk == 8) s.c = mix(ton(0x3a2a1e), s.c, stufe(0.0, 0.16, i.uv.y)); algen(s, i, lk == 8 ? 0.08 : 0.24); nass(s, i, 0.7); if (lk == 13) s.glut += FAHL * stufe(0.1, -0.6, i.kante) * (0.12 + 0.9 * glut_); if (lk == 10) s.glut += FAHL * 0.05 * glut_; return; }
	if (lk == 9) { float nv = satt(dot(i.n, i.v)); // Schlund, Augen, Licht hinter Mauer und Wirbeln
		if (i.mat == 21) { float fl = 0.75 + 0.25 * sin(i.zeit * 7.0) * sin(i.zeit * 3.1 + 1.0); s.c = ton(0x06100e); s.glut = mix(FAHL * 0.8, vec3(0.9, 1.0, 0.95), pow(nv, 3.0)) * (0.35 + 5.0 * pow(nv, 2.5)) * fl * (0.6 + 0.9 * glut_) * i.arg.w; s.rau = 0.1; return; }
		if (i.mat == 22) { vec4 w = wolke(i.p * 1.8 + vec3(0.0, 0.0, -i.zeit * 0.5)); s.c = ton(0x06100e); s.glut = FAHL * (0.18 + 0.9 * glut_ + 1.6 * hall) * (0.35 + 0.9 * w.w) * (0.5 + 0.7 * nv); return; }
		vec4 w = wolke(i.p * 2.2); s.c = mix(ton(0x12080c), ton(0x3a1a22), w.w * nv); s.rau = 0.12; s.klar = 0.7; s.glut += FAHL * pow(w.w, 3.0) * (0.10 + 0.9 * glut_); return; }
	if (lk == 11) { s.c = mix(ton(0x4b4436), ton(0x7c7056), i.c.r); float dr = abs(fract(i.uv.y * 2.4 + i.uv.x * 0.8) - 0.5); s.c *= 0.55 + 1.0 * dr; algen(s, i, 0.4); s.rau = 0.75; nass(s, i, 0.5); return; }
	if (lk == 14) { // Muschel: Miesmuschel blauschwarz mit Perlmuttrand, Kammmuschel rosa gerippt
		bool kamm = i.c.g > 0.5; float r = 0.5 + 0.5 * sin(i.uv.y * 26.0); s.c = kamm ? mix(ton(0xb8747c), ton(0xf0c4b8), 0.5 + 0.5 * sin(i.uv.x * 11.0)) * (0.7 + 0.3 * r) : mix(ton(0x141a2c), ton(0x3c4a6a), r * 0.6); s.rau = kamm ? 0.5 : 0.18; s.klar = kamm ? 0.2 : 0.7; if (dot(i.n, i.v) < 0.0) s.c = ton(0xbfb6c0); return; }
	if (lk == 16) { float d = zelle(i.p / 0.055).x; s.c = mix(ton(0x8c4a52), ton(0xe8a6a0), i.c.g * 0.7 + 0.3 * i.c.r); s.c = mix(s.c, ton(0xf2ddd0), stufe(0.3, 0.8, i.kante) * 0.5); s.c *= 0.6 + 0.6 * stufe(0.1, 0.4, d); s.rau = 0.7; algen(s, i, 0.16); s.glut += vec3(1.0, 0.45, 0.45) * 0.10 * glut_; return; }
	stoffMat(s, i);
}
