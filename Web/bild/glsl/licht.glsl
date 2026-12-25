// Oberflaeche und Licht. Immer mit Surf s = surf(); anfangen: es kommen Felder dazu, die Vorgaben bleiben richtig.
struct Surf {
	vec3 c; vec3 n; float rau; float metall; vec3 glut; float ao; // Grundfarbe linear, Normale, Rauheit, Metall, eigenes Leuchten (HDR), Verdeckung
	float haut; float fell; float klar; vec3 schimmer; float a;   // Streulicht unter der Haut, weicher Fellrand, durchscheinend 0..1, Farbe eines Schimmers im Streiflicht, Deckung
	float glanz; vec3 durch;                                       // Spiegelanteil nichtmetallischer Stoffe (Vorgabe .5), Farbe des durchscheinenden Lichts
};
Surf surf() { Surf s; s.c = vec3(0.5); s.n = vec3(0.0, 0.0, 1.0); s.rau = 0.8; s.metall = 0.0; s.glut = vec3(0.0); s.ao = 1.0; s.haut = 0.0; s.fell = 0.0; s.klar = 0.0; s.schimmer = vec3(0.0); s.a = 1.0; s.glanz = 0.5; s.durch = vec3(1.0); return s; }
#include <himmel>
#include <schatten>
#include <lampen>
vec3 umgebung(float oben) { return himmelslicht(oben); }                             // Streulicht nach Neigung, -1..1, aus dem Himmel des Bildes
#include <ersatz>
// blick: vom Punkt zum Auge. sonne: 1 beschienen .. 0 Schatten, als vec3 gefaerbt (schattenlicht)
vec3 beleuchteMit(Surf s, vec3 ort, vec3 blick, vec3 sonne) {
	vec3 n = s.n, V = blick, L = uLicht; float nl = dot(n, L), nv = saturate(dot(n, V)), toon = AeStep(-0.02, 0.22, nl) * 0.72 + 0.28 * saturate(nl);
	toon = mix(toon, AeStep(-0.45, 0.75, nl), saturate(s.haut * 0.6 + s.fell * 0.5)); vec3 lit = toon * sonne; vec3 a = streulicht(ort, n, s.ao);
	vec3 c = s.c * (1.0 - s.metall * 0.6) * (uSonneC * lit + a);
	c += s.c * uSonneC * vec3(0.55, 0.16, 0.08) * (s.haut * sonne * AeStep(-0.55, 0.10, nl) * AeStep(0.55, 0.0, nl) * 0.55);
	c += s.c * s.durch * uSonneC * (s.klar * sonne * (0.25 * saturate(-nl + 0.35) + 0.55 * pow(saturate(dot(-V, L)), 5.0)));
	vec3 H = normalize(L + V), f0 = mix(vec3(0.08 * s.glanz), s.c, s.metall); float pw = exp2(10.0 * (1.0 - s.rau) + 1.0), fr = pow(1.0 - nv, 5.0);
	c += (f0 + (1.0 - s.rau) * fr * 0.6) * (pow(saturate(dot(n, H)), pw) * (pw + 6.0) * 0.05 * uSonneC * (lit * (1.0 - s.rau * 0.6)));
	if (s.rau < 0.62) { vec3 R = reflect(-V, n); c += (f0 + fr * (1.0 - s.rau) * 0.8) * spiegelwelt(ort, R, himmelWeich(normalize(vec3(R.xy, abs(R.z) + 0.02)), s.rau)) * ((1.0 - s.rau) * s.ao); }
	float rand = 1.0 - dot(n, V); c += AeStep(0.55, 0.85, rand) * s.c * a * (0.45 + s.fell * 0.9); c += s.schimmer * (fr * (0.25 + 0.75 * lit) * (uSonneC + a * 2.0));
	return c + lampen(s, ort, V) + s.glut;
}
vec3 beleuchteMit(Surf s, vec3 ort, vec3 blick, float sonne) { return beleuchteMit(s, ort, blick, vec3(sonne)); }
vec3 beleuchte(Surf s, vec3 ort, vec3 blick) { return beleuchteMit(s, ort, blick, schattenlicht(ort, s.n) * wolkenSchatten(ort)); }
