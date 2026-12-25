// Eldorn: 0 Jahrringe im Boden (arg.x freie Mitte), 1 Laubklinge (Bogen oder Band), 2 Wurzelgeflecht (arg.x freie Mitte), 3 Frostnebelwand, 4 Grund der Lichtung (arg.x Jahreszeit, arg.y Wuchs), 5 Nebelschweif, 6 vier Risse (Bogen), 7 Krallenfurchen (arg.x halber Winkel, 0 gerade), 8 schwarzes Harz, 9 fauler Hauch (Bogen)
// schau: 0 Decal 4, 1 Arc 4, 2 Decal 3, 3 Wall 3, 4 Decal 9, 5 Strip, 6 Arc 4, 7 Decal 6, 8 Decal 1.5, 9 Arc 6
float elZahl(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
float elBlatt(vec2 q, out float rippe) { float w = .46 * (1. - q.x * q.x) * (1. - .28 * q.x), a = max(fwidth(q.y), .02); rippe = strich(q.y, .035) * step(abs(q.x), .95); return (1. - smoothstep(w - a, w + a, abs(q.y))) * step(abs(q.x), 1.); }
vec3 elStreu(vec2 p, float dicht, float saat) { // Laub, das liegt: je Feld ein Blatt, gedreht und versetzt. x Deckung, y Kennung, z Rippe
  vec2 z = floor(p), q = fract(p) - .5; float id = elZahl(z + saat); q += (vec2(fract(id * 7.13), fract(id * 13.71)) - .5) * .42; q = dreh(id * 6.2831853) * q * (2.5 + 1.1 * fract(id * 5.3)); float ri, m = elBlatt(q, ri) * step(fract(id * 3.7), dicht); return vec3(m, id, ri * m);
}
vec4 elRinge(FxIn f) { // ein Baumstamm im Boden: ungleich breite Jahrringe, Markstrahlen, Trockenrisse. Das Licht laeuft Ring fuer Ring hinaus
  vec2 p = f.uv; float r = length(p); if (r > 1.) return vec4(0.); float a = atan(p.y, p.x), n = wolke(vec3(p * 1.7, f.seed * 7.)), rr = r * (1. + .20 * (n - .5)) + .012 * sin(a * 3. + f.seed * 9.); float k = f.life > 1.01 ? klemm(f.t * 2.6) : f.t, aus = f.life > 1.01 ? 1. - glatt(.45, 1., f.t) : 1.;
  float d = rr * 15. + .55 * sin(rr * 21. + f.seed * 5.), id = floor(d), z = fract(d), breite = .10 + .16 * elZahl(vec2(id, 3.)); float ring = strich(z - .5, breite) , spaet = glatt(.0, .5, z) * glatt(1., .55, z);
  float zahl = 46., fe = floor((a / (2. * FX_PI) + .5) * zahl), mark = strich(abs(fract((a / (2. * FX_PI) + .5) * zahl) - .5) * r * .13, .0035) * step(elZahl(vec2(fe, 1.)) * .8, r) * step(.35, elZahl(vec2(fe, 9.))); float riss = strich(abs(fract((a / (2. * FX_PI) + .5) * 5. + .05 * sin(r * 19.)) - .5) * r * 1.2, .012 * (1.1 - r)) * step(r, .92);
  float front = mix(f.arg.x, 1.06, k), da = glatt(front + .02, front - .06, rr) * glatt(f.arg.x, f.arg.x + .03, r) * glatt(1., .93, r), kern = schein(rr - front, .055); float fleck = .45 + .75 * wolke(vec3(p * 4., f.seed * 3. + f.now * .15));
  vec4 o = deckung(vec3(.050, .030, .016), da * (.34 + .30 * spaet) * f.c0.a * aus); o = ueber(glut(f.c0.rgb, .30 + .60 * kern, ring * da * fleck * aus * f.c0.a, f.glow * (.40 + 1.3 * kern)), o); o += licht(hitze(f.c0.rgb, .5), (mark * .55 + riss * .9) * da * aus * f.glow * .55 * f.c0.a); return o + licht(hitze(f.c0.rgb, .9), kern * da * f.glow * .55 * aus * f.c0.a);
}
vec4 elLaub(FxIn f) { // tausend Blaetter auf einem Windstrich, vorn eine helle Schneide
  float s = f.uv.x, y = f.uv.y * .5 + .5, band = f.form == F_STRIP ? 1. : 0.; float w = mix(pow(klemm(sin(FX_PI * pow(klemm(s), 1.25))), .65), pow(klemm(s), .55), band); if (w < .02) return vec4(0.); float v = (1. - y) / w; if (v > 1.5) return vec4(0.);
  float lang = max(f.mass.x, .5), quer = max(f.mass.y, .3), alt = band > .5 ? 1. - s : f.t, lauf = f.t * 3.2 + f.now * .4; vec2 q = vec2(s * lang * 2.1 - lauf * 2.4, y * quer * 2.1 + .5 * sin(s * lang * .8 + f.seed * 6.)); vec3 b1 = elStreu(q, .82, f.seed * 5.), b2 = elStreu(q * 1.55 + vec2(-lauf * 1.7, 3.3), .75, f.seed * 5. + 2.); float n = wolke(vec3(s * lang * .5 - lauf * .6, y * 1.7, f.seed * 11.)), b = faser(vec2(s * lang * .11 - f.t * .3 + f.seed * 5., y * .18 + f.seed * 3.));
  float ende = glatt(alt * 1.25 - .25, alt * 1.25 + .15, n * .7 + (1. - v) * .35) * glatt(0., .08, s) * f.c0.a, dicht = glatt(1.35, .10, v + .45 * (n - .5)) * ende; float m1 = b1.x * dicht, m2 = b2.x * dicht * .9; vec3 grund = f.c1.rgb;
  vec4 o = deckung(tusche(grund) + grund * .10, dicht * (.16 + .40 * b)); o = ueber(deckung(beschienen(f.wp, vec3(0., 0., 1.), grund * (.45 + .55 * b2.y)) + grund * .16, m2), o); o = ueber(deckung(beschienen(f.wp, vec3(0., 0., 1.), mix(grund, f.c0.rgb, .35 + .4 * b1.y)) + grund * .30 - b1.z * grund * .25, m1), o); o += licht(hitze(grund, .55), dicht * b * b * f.glow * .42);
  float kante = hof(v - .06, .040) * step(-.02, v) * glatt(.05, .4, w) * (1. - alt * alt) * f.c0.a; return o + licht(hitze(f.c0.rgb, 1.), kante * f.glow * 1.05);
}
float elWurzelAst(vec2 p, float r, float a, float zahl, float saat, out float id) { float w = a * zahl + .42 * sin(r * 6.5 + saat * 5.) + .55 * (wolke(vec3(p * 2.1, saat)) - .5) * 2.; id = floor(w); float h = elZahl(vec2(mod(id, zahl), saat)); return abs(fract(w) - .5 + (h - .5) * .35) * r * 2. * FX_PI / zahl; }
vec4 elWurzel(FxIn f) { // Wurzeln kriechen unter der Haut des Bodens: dicke Straenge gabeln sich nach aussen, in den Spalten glimmt Harz
  vec2 p = f.uv; float r = length(p); if (r > 1.) return vec4(0.); float a = atan(p.y, p.x) / (2. * FX_PI) + .5, innen = f.arg.x, live = f.life > 1.01 ? 0. : 1., k = live > .5 ? f.t : klemm(f.t * 6.), aus = live > .5 ? 1. : 1. - glatt(.45, 1., f.t); float R = max(f.mass.x * .5, .5), fein = clamp(R / 2.4, 1., 5.);
  float i1, i2, i3, d1 = elWurzelAst(p, r, a, floor(5. * fein), 1.3 + floor(f.seed * 7.), i1), d2 = elWurzelAst(p, r, a, floor(11. * fein), 4.1, i2), d3 = elWurzelAst(p, r, a, floor(23. * fein), 8.7, i3); float t1 = .060 * (1.15 - r) / fein, t2 = .030 * (1.1 - r) / fein * glatt(.16, .34, r), t3 = .014 * (1.1 - r) / fein * glatt(.40, .58, r); float wul = 1. + .5 * (rausch(p * 9. * fein) - .5);
  float h = max(max(1. - d1 / (t1 * wul + 1e-4), 1. - d2 / (t2 * wul + 1e-4)), 1. - d3 / (t3 * wul + 1e-4)), wurz = glatt(0., .25, h), spalt = glatt(-1.6, -.1, h) * (1. - wurz); float front = mix(innen, 1.1, k), rauh = .10 * (wolke(vec3(p * 3.3, 5.)) - .5), da = glatt(front + .02, front - .07, r + rauh) * glatt(innen - .02, innen + .05, r + rauh * .3) * glatt(1., .80, r + rauh), kern = schein(r + rauh - front, .07);
  vec3 licht_ = live > .5 ? f.c0.rgb : f.c1.rgb, erde = beschienen(f.wp, f.n, mix(vec3(.055, .036, .022), vec3(.17, .115, .068), klemm(h) * (.6 + .6 * rausch(p * 21. * fein)))); vec4 o = deckung(vec3(.020, .013, .009), spalt * da * .70 * aus); o = ueber(deckung(erde, wurz * da * aus * .96), o); float glim = spalt * da * (.35 + .9 * glatt(.40, .75, wolke(vec3(p * 2.7 * fein, f.now * .25)))); float heiss = live > .5 ? .35 + .65 * k : exp(-f.t * 4.); return o + licht(hitze(licht_, .4 + .5 * kern), (glim * heiss + kern * da * .55) * f.glow * .75 * aus);
}
vec4 elNebel(FxIn f) { // rollende Wand aus Frostnebel: unten dicht mit Eisnadeln, oben ausgefranst, der Kamm blinkt
  float u = f.uv.x * f.mass.x, y = f.uv.y, n = wolke(vec3(u * .42, y * 1.1 - f.now * 1.1, f.seed * 7. + f.now * .35)), m = wolke(vec3(u * 1.15, y * 2.3 - f.now * 1.9, f.seed * 3.)); float hoehe = glatt(n * 1.05 + .28, n * 1.05 - .22, y + (m - .5) * .35), nadel = abs(fract(u * 1.7 + .25 * sin(y * 5. + u)) - .5), hn = .25 + .55 * elZahl(vec2(floor(u * 1.7 + .25 * sin(y * 5. + u)), 2.)), eis = glatt(.30, .10, nadel / max(1. - y / hn, .02) * .55) * step(y, hn);
  vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), vec3(.74, .84, .90)) + f.c0.rgb * .06, hoehe * (.30 + .62 * m) * f.c0.a); o = ueber(glimmen(f.c0.rgb, eis * (.35 + .5 * m) * f.c0.a, f.glow), o); float glanz = step(.965, elZahl(floor(vec2(u * 9., y * 14. - f.now * 5.)))) * hoehe; return o + licht(vec3(.85, .95, 1.), (glanz * .9 + schein(y - n * .7, .07) * .22) * f.glow * f.c0.a);
}
vec4 elGrund(FxIn f) { // der Boden der Lichtung: im Herbst ein Teppich aus Laub, im Winter Reif in Farnen
  vec2 p = f.uv; float r = length(p); if (r > 1.) return vec4(0.); float R = f.mass.x * .5, j = f.arg.x, w = wolke(vec3(p * 2.6, 3.)), rand_ = glatt(.98, .70, r + .30 * (w - .5)) * glatt(1.25 - f.arg.y * 1.3, 1.05 - f.arg.y * 1.3, w * .6 + r * .4) * f.c0.a; vec2 q = p * R; vec4 o = vec4(0.);
  float herbst = glatt(.1, .8, j) * glatt(1.75, 1.2, j), winter = glatt(1.25, 1.9, j) * glatt(2.95, 2.4, j), bluete = glatt(2.2, 2.8, j); float da = rand_ * max(herbst, bluete);
  if (da > .01) { for (int k = 0; k < 3; ++k) { float g = 2.1 + 1.1 * float(k); vec3 b = elStreu(dreh(float(k) * 1.1) * q * g * .55, .34 + .46 * w, float(k) * 7.); vec3 c = bluete > herbst ? mix(vec3(.90, .52, .62), vec3(1., .84, .88), b.y) : mix(mix(vec3(.42, .13, .03), vec3(.78, .36, .05), b.y), vec3(.86, .60, .12), step(.72, fract(b.y * 9.))); o = ueber(deckung(beschienen(f.wp, f.n, c * (.62 + .22 * float(k)) * (1. - .35 * b.z)), b.x * da * .94), o); } }
  if (winter * rand_ > .01) { float a = wolke(vec3(q * .16, 8.)), n = wolke(vec3(q * .55, 2.)), z = wolke(vec3(q * 1.7, 4.)); vec2 g = normalize(vec2(a - .5, n - .5) + 1e-3); float farn = abs(sin(dot(q, vec2(-g.y, g.x)) * 5.5 + z * 5.)), eis = glatt(.30, .72, .55 * n + .30 * a + .25 * farn * z + .12); float dk = rand_ * winter; vec3 c = beschienen(f.wp, f.n, mix(vec3(.52, .64, .74), vec3(.90, .95, .99), eis)); o = ueber(deckung(c, dk * (.22 + .68 * eis)), o); o += licht(vec3(.8, .92, 1.), step(.985, elZahl(floor(q * 7.))) * dk * eis * (.4 + .4 * sin(f.now * 2. + elZahl(floor(q * 7.) + 4.) * 30.))); }
  return o;
}
vec4 elSpur(FxIn f) { // Nebelschweif eines Geisterhirsches: Faeden im Dunst
  float s = klemm(f.uv.x), y = abs(f.uv.y), n = wolke(vec3(s * f.mass.x * .35 + f.now * 2.4, f.uv.y * 1.1, f.seed * 5.)), b = faser(vec2(s * f.mass.x * .07 + f.now * .5, f.uv.y * .22 + f.seed)); float m = glatt(1., .15, y + .55 * (n - .5)) * glatt(0., .55, s) * glatt(1.02, .92, s) * f.c0.a; vec3 z = faeden(vec2(s * f.mass.x * .12, f.uv.y), 3, 1.6, .55, .045, -f.now * 4.);
  vec4 o = deckung(beschienen(f.wp, vec3(0., 0., 1.), vec3(.70, .82, .88)), m * (.15 + .5 * n)); o += licht(hitze(f.c0.rgb, .5), m * b * b * f.glow * .8); return ueber(glut(f.c0.rgb, .5 + .4 * z.z, z.x * glatt(.1, .7, s) * f.c0.a * .8, f.glow), o);
}
vec4 elKralle(FxIn f) { // eine Kralle reisst: heisse Schneide, dahinter faseriges Dunkel, das in Splitter zerfaellt
  float s = f.uv.x, y = abs(f.uv.y); float n = wolke(vec3(s * 9., y * 2., f.seed * 9.)), b = faser(vec2(s * 1.6 + f.seed * 3., f.uv.y * .22 + f.seed * 7.)), w = pow(klemm(sin(FX_PI * pow(klemm(s), 1.7))), .8) * (.62 + .55 * n); if (w < .03) return vec4(0.); float v = y / w; if (v > 1.4) return vec4(0.);
  float lauf = glatt(f.t * 3.4 + .05, f.t * 3.4 - .12, s) , weg = glatt(f.t * 1.3 - .35, f.t * 1.3 - .05, n * .55 + s * .55), da = lauf * weg * f.c0.a, m = glatt(1.05, .55, v + (b - .5) * .7) * da; vec4 o = deckung(vec3(.030, .018, .012), m * (.80 - .3 * f.t)); float kern = glatt(.42, .05, v + (b - .5) * .25) * da * (1. - f.t); return o + licht(hitze(mix(f.c1.rgb, f.c0.rgb, .5), .55 + .45 * kern), (kern * 1.2 + glatt(.95, .5, v) * b * b * da * .5 * (1. - f.t)) * f.glow);
}
vec4 elFurche(FxIn f) { // vier Furchen im Boden, aufgeworfene Raender, Harz am Grund
  vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x), h = max(f.arg.x, .2); if (r > 1. || abs(a) > h) return vec4(0.); float R = f.mass.x * .5, e = abs(a) / h, n = wolke(vec3(p * R * .9, f.seed * 5.)), k = f.life > 1.01 ? glatt(-1.05, 1.05, f.t * 26. - 1. - a / h) : 1., aus = 1. - glatt(.55, 1., f.t); float q = (r - .52 - .035 * sin(a * 3. + f.seed * 6.) + (n - .5) * .03) / .105, id = floor(q); if (id < 0. || id > 3.) return vec4(0.);
  float br = (.20 + .13 * elZahl(vec2(id, 7.))) * pow(klemm(1. - pow(e, 1.6 + elZahl(vec2(id, 3.)))), .55) * (.75 + .6 * (rausch(p * R * 2.2) - .2)), d = abs(fract(q) - .5) / max(br, .001), tief = glatt(1., .55, d) * k, rand_ = glatt(1.75, 1.15, d) * glatt(.85, 1.1, d) * k; if (br < .02) return vec4(0.);
  vec4 o = deckung(beschienen(f.wp, f.n, vec3(.26, .19, .12) * (.6 + .8 * rausch(p * R * 5.))), rand_ * .85 * aus); o = ueber(deckung(vec3(.022, .014, .009), tief * .92 * aus), o); float heiss = exp(-f.t * 5.); return o + licht(hitze(f.c1.rgb, .35 + .6 * heiss), glatt(.55, .1, d) * k * glatt(.35, .7, n) * (.18 + 1.2 * heiss) * f.glow * aus);
}
vec4 elPech(FxIn f) { // ein Klatscher schwarzes Harz: dicker Fladen mit Fingern und Spritzern, nass
  vec2 p = f.uv; float r = length(p); if (r > 1.) return vec4(0.); float a = atan(p.y, p.x), auf = glatt(0., .05, f.t), aus = 1. - glatt(.7, 1., f.t); float fin = .50 + .20 * sin(a * 5. + f.seed * 9.) + .16 * sin(a * 9. + f.seed * 23.) + .22 * (rausch(p * 1.4 + f.seed) - .5), R = fin * mix(.45, 1., auf), m = glatt(R + .03, R - .05, r); vec2 z = floor(p * 5.), q = fract(p * 5.) - .5; float id = elZahl(z + f.seed), tr = glatt(.22 * id, .22 * id - .10, length(q + (id - .5) * .3)) * step(.62, id) * step(r, .92) * auf; m = max(m, tr) * aus; if (m < .01) return vec4(0.);
  float ho = klemm((R - r) / .3), n = wolke(vec3(p * 3., f.now * .15 + f.seed)); vec3 nn = normalize(vec3(-p / max(r, .05) * (1. - ho) * .9 + (n - .5) * .5, 1.)); float gl = pow(klemm(dot(nn, normalize(vec3(.4, .3, .85)))), 26.); vec4 o = deckung(f.c0.rgb * .5 + vec3(.05, .018, .004) * (1. - ho), m * .95); return o + licht(vec3(.9, .85, .75), gl * m * .35) + licht(hitze(f.c1.rgb, .45), m * (1. - ho) * glatt(.5, .75, n) * f.glow * .5);
}
vec4 elAtem(FxIn f) { // fauler Hauch: schwere, gelbgruene Schwaden waelzen sich nach aussen, unten schwarz
  float s = f.uv.x * 2. - 1., v = f.uv.y * .5 + .5; float n = wolke(vec3(s * 2.2, v * 3.2 - f.now * 2.4, f.seed * 5. + f.now * .4)), m = wolke(vec3(s * 5., v * 7. - f.now * 4.2, f.seed * 2.)), d = klemm(n * 1.25 + (m - .5) * .55 - .18); float da = glatt(1., .55, abs(s) + (n - .5) * .5) * glatt(0., .10, v) * glatt(1., .62, v + (n - .5) * .35) * glatt(0., .18, f.t) * glatt(1., .6, f.t) * f.c0.a; vec3 c = mix(f.c1.rgb, f.c0.rgb, glatt(.30, .70, d)); return deckung(beschienen(f.wp, vec3(0., 0., 1.), c) + c * .12, da * glatt(.15, .60, d) * .80) + licht(vec3(.95, .62, .12), da * glatt(.62, .85, m) * f.glow * .30);
}
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return elRinge(f);
    case 1: return elLaub(f);
    case 2: return elWurzel(f);
    case 3: return elNebel(f);
    case 4: return elGrund(f);
    case 6: return elKralle(f);
    case 7: return elFurche(f);
    case 8: return elPech(f);
    case 9: return elAtem(f);
    default: return elSpur(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
