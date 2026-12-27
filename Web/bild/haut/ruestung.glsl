// Oberflaechen der 24 Ruestungssaetze. SkinPart::look = 64 + Stoff + 32 * Bewegung, gesetzt von der Schmiede (Private/Wear/Smith.h, enum Ore und Gait).
// uv in Metern auf dem Stueck: k = floor(uv / 8 + .5), Rest = Meter. k.x Muster (Relief), k.y Art des Stoffs.
// Leuchten steht am Teil selbst (Art 1 bei Einlage und Schlacke, Farbe der Ecke), denn jedes Stueck hat seine eigene Seltenheit. c.w traegt bei bewegten Teilen Achse, Takt oder Ausschlag.
// Wird zusammen mit kleid.glsl geladen: Haut «ruestung+kleid», dann steht HAUT_FOLGT davor und look() kommt von dort.
#ifndef RUESTUNG
#define RUESTUNG
float rhash(vec2 p) { p = fract(p * vec2(.1031, .1130)); p += dot(p, p.yx + 33.33); return fract((p.x + p.y) * p.x * 7.13); }
float rrausch(vec2 p) { vec2 f = floor(p), t = p - f; t = t * t * (3. - 2. * t); return mix(mix(rhash(f), rhash(f + vec2(1., 0.)), t.x), mix(rhash(f + vec2(0., 1.)), rhash(f + vec2(1., 1.)), t.x), t.y); }
float rwolke(vec2 p) { return rrausch(p) * .55 + rrausch(p * 2.1 + 7.3) * .3 + rrausch(p * 4.3 + 1.7) * .15; }
float rlinie(float d, float w) { return 1. - smoothstep(w * .45, w, abs(d)); }
float rnaht(float x) { return abs(fract(x) - .5); }                                      // 0 in der Mitte der Zelle
vec2 rdreh(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(p.x * c - p.y * s, p.x * s + p.y * c); }
vec3 rperl(float t) { return vec3(.80, .78, .84) + vec3(.16, .15, .15) * cos(6.283 * (vec3(t) + vec3(0., .36, .68))); }

// ------------------------------------------------------------------ Muster: 1 erhaben, 0 Grund. m in Metern
float rspirale(vec2 q, float dir) { float r = length(q), a = atan(q.y, q.x) / 6.2832; return rlinie(rnaht(r * 7. + a * dir), .30) * (1. - smoothstep(.40, .47, r)); }
float rmuster(int k, vec2 m) {
	if (k == 1) { // Laerchenzweige
		vec2 q = m * 26.; float r = floor(q.x); q.y += r * .37; float x = fract(q.x) - .5 + .10 * sin(q.y * 3.1), y = q.y; float n = rlinie(rnaht(y * 4. - abs(x) * 3.2), .27) * step(abs(x), .33 - .16 * fract(y * .5)); return max(rlinie(x, .055), n); }
	if (k == 2) { vec2 q = m * 21., f = floor(q); float o = mod(f.x + f.y, 2.) * 2. - 1.; q = q - f - .5; return max(rspirale(q, o), rspirale(rdreh(q - vec2(.40, .40) * o, 2.), -o) * .8); } // Ranken
	if (k == 3) return smoothstep(.16, .30, rnaht((m.y - abs(m.x) * .9) * 210.)) * .8 + .2 * rlinie(m.x, .0024);                                        // Federaeste
	if (k == 4 || k == 5) { vec2 q = m * vec2(42., 30.); float r = floor(q.y); float best = 0.; for (int e = 0; e < 2; ++e) { float y = r - float(e); vec2 c = vec2((floor(q.x + mod(y, 2.) * .5) + .5) - mod(y, 2.) * .5, y); vec2 d = (q - c) * vec2(1., .72); float l = length(d); if (l < .56 && best == 0.) best = k == 4 ? 1. - .55 * smoothstep(.1, .56, l) - .4 * smoothstep(.47, .55, l) : .25 + .75 * smoothstep(.17, .33, rnaht(l * 5.4)); } return best; } // Schuppen, Wellen
	if (k == 6) { vec2 q = m * vec2(30., 22.); q = abs(fract(q) - .5); float d = q.x + q.y; return max(rlinie(d - .5, .07), max(rlinie(d - .30, .06), 1. - smoothstep(.09, .13, d))); } // Rauten
	if (k == 7) { float a = atan(m.x, m.y) / 6.2832 * 32.; return rlinie(rnaht(a), .20 + .08 * sin(floor(a) * 2.)); }                                // Strahlen vom Nullpunkt
	if (k == 8) { vec2 q = m * vec2(24., 24.); float x = fract(q.x + .16 * sin(q.y * 3.1)) - .5, y = fract(q.y * 1.5) - .5; return max(rlinie(x, .08), rlinie(abs(x) - .5 * max(0., .34 - abs(y)), .09) * step(abs(y), .32)); } // Dornen
	if (k == 9) { float x = m.x * 90., b = mod(floor(x + .5), 5.); return rlinie(rnaht(x + .5) - .5, .16) * step(abs(m.y), b < .5 ? .009 : .005); }   // Stundenstriche um y = 0
	if (k == 10) { vec2 q = m * 34., s = vec2(1., 1.7320508); vec2 a = mod(q, s) - s * .5, b = mod(q - s * .5, s) - s * .5; vec2 g = dot(a, a) < dot(b, b) ? a : b; g = abs(g); return smoothstep(.36, .44, max(g.x * .5 + g.y * .8660254, g.x)); } // Waben
	if (k == 11) { float x = m.x * 24. + abs(fract(m.y * 17.) - .5) * 1.5 + abs(fract(m.y * 41.) - .5) * .5; return rlinie(rnaht(x), .16); }            // Blitze
	if (k == 12) return .5 + .5 * cos(m.x * 6.2832 * 62.);                                                                                                // Kannelur
	if (k == 13) { vec2 q = m * 36., f = floor(q); q = q - f - .5; float h = rhash(f); q = abs(q - vec2(h - .5, rhash(f + 3.7) - .5) * .5); return step(.55, h) * (1. - smoothstep(.02, .055 + .05 * h, min(q.x, q.y) * 4. + max(q.x, q.y))); } // Sterne
	if (k == 14) { vec2 q = m * 110., f = floor(q); q = q - f - .5; float o = mod(f.x + f.y, 2.); float w = o < .5 ? q.x : q.y, l = o < .5 ? q.y : q.x; return (1. - smoothstep(.28, .46, abs(w))) * (1. - .5 * l * l * 4.); } // Gewebe
	if (k == 15) { vec2 q = m * vec2(52., 40.), f = floor(q); q = q - f; float h = rhash(f), g = rhash(f + 9.1); if (g < .2) return 0.; float v = rlinie(q.x - .3 - .3 * h, .10) * step(.14, q.y) * step(q.y, .86), w = rlinie(q.y - .3 - .4 * g, .10) * step(.18, q.x) * step(q.x, .80), d = rlinie(q.y - q.x * (h > .5 ? 1. : -1.) - (h > .5 ? 0. : 1.), .12) * step(.2, q.x) * step(q.x, .8); return max(v, h > .4 ? w : d); } // Zeichen
	return 0.;
}
//<tangente
void tangente(in SkinIn i, out vec3 T, out vec3 B) { vec3 a = dFdx(i.wp), b = dFdy(i.wp), r = cross(b, i.n), q = cross(i.n, a); vec2 x = dFdx(i.uv), y = dFdy(i.uv); float d = dot(a, r); d = abs(d) < 1e-12 ? 1e-12 : d; T = clamp((r * x.x + q * y.x) / d, -4., 4.); B = clamp((r * x.y + q * y.y) / d, -4., 4.); }
//tangente>
vec3 rpraegen(vec3 n, vec3 T, vec3 B, int k, vec2 m, float tief, float h) { const float e = .0007; float a = rmuster(k, m + vec2(e, 0.)), b = rmuster(k, m + vec2(0., e)); return normalize(n - (T * (a - h) + B * (b - h)) * (tief / e)); }
float rzelle(vec2 p) { vec2 f = floor(p); float d = 9.; for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) { vec2 c = f + vec2(float(x), float(y)); vec2 q = c + vec2(rhash(c), rhash(c + 5.3)) - p; d = min(d, dot(q, q)); } return sqrt(d); }

// ------------------------------------------------------------------ Faeden, durch die Licht laeuft (Himmelsgewebt)
float rfaden(vec2 m, float zeit, float saat) {
	vec2 q = m * 95.; float a = rlinie(fract(q.x) - .5, .20), b = rlinie(fract(q.y) - .5, .20); float u = floor(q.x), v = floor(q.y);
	float la = pow(max(0., sin(q.y * .16 - zeit * (1.1 + .5 * rhash(vec2(u, 2.))) + rhash(vec2(u, saat)) * 40.)), 26.), lb = pow(max(0., sin(q.x * .16 + zeit * (.9 + .5 * rhash(vec2(3., v))) + rhash(vec2(saat, v)) * 40.)), 26.); return a * la + b * lb;
}

void rblech(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // 0 geschmiedet, 1 geschliffen, 2 blank poliert (Edelmetall), 3 alt und angelaufen, 4 geschwaerzt, 5 und 6 Raender ab Sagenhaft: poliert, in der Naht glimmt es ruhig
	vec3 T, B; tangente(i, T, B); float w = rwolke(m * 34.); int hell = art - 4; if (art > 4) art = 2; s.metall = 1.; s.rau = art == 0 ? .50 : art == 1 ? .36 : art == 2 ? .22 : art == 3 ? .46 : .40;
	if (art == 0 || art == 4) { const float e = .002; float z = art == 0 ? 74. : 52., h = rzelle(m * z), a = rzelle((m + vec2(e, 0.)) * z), b = rzelle((m + vec2(0., e)) * z); s.n = normalize(s.n - (T * (a - h) + B * (b - h)) * (art == 0 ? .30 : .16)); s.c *= .86 + .26 * h; }
	if (k > 0) { float h = rmuster(k, m); s.n = rpraegen(s.n, T, B, k, m, .0011, h); s.c *= mix(mix(.74, .36, smoothstep(.015, .16, dot(s.c, vec3(.3, .59, .11)))), 1.16, smoothstep(.05, .75, h)); /* dunkle Platten vertragen weniger Abdunkeln, sonst werden sie ab Selten zum schwarzen Fleck */ s.rau += .16 * (1. - h); }
	s.c *= .84 + .32 * w; s.rau += .12 * (w - .5) + .10 * rrausch(vec2(m.x * 30., m.y * 420.)) - .05; if (art == 3) { float g = smoothstep(.52, .74, rwolke(m * 21. + 4.)); s.c = mix(s.c, s.c * vec3(.55, .66, .58), g); s.rau += .25 * g; }
	if (hell > 0) { float z = .5 + .5 * sin(i.p.z * 6. + i.p.y * 3. - i.zeit * (hell == 1 ? .7 : 1.1) + i.arg.w * 6.); s.glut += i.c.xyz * (hell == 1 ? vec3(1., .82, .5) * (.16 + .50 * z * z * z) : vec3(.82, .92, 1.) * (.18 + .60 * z * z * z)); }
}
void rleder(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // 0 glatt, 1 rau (Wildleder), 2 alt und rissig
	vec3 T, B; tangente(i, T, B); const float e = .0009; float z = art == 1 ? 620. : 330.; float h = rzelle(m * z), a = rzelle((m + vec2(e, 0.)) * z), b = rzelle((m + vec2(0., e)) * z); s.n = normalize(s.n - (T * (a - h) + B * (b - h)) * .20); s.metall = 0.; s.rau = art == 1 ? .92 : .62;
	float w = rwolke(m * 26.); s.c *= .74 + .50 * w; s.c *= .90 + .16 * h; if (k > 0) { float p = rmuster(k, m); s.n = rpraegen(s.n, T, B, k, m, .0010, p); s.c *= mix(1.06, .58, p); }
	if (art == 2) s.c *= 1. - .45 * rlinie(rzelle(m * vec2(70., 130.)) - .62, .10);
}
void rstein(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // 0 Findling (Granit), 1 Schiefer, 2 Moos in den Fugen
	vec3 T, B; tangente(i, T, B); s.metall = 0.; s.rau = .88; float w = rwolke(m * 24.), f = rhash(floor(m * 640.)); const float e = .0016;
	if (art == 1) { float y = m.y * 150. + 5. * rwolke(m * vec2(9., 20.)); float h = fract(y), q = rrausch(m * vec2(40., 200.)); s.c *= .72 + .34 * smoothstep(.0, .25, h) + .22 * q; s.n = normalize(s.n - B * .28 * (h - .5)); }
	else { float h = rzelle(m * 60.), a = rzelle((m + vec2(e, 0.)) * 60.), b = rzelle((m + vec2(0., e)) * 60.); s.n = normalize(s.n - (T * (a - h) + B * (b - h)) * .22); s.c *= .72 + .50 * w; s.c = mix(s.c, s.c * 1.7 + vec3(.05), step(.93, f)); s.c = mix(s.c, s.c * .45, step(f, .07)); }
	if (k > 0) { float p = rmuster(k, m); s.n = rpraegen(s.n, T, B, k, m, .0016, 1. - p); s.c *= mix(1., .45, p); }
	float moos = smoothstep(.50, .72, rwolke(m * 30. + 11.) + .35 * i.pn.z); if (art == 2) { s.c = mix(s.c, vec3(.085, .125, .035) * (.7 + .9 * rrausch(m * 300.)), moos * .9); s.fell = moos * .6; }
}
void rholz(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // Maserung laengs v. 0 roh, 1 geoelt
	vec3 T, B; tangente(i, T, B); s.metall = 0.; s.rau = art == 1 ? .55 : .80; float x = m.x * 260. + 9. * rwolke(m * vec2(16., 5.)) + 1.4 * rrausch(m * vec2(300., 14.)); float g = fract(x); s.c *= .70 + .30 * smoothstep(0., .5, g) + .22 * rwolke(m * vec2(80., 9.)); s.c *= 1. - .35 * step(.985, rrausch(vec2(m.x * 420., m.y * 24.)));
	if (k > 0) { float p = rmuster(k, m); s.n = rpraegen(s.n, T, B, k, m, .0016, p); s.c *= mix(.48, 1.08, p); }
}
void rhorn(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // Rillen laengs v. 0 Geweih, 1 Knochen, 2 Dorn und Kralle (glatt)
	vec3 T, B; tangente(i, T, B); s.metall = 0.; s.rau = art == 2 ? .34 : .56; float x = m.x * 330. + 4. * rrausch(m * vec2(60., 11.)), h = sin(x); if (art == 0) { s.n = normalize(s.n - T * .22 * cos(x)); s.c *= .80 + .16 * h + .22 * rwolke(m * vec2(90., 24.)); } else s.c *= .86 + .26 * rwolke(m * vec2(70., 22.)); s.haut = art == 1 ? .25 : .12;
	if (k > 0) { float p = rmuster(k, m); s.n = rpraegen(s.n, T, B, k, m, .0012, 1. - p); s.c = mix(s.c, s.c * vec3(.34, .24, .17), p * .8); }
}
void rglas(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // 0 klar, 1 rauchig, 2 Milchglas, 3 Eis
	float f = 1. - abs(dot(s.n, normalize(i.v))); s.metall = 0.; s.rau = art == 3 ? .16 : .07; s.klar = art == 1 ? .35 : art == 2 ? .30 : .60; float in_ = rwolke(m * 38. + i.v.xy * 2.); s.c *= .55 + .75 * smoothstep(.25, .8, in_);
	s.c = mix(s.c, s.c * 1.5 + vec3(.16, .18, .20), pow(f, 2.2)); s.schimmer += (rperl(f * 1.6 + in_ * .5) - .55) * .75 * smoothstep(.45, 1., f); s.c += vec3(.35) * step(.988, rrausch(m * vec2(90., 30.) + 3.)) * .5; if (k > 0) s.c *= mix(1., .62, rmuster(k, m));
}
void rfeder(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // u quer ab Kiel, v laengs. 0 matt, 1 Metallfeder, 2 Glanzfeder
	float q = (m.y - abs(m.x) * .85) * 420., h = fract(q); float luecke = step(.93, rrausch(vec2(floor(m.y * 55. - abs(m.x) * 30.), sign(m.x) * 3.))); s.metall = art == 1 ? 1. : 0.; s.rau = art == 1 ? .34 : .66; s.c *= .70 + .34 * smoothstep(.05, .5, h) * (1. - .4 * smoothstep(.8, 1., h)); s.c *= 1. - .30 * luecke; s.c *= .88 + .24 * rwolke(m * 40.);
	float kiel = rlinie(m.x, .0021); s.c = mix(s.c, s.c * 1.5 + vec3(.10, .09, .07), kiel * .7); if (art == 2) s.schimmer += (rperl(dot(s.n, normalize(i.v)) * 1.3 + m.y * 3.) - .62) * .30; s.fell = art == 1 ? 0. : .25;
}
void rmuschel(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // u laeuft in Rippen (1 je Rippe), v laengs in m. 0 Kammmuschel, 1 Napfschnecke, 2 Perlmutt, 3 Krebspanzer
	s.metall = 0.; float f = dot(s.n, normalize(i.v)); s.rau = art == 2 ? .20 : .42; if (art == 0 || art == 1) { float w = rnaht(m.y * (art == 0 ? 120. : 190.) + .35 * rrausch(m * 9.)); s.c *= .84 + .32 * w; s.c *= .80 + .24 * cos(m.x * 6.2832); s.c = mix(s.c, s.c * vec3(1.15, .80, .80), smoothstep(.55, .8, rrausch(vec2(m.y * 42., .5)))); }
	if (art == 3) { float w = rwolke(m * 55.); s.c *= .74 + .5 * w; s.c = mix(s.c, s.c * .55, step(.80, rrausch(m * 210.))); s.rau = .34; } s.schimmer += (rperl(f * 1.5 + rwolke(m * 12.)) - .6) * (art == 2 ? .85 : .22);
}
void rhalm(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // Halme laengs v, 3 mm breit. 0 Stroh, 1 Bast gebunden, 2 frisches Gras
	vec3 T, B; tangente(i, T, B); float x = m.x * 330. + 1.6 * rrausch(vec2(m.x * 25., m.y * 9.)), f = fract(x), id = floor(x); s.metall = 0.; s.rau = .72; s.n = normalize(s.n - T * (f - .5) * -.9); s.c *= .56 + .50 * smoothstep(0., .22, f) * (1. - smoothstep(.78, 1., f)) + .28 * rhash(vec2(id, 1.)); s.c *= .86 + .28 * rrausch(vec2(id * 3.1, m.y * 22.)); if (art == 1) { float y = rnaht(m.y * 95.); s.c *= .70 + .55 * y; }
}
void rblatt(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // u quer, v laengs. 0 Blatt, 1 Bluete, 2 welk
	s.metall = 0.; s.rau = .60; s.haut = .5; float a = rlinie(rnaht((m.y - abs(m.x) * 1.1) * 62.), .10), r = rlinie(m.x, .0016); s.c *= .84 + .30 * rwolke(m * 45.); if (art == 0) s.c = mix(s.c, s.c * 1.5 + vec3(.02, .03, .01), max(a * .45, r)); else { float x = rrausch(vec2(m.x * 260., m.y * 12.)); s.c *= .84 + .28 * x; } if (art == 2) s.c *= .65 + .5 * rwolke(m * 90.);
}
void rschlacke(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // erstarrte Kruste, in den Rissen Glut ab Kostbar
	vec3 T, B; tangente(i, T, B); const float e = .0016; float z = 38.; float h = rzelle(m * z), a = rzelle((m + vec2(e, 0.)) * z), b = rzelle((m + vec2(0., e)) * z), g = rzelle(m * z * 2.7); s.metall = .25; s.rau = .74; s.n = normalize(s.n - (T * (a - h) + B * (b - h)) * .55); s.c *= .62 + .5 * h + .35 * g;
	float riss = smoothstep(.60, .78, h) * smoothstep(.45, .6, rwolke(m * 17. + 2.)); float puls = .75 + .25 * sin(i.zeit * 1.7 + rwolke(m * 9.) * 9. + i.p.y * 9.); s.c *= 1. - .7 * riss; if (art == 1) s.glut += vec3(1., .22, .03) * riss * puls * 1.1;
}
void rstick(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // Tuch mit gesticktem Muster: 0 Garn, 1 Goldfaden, 2 Silberfaden. Farbe ist das Garn, der Grund wird dunkler
	vec3 T, B; tangente(i, T, B); float h = rmuster(k == 0 ? 6 : k, m); s.n = rpraegen(s.n, T, B, k == 0 ? 6 : k, m, .0009, h); float f = .5 + .5 * sin((m.x + m.y) * 2600.); s.metall = art > 0 ? h * .8 : 0.; s.rau = mix(.9, art > 0 ? .38 : .75, h); s.c *= mix(.20, .86 + .30 * f, smoothstep(.2, .7, h));
}
void rfalter(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // Staub in Reihen, Adern laengs v; die Augenflecken malt die Schmiede. art 1: Fenster aus Seide
	float q = m.y * 520., x = m.x * 380. + mod(floor(q), 2.) * .5; float h = fract(q), g = rhash(vec2(floor(x), floor(q))); s.metall = 0.; s.rau = .78; s.fell = .35; s.c *= .80 + .22 * h + .18 * g; s.schimmer += (rperl(dot(s.n, normalize(i.v)) * .9 + m.x) - .6) * .16; if (art == 1) { s.klar = .5; s.rau = .3; }
}
void rflaum(inout Surf s, in SkinIn i, vec2 m, int k, int art) { s.metall = 0.; s.rau = .95; s.fell = 1.; float x = rrausch(vec2(m.x * 520., m.y * 40.)), y = rwolke(m * 60.); s.c *= .70 + .40 * x + .20 * y; } // Pelz und Flaum
void rglut(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // Einlage in der Farbe der Ecke: 0 stumpfer Stein, 1 leuchtet
	vec3 e = s.c; float p = .82 + .18 * sin(i.zeit * 1.3 + i.p.z * 9. + m.y * 30.), f = abs(dot(s.n, normalize(i.v))), w = rwolke(m * 60. + i.zeit * .05); s.metall = 0.; s.rau = .18; s.klar = .4; s.c = e * (.35 + .4 * w); if (art == 1) s.glut += e * p * (.55 + .7 * w) * (.45 + .75 * f);
}
void rgewebt(inout Surf s, in SkinIn i, vec2 m, int k, int art) { // Perlmutt mit Faeden: die sechste Seltenheit
	float f = abs(dot(s.n, normalize(i.v))); vec3 T, B; tangente(i, T, B); float h = rmuster(14, m); s.n = rpraegen(s.n, T, B, 14, m, .0003, h); s.metall = .35; s.rau = .24; s.c = mix(s.c, vec3(.72, .69, .74), .55) * (.80 + .25 * h); s.schimmer += (rperl(f * 1.4 + rwolke(m * 10.) + i.arg.w) - .55) * .55; s.glut += vec3(1., .88, .70) * rfaden(m, i.zeit, 3.) * .555;
}

void ruestung(inout Surf s, in SkinIn i) {
	int o = i.look - 64; o = o - (o / 32) * 32; vec2 q = floor(i.uv / 8. + .5), m = i.uv - q * 8.; int k = int(q.x + .5), art = int(q.y + .5); s.c = i.c.xyz; s.a = 1.; s.klar = 0.; s.fell = 0.; s.haut = 0.;
	if (o == 0) rblech(s, i, m, k, art); else if (o == 1) rleder(s, i, m, k, art); else if (o == 2) rstein(s, i, m, k, art); else if (o == 3) rholz(s, i, m, k, art); else if (o == 4) rhorn(s, i, m, k, art); else if (o == 5) rglas(s, i, m, k, art); else if (o == 6) rfeder(s, i, m, k, art); else if (o == 7) rmuschel(s, i, m, k, art);
	else if (o == 8) rhalm(s, i, m, k, art); else if (o == 9) rblatt(s, i, m, k, art); else if (o == 10) rglut(s, i, m, k, art); else if (o == 11) rgewebt(s, i, m, k, art); else if (o == 12) rschlacke(s, i, m, k, art); else if (o == 13) rstick(s, i, m, k, art); else if (o == 14) rfalter(s, i, m, k, art); else rflaum(s, i, m, k, art);
	float dunkel = 1. - smoothstep(.03, .16, max(s.c.x, max(s.c.y, s.c.z))), kante = 1. - abs(dot(s.n, normalize(i.v))); s.schimmer += vec3(.30, .36, .50) * dunkel * (.35 + kante) * (1. - s.fell); // dunkle Platten zeichnen sich im Streiflicht ab
	s.rau = clamp(s.rau, .05, 1.);
}

// ------------------------------------------------------------------ Bewegung in Ruhelage: 1 dreht um +X (c.w: Hoehe der Achse), 2 dreht um +Z (c.w: Ort der Achse auf X + .5), 3 schwebt (c.w: Takt), 4 weht (c.w: Ausschlag 0..1), 5 Fluegelschlag um die Rueckenmitte (c.w: Ausschlag)
vec3 rheben(vec3 p, vec3 n, vec4 c, int look, vec4 arg, float zeit) {
	int g = (look - 64) / 32; if (look < 64 || g == 0) return vec3(0.); float w = c.w;
	if (g == 1) { float a = zeit * .22 * 1., y = p.y, z = p.z - w * 2.55; return vec3(0., y * cos(a) - z * sin(a) - y, y * sin(a) + z * cos(a) - z); }
	if (g == 2) { float a = zeit * -.45, x = p.x - (w - .5), y = p.y; return vec3(x * cos(a) - y * sin(a) - x, x * sin(a) + y * cos(a) - y, 0.); }
	if (g == 3) return vec3(.25, .4, 1.) * vec3(sin(zeit * .9 + w * 17.), sin(zeit * .7 + w * 29.), sin(zeit * 1.3 + w * 40.)) * .007;
	if (g == 4) { float t = zeit * 1.6 + p.z * 5. + p.y * 3. + arg.w * 6.; return vec3(sin(t) * .022, sin(t * 1.37 + 1.) * .012, sin(t * .8) * .004) * w * w; }
	float a = (.10 + .10 * sin(zeit * .8 + arg.w * 6.)) * w; return vec3(-abs(p.y) * a, -p.y * a * a * .5, 0.);
}
#endif
#define SKIN_LIFT
vec3 lift(vec3 p, vec3 n, vec4 c, int look, vec4 arg, float zeit) { return p + rheben(p, n, c, look, arg, zeit); }
#ifndef HAUT_FOLGT
void look(inout Surf s, in SkinIn i) { if (i.look >= 64) ruestung(s, i); }
#endif
