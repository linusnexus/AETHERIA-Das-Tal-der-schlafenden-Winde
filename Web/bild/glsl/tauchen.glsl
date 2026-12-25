// Unter der Oberflaeche: Lichtnetze auf allem Festen und Lichtschaefte im Wasser. Wird zum Bild addiert.
#include <tiefe>
#include <himmel>
uniform vec4 uTauch; // Hoehe des Spiegels, Staerke
void main() {
	vec3 d = normalize(strahl(q)); float s = szene(q), weit = min(s / max(dot(d, uVorn), .2), 40.); vec3 g = uAuge + d * weit, L = uLicht, c = vec3(0.);
	if (s < 60.) { float t = max(uTauch.x - g.z, 0.); vec2 p = g.xy + L.xy / max(L.z, .3) * t; float a = textureLod(uMuster, p * .115 + vec2(uZeit * .011, uZeit * .006), 0.).b, b = textureLod(uMuster, p * .131 - vec2(uZeit * .008, -uZeit * .012) + .37, 0.).b; c += textureLod(uKopie, q, 0.).rgb * uSonneC * pow(hstufe(.60, .22, max(a, b)), 1.6) * exp(-t * .32) * exp(-weit * .10) * .9; }
	float r = 0., st = min(weit, 14.) / 10., w = raster(gl_FragCoord.xy); for (int i = 0; i < 10; i++) { vec3 p = uAuge + d * st * (float(i) + w); float t = uTauch.x - p.z; if (t < 0.) break; vec2 k = p.xy + L.xy / max(L.z, .3) * t; r += hstufe(.52, .74, textureLod(uMuster, k * .085 + uZeit * .010, 0.).r) * exp(-t * .22) * exp(-st * float(i) * .10); }
	c += vec3(.16, .55, .60) * uSonneC * r / 10. * (.10 + .55 * pow(max(dot(d, L), 0.), 3.)); o = vec4(c * uTauch.y, 0.);
}
