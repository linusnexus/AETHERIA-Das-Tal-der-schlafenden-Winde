// Nyxar: Leib, Adern, Kern, Augen, Panzer, Sense, Tuecher, Schatten am Boden. Netze aus nyxBody (NyxarGeo.cpp), Fassungen wie NyxLook
// arg: x Treffer 0..1, negativ: vergeht zu Gold | y Phase, Nachkomma Herzschlag/2 | z Glut der Schneide in 15 Stufen, Nachkomma wie weit der Kern offen steht
// Schatten am Boden: x Pfeiler, die stehen (je Pfeiler ein Bit), y z Mitte der Halle
#define SKIN_LOCH
#define SKIN_DUAL
bool pfeiler(vec2 q, int maske) { // Gegenstueck zu hexC und hexAt in Throne.cpp
	for (int i = 0; i < 19; ++i) { bool innen = i < 7; int k = innen ? i - 1 : (i - 7) / 2, halb = innen ? 0 : (i - 7) % 2; float r = i == 0 ? 0.0 : innen ? 8.487 : halb == 0 ? 16.974 : 14.700, a = 0.5235988 + 1.0471976 * float(k) + 0.5235988 * float(halb); vec2 e = q - r * vec2(cos(a), sin(a)); if (dot(e, e) > 24.5) continue;
		float w = 0.0; for (int j = 0; j < 3; ++j) { float b = 0.5235988 + 1.0471976 * float(j); w = max(w, abs(dot(e, vec2(cos(b), sin(b))))); } if (w < 4.262) return (maske >> i & 1) == 1; }
	return false;
}
void look(inout Surf s, in SkinIn i) {
	if (i.look != 8) { float d = dot(i.n, i.v); s.c = vec3(0.0); s.glut = d < 0.0 ? vec3(-d, 0.0, 0.0) : vec3(0.0, d, 0.0); return; } //DBG
	if (i.look == 8) { if (!pfeiler(i.wp.xy - i.arg.yz, int(i.arg.x + 0.5))) discard; vec4 w = wolke(i.wp * 0.55 + vec3(0.0, 0.0, i.zeit * 0.12)); s.c = ton(0x0b0813) * (0.7 + 0.6 * w.w); s.n = vec3(0.0, 0.0, 1.0); s.rau = 0.34 + 0.3 * w.w; s.haut = 0.0; s.fell = 0.0; s.schimmer += ton(0x3a2470) * 0.25 * stufe(0.05, 0.0, abs(w.w - 0.5)); return; }
	float hot = max(i.arg.x, 0.0), gold = max(-i.arg.x, 0.0), ph = floor(i.arg.y), takt = fract(i.arg.y) * 2.0, offen = fract(i.arg.z), schneide = floor(i.arg.z) / 15.0;
	const vec3 VIOL = vec3(0.253, 0.0742, 1.0); vec3 vc = mix(mix(VIOL, vec3(0.631, 0.147, 1.0), (ph - 1.0) * 0.5), vec3(1.0, 0.738, 0.323), max(gold, hot * 0.3));
	if (i.look == 1) { // Leib: nasse, fast schwarze Haut ueber Muskeln, in der Tiefe zieht Rauch, Risse geben das Licht der Adern frei
		vec3 g = s.c; s.c = mix(g, ton(0x1d1a2c), 0.55); stoffHaut(s, i, 0.0085, 1.0); vec4 w = wolke(i.p * 7.0 + vec3(0.0, 0.0, -i.zeit * 0.05)), f = korn(streck(i.p, vec3(0.0, 0.0, 1.0), 3.5) / 0.012); float nv = satt(dot(i.n, i.v));
		s.c = mix(s.c, vec3(hell(s.c)) * vec3(0.82, 0.86, 1.32), 0.75) * (0.62 + 0.75 * w.w); s.c = tusche(s.c, stufe(-0.05, -0.7, i.kante) * 0.7); s.c = mix(s.c, ton(0x57527a), stufe(0.25, 0.9, i.kante) * 0.35 * (0.6 + 0.7 * f.w)); hub(s, i, f.xyz * 0.16 * feld(i, 0.006));
		s.rau = mix(0.30, 0.62, w.w * 0.6 + f.w * 0.4); s.klar = 0.16; s.haut = 0.12; s.schimmer += ton(0x4a2f96) * pow(1.0 - nv, 3.0) * (0.35 + 0.5 * w.w);
		float brust = exp(-dot(i.p - vec3(0.09, 0.0, 1.285), i.p - vec3(0.09, 0.0, 1.285)) * 95.0), r = grat(korn(i.p / 0.034 + w.xyz * 0.25).w, 0.030); s.glut += vc * brust * (0.10 + 0.35 * offen) * (0.6 + 0.6 * takt) + vc * r * brust * (1.0 + 2.0 * offen); s.glut += vec3(1.0, 0.74, 0.32) * gold * stufe(0.05, 0.0, abs(w.w - 0.62 + gold * 0.16)) * 1.4; return; }
	if (i.look == 2) { // Adern: Welle laeuft vom Kern nach aussen (uv.x Weg entlang der Ader)
		float lauf = puls(i.zeit * (0.42 + 0.12 * ph) - i.uv.x * 0.9), nv = satt(dot(i.n, i.v)); float k = 0.35 + 0.30 * takt + 0.95 * lauf + 1.3 * hot + 0.5 * offen; s.c = ton(0x120c22); s.glut = mix(vc, vec3(1.0), 0.12 + 0.30 * lauf) * k * mix(0.45, 1.25, nv * nv) * (0.7 + 0.6 * korn(vec3(i.uv.x * 40.0, i.p.yz * 30.0)).w); s.rau = 0.3; return; }
	if (i.look == 3) { // Kern: Schale aus Rissen um eine helle Tiefe
		vec3 vr = i.v * i.dreh; vec4 a = zelleGenau(i.p / 0.016 + vec3(0.0, 0.0, i.zeit * 0.10)), b = wolke((i.p - vr * 0.03) * 34.0 - vec3(0.0, 0.0, i.zeit * 0.4)); float nv = satt(dot(i.n, i.v)), sp = stufe(0.10, 0.02, a.y); s.c = ton(0x1a1030); vec3 l = mix(vc, vec3(1.0, 0.94, 1.0), 0.25 + 0.35 * offen);
		s.glut = l * (0.75 + 1.1 * takt + 1.6 * offen + 1.6 * hot) * (0.30 + 0.75 * nv * nv * (0.5 + b.w) + 1.5 * sp) + vc * pow(1.0 - nv, 2.5) * 1.2; hub(s, i, richt(a.z) * 0.35 * (1.0 - sp)); s.rau = 0.12; return; }
	if (i.look == 4) { float nv = satt(dot(i.n, i.v)); vec4 w = wolke(i.p * 60.0 - vec3(0.0, 0.0, i.zeit * 0.5)); s.c = ton(0x140c24); s.glut = mix(vc, vec3(1.0, 0.95, 1.0), nv * nv * 0.75) * (1.3 + 1.6 * nv + 1.6 * hot) * (0.75 + 0.5 * w.w) * i.c.r; s.rau = 0.15; return; }
	if (i.look == 9) { // Panzer: geschmiedetes Schwarzblech, Saum poliert, in den Fugen Violett
		s.c = ton(0x23202f); stoffMetall(s, i, 0.020, 0.75); vec4 w = wolke(i.p * 9.0); s.c = mix(s.c, s.c * vec3(0.72, 0.70, 1.10), 0.6); float g = grat(korn(i.p / 0.052 + 3.0).w, 0.016) * feld(i, 0.004); s.c *= 1.0 - 0.55 * g; s.glut += vc * g * (0.05 + 0.18 * takt + 0.5 * hot) * stufe(0.45, 0.65, w.w); s.schimmer += ton(0x5a48a8) * pow(1.0 - satt(dot(i.n, i.v)), 4.0) * 0.5; return; }
	if (i.look == 5) { // Klinge der Sense: Falten im Stahl, kalte Schneide
		s.c = mix(ton(0x23212d), ton(0x3b3850), korn(streck(i.p + wolke(i.p * 1.1).xyz * 0.12, vec3(1.0, 0.0, 0.0), 6.0) / 0.10).w); stoffMetall(s, i, 0.10, 0.55); s.rau *= 0.8; s.schimmer += ton(0x6a50d0) * pow(1.0 - satt(dot(i.n, i.v)), 3.0) * (0.35 + 0.9 * schneide); return; }
	if (i.look == 6) { float nv = satt(dot(i.n, i.v)), f = korn(i.p * 2.2 - vec3(i.zeit * 1.6, 0.0, 0.0)).w; s.c = ton(0x140e26); s.glut = mix(VIOL, vec3(0.80, 0.68, 1.0), 0.15 + 0.75 * schneide) * (0.35 + 2.4 * schneide * schneide) * (0.6 + 0.8 * f) * (0.5 + 0.8 * nv); s.rau = 0.2; return; }
	if (i.look == 7) { // Tuch: schwere Schattenseide, am Ende zerschlissen und von Licht durchzogen
		vec2 uv = vec2((i.uv.x - 0.5) * 0.085, i.uv.y * 0.27); float ende = i.uv.y * 0.5; vec4 k = korn(vec3(i.uv.x * 7.0, i.uv.y * 1.6, i.saat * 9.0 + i.c.b * 40.0)), w = wolke(i.p * 22.0); stoffSeide(s, i, uv, 0.0011, 0.5); float rand = min(i.uv.x, 1.0 - i.uv.x);
		float weg = stufe(0.34, 1.0, ende) * 0.85 + stufe(0.10, 0.0, rand) * stufe(0.12, 0.6, ende) * 0.5; float tief = k.w * 0.62 + w.w * 0.38; if (tief < weg * 0.92) discard; s.glut += VIOL * stufe(0.075, 0.0, tief - weg * 0.92) * stufe(0.35, 0.8, ende) * 0.55; s.c *= 0.75 + 0.5 * w.w; s.c = tusche(s.c, stufe(0.3, 0.0, ende) * 0.45); s.durch += ton(0x3a2470) * 0.20 * ende; return; }
	if (i.mat == 28) { s.c = ton(0x6a48c8); stoffKristall(s, i, 0.022, vc * (0.35 + 0.5 * takt + 0.6 * hot)); return; }
	if (i.mat == 22) { s.glut = vc * (0.8 + 0.5 * takt + 1.4 * hot) * (0.6 + 0.6 * satt(dot(i.n, i.v))); return; }
	if (i.mat == 8) { s.c = ton(0x9a7436); stoffMetall(s, i, 0.006, 0.7); s.c *= 0.8; return; }
	if (i.mat == 26) { s.c = mix(ton(0x2a2534), ton(0x9d95a8), stufe(0.08, 0.35, hell(i.c.rgb))); stoffHorn(s, i, dot(i.p, vec3(-0.2, 0.0, 0.98)), 0.010, 0.55); return; }
	stoffMat(s, i);
}
