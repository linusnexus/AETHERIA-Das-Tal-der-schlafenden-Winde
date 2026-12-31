// Koerper mit Knochen und starre Teile, ein Programm je Hautdatei. Eckenprogramm und Farbprogramm in einem Text.
// Je Zeichenaufruf ein Netzbereich, gl_InstanceID waehlt den Koerper: uReihe -> Zeile der Zustandstafel (8 Texel) -> Knochen.
// Schalter: LOCH (Deckung pruefen), SCHALEN n (Fell in Huellen), GEIST (Nachbild), NURTIEFE (vom Bildkern)
uniform highp sampler2D uKnochen, uKnochenVor, uZustand; uniform int uReihe[REIHEN]; uniform int uMat, uLook; uniform float uKZeit;
#include <zustand>
vec4 hautArg = vec4(0.0); // BodyFx.arg dieses Koerpers, in fell() und lift() und look() lesbar
#ifdef ECKEN
in vec3 position; in vec4 nrm; in vec2 uv; in vec4 col; in vec4 bein; in vec4 last; // nrm.w: Kruemmung
#endif
#if defined(FARBE) || defined(HAUT_ECKEN)
#include <hautdatei>
#endif
Zustand zustand(int r, out vec4 kopf) {
	kopf = texelFetch(uZustand, ivec2(0, r), 0); vec4 b = texelFetch(uZustand, ivec2(2, r), 0), c = texelFetch(uZustand, ivec2(3, r), 0), d = texelFetch(uZustand, ivec2(4, r), 0), e = texelFetch(uZustand, ivec2(6, r), 0); Zustand z; z.tint = texelFetch(uZustand, ivec2(1, r), 0);
	z.glow = b.x; z.flash = b.y; z.frost = b.z; z.burn = b.w; z.wet = c.x; z.dissolve = c.y; z.rim = c.z; z.fade = c.w; z.rimC = d.rgb; z.arg = texelFetch(uZustand, ivec2(5, r), 0); z.fuss = e.x; z.hoch = e.y; z.radius = e.z; z.mass = kopf.z; return z;
}
#ifdef ECKEN
out vec4 vP; out vec4 vC; out vec3 vPn; out vec3 vWp; out vec3 vN; out vec3 vD0; out vec3 vD1; out vec3 vUv; flat out int vNr;
#ifdef DUAL
vec4 drehung(vec3 A, vec3 B, vec3 C) { // Zeilen einer Drehmatrix -> Quaternion
	float s = A.x + B.y + C.z; if (s > 0.0) { float r = sqrt(s + 1.0) * 2.0; return vec4((C.y - B.z) / r, (A.z - C.x) / r, (B.x - A.y) / r, 0.25 * r); }
	if (A.x > B.y && A.x > C.z) { float r = sqrt(max(1.0 + A.x - B.y - C.z, 1e-9)) * 2.0; return vec4(0.25 * r, (A.y + B.x) / r, (A.z + C.x) / r, (C.y - B.z) / r); }
	if (B.y > C.z) { float r = sqrt(max(1.0 + B.y - A.x - C.z, 1e-9)) * 2.0; return vec4((A.y + B.x) / r, 0.25 * r, (B.z + C.y) / r, (A.z - C.x) / r); }
	float r = sqrt(max(1.0 + C.z - A.x - B.y, 1e-9)) * 2.0; return vec4((A.z + C.x) / r, (B.z + C.y) / r, 0.25 * r, (B.x - A.y) / r);
}
#endif
void knochen(highp sampler2D t, int ab, vec4 b, vec4 w, out vec4 X, out vec4 Y, out vec4 Z) {
#ifdef DUAL
	ivec2 o0 = ivec2(((ab + int(b.x + 0.5)) & 255) * 3, (ab + int(b.x + 0.5)) >> 8); vec3 e0 = texelFetch(t, o0, 0).xyz, e1 = texelFetch(t, o0 + ivec2(1, 0), 0).xyz, e2 = texelFetch(t, o0 + ivec2(2, 0), 0).xyz; float g0 = dot(e0, e0); // eine Verformung, die staucht oder schert (bend), ist keine Drehung: dort Matrizen mischen
	if (w.x < 0.996 && abs(dot(e1, e1) - g0) + abs(dot(e2, e2) - g0) < 0.7 * g0 && abs(dot(e0, e2)) + abs(dot(e1, e2)) < 0.4 * g0) { // Drehung und Verschiebung in einem mischen statt Matrizen: Gelenke knicken nicht ein. Wie blend in Pelt.cpp
		vec4 r = vec4(0.0), d = vec4(0.0), erst = vec4(0.0); float mass = 0.0; for (int k = 0; k < 4; k++) { if (w[k] <= 0.0) continue; int n = ab + int(b[k] + 0.5); ivec2 o = ivec2((n & 255) * 3, n >> 8); vec4 A = texelFetch(t, o, 0), B = texelFetch(t, o + ivec2(1, 0), 0), C = texelFetch(t, o + ivec2(2, 0), 0); float m = length(vec3(A.x, B.x, C.x)); mass += m * w[k]; vec4 q = drehung(A.xyz / max(m, 1e-6), B.xyz / max(m, 1e-6), C.xyz / max(m, 1e-6)); if (k == 0) erst = q; float g = dot(erst, q) < 0.0 ? -w[k] : w[k]; vec3 h = vec3(A.w, B.w, C.w) * 0.5; r += q * g; d += vec4(h * q.w + cross(h, q.xyz), -dot(h, q.xyz)) * g; }
		float l = 1.0 / max(length(r), 1e-6); r *= l; d *= l; vec3 v = (d.xyz * r.w - r.xyz * d.w + cross(r.xyz, d.xyz)) * 2.0, q = r.xyz, z2 = q * 2.0; float xx = q.x * z2.x, yy = q.y * z2.y, zz = q.z * z2.z, xy = q.x * z2.y, xz = q.x * z2.z, yz = q.y * z2.z, wx = r.w * z2.x, wy = r.w * z2.y, wz = r.w * z2.z;
		X = vec4(vec3(1.0 - yy - zz, xy - wz, xz + wy) * mass, v.x); Y = vec4(vec3(xy + wz, 1.0 - xx - zz, yz - wx) * mass, v.y); Z = vec4(vec3(xz - wy, yz + wx, 1.0 - xx - yy) * mass, v.z); return; }
#endif
	X = vec4(0.0); Y = X; Z = X; for (int k = 0; k < 4; k++) { if (w[k] <= 0.0) continue; int n = ab + int(b[k] + 0.5); ivec2 o = ivec2((n & 255) * 3, n >> 8); X += texelFetch(t, o, 0) * w[k]; Y += texelFetch(t, o + ivec2(1, 0), 0) * w[k]; Z += texelFetch(t, o + ivec2(2, 0), 0) * w[k]; }
}
void main() {
	int n = gl_InstanceID; float sch = 0.0;
#ifdef SCHALEN
	sch = (float(n % SCHALEN) + 1.0) / float(SCHALEN); n /= SCHALEN;
#endif
	int r = uReihe[n]; vec4 kopf; Zustand z = zustand(r, kopf); vec3 p = position, pn = normalize(nrm.xyz); vec4 c = vec4(col.rgb / 0.8, col.a); c.rgb *= c.rgb; float zeit = uKZeit; hautArg = z.arg;
#ifdef SKIN_LIFT
	p = lift(p, pn, c, uLook, z.arg, zeit);
#endif
#ifdef SCHALEN
	vec4 fe = fell(p, pn, c, uv, uLook); vec3 fl = fe.xyz - pn * dot(fe.xyz, pn); p += (pn * 0.62 * sch + fl * 0.85 * sch * sch) * fe.w; if (fe.w <= 0.0002) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); return; }
#endif
	if (z.dissolve > 0.0) p = zerfallHub(p, pn, z, zeit);
	vec4 X, Y, Z; vec4 w = last / max(dot(last, vec4(1.0)), 1e-4); knochen(uKnochen, int(kopf.x), bein, w, X, Y, Z); vec4 q = vec4(p, 1.0); vWp = vec3(dot(X, q), dot(Y, q), dot(Z, q));
	vN = vec3(dot(cross(Y.xyz, Z.xyz), pn), dot(cross(Z.xyz, X.xyz), pn), dot(cross(X.xyz, Y.xyz), pn)); vD0 = normalize(vec3(X.x, Y.x, Z.x)); vD1 = normalize(vec3(X.y, Y.y, Z.y)); vP = vec4(position, nrm.w); vPn = pn; vC = c; vUv = vec3(uv, sch); vNr = r;
#ifdef SCHALEN
	vWp += vec3(uWind.xy, 0.0) * (sch * sch * fe.w * kopf.z * 0.22 * uWind.z * sin(zeit * 3.1 + dot(vWp, vec3(1.7, 1.3, 0.6))));
#endif
#ifdef GEIST
	vWp += normalize(vN) * z.arg.x;
#endif
#if defined(TEMPO) && defined(BEWEGT)
	vec3 vor = vWp; if (kopf.y >= 0.0) { vec4 A, B, C; knochen(uKnochenVor, int(kopf.y), bein, w, A, B, C); vor = vec3(dot(A, q), dot(B, q), dot(C, q)); } weg(vWp, vor);
#endif
	gl_Position = clip(vWp);
}
#endif
#ifdef FARBE
in vec4 vP; in vec4 vC; in vec3 vPn; in vec3 vWp; in vec3 vN; in vec3 vD0; in vec3 vD1; in vec3 vUv; flat in int vNr;
#ifndef NURTIEFE
#include <nebel>
#endif
SkinIn eingang(in Zustand z, float saat) {
	hautArg = z.arg; SkinIn i; i.p = vP.xyz; i.wp = vWp; i.v = normalize(uAuge - vWp); i.n = normalize(vN); i.pn = normalize(vPn); i.uv = vUv.xy; i.c = vC; i.look = uLook; i.arg = z.arg; i.zeit = uKZeit; i.mat = uMat; i.kante = clamp(vP.w * 1.6, -1.0, 1.0); i.saat = saat; vec3 a = normalize(vD0), b = normalize(vD1 - a * dot(a, vD1)); i.dreh = mat3(a, b, cross(a, b));
	vec3 dx = dFdx(vP.xyz), dy = dFdy(vP.xyz); i.px = sqrt(sqrt(max(dot(dx, dx) * dot(dy, dy), 1e-24)));
 #ifdef DOPPELT
	if (uMat == 10 || uMat == 14 ? dot(i.n, i.v) < 0.0 : !VORN) { i.n = -i.n; i.pn = -i.pn; } // Tuch und Papier wenden sich nach dem Blick, gleich wie herum die Bahn gewoben ist
 #endif
	return i;
}
float zRadius = 0.5; float koerperschatten(in SkinIn i, in Surf s) { float nl = dot(i.n, uLicht); 
#ifndef KOERPER_SONNE
#define KOERPER_SONNE schatten(i.wp + uLicht * min(0.10, zRadius * 0.10), i.n)
#endif
	return KOERPER_SONNE * mix(smoothstep(-0.02, 0.20, nl), 1.0, satt(s.haut * 0.8 + s.fell * 0.5)); } // Eigenschatten laeuft mit der glatten Normale aus, das Relief darf ihn nicht koernen
float grenze(vec3 c) { float m = max(c.r, max(c.g, c.b)); return m <= 0.34 ? 1.0 : (0.34 + 0.24 * (1.0 - exp(-(m - 0.34) / 0.24))) / m; } // Weiss unter voller Sonne behaelt Zeichnung
bool weggeblendet(in Zustand z) { float r = raster(gl_FragCoord.xy); return r >= z.tint.a || (z.fade > 0.0 ? r >= z.fade : z.fade < 0.0 && r < 1.0 + z.fade); } // fade > 0: Anteil dieser Stufe, < 0: die Gegenstufe
#ifdef NURTIEFE
void main() {
 #ifdef LOCH
	vec4 kopf; Zustand z = zustand(vNr, kopf); if (weggeblendet(z)) discard; SkinIn i = eingang(z, kopf.w); vec3 zl; float ko; if (zerfallen(i, z, zl, ko)) discard;
  #ifdef SKIN_LOCH
	Surf s; stoffVorbelegen(s, i); look(s, i); if (s.a < min(raster(gl_FragCoord.xy + 17.0) + 0.02, 0.995)) discard; // dieselbe Schwelle wie im Farbbild, sonst bleiben schwarze Punkte stehen
  #endif
 #endif
}
#elif defined(GEIST)
void main() { // Nachbild: arg = Dicke, Alter 0..1, Staerke, Zeichnung (0 Saum, 1 Faeden, 2 Tusche)
	vec4 kopf; Zustand z = zustand(vNr, kopf); SkinIn i = eingang(z, kopf.w); float t = z.arg.y, k = (1.0 - t) * (1.0 - t), nv = abs(dot(i.n, i.v)), rand = pow(1.0 - nv, 2.2); vec4 w = wolke(i.p / (z.radius * 0.16) + vec3(0.0, 0.0, -t * 0.8)); float reiss = stufe(t * 0.95, t * 0.95 + 0.22, w.w + 0.12); float d = 0.0; vec3 c = z.tint.rgb;
	if (z.arg.w < 0.5) d = (rand * 1.5 + 0.10) * reiss; else if (z.arg.w < 1.5) { float fd = z.radius * 0.030, l = abs(fract(i.p.z / fd + w.w * 1.2) - 0.5) * 2.0; d = (stufe(0.34, 0.06, l) * (0.35 + rand) + rand * 0.5) * reiss; } else { o = vec4(c * k * 0.25 * z.arg.z * rand, (0.55 + 0.35 * rand) * k * reiss * z.tint.a); return; }
	o = vec4(c * d * k * z.arg.z, 0.0);
}
#else
void main() {
	vec4 kopf; Zustand z = zustand(vNr, kopf); if (weggeblendet(z)) discard; SkinIn i = eingang(z, kopf.w); vec3 zl; float ko; if (zerfallen(i, z, zl, ko)) discard; zRadius = z.radius;
	Surf s; stoffVorbelegen(s, i);
 #ifdef SCHALEN
	float h = vUv.z; vec4 fe = fell(i.p, i.pn, i.c, i.uv, i.look); float ab = clamp(fe.w * 0.075, 0.0006, 0.03), saat = -1.0; vec3 lage = (fe.xyz - i.pn * dot(fe.xyz, i.pn)) * (0.85 * fe.w); float L = 0.52 + 0.62 * korn(i.p / (ab * 11.0)).w; // Straehnen: das Haar zwischen dieser und der naechsttieferen Huelle mitnehmen, sonst zerfaellt es in Punkte
	for (int k = 0; k < 4; k++) { float g = h - float(k) / (4.0 * float(SCHALEN)); vec4 ha = zelle((i.p + lage * (h * h - g * g)) / ab); if (ha.x < 0.50 * pow(satt(1.0 - g / (L * (0.55 + 0.45 * fract(ha.z * 3.7)))), 0.60)) { saat = ha.z; break; } } if (saat < 0.0) discard;
 #endif
	look(s, i); s.c *= grenze(s.c); int merk = uMat == 29 || uMat == 20 || uMat == 16 || uMat == 17 || z.dissolve > 0.0 ? MERK_OHNE_TUSCHE : 0;
 #ifdef SCHALEN
	s.c *= mix(0.60, 1.20, h) * (0.82 + 0.36 * saat); s.ao *= mix(0.50, 1.0, h); s.fell = 1.0; s.a = 1.0; merk |= MERK_OHNE_TUSCHE;
 #endif
 #if defined(SKIN_LOCH) || defined(LOCH)
	if (s.a < 0.995 && s.a <= raster(gl_FragCoord.xy + 17.0)) discard;
 #endif
	zustandFlaeche(s, i, z); if (dot(s.n, i.v) < 0.02) s.n = normalize(s.n + i.v * (0.04 - dot(s.n, i.v))); { float nl = dot(i.n, uLicht); s.n = normalize(mix(s.n, i.n, 0.50 * (1.0 - smoothstep(0.08, 0.42, abs(nl - 0.10))) * (1.0 - 0.6 * s.metall))); } // an der Schattengrenze zaehlt die grosse Form, sonst zerfaellt sie in Koerner
	 vec3 c = beleuchteMit(s, i.wp, i.v, koerperschatten(i, s)); c = zustandLicht(c, s, i, z, zl, ko); if (hell(s.glut) > 0.35) merk |= MERK_LEUCHTET; fest(nebel(c, i.wp), i.n, float(uMat), merk | MERK_KOERPER);
}
#endif
#endif
