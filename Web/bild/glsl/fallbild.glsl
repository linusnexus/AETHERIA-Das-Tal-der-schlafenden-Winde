// Wasserfall: Pakete, die im Fallen in Straenge zerreissen, davor feiner Schleier. uv.x quer (m), uv.y Fallzeit (s); r Lage, g Naehe zum Rand, b Hoehe
#include <wasser>
in vec3 vOrt; in vec3 vNorm; in vec2 vUV; in vec4 vFarbe;
#include <AeGrow>
void main() {
	vec3 V = uAuge - vOrt; float fern = length(V); V /= fern; float t = uZeit, rand = clamp(vFarbe.g, 0., 1.), alter = hstufe(0., 2.4, vUV.y), T = vUV.y - t, l = clamp(fern * .02, 0., 3.); // alles Muster haengt an der Fallzeit: unten zieht es sich von selbst in die Laenge
	float x = vUV.x + vFarbe.r * 5.7 + (textureLod(uMuster, vec2(T * .21, .3 + vFarbe.r), 1.).r - .5) * .9 * (.3 + alter);
	vec4 g = textureLod(uMuster, vec2(x * .10, T * .40 + vFarbe.r * .37), l), p = textureLod(uMuster, vec2(x * .22 + .31, T * .92), l), k = textureLod(uMuster, vec2(x * .55, T * 1.9 + .2), l); vec4 s = textureLod(uMuster, vec2(T * .30, x * .085), l), f = textureLod(uMuster, vec2(T * .72 + .4, x * .23), l);
	float paket = p.b * .62 + k.b * .38 + (g.r - .46) * .9, strang = s.a * .60 + f.a * .40, dicht = mix(strang * .55 + paket * .50, strang * .40 + paket * .70, alter);
	float koerper = hstufe(.34 + .10 * alter, .54 + .12 * alter, dicht + .13 - rand * rand * .24), hell1 = hstufe(.44, .56, dicht + (k.b - .46) * .25), hell2 = hstufe(.57, .66, dicht + (k.b - .46) * .30), schleier = hstufe(1., .45, rand) * (.10 + .42 * alter);
	float sonne = mix(.45, 1., schatten(vOrt, normalize(vNorm + vec3(0., 0., .2)))) * wolkenSchatten(vOrt), gegen = pow(clamp(dot(-V, uLicht), 0., 1.), 3.); vec3 um = umgebung(.35), licht = um * 1.10 + uSonneC * sonne * (.40 + .34 * gegen);
	vec3 c = mix(vec3(.21, .44, .54), vec3(.55, .78, .86), hell1); c = mix(c, vec3(.95, .985, 1.), hell2); c = mix(c, vec3(.88, .95, .98), alter * .45) * licht; c += um * .10 * hell2;
	c += uSonneC * sonne * hstufe(.70, .80, k.b + f.a * .18) * hstufe(34., 6., fern) * .45;
	float A = clamp(koerper * (.95 - .22 * alter) + schleier * .50, 0., 1.) * hstufe(1.02, .82, rand + (strang - .5) * .3) * AeGrow(vOrt, uWelt); A *= mix(1., hstufe(0., .9, szeneHier() - abstand(vOrt)), alter); if (uWelt.w < .999 && vOrt.z > 238. && uAuge.z < 236.) A *= 1. - AeHidden(vOrt, uAuge, uWelt).x;
	c += regenbogen(-dot(-V, uHSonne)) * uSonneC * sonne * .16 * schleier * (1. - uWolken); o = vec4(nebelNur(c, vOrt) * A, A);
}
