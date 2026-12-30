// Sternblume und Sternsamen. Netze aus SamenGeo.cpp, dort steht der Vertrag: uv.x = Teil * 4 + Lage quer, uv.y = Lage laengs, c.a = Kranz.
// Das Netz liegt ausgewachsen und offen vor. arg: x Wuchs 0..3 | y offen 0..1 | z Licht 0..1.6 | w Achse der Bluete unter der Waagrechten. Beim Samen: y Atem, z Licht
#define SKIN_LIFT
#define SKIN_DOPPELT
const vec3 KOPF = vec3(0.95, 0.0, 4.1); const float FUSS = 0.16;
float teilVon(vec2 q) { return floor((q.x + 2.0) * 0.25); }
float wuchsMass(float w) { return w < 1.0 ? mix(0.02, 0.19, smoothstep(0.0, 1.0, w)) : w < 2.0 ? mix(0.19, 0.58, smoothstep(1.0, 2.0, w)) : mix(0.58, 1.0, smoothstep(2.0, 3.0, w)); }
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) {
	float t = teilVon(uv), u = uv.y, x = uv.x - t * 4.0;
	if (t > 4.5) { float a = arg.y; if (t < 5.5) { vec2 r = normalize(p.xy + vec2(1e-5, 0.0)); p.xy += r * (0.045 * a * u * u); p.z -= 0.030 * a * u * u; } else p = vec3(0.0, 0.0, 0.24) + (p - vec3(0.0, 0.0, 0.24)) * (0.82 + 0.30 * a); return p; } // die Huelse atmet auf und zu
	if (t > 1.5) {
		vec3 A = vec3(cos(arg.w), 0.0, -sin(arg.w)), q = p - KOPF; float h = dot(q, A); vec3 r = q - A * h; float R = length(r); vec3 d = R > 1e-4 ? r / R : vec3(0.0, 1.0, 0.0);
		if (t < 2.5 || t > 3.5) { // Blatt und Kelch: aus der offenen Bluete zurueck in die gedrehte Knospe, jedes Blatt bleibt in seinem Winkel
			float l = t > 3.5 ? 0.0 : c.a, o = smoothstep(0.0, 1.0, clamp(arg.y * (1.0 + 0.35 * l) - 0.35 * l, 0.0, 1.0)); float bauch = pow(max(sin(3.14159 * min(1.0, 0.09 + 0.91 * pow(u, 0.80))), 0.0), 0.9);
			vec2 zu = t > 3.5 ? vec2(0.012 + 0.27 * pow(max(sin(3.14159 * (0.09 + 0.72 * u)), 0.0), 0.9), 0.80 * u) : vec2(-0.02 + (0.31 - 0.10 * l) * bauch + 0.022 * x, (1.32 - 0.18 * l) * u); vec2 weit = vec2(R - FUSS, h); zu += 1e-4; weit += 1e-4;
			float w = mix(atan(zu.y, zu.x), atan(weit.y, weit.x), o), m = mix(length(zu), length(weit), o); w += (0.022 * sin(zeit * 0.9 + l * 2.0) + 0.030 * sin(zeit * 1.7 + atan(d.y, d.z) * 3.0)) * u * u * o; R = max(FUSS + m * cos(w), 0.004); h = m * sin(w);
			float dr = (1.0 - o) * 1.15 * u, cs = cos(dr), sn = sin(dr); d = d * cs + cross(A, d) * sn; p = KOPF + A * h + d * R;
		} else p = KOPF + q * mix(0.30, 1.0, smoothstep(0.35, 1.0, arg.y));
		p = KOPF + (p - KOPF) * mix(0.16, 1.0, smoothstep(0.85, 2.0, arg.x));
	} else if (t > 0.5) { p.xy *= mix(1.55, 1.0, smoothstep(0.8, 2.6, arg.x)); p.z += u * u * (0.030 * sin(zeit * 1.25 + p.x * 1.9 + p.y * 2.3) + 0.012 * sin(zeit * 2.9 + p.y * 5.0)); } // Laub: am Anfang gross gegen den Stengel
	p *= wuchsMass(arg.x); float b = p.z * p.z * 0.0042; p.x += b * (sin(zeit * 0.83) + 0.4 * sin(zeit * 1.9 + 1.0)); p.y += b * (0.8 * sin(zeit * 0.71 + 2.0) + 0.3 * sin(zeit * 1.63)); return p;
}
#endif
void look(inout Surf s, in SkinIn i) {
	float t = teilVon(i.uv), u = i.uv.y, x = i.uv.x - t * 4.0, L = i.arg.z, nv = satt(abs(dot(i.n, i.v))); vec3 f = i.c.rgb; vec4 w = wolke(i.p * 1.9), k = korn(i.p * 21.0); s.ao = 1.0;
	if (t > 1.5 && t < 4.5 && t != 3.0) { vec3 g = cross(dFdx(i.wp), dFdy(i.wp)); g = normalize(dot(g, i.v) < 0.0 ? -g : g + 1e-9); s.n = normalize(mix(s.n, g, 0.85 * stufe(0.97, 0.55, i.arg.y))); } // geschlossen stimmt die Normale des offenen Netzes nicht
	if (t > 5.5) { float b = i.arg.y; s.c = f; s.rau = 0.35; s.glut = mix(f, vec3(1.0, 0.97, 0.90), 0.45 * nv) * (0.9 + 1.5 * b) * L * (0.55 + 0.6 * nv * nv + 0.35 * w.w); return; } // Licht im Samen
	if (t > 4.5) { float r = abs(fract(x * 3.5 + 0.5 + 0.10 * w.x) - 0.5) * 2.0; if (i.c.a > 0.5) { s.c = f; s.rau = 0.45; s.schimmer = f * 0.35 * pow(1.0 - nv, 2.0); s.glut = f * L * (0.30 + 0.50 * i.arg.y) * stufe(1.05, 0.15, u); return; } // innen Perlmutt, aussen gerippte Schale
		s.c = f * (0.72 + 0.35 * k.w) * mix(0.62, 1.12, stufe(0.0, 0.7, r)); s.rau = 0.62; s.schimmer = vec3(0.10, 0.07, 0.04) * pow(1.0 - nv, 2.5); s.glut = f * L * (0.34 * stufe(0.66, 1.0, abs(x)) + 0.16 * (1.0 - r)) * (0.4 + 0.6 * i.arg.y); return; }
	if (t > 3.5) { s.c = f * (0.80 + 0.35 * w.w) * (1.0 - 0.25 * stufe(0.16, 0.0, abs(x))); s.rau = 0.6; s.klar = 0.45; s.durch = f * 1.5; s.glut = f * L * 0.05; return; }
	if (t > 2.5) { s.c = f; s.rau = 0.55; s.glut = f * L * (0.35 + 0.55 * nv + 0.35 * (0.5 + 0.5 * sin(i.zeit * 1.3 + i.p.z * 7.0 + i.p.y * 9.0))) * (0.7 + 0.5 * k.w); s.c *= 0.75 + 0.4 * k.w; return; }
	if (t > 1.5) { // Bluetenblatt: seidig, mit Adern vom Grund zum Rand, darin laeuft nachts das Licht
		float fein = satt(1.0 - i.px * 60.0), breit = x * (2.6 + 1.4 * u) + 0.22 * w.x * u, ad = 1.0 - stufe(0.0, 0.16 + 0.10 * u, abs(fract(breit + 0.5) - 0.5)), mitte = stufe(0.085, 0.0, abs(x)) * stufe(1.0, 0.55, u), netz = max(ad * 0.55, mitte) * fein;
		vec3 g = f * (0.86 + 0.24 * w.w) * (1.0 - 0.34 * netz) * mix(0.70, 1.0, stufe(0.0, 0.35, u)); s.c = g * mix(0.82, 0.42, satt(L)); /* nachts traegt das eigene Leuchten, sonst brennt ihr Licht die Adern weg */ s.rau = 0.48; s.klar = mix(0.75, 0.35, satt(L)); s.durch = f * 1.5; s.schimmer = f * 0.16 * pow(1.0 - nv, 2.2);
		float lauf = 0.5 + 0.5 * sin(u * 7.0 - i.zeit * 1.15 + i.c.a * 2.0), saum = stufe(0.62, 1.0, max(abs(x) * stufe(0.05, 0.4, u), u)), f0 = stufe(0.62, 0.86, korn(i.p * 9.0).w) * (0.5 + 0.5 * sin(i.zeit * 1.7 + w.x * 20.0));
		s.glut = f * f * L * (0.05 + 0.10 * lauf * lauf + 0.24 * saum + 0.42 * netz * (0.35 + 0.65 * lauf) + 0.5 * f0 * fein * stufe(0.15, 0.5, u)) + mix(f, vec3(1.0, 0.93, 0.78), 0.6) * L * 0.55 * stufe(0.30, 0.0, u); return; }
	if (t > 0.5) { // Laub
		float rippe = stufe(0.10, 0.02, abs(x)), seite = stufe(0.20, 0.0, abs(fract(u * 9.0 - abs(x) * 1.5) - 0.5)) * satt(1.0 - i.px * 40.0); s.c = f * (0.72 + 0.45 * w.w) * (1.0 + 0.22 * rippe + 0.13 * seite) * mix(1.0, 0.82, stufe(0.55, 1.0, abs(x))); s.rau = 0.52; s.klar = 0.5; s.durch = f * 1.5; s.schimmer = vec3(0.05, 0.09, 0.08) * pow(1.0 - nv, 2.5); s.glut = mix(vec3(0.30, 0.80, 0.62), f, 0.4) * L * (0.16 * rippe * stufe(1.0, 0.2, u) + 0.07 * seite) * (0.4 + 0.6 * sin(u * 6.0 - i.zeit * 1.2) * sin(u * 6.0 - i.zeit * 1.2)); return; }
	float fas = 0.5 + 0.5 * sin(x * 28.0 + w.x * 3.0); s.c = f * (0.78 + 0.22 * fas) * (0.85 + 0.3 * w.w); s.rau = 0.58; s.klar = 0.15; s.durch = f * 1.5; float z = fract(u * 1.6 - i.zeit * 0.16); s.glut = mix(vec3(0.35, 0.85, 0.65), f, 0.35) * L * (0.05 + 0.35 * stufe(0.75, 1.0, z) * stufe(1.0, 0.94, z) * fas); // Saft steigt als Licht
}
