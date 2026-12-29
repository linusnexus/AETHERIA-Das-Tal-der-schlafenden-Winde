// Was auf dem Himmelswal waechst und steht: Unterstand, Windbaeume, Gras, Ranken, Muschel, Wimpel, Wolkenschleier. Netz aus WalGeo.cpp und WalBau.cpp im Kern
// Fassungen: 0 nach Stoff (Laubkarten uv 10..11, Halme uv.y 0..1, Moospolster sonst), 8 Schleier, 9 Wimpel, 10 Ranke, 11 Muschel aussen, 12 innen, 13 Perle. arg: x Nacht, y Atem, z Gesang, w Naesse
#define SKIN_LOCH
#define SKIN_LIFT
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) { // der Fahrtwind kommt immer von vorn (+x)
	float boe = 0.6 + 0.4 * sin(zeit * 0.7 + p.x * 0.18);
	if (fassung == 8) { float t = uv.y; return p + vec3(0.0, sin(zeit * 0.55 + p.x * 0.4) * 0.35, sin(zeit * 0.8 + uv.x * 0.55 - t * 3.0) * 0.55 + sin(zeit * 1.7 + uv.x * 1.3 - t * 6.0) * 0.14) * t; }
	if (fassung == 9) { float t = c.a; return p + vec3(0.10 * t * sin(zeit * 3.1 - t * 5.0), sin(zeit * 6.4 - t * 9.5) * 0.30 * t + sin(zeit * 11.0 - t * 17.0 + uv.y) * 0.07 * t, sin(zeit * 2.3 - t * 4.0) * 0.12 * t); }
	if (fassung == 10) { float t = c.a * c.a; return p + n * (0.05 + 0.10 * boe) * t * (0.5 + 0.5 * sin(zeit * 2.2 + c.r * 40.0)) - vec3(0.22, 0.0, 0.0) * t * boe; }
	if (fassung == 0 && uv.x > 9.5) { float ph = zeit * 2.6 + p.x * 1.7 + p.y * 2.3 + p.z; return p + vec3(-0.05 * boe + 0.02 * sin(ph), 0.030 * sin(ph * 1.31), 0.028 * sin(ph * 0.83 + 1.0)) * (0.4 + uv.y - 10.0); }
	return p; }
#endif
vec3 achse(in SkinIn i) { vec2 ux = dFdx(i.uv), uy = dFdy(i.uv); vec3 px = dFdx(i.p), py = dFdy(i.p); float det = ux.x * uy.y - ux.y * uy.x; vec3 a = (px * uy.y - py * ux.y) * sign(det); float l = length(a); return l > 1e-9 ? a / l : vec3(1.0, 0.0, 0.0); }
float blattform(vec2 q, vec2 m, float w, float l, float b) { vec2 d = q - m; float c = cos(w), s = sin(w); d = vec2(d.x * c + d.y * s, d.y * c - d.x * s); float t = d.y / l; return t < 0.0 || t > 1.0 ? -1.0 : b * sin(3.14159 * pow(t, 0.75)) - abs(d.x); } // > 0 innen
void look(inout Surf s, in SkinIn i) {
	float nv = abs(dot(i.n, i.v)), nacht = i.arg.x;
	if (i.look == 8) { float t = i.uv.y, u = i.uv.x; vec4 w = wolke(vec3(u * 0.34, t * 1.1 - i.zeit * 0.10, 3.0 + i.c.g * 5.0)), f = korn(vec3(u * 1.7, t * 1.6 - i.zeit * 0.22, 9.0)); float fetz = stufe(0.24 + 0.42 * t, 0.62 + 0.38 * t, w.w * 0.78 + f.w * 0.30 + 0.10); s.a = fetz * i.c.a * stufe(0.0, 0.10, t) * stufe(1.0, 0.55, t) * 0.78 * stufe(0.03, 0.30, nv); s.c = mix(ton(0x9fb2c0), ton(0xe2e9ec), w.w); s.rau = 1.0; s.klar = 0.9; s.durch = vec3(0.95, 1.0, 1.05); s.haut = 0.0; s.ao = 1.0; s.glut += vec3(0.30, 0.72, 1.0) * nacht * 0.05 * (1.0 + 2.5 * i.arg.z) * fetz; return; }
	if (i.look == 9) { float t = i.uv.x, v = abs(i.uv.y - 0.5) * 2.0; vec4 k = korn(vec3(t * 9.0, i.uv.y * 3.0, 4.0)), w = wolke(vec3(t * 3.0, i.uv.y * 1.2, 1.0)); s.a *= step(t, 0.90 + 0.10 * v - 0.05 * k.w - 0.02) * (1.0 - step(0.80, k.w + 0.12 * t) * step(0.4, t)); s.c = i.c.rgb * (0.66 + 0.55 * w.w); s.c = mix(s.c, ton(0x9a6a4a), stufe(0.35, 0.9, t) * 0.28); stoffTuch(s, i, i.uv * vec2(2.7, 0.6), 0.008, 0.7); s.c = mix(s.c, ton(0xcdb48a), stufe(0.05, 0.03, abs(v - 0.80)) * 0.6 * step(t, 0.85)); s.durch = vec3(1.0, 0.45, 0.3); s.klar = 0.5; return; }
	if (i.look == 10) { float t = i.uv.y, q = abs(i.uv.x), f = korn(vec3(t * 7.0, i.uv.x * 1.6, i.c.r * 60.0)).w, g = korn(vec3(t * 2.0, i.uv.x * 4.6, i.c.r * 90.0)).w; s.a *= step(q, (0.92 - 0.55 * t) * (0.55 + 0.75 * f)) * step(t * 0.72, g + 0.28); s.c = mix(ton(0x2c3a1e), ton(0x6d7d3e), satt(f * 0.9 + 0.35 * t)) * (0.7 + 0.5 * g); s.c = mix(s.c, ton(0x8a8550), step(0.7, i.c.r) * 0.5); s.rau = 0.95; s.klar = 0.4; s.durch = ton(0x8aa04a) * 1.4; s.fell = 0.5; return; }
	if (i.look == 11 || i.look == 12) { float r = i.uv.y; s.c = i.look == 11 ? mix(ton(0x8d8472), ton(0xcfc6b4), i.c.r * 0.7 + 0.3 * korn(i.p * 9.0).w) : ton(0xd8cfdc); if (i.look == 11) { float ri = 0.5 + 0.5 * sin(r * 52.0 + 3.0 * korn(i.p * 4.0).w); s.c *= 0.72 + 0.30 * ri; hub(s, i, korn(i.p * 14.0).xyz * 0.12); s.rau = 0.6; stoffMoos(s, i, 0.12, 0.36 * stufe(0.8, 0.2, r)); } else { stoffPerlmutt(s, i, 0.05, 0.2); s.c = mix(s.c, ton(0x4a6f8c), stufe(0.72, 0.95, r) * 0.7); s.glut += vec3(0.55, 0.50, 0.85) * 0.06 * nacht; } return; }
	if (i.look == 13) { s.c = ton(0xe6def2); s.glut = vec3(0.0); stoffPerlmutt(s, i, 0.03, 0.0); s.glut += vec3(0.80, 0.76, 1.0) * (0.16 + 0.55 * nacht + 0.5 * pow(1.0 - nv, 2.0)); s.rau = 0.12; return; }
	int m = i.mat;
	if (m == 17) { float t = i.uv.y; s.c *= (0.62 + 0.62 * t) * (0.85 + 0.30 * korn(i.p * 1.3).w); s.c = mix(s.c, s.c * vec3(1.25, 1.12, 0.62), stufe(0.55, 0.75, wolke(i.p * 0.5).w) * 0.6); s.ao = mix(0.45, 1.0, t); s.rau = 0.75; s.klar = 0.55; s.durch = vec3(0.80, 1.0, 0.45); s.haut = 0.0; return; }
	if (m == 16 && i.uv.x > 9.5) { // Laubkarte: neun Blaetter an einem Zweiglein
		vec2 q = i.uv - 10.0; float best = -1.0, id = 0.0; for (int k = 0; k < 9; k++) { float f = float(k), t = f / 8.0, sd = mod(f, 2.0) * 2.0 - 1.0; vec2 a = vec2(0.5 + 0.03 * sin(f * 2.1), 0.06 + 0.66 * t); float w = -sd * (1.10 - 0.95 * t), d = blattform(q, a, w, 0.40 - 0.08 * t, 0.085); if (d > best) { best = d; id = f; } } float stiel = step(abs(q.x - 0.5), 0.012) * step(q.y, 0.78) ; s.a *= max(step(0.0, best), stiel);
		float k = korn(vec3(i.p * 3.0)).w; s.c *= (0.72 + 0.10 * mod(id * 3.7, 3.0)) * (0.78 + 0.45 * k); s.c = mix(s.c, s.c * 1.55, stufe(0.012, 0.0, best) * 0.45); s.c = mix(s.c, ton(0x5a4a38), stiel * step(best, 0.0)); s.ao = mix(0.62, 1.0, satt(q.y)); s.rau = 0.55; s.klar = 0.62; s.durch = vec3(0.78, 1.0, 0.38); s.haut = 0.0; return; }
	if (m == 16) { vec3 g = i.c.rgb; vec4 z = zelle(i.p * 6.4), w = wolke(i.p * 1.4), k = korn(i.p * 24.0); s.c = g * mix(0.30, 1.10, satt((1.0 - z.x) + (k.w - 0.5) * 0.6 * feld(i, 0.04) - 0.10)) * (0.72 + 0.55 * w.w); s.c = mix(s.c, ton(0xa89a58), stufe(0.82, 0.95, z.z) * 0.45); hub(s, i, (k.xyz * 0.16 + korn(i.p * 9.0).xyz * 0.24) * feld(i, 0.05)); s.ao *= 0.62 + 0.38 * (1.0 - z.x); s.rau = 1.0; s.fell = 0.8; s.klar = 0.15; s.haut = 0.0; return; }
	if (m == 2 || m == 3 || m == 11) { vec3 c = s.c; stoffHolz(s, i, m == 11 ? vec3(0.0, 0.0, 1.0) : achse(i), 0.014, 0.75); s.c = mix(s.c, vec3(hell(s.c)) * vec3(1.02, 1.0, 0.94), 0.35); if (i.pn.z > 0.6 && i.p.z > 1.4) stoffMoos(s, i, 0.10, 0.20); return; } // vom Wind silbergrau
	if (m == 18) { stoffRinde(s, i, vec3(-0.35, 0.0, 0.94), 0.045, 0.55); return; }
	if (m == 22) { s.glut *= 0.55 + 0.9 * nacht; return; }
	stoffMat(s, i);
}
