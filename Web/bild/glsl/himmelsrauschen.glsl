// Grundstoffe fuer Himmel, Nebel und Wasser, einmal beim Laden gerechnet. Alles kachelt.
uint hMisch(uint h) { h ^= h >> 15u; h *= 0x2C1B3C6Du; h ^= h >> 12u; h *= 0x297A2D39u; h ^= h >> 15u; return h; }
float hWurf(ivec3 p, int n, uint saat) { p = ((p % n) + n) % n; return float(hMisch(uint(p.x) * 0x9E3779B1u + uint(p.y) * 0x85EBCA77u + uint(p.z) * 0xC2B2AE3Du + saat) >> 8u) / 16777216.; }
vec3 hWurf3(ivec3 p, int n, uint saat) { p = ((p % n) + n) % n; uint h = hMisch(uint(p.x) * 0x9E3779B1u + uint(p.y) * 0x85EBCA77u + uint(p.z) * 0xC2B2AE3Du + saat); return vec3(uvec3(h, h >> 10u, h >> 20u) & 1023u) / 1023.; }
float hGrad(ivec3 c, vec3 f, int n, uint s) { vec3 g = hWurf3(c, n, s) * 2. - 1.; return dot(g, f); }
float hPerlin(vec3 p, int n, uint s) { // Gradientrauschen, Periode n, rund -0.7..0.7
	vec3 i = floor(p), f = p - i, w = f * f * f * (f * (f * 6. - 15.) + 10.); ivec3 c = ivec3(i);
	#define E(x, y, z) hGrad(c + ivec3(x, y, z), f - vec3(x, y, z), n, s)
	return mix(mix(mix(E(0,0,0), E(1,0,0), w.x), mix(E(0,1,0), E(1,1,0), w.x), w.y), mix(mix(E(0,0,1), E(1,0,1), w.x), mix(E(0,1,1), E(1,1,1), w.x), w.y), w.z);
}
float hZelle(vec3 p, int n, uint s) { // 1 in der Mitte einer Quelle, 0 am Rand
	vec3 i = floor(p), f = p - i; ivec3 c = ivec3(i); float m = 9.;
	for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) { vec3 o = vec3(x, y, z), q = o + hWurf3(c + ivec3(x, y, z), n, s) - f; m = min(m, dot(q, q)); }
	return 1. - clamp(sqrt(m), 0., 1.);
}
float hWolke(vec3 q, int n, uint s) { return hZelle(q * float(n), n, s) * .625 + hZelle(q * float(n * 2), n * 2, s + 7u) * .25 + hZelle(q * float(n * 4), n * 4, s + 13u) * .125; }
float hFbm(vec3 q, int n, uint s) { float a = 0., k = .5; for (int i = 0; i < 5; i++) { a += hPerlin(q * float(n), n, s + uint(i) * 31u) * k; n *= 2; k *= .52; } return a; }
// Raumstoff der Wolken: r Koerper, g grobe Quellen, b feine Quellen, a Fetzen
vec4 raumstoff(vec3 q) {
	float p = clamp(hFbm(q, 4, 3u) * 1.05 + .5, 0., 1.), z = hWolke(q, 4, 11u);
	return vec4(clamp((p - (z - 1.)) / (2. - z), 0., 1.) , hWolke(q, 6, 23u), hWolke(q, 12, 41u), clamp(hFbm(q, 8, 57u) * 1.1 + .5, 0., 1.));
}
// Muster in der Ebene: r weich, g weich versetzt, b Quellen, a Pinselzuege laengs x
vec4 muster(vec2 u) {
	vec3 q = vec3(u, .37); float r = hFbm(q, 4, 101u), g = hFbm(q, 7, 131u);
	float strich = 0., kr = .5; int n = 5; for (int i = 0; i < 4; i++) { vec3 w = vec3(u.x + .020 * hPerlin(vec3(u * 6., .1), 6, 211u), u.y, .7); int m = n * 9; float zeile = hPerlin(vec3(w.x * float(n), w.y * float(m), .5) , m * n, 307u + uint(i)); strich += zeile * kr; kr *= .62; n *= 2; }
	return vec4(clamp(r * 1.12 + .5, 0., 1.), clamp(g * 1.12 + .5, 0., 1.), hWolke(q, 8, 171u), clamp(strich * .95 + .5, 0., 1.));
}
// Kuppen des Wolkenmeers: halbe Kugeln in vier Groessen, die kleinen sitzen auf den grossen. r Hoehe, g nur die grossen
float hKuppel(vec2 p, int n, uint s) { ivec2 c = ivec2(floor(p)); vec2 f = fract(p); float m = 0.; for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) { vec3 w = hWurf3(ivec3(c + ivec2(x, y), 0), n, s); vec2 q = vec2(x, y) + .12 + .76 * w.xy - f; float r = .60 + .45 * w.z; m = max(m, r * r - dot(q, q)); } return sqrt(m); }
vec4 kuppen(vec2 u) {
	vec2 w = vec2(hFbm(vec3(u, .61), 6, 401u), hFbm(vec3(u, .23), 6, 431u)); float a = hKuppel((u + w * .040) * 7., 7, 501u), b = hKuppel((u + w * .025) * 18., 18, 541u), c = hKuppel((u + w * .015) * 47., 47, 577u), d = hKuppel(u * 118., 118, 601u);
	return vec4(a * .58 + b * .25 * (.30 + .70 * a) + c * .115 * (.25 + .75 * b) + d * .040 * (.2 + .8 * c), a, b, 1.);
}
