// Wasserfall: Straenge, die beim Fallen zerreissen, davor feiner Schleier. uv.x quer (m), uv.y Fallzeit (s); r Lage, g Naehe zum Rand, b Hoehe
#include <wasser>
in vec3 vOrt; in vec3 vNorm; in vec2 vUV; in vec4 vFarbe;
#include <AeGrow>
void main() {
	vec3 V = uAuge - vOrt; float fern = length(V); V /= fern; float t = uZeit, v = vUV.y * vUV.y * 4.9, rand = clamp(vFarbe.g, 0., 1.), alter = hstufe(0., 2.2, vUV.y); vec2 q = vec2(vUV.x + vFarbe.r * 6.3, vUV.y * .55 - t * .52);   // Muster haengt an der Fallzeit: unten zieht es sich von selbst in die Laenge
	vec4 a = textureLod(uMuster, vec2(q.y * .34, q.x * .11), 0.), b = textureLod(uMuster, vec2(q.y * .80 + .3, q.x * .31), 0.), w = textureLod(uMuster, vec2(q.y * .16 + .7, q.x * .05), 0.);
	float strang = a.a * .46 + b.a * .30 + w.r * .32, loch = hstufe(.34 + .16 * alter, .60 + .10 * alter, strang + .10 - rand * rand * .30), kante = hstufe(.60, .76, strang + .06 * b.r), schleier = hstufe(1., .55, rand) * (.16 + .30 * alter);
	float sonne = mix(.5, 1., schatten(vOrt, normalize(vNorm + vec3(0., 0., .2)))) * wolkenSchatten(vOrt); vec3 licht = umgebung(.45) * 1.08 + uSonneC * sonne * (.42 + .30 * pow(clamp(dot(-V, uLicht), 0., 1.), 3.)), c = mix(vec3(.30, .56, .64), vec3(.94, .98, 1.), clamp(kante * .8 + .25 * a.r + alter * .28, 0., 1.)) * licht;
	c += uSonneC * sonne * step(.90, b.r * .5 + textureLod(uMuster, vec2(q.y * 2.2, q.x * 1.4), 0.).r * .62) * hstufe(30., 6., fern) * .5;
	float A = clamp(loch * (.93 - .30 * alter) + schleier * .55, 0., 1.) * hstufe(1.03, .80, rand) * AeGrow(vOrt, uWelt); A *= mix(1., hstufe(0., .9, szeneHier() - abstand(vOrt)), alter); if (uWelt.w < .999 && vOrt.z > 238. && uAuge.z < 236.) A *= 1. - AeHidden(vOrt, uAuge, uWelt).x;
	float bogen = -dot(-V, uHSonne); c += regenbogen(dot(-V, -uHSonne)) * uSonneC * sonne * .16 * schleier * (1. - uWolken); o = vec4(nebelNur(c, vOrt) * A, A);
}
