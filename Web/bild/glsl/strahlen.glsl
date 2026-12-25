// Lichtstrahlen in der Luft: wieviel Sonne laengs des Blicks ankommt. Klein gerechnet (Haken aufkleber), strahlenbild.glsl glaettet und faerbt.
// Ausgang: x beschienener Staub, y aller Staub, z Tiefe des Blicks
#include <nebel>
#include <tiefe>
#include <schatten>
#include <strahlschatten>
uniform vec4 uStrahl;              // Staerke, Reichweite (m), Dunst ueberall, Staub im Nebel
float staub(vec3 p) {
	float g = uStrahl.z * exp(-max(p.z - uNLuft.z, 0.) * .012); if (uNBoden.x > .001) g += uNBoden.x * uStrahl.w * hstufe(uNBoden.y + uNBoden.w * 1.6, uNBoden.y - uNBoden.w, p.z);
	return g * (.45 + 1.1 * textureLod(uMuster, p.xy * .021 + vec2(p.z * .031, uZeit * .004) + uWZug.xy * .002, 1.).r);
}
void main() {
	vec3 r = strahl(q); float z1 = min(szene(q), uStrahl.y), l = length(r), hell = 0., ganz = 0.; const float n = float(GANG); float j = raster(gl_FragCoord.xy);
	for (int i = 0; i < GANG; i++) { float x = (float(i) + j) / n, z = z1 * x * x; vec3 p = uAuge + r * z; float g = staub(p) * 2. * x * z1 / n * l * hstufe(1., .55, z / uStrahl.y); hell += g * strahlSchatten(p) * wolkenSchatten(p); ganz += g; }
	o = vec4(hell, ganz, z1, 1.);
}
