// Himmelswal: nasse, alte Haut mit Falten, Narben und Kehlfurchen, Moos auf dem Ruecken, Seepocken aus Kristall, duenne Flossen, ein ruhiges Auge. Netz aus WalGeo.cpp im Kern
// Fassungen: 1 Rumpf (uv: Winkel rundum 0 oben, x), 2 Lider, 3 Pocken (uv.y 0 Fuss .. 1 Rand .. 1.6 Grund), 4 Blasloch, 5 Flossen (uv: laengs, Sehne 0 vorn), 6 Auge. Farbe am Rumpf ist eine Maske: Moos, Trittpfad, Flecken, Schatten
// arg: x Nacht 0..1, y Atem -1 aus .. 1 voll, z Gesang 0..1, w Naesse
#define SKIN_LIFT
const vec3 TON = vec3(0.30, 0.78, 1.0);
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) { // Brustkorb und Kehle atmen, der Ruecken bleibt ruhig
	if (fassung == 1) p += n * arg.y * 0.20 * stufe(-7.0, -12.0, p.z) * stufe(-14.0, -2.0, p.x) * stufe(31.0, 22.0, p.x); return p; }
#endif
float maul(float x) { return 1.62 + 0.44 * pow(stufe(34.0, 20.6, x), 1.2); } // wie mund() im Kern
float strich(vec2 q, vec2 a, vec2 b, float w) { vec2 d = b - a, e = q - a; float t = satt(dot(e, d) / dot(d, d)); return stufe(w, w * 0.25, length(e - d * t) / (0.35 + 0.65 * sin(3.14159 * clamp(t, 0.03, 0.97)))); }
float narben(vec2 q, float seite) { // Risse und Kratzer in (Laenge, Winkel mal 8): jede Seite hat ihre eigene Geschichte
	float n = 0.0; if (seite > 0.0) { n = max(n, strich(q, vec2(12.0, 11.0), vec2(4.5, 14.6), 0.16)); n = max(n, strich(q, vec2(11.2, 10.4), vec2(3.9, 13.9), 0.10)); n = max(n, strich(q, vec2(10.4, 9.9), vec2(3.4, 13.2), 0.12)); n = max(n, strich(q, vec2(-12.0, 9.0), vec2(-19.0, 12.0), 0.13)); n = max(n, strich(q, vec2(27.0, 9.6), vec2(24.4, 12.6), 0.09)); }
	else { n = max(n, strich(q, vec2(2.0, 10.0), vec2(-9.0, 13.5), 0.20)); n = max(n, strich(q, vec2(16.5, 9.4), vec2(14.0, 14.5), 0.10)); n = max(n, strich(q, vec2(15.4, 9.2), vec2(13.0, 14.2), 0.08)); n = max(n, strich(q, vec2(-16.0, 8.2), vec2(-24.0, 9.6), 0.11)); n = max(n, strich(q, vec2(24.0, 9.0), vec2(25.8, 12.0), 0.10)); } return n;
}
void linien(inout Surf s, in SkinIn i, float a, float x) { // nachts ziehen feine Lichter die Flanke entlang, im Gesang laufen sie nach hinten
	float band = stufe(1.02, 1.20, a) * stufe(2.05, 1.80, a) * stufe(-33.0, -27.0, x) * stufe(31.0, 24.0, x); if (i.arg.x < 0.02 || band <= 0.0) return; float se = sign(i.p.y);
	vec4 w = korn(vec3(x * 0.075, a * 1.9, 3.0 + se)); float l1 = abs(fract(a * 5.2 + (w.w - 0.5) * 2.6 + sin(x * 0.21 + se) * 0.22) - 0.5), br = 0.020 + 0.8 * fwidth(a * 5.2); float li = stufe(br * 1.7, br * 0.35, l1) * satt(0.030 / br) ; float hof = stufe(0.17, 0.0, l1);
	vec4 z = zelle(vec3(x * 0.9, a * 7.2, 5.0 + se)); float pk = stufe(0.20, 0.08, z.x) * step(0.55, z.z), welle = 0.40 + 0.60 * pow(0.5 + 0.5 * sin(x * 0.55 + i.zeit * 0.9), 3.0), ruf = 0.55 + 1.9 * i.arg.z * (0.4 + 0.6 * pow(0.5 + 0.5 * sin(x * 0.42 + i.zeit * 4.2), 2.0));
	s.glut += TON * i.arg.x * band * (li * 1.15 + hof * hof * 0.10 + pk * 1.6) * welle * ruf * (0.45 + 0.55 * stufe(0.35, 0.6, w.w + 0.15 * z.w)); }
void grund(inout Surf s, in SkinIn i, float moos, float pfad) { // was auf dem Ruecken waechst: Moos in Polstern, darin festgetretener Pfad
	vec4 w = wolke(i.p * 0.55), k = korn(i.p * 3.1), z = zelle(i.p * vec3(5.2, 5.2, 3.0)), f = korn(i.p * 21.0); float m = stufe(0.30, 0.52, moos + (w.w - 0.5) * 0.75 + (k.w - 0.5) * 0.35 - i.kante * 0.2); if (m <= 0.001) return; Surf o = s;
	vec3 g = mix(ton(0x222c17), ton(0x55682f), satt((1.0 - z.x) * 0.9 + (f.w - 0.5) * 0.7 * feld(i, 0.05))); g = mix(g, ton(0x7a7a3c), stufe(0.52, 0.74, w.w) * 0.55); g = mix(g, ton(0x3c5a3f), stufe(0.46, 0.28, w.w) * 0.6); o.c = g * (0.72 + 0.55 * k.w);
	vec3 e = mix(ton(0x4a3f31), ton(0x7b6c54), satt(k.w * 0.8 + f.w * 0.5 - 0.1)); float p = stufe(0.35, 0.75, pfad + (k.w - 0.5) * 0.5 + (w.w - 0.5) * 0.25); o.c = mix(o.c, e, p); hub(o, i, k.xyz * 0.16 + (f.xyz * 0.10 + korn(i.p * 9.0).xyz * 0.16) * feld(i, 0.06) * (1.0 - 0.6 * p)); o.rau = 1.0; o.fell = 0.8 * (1.0 - p); o.haut = 0.0; o.klar = 0.1 * (1.0 - p); o.schimmer = vec3(0.0); o.ao = s.ao * mix(0.62 + 0.38 * (1.0 - z.x), 1.0, p); s = stoffMische(s, o, m); s.c = mix(s.c, s.c * 0.55, stufe(0.0, 0.5, m) * stufe(1.0, 0.6, m)); }
void haut(inout Surf s, in SkinIn i, float hellk, float flecken) { // nackte Haut: grosse Wolken, laengs gezogene Falten, feine Risse, bleiche Tupfen
	vec4 a = wolke(i.p * 0.17), b = wolke(i.p * 0.62 + 7.0), e = korn(streck(i.p, vec3(1.0, 0.0, 0.0), 6.5) * 0.95 + a.xyz * 0.10), g = korn(streck(i.p, vec3(1.0, 0.0, 0.0), 2.2) * 4.3 + 3.0); vec4 z = zelleNah(i.p / 0.11, feld(i, 0.07)); float f1 = feld(i, 0.5), f2 = feld(i, 0.14), f3 = feld(i, 0.05);
	vec3 dunkel = mix(ton(0x26323d), ton(0x475a66), a.w * 0.8 + 0.2 * b.w), licht = mix(ton(0x7d827e), ton(0xb3b1a4), b.w); s.c = mix(dunkel, licht, hellk); s.c = mix(s.c, ton(0x5d6f74), stufe(0.60, 0.74, b.w) * 0.55 * (1.0 - hellk)); s.c = mix(s.c, ton(0x93a0a2), stufe(0.68, 0.80, korn(i.p * 2.6 + 21.0).w) * stufe(0.50, 0.66, wolke(i.p * 0.30 + 5.0).w) * flecken * 0.38);
	float falte = grat(e.w, 0.036) * f1, fein = grat(g.w, 0.030) * f2; float netz_ = stufe(0.12, 0.0, z.y) * f3; s.c = tusche(s.c, satt(falte * (0.10 + 0.42 * stufe(0.40, 0.62, a.w)) + fein * 0.26 + netz_ * 0.24)); s.c *= 0.86 + 0.26 * korn(i.p * 7.0).w; s.c = warm(s.c, b.w, 0.35);
	hub(s, i, a.xyz * 0.05 + b.xyz * 0.10 - e.xyz * sign(e.w - 0.5) * grat(e.w, 0.10) * 0.13 * f1 - g.xyz * sign(g.w - 0.5) * grat(g.w, 0.09) * 0.09 * f2 + richt(z.z) * 0.06 * f3); s.rau = 0.58 - 0.10 * (b.w - 0.5) + 0.25 * falte; s.haut = 0.42; s.klar = 0.16; s.ao *= 1.0 - 0.25 * falte; }
void look(inout Surf s, in SkinIn i) {
	float nacht = i.arg.x; if (i.look == 6) { s.c = ton(0x7a5a2c); stoffAuge(s, i, i.uv, 0, 0.02 + 0.10 * nacht + 0.12 * i.arg.z); return; }
	if (i.look == 4) { float r = i.uv.x; vec4 k = korn(i.p * 3.0); s.c = mix(ton(0x0b0d10), ton(0x2a2f33), stufe(0.55, 1.0, r) * k.w); s.rau = 0.22; s.klar = 0.5; s.ao = mix(0.25, 1.0, r); return; }
	if (i.look == 3) { // Kristall: gerippter Kegel, im Grund ein Kern aus Licht
		float r = i.uv.y, h = stufe(0.0, 0.9, r), rip = 0.5 + 0.5 * cos(i.uv.x * 6.2831); vec3 f = mix(mix(ton(0x7fa9c4), ton(0xb7a6dc), i.c.r), ton(0xd9e6e0), 0.35 * i.c.g); s.c = f * mix(0.42, 1.0, h) * (0.80 + 0.22 * rip); float kern = stufe(1.0, 1.55, r); stoffKristall(s, i, 0.20, mix(f, TON, 0.55) * (0.12 + 0.75 * nacht) * (0.35 + 0.65 * h + 1.2 * kern) * (0.7 + 0.9 * i.arg.z * nacht)); vec4 k = korn(i.p * 9.0); s.c = mix(s.c, mix(ton(0x4d5a5a), ton(0x86908a), k.w), stufe(0.55, 0.0, r) * 0.75); s.rau = mix(0.55, s.rau, h); s.c *= 1.0 - 0.55 * kern; return; }
	if (i.look == 5) { // Flosse: vorn dicke Haut, hinten duenne Haut mit Strahlen
		float u = i.uv.y, l = i.uv.x, duenn = stufe(0.58, 0.98, u + 0.10 * (korn(i.p * 0.5).w - 0.5)) * stufe(0.02, 0.25, l), unten = 1.0 - i.c.r; Surf o = s; haut(s, i, 0.10 + 0.62 * unten * stufe(1.0, 0.35, l), 0.5); s.c = mix(s.c, ton(0xa3aaa6), stufe(0.055, 0.0, u) * 0.35);
		 if (duenn > 0.0) { o.c = mix(ton(0x3a5262), ton(0x7f9aa4), stufe(0.55, 1.0, u)); stoffMembran(o, i, vec3(-0.94, 0.34 * sign(i.p.y), 0.0), 0.95, 0.0); float str = grat(korn(vec3(i.p.y * 1.25 + i.p.x * 0.25 * sign(i.p.y), 2.0, i.p.x * 0.06)).w, 0.05); o.c = tusche(o.c, str * 0.45); o.durch = vec3(0.50, 0.74, 0.86) * 0.9; s = stoffMische(s, o, duenn); s.c = mix(s.c, ton(0xc6d4da), stufe(0.90, 1.0, u) * 0.5); }
		if (nacht > 0.02) { vec4 z = zelle(vec3(i.p.xy * 0.95, 4.0)); s.glut += TON * nacht * stufe(0.16, 0.06, z.x) * step(0.66, z.z) * stufe(0.08, 0.3, l) * (0.5 + 1.2 * i.arg.z) * (0.4 + 0.6 * sin(i.zeit * 0.8 + z.z * 40.0) * sin(i.zeit * 0.8 + z.z * 40.0)); }
		float nv = satt(dot(s.n, i.v)); s.schimmer += vec3(0.06, 0.10, 0.13) * pow(1.0 - nv, 4.0); s.rau = mix(s.rau, 0.22, i.arg.w); return; }
	if (i.look == 2) { haut(s, i, 0.10, 0.2); float r = i.uv.y, f = 0.5 + 0.5 * sin(r * 44.0 + 2.0 * korn(i.p * 2.0).w); s.c = tusche(s.c, f * f * 0.24 * stufe(0.02, 0.15, r)); s.c = mix(ton(0x232a30), s.c, stufe(0.0, 0.07, r)); s.rau = mix(0.18, s.rau, stufe(0.0, 0.2, r)); s.c *= 0.75 + 0.25 * i.c.a; s.ao = i.c.a; return; }
	float a = min(abs(i.uv.x), 6.28318 - i.uv.x), x = i.uv.y, kopf = stufe(18.0, 24.0, x); vec4 gr = wolke(i.p * 0.14 + 3.0); s.ao = i.c.a;
	float bauch = stufe(1.92, 2.45, a + (gr.w - 0.5) * 1.1 - 0.10 * stufe(-10.0, -28.0, x)); haut(s, i, bauch * 0.92, stufe(1.0, 1.5, a) * stufe(2.7, 2.1, a));
	float m = maul(x), im = stufe(19.8, 21.4, x); // Kehlfurchen und Maulspalte, wie relief() im Kern
	float fu = stufe(1.0, 7.0, x) * stufe(33.4, 30.5, x) * stufe(m + 0.10, m + 0.26, a), co = cos((3.14159 - a) * 42.0); s.c = tusche(s.c, fu * stufe(0.35, 0.95, co) * 0.62); s.ao *= 1.0 - 0.45 * fu * stufe(0.2, 0.95, co); s.c = mix(s.c, s.c * vec3(1.16, 0.96, 0.90), fu * stufe(0.1, 0.8, co) * 0.6);
	float spalt = im * stufe(0.034, 0.008, abs(a - m + 0.006 * sin(x * 3.0))); s.c = mix(s.c, ton(0x101317), spalt * 0.92); s.ao *= 1.0 - 0.6 * spalt; s.c = mix(s.c, ton(0x87908e), im * stufe(0.11, 0.05, abs(a - m - 0.055)) * (1.0 - spalt) * 0.42);
	float na = narben(vec2(x, a * 8.0), i.p.y); if (na > 0.0) { vec4 k = korn(i.p * 4.0); float n1 = na * stufe(0.24, 0.42, k.w + na * 0.3); s.c = mix(s.c, mix(ton(0x9a9c98), ton(0xc2b8ae), k.w), n1 * 0.72); s.rau = mix(s.rau, 0.36, n1); hub(s, i, k.xyz * 0.10 * n1); }
	if (a > 0.95) { vec4 z = zelle(i.p / 0.21); float da = stufe(0.56, 0.70, wolke(i.p * 0.42 + 11.0).w + 0.10 * kopf) * feld(i, 0.12) * step(0.35, z.z); s.c = mix(s.c, mix(ton(0x71807f), ton(0xb9c2bd), z.w), stufe(0.40, 0.30, z.x) * da * 0.8); s.c = mix(s.c, ton(0x1b2226), stufe(0.14, 0.09, z.x) * da * 0.8); } // feiner Bewuchs, zu klein fuers Netz
	float strae = korn(vec3(x * 3.4, a * 0.8, 9.0)).w, haengt = stufe(0.80, 1.30, a) * stufe(1.75, 1.0, a + (strae - 0.5) * 0.9) * i.c.r; grund(s, i, i.c.r * stufe(1.36, 0.92, a + (strae - 0.5) * 0.55) + haengt * 0.12, i.c.g);
	linien(s, i, a, x); float nv = satt(dot(s.n, i.v)); s.schimmer += vec3(0.05, 0.08, 0.11) * pow(1.0 - nv, 4.0) * stufe(0.8, 1.4, a); s.rau = mix(s.rau, 0.20, i.arg.w * stufe(0.9, 1.2, a) * 0.7);
}
