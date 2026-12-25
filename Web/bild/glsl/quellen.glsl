// Wolken von oben: Relief aus Quellen und drei gemalte Toene. Fuer das Netz (wolkenmeer.glsl) und dahinter bis zum Horizont (himmelsbild.glsl), damit man die Naht nicht sieht.
#ifndef QUELLEN
#define QUELLEN
#include <himmel>
uniform sampler2D uKuppe;
const float Q_DICK = 78.;
#ifndef GANG
#define GANG 14
#endif
float quelle(vec2 p, float l) { // 0 Tal .. 1 Kuppe, l Stufe der Unschaerfe
	vec2 z = uWZug.xy * .10; float g = textureLod(uMuster, (p + z * .6) / 5300., max(l - 3., 0.)).r; return clamp(textureLod(uKuppe, (p + z) / 1700., l).r * 1.06 + (g - .46) * .95 - .02, 0., 1.);
}
// Gang in die Decke: ort liegt oben auf, d zeigt vom Auge weg. Liefert den getroffenen Ort, h seine Hoehe
vec3 quellengang(vec3 ort, vec3 d, float l, out float h) {
	vec3 v = d / max(-d.z, .05) * Q_DICK; float s = 0., alt = 0., ha = 1.; h = quelle(ort.xy, l); for (int i = 0; i < GANG; i++) { if (1. - h <= s) break; alt = s; ha = h; s += 1. / float(GANG); h = quelle(ort.xy + v.xy * s, l); }
	if (s > 0.) for (int i = 0; i < 3; i++) { float a = 1. - ha - alt, b = s - (1. - h), m = mix(alt, s, clamp(a / max(a + b, 1e-4), .08, .92)), hm = quelle(ort.xy + v.xy * m, l); if (1. - hm <= m) { s = m; h = hm; } else { alt = m; ha = hm; } } return ort + v * s;
}
vec3 quellenton(vec2 p, float h, vec2 neig, vec3 d, float fern, float l, vec3 hellC, vec3 mitteC, vec3 dunkelC, vec3 saumC) {
	mitteC = mix(mitteC, dunkelC, .30); float lang = 2.4 + fern * .004; vec2 g = vec2(quelle(p + vec2(lang, 0.), l), quelle(p + vec2(0., lang), l)) - h; vec3 n = normalize(vec3(-g / lang * Q_DICK + neig, 1.)), L = uHLicht;
	float weit = quelle(p, max(l, 0.) + 4.2), sch = 0., st = max(12., lang * 2.); vec2 lp = p; float lh = h; for (int i = 0; i < 5; i++) { lp += L.xy * st; lh += max(L.z, .10) * st / Q_DICK; sch = max(sch, (quelle(lp, l + .7) - lh) * (1. - .13 * float(i))); st *= 1.6; }
	vec4 m = textureLod(uMuster, p / 71., max(l - .5, 0.)); float tupf = m.b * .7 + m.r * .3 - .46, nah = hstufe(1800., 90., fern), falte = hstufe(-.02, -.20, h - weit);
	float hell = .20 + (dot(n, L) - L.z * .90) * .95 + L.z * .06 + (h - weit) * 1.25 - hstufe(.0, .14, sch) * .30 - falte * .16 + tupf * .22 * (.35 + .65 * nah);
	float t1 = hstufe(-.06, .16, hell), t2 = hstufe(.26, .52, hell), t3 = hstufe(.60, .88, hell); vec3 c = mix(dunkelC * (.80 + .45 * h), mitteC, t1); c = mix(c, hellC * .85, t2); c = mix(c, hellC * 1.04, t3);
	float s = max(dot(d, uHSonne), 0.); return c + saumC * (pow(s, 4.) * .24 + pow(s, 18.) * .8) * hstufe(-.05, .20, h - weit) * (1. - .6 * t3);   // Kuppen vor der Sonne leuchten durch
}
#endif
