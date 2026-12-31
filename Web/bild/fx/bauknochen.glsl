// Knochen: der Rippenmeister. Nichts leuchtet von selbst, es staubt, splittert und waechst: Elfenbein, Moosstaub, dunkle Risse. c0 Licht (warm, fast weiss), c1 Bein
// 0 Hobelspan (Bogen oder Band, arg.z Drehsinn), 1 Einschlag mit Splittern und Rissen, 2 Reisslinie (Strahl), 3 Reihe aus Rippen, die im Kreis nach aussen waechst (Wand), 4 Saegeschnitt (arg.x halbe Breite), 5 Knochennagel mit Staubfahne (Karte), 6 Splitterfontaene (Karte, Fuss unten), 7 Kaefig schliesst sich von oben gesehen (arg.x wie weit), 8 Saegeschnitte im Kreis (arg.x Zahl, arg.z halber Winkel), 9 Staubschleier, 10 Messkreis mit Teilstrichen
// schau: 0 Arc 3, 1 Decal 3, 2 Beam 1, 3 Wall 3, 4 Decal 4, 5 Card 1, 6 Card 2, 7 Decal 3, 8 Decal 5, 9 Card 1.5, 10 Decal 3
float knNah(FxIn f) { return glatt(2.2, 7.0, length(uAuge - f.wp)); }
vec3 knBein(FxIn f, float x) { return mix(vec3(.20, .135, .075), mix(f.c1.rgb, vec3(.86, .79, .62), .55), klemm(x)); }
vec3 knStaub(float x) { return mix(vec3(.17, .15, .10), vec3(.60, .54, .40), klemm(x)); }
float knSplitter(vec2 q, float dicht, out float hell) { // lange kantige Splitter in allen Lagen
  vec2 i = floor(q), p = fract(q) - .5 - (zufall2(i) - .5) * .4; p = dreh(zufall(i + 7.) * 6.28) * p; float b = .11 * (1. - klemm(abs(p.x) * 2.6)), d = abs(p.y) - b; hell = .35 + .5 * zufall(i + 3.) + .35 * step(0., p.y); return glatt(.02, -.01, d) * step(1. - dicht, zufall(i + 19.));
}
float knRippe(vec2 p, float H, float dick, out float rund) { // gebogene Rippe, Fuss bei 0, Spitze bei H, neigt sich nach +x
  float t = klemm(p.y / H), mit = .42 * H * t * t - .06 * H * sin(t * 6.28), b = dick * (1. - .72 * t) * (1. + .25 * schein(t, .12)), d = abs(p.x - mit) - b; rund = klemm(1. - abs(p.x - mit) / max(b, 1e-3)); return glatt(.018, -.004, d) * step(-.02, p.y) * glatt(H, H - .03, p.y);
}
vec4 knSpan(FxIn f) { // die Schneide reisst einen breiten Span aus der Luft: helle Kante, dahinter Fasern, Splitter fliegen nach aussen
  bool band = f.form == F_STRIP; float s = f.arg.z < 0. && !band ? 1. - f.uv.x : f.uv.x, y = f.uv.y * .5 + .5, lang = max(f.mass.x, .8), breit = max(f.mass.y, .5), alt = band ? 1. - s : f.t, w = band ? pow(klemm(s), .55) : pow(klemm(sin(FX_PI * pow(klemm(s), 1.1))), .7); if (w < .03) return vec4(0.);
  float v = (1. - y - .03) / w, da = f.c0.a * (1. - glatt(.50, 1., alt)), fa = faser(vec2(s * lang * .16 + f.seed, y * breit * .50)), riss = glatt(alt * 1.2 - .30, alt * 1.2, fa + .45 * (1. - v)), m = glatt(0., .02, v) * glatt(1.05, .35, v + .35 * (fa - .5)) * riss; vec4 o = deckung(beschienen(f.wp, vec3(0., .2, 1.), knStaub(.35 + .7 * fa)), m * .62 * da);
  float h, k = knSplitter(vec2(s * lang * 2.2 - f.now * 3., y * breit * 2.2 - alt * 1.5), .55 * glatt(1.1, .2, v + alt), h); o = ueber(deckung(beschienen(f.wp, vec3(.3, .2, .9), knBein(f, h)), k * da * glatt(-.15, .05, v)), o); o = ueber(deckung(knBein(f, 1.1), glatt(-.005, .01, v) * glatt(.09, .04, v) * w * da), o);
  return (o + licht(f.c0.rgb, (strich(v - .02, .02) * .8 + hof(v, .12) * step(v, 0.) * .14) * w * (1. - alt) * f.glow * da)) * knNah(f);
}
vec4 knEinschlag(FxIn f) {
  vec2 p = f.uv; float r = length(p), R = f.mass.x * .5, a = atan(p.y, p.x), wu = wuchs(f, 6.), aus = f.life > 0. ? 1. - glatt(.66, 1., f.t) : 1.; if (r > 1.) return vec4(0.); float n = rausch(p * R * .7 + f.seed * 9.), k = kalt(f, 1.), N = 11., ia = floor((a / (2. * FX_PI) + .5) * N), fa = fract((a / (2. * FX_PI) + .5) * N) - .5, lang = (.45 + .5 * zufall(ia + floor(f.seed * 90.))) * wu, br = .05 + .03 * (n - .5), zick = .16 * sin(r * R * 4. + ia * 3.), ri = glatt(br / max(r, .12), .0, abs(fa + zick * r)) * glatt(lang, lang - .15, r);
  vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), knStaub(.25 + .7 * n)), glatt(.85 * wu, .15, r + .35 * (n - .5)) * .60 * aus * f.c0.a); o = ueber(deckung(vec3(.022, .016, .010), klemm(ri * 1.4 + glatt(.20 * wu, .05, r)) * .92 * aus * f.c0.a), o); float h, s1 = knSplitter(p * R * 1.25 + f.seed * 30., .60 * glatt(.95 * wu, .25, r), h); o = ueber(deckung(vec3(.03, .02, .012), knSplitter(p * R * 1.25 + f.seed * 30. - vec2(.06), .60 * glatt(.95 * wu, .25, r), h) * .5 * aus * f.c0.a), o); s1 = knSplitter(p * R * 1.25 + f.seed * 30., .60 * glatt(.95 * wu, .25, r), h); o = ueber(deckung(beschienen(f.wp, vec3(.25, .2, 1.), knBein(f, h)), s1 * aus * f.c0.a), o);
  return o + licht(f.c0.rgb, ri * k * f.glow * .55 * aus * f.c0.a);
}
vec4 knLinie(FxIn f) { // Reisslinie: ein Schnitt quer durch die Luft, dahinter klappt Staub auf
  float s = f.uv.x, x = s * f.mass.x, y = f.uv.y, e = glatt(0., .02, s) * glatt(1., .94, s) * f.c0.a, fa = faser(vec2(x * .10 - f.now * 2., y * .5 + f.seed)), w = .55 * (.35 + .65 * f.t), m = glatt(w, w * .3, abs(y) + .25 * (fa - .5)) * e; vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), knStaub(.4 + .6 * fa)), m * .55); float h, k = knSplitter(vec2(x * 1.6 - f.now * 9., y * 2.4), .5, h); o = ueber(deckung(beschienen(f.wp, vec3(.2, .2, 1.), knBein(f, h)), k * glatt(.9, .3, abs(y)) * e), o); o = ueber(deckung(knBein(f, 1.2), strich(y, .05) * e), o); return (o + licht(f.c0.rgb, schein(y, .10) * f.glow * .7 * e)) * knNah(f);
}
vec4 knReihe(FxIn f) { // Rippe neben Rippe waechst aus dem Boden, faellt dahinter wieder zusammen
  float N = 46., u = f.uv.x * N, y = f.uv.y; vec4 o = vec4(0.); float n = rausch(vec2(u * .35, f.now * .7)); for (int j = 0; j < 2; ++j) { float x = u + float(j) * .5, i = floor(x), h = zufall(i + float(j) * 77. + floor(f.seed * 50.)), rund, H = (.62 + .34 * h) * (j == 0 ? .86 : 1.), dir = zufall(i + 9.) < .5 ? -1. : 1., m = knRippe(vec2((fract(x) - .5 - (h - .5) * .3) * dir * .55, y), H, .085, rund); vec3 c = knBein(f, .30 + .55 * rund + .25 * rausch(vec2(x * 6., y * 14.)) - .35 * glatt(.25, 0., y)) * (j == 0 ? .62 : 1.); o = ueber(deckung(beschienen(f.wp, normalize(f.n + f.tx * (rund - .5)), c), m * f.c0.a), o); }
  float st = glatt(.42 + .3 * n, .02, y); o = ueber(deckung(beschienen(f.wp, f.n, knStaub(.3 + .7 * n)), st * .75 * f.c0.a), o); return (o + licht(f.c0.rgb, schein(y, .10) * .30 * f.glow * f.c0.a)) * knNah(f);
}
vec4 knSchnitt_(FxIn f, float x, float y, float hb, float vorn, float saat) { // Saegeschnitt: dunkle Kerbe, Zahnspuren quer, Knochenmehl an beiden Seiten
  float n = rausch(vec2(x, y) * .9 + saat), k = kalt(f, 1.1), aus = 1. - glatt(.70, 1., f.t), l = glatt(vorn, vorn - .4, x) * aus * f.c0.a, v = abs(y) / hb; if (v > 2.2) return vec4(0.); float zahn = abs(fract(x * 1.6 + sign(y) * .25) - .5) * 2., kerbe = glatt(.42 + .22 * zahn, .30 + .22 * zahn, v), mehl = glatt(2.0, .5, v + .7 * (n - .5)); vec4 o = deckung(beschienen(f.wp, vec3(0., sign(y) * .4, 1.), knStaub(.55 + .6 * n)), mehl * .75 * l); o = ueber(deckung(vec3(.018, .012, .008), kerbe * l), o); float h, s = knSplitter(vec2(x, y) * 1.7 + saat, .40 * glatt(2., .8, v), h); o = ueber(deckung(beschienen(f.wp, vec3(.2, .2, 1.), knBein(f, h)), s * l * step(.5, v)), o); return o + licht(f.c0.rgb, glatt(.30, .05, v) * k * f.glow * .55 * l);
}
vec4 knSchnitt(FxIn f) { float R = f.mass.x * .5; vec2 p = f.uv * R; return knSchnitt_(f, p.x + R, p.y, max(f.arg.x, .2), f.life > 0. ? 2. * R * hinaus(f.age * 4., 2.) : 2. * R, f.seed * 9.); }
vec4 knKreis(FxIn f) { vec2 p = f.uv; float R = f.mass.x * .5, r = length(p), N = max(f.arg.x, 1.), a = atan(p.y, p.x) / (2. * FX_PI) * N, i = floor(a + .5), x = r * R; if (r > 1.) return vec4(0.); return knSchnitt_(f, x, (a - i) * 2. * FX_PI / N * x, max(f.arg.z * min(x, 7.) * .7, .2), R * (f.life > 0. ? hinaus(f.age * 3., 2.) : 1.), i * 3.7 + f.seed * 9.); }
vec4 knNagel(FxIn f) { // Knochennagel, Spitze unten, darueber die Fahne
  vec2 p = f.uv; float fa = faser(vec2(p.y * .22 + f.now * 1.7, p.x * .5 + f.seed)), t = klemm((p.y + .1) / 1.1), fw = glatt(.10 + .30 * t, .02, abs(p.x) + .16 * (fa - .5)) * step(-.1, p.y) * (1. - t); vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), knStaub(.4 + .6 * fa)), fw * .75); float y = p.y + .85, b = .17 * pow(klemm(y / 1.05), .8) * step(y, 1.05) + .10 * glatt(.10, .0, abs(y - 1.0)), m = glatt(.012, -.012, abs(p.x) - b) * step(0., y) * step(y, 1.12), rund = 1. - abs(p.x) / max(b, .01); o = ueber(deckung(beschienen(f.wp, normalize(vec3(p.x * 4., 0., .6)), knBein(f, .35 + .6 * rund + .3 * (rausch(p * vec2(9., 3.)) - .5))), m), o); return (o + licht(f.c0.rgb, (hof(max(length(p * vec2(1.6, 1.)) - .3, 0.), .3) * .10 * glatt(1., .7, length(p)) + schein(length(p - vec2(0., -.80)), .10) * .8) * f.glow)) * f.c0.a;
}
vec4 knFontaene(FxIn f) { // Staub schiesst hoch, darin drei Rippen, die wachsen, und Splitter im Wurf
  float st = f.arg.x > 0. ? f.arg.x : 1., T = f.t; vec2 p = vec2(f.uv.x, (f.uv.y * .5 + .5) * 2. * st); float H = 2. * st, auf = hinaus(T * 5., 2.6), ab = glatt(.62, 1., T), top = H * .85 * auf, y = p.y / max(top, .05), n = rausch(vec2(p.x * 2. + f.seed * 5., p.y * 1.3 - f.now * 2.)), b = .22 + .34 * y, m = glatt(b, b * .4, abs(p.x) + .30 * (n - .5)) * glatt(1.05, .55, y + .4 * (n - .5)) * (1. - ab); vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), knStaub(.30 + .65 * n)), m * .60);
  for (int i = 0; i < 3; ++i) { float fi = float(i) - 1., rund, h = H * (.80 - .22 * abs(fi)) * auf * (1. - ab); float dir = fi < 0. ? 1. : -1.; float r = h > .05 ? knRippe(vec2((p.x - fi * .42) * dir, p.y), h, .085, rund) : 0.; o = ueber(deckung(beschienen(f.wp, normalize(vec3((rund - .5) * dir, 0., .7)), knBein(f, .25 + .7 * rund - .3 * glatt(.3, 0., p.y))), r), o); }
  for (int i = 0; i < 9; ++i) { float fi = float(i) + floor(f.seed * 200.), h1 = zufall(fi + .3), h2 = zufall(fi + 50.7), vx = (h1 - .5) * 1.9, t = T * 1.4 * (.7 + .5 * h2), yy = H * (.45 + .5 * h2) * 4. * t * (1. - t); vec2 q = dreh(f.now * (5. + 9. * h1) + fi) * (p - vec2(vx * t, yy)); o = ueber(deckung(beschienen(f.wp, vec3(.2, .2, .9), knBein(f, .4 + .6 * h2)), glatt(.012, -.01, abs(q.y) - .035 * (1. - klemm(abs(q.x) * 7.))) * step(t, 1.)), o); }
  o = ueber(deckung(beschienen(f.wp, vec3(0., 0., 1.), knStaub(.5 + .5 * n)), glatt(.38, .02, p.y + .3 * (n - .5)) * glatt(.95, .4, abs(p.x)) * .7 * (1. - ab)), o); return (o + licht(f.c0.rgb, exp(-length(p * vec2(1.3, 1.)) * 2.4) * (1. - T) * f.glow * .35 * glatt(1., .6, abs(p.x)))) * f.c0.a * knNah(f);
}
vec4 knKaefig(FxIn f) { // von oben: Rippen wachsen vom Rand zur Mitte, Staub zieht mit
  vec2 p = f.uv; float r = length(p), k = klemm(f.arg.x), R = f.mass.x * .5; if (r > 1.) return vec4(0.); float N = 14., a = atan(p.y, p.x) / (2. * FX_PI) * N + .6 * (1. - r) * k, i = floor(a), fa = fract(a) - .5, h = zufall(i + 3.), bis = 1. - (.35 + .60 * h) * k, b = .33 * glatt(bis - .02, 1., r) + .06, m = glatt(b, b - .08, abs(fa)) * glatt(bis - .02, bis + .01, r), n = rausch(p * R * .8 + f.seed); vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), knStaub(.3 + .6 * n)), glatt(1., .8, r) * (.12 + .30 * k) * (.5 + n) * f.c0.a); o = ueber(deckung(vec3(.02, .015, .01), glatt(b + .12, b, abs(fa)) * glatt(bis - .05, bis, r) * .6 * f.c0.a), o); o = ueber(deckung(beschienen(f.wp, normalize(vec3(fa * 2., 0., .8)), knBein(f, .35 + .6 * (1. - abs(fa) / b) + .2 * (n - .5))), m * f.c0.a), o); float te = strich(r - .97, .02) + strich(fract(a * 3.) - .5, .10) * glatt(.92, .94, r); return o + licht(f.c0.rgb, (te * .7 + schein(r - bis, .03) * .3 * k) * f.glow * f.c0.a);
}
vec4 knMass(FxIn f) { // Messkreis: Teilstriche, Zirkelstich in der Mitte, zwei Schenkel
  vec2 p = f.uv; float r = length(p); if (r > 1.) return vec4(0.); float a = atan(p.y, p.x) / (2. * FX_PI), N = 72., g = fract(a * N), i = floor(a * N + .01), gross = mod(i, 6.) < .5 ? .14 : .06, k = klemm(f.arg.x > 0. ? f.arg.x : 1.), an = step(fract(a + 1.), k), l = strich(r - .92, .012) + glatt(.16, .08, abs(g - .5)) * glatt(.92 - gross, .925 - gross, r) * step(r, .92); vec2 q = dreh(-k * 2. * FX_PI) * p; l += strich(q.y, .010) * step(0., q.x) * step(r, .92) + glatt(.035, .02, r); return deckung(vec3(.03, .02, .012), l * an * .55 * f.c0.a) + licht(f.c0.rgb, l * an * f.glow * .8 * f.c0.a);
}
vec4 knSchleier(FxIn f) { vec2 p = f.uv; float r = length(p), n = rausch(p * 1.4 + vec2(f.now * .2, f.seed * 9.)), m = glatt(1., .1, r + .5 * (n - .5)) * glatt(.25, .7, n); vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), knStaub(.4 + .6 * n)), m * .30); float h, k = knSplitter(p * 3. + vec2(0., f.now * .4), .25, h); return ueber(deckung(knBein(f, h), k * .5 * glatt(1., .5, r)), o) * f.c0.a * knNah(f); }
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return knSpan(f);
    case 1: return knEinschlag(f);
    case 2: return knLinie(f);
    case 3: return knReihe(f);
    case 4: return knSchnitt(f);
    case 5: return knNagel(f);
    case 6: return knFontaene(f);
    case 7: return knKaefig(f);
    case 8: return knKreis(f);
    case 10: return knMass(f);
    default: return knSchleier(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
