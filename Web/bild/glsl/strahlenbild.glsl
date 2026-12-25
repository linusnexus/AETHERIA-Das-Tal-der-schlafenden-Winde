// Lichtstrahlen ins Bild: aus dem kleinen Gang ueber 4 x 4 Punkte gemittelt, nur gleiche Tiefe zaehlt. Ohne Schatten im Blick kommt nichts dazu, sonst wuerde der Himmel doppelt hell
#include <himmel>
#include <tiefe>
uniform sampler2D uStrahlen; uniform vec4 uStrahl;
void main() {
	float s = min(szeneHier(), uStrahl.y); vec2 g = vec2(textureSize(uStrahlen, 0)), p = q * g - .5, i = floor(p) - 1.; vec3 a = vec3(0.); float w = 0.;
	for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec2 k = i + vec2(x, y); vec4 t = texelFetch(uStrahlen, clamp(ivec2(k), ivec2(0), ivec2(g) - 1), 0); vec2 e = (k - p) * .5; float v = exp(-dot(e, e) * 1.6) * (.004 + hstufe(.22, .02, abs(t.z - s) / max(s, 1.))); a += t.xyw * v; w += v; }
	a /= w; float v = a.x / max(a.y, 1e-4), menge = 1. - exp(-a.y); vec3 d = normalize(strahl(q)); float c = .5 + .5 * dot(d, uLicht);
	vec3 l = uSonneC * (.10 + .30 * c * c + .85 * pow(c, 9.)) * v * hstufe(.0, .32, 1. - v) * menge;
	l += uSonneC * (.13 + .16 * c * c + .55 * pow(c, 12.)) * (1. - exp(-a.z * 1.25));                                // Nebel in der Sonne leuchtet, im Schatten der Baeume bleibt er kuehl
	o = vec4(l * uStrahl.x, 0.);
}
