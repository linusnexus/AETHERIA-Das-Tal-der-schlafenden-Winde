// Aurelion: weisses Gefieder, Goldschuppen, Lichtadern, sechs Schwingen, Krone, Dornen, Lichtfedern. Netze aus aurBody (AurelionGeo.cpp), Fassungen wie AurLook
// Leib    arg: x Glanz 0..1.2 | y drei Dornennester zu je 32 Stufen | z Phase, Nachkomma wie weit die Brust offen steht | w Truebung der Augen
// Schwingen arg: x wie oben, y Licht in den Federn. Krone arg: x Glanz, y Dicke der Rohre gegen den Reif von einem Meter. Dorn arg: x Saat
#define SKIN_LOCH
#define SKIN_DUAL
#define SKIN_LIFT
const vec3 SONNE = vec3(1.0, 0.694, 0.254), HIMMELBLAU = vec3(0.520, 0.776, 1.0), PERLE = vec3(0.50, 0.48, 0.445);
vec3 strich(vec3 n, vec2 uv) { const vec3 B = vec3(-0.94386, 0.0, -0.33035); vec3 a = normalize(B - n * dot(B, n)), b = cross(n, a), f = a * uv.x + b * uv.y; float l = length(uv); return l > 1e-5 ? f / l : a; } // Gegenstueck zu peltStroke im Kern
float stoss(float s, float zeit, float glanz) { float a = 0.5 + 0.5 * sin(zeit * 3.4 - s * 1.15), b = 0.5 + 0.5 * sin(zeit * 2.1 - s * 0.55 + 1.3); a *= a; b *= b; return 0.22 + 0.25 * glanz + (0.85 + 0.5 * glanz) * a * a + 0.5 * b * b * b; } // Lichtstoesse vom Herzen nach aussen, wie aurFlow
float nest(float y, float n) { return mod(floor(y / (n < 0.5 ? 1.0 : n < 1.5 ? 32.0 : 1024.0)), 32.0) / 31.0; }
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) {
	if (fassung == 2 && uv.y > 0.0) p += n * uv.y * (0.70 * stoss(uv.x, zeit, arg.x) - 0.45); // Adern schwellen, wo der Stoss gerade ist
	if (fassung == 4) p += n * uv.y * (nest(arg.y, floor(uv.x)) - 0.75);
	if (fassung == 9) p += n * uv.y * arg.y;
	return p;
}
#endif
void federlicht(inout Surf s, in SkinIn i, vec3 grund, float kraft) { // Licht von innen: im Schaft und in den Aesten, nie als weisse Flaeche
	float x = i.uv.x - floor((i.uv.x + 2.0) * 0.25) * 4.0, sa = floor((i.uv.y + 2.0) * 0.25), h = (i.uv.y - sa * 4.0) * 0.5 + 0.5, ast = 0.5 + 0.5 * sin((h * 30.0 - abs(x) * 6.0) * 6.2831), f = satt(1.0 - fwidth(h * 30.0) * 1.2);
	s.glut = mix(SONNE, vec3(1.0, 0.92, 0.72), 0.25) * kraft * (stufe(0.16, 0.02, abs(x)) * 0.85 + mix(0.22, 0.42 * ast * ast, f) * stufe(0.05, 0.6, h) + 0.25 * stufe(0.72, 1.0, h)); s.c = grund; s.ao = 1.0;
}
void look(inout Surf s, in SkinIn i) {
	float glanz = i.arg.x, nv = satt(dot(i.n, i.v)), puls3 = 0.5 + 0.5 * sin(i.zeit * 1.1 + i.p.x * 3.0);
	if (i.look == 1) { float len = max(length(i.uv), 0.02); vec4 w = wolke(i.p * 2.6); s.c = warm(s.c, w.w, 0.35); vec3 g = s.c * (0.90 + 0.20 * w.w) * (1.0 - 0.45 * stufe(-0.1, -0.8, i.kante)); stoffFedern(s, i, strich(i.pn, i.uv), max(0.030, len * 0.42), 0.15); float kahl = stufe(0.085, 0.045, len); s.c = mix(s.c, g, kahl * 0.72); s.ao = mix(s.ao, 1.0, kahl * 0.6); /* Kopf und Haende: helle Haut, die Zeichnung bleibt nur als Hauch */ s.schimmer += mix(vec3(0.10, 0.07, 0.03), vec3(0.05, 0.07, 0.12), w.w) * pow(1.0 - nv, 2.5) * (0.7 + 0.6 * glanz); return; }
	if (i.look == 2) { float f = stoss(i.uv.x, i.zeit, glanz); vec4 k = korn(vec3(i.uv.x * 5.0 - i.zeit * 1.4, i.p.yz * 14.0)); vec3 l = mix(mix(SONNE, vec3(1.0, 0.92, 0.72), 0.4 * glanz), HIMMELBLAU, i.mat == 28 ? 0.45 : 0.22);
		if (i.mat == 28) { s.c = mix(ton(0xffe2a8), ton(0xcfe6ff), 0.35); stoffKristall(s, i, 0.045, l * (0.25 + 0.75 * f) * (0.7 + 0.6 * k.w)); return; } s.c = ton(0xb98a3c); s.glut = l * (0.15 + 1.15 * f) * (0.55 + 0.75 * nv) * (0.7 + 0.6 * k.w); s.rau = 0.25; return; }
	if (i.look == 3) { float auf = fract(i.arg.z), ph = floor(i.arg.z), b = 0.5 + 0.5 * sin(i.zeit * (2.4 + 0.5 * ph)); b *= b; b *= b; vec3 vr = i.v * i.dreh, q = i.p - vr * 0.02; vec4 a = wolke(q * 26.0 + vec3(0.0, 0.0, -i.zeit * 0.35)), z = zelleGenau(i.p / 0.016 + a.xyz * 0.25 + vec3(0.0, i.zeit * 0.10, 0.0)); // Sonne: Granulen, dunkler Rand, helle Tiefe
		float g = stufe(0.0, 0.16, z.y); s.c = ton(0x7a4a14); s.glut = mix(vec3(1.0, 0.42, 0.07), vec3(1.0, 0.86, 0.52), satt(nv * 0.8 + g * 0.35 - 0.25 + 0.3 * auf)) * (0.75 + 0.6 * b + 1.3 * auf + 0.5 * glanz) * (0.55 + 0.55 * g * (0.6 + 0.8 * a.w) + 0.7 * nv * nv); s.rau = 0.3; return; }
	if (i.look == 4) { float n = min(floor(i.uv.x), 2.0), m = nest(i.arg.y, n); if (m < 0.03 || (i.uv.x - n) / 0.98 > m * 1.15) { s.a = 0.0; return; } s.c = ton(0x171122); stoffTinte(s, i, 0.05, 0.7); s.glut += vec3(0.105, 0.028, 0.43) * grat(korn(i.p * 40.0 - vec3(i.zeit * 0.5, 0.0, 0.0)).w, 0.05) * 0.7; return; }
	if (i.look == 5) { float sa = floor((i.uv.y + 2.0) * 0.25); vec3 grund = i.c.rgb; stoffFellkarte(s, i); s.fell = 0.45; s.schimmer += mix(vec3(0.09, 0.06, 0.02), HIMMELBLAU * 0.08, puls3) * pow(1.0 - nv, 2.0); if (sa > 7.5) { float l = 0.5 + 0.5 * sin(i.zeit * 3.2 - i.c.a * 8.0); float a0 = s.a; federlicht(s, i, s.c * (0.72 + 0.2 * l), i.arg.y * (0.20 + 0.85 * l * l)); s.a = a0; } return; }
	if (i.look == 6) { float l = 0.5 + 0.5 * sin(i.zeit * 3.2 - i.uv.x * 5.0); s.c = ton(0xb98a3c); s.glut = SONNE * i.arg.y * (0.35 + 1.5 * l * l) * (0.5 + 0.7 * nv); return; }
	if (i.look == 7) { vec4 w = wolke(i.p * 30.0 - vec3(i.zeit * 1.6, 0.0, 0.0)); s.c = ton(0x5a2418); s.glut = mix(vec3(1.0, 0.40, 0.08), vec3(1.0, 0.85, 0.5), w.w) * (0.25 + 1.5 * glanz) * (0.4 + 0.9 * w.w); return; }
	if (i.look == 8) { float p = 0.5 + 0.5 * sin(i.zeit * 2.3 + i.arg.x); s.c = ton(0x2a1a48); stoffKristall(s, i, 0.16, vec3(0.105, 0.028, 0.43) * (0.20 + 0.55 * p * p)); float tief = stufe(0.55, -0.1, i.uv.x); s.glut += vec3(0.18, 0.05, 0.62) * tief * (0.15 + 0.35 * p); s.c = tusche(s.c, tief * 0.6); return; }
	if (i.look == 9) { if (i.mat == 8) { s.c = ton(0xe8b44c); stoffMetall(s, i, 0.035, 0.12); s.metall *= 0.7; float g = grat(korn(vec3(atan(i.p.y, i.p.x) * 9.0, i.p.z * 26.0, 1.0)).w, 0.05); s.c *= 1.0 - 0.45 * g; s.glut += SONNE * g * 0.35 * glanz; return; }
		if (i.mat == 28) { s.c = i.c.rgb; stoffKristall(s, i, 0.05, i.c.rgb * (0.35 + 0.7 * glanz)); return; } s.glut = mix(SONNE, vec3(1.0, 0.9, 0.7), 0.3) * (0.5 + 0.9 * glanz) * (0.6 + 0.6 * nv); return; }
	if (i.mat == 29) { float art = floor((i.uv.x + 2.0) * 0.25), sa = floor((i.uv.y + 2.0) * 0.25);
		if (art > 1.5 && art < 2.5) { s.c = i.c.rgb; stoffHorn(s, i, dot(i.p, vec3(-0.6, 0.0, 0.8)), 0.014, 0.35); s.schimmer += SONNE * 0.05 * pow(1.0 - nv, 3.0); return; }
		if (art > 3.5 && art < 4.5) s.c = mix(s.c, ton(0xc0381c), 0.6 * i.arg.w); float kraft = i.c.a; stoffFellkarte(s, i); if (art > 4.5) { s.fell = 0.45; s.schimmer += vec3(0.09, 0.06, 0.02) * pow(1.0 - nv, 2.0); if (sa > 7.5) { float a0 = s.a; federlicht(s, i, s.c * 0.85, kraft * mix(0.35, 1.0, glanz) * stoss(1.0 - i.p.x * 1.6, i.zeit, 0.0)); s.a = a0; } } return; }
	if (i.mat == 8) { vec3 g = i.c.rgb; s.c = mix(g, ton(0xe6ad42), 0.35); vec3 h = s.c; stoffMetall(s, i, 0.020, 0.12); s.c = mix(s.c, h, 0.45); s.metall *= 0.45; s.ao = mix(s.ao, 1.0, 0.5); s.schimmer += SONNE * 0.05 * pow(1.0 - nv, 3.0); return; }
	if (i.mat == 22) { s.glut = i.c.rgb * (0.7 + 0.5 * stoss(9.0, i.zeit, glanz)); return; }
	stoffMat(s, i);
}
