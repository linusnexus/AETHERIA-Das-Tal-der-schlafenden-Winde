// Lichtstrahlen in der Luft: wieviel Sonne laengs des Blicks ankommt. Klein gerechnet (Haken aufkleber), strahlenbild.glsl glaettet und faerbt.
// Ausgang: x beschienener Staub, y aller Staub, z Tiefe des Blicks, w beschienener Bodennebel
#include <nebel>
#include <tiefe>
#include <schatten>
#include <strahlschatten>
uniform vec4 uStrahl;              // Staerke, Reichweite (m), Dunst ueberall, Staub im Nebel
vec2 staub(vec3 p) { // Dunst, Bodennebel
	vec2 g = vec2(uStrahl.z * exp(-max(p.z - uNLuft.z, 0.) * .012), 0.); if (uNBoden.x > .001) g.y = uNBoden.x * uStrahl.w * hstufe(uNBoden.y + uNBoden.w * 1.3, uNBoden.y - uNBoden.w, p.z) * (uNBogen.w > 0. ? hstufe(uNBogen.w * 1.3, uNBogen.w, length(p.xy)) : 1.);
	return g * (.45 + 1.1 * textureLod(uMuster, p.xy * .021 + vec2(p.z * .031, uZeit * .004) + uWZug.xy * .002, 1.).r);
}
void main() {
	vec3 r = strahl(q); float z1 = min(szene(q), uStrahl.y), l = length(r), hell = 0., ganz = 0., nass = 0.; const float n = float(GANG); float j = raster(gl_FragCoord.xy);
	for (int i = 0; i < GANG; i++) { float x = (float(i) + j) / n, z = z1 * x * x; vec3 p = uAuge + r * z; vec2 g = staub(p) * (2. * x * z1 / n * l * hstufe(1., .55, z / uStrahl.y)); float s = strahlSchatten(p) * wolkenSchatten(p); hell += (g.x + g.y) * s; ganz += g.x + g.y; nass += g.y * s * exp(-ganz * .6); }
	o = vec4(hell, ganz, z1, nass);
}
