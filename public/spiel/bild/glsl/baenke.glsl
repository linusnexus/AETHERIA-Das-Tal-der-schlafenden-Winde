// Nebelbaenke: breite weiche Schichten, die in den Mulden stehen und langsam ziehen. Karten drehen sich um die Hochachse zum Auge
#ifdef ECKEN
in vec2 ecke; in vec4 iOrt; in vec4 iArt;     // Mitte + halbe Breite; halbe Hoehe, Saat, Deckung, Neigung
out vec3 vOrt; out vec2 vP; out vec3 vK;
void main() { vec3 v = iOrt.xyz - uAuge; vec2 q = normalize(vec2(-v.y, v.x)); vOrt = iOrt.xyz + vec3(q * ecke.x * iOrt.w, ecke.y * iArt.x + ecke.x * iArt.w * iArt.x); vP = ecke; vK = vec3(iArt.y, iArt.z, iOrt.w); gl_Position = clip(vOrt); }
#else
#include <nebel>
#include <tiefe>
in vec3 vOrt; in vec2 vP; in vec3 vK;
void main() {
	vec2 u = vec2(vP.x * vK.z / 210., vP.y * .085) + vK.x * vec2(7.3, 3.1); float z = uZeit * .0035; vec4 g = textureLod(uMuster, u + vec2(z, 0.), 1.), f = textureLod(uMuster, u * vec2(2.7, 2.1) - vec2(z * .7, .2) + g.rg * .08, 1.);
	float rand = (1. - vP.x * vP.x) * hstufe(1., .1, vP.y + (g.r - .5) * .9) * hstufe(-1., -.25, vP.y), d = hstufe(.34, .86, rand * (.30 + .95 * g.g + .40 * f.r)) , A = d * vK.y * weich(vOrt, 11.) * hstufe(14., 60., abstand(vOrt)); if (A < .003) discard;
	vec3 v = normalize(vOrt - uAuge); float s = max(dot(v, uHSonne), 0.), oben = hstufe(-.8, .8, vP.y); vec3 c = uNBodenC * mix(vec3(.84, .90, 1.), vec3(1.16, 1.14, 1.10), oben) * (1. + uHHof * (.6 * pow(s, 5.) + .9 * pow(s, 24.))); o = vec4(nebelNur(c, vOrt) * A, A);
}
#endif
