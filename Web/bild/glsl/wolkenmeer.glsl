// Wolkenmeer und Wolkendecke als Netz. Der Blick wandert in die Decke hinein, bis er auf eine Quelle trifft.
// Ecke: r > .99 Wolke, g < .99 hier reisst die Decke auf, a Lage im Relief des Netzes
#include <licht>
#include <nebel>
#include <quellen>
uniform vec3 uWHell, uWMitte, uWDunkel, uWSaum;
in vec3 vOrt; in vec3 vNorm; in vec2 vUV; in vec4 vFarbe;
void main() {
	vec3 d = vOrt - uAuge; float fern = length(d); d /= fern; bool unten = d.z > 0.; float l = clamp(log2(max(fern, 1.) * .0032), 0., 4.);
	if (vFarbe.g < .99) { float n = textureLod(uMuster, vOrt.xy / 520. + uWZug.xy / 9000., 0.).r * .60 + textureLod(uMuster, vOrt.xy / 130., 0.).b * .26; if (n + vFarbe.g * .75 < .62) discard; }
	vec3 p = vOrt; float h; if (unten) { h = quelle(p.xy, l); vec4 m = textureLod(uMuster, p.xy / 83., 0.); fest(nebel(mix(uWDunkel, uWMitte, .25 + .5 * h + (m.b - .4) * .3), p), vec3(0., 0., -1.), 25., MERK_OHNE_TUSCHE); return; }
	p = quellengang(vOrt, d, l, h); fest(nebel(quellenton(p.xy, h, vNorm.xy * 1.2, d, fern, l, uWHell, uWMitte, uWDunkel, uWSaum), p), vec3(0., 0., 1.), 25., MERK_OHNE_TUSCHE);
}
