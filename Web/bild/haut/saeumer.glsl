// Letzter Saeumer: Gebein mit verdorrter Haut, Loden, Hanf, Raef, Laternen, Augen. Netz aus SaeumerNetz.h
// arg: x Abschnitt 0..1 (0 fahl, 1 rasend), y Laterne 0..1 + 2 * Herzflamme in 15 Stufen, z Nebelleib 0..1, darueber bis 2 vergeht der Leib ganz im Nebel, w Art des Vergehens
#define SKIN_DUAL
#define SKIN_LOCH
#define SKIN_DOPPELT
#define SKIN_LIFT
#ifdef FARBE
#define HINTEN (!VORN)
#else
#define HINTEN false
#endif
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) { // im Nebel wallt der Umriss, die Augen und Flammen bleiben stehen
	float nb = clamp(arg.z, 0.0, 1.0); if (nb < 0.01 || fassung == 7 || fassung == 8) return p; vec3 q = p * 2.1; return p + n * nb * 0.085 * (sin(q.x * 1.7 + zeit * 1.9) + sin(q.y * 2.3 - zeit * 1.3) + sin(q.z * 1.9 + zeit * 2.4));
}
const vec3 KALT = vec3(0.21, 0.66, 0.62), GELB = vec3(1.0, 0.60, 0.10), FAHL = vec3(0.70, 1.0, 0.32);
void nebel(inout Surf s, in SkinIn i, float nb) { // Leib aus Nebel: graue Schwaden ziehen durch, am Rand dicht, in der Mitte gerissen
	if (nb < 0.01) return; float k = satt(nb), fort = satt(nb - 1.0); vec4 w = wolke(i.wp * 0.75 + vec3(i.zeit * 0.10, -i.zeit * 0.07, -i.zeit * 0.42)), v = wolke(i.wp * 2.3 - vec3(0.0, 0.0, i.zeit * 0.8)); float t = w.w * 0.68 + v.w * 0.32, nv = satt(dot(i.n, i.v)), saum = pow(1.0 - nv, 2.0);
	s.c = mix(s.c, mix(ton(0x2b3335), ton(0xaebcbb), stufe(0.30, 0.72, t)), k * 0.86); s.metall *= 1.0 - k; s.klar *= 1.0 - k; s.rau = mix(s.rau, 0.95, k); s.schimmer += ton(0x9fc9c6) * saum * k * 0.8; s.glut *= 1.0 - 0.75 * k; s.a *= 1.0 - k * 0.72 * stufe(0.60, 0.44, t); s.a *= 1.0 - stufe(t - 0.12, t + 0.12, fort * 1.2 - 0.1) * step(0.001, fort);
}
void look(inout Surf s, in SkinIn i) {
	float ph = satt(i.arg.x), herz = floor(i.arg.y * 0.5) / 15.0, lat = i.arg.y - floor(i.arg.y * 0.5) * 2.0, nb = i.arg.z, nv = satt(dot(i.n, i.v)); vec3 flam = mix(GELB, FAHL, ph * 0.75); int l = i.look;
	if (l == 0) { l = i.mat == 13 ? 6 : i.mat == 12 ? 5 : i.mat == 9 ? 4 : i.mat == 11 ? 3 : i.mat == 10 ? 12 : i.mat == 22 ? 7 : 0; if (l == 6) herz = 0.0; if (l == 0) { stoffMat(s, i); return; } }
	if (l == 1) { // Bein und Haut: c.r wieviel verdorrte Haut darueber spannt, c.g Flecken
		vec4 w = wolke(i.p * 2.1), k = korn(i.p / 0.030); float haut = satt(stufe(0.30, 0.62, i.c.r * 0.75 + (w.w - 0.5) * 0.9)); float fuge = stufe(0.02, -0.55, i.kante), grat_ = stufe(0.15, 0.75, i.kante); vec3 bein = mix(ton(0x74746c), ton(0xb4b3a6), stufe(0.3, 0.8, w.w)); s.c = bein; stoffKnochen(s, i, vec3(1.0, 0.0, 0.0), 0.050, 0.85); s.c = mix(s.c, vec3(dot(s.c, vec3(0.30, 0.59, 0.11))) * vec3(0.90, 1.0, 1.02), 0.68); vec3 bc = s.c; float br = s.rau; // aschgrau, nicht elfenbein
		s.c = mix(ton(0x26282a), ton(0x4a4a47), k.w); stoffHaut(s, i, 0.035, 1.0); float sehne = pinsel(i.p, vec3(1.0, 0.0, 0.0), 0.055); s.c *= 0.62 + 0.70 * sehne; s.c = mix(s.c, ton(0x27332f), stufe(0.5, 0.85, w.w) * 0.6); // gegerbt, in Straehnen, stellenweise faulig gruen
		float naht = stufe(0.0, 0.5, haut) * stufe(1.0, 0.5, haut); s.c = mix(bc, s.c, haut); s.rau = mix(br, 0.55, haut); s.c *= 1.0 - 0.55 * naht; hub(s, i, w.xyz * 0.5 * naht); // aufgerissener Rand der Haut
		s.c = mix(s.c, ton(0x0d0f10), fuge * 0.92); s.c = mix(s.c, ton(0xdfe3da), grat_ * 0.35 * (1.0 - haut)); s.c = mix(s.c, ton(0x1b1c1b), stufe(0.55, 0.85, korn(i.p / 0.21).w + i.c.g * 0.15) * 0.72); float traene = korn(vec3(i.p.xy / 0.045, i.p.z / 0.9)).w; s.c *= 1.0 - 0.72 * stufe(0.50, 0.72, traene) * (1.0 - grat_); // dunkle Laeufe
		s.klar = 0.30 * stufe(0.45, 0.7, w.w); float riss = grat(korn(i.p / 0.30 + w.xyz * 0.10).w, 0.012 + 0.012 * ph) * feld(i, 0.01) * ph; s.glut += flam * riss * 1.6 * (0.6 + 0.4 * sin(i.zeit * 3.0 - i.p.x * 6.0)); nebel(s, i, nb); return; }
	if (l == 2 || l == 9) { // Loden und Hut: nass, schwer, Saum zerrissen
		bool hut = l == 9; vec4 w = wolke(i.p * (hut ? 6.0 : 1.7) + i.c.a * 17.0), k = korn(vec3(i.uv.x * 9.0 + i.c.a * 31.0, i.uv.y * 1.4, i.c.a * 7.0)); if (!hut) { float rand_ = 1.0 - abs(i.uv.x), ende = i.uv.y, weg = stufe(0.30, 1.0, ende) * 0.80 + stufe(0.22, 0.0, rand_) * stufe(0.05, 0.6, ende) * 0.55; float t = k.w * 0.60 + w.w * 0.40; s.a *= stufe(-0.015, 0.02, t - weg * 0.86); float loch = korn(vec3(i.uv.x * 2.3, i.uv.y * 3.1, i.c.a * 40.0)).w; s.a *= stufe(0.80, 0.775, loch + 0.05 * ph + 0.06 * ende); s.c = mix(s.c, ton(0x8b8466), stufe(0.09, 0.0, t - weg * 0.86) * 0.55); } // Fransen heller, damit der Saum zu lesen ist
		s.c = mix(s.c, ton(0x4c5550), stufe(0.45, 0.8, w.w) * 0.55); stoffTuch(s, i, hut ? i.p.xy : vec2(i.uv.x * 0.55, i.uv.y * 2.6), 0.026, 0.9); s.c *= 0.62 + 0.62 * w.w; s.c = mix(s.c, ton(0x6b5a40), stufe(0.55, 1.0, i.uv.y) * (hut ? 0.0 : 0.45) * w.w); s.c = mix(s.c, ton(0x55603c), stufe(0.62, 0.82, wolke(i.p * 0.9 + 4.0).w) * 0.5); s.rau = 0.92; s.klar = 0.20 * stufe(0.5, 0.75, w.w); s.durch += ton(0x2a2f28) * 0.10; if (HINTEN) s.c *= 0.45; nebel(s, i, nb); return; }
	if (l == 3) { stoffHolz(s, i, vec3(0.0, 0.0, 1.0), 0.030, 0.95); vec4 w = wolke(i.p * 1.6); s.c = mix(s.c, ton(0x6e685c), stufe(0.4, 0.8, w.w) * 0.55); s.c *= 0.70 + 0.5 * w.w; s.c = mix(s.c, ton(0x15110d), stufe(0.0, -0.6, i.kante) * 0.6); s.c = mix(s.c, ton(0x7f7c70), stufe(0.2, 0.75, i.kante) * 0.40); stoffMoos(s, i, 0.030, 0.22); nebel(s, i, nb); return; }
	if (l == 4) { s.c = ton(0x57534f); stoffMetall(s, i, 0.050, 0.8); vec4 w = wolke(i.p * 3.4); s.c = mix(s.c, ton(0x4a3324), stufe(0.40, 0.75, w.w) * 0.75); s.rau = mix(s.rau, 0.85, stufe(0.40, 0.75, w.w)); s.c = mix(s.c, ton(0xd2d4cd), stufe(0.25, 0.8, i.kante) * 0.55); s.c *= 0.8 + 0.4 * w.w; nebel(s, i, nb); return; } // Rost ohne Rot, blanke Schneide
	if (l == 5) { // Hanf: drei Litzen, uv.x um das Seil, uv.y Meter entlang
		float gang = i.uv.y * 6.0 + i.uv.x, lz = abs(fract(gang * 1.0 + i.uv.x * 2.0) - 0.5) * 2.0, garn = abs(fract((gang + i.uv.x * 2.0) * 5.0) - 0.5) * 2.0; vec4 w = wolke(i.p * 3.0); s.c = i.c.rgb * (0.50 + 0.75 * w.w); s.c *= mix(0.14, 1.12, sqrt(1.0 - lz * lz * 0.98)); s.c *= 0.82 + 0.24 * garn; s.c = mix(s.c, ton(0x1e1f1b), stufe(0.45, 0.8, korn(i.p / 0.18).w) * 0.7); s.rau = 0.95; s.klar = 0.12; s.schimmer += KALT * pow(1.0 - nv, 3.0) * 0.25 * ph; nebel(s, i, nb); return; }
	if (l == 6) { // blindes Glas der Laternen: im Zorn glimmt etwas darin
		s.c = ton(0x55604e); stoffGlas(s, i, 0.45); vec4 w = wolke(i.p * 5.0); s.c = mix(s.c, ton(0x23271f), stufe(0.40, 0.75, w.w) * 0.7); bool fremd = i.look == 0; float an = fremd ? satt(i.arg.y) : 0.0; vec4 r = wolke(vec3(i.p.xy * 5.0, i.p.z * 3.0 - i.zeit * 1.1)); s.glut += GELB * an * (0.7 + 2.4 * nv * nv) * (0.5 + 0.9 * r.w) + KALT * (fremd ? 0.0 : ph) * (0.12 + 0.75 * nv * nv) * r.w; s.rau = mix(0.18, 0.7, stufe(0.4, 0.75, w.w)); s.a = 1.0; if (!fremd) nebel(s, i, nb); return; }
	if (l == 7) { // Flamme: im Brustkorb und in der grossen Laterne
		vec4 w = wolke(i.p * 4.5 - vec3(0.0, 0.0, i.zeit * 1.7)), v = wolke(i.p * 11.0 - vec3(0.0, 0.0, i.zeit * 3.3)); float k = satt(nv * nv * 1.2 - 0.38 * w.w + 0.24 * v.w), an = i.c.r > 0.5 ? herz : lat; s.c = ton(0x120d05); vec3 f = i.c.r > 0.5 ? flam : GELB; s.glut = mix(f * vec3(0.85, 0.42, 0.25), mix(f, vec3(1.0, 0.92, 0.70), 0.65), k) * (0.7 + 4.2 * k * k) * (0.10 + 1.1 * an); s.rau = 0.5; if (nv < 0.16 + 0.35 * v.w && l == 7) s.a = 0.0; if (nb > 1.0) nebel(s, i, nb); return; }
	if (l == 8) { float r = length(i.p.yz - floor(i.p.yz)); vec4 w = wolke(i.p * 20.0 + i.zeit * 0.4); s.c = ton(0x05100f); s.glut = mix(KALT, vec3(0.75, 1.0, 0.97), nv * nv) * (3.0 + 4.0 * nv + 3.0 * ph) * (0.7 + 0.5 * w.w) + r * 0.0; s.rau = 0.2; if (nb > 1.5) s.glut *= 0.0; return; }
	if (l == 10) { s.c = ton(0x3a3129); stoffMembran(s, i, vec3(0.0, 0.0, 1.0), 0.10, 0.95); vec4 w = wolke(i.p * 6.0); s.a *= stufe(0.70, 0.67, korn(i.p / 0.17).w); s.c *= 0.7 + 0.6 * w.w; nebel(s, i, nb); return; }
	if (l == 11) { s.c = ton(0xa9a690); stoffHorn(s, i, dot(i.p, vec3(0.0, 0.0, 1.0)), 0.016, 0.9); vec4 w = korn(i.p / 0.03); s.c = mix(s.c, ton(0x1f1c16), stufe(0.36, 0.8, w.w) * 0.65); s.c = mix(s.c, ton(0xf2ead2), stufe(0.2, 0.7, i.kante) * 0.4); s.klar = 0.45; nebel(s, i, nb); return; }
	{ vec4 w = wolke(i.p * 2.4); stoffTuch(s, i, vec2(i.p.y + i.p.x, i.p.z), 0.030, 0.9); s.c *= 0.60 + 0.70 * w.w; s.c = mix(s.c, ton(0x1b1a14), stufe(0.0, -0.5, i.kante) * 0.6); s.c = mix(s.c, ton(0x4c5a37), stufe(0.55, 0.8, wolke(i.p * 1.2 + 9.0).w) * 0.55); s.rau = 0.9; nebel(s, i, nb); }
}
