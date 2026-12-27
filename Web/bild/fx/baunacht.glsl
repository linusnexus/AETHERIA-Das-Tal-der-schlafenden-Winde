// Nacht: eclipse, die schwarze Sonne. Alles ist ein Loch im Licht: schwarzer Kern, weisser Rand, davon weg die Straehnen einer Korona. c0 Licht, c1 Schwaerze
// 0 Neumondsichel (Bogen oder Band, arg.z Drehsinn), 1 Loch im Boden mit eingebranntem Strahlenkranz, 2 schwarzer Strahl, 3 Wand aus Schatten mit gluehender Kante, 4 Schattenbahn (arg.x halbe Breite), 5 kleine schwarze Sonne (Karte), 6 Protuberanzen steigen auf (Karte, Fuss unten), 7 der Mond schiebt sich vor die Sonne (arg.x wie weit), 8 Finsternisstrahlen (arg.x Zahl, arg.z halber Winkel), 9 Schattenhauch, 10 grosse schwarze Sonne (arg.x Zorn), 11 Diamantring
// schau: 0 Arc 3, 1 Decal 3, 2 Beam 1, 3 Wall 3, 4 Decal 4, 5 Card 1, 6 Card 2, 7 Decal 3, 8 Decal 5, 9 Card 1.5, 10 Card 3, 11 Plane 2
const vec3 NACHT = vec3(.0030, .0040, .0085);
float naNah(FxIn f) { return glatt(2.0, 6.5, length(uAuge - f.wp)); }
vec3 naHell(vec3 c, float k) { return mix(c, vec3(1.), k); }
// Korona um eine Scheibe vom Halbmesser R: lange Straehnen an wenigen Stellen, dazwischen kurze. weit: Laenge in Halbmessern
float naKorona(FxIn f, vec2 p, float R, float weit, float unruh) { float r = length(p), a = atan(p.y, p.x), x = max(r - R, 0.) / R, u = a / (2. * FX_PI); vec2 e = p / max(r, 1e-3);
  float l = .26 + .70 * pow(.5 + .5 * sin(a * 2. + f.seed * 20. + .15 * sin(f.now * .7)), 5.) + .75 * pow(rausch(vec3(e * 1.7 + f.seed * 9., f.now * unruh)), 2.6), s = faser(vec2(r / max(R, .01) * .16 - f.now * .05, u * 3. + f.seed)), s2 = faser(vec2(r / max(R, .01) * .07 - f.now * .03, u * 2. - f.seed));
  return exp(-x * 2.6 / max(weit * l, .02)) * (.16 + .80 * s + .55 * s2) * step(R, r); }
vec4 naSonne(FxIn f, vec2 p, float R, float weit, float kraft, float da) { float r = length(p), k = naKorona(f, p, R, weit, .22) * kraft, w = f.seed * 6.28 + 2.2 + .12 * f.now; vec4 o = glimmen(naHell(f.c0.rgb, .35), k * da, f.glow); o = ueber(deckung(NACHT, flaeche(R - r) * da), o); o += licht(f.c0.rgb, exp(-max(r - R, 0.) / R * 1.6) * step(R, r) * .22 * kraft * da * f.glow); o += licht(vec3(1.), schein(r - R, .030 * R + .004) * (.7 + .5 * kraft) * da * f.glow); return o + licht(vec3(1.), hof(length(p - R * vec2(cos(w), sin(w))), .055 * R) * .8 * kraft * da * f.glow); }
vec4 naSichel(FxIn f) {
  bool band = f.form == F_STRIP; float s = f.arg.z < 0. && !band ? 1. - f.uv.x : f.uv.x, y = f.uv.y * .5 + .5, alt = band ? 1. - s : f.t, w = band ? pow(klemm(s), .5) : pow(klemm(sin(FX_PI * pow(klemm(s), 1.15))), .65); if (w < .03) return vec4(0.);
  float v = (1. - y) / w, b = borsten(f.uv, f.mass, f.seed), da = f.c0.a * (1. - glatt(.50, 1., alt + (b - .5) * .35)), m = glatt(0., .012, v) * glatt(1.02, .60, v + b * .36) * da; float z = faser(vec2(v * .35 + f.now * .25 + f.seed, s * max(f.mass.x, 1.) * .06));
  vec4 o = deckung(NACHT * (.6 + 3. * b), m * .97); o = ueber(glimmen(naHell(f.c0.rgb, .3), exp(-v * mix(8., 4., z)) * (.25 + 1.1 * z) * da * (1. - alt * .7) * step(0., v), f.glow), o); o = ueber(vec4(vec3(1.) * f.glow, 1.) * (strich(v - .028, .020) * da * klemm(1.3 - alt * 1.4)), o);
  return (o + licht(f.c0.rgb, schein(v - .86 + .30 * b, .05) * da * .55 * f.glow)) * naNah(f);
}
vec4 naLoch(FxIn f) {
  vec2 p = f.uv; float r = length(p), R = f.mass.x * .5, u = atan(p.y, p.x) / (2. * FX_PI), wu = wuchs(f, 6.), aus = (f.life > 0. ? 1. - glatt(.72, 1., f.t) : 1.) * f.c0.a, k = kalt(f, .8), n = rausch(p * R * .6 + f.seed * 9.); if (r > 1.) return vec4(0.);
  float s = faser(vec2(r * .22 + f.seed, u * 4. + f.seed)), sp = pow(rausch(p / max(r, .01) * 2.2 + f.seed * 5.), 1.6), L = (.50 + .48 * sp) * wu, loch = .36 * wu + (n - .5) * .035; float brand = glatt(L, L * .55, r + (1. - s) * .20) * aus;
  vec4 o = deckung(vec3(.016, .016, .020) * (.4 + n), brand * .88); o = ueber(glimmen(naHell(f.c0.rgb, .2), exp(-max(r - loch, 0.) * 6.) * (.15 + s) * brand * k * 1.1, f.glow), o); o = ueber(deckung(NACHT, flaeche(loch - r) * aus), o);
  float st = strich(abs(fract(u * 24. + .5) - .5) / 24. * 6.2832 * r, .006) * glatt(L * 1.02, L * .9, r) * step(loch, r); o += licht(f.c0.rgb, st * aus * (.10 + .8 * k) * f.glow); return o + licht(vec3(1.), schein(r - loch, .016) * (.30 + 1.2 * k) * aus * f.glow) + licht(f.c0.rgb, schein(r - wu, .05) * k * k * f.glow * .6 * f.c0.a);
}
vec4 naStrahl(FxIn f) {
  float s = f.uv.x, x = s * f.mass.x, y = f.uv.y, e = glatt(0., .015, s) * glatt(1., .985, s) * f.c0.a, q = f.seed * 9.; float w = .34 + .035 * sin(x * 1.1 - f.now * 17.) + .10 * (faser(vec2(x * .035 - f.now * .9, .3 + q)) - .5), d = abs(y) - w; float h = exp(-max(d, 0.) * 5.5) * (.12 + 1.05 * faser(vec2(x * .05 - f.now * 1.3, y * .30 + q))) * step(0., d) * glatt(1., .70, abs(y));
  vec4 o = glimmen(naHell(f.c0.rgb, .3), h * e, f.glow); float ad = strich(rausch(vec2(x * .5 - f.now * 9., y * 2.2 + q)) - .5, .02); o = ueber(deckung(NACHT, flaeche(-d) * e), o); o += licht(f.c0.rgb, ad * glatt(0., -.2, d) * e * .30 * f.glow); return (o + licht(vec3(1.), schein(d, .045) * e * 1.2 * f.glow)) * naNah(f);
}
vec4 naWand(FxIn f) {
  float N = floor(max(f.mass.x * .16, 6.)), u = f.uv.x * N, y = f.uv.y; vec2 e = vec2(cos(f.uv.x * 6.2832), sin(f.uv.x * 6.2832)) * N * .16; float a = rausch(vec3(e * 1.6, f.now * .55 - y * .3)), b = rausch(vec3(e * 5.5 + 4., f.now * 1.1 - y * .9)), h = .22 + .55 * a + .26 * b, m = glatt(h, h - .12, y) * f.c0.a, s = faser(vec2(y * .16 - f.now * .30, fract(f.uv.x) * N));
  vec4 o = deckung(NACHT * (.6 + 4. * s), m * (.94 - .25 * y)); o = ueber(glimmen(naHell(f.c0.rgb, .3), (schein(y - h + .05, .055) * (.5 + .8 * s) + exp(-(h - y) * 9.) * s * .5) * m, f.glow), o); return (o + licht(f.c0.rgb, (schein(y, .05) * .9 + schein(y - h, .12) * .18) * f.c0.a * f.glow)) * naNah(f);
}
vec4 naBahn_(FxIn f, float x, float y, float hb, float vorn, float saat) { float n = rausch(vec2(x, y) * .7 + saat), aus = (1. - glatt(.74, 1., f.t)) * f.c0.a, l = glatt(vorn, vorn - .35, x) * step(0., x) * aus, k = kalt(f, 1.), ay = abs(y); if (ay > hb * 2.4 + .3) return vec4(0.); float w = hb * (.62 + .55 * (n - .5)) * (.75 + .25 * sin(x * .8 + saat)), d = ay - w, s = faser(vec2(ay * .10 - f.now * .02, x * .06 + saat)); vec4 o = deckung(vec3(.016, .016, .020) * (.5 + n), glatt(hb * 2.2, hb * .4, ay + (1. - s) * hb) * l * .8); o = ueber(glimmen(naHell(f.c0.rgb, .25), exp(-max(d, 0.) / hb * 2.6) * (.12 + s) * k * l * step(0., d), f.glow), o); o = ueber(deckung(NACHT, flaeche(-d) * l), o); return o + licht(vec3(1.), schein(d, .06 + .03 * hb) * l * (.25 + k) * f.glow); }
vec4 naBahn(FxIn f) { float R = f.mass.x * .5; vec2 p = f.uv * R; return naBahn_(f, p.x + R, p.y, max(f.arg.x, .2), f.life > 0. ? 2. * R * hinaus(f.age * 5., 2.) : 2. * R, f.seed * 9.); }
vec4 naSpeichen(FxIn f) { vec2 p = f.uv; float R = f.mass.x * .5, r = length(p), N = max(f.arg.x, 1.), a = atan(p.y, p.x) / (2. * FX_PI) * N, i = floor(a + .5), x = r * R; if (r > 1.) return vec4(0.); return naBahn_(f, x, (a - i) * 2. * FX_PI / N * x, max(f.arg.z * min(x, 9.) * .95, .25), R * (f.life > 0. ? hinaus(f.age * 3.2, 2.) : 1.), i * 3.7 + f.seed * 9.); }
vec4 naBogen(FxIn f) { // Protuberanzen: Boegen aus Licht, die aufsteigen und reissen, dazwischen schwarze Zungen
  float st = f.arg.x > 0. ? f.arg.x : 1., T = f.t, H = 2. * st; vec2 p = vec2(f.uv.x, (f.uv.y * .5 + .5) * H); float auf = hinaus(T * 4., 2.6); vec4 o = vec4(0.); for (int i = 0; i < 6; ++i) { float fi = float(i), h = zufall(fi + floor(f.seed * 200.)), an = glatt(h * .22, h * .22 + .12, T) * (1. - glatt(.50 + .3 * h, .85 + .15 * h, T)), hh = H * (.30 + .58 * h) * auf * (1. - .08 * abs(fi - 2.5)), br = .13 + .20 * zufall(fi + 40.), mx = (fi - 2.5) * .16; vec2 q = vec2((p.x - mx) / br, p.y / max(hh, .05)); q.x += .22 * (rausch(vec2(p.y * 1.8 - f.now * .9, fi * 3.)) - .5) * q.y; float d = length(q) - 1.; float s = faser(vec2(atan(q.y, q.x) * .22 - f.now * .22, d * .6 + fi * .3)); o = ueber(deckung(NACHT, glatt(.02, -.25, d) * an * .72), o); o = ueber(glimmen(naHell(f.c0.rgb, .3), (exp(-abs(d) * 11.) * (.35 + s) + strich(d, .02)) * an * step(0., p.y), f.glow), o); }
  return (o + licht(f.c0.rgb, exp(-length(p * vec2(1.5, 1.)) * 2.6) * glatt(0., .12, p.y) * (1. - T) * f.glow * .7)) * f.c0.a * glatt(1., .86, abs(f.uv.x)) * glatt(1., .86, f.uv.y) * naNah(f);
}
vec4 naKontakt(FxIn f) { // der Mond schiebt sich vor die Sonne
  float k = klemm(f.arg.x), r = length(f.uv), R = .56, voll = glatt(.86, 1., k); if (r > 1.) return vec4(0.); vec2 mo = f.uv - vec2(-.83, .83) * (1. - k) * 1.05; float son = flaeche(R - r), mond = flaeche(R * 1.02 - length(mo)), n = rausch(f.uv * 5. + f.seed * 7.), u = atan(f.uv.y, f.uv.x) / 6.2832; vec4 o = deckung(NACHT * 2., glatt(1., .75, r) * (.35 + .35 * k) * f.c0.a);
  o = ueber(glimmen(naHell(f.c0.rgb, .3), naKorona(f, f.uv, R, .55 + .7 * k, .4) * (.25 + .95 * k) * glatt(1., .86, r) * f.c0.a, f.glow), o); o = ueber(glut(naHell(f.c0.rgb, .25), .55 + .4 * n, son * f.c0.a * (.55 + .2 * n), f.glow * .8), o); o = ueber(deckung(NACHT, mond * son * f.c0.a), o); o += licht(vec3(1.), (schein(length(mo) - R * 1.02, .014) * son * .9 + schein(r - R, .014) * (.4 + voll)) * f.c0.a * f.glow);
  float st = strich(abs(fract(u * 36. + .5) - .5) / 36. * 6.2832 * r, .004) * puls(.90, .92, .96, .98, r); return o + licht(f.c0.rgb, (st + strich(r - .975, .006)) * f.c0.a * f.glow * .7);
}
vec4 naHauch(FxIn f) { vec2 p = f.uv; float r = length(p), n = wolke(vec3(p * 1.5 + f.seed * 9., f.now * .16 + f.seed * 5.)), h = .30 + .5 * r + .25 * f.t, m = glatt(h, h + .20, n) * glatt(1., .6, r) * f.c0.a * (f.life > 0. ? puls(0., .2, .5, 1., f.t) : 1.); return (deckung(NACHT * 1.5, m * .72) + licht(f.c0.rgb, schein(n - h - .05, .035) * m * .55 * f.glow)) * naNah(f); }
vec4 naRing(FxIn f) { // Diamantring: ein Reif, an einer Stelle bricht die Sonne durch
  float r = length(f.uv), al = f.c0.a * (f.life > 0. ? puls(0., .06, .3, 1., f.t) : 1.), R = .74; vec2 q = f.uv - R * vec2(.70, .71); vec4 o = licht(vec3(1.), (schein(r - R, .018) + schein(r - R, .07) * .22) * al * f.glow) + licht(naHell(f.c0.rgb, .5), (hof(length(q), .07) * 1.6 + glatt(.012, 0., min(abs(q.x), abs(q.y))) * exp(-length(q) * 7.)) * al * f.glow); return o * glatt(1., .9, r); }
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return naSichel(f);
    case 1: return naLoch(f);
    case 2: return naStrahl(f);
    case 3: return naWand(f);
    case 4: return naBahn(f);
    case 5: return naSonne(f, f.uv, .36, .85, 1.1, f.c0.a) * glatt(1., .8, length(f.uv)) * naNah(f);
    case 6: return naBogen(f);
    case 7: return naKontakt(f);
    case 8: return naSpeichen(f);
    case 9: return naHauch(f);
    case 10: return naSonne(f, f.uv, .40, .75 + .75 * f.arg.x, .75 + .6 * f.arg.x, f.c0.a) * glatt(1., .72, length(f.uv)) * naNah(f);
    default: return naRing(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
