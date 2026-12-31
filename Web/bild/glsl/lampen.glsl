// Lampen und Streulicht. Gerechnet im Kern (Aether/Cluster.h, Rooms.h, Ambient.h, LightRig.h), hochgeladen von Web/bild/lampen.js.
//   vec3 lampen(Surf s, vec3 ort, vec3 blick)        alle Lampen der Zelle samt Glanz, ohne eigenes Leuchten
//   vec3 streulicht(vec3 ort, vec3 n, float ao)      Umgebungslicht: Himmel, besonnter Boden, Waende und Lampen der Umgebung; im Haus das Licht des Raums
//   vec3 spiegelwelt(vec3 ort, vec3 R, vec3 himmel)  was in Richtung R glaenzt: Himmel nur, wo er zu sehen ist
// uLampen: 8 Texel je Lampe (LampTex), ab Zeile 512 je zwei Zeilen ein Raum (RoomTex). uLampenRaster: 27 Zeilen Zellen (je zwei Zahlen), danach die Liste, zwei Eintraege je Zahl.
uniform highp sampler2D uLampen; uniform highp usampler2D uLampenRaster; uniform highp sampler3D uStreu; uniform highp vec4 uLampenKopf[16]; // LightHead
#define LK uLampenKopf
vec3 umgebung(float oben); float lampenSchatten(vec3 lampe, vec3 ort, vec3 n); // aus licht.glsl und vom Schattenteil
float gRaum = 0.0; int gRaumZeile = 0;                 // nach streulicht(): Anteil und Zeile des Raums, in dem der Ort liegt

uint lampenWort(int i) { return texelFetch(uLampenRaster, ivec2(i & 255, i >> 8), 0).x; }
int lampenEintrag(int i) { return int(lampenWort(6912 + (i >> 1)) >> uint((i & 1) * 16)) & 65535; }
int lampenZelle(vec3 ort) { // Tiefe: Fach 0 bis LK[2].w, dahinter logarithmisch
	vec3 d = ort - LK[0].xyz; float z = dot(d, LK[1].xyz); vec2 q = clamp((vec2(dot(d, LK[2].xyz), dot(d, LK[3].xyz)) / max(z, 0.02) * 0.5 + 0.5) * vec2(16.0, 9.0), vec2(0.0), vec2(15.5, 8.5));
	int f = z < LK[2].w ? 0 : min(23, 1 + int(log(z / LK[2].w) * LK[3].w)); return (int(q.x) + 16 * (int(q.y) + 9 * f)) * 2;
}
vec3 ausE5(uint v) { return vec3(v & 511u, v >> 9 & 511u, v >> 18 & 511u) * exp2(float(v >> 27) - 24.0); }
// Wie weit hinter der naechsten Wand (<= 0: im Raum), gleich Prism::beyond. a, b: acht Waende, k: Drehung, Boden, Decke, dach: Schraegen
float jenseits(vec3 d, vec4 a, vec4 b, vec4 k, vec3 dach) {
	float x = k.x * d.x + k.y * d.y, y = k.x * d.y - k.y * d.x; vec4 r = vec4(x, (x + y) * 0.70710678, y, (y - x) * 0.70710678), u = max(r - a, -r - b); float w = max(max(max(u.x, u.y), max(u.z, u.w)), max(d.z - k.w, k.z - d.z));
	if (dach.x != 0.0) { float t = abs(dach.x), z = d.z * sqrt(1.0 - t * t), v = (dach.x > 0.0 ? y : x) * t; w = max(w, max(z + v - dach.y, z - v - dach.z)); } return w;
}
vec4 LT(int zeile, int k) { return texelFetch(uLampen, ivec2(k, zeile), 0); }
// Zimmerecke: wie nah die zweite Flaeche ist (Wand, Boden, Decke). In der Kante treffen sich zwei, dort kommt weniger Streulicht an
float raumKante(vec3 d, vec4 a, vec4 b, vec4 k, vec3 dach) {
	float x = k.x * d.x + k.y * d.y, y = k.x * d.y - k.y * d.x; vec4 r = vec4(x, (x + y) * 0.70710678, y, (y - x) * 0.70710678), u = max(r - a, -r - b); vec2 z = vec2(max(d.z - k.w, k.z - d.z), -1e4);
	if (dach.x != 0.0) { float t = abs(dach.x), h = d.z * sqrt(1.0 - t * t), v = (dach.x > 0.0 ? y : x) * t; z.y = max(h + v - dach.y, h - v - dach.z); }
	vec2 p = vec2(max(u.x, u.y), min(u.x, u.y)), q = vec2(max(u.z, u.w), min(u.z, u.w)); if (z.y > z.x) z = z.yx; if (q.x > p.x) { vec2 t = p; p = q; q = t; } p.y = max(p.y, q.x); if (z.x > p.x) { p.y = max(p.x, z.y); p.x = z.x; } else p.y = max(p.y, z.x); return -p.y; // Abstand der zweitnaechsten
}

// Fenster: die Quelle im Raum wirft es als helles Feld auf den Boden, Sprossen und Rand werden mit dem Abstand weicher
float fensterfeld(vec3 ort, vec4 P, vec4 A, vec4 Q, vec4 K) { // P Mitte, A Richtung nach draussen + halbe Breite, Q Quelle + halbe Hoehe, K rest, Halbmesser der Quelle, -, Sprossen
	float vor = dot(ort - P.xyz, A.xyz); if (vor < 0.01) return 0.0; vec3 g = ort - Q.xyz; float hin = dot(P.xyz - Q.xyz, A.xyz), t = hin / dot(g, A.xyz); vec3 h = Q.xyz + g * t - P.xyz; vec2 m = vec2(A.w, Q.w), p = vec2(h.y * A.x - h.x * A.y, h.z);
	float w = 0.012 + K.y * (1.0 - t); vec2 r = smoothstep(m + w, m - w, abs(p)); float f = r.x * r.y; if (f <= 0.0) return 0.0;
	vec2 zahl = vec2(mod(K.w, 8.0), floor(K.w / 8.0)), feld = 2.0 * m / zahl, l = abs(fract((p + m) / feld) - 0.5) * feld, s = smoothstep(feld * 0.5 - 0.022 - w, feld * 0.5 - 0.022 + w, l) * min(vec2(1.0), 0.022 / w); s *= step(abs(p), m - feld * 0.5); return f * (1.0 - s.x) * (1.0 - s.y);
}

vec3 himmelsort(vec3 P, vec3 A) { return P - A * 2.4 + vec3(0.0, 0.0, 1.5); } // Tageslicht: von hier faellt der Himmel durch die Scheibe

vec3 lampen(Surf s, vec3 ort, vec3 blick) {
	int z = lampenZelle(ort); uint kopf = lampenWort(z); int ab = int(kopf & 65535u), n = int(kopf >> 16 & 255u); float weich = saturate(s.haut * 0.6 + s.fell * 0.5), aoFrei = 0.35 + 0.65 * s.ao, aoRaum = 0.35 + 0.65 * min(1.0, s.ao * 1.9);
	vec3 matt = ausE5(lampenWort(z + 1)) * (0.55 * aoFrei), glanz = vec3(0.0), durch = vec3(0.0), rot3 = vec3(0.0); // was nicht mehr in die Zelle passte, als Summe
	float pw = exp2(10.0 * (1.0 - s.rau) + 1.0); vec3 f0 = mix(vec3(0.08 * s.glanz), s.c, s.metall), R = reflect(-blick, s.n); float fr = pow(1.0 - saturate(dot(s.n, blick)), 5.0); bool blank = s.rau < 0.86;
	for (int i = 0; i < n; i++) {
		int e = lampenEintrag(ab + i), k = e & 511; vec4 P = LT(k, 0); vec3 d = P.xyz - ort; float dd = dot(d, d); if (dd >= P.w * P.w) continue;
		vec4 C = LT(k, 1), K = LT(k, 7), A, Q; int art = int(C.w + 0.5); bool wand = art >= 4; if (wand) art -= 4; if (art != 0 || wand) { A = LT(k, 2); Q = LT(k, 3); } vec3 L, q = d;
		float r2 = dd / (P.w * P.w), w = (1.0 - r2) * (1.0 - r2) / (1.0 + (art == 2 ? 2.5 : K.w) * r2) * float(e >> 9) * (1.0 / 127.0), D = sqrt(dd), ao = aoFrei; L = d / max(D, 0.001);
		if (wand) { float j = jenseits(s.n * 0.10 - d, LT(k, 4), LT(k, 5), LT(k, 6), Q.xyz); w *= 1.0 - smoothstep(0.02, 0.12, j); if (w <= 0.0) continue; ao = aoRaum; if (art == 2) Q.xyz = himmelsort(P.xyz, A.xyz); }
		if (art != 2) { w *= lampenSchatten(P.xyz, ort, s.n); if (w <= 0.0) continue; }
		if (art == 1) w *= mix(K.x, 1.0, smoothstep(A.w, Q.w, -dot(L, A.xyz)));
		else if (art == 2) { // Schein der Scheibe selbst, dazu das Feld
			float vor = -dot(d, A.xyz), hell = fensterfeld(ort + s.n * 0.02, P, A, Q, K); w *= smoothstep(-0.02, 0.25, vor); float nah = K.x * saturate(vor / max(D, 0.05)) * AeStep(-0.2, 0.7, dot(s.n, L)); vec3 g = normalize(Q.xyz - ort); matt += C.rgb * (w * ao * (nah + hell * (0.12 + 0.88 * AeStep(-0.05, 0.45, dot(s.n, g))))); if (blank) { float h = max(dot(s.n, normalize(g + blick)), 0.0); glanz += C.rgb * (w * hell * pow(h, pw) * (pw + 6.0) * 0.05); } continue; }
		float nl = dot(s.n, L), licht = mix(AeStep(-0.10, 0.62, nl) * 0.62 + 0.38 * saturate(nl), AeStep(-0.65, 0.90, nl), weich); vec3 E = C.rgb * (w * ao);
		matt += E * (0.07 + 0.93 * licht); rot3 += E * (AeStep(-0.6, 0.1, nl) * AeStep(0.55, 0.0, nl)); durch += E * (0.30 * saturate(0.35 - nl) + 0.55 * pow(saturate(-dot(blick, L)), 5.0));
		if (blank) { vec3 zu = R * dot(q, R) - q; float l = length(zu); vec3 G = normalize(q + zu * min(1.0, K.y / max(l, 1e-4))); float b = pw / (1.0 + pw * K.y * K.y / (dd * 6.0 + 0.01)), h = max(dot(s.n, normalize(G + blick)), 0.0); glanz += E * (pow(h, b) * (b + 6.0) * 0.05 * AeStep(-0.02, 0.20, nl)); }
	}
	float satt = max(matt.r, max(matt.g, matt.b)); if (satt > 0.7) matt *= (0.7 + (satt - 0.7) / (1.0 + 0.55 * (satt - 0.7))) / satt; // viele Lampen auf hellem Grund: Zeichnung bleibt, Farbe auch
	return s.c * (1.0 - s.metall * 0.6) * matt + s.c * vec3(0.55, 0.16, 0.08) * rot3 * (s.haut * 0.5) + s.c * s.durch * durch * s.klar + (f0 + (1.0 - s.rau) * fr * 0.6) * glanz * (1.0 - s.rau * 0.6);
}

vec3 streuOffen(vec3 n) { vec3 q = n * n; return q.x * LK[n.x < 0.0 ? 9 : 8].rgb + q.y * LK[n.y < 0.0 ? 11 : 10].rgb + q.z * LK[n.z < 0.0 ? 13 : 12].rgb; }
vec3 streuZellen(vec3 p, vec3 n) { // 16 x 16 x 8 Zellen zu 8 m, Umlaufadressen; je Farbe acht Lagen und die erste noch einmal
	vec3 q = n * n, t = vec3(p.xy / 128.0, fract(p.z / 64.0 - 0.0625) * 8.0 + 0.5); return q.x * textureLod(uStreu, vec3(t.xy, (t.z + (n.x < 0.0 ? 9.0 : 0.0)) / 54.0), 0.0).rgb + q.y * textureLod(uStreu, vec3(t.xy, (t.z + (n.y < 0.0 ? 27.0 : 18.0)) / 54.0), 0.0).rgb + q.z * textureLod(uStreu, vec3(t.xy, (t.z + (n.z < 0.0 ? 45.0 : 36.0)) / 54.0), 0.0).rgb;
}
float streuRand(vec3 p) { vec3 m = smoothstep(LK[5].xyz - vec3(15.0, 15.0, 11.0), LK[5].xyz - 5.0, abs(p - LK[4].xyz)); return max(m.x, max(m.y, m.z)); } // 1: ausserhalb der Zellen
vec4 raumFarbe(int y, int f) { return f < 4 ? LT(y, f < 3 ? 1 + f : 7) : LT(y + 1, f - 4); }
vec4 raumLicht(int y, vec3 n) { vec3 q = n * n; vec4 a = raumFarbe(y, n.x < 0.0 ? 1 : 0); return vec4(q.x * a.rgb + q.y * raumFarbe(y, n.y < 0.0 ? 3 : 2).rgb + q.z * raumFarbe(y, n.z < 0.0 ? 5 : 4).rgb, a.a); }

vec3 streulicht(vec3 ort, vec3 n, float ao) {
	gRaum = 0.0; if (LK[4].w < 0.5) return umgebung(n.z) * (0.12 + 0.88 * ao); vec3 p = ort + n * 2.0; float rand = streuRand(p); vec3 L = streuOffen(n); if (rand < 1.0) L = mix(streuZellen(p, n), L, rand); L *= 0.12 + 0.88 * ao;
	int z = lampenZelle(ort); uint kopf = lampenWort(z); int ab = int(kopf & 65535u) + int(kopf >> 16 & 255u), m = int(kopf >> 24); vec3 h = ort + n * 0.10;
	for (int i = 0; i < m; i++) { int y = 512 + 2 * lampenEintrag(ab + i); vec4 P = LT(y, 0); float j = jenseits(h - P.xyz, LT(y, 4), LT(y, 5), LT(y, 6), LT(y + 1, 2).xyz), w = (1.0 - smoothstep(0.0, 0.12, j)) * P.w; if (w <= gRaum) continue; vec4 g = raumLicht(y, n); float ecke = raumKante(ort - P.xyz, LT(y, 4), LT(y, 5), LT(y, 6), LT(y + 1, 2).xyz); L = mix(L, g.rgb * ((0.22 + 0.78 * min(1.45, ao / max(g.a, 0.05))) * (0.52 + 0.58 * smoothstep(0.0, 1.3, ecke))), w); gRaum = w; gRaumZeile = y; }
	return L;
}
vec3 spiegelwelt(vec3 ort, vec3 R, vec3 himmel) {
	if (LK[4].w < 0.5) return himmel; himmel *= 2.0 - max(LK[4].w, 1.0); /* tief im Berg spiegelt nichts den Himmel */ vec3 p = ort + R * 4.0, o = streuOffen(R); float rand = streuRand(p); const vec3 Y = vec3(0.25, 0.6, 0.15); vec3 c = himmel; if (rand < 1.0) { vec3 g = streuZellen(p, R); float frei = clamp(dot(g, Y) / max(dot(o, Y), 1e-3), 0.0, 1.0); c = mix(mix(g, himmel, frei * frei), himmel, rand); }
	return gRaum > 0.0 ? mix(c, raumLicht(gRaumZeile, R).rgb, gRaum) : c;
}
