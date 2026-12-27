// Kleidung (Kern: Aether/Wear.h). Ein Bereich je Figur fuer alles Tuch, einer fuer harte Teile; was jede Ecke ist, steckt in der uv:
//   look 0 Tuch:  k = floor(uv / 8 + .5), Rest = Meter auf dem Stoff. k.x = Gewebe + 12 * (Muster & 3), k.y = Garn + 16 * (Muster >> 2)
//                 c.rgb Farbe mit Faltenschatten, c.a > .05: quer ueber einen Saum oder ein Band .1 .. 1, darauf laufen Stiche
//   look 1 Harte Teile: Stoffnummer (Mat) = floor(uv.x / 8 + .5)
vec3 garnFarbe(int y, vec3 grund) {
	if (y == 0) return ton(0xe9dfc6); if (y == 1) return ton(0xf3efe4); if (y == 2) return ton(0xc89a4a); if (y == 3) return ton(0x9a5236); if (y == 4) return ton(0x76804c); if (y == 5) return ton(0x3f5a4c); if (y == 6) return ton(0x4d7f94); if (y == 7) return ton(0x3a466e);
	if (y == 8) return ton(0x6b4a36); if (y == 9) return ton(0x35343c); if (y == 10) return ton(0xb4bcc4); if (y == 11) return ton(0xd9b45c); if (y == 12) return ton(0x5c8d86); if (y == 13) return ton(0xb57c80); if (y == 14) return ton(0xc63f26); return min(grund * 1.55 + 0.02, vec3(0.92));
}
float kante2(float d, float w) { return stufe(w, -w, d); } // d Abstand zur Form in m, innen negativ
float schwinge(vec2 p) { float x = abs(p.x); return abs(p.y - 0.0055 + 0.62 * x - 9.0 * x * x) - 0.0024 * (1.0 - x / 0.021); } // Schwalbe: zwei Bogen
// Webmuster des Spiels, 0..1. u laengs, v quer in m; w Weichheit
float muster(int m, vec2 u, float w) {
	if (m == 1) { float y = u.y - 0.0050 * sin(u.x * 6.2832 / 0.036); float d = abs(fract(y / 0.017 + 0.5) - 0.5) * 0.017; return kante2(d - 0.0021, w); }                       // Windwellen
	if (m == 2) { vec2 z = vec2(0.052, 0.034), c = floor(u / z); u.x += mod(c.y, 2.0) * 0.026; vec2 q = (fract(u / z) - 0.5) * z; return kante2(schwinge(q), w); }                 // Schwalben
	if (m == 3) { vec2 q = abs(fract(vec2(u.x / 0.034, u.y / 0.040)) - 0.5); float d = q.x + q.y; float r = max(stufe(0.055, 0.025, abs(d - 0.40)), stufe(0.17, 0.13, d)); return r; } // Bergrauten
	if (m == 4) { vec2 z = vec2(0.044, 0.046), q = (fract(u / z) - 0.5) * z; float b = q.y + 0.010, br = 0.0055 + 0.0065 * stufe(0.016, 0.0, b) * stufe(0.022, 0.004, b); float g = max(abs(q.x) - br, max(-b, b - 0.020 + abs(q.x) * 0.55)); g = min(g, length(q - vec2(0.0, -0.0135)) - 0.0026); return kante2(g, w); } // Glocken
	if (m == 5) { float t = fract(u.x / 0.030); return max(stufe(0.24, 0.20, abs(t - 0.32)) * 0.85, stufe(0.045, 0.025, abs(t - 0.78))); }                                             // Streifen
	if (m == 6) { vec2 t = abs(fract(u / 0.045) - 0.5); return 0.5 * step(0.30, t.x) + 0.5 * step(0.30, t.y); }                                                                        // Karo
	if (m == 7) { float x = fract(u.x / 0.024), z = abs(x - 0.5) * 0.024; return 0.7 * stufe(0.30, 0.20, abs(fract((u.y + z) / 0.0075) - 0.5)); }                                        // Fischgrat
	if (m == 8) { float y = u.y - 0.007 * sin(u.x * 6.2832 / 0.060); float o = fract(y / 0.036 + 0.5) - 0.5; float d = abs(o) * 0.036 - 0.0014; vec2 b = vec2(fract(u.x / 0.020) - 0.5, 0.0) * 0.020; float s = mod(floor(u.x / 0.020), 2.0) * 2.0 - 1.0; vec2 q = vec2(b.x, o * 0.036 * s - 0.0065); q = mat2(0.80, 0.60, -0.60, 0.80) * q; d = min(d, length(q * vec2(0.55, 1.25)) - 0.0036); return kante2(d, w); } // Ranken
	if (m == 9) { vec2 z = vec2(0.026, 0.013); float r = floor(u.y / z.y); float x = (fract(u.x / z.x + 0.5 * mod(r, 2.0)) - 0.5) * z.x, y = fract(u.y / z.y) * z.y; return kante2(abs(length(vec2(x, y)) - 0.0118) - 0.0011, w); } // Schuppen
	if (m == 10) { float c = floor(u.x / 0.011), h = fract(sin(c * 12.99) * 437.58); float x = (fract(u.x / 0.011) - 0.5) * 0.011 + 0.0022 * sin(u.y * 70.0 + h * 6.0), y = fract(u.y / 0.075 + h); return kante2(abs(x) - 0.0013 - 0.0022 * stufe(0.66, 0.74, y) * stufe(0.96, 0.84, y), w) * stufe(0.0, 0.10, y); } // Halme
	if (m == 11) { vec2 q = vec2(u.x / 0.030, u.y / 0.044); float c = floor(q.x), h = fract(sin(c * 7.7) * 91.7); float y = fract(q.y + h) * 0.044, x = abs(fract(q.x) - 0.5) * 0.030, br = 0.0085 * stufe(0.044, 0.012, y) * stufe(0.0, 0.010, y); return max(kante2(abs(x - br) - 0.0009, w) * step(0.002, y) * step(y, 0.042), kante2(x - 0.0006, w) * step(0.008, y) * step(y, 0.036) * 0.6); } // Splitter
	if (m == 12) { vec2 z = vec2(0.046, 0.044), c = floor(u / z); vec2 q = (fract(vec2(u.x / z.x + 0.5 * mod(c.y, 2.0), u.y / z.y)) - 0.5) * z; float r = length(q), a = atan(q.y, q.x), f = (abs(fract(a / 1.0472) - 0.5)) * 1.0472; vec2 p = r * vec2(sin(f), cos(f)); p.x = abs(r * sin(0.5236 - f)); p.y = r * cos(0.5236 - f); float d = max(p.x - 0.0009, p.y - 0.015); d = min(d, max(abs(p.x - (p.y - 0.0075) * 0.8) - 0.0009, max(p.y - 0.0125, 0.0075 - p.y))); return kante2(d, w); } // Flocken
	if (m == 13) { vec2 z = vec2(0.026, 0.030), c = floor(u / z); float h = fract(sin(dot(c, vec2(12.99, 78.23))) * 4375.5); vec2 q = (fract(u / z) - 0.5) * z; q.x += 0.004 * (h - 0.5); return kante2(length(q * vec2(1.7 + 1.6 * q.y / 0.012, 1.0)) - 0.0030 - 0.0045 * h, w); } // Funken
	if (m == 14) { vec2 z = vec2(0.050, 0.050), q = (fract(u / z) - 0.5) * z; float r = length(q), a = atan(q.y, q.x); float d = abs(r - 0.0185) - 0.0010; d = min(d, max(abs(r - 0.0150) - 0.0018, (abs(fract(a / 0.5236) - 0.5) - 0.10) * 0.5236 * r)); d = min(d, max(abs(q.x) - 0.0008, abs(q.y - 0.005) - 0.005)); d = min(d, max(abs(q.y) - 0.0008, abs(q.x - 0.0035) - 0.0035)); return kante2(d, w); } // Stundenringe
	if (m == 15) { float c = floor(u.x / 0.034), x = (fract(u.x / 0.034) - 0.5) * 0.034, y = fract(u.y / 0.056) * 0.056; float br = 0.0145 * stufe(0.056, 0.006, y); float d = max(abs(x) - 0.0006, y - 0.052); float f = abs(fract((y - abs(x) * 0.7) / 0.0070) - 0.5) * 0.0070 - 0.0014; return kante2(min(d, max(f, abs(x) - br)), w) * stufe(0.0, 0.003, y); } // Farn
	return 0.0;
}
// Falten im Hosenbein: x um das Bein (0 aussen, + hinten), y ab dem Schritt nach unten negativ. w: Tiefe 0..1 (1 im Tal), xy: Steigung laengs x und y
vec2 knick(float q, float w) { float f = fract(q) - 0.5, t = 1.0 - satt(abs(f) * 4.6); t *= t; float st = 0.45 + 0.75 * fract(sin(floor(q) * 12.9898 + w * 7.1) * 43758.5453); return vec2(t, sign(f) * (1.0 - t) * stufe(0.5, 0.12, abs(f))) * st; } // Tal und Neigung einer Falte
vec3 beinfalten(vec2 u, float seite) { // Tal, Neigung laengs, Neigung quer. Bestimmte Falten an ihrem Ort: Kniekehle, Zug aus dem Schritt, Stau ueber dem Stiefel; am Oberschenkel bleibt das Tuch glatt
	float y = -u.y, xb = u.x - 0.125, dk = y - 0.40; vec4 k = korn(vec3(u / 0.085, seite * 3.0 + 1.0)), l = korn(vec3(u.x / 0.05, u.y / 0.020, seite * 3.0 + 9.0)); float stoer = (k.w - 0.5) * 1.3, bruch = 0.35 + 0.65 * stufe(0.34, 0.58, l.w); vec3 r = vec3(0.0);
	float e = stufe(0.135, 0.035, abs(dk)) * (0.42 + 0.58 * stufe(0.18, 0.05, abs(xb))); vec2 f = knick(dk / (0.036 * (1.0 + abs(xb) * 2.6)) + stoer + 0.5, seite) * e * bruch; r.xy += f;
	float dx = u.x < 0.0 ? u.x + 0.19 : max(0.19 - u.x, 0.0), w = atan(y + 0.02, dx + 0.02); e = stufe(0.25, 0.07, length(vec2(dx, y))) * stufe(0.0, 0.03, y); f = knick(w * 3.4 + stoer * 0.45, seite + 3.0) * e; r += vec3(f.x, f.y * cos(w), f.y * sin(w) * (u.x < 0.0 ? 1.0 : -1.0));
	e = stufe(0.45, 0.53, y) * 0.95; f = knick(y / 0.043 + 0.55 * sin(u.x * 11.0 + seite * 2.0) + stoer * 1.1, seite + 5.0) * e * bruch; r.xy += f; return r;
}
void look(inout Surf s, in SkinIn i) {
#ifdef RUESTUNG
	if (i.look >= 64) { ruestung(s, i); return; } // Teile der Schmiede, siehe ruestung.glsl
#endif
	if (i.look == 1) { // Metall, Holz, Papier, Glas
		int m = int(floor(i.uv.x / 8.0 + 0.5)); s.c = i.c.rgb;
		if (m == 8 || m == 9) stoffMetall(s, i, 0.009, 0.45); else if (m == 24) stoffLeder(s, i, 0.004, 0.45); else if (m == 13) stoffGlas(s, i, 0.3);
		else if (m == 22 || m == 23) { s.glut = s.c * (0.9 + 0.25 * wolke(i.p * 30.0 + vec3(0.0, 0.0, -i.zeit * 0.5)).w); s.rau = 0.3; }
		else if (m == 2 || m == 3 || m == 6 || m == 7 || m == 11 || m == 18) { vec4 w = korn(i.p * vec3(260.0, 260.0, 22.0)); s.c *= 0.70 + 0.55 * w.w; hub(s, i, w.xyz * 0.08 * feld(i, 0.004)); s.rau = 0.58; s.glanz = 0.35; }
		else { vec4 w = wolke(i.p / 0.030), k = korn(i.p / 0.0025); s.c *= (0.86 + 0.22 * w.w) * (0.95 + 0.10 * k.w); s.c = mix(s.c, s.c * vec3(0.80, 0.66, 0.46), stufe(0.58, 0.80, w.w) * 0.45); hub(s, i, w.xyz * 0.10 + k.xyz * 0.05 * feld(i, 0.0025)); s.rau = 0.88; s.glanz = 0.2; } // Papier: vergilbt, gewellt
		s.ao = 1.0; return;
	}
	vec2 k = floor(i.uv / 8.0 + 0.5), u = i.uv - k * 8.0; int gw = int(mod(k.x + 0.01, 12.0)), mu = int((k.x + 0.01) / 12.0) + 4 * int((k.y + 0.01) / 16.0), ga = int(mod(k.y + 0.01, 16.0)); vec3 grund = i.c.rgb; s.c = grund; s.metall = 0.0; s.haut = 0.0;
	// Richtungen des Fadens in Ruhelage
	vec3 dp = dFdx(i.p), dq = dFdy(i.p); vec2 du = dFdx(u), dv = dFdy(u); vec3 T = dp * dv.y - dq * du.y, B = dq * du.x - dp * dv.x; float det = du.x * dv.y - du.y * dv.x < 0.0 ? -1.0 : 1.0; T = normalize(T * det + 1e-9); B = normalize(B * det + 1e-9);
	vec4 w = wolke(i.p / 0.16), v = wolke(i.p / 0.040 + 7.0), kn = korn(i.p / 0.0048 + 2.0); float saum = i.c.a > 0.05 ? (i.c.a - 0.1) / 0.9 : -1.0;

	// Muster: eingewebt, also Faden fuer Faden gestuft, wo man Faeden sieht
	if (mu > 0) { float st = 0.0024, f = feld(i, st); vec2 g = mix(u, (floor(u / st) + 0.5) * st, f); float d = muster(mu, g, max(0.0005, i.px * 0.7)) * stufe(0.6, 1.8, 0.010 / max(i.px, 1e-6)); vec3 y = garnFarbe(ga, grund) * mix(1.0, clamp(hell(grund) * 4.0, 0.55, 1.0), 0.6); s.c = mix(s.c, y, d * 0.90); }

	vec3 h = vec3(0.0); s.rau = 0.90; s.fell = 0.30; s.glanz = 0.22; s.klar = 0.06;
	if (gw == 7) { stoffLeder(s, i, 0.0042, 0.55); s.glanz = 0.42; }
	else if (gw == 5) { stoffSeide(s, i, u, 0.0022, 0.2); }
	else if (gw == 8) { // Wildleder: Strich, dunkler wo er gegen das Licht liegt
		vec4 q = korn(i.p / 0.0016), r = wolke(i.p / 0.055 + 3.0); s.c *= (0.72 + 0.50 * r.w) * (0.90 + 0.20 * q.w * feld(i, 0.0016) + 0.10 * v.w); h = q.xyz * 0.10 * feld(i, 0.0016) + r.xyz * 0.10; s.fell = 0.45; s.rau = 0.95; }
	else if (gw == 3) { // Strick: Maschen als V in Saeulen
		vec2 z = vec2(0.0088, 0.0074); float x = u.x / z.x, ix = floor(x), q = fract(x) - 0.5, y = u.y / z.y + abs(q) * 1.15; float t = fract(y), f = feld(i, 0.0070); vec2 e = vec2(abs(q) - 0.25, (t - 0.5) * 0.62); float zug = 1.0 - satt(length(e * vec2(3.7, 1.9)) * 1.05), n = korn(vec3(ix * 0.41, floor(y) * 0.37, 2.0)).w;
		s.c *= mix(0.80, 0.42 + 0.66 * stufe(0.0, 0.55, zug), f) * (0.88 + 0.24 * n * f + 0.12 * (1.0 - f)) * (0.80 + 0.40 * w.w); h = (T * -sign(q) * (abs(q) - 0.25) * 4.4 + B * (t - 0.5) * 1.5) * 0.42 * f + kn.xyz * 0.05; s.fell = 0.50; s.rau = 0.96; }
	else if (gw == 4) { vec4 q = korn(i.p / 0.0030), r = wolke(i.p / 0.024); s.c *= (0.76 + 0.30 * r.w + 0.18 * q.w * feld(i, 0.003)); h = r.xyz * 0.14 + q.xyz * 0.08 * feld(i, 0.003); s.fell = 0.55; s.rau = 0.97; } // Filz
	else if (gw == 9) { // Fell: uv.x quer zum Haar, -uv.y mit dem Haar. Die Zotteln stehen im Netz (zotteln, Besatz), hier nur Straehnen und Haare, nie eine Kante quer dazu
		float krumm = (korn(vec3(u / 0.045, 1.0)).w - 0.5) * 0.010, x = u.x + krumm; vec4 f = korn(vec3(x / 0.0010, u.y / 0.034, 2.0)), g = korn(vec3(x / 0.0030, u.y / 0.050, 8.0)), b = korn(vec3(x / 0.0085, u.y / 0.075, 5.0)); float ff = feld(i, 0.0010), gf = feld(i, 0.0030), bf = feld(i, 0.0085);
		s.c *= (1.0 + (b.w - 0.5) * 0.60 * bf + (g.w - 0.5) * 0.75 * gf + (f.w - 0.5) * 0.65 * ff) * (0.84 + 0.32 * v.w); s.c = mix(s.c, vec3(hell(s.c)) * 1.30 + 0.02, stufe(0.55, 0.85, g.w) * 0.35 * gf); h = T * (b.x * 0.10 * bf + g.x * 0.12 * gf + f.x * 0.07 * ff); s.fell = 0.95; s.rau = 0.90; s.glanz = 0.12; }
	else if (gw == 10) { // Stroh: Zoepfe rundum genaeht
		float gr = 0.013, y = u.y / gr, r = floor(y), t = fract(y) - 0.5, f = feld(i, gr * 0.5); float x = u.x / 0.010 + abs(t) * 1.4 + r * 0.5, g = fract(x) - 0.5, n = korn(vec3(floor(x) * 0.7, r * 0.9, 1.0)).w; s.c *= mix(0.86, 0.52 + 0.50 * (1.0 - 4.0 * t * t) + 0.16 * (1.0 - 4.0 * g * g), f) * (0.76 + 0.44 * n) * (0.85 + 0.30 * w.w); h = (B * t * 1.5 + T * g * 0.7) * 0.5 * f; s.rau = 0.62; s.glanz = 0.35; s.fell = 0.10; }
	else if (gw == 6) { // gesteppt: Rauten, in jeder Naht ein Tal
		vec2 q = vec2(u.x + u.y * 0.62, u.x - u.y * 0.62) / 0.048, t = abs(fract(q) - 0.5), o = fract(q) - 0.5; float n = 0.5 - max(t.x, t.y), f = feld(i, 0.010), st = step(0.38, fract((t.x > t.y ? q.y : q.x) * 9.0)); s.c *= (0.60 + 0.42 * stufe(0.0, 0.11, n)) * (0.82 + 0.36 * v.w); s.c = mix(s.c, grund * 1.5, stufe(0.016, 0.006, n) * st * 0.55 * f); vec2 nei = o * (1.0 - stufe(0.5, 0.0, n) * 0.2) * stufe(0.30, 0.0, n);
		h = (T * (nei.x + nei.y) + B * (nei.x - nei.y) * 0.62) * 1.05 + v.xyz * 0.06; vec2 z = u / 0.0026; s.c *= 0.94 + 0.12 * mod(floor(z.x) + floor(z.y), 2.0) * feld(i, 0.0026); s.fell = 0.22; }
	else if (gw == 11) { vec2 q = u / 0.0095; q.x += 0.5 * mod(floor(q.y), 2.0); vec2 t = fract(q) - 0.5; float r = length(t), ring = stufe(0.17, 0.05, abs(r - 0.34)); s.c *= 0.18 + 0.95 * ring; h = (T * t.x + B * t.y) * (r > 0.34 ? 1.0 : -1.0) * ring * 1.4 * feld(i, 0.0095); s.metall = 0.85 * ring; s.rau = 0.42; s.glanz = 0.5; s.fell = 0.0; }
	else { // gewebt: 0 Leinen, 1 Koeper, 2 Wolltuch
		bool wolle = gw == 2, koeper = gw == 1; vec3 irr = korn(vec3(u / 0.021, 6.0)).xyz; u += irr.xy * (wolle ? 0.00045 : 0.00030); // kein Faden laeuft ganz gerade
		float gr = wolle ? 0.0019 : koeper ? 0.0014 : 0.0016, f1 = feld(i, gr), f2 = feld(i, gr * 6.0); vec2 q = u / gr, z = floor(q), t = fract(q) - 0.5; float kett = korn(vec3(z.x * 0.37, 3.0, q.y * 0.045)).w, schuss = korn(vec3(z.y * 0.37, 9.0, q.x * 0.045)).w, ob = koeper ? step(1.5, mod(z.x + z.y, 4.0)) : mod(z.x + z.y, 2.0);
		float ho = ob > 0.5 ? 1.0 - 4.0 * t.x * t.x : 1.0 - 4.0 * t.y * t.y, zieh = korn(vec3(u.x / 0.0060, u.y / 0.075, 4.0)).w * 0.5 + korn(vec3(u.x / 0.075, u.y / 0.0060, 14.0)).w * 0.5; // dicke und duenne Faeden ziehen sich durch
		s.c *= (1.0 + (mix(schuss, kett, ob) - 0.5) * (wolle ? 0.30 : 0.34) * f1) * mix(0.92, 0.66 + 0.42 * ho, f1 * (wolle ? 0.35 : 0.80)) * mix(1.0, 0.76 + 0.48 * zieh, f2 * (wolle ? 0.35 : 0.80)) * (0.78 + 0.44 * w.w) * (0.90 + 0.20 * v.w);
		h = ((ob > 0.5 ? T * t.x : B * t.y) * (wolle ? 0.55 : 0.85)) * f1; if (koeper) { float d = fract((u.x + u.y) / (gr * 4.0)) - 0.5; h += normalize(T + B) * d * 0.30 * feld(i, gr * 3.0); s.c *= 1.0 - 0.10 * stufe(0.1, 0.5, abs(d)) * feld(i, gr * 3.0); }
		if (wolle) { // gewalktes Tuch: kurze wirre Haare in alle Richtungen decken den Faden halb zu
			vec2 dr = vec2(0.80, 0.60) * (v.w > 0.5 ? 1.0 : -1.0); vec2 e = vec2(u.x * dr.x + u.y * dr.y, u.y * dr.x - u.x * dr.y); vec4 fl = korn(vec3(e.x / 0.0060, e.y / 0.0013, v.w * 2.0)), fm = korn(vec3(e.y / 0.0075, e.x / 0.0016, 5.0 + w.w * 2.0));
			float flor = (fl.w * 0.55 + fm.w * 0.45 - 0.5) * feld(i, 0.0016); s.c *= 1.0 + flor * 0.42; s.c = mix(s.c, vec3(hell(s.c)) * 1.30 + 0.01, stufe(0.62, 0.84, fl.w) * 0.20 * feld(i, 0.0016)); s.c *= 0.93 + 0.14 * wolke(i.p / 0.022 + 11.0).w; h += kn.xyz * 0.10 * feld(i, 0.0048); s.fell = 0.50; s.rau = 0.95; } }
	if (mu == 0 && ga == 1 && saum < 0.0) { vec3 fa = beinfalten(u, i.p.y > 0.0 ? 1.0 : 0.0); float n = feld(i, 0.010); s.c *= (1.0 - 0.46 * satt(fa.x) * n) * (1.0 + 0.16 * satt(abs(fa.y)) * n); h += (B * fa.y + T * fa.z) * 0.62 * n; } // Hosenbein
	h += w.xyz * 0.06 + v.xyz * 0.055; // kein Tuch liegt ganz glatt

	// Saum und Band: Stiche in Metern laengs, Kante leicht abgegriffen
	if (saum >= 0.0) { float f = feld(i, 0.0032), l = u.x / 0.0072, t = fract(l), strich = stufe(0.10, 0.16, t) * stufe(0.74, 0.68, t); float r = max(stufe(0.055, 0.022, abs(saum - 0.86)), (mu > 0 || gw == 7) ? stufe(0.055, 0.022, abs(saum - 0.14)) : 0.0); vec3 faden = gw == 7 || gw == 8 ? ton(0xcbb68c) * 0.75 : min(s.c * 1.45 + 0.015, vec3(0.9)); s.c = mix(s.c * (1.0 - 0.30 * r * f), faden, r * strich * 0.80 * f); s.c *= 1.0 - 0.18 * stufe(0.06, 0.0, saum) - 0.14 * stufe(0.95, 1.0, saum); }

	// Gebrauch: Kanten heller und duenner, unten Staub, in den Falten Schatten
	float ab = stufe(0.30, 0.80, i.kante + (v.w - 0.5) * 0.6); s.c = mix(s.c, mix(s.c * 1.30, vec3(hell(s.c)) * 1.22, 0.45), ab * 0.45); float sm = stufe(0.34, 0.02, i.p.z + (w.w - 0.5) * 0.26 + (v.w - 0.5) * 0.10); s.c = mix(s.c, mix(s.c, ton(0x8d7a5e), 0.45) * 0.88, sm * 0.55); s.c = tusche(s.c, satt(-i.kante) * 0.22);
	s.c = warm(s.c, w.w, 0.22); hub(s, i, h); s.ao = 1.0; s.schimmer += s.c * 0.06;
}
