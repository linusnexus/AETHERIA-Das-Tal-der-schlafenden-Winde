// Baukasten: ein Satz fuer alle Hueter aus dem Baukasten. arg.y ist immer das Wesen (0 Glut 1 Frost 2 Sturm 3 Flut 4 Dorn 5 Sand 6 Kristall 7 Licht 8 Leere 9 Eisen 10 Schall 11 Stroh), c0 leuchtet, c1 ist der Leib.
// 0 Hieb (Bogen oder Klingenband), 1 Narbe (Einschlag am Boden), 2 Strahl, 3 Welle (laufender Wall), 4 Bahn (Stoss am Boden, arg.x halbe Breite in m), 5 Geschoss, 6 Ausbruch (Saeule), 7 Vorzeichen (arg.x wie weit), 8 Speichen (arg.x Zahl, arg.z halber Winkel), 9 Hauch (um den Kern)
// schau: 0 Arc 2, 1 Decal 2.2, 2 Beam .5, 3 Wall 1.2, 4 Decal 2.2, 5 Card 1, 6 Tube 1, 7 Decal 2.2, 8 Decal 2.2, 9 Card 1
#define BAUSTUFE(w) int(floor(w + .5))
// Das Muster des Wesens. q in Metern, x in Laufrichtung. Ergebnis: x wie viel Leib, y wie heiss, z wie sehr es deckt
vec3 wesen(int w, vec2 q, float T, float s) {
  vec2 z = wirbel(q * .55 + s * 7., T * 1.6);
  if (w == 0) { float n = wolke(vec3(q.x * .42 - T * 1.5, q.y * .8 - T * .5, s * 9. + T * .3)), b = faser(vec2(q.x * .10 - T * .5 + s * 3., q.y * .28 + z.y * .3)); float m = glatt(.30, .62, n * .75 + b * .35); return vec3(m, m * glatt(.40, .80, n * .6 + b * .55), .45); }
  if (w == 1) { float d = sprung(q * 1.1 + s * 9.), e = sprung(q * 3.3 + s * 5.), k = 1. - glatt(.02, .13, d); return vec3(.55 + .45 * k, klemm(k * .95 + (1. - glatt(.02, .10, e)) * .35), .85); }
  if (w == 2) { float t = floor(T * 15.), a = zacken(q.x * 1.1, s * 9. + t) * .9 + zacken(q.x * 3.7, s + t + 5.) * .30, b = zacken(q.x * 1.6 + 3., s * 5. + t + 9.) * 1.1; float l = max(schein(q.y - a, .055), max(schein(q.y - b - .25, .035) * .8, schein(q.y + b + .30, .03) * .7)), hof_ = schein(q.y - a, .30) * .35; float wind = glatt(.60, .84, faser(vec2(q.x * .07 - T * 1.3, q.y * .22 + s * 5.))); return vec3(klemm(wind * .7 + l), klemm(l + hof_ + wind * .22), .22 + .3 * wind); }
  if (w == 3) { float k = kaustik(q * .55 - vec2(T * .9, 0.), T * .7), b = faser(vec2(q.x * .09 - T * .45 + s, q.y * .22 + z.x * .3)); float schaum = glatt(.55, .80, b) + k * .7; return vec3(.62 + .38 * b, klemm(schaum * .75), .80); }
  if (w == 4) { float o = 0., dorn = 0.; for (int i = 0; i < 3; ++i) { float fi = float(i), y = sin(q.x * (1.3 + .5 * fi) + s * 20. + fi * 2.1) * (.32 + .16 * fi) + (fi - 1.) * .34, d = abs(q.y - y), f = fract(q.x * 1.5 + fi * .37 + s); o = max(o, glatt(.13, .07, d)); dorn = max(dorn, glatt(.03, -.01, d - .24 * (1. - f * 2.2)) * step(f, .45)); } return vec3(klemm(o + dorn), klemm(dorn * .75 + o * .18), .95); }
  if (w == 5) { float b = faser(vec2(q.x * .06 - T * .7 + s * 3., q.y * .16 + z.y * .2)), n = ballen(vec3(q * .5 - vec2(T * 1.3, 0.), s * 9.)); return vec3(glatt(.25, .7, b * .6 + n * .55), glatt(.70, .92, b) * .55, .75); }
  if (w == 6) { float d = sprung(q * .8 + s * 11.), k = 1. - glatt(.015, .075, d); vec2 g = floor(q * .8 + s * 11. + .5); float f = zufall(g); return vec3(.35 + .55 * f, klemm(k + glatt(.75, .95, f + .35 * sin(q.x * 3. + q.y * 2. - T * 5.)) * .55), .55); }
  if (w == 7) { vec3 f = faeden(vec2(q.x * .16, clamp(q.y, -1.2, 1.2)), 4, 1.6, .75, .06, -T * 4.); return vec3(klemm(f.x + f.y * .3), klemm(f.x * (.5 + .5 * f.z) + f.y * .25), .12); }
  if (w == 8) { float n = wolke(vec3(q * .55 + z * .5 - vec2(T * .5, 0.), s * 7. + T * .4)), k = schein(n - .52, .035); return vec3(glatt(.28, .55, n), k * .95, .97); }
  if (w == 9) { float b = faser(vec2(q.x * .045 - T * 1.4 + s * 3., q.y * .34)), f = glatt(.80, .93, b); return vec3(glatt(.35, .75, b) * .7, f, .45); }
  if (w == 10) { float r = sin(q.x * 6.5 - T * 26. + z.x * 1.4), l = glatt(.62, .96, r), g = sin(q.x * 1.3 - T * 9.); return vec3(l * .7, l * (.45 + .55 * g * g), .16); }
  float a = faser(vec2(q.x * .05 - T * .5 + s * 5., q.y * .30)), b = faser(vec2(q.x * .05 + q.y * .06 - T * .35 + s, q.y * .26 - q.x * .02 + 4.)); float h = max(glatt(.58, .74, a), glatt(.62, .78, b)); return vec3(h, h * glatt(.70, .9, max(a, b)) * .7, .85);
}
// maske 0..1, heiss: Kuehlung und Kante. Dunkler Grund, Leib, Licht
vec4 bk(FxIn f, vec2 q, float maske, float heiss) {
  int w = BAUSTUFE(f.arg.y); maske = klemm(maske) * f.c0.a; if (maske < .004) return vec4(0.); vec3 m = wesen(w, q, f.now, f.seed); vec3 n = f.form == F_DECAL || f.form == F_PLANE ? vec3(0., 0., 1.) : normalize(f.v + vec3(0., 0., .8));
  vec3 leib = w == 8 ? vec3(.010, .008, .016) : beschienen(f.wp, n, f.c1.rgb * (.55 + .75 * m.x)) + (w == 1 || w == 3 || w == 6 ? f.c0.rgb * .10 * m.x : vec3(0.));
  vec4 o = deckung(tusche(f.c0.rgb), maske * .42 * (.35 + .65 * m.z)); o = ueber(deckung(leib, maske * m.x * m.z), o); float g = klemm(m.y * (.35 + .65 * heiss)); return ueber(glut(f.c0.rgb, .30 + .65 * g, maske * g, f.glow * (.35 + .85 * heiss)), o);
}
vec4 bkHieb(FxIn f) {
  bool band = f.form == F_STRIP; float s = f.uv.x, y = f.uv.y * .5 + .5, w = band ? pow(klemm(s), .55) : pow(klemm(sin(FX_PI * pow(klemm(s), 1.25))), .60); if (w < .02) return vec4(0.); float v = (1. - y) / w; if (v > 1.35) return vec4(0.);
  float lang = max(f.mass.x, .8), breit = max(f.mass.y, .5), alt = band ? 1. - s : f.t, b = faser(vec2(s * lang * .07 - f.t * .2 + f.seed * 5., y * .20 + f.seed * 3.)), n = rausch(vec2(s * lang * .5, y * 2.4) + f.seed * 9.);
  float m = glatt(1.08, .25, v + .5 * (n - .5)) * glatt(alt * 1.4 - .34, alt * 1.4 + .16, b * .55 + n * .45 + (1. - v) * .18) * glatt(0., .08, s); float kante = hof(v - .045, .040) * step(-.02, v) * glatt(.05, .4, w) * pow(1. - alt, 1.4) * f.c0.a;
  vec4 o = bk(f, vec2(s * lang, (y - .5) * breit), m, (1. - alt) * (.35 + .65 * glatt(.9, .1, v))); float zug_ = glatt(.55, .85, b) * m * glatt(1., .2, v) * (1. - alt); o += licht(hitze(f.c0.rgb, .55), zug_ * f.glow * .30 * f.c0.a); return o + licht(hitze(f.c0.rgb, 1.), kante * f.glow * 1.25);
}
vec4 bkNarbe(FxIn f) { // strahlige Wunde: Muster in Polarkoordinaten, zackiger Rand, Mitte ausgebrannt
  vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x) / (2. * FX_PI) + .5, R = f.mass.x * .5, wu = wuchs(f, 3.2), za = rausch(vec2(cos(a * 2. * FX_PI), sin(a * 2. * FX_PI)) * 2.6 + f.seed * 9.); float rand_ = (.62 + .36 * za) * wu, m = glatt(rand_, rand_ - .20, r), aus = 1. - glatt(.55, 1., f.t), k = kalt(f, 1.5);
  vec3 ri = risse(p, wu, f.seed); vec4 o = deckung(vec3(.022, .018, .017), m * (.55 + .35 * glatt(.6, 0., r)) * aus * f.c0.a); FxIn g = f; g.c0.a *= aus; o = ueber(bk(g, vec2(r * R * 1.2 - f.age * 1.5, a * 2. * FX_PI * 1.6), m * glatt(.05, .30, r) * .9, k), o);
  o = ueber(glut(f.c0.rgb, .35 + .6 * k, ri.x * m * (.25 + .75 * k) * aus * f.c0.a, f.glow * (.2 + k)), o); return o + licht(f.c0.rgb, schein(r - wu * .8, .10) * k * f.glow * .35 * f.c0.a);
}
vec4 bkStrahl(FxIn f) {
  float s = f.uv.x, y = f.uv.y, lang = max(f.mass.x, 1.), breit = max(f.mass.y, .3); int w = BAUSTUFE(f.arg.y); float n = rausch(vec2(s * lang * .35 - f.now * 7., y * 1.5 + f.seed * 5.)), e = glatt(0., .04, s) * glatt(1., .97, s), h = 1. - .35 * n; float m = glatt(h, h - .45, abs(y)) * e, kern = schein(y - .10 * sin(s * lang * .9 - f.now * 21.), .20) * e;
  vec4 o = bk(f, vec2(s * lang - f.now * 16., y * breit * .5 * 1.3), m, .85); o += licht(hitze(f.c0.rgb, w == 8 ? .35 : 1.), kern * f.glow * (w == 8 ? .4 : 1.1) * f.c0.a); return o + licht(f.c0.rgb, schein(abs(y) - .72, .12) * e * n * f.glow * .8 * f.c0.a);
}
vec4 bkWelle(FxIn f) { // stehender Ring aus dem Stoff des Wesens: unten dicht, oben ausgerissen
  float u = f.uv.x * f.mass.x, y = f.uv.y; int w = BAUSTUFE(f.arg.y); float n = rausch(vec2(u * .42 + f.seed * 9., f.now * (w == 1 || w == 4 || w == 6 ? .1 : 1.6))), za = w == 1 || w == 6 || w == 4 || w == 9 ? 1. - abs(fract(u * .55 + f.seed) - .5) * 1.5 - .3 * zufall(floor(u * .55 + f.seed)) : .45 + .65 * n; float m = glatt(za, za - .18, y) * glatt(-.02, .06, y);
  vec4 o = bk(f, vec2(y * f.mass.y * 1.6 - f.now * 1.4, u), m, .35 + .65 * glatt(.8, .0, y)); o += licht(hitze(f.c0.rgb, .8), schein(y - za + .06, .05) * f.glow * .55 * f.c0.a * step(0., y)); return o + licht(f.c0.rgb, glatt(.30, 0., y) * m * f.glow * .40 * f.c0.a);
}
vec4 bkBahn(FxIn f) { // aufgerissene Bahn laengs x
  float R = f.mass.x * .5; vec2 p = f.uv * R; float hb = max(f.arg.x, .2), k = kalt(f, 2.2), aus = 1. - glatt(.5, 1., f.t), vorn = f.life > 1.01 || f.life > 0. ? mix(-R, R, hinaus(f.age * 5., 2.)) : R, n = rausch(p * .55 + f.seed * 9.); float y = abs(p.y) / hb, l = glatt(R, R * .9, abs(p.x)) * glatt(vorn + .3, vorn - .6, p.x); if (y > 1.6) return vec4(0.);
  float m = glatt(1.05, .55, y + (n - .5) * .7) * l, spalt = glatt(.26, .05, abs(p.y / hb + zacken(p.x * .7, f.seed) * .55)) * l; FxIn g = f; g.c0.a *= aus; vec4 o = bk(g, vec2(p.x - f.now * 2., p.y * 1.2), m * .85, k); o = ueber(deckung(vec3(.012, .010, .012), spalt * .85 * aus * f.c0.a), o); o = ueber(glut(f.c0.rgb, .4 + .6 * k, spalt * k * f.c0.a, f.glow * 1.1), o); return o + licht(hitze(f.c0.rgb, .7), schein(y - .85, .09) * l * k * f.glow * .6 * f.c0.a);
}
vec4 bkGeschoss(FxIn f) {
  vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x); int w = BAUSTUFE(f.arg.y); float za = w == 1 || w == 6 || w == 9 ? .52 + .16 * abs(fract(a / (2. * FX_PI) * 5. + f.now * .6) - .5) * 2. : .56 + .12 * rausch(vec2(a * 1.2, f.now * 5.)); float m = glatt(za, za - .16, r); vec4 o = bk(f, p * 1.8 + vec2(-f.now * 3., 0.), m, .8);
  o += licht(hitze(f.c0.rgb, .9), schein(r - za + .05, .07) * f.glow * .9 * f.c0.a); o += licht(hitze(f.c0.rgb, 1.), (w == 8 ? 0. : hof(r, .15)) * f.glow * .8 * f.c0.a * glatt(1., .6, r)); return o + licht(f.c0.rgb, pow(klemm(1. - r), 2.) * f.glow * .30 * f.c0.a);
}
vec4 bkAusbruch(FxIn f) { // schiesst aus dem Boden: Roehre oder Karte, x quer, y hoch
  vec2 p = f.form == F_TUBE || f.form == F_WALL ? vec2(sqrt(1. - pow(klemm(abs(dot(f.n, f.v))), 2.)), f.uv.y) : f.form == F_BEAM ? vec2(abs(f.uv.y), f.uv.x) : vec2(abs(f.uv.x), f.uv.y * .5 + .5); float h = f.form == F_BEAM ? f.mass.x : f.mass.y, um = f.form == F_TUBE ? f.uv.x * f.mass.x : f.uv.x * 2.; float hoch = hinaus(f.t * 2.2, 3.), n = rausch(vec2(um * .9 + f.seed * 5., p.y * h * .35 - f.now * 3.)); float oben = hoch * (1. - .4 * n), m = glatt(oben, oben - .25, p.y) * glatt(1., .55, p.x * (.55 + .6 * p.y) + .35 * n) * (1. - glatt(.45, 1., f.t + .25 * n));
  return bk(f, vec2(p.y * h - f.now * 9., f.uv.x * (f.form == F_TUBE ? f.mass.x : 2.)), m, 1. - f.t * .7) + licht(hitze(f.c0.rgb, .9), schein(p.x, .28) * m * f.glow * .55 * (1. - f.t) * f.c0.a);
}
vec4 bkVorzeichen(FxIn f) { // es sammelt sich: Faeden laufen zur Mitte, der Rand schliesst sich
  vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x) / (2. * FX_PI) + .5, k = klemm(f.arg.x), R = f.mass.x * .5; float m = glatt(1., .94, r), z = abs(fract(a * 11. + r * 1.6 - f.now * .5 + f.seed) - .5) * r; float strahl = strich(z, .012 + .03 * k) * glatt(.12, .35, r) * step(fract(-r * 1.2 - f.now * 1.6 + zufall(floor(a * 11. + r * 1.6 - f.now * .5 + f.seed))), .25 + .6 * k); float ring_ = schein(r - .93, .022) + schein(r - mix(.93, .10, k), .03) * 1.2;
  vec4 o = deckung(vec3(.015, .013, .018), m * (.16 + .42 * k * glatt(1., .1, r)) * f.c0.a); o = ueber(bk(f, vec2(r * R - f.now * 1.2, a * 20.), m * .55 * k * glatt(.0, .5, r), k), o); return ueber(glut(f.c0.rgb, .5 + .5 * k, klemm(strahl * .8 + ring_) * m * f.c0.a * (.45 + .55 * k), f.glow), o);
}
vec4 bkSpeichen(FxIn f) { // viele Bahnen aus einer Mitte
  vec2 p = f.uv; float R = f.mass.x * .5, r = length(p), N = max(f.arg.x, 1.), a = atan(p.y, p.x) / (2. * FX_PI) * N, i = floor(a + .5), d = (a - i) * 2. * FX_PI / N, hb = max(f.arg.z, .02), k = kalt(f, 2.4), aus = 1. - glatt(.5, 1., f.t); float vorn = hinaus(f.age * 3.2, 2.), n = rausch(p * R * .5 + f.seed * 9.), y = abs(d) / hb; if (y > 1.5) return vec4(0.); float l = glatt(1., .92, r) * glatt(vorn, vorn - .08, r) * glatt(.03, .10, r), m = glatt(1.05, .6, y + (n - .5) * .5) * l;
  vec2 q = vec2(r * R - f.now * 3., d * r * R * 1.2 + i * 7.); float spalt = glatt(.24, .04, abs(d * r * R / max(hb * r * R, .1) + zacken(r * R * .6, f.seed + i) * .6)) * l; FxIn g = f; g.c0.a *= aus; vec4 o = bk(g, q, m * .9, k); o = ueber(glut(f.c0.rgb, .4 + .6 * k, spalt * (.15 + k) * aus * f.c0.a, f.glow * 1.1), o); return o + licht(hitze(f.c0.rgb, .7), schein(y - .9, .07) * l * k * f.glow * .7 * f.c0.a);
}
vec4 bkHauch(FxIn f) { vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x) / (2. * FX_PI) + .5; float m = glatt(1., .25, r + .35 * (rausch(vec2(a * 6., r * 2. - f.now * .9)) - .5)) * glatt(.02, .25, r); return bk(f, vec2(r * f.mass.x * .6 - f.now * 1.3, a * 9.), m * .55, .5) + licht(f.c0.rgb, pow(klemm(1. - r), 3.) * f.glow * .35 * f.c0.a); }
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return bkHieb(f);
    case 1: return bkNarbe(f);
    case 2: return bkStrahl(f);
    case 3: return bkWelle(f);
    case 4: return bkBahn(f);
    case 5: return bkGeschoss(f);
    case 6: return bkAusbruch(f);
    case 7: return bkVorzeichen(f);
    case 8: return bkSpeichen(f);
    default: return bkHauch(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
