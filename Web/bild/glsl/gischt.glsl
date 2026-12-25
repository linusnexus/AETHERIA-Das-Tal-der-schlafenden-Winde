// Gischt am Fuss der Wasserfaelle: weiche Ballen, die aufsteigen und vergehen
#ifdef ECKEN
in vec2 ecke; in vec4 iOrt; in vec4 iArt;     // Fuss + Breite; Phase, Saat, Hoehe des Falls, frei
out vec3 vOrt; out vec2 vP; out vec3 vK;
void main() {
	float u = fract(uZeit * (.11 + .05 * iArt.y) + iArt.x), b = iOrt.w, gross = b * (.42 + .75 * u) * (.8 + .5 * iArt.y), a = 6.2831853 * fract(iArt.y * 7.3), flach = step(.45, fract(iArt.y * 5.1)), r = b * mix(.18 + .55 * u, .34 + .62 * u, flach) * mix(fract(iArt.y * 13.7), 1., flach * .7);
	vec3 m = iOrt.xyz + vec3(cos(a) * r, sin(a) * r, mix(gross * .32 + b * .55 * sqrt(u), gross * .16, flach)) + vec3(uWind.xy, 0.) * uWind.z * u * b * .35, v = normalize(m - uAuge), x = normalize(vec3(-v.y, v.x, 0.)), y = cross(x, v); if (y.z < 0.) y = -y;
	vOrt = m + (x * ecke.x + y * ecke.y) * gross; vP = ecke; vK = vec3(u, iArt.y, gross); gl_Position = clip(vOrt);
}
#else
#include <licht>
#include <nebel>
#include <tiefe>
in vec3 vOrt; in vec2 vP; in vec3 vK;
void main() {
	float r = length(vP); if (r > 1.) discard; vec2 q = vP * .16 + vK.y * vec2(3.1, 5.7) + vec2(0., -uZeit * .012); vec4 m = textureLod(uMuster, q, 1.), n = textureLod(uMuster, q * 2.3 + m.rg * .1, 1.);
	float d = hstufe(.30, .72, (1. - r) * .62 + (m.b * .6 + n.b * .4 - .30) * .75), A = d * hstufe(0., .14, vK.x) * hstufe(1., .45, vK.x) * .46 * weich(vOrt, vK.z * .45) * hstufe(.6, 3., abstand(vOrt)); if (A < .004) discard;
	vec3 V = normalize(uAuge - vOrt); float s = schatten(vOrt, vec3(0., 0., 1.)) * wolkenSchatten(vOrt), c0 = dot(-V, uLicht); vec3 c = vec3(.90, .96, 1.) * (umgebung(.5) * 1.05 + uSonneC * s * (.34 + .16 * n.b + .5 * pow(max(c0, 0.), 4.)));
	c += regenbogen(-dot(-V, uHSonne)) * uSonneC * s * .30 * step(.02, uHSonne.z); o = vec4(nebelNur(c, vOrt) * A, A);
}
#endif
