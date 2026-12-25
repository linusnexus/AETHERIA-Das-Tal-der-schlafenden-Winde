// Schutz der Hueter, fuer alle gleich zu lesen: 0 Kuppel aus Eisplatten (arg.x Sekunden seit dem letzten Treffer, arg.yzw Richtung des Treffers), 1 Fessel vom Diener zum Hueter, 2 Platte, die beim Treffer aufleuchtet
// schau: 0 Ball, 1 Strip, 2 Plane 3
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
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return szKuppel(f);
    case 1: return szFessel(f);
    default: return szPlatte(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
