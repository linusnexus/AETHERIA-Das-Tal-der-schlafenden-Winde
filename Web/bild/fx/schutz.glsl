// Schutz der Hueter, fuer alle gleich zu lesen: 0 Kuppel aus Eisplatten (arg.x Sekunden seit dem letzten Treffer, arg.yzw Richtung des Treffers), 1 Fessel vom Diener zum Hueter, 2 Platte, die beim Treffer aufleuchtet
// 3 Schale nur nach vorn (arg.yzw Blick), 4 Panzerplatten, 5 atmende Haut, bei 3 bis 5 steht in arg.x zusaetzlich zehnmal die Zahl der Risse 0 bis 9, 6 Gitter aus Kraftlinien, 7 Bodenzeichen (arg.x Fuellung), 8 Pfeil zum Ruecken
// schau: 0 Ball, 1 Strip, 2 Plane 3, 3 Ball, 4 Ball, 5 Ball, 6 Ball, 7 Decal, 8 Decal
vec3 szPunkt(vec3 c) { return fract(sin(vec3(dot(c, vec3(127.1, 311.7, 74.7)), dot(c, vec3(269.5, 183.3, 246.1)), dot(c, vec3(113.5, 271.9, 124.6)))) * 43758.5453); }
vec3 szPlatten(vec3 q) { // Abstand zur Fuge, Kennung der Platte, Abstand zur Mitte
  vec3 z = floor(q), u = fract(q), mg = vec3(0.), mr = vec3(0.); float d = 9., nr = 0.; for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { vec3 g = vec3(float(i), float(j), float(k)), r = g + szPunkt(z + g) * .8 + .1 - u; float e = dot(r, r); if (e < d) { d = e; mr = r; mg = g; nr = zufall(dot(z + g, vec3(1., 57., 113.))); } }
  float e = 9.; for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { vec3 g = mg + vec3(float(i), float(j), float(k)), r = g + szPunkt(z + g) * .8 + .1 - u; if (dot(mr - r, mr - r) > .0001) e = min(e, dot(.5 * (mr + r), normalize(r - mr))); }
  return vec3(e, nr, sqrt(d));
}
vec4 szKuppel(FxIn f) {
  vec3 n = normalize(f.n); float a = f.now * .10; vec3 q = vec3(dreh(a) * n.xy, n.z); vec3 p = szPlatten(q * 3.1 + 7.); float seite = 1. - klemm(abs(dot(n, normalize(f.v)))), saum = pow(seite, 2.6), fuge = glatt(.055, .012, p.x), kante = glatt(.16, .02, p.x) - fuge;
  float atem = .5 + .5 * sin(f.now * 1.7 + p.y * 6.3), lauf = glatt(.12, .0, abs(fract(n.z * .5 + .5 - f.now * .22) - .5 + .06 * (rausch(q * 5.) - .5))); // ein heller Reif steigt auf
  float w = acos(clamp(dot(n, normalize(f.arg.yzw + vec3(0., 0., .0001))), -1., 1.)), h = f.arg.x, welle = exp(-h * 3.2) * (glatt(.22, .0, abs(w - h * 3.6)) + .8 * exp(-w * w * 7.) * exp(-h * 6.)); // vom Treffer laeuft eine Welle um die Kuppel
  float voll = f.c0.a; vec3 eis = f.c0.rgb; vec4 o = deckung(tusche(f.c1.rgb) * .55, klemm(fuge * .62 + saum * .45 + .05 + .10 * p.y) * voll);
  return o + licht(eis, (saum * 1.25 + kante * (.16 + .30 * atem) + fuge * lauf * 1.6 + lauf * .10 + welle * (.55 + 1.9 * (fuge + kante))) * voll * f.glow * .55);
}
vec4 szFessel(FxIn f) { // drei verdrehte Straehnen, Licht pumpt vom Diener zum Hueter. uv.x: Meter vom Diener an
  float x = f.uv.x, y = f.uv.y; if (abs(y) > 1.) return vec4(0.); float m = 0., t = 0.; for (int i = 0; i < 3; ++i) { float ph = float(i) * 2.094, s = sin(x * 5.2 - f.now * 5. + ph), c = cos(x * 5.2 - f.now * 5. + ph); float d = abs(y - s * .34); m = max(m, glatt(.16, .04, d) * (.6 + .4 * c)); t = max(t, glatt(.26, .12, d)); }
  float stoss = pow(.5 + .5 * sin(x * 3.2 - f.now * 9.), 8.); float k = exp(-y * y * 26.);
  return (deckung(tusche(f.c1.rgb) * .4, t * .75 * f.c0.a) + licht(f.c0.rgb, (m * (.8 + 2.4 * stoss) + k * (.25 + 1.2 * stoss)) * f.glow * f.c0.a));
}
vec4 szPlatte(FxIn f) { // aufspringende Eisplatte an der Stelle, die getroffen wurde
  float r = length(f.uv); vec3 p = szPlatten(vec3(f.uv * 2.6, f.seed * 9.)); float a = hinaus(f.t, 3.), bis = glatt(a + .05, a - .25, r + (p.y - .5) * .3), aus = 1. - glatt(.25, 1., f.t); float fuge = glatt(.10, .015, p.x);
  return (deckung(tusche(f.c1.rgb) * .5, fuge * bis * .6) + licht(f.c0.rgb, (fuge * 1.7 + .25 * step(.5, p.y) + exp(-r * r * 9.) * exp(-f.t * 7.) * 3.) * bis * f.glow)) * aus * glatt(1., .85, r);
}
float szRisse(vec3 n, float wie) { // Spruenge, die mit jedem Riss weiter wachsen
  vec3 p = szPlatten(n * 2.1 + 3. + .25 * rausch(n * 6.)); vec3 q = szPlatten(n * 5.3 + 1.7); return max(glatt(.045, .008, p.x) * step(p.y, wie * 1.15), .7 * glatt(.05, .01, q.x) * step(q.y, wie * .8 - .2));
}
vec4 szSchale(FxIn f) { // Schildwand: geschuppte Platten nach vorn, hinten offen
  vec3 n = normalize(f.n), b = normalize(f.arg.yzw + vec3(0., 0., .0001)); float wie = floor(f.arg.x / 10.) / 9., vorn = dot(n, b), rand = glatt(-.12, .10, vorn), kante = glatt(.10, .0, abs(vorn - .02)); vec3 q = normalize(cross(b, vec3(0., 0., 1.)) + vec3(.0001)); vec2 u = vec2(atan(dot(n, q), vorn) * 3.6, n.z * 5.5); u.x += .5 * mod(floor(u.y), 2.); vec2 z = fract(u) - vec2(.5, .0);
  float schuppe = length(z * vec2(1., .82)), saum = glatt(.10, .02, abs(schuppe - .62)), seite = pow(1. - klemm(abs(dot(n, normalize(f.v)))), 2.), riss = szRisse(n, wie), welle = exp(-mod(f.arg.x, 10.) * 4.) * .9; float a = f.c0.a * rand;
  return deckung(tusche(f.c1.rgb) * .6, klemm(saum * .7 + riss + .16 + .3 * glatt(.2, .7, schuppe)) * a) + licht(f.c0.rgb, (kante * 2.6 + saum * .35 + seite * .7 + welle * (saum + .3) + riss * 1.6 * (.6 + .4 * sin(f.now * 9.))) * a * f.glow * .6);
}
vec4 szPanzer(FxIn f) { // schwere Platten dicht am Leib, dunkel, die Fugen gluehen auf, sobald er zuschlaegt; jeder Riss bleibt
  vec3 n = normalize(f.n); float wie = floor(f.arg.x / 10.) / 9.; vec3 p = szPlatten(n * 2.3 + 11.); float seite = 1. - klemm(abs(dot(n, normalize(f.v)))), fuge = glatt(.07, .015, p.x), niete = glatt(.07, .03, abs(p.z - .02)) * .8, riss = szRisse(n, wie), schlag = pow(.5 + .5 * sin(f.now * 2.2 + n.z * 2.), 6.), welle = exp(-mod(f.arg.x, 10.) * 4.);
  return deckung(tusche(f.c1.rgb) * (.45 + .4 * p.y), klemm(.10 + .20 * p.y + fuge * .7 + seite * seite * .5) * f.c0.a) + licht(f.c0.rgb, (fuge * (.35 + .9 * schlag) + niete * .3 + seite * seite * seite * .8 + riss * 2.6 + welle * fuge * 2.) * f.c0.a * f.glow * .55);
}
vec4 szHaut(FxIn f) { // duenne Haut, die sich hebt und senkt, Wirbel laufen darueber
  vec3 n = normalize(f.n); float wie = floor(f.arg.x / 10.) / 9., seite = 1. - klemm(abs(dot(n, normalize(f.v)))), atem = .5 + .5 * sin(f.now * 2.6); vec3 q = n * 2.4 + vec3(0., 0., -f.now * .25); q += .6 * vec3(rausch(q + 3.), rausch(q + 9.), rausch(q + 17.)); float a = rausch(q * 1.7), band = glatt(.07, .0, abs(fract(a * 4. - f.now * .3) - .5)), riss = szRisse(n, wie), welle = exp(-mod(f.arg.x, 10.) * 3.5);
  return deckung(tusche(f.c1.rgb) * .5, klemm(band * .45 + seite * .25 + .05) * f.c0.a) + licht(f.c0.rgb, (pow(seite, 2.2) * (1. + .8 * atem) + band * .5 + riss * 2. + welle * .7) * f.c0.a * f.glow * .6);
}
vec4 szGitter(FxIn f) { // Kraftlinien von Pol zu Pol, die sich gegenlaeufig drehen
  vec3 n = normalize(f.n); float w = atan(n.y, n.x), h = n.z, seite = pow(1. - klemm(abs(dot(n, normalize(f.v)))), 2.); float l = 0.; for (int i = 0; i < 2; ++i) { float s = i == 0 ? 1. : -1., x = fract((w / 6.28318 + s * (h * .32 + f.now * .035)) * 9.) - .5; l = max(l, glatt(.075, .015, abs(x))); } float knoten = l * pow(.5 + .5 * sin(h * 18. - f.now * 5.), 8.), g = glatt(.03, .0, abs(fract(h * 2.5 + .25) - .5) - .012), welle = exp(-f.arg.x * 4.);
  return deckung(tusche(f.c1.rgb) * .5, klemm(l * .7 + g * .5) * f.c0.a) + licht(f.c0.rgb, (l * .55 + knoten * 2.4 + g * .6 + seite * .7 + welle * l * 2.) * f.c0.a * f.glow * .55);
}
vec4 szZeichen(FxIn f) { // Siegel am Boden: aeusserer Ring fuellt sich, Zeichen drehen sich darin
  float r = length(f.uv), w = atan(f.uv.y, f.uv.x), a = fract(w / 6.28318 + .25); if (r > 1.) return vec4(0.); float ring = glatt(.035, .012, abs(r - .90)), bahn = glatt(.06, .04, abs(r - .80)), voll = bahn * step(a, f.arg.x), innen = glatt(.025, .008, abs(r - .66)); vec2 q = dreh(f.now * .5) * f.uv; float stern = 9.; for (int i = 0; i < 3; ++i) { vec2 s = dreh(1.0472 * float(i)) * q; stern = min(stern, abs(abs(s.x) - .33)); } float linie = glatt(.022, .006, stern) * step(r, .66), z = rune(vec2(fract(a * 14. + f.now * .1) - .5, (r - .80) * 7.) * 1.1, floor(a * 14. + f.now * .1)) * (1. - voll) * step(abs(r - .8), .075);
  float k = ring + innen + linie + z; return deckung(vec3(.02, .06, .07), klemm(k + bahn * .55 + .28 * glatt(1., .3, r)) * f.c0.a) + licht(f.c0.rgb, (k * .75 + voll * 1.5 + f.arg.x * .5 * exp(-r * r * 4.)) * f.c0.a * f.glow * .6);
}
vec4 szPfeil(FxIn f) { // drei Winkel, die zum Leib hin laufen: hier hinein
  vec2 q = f.uv; float o = 0.; for (int i = 0; i < 3; ++i) { float x = fract(f.now * .7 + float(i) / 3.), p = mix(-.75, .55, x); float d = abs((q.x - p) + abs(q.y) * .8); o = max(o, glatt(.10, .04, d) * step(abs(q.y), .52) * sin(3.1416 * x)); } return deckung(vec3(.02, .06, .07), o * .8 * f.c0.a) + licht(f.c0.rgb, o * f.c0.a * f.glow * .8);
}
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return szKuppel(f);
    case 1: return szFessel(f);
    case 3: return szSchale(f);
    case 4: return szPanzer(f);
    case 5: return szHaut(f);
    case 6: return szGitter(f);
    case 7: return szZeichen(f);
    case 8: return szPfeil(f);
    default: return szPlatte(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
