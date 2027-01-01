// Wolkenmeer und Wolkendecke als Netz. Der Blick wandert in die Decke hinein, bis er auf eine Quelle trifft.
// Ecke: r > .99 Wolke, g < .99 hier reisst die Decke auf, a Lage im Relief des Netzes
#include <licht>
#include <nebel>
#include <quellen>
uniform vec3 uWHell, uWMitte, uWDunkel, uWSaum;
in vec3 vOrt; in vec3 vNorm; in vec2 vUV; in vec4 vFarbe;
float ballung(vec3 q, float px) { // Ballen aus der Naehe: von oben und von der Seite gemalt, sonst zoegen sie an steilen Kuppen Streifen
	vec2 z = uWZug.xy * .22; return textureLod(uMuster, (q.xy + z) / 26. + q.z * .021, log2(max(px * 512. / 26., 1.))).r * .62 + textureLod(uMuster, (q.yx - z * .7) / 8.5 - q.z * .05, log2(max(px * 512. / 8.5, 1.))).b * .38; }
void main() {
	vec3 d = vOrt - uAuge; float fern = length(d); d /= fern; vec3 dx = dFdx(vOrt), dy = dFdy(vOrt), ng = cross(dx, dy); ng *= sign(ng.z); // Flaeche selbst, nach oben gerichtet
	bool unten = dot(ng, d) > 0.; // die Unterseite sieht nur, wer wirklich unter der Decke steht. Nach d.z gefragt wurde jede Kuppe ueber Augenhoehe zur glatten Platte mit einer Kante am Horizont
	float l = clamp(log2(max(fern, 1.) * .0032), 0., 4.), px = length(dx) + length(dy), nah = hstufe(260., 25., fern);
	if (vFarbe.g < .99) { float n = textureLod(uMuster, vOrt.xy / 520. + uWZug.xy / 9000., 0.).r * .60 + textureLod(uMuster, vOrt.xy / 130., 0.).b * .26; n += nah * (ballung(vOrt, px) - .46) * .55; if (n + vFarbe.g * .75 < .62) discard; }
	vec3 p = vOrt; float h; if (unten) { h = quelle(p.xy, l); vec4 m = textureLod(uMuster, p.xy / 83., 0.); fest(nebel(mix(uWDunkel, uWMitte, .25 + .5 * h + (m.b - .4) * .3), p), vec3(0., 0., -1.), 25., MERK_OHNE_TUSCHE); return; }
	vec3 N = normalize(vNorm); p = quellengang(vOrt, vec3(d.xy, -max(-d.z, -dot(d, N))), l, h); p.z = min(p.z, vOrt.z); vec2 neig = N.xy * 1.2; float b = .46;
	if (nah > 0.) { float e = max(.5, px); b = ballung(vOrt, px); neig += nah * 2.6 * vec2(b - ballung(vOrt + vec3(e, 0., 0.), px), b - ballung(vOrt + vec3(0., e, 0.), px)) / e; } // kleine Ballen, die erst in der Naehe zu sehen sind
	vec3 c = quellenton(p.xy, clamp(h + nah * (b - .46) * .5, 0., 1.), neig, d, fern, l, uWHell, uWMitte, uWDunkel, uWSaum); c *= 1. + nah * (b - .46) * .55;
	fest(nebel(c, mix(p, vOrt, nah)), vec3(0., 0., 1.), 25., MERK_OHNE_TUSCHE);
}
