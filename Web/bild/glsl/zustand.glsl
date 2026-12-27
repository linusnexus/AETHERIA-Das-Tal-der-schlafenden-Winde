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
		if (d < -0.24) return true; float fd = z.radius * 0.050; vec3 a = abs(i.pn); float x = a.x > a.y ? i.p.y : i.p.x; x += sin(i.p.z / z.radius * 7.0) * z.radius * 0.012 * stufe(0.1, -0.2, d); float k = abs(fract(x / fd) - 0.5) * 2.0, q = abs(fract(i.p.z / fd) - 0.5) * 2.0, id = wuerfel(ivec3(int(floor(x / fd)), 7, 3)).x;
		float kette = stufe(0.0, 0.20, d + 0.24 - id * 0.16), schuss = stufe(-0.01, 0.07, d); if (k > mix(0.46 * kette, 1.02, stufe(0.00, 0.10, d)) && q > mix(0.0, 1.02, schuss * schuss)) return true;
		float gl = stufe(0.14, 0.0, d); licht = z.rimC * gl * (1.1 + 1.6 * puls(i.p.z / z.radius * 0.8 - i.zeit * 0.9 + id)); kohle = 0.0; return d < 0.0 && kette <= 0.02; }
	if (art < 2.5) { licht = z.rimC * (stufe(0.10, 0.0, d) * 0.6 + stufe(0.05, 0.0, ze.y) * stufe(0.22, 0.02, d) * 2.4); return false; }
	licht = z.rimC * (stufe(0.18, 0.0, d) * 2.6); return false;
}
void zustandFlaeche(inout Surf s, in SkinIn i, in Zustand z) {
	s.c = z.tint.r < 0.0 ? -z.tint.rgb * pow(max(1.0 - pow(max(s.c, 0.0), vec3(0.4545)), 0.0), vec3(2.2)) : s.c * z.tint.rgb; /* negativ: umgekehrte Farben */ float g = z.radius, oben = i.n.z;
	float nass = max(z.wet, uNass * stufe(-0.35, 0.6, oben) * 0.85); if (nass > 0.01) { // Wasser: dunkler, glatter, Rinnsale nach unten, Tropfen
		vec4 r = korn(streck(i.p + vec3(0.0, 0.0, i.zeit * 0.22 * g), vec3(0.0, 0.0, 1.0), 8.0) / (g * 0.030)), t = zelle(i.p / (g * 0.020)); float rin = stufe(0.56, 0.74, r.w) * stufe(0.9, 0.1, oben), tr = stufe(0.24, 0.12, t.x) * step(0.72, t.z); float k = nass * (1.0 - s.metall * 0.4);
		s.c *= mix(1.0, 0.56, k * (0.75 + 0.25 * rin)); s.rau = mix(s.rau, 0.14, k * (0.72 + 0.28 * max(rin, tr))); s.fell *= 1.0 - 0.7 * k; hub(s, i, (r.xyz * 0.30 * rin + (t.x < 0.24 ? korn(i.p / (g * 0.010)).xyz * 0.25 * tr : vec3(0.0))) * k); s.glanz = mix(s.glanz, 0.9, k); s.schimmer += vec3(0.06, 0.08, 0.10) * k; }
	if (z.burn > 0.005) { // frisst sich durch: braun versengt, Glutsaum, Kohle mit Aschefasern
		vec4 w = wolke(i.p / (g * 0.30)), k = zelle(i.p / (g * 0.075)), f = korn(i.p / (g * 0.020)); float d = z.burn * 1.35 - 0.12 - (w.w * 0.75 + k.z * 0.20 + satt((i.p.z - z.fuss) / z.hoch) * 0.18), kohle = stufe(0.0, 0.05, d), braun = stufe(-0.16, 0.0, d), saum = stufe(-0.030, 0.004, d) * stufe(0.075, 0.012, d); s.c = mix(s.c, s.c * vec3(0.42, 0.26, 0.16), braun);
		vec3 ko = mix(vec3(0.012, 0.011, 0.013), vec3(0.16, 0.15, 0.15), mix(0.35, stufe(0.56, 0.84, f.w), feld(i, g * 0.014)) * stufe(0.35, 0.6, w.w)); s.c = mix(s.c, ko, kohle); s.rau = mix(s.rau, 0.95, kohle); s.metall *= 1.0 - kohle; s.fell *= 1.0 - kohle; s.haut *= 1.0 - kohle; s.klar *= 1.0 - kohle; s.schimmer *= 1.0 - kohle; hub(s, i, (richt(k.z) * 0.30 * feld(i, g * 0.05) + f.xyz * 0.16 * feld(i, g * 0.014)) * kohle);
		float sp = stufe(0.060, 0.008, k.y) * kohle * (0.45 + 0.55 * sin(i.zeit * 2.1 + w.w * 18.0)) * satt(1.7 - d * 1.5); s.glut = s.glut * (1.0 - 0.7 * kohle) + glutfarbe(saum * (0.80 + 0.20 * sin(i.zeit * 7.0 + w.w * 30.0))) + glutfarbe(satt(sp) * 0.62) + glutfarbe(0.30 * stufe(0.62, 0.80, w.w) * kohle * satt(1.5 - d * 1.4)); }
	if (z.frost > 0.005) { // waechst von Fugen und Oberseiten als Blumen aus Nadeln, darunter blaues Eis
		vec4 w = wolke(i.p / (g * 0.42)), a = zelleGenau(i.p / (g * 0.17) + w.xyz * 0.10), b = zelle(i.p / (g * 0.040) + 3.1), f = korn(i.p / (g * 0.014)); float f1 = feld(i, g * 0.040), f2 = feld(i, g * 0.012), st = richt(a.z).x * 9.0, nad = pow(abs(cos(atan(dot(i.p, vec3(0.3, 0.9, 0.2)), dot(i.p, vec3(0.8, -0.2, 0.5))) * 3.0 + st + b.z * 2.4 * f1)), 3.0); float d = z.frost * 1.45 - 0.10 - (a.x * 0.62 + a.z * 0.34 + w.w * 0.42 - nad * 0.10 - (b.z - 0.5) * 0.24 * f1 - oben * 0.10 + i.kante * 0.10 - 0.18);
		float eis = stufe(0.0, 0.035, d), dick = stufe(0.0, 0.45, d), saum = stufe(-0.02, 0.0, d) * stufe(0.05, 0.0, d), nadel = grat(korn(i.p / (g * 0.055) + richt(a.z) * 3.0).w, 0.035) * f1; s.c = mix(s.c, s.c * vec3(0.55, 0.74, 0.98), stufe(-0.24, 0.0, d) * 0.85);
		vec3 ec = mix(vec3(0.085, 0.20, 0.36), vec3(0.42, 0.53, 0.64), satt(0.10 + 0.55 * w.w + 0.35 * (b.z - 0.3) * f1 + nadel * 0.55 + stufe(0.16, 0.0, a.y) * 0.45 + saum * 0.6 + max(i.kante, 0.0) * 0.4)); s.c = mix(s.c, mix(s.c * vec3(0.5, 0.8, 1.15) + ec * 0.35, ec, 0.35 + 0.65 * dick), eis * 0.94); s.rau = mix(s.rau, 0.16 + 0.34 * w.w, eis); s.metall *= 1.0 - eis; s.fell *= 1.0 - eis; s.klar = mix(s.klar, 0.45, eis); s.haut *= 1.0 - eis; s.glut *= 1.0 - 0.85 * eis;
		hub(s, i, (richt(b.z) * 0.24 * f1 + f.xyz * 0.12 * f2 + richt(a.z) * 0.26 + w.xyz * 0.15) * eis); vec3 gl = i.dreh * richt(b.z); s.glut += vec3(0.75, 0.90, 1.0) * pow(satt(dot(gl, normalize(i.v + uLicht))), 60.0) * eis * f1 * 1.4 + vec3(0.14, 0.30, 0.46) * saum * 0.6; s.glanz = mix(s.glanz, 0.8, eis); }
	s.glut *= 1.0 + z.glow;
}
vec3 zustandLicht(vec3 c, in Surf s, in SkinIn i, in Zustand z, vec3 zerlicht, float kohle) {
	float nv = satt(dot(s.n, i.v)), rand = 1.0 - satt(dot(i.n, i.v)); c = mix(c, c * vec3(0.10, 0.09, 0.10), kohle) + zerlicht; c += s.c * z.glow * 0.35;
	if (z.rim > 0.0) c += z.rimC * z.rim * (pow(rand, 3.2) * 1.45 + pow(1.0 - nv, 5.0) * 0.45);
	if (z.flash > 0.0) { // Trefferblitz: weissgluehender Rand, der nach innen greift; die Mitte wird nur heller, damit die Form lesbar bleibt
		float f = satt(z.flash), m = stufe(1.06 - f * 0.88, 1.40 - f * 0.88, rand * 0.80 + (1.0 - nv) * 0.20 + (wolke(i.p / (z.radius * 0.20)).w - 0.5) * 0.30); vec3 h = hell(z.rimC) > 0.01 && z.rim > 0.0 ? mix(vec3(1.0, 0.94, 0.82), z.rimC, 0.35) : vec3(1.0, 0.94, 0.82); c += (s.c * 0.9 + 0.10) * h * f * 0.55; c = mix(c, h * (1.25 + 0.95 * f), m * 0.88); }
	return c;
}
#endif
