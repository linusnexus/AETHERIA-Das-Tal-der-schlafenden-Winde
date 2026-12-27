// Mahlgast: Muehlsteine, Balken, Beschlag, Glut im Mahlspalt, Laterne. Netz aus MahlgastBody.cpp
// arg: x Hitze 0..1 (ab dem zweiten Abschnitt), y Laterne 0..1, z noch vom Gras ueberwachsen 0..1, w Art des Vergehens
#define SKIN_DUAL
float rille(vec3 p, float hitze, float zeit, out float glimm) { // Risse, durch die im Zorn die Glut scheint; laeuft von innen nach aussen
	vec4 w = wolke(p * 1.3); float r = grat(korn(p / 0.62 + w.xyz * 0.55).w, 0.020), f = grat(korn(p / 0.21 + 5.0).w, 0.022) * 0.45; float lauf = 0.5 + 0.5 * sin(length(p.yz) * 5.0 - zeit * 2.6 + w.w * 4.0); glimm = (r + f * stufe(0.45, 0.8, w.w)) * lauf; return max(r, f * 0.7) * hitze;
}
void look(inout Surf s, in SkinIn i) {
	float heiss = i.arg.x, licht_ = i.arg.y, gras = i.arg.z; const vec3 GLUT = vec3(1.0, 0.235, 0.022), HELL = vec3(1.0, 0.62, 0.22);
	if (i.look == 1 || i.look == 8) { // Stein: gepickter Sandstein, Schaerfspuren, Mehl in den Furchen, Wasserraender, Moos oben
		vec4 w = wolke(i.p * 1.7), k = korn(i.p / 0.035), g = korn(i.p / 0.007); s.c = mix(ton(0x5f625f), ton(0x9b9c93), stufe(0.25, 0.8, w.w)); s.c = mix(s.c, ton(0x7a6f5e), stufe(0.6, 0.9, wolke(i.p * 3.1 + 7.0).w) * 0.35); vec3 vorher = s.c; float riss = stoffStein(s, i, 0.55, 0.34); s.c = mix(s.c, vorher, 0.45); s.c *= 0.86 + 0.26 * k.w; s.c = mix(s.c, ton(0xc8bfae), stufe(0.78, 0.92, g.w) * 0.35 * feld(i, 0.007)); // Quarzkoerner
		float fuge = stufe(-0.03, -0.45, i.kante), blank = stufe(0.18, 0.65, i.kante); s.c = mix(s.c, ton(0xd9ccb0), fuge * 0.55 * (1.0 - heiss * 0.8)); s.c = mix(s.c, ton(0xb8b0a0), blank * 0.35); s.rau = mix(s.rau, 0.62, blank * 0.5); float lauf = korn(vec3(i.p.xy / 0.05, i.p.z / 0.6)).w; s.c *= 1.0 - 0.28 * stufe(0.5, 0.8, lauf) * (1.0 - blank);
		stoffMoos(s, i, 0.030, mix(0.22, 0.70, gras) * (1.0 - 0.85 * heiss)); s.c = mix(s.c, s.c * vec3(2.3, 2.25, 1.75), gras * stufe(0.25, 0.75, s.fell)); float gl, r = rille(i.p, heiss, i.zeit, gl); vec3 q = mix(GLUT, HELL, satt(gl * 1.3)); s.c = mix(s.c, s.c * vec3(0.30, 0.25, 0.25), heiss * 0.8); s.glut += q * (r * 2.4 + riss * heiss * 0.9) + GLUT * fuge * heiss * 0.55; return; }
	if (i.look == 2) { // Eiche: gehobelt, vergraut, an den Kanten hell gescheuert, nass am Wasserrad
		float alt = 0.72; vec3 roh = s.c; vec3 achse = i.mat == 6 ? vec3(0.0, 0.0, 1.0) : normalize(i.pn.yzx * 0.001 + vec3(1.0, 0.0, 0.0)); vec4 w = wolke(i.p * 1.9); s.c = mix(roh, ton(0x7d7468), stufe(0.45, 0.85, w.w) * 0.55); stoffHolz(s, i, achse, 0.020, alt); s.c = mix(s.c, ton(0xb59468), stufe(0.20, 0.70, i.kante) * 0.38); s.c *= 1.0 - 0.45 * stufe(-0.05, -0.6, i.kante); if (i.mat == 8 || i.mat == 9) { s.c = ton(0x4a4748); stoffMetall(s, i, 0.05, 0.6); stoffRost(s, i, 0.05, 0.35); }
		else stoffMoos(s, i, 0.022, 0.10 + 0.45 * gras); float gl, r = rille(i.p * 1.6 + 3.0, heiss, i.zeit, gl); s.c *= 1.0 - 0.45 * heiss * stufe(0.35, 0.75, w.w); s.glut += mix(GLUT, HELL, gl) * r * stufe(0.45, 0.75, w.w) * 1.5; return; }
	if (i.look == 3) { // Schmiedeeisen: schwarz, gehaemmert, Rost in den Fugen, Kanten blank
		s.c = ton(0x55524f); stoffMetall(s, i, 0.045, 0.62); vec4 w = wolke(i.p * 4.0); stoffRost(s, i, 0.045, 0.20 + 0.35 * w.w); s.c = mix(s.c, ton(0xb7a994), stufe(0.25, 0.8, i.kante) * 0.35); float rot_ = heiss * stufe(0.35, 0.85, w.w); s.glut += GLUT * rot_ * 0.35; if (i.mat == 12) { s.c = i.c.rgb; stoffMat(s, i); } return; }
	if (i.look == 5) { // Flamme in der Laterne: heller Kern, Docht, steigt
		float nv = satt(dot(i.n, i.v)); vec4 w = wolke(i.p * 5.5 - vec3(0.0, 0.0, i.zeit * 1.6)), v = wolke(i.p * 13.0 - vec3(0.0, 0.0, i.zeit * 3.1)); float k = satt(nv * nv * 1.15 - 0.35 * w.w + 0.2 * v.w); vec3 q = mix(vec3(1.0, 0.30, 0.03), vec3(1.0, 0.80, 0.42), k); q = mix(q, vec3(1.0, 0.18, 0.02) + q * 0.4, heiss * 0.45); s.c = ton(0x2a1608); s.glut = q * (1.1 + 4.6 * k * k) * (0.55 + 0.75 * licht_); s.rau = 0.3; return; }
	if (i.look == 7) { // Mahlspalt: im Frieden kaum ein Glimmen, im Zorn eine Scheibe Glut, die nach aussen getrieben wird
		float r = length(i.p.yz - vec2(0.0, 2.2)), a = atan(i.p.z - 2.2, i.p.y); vec4 w = wolke(vec3(cos(a + r * 1.4), sin(a + r * 1.4), r * 1.6 - i.zeit * 0.55) * 2.6); float h = stufe(0.25, 0.9, w.w), m = 0.10 + 0.25 * licht_ + 1.9 * heiss; s.c = ton(0x1b120d); s.glut = mix(GLUT, HELL, h * h) * (0.25 + 1.5 * h) * m; s.rau = 0.9; return; }
	if (i.look == 6) { // Kornsack: grobes Leinen, Flicken, Mehl ausgetreten
		vec4 w = wolke(i.p * 3.0); stoffTuch(s, i, vec2(i.uv.x * 0.8, i.uv.y * 0.9), 0.011, 0.75); s.c = mix(s.c, ton(0xe6dcc4), stufe(0.55, 0.85, w.w) * 0.5); return; }
	if (i.look == 9) { float d = i.uv.y; stoffTuch(s, i, vec2(i.p.y, i.p.z), 0.007, 0.8); s.c *= 0.8 + 0.3 * wolke(i.p * 5.0).w; s.klar = 0.35; return; }
	if (i.look == 10) { s.c = i.c.rgb; stoffMoos(s, i, 0.020, 1.0); s.c *= 0.8 + 0.5 * korn(i.p / 0.012).w; s.c = mix(s.c, ton(0x2b2018), heiss * 0.75); s.rau = 0.95; return; }
	stoffMat(s, i);
}
