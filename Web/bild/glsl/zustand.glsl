// Zustand eines Koerpers (BodyFx): fuer alle Oberflaechen gleich. Reihenfolge: zerfall (Loecher), zustandFlaeche (vor dem Licht), zustandLicht (danach).
// Aufloesen: arg.w waehlt die Art, solange dissolve > 0: 0 Asche, 1 Faeden, 2 Scherben, 3 Licht
#include <stoffbuch>
struct Zustand { vec4 tint; float glow; float flash; float frost; float burn; float wet; float dissolve; float rim; float fade; vec3 rimC; vec4 arg; float fuss; float hoch; float radius; float mass; };

float zerfallOrt(vec3 p, in Zustand z, out vec4 ze) { // Abstand zur Front: < 0 ist weg. Von unten nach oben, zerrissen
	float g = z.radius, art = z.arg.w; ze = zelle(p / (g * (art > 1.5 && art < 2.5 ? 0.16 : 0.055))); vec4 w = wolke(p / (g * 0.34)); float h = clamp((p.z - z.fuss) / z.hoch, 0.0, 1.0);
	float t = art < 0.5 ? h * 0.66 + w.w * 0.20 + ze.z * 0.14 : art < 1.5 ? h * 0.80 + w.w * 0.20 : art < 2.5 ? h * 0.50 + ze.z * 0.50 : h * 0.74 + w.w * 0.26; return t - (z.dissolve * 1.30 - 0.16);
}
#ifdef ECKEN
vec3 zerfallHub(vec3 p, vec3 n, in Zustand z, float zeit) { // die Front hebt ab, bevor sie verschwindet
	vec4 ze; float d = zerfallOrt(p, z, ze), a = stufe(0.20, 0.0, d), g = z.radius, art = z.arg.w; vec4 k = korn(p / (g * 0.09) + vec3(0.0, 0.0, -zeit * 0.7));
	if (art < 0.5) return p + (n * (k.w - 0.30) * 0.10 + vec3(k.x, k.y, 2.2) * 0.030) * g * a * a; if (art < 1.5) return p + (vec3(sin(p.z / g * 21.0 + zeit * 3.0), cos(p.z / g * 17.0 + zeit * 2.3), 1.6) * 0.045 + n * 0.05 * k.w) * g * a * a;
	return p + n * 0.05 * g * a * (0.4 + k.w);
}
#endif
#ifdef FARBE
bool zerfallen(in SkinIn i, in Zustand z, out vec3 licht, out float kohle) { // true: hier ist nichts mehr
	licht = vec3(0.0); kohle = 0.0; if (z.dissolve <= 0.0) return false; vec4 ze; float d = zerfallOrt(i.p, z, ze), art = z.arg.w; if (d < 0.0 && art != 1.0) return true;
	if (art < 0.5) { licht = glutfarbe(stufe(0.050, 0.0, d) * 0.80 + stufe(0.10, 0.02, d) * 0.18 * stufe(0.06, 0.0, ze.y)); kohle = stufe(0.24, 0.05, d); return false; }
	if (art < 1.5) { // erst reisst der Schuss, dann stehen nur noch Kettfaeden, die duenner werden und nach oben ziehen
		if (d < -0.24) return true; float fd = z.radius * 0.022; vec3 a = abs(i.pn); float x = a.x > a.y ? i.p.y : i.p.x; x += sin(i.p.z / z.radius * 7.0) * z.radius * 0.012 * stufe(0.1, -0.2, d); float k = abs(fract(x / fd) - 0.5) * 2.0, q = abs(fract(i.p.z / fd) - 0.5) * 2.0, id = wuerfel(ivec3(int(floor(x / fd)), 7, 3)).x;
		float kette = stufe(0.0, 0.24, d + 0.24 - id * 0.16), schuss = stufe(0.0, 0.10, d); if (k > mix(0.30 * kette, 1.02, stufe(0.02, 0.16, d)) && q > mix(0.0, 1.02, schuss * schuss)) return true;
		float gl = stufe(0.14, 0.0, d); licht = z.rimC * gl * (1.1 + 1.6 * puls(i.p.z / z.radius * 0.8 - i.zeit * 0.9 + id)); kohle = 0.0; return d < 0.0 && kette <= 0.02; }
	if (art < 2.5) { licht = z.rimC * (stufe(0.10, 0.0, d) * 0.6 + stufe(0.05, 0.0, ze.y) * stufe(0.22, 0.02, d) * 2.4); return false; }
	licht = z.rimC * (stufe(0.18, 0.0, d) * 2.6); return false;
}
void zustandFlaeche(inout Surf s, in SkinIn i, in Zustand z) {
	s.c *= z.tint.rgb; float g = z.radius, oben = i.n.z;
	float nass = max(z.wet, uNass * stufe(-0.35, 0.6, oben) * 0.85); if (nass > 0.01) { // Wasser: dunkler, glatter, Rinnsale nach unten, Tropfen
		vec4 r = korn(streck(i.p + vec3(0.0, 0.0, i.zeit * 0.22 * g), vec3(0.0, 0.0, 1.0), 8.0) / (g * 0.030)), t = zelle(i.p / (g * 0.020)); float rin = stufe(0.56, 0.74, r.w) * stufe(0.9, 0.1, oben), tr = stufe(0.24, 0.12, t.x) * step(0.72, t.z); float k = nass * (1.0 - s.metall * 0.4);
		s.c *= mix(1.0, 0.56, k * (0.75 + 0.25 * rin)); s.rau = mix(s.rau, 0.14, k * (0.72 + 0.28 * max(rin, tr))); s.fell *= 1.0 - 0.7 * k; hub(s, i, (r.xyz * 0.30 * rin + (t.x < 0.24 ? korn(i.p / (g * 0.010)).xyz * 0.25 * tr : vec3(0.0))) * k); s.glanz = mix(s.glanz, 0.9, k); s.schimmer += vec3(0.06, 0.08, 0.10) * k; }
	if (z.burn > 0.005) { // frisst sich durch: braun versengt, Glutsaum, Kohle mit Aschefasern
		vec4 w = wolke(i.p / (g * 0.30)), k = zelle(i.p / (g * 0.075)), f = korn(i.p / (g * 0.020)); float d = z.burn * 1.35 - 0.12 - (w.w * 0.75 + k.z * 0.20 + satt((i.p.z - z.fuss) / z.hoch) * 0.18), kohle = stufe(0.0, 0.05, d), braun = stufe(-0.16, 0.0, d), saum = stufe(-0.030, 0.004, d) * stufe(0.075, 0.012, d); s.c = mix(s.c, s.c * vec3(0.42, 0.26, 0.16), braun);
		vec3 ko = mix(vec3(0.012, 0.011, 0.013), vec3(0.16, 0.15, 0.15), stufe(0.56, 0.84, f.w) * stufe(0.35, 0.6, i.p.z / g * 0.1 + w.w)); s.c = mix(s.c, ko, kohle); s.rau = mix(s.rau, 0.95, kohle); s.metall *= 1.0 - kohle; s.fell *= 1.0 - kohle; s.haut *= 1.0 - kohle; s.klar *= 1.0 - kohle; s.schimmer *= 1.0 - kohle; hub(s, i, (richt(k.z) * 0.30 + f.xyz * 0.16) * kohle);
		float sp = stufe(0.060, 0.008, k.y) * kohle * (0.45 + 0.55 * sin(i.zeit * 2.1 + w.w * 18.0)) * satt(1.2 - d * 2.2); s.glut = s.glut * (1.0 - 0.7 * kohle) + glutfarbe(saum * (0.80 + 0.20 * sin(i.zeit * 7.0 + w.w * 30.0))) + glutfarbe(satt(sp) * 0.52); }
	if (z.frost > 0.005) { // waechst von Fugen und Oberseiten als Blumen aus Nadeln
		vec4 w = wolke(i.p / (g * 0.42)), a = zelle(i.p / (g * 0.13)), b = zelle(i.p / (g * 0.034) + 3.1), f = korn(i.p / (g * 0.010)); float st = richt(a.z).x * 9.0, nad = pow(abs(cos(atan(dot(i.p, vec3(0.3, 0.9, 0.2)), dot(i.p, vec3(0.8, -0.2, 0.5))) * 3.0 + st + b.z * 2.4)), 3.0); float d = z.frost * 1.45 - 0.10 - (a.x * 0.62 + a.z * 0.34 + w.w * 0.42 - nad * 0.10 - (b.z - 0.5) * 0.22 - oben * 0.10 + i.kante * 0.10 - 0.18);
		float eis = stufe(0.0, 0.035, d), dick = stufe(0.0, 0.40, d), saum = stufe(-0.02, 0.0, d) * stufe(0.05, 0.0, d); s.c = mix(s.c, s.c * vec3(0.62, 0.78, 0.98), stufe(-0.22, 0.0, d) * 0.8); vec3 ec = mix(vec3(0.42, 0.62, 0.86), vec3(0.86, 0.94, 1.0), satt(0.25 + 0.75 * b.z * (0.6 + 0.6 * dick) + saum * 0.5)); s.c = mix(s.c, ec, eis * (0.62 + 0.36 * dick)); s.rau = mix(s.rau, 0.26 + 0.3 * b.z, eis); s.metall *= 1.0 - eis; s.fell *= 1.0 - eis; s.klar = mix(s.klar, 0.45, eis); s.haut *= 1.0 - eis; s.glut *= 1.0 - 0.85 * eis;
		hub(s, i, (richt(b.z) * 0.62 + f.xyz * 0.12) * eis + richt(a.z) * 0.25 * dick); vec3 gl = i.dreh * richt(fract(b.z * 7.7 + b.w)); s.glut += vec3(0.75, 0.90, 1.0) * pow(satt(dot(gl, normalize(i.v + uLicht))), 90.0) * eis * 2.2 + vec3(0.18, 0.34, 0.52) * saum * 0.7; s.c = tusche(s.c, stufe(0.05, 0.0, b.y) * eis * 0.25); s.glanz = mix(s.glanz, 0.8, eis); }
	s.glut *= 1.0 + z.glow;
}
vec3 zustandLicht(vec3 c, in Surf s, in SkinIn i, in Zustand z, vec3 zerlicht, float kohle) {
	float nv = satt(dot(s.n, i.v)), rand = 1.0 - satt(dot(i.n, i.v)); c = mix(c, c * vec3(0.10, 0.09, 0.10), kohle) + zerlicht; c += s.c * z.glow * 0.35;
	if (z.rim > 0.0) c += z.rimC * z.rim * (pow(rand, 2.6) * 1.9 + pow(1.0 - nv, 5.0) * 0.8);
	if (z.flash > 0.0) { float f = satt(z.flash), m = stufe(1.02 - f * 1.20, 1.36 - f * 1.20, rand * 0.75 + (1.0 - nv) * 0.25 + (wolke(i.p / (z.radius * 0.20)).w - 0.5) * 0.30); vec3 h = hell(z.rimC) > 0.01 && z.rim > 0.0 ? mix(vec3(1.0, 0.94, 0.82), z.rimC, 0.35) : vec3(1.0, 0.94, 0.82); c = mix(c, h * (1.5 + 1.7 * f), m * 0.90); }
	return c;
}
#endif
