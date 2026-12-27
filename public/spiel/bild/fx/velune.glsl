// Velune: 0 Schwingenklinge (Bogen, Band), 1 gespaltener Schrei (Ebene), 2 Auge im Boden (arg.x offen, arg.y Blick), 3 Seidenstrang, 4 Aschenfleck, 5 Augenstrahl, 6 Nacht (arg.x freie Mitte), 7 Krallenspur (arg.x halber Winkel), 8 Gespinst (Kugel, arg.x seit Stoss, yzw Richtung), 9 Schwingenbrand (Wand), 10 Mondsichel (Karte)
// schau: 0 Arc 4, 1 Plane 3, 2 Decal 4, 3 Strip, 4 Decal 3, 5 Beam, 6 Decal 8, 7 Decal 4, 8 Ball 2, 9 Wall 3, 10 Card 1.5, mote 0, mote 1
float veZahl(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec4 veKlinge(FxIn f) { // zerfetzte Flughaut, die durch die Luft reisst: vorn eine Mondschneide, dahinter Straenge und Loecher
  float s = f.uv.x, y = f.uv.y * .5 + .5, band = f.form == F_STRIP ? 1. : 0., w = mix(pow(klemm(sin(FX_PI * pow(klemm(s), 1.2))), .55), pow(klemm(s), .6), band); if (w < .02) return vec4(0.); float v = (1. - y) / w; if (v > 1.4) return vec4(0.);
  float alt = band > .5 ? 1. - s : f.t, lang = max(f.mass.x, .5), quer = max(f.mass.y, .3); float n = wolke(vec3(s * lang * .28 - f.t * .8, v * 2.1, f.seed * 9.)), k = faser(vec2(s * lang * .05 - f.t * .22 + f.seed * 3., v * .75)), l = wolke(vec3(s * lang * .8, v * quer * 1.1, f.seed * 5. + 2.));
  float ende = glatt(alt * 1.2 - .22, alt * 1.2 + .12, n * .75 + (1. - v) * .35) * glatt(0., .07, s) * f.c0.a, haut = glatt(1.25, .25, v + .55 * (n - .5)) * ende * glatt(.30, .38, l + .25 * (1. - v)); vec3 g = f.c1.rgb;
  vec4 o = deckung(tusche(g) * .6 + g * .05, haut * (.55 + .4 * k)); o = ueber(deckung(beschienen(f.wp, vec3(0., 0., 1.), mix(g, vec3(.80, .76, .60), .45)), haut * glatt(.55, .85, k) * .85), o); float rippe = strich(abs(fract(v * 4.5 + .35 * (n - .5)) - .5), .055) * glatt(1.1, .5, v); o = ueber(deckung(vec3(.02, .02, .012), rippe * haut * .8), o);
  float saum = schein(l + .25 * (1. - v) - .36, .022) * haut; float kante = hof(v - .05, .030) * step(-.02, v) * glatt(.04, .35, w) * (1. - alt * alt) * f.c0.a; return o + licht(hitze(f.c0.rgb, .5), saum * f.glow * .55) + licht(hitze(f.c0.rgb, 1.), kante * f.glow * 1.25) + licht(f.c0.rgb, schein(v - .20, .10) * k * ende * f.glow * .35);
}
vec4 veSchrei(FxIn f) { // ein senkrechtes Maul aus Schall: Mandeln mit Zahnsaum, die nach aussen reissen
  vec2 p = f.uv; float n = wolke(vec3(p * 2.2, f.seed * 5. + f.t)), a = atan(p.y, p.x); float d = length(vec2(p.x * (1. + 1.1 * (1. - p.y * p.y)), p.y * .92)); if (d > 1.) return vec4(0.); float z = abs(fract(a / (2. * FX_PI) * 26. + .5) - .5) * 2., aus = (1. - f.t) * f.c0.a; vec4 o = vec4(0.);
  for (int i = 0; i < 4; ++i) { float r = .96 - .20 * float(i) + .05 * (n - .5), zahn = r - .10 * z * (1. - .15 * float(i)); float ring = glatt(zahn - .025, zahn, d) * glatt(r + .012, r, d), g = 1. - .2 * float(i); o = ueber(deckung(tusche(f.c1.rgb), glatt(r - .16, r - .02, d) * glatt(r + .015, r, d) * .45 * aus * g), o); o = ueber(glimmen(f.c0.rgb, ring * aus * g * (.55 + .6 * n), f.glow), o); }
  float spalt = schein(p.x, .02 + .10 * f.t) * glatt(1., .5, abs(p.y)); return o + licht(hitze(f.c0.rgb, .8), spalt * aus * aus * f.glow * .8);
}
vec4 veAuge(FxIn f) { // im Boden geht ein Auge auf: Lider aus Schatten, Mondiris, Sichelpupille, Wimpern
  vec2 p = f.uv; float r = length(p); if (r > 1.) return vec4(0.); float auf_ = f.life > 1.01 ? glatt(0., .10, f.t) * glatt(1., .72, f.t) : f.arg.x, a = atan(p.y, p.x), n = wolke(vec3(p * 2.3, f.seed * 4.)); float bogen = sqrt(max(0., 1. - pow(p.x / .92, 2.))), h = bogen * .58 * auf_ + .012, e = abs(p.y) - h; float in_ = glatt(.012, -.012, e) * step(abs(p.x), .92);
  vec2 g = vec2(f.arg.y * .25, 0.), d = (p - g) / .47; float ri = length(d), w = atan(d.y, d.x), st = faser(vec2(w * .9, ri * .16 + f.seed)); float iris = glatt(1.02, .97, ri), pup = glatt(.03, -.03, length(d) - .46) * glatt(-.03, .03, length(d - vec2(.27, .10)) - .38);
  vec4 o = deckung(vec3(.012, .013, .010), glatt(.42, .0, e + .22 * (n - .5)) * glatt(1., .75, r) * .72 * f.c0.a * glatt(0., .2, auf_)); o = ueber(deckung(mix(vec3(.36, .33, .24), vec3(.20, .05, .03), glatt(.4, .9, n + .3 * abs(p.x))), in_ * f.c0.a * .92), o);
  o = ueber(glimmen(mix(f.c0.rgb, f.c1.rgb, .5 * st), in_ * iris * (1. - pup) * (.30 + .75 * st) * f.c0.a, f.glow), o); o = ueber(deckung(vec3(.004), in_ * max(pup, schein(ri - 1., .05) * .8) * f.c0.a), o); float lidr = schein(e, .014) * step(abs(p.x), .95); o = ueber(glut(f.c0.rgb, .7, lidr * f.c0.a, f.glow * .9), o);
  float wi = abs(fract(a / (2. * FX_PI) * 30.) - .5) * 2., lg = .16 + .16 * veZahl(vec2(floor(a / (2. * FX_PI) * 30.), 3.)), wim = glatt(.55 * (1. - klemm(e / lg)), .0, wi) * step(0., e) * step(e, lg) * step(abs(p.x), .9); return ueber(deckung(vec3(.01), wim * .85 * f.c0.a * auf_), o);
}
vec4 veSeide(FxIn f) { // drei verdrehte Straenge mit Tau aus Licht
  float s = f.uv.x * max(f.mass.x, .5), y = f.uv.y, an = f.form == F_STRIP ? 1. : glatt(0., .02, f.arg.x > 0. ? f.t / f.arg.x - f.uv.x : 1.); vec4 o = vec4(0.); float aus = (f.life > 1.01 || f.form == F_BEAM ? 1. - f.t * f.t : 1.) * f.c0.a * an;
  for (int i = 0; i < 4; ++i) { float ph = float(i) * 1.9 + f.seed * 6., m = .52 * sin(s * (1.1 + .3 * float(i)) + ph + f.now * .8) * (.55 + .45 * sin(s * .31 + ph)), d = abs(y - m), dick = .10 + .05 * sin(s * 3. + ph); o = ueber(deckung(vec3(.03, .032, .022), glatt(dick * 2.4, dick, d) * aus * .75), o); o = ueber(deckung(beschienen(f.wp, vec3(0., 0., 1.), vec3(.80, .78, .66)) + f.c0.rgb * .12, glatt(dick, dick * .4, d) * aus), o); }
  float tau = schein(fract(s * .55 + f.seed) - .5, .05) * schein(y - .3 * sin(s * 1.4), .22); return o + licht(f.c0.rgb, (tau * 1.6 + schein(y, .5) * .10) * aus * f.glow);
}
vec4 veAsche(FxIn f) { // Aschenwirbel am Boden: Schuppen, die glimmen, wo man eintritt
  vec2 p = f.uv; float r = length(p); if (r > 1.) return vec4(0.); float k = wuchs(f, 4.), aus = f.life > 1.01 ? 1. - glatt(.55, 1., f.t) : 1.; vec2 q = dreh(1.6 * (1. - r) + f.now * .25) * p; float n = wolke(vec3(q * 2.1, f.now * .15 + f.seed * 5.)), b = faser(vec2(atan(q.y, q.x) * .32 + r * .7, r * .8)); float m = glatt(1., .55, r + .45 * (n - .5)) * glatt(k * 1.2 - .1, k * 1.2 - .35, r) * aus * f.c0.a;
  vec4 o = deckung(beschienen(f.wp, f.n, mix(vec3(.040, .040, .030), vec3(.34, .32, .24), b * .8 * n)), m * (.45 + .5 * b)); vec2 z = q * max(f.mass.x, 1.) * 1.7, ze = floor(z); float id = veZahl(ze), g = glatt(.32, .05, length(fract(z) - .5 + (vec2(id, fract(id * 7.)) - .5) * .5)) * step(.66, id); o = ueber(deckung(vec3(.55, .52, .40) * (.5 + id * .4), g * m * .8), o);
  return o + licht(hitze(f.c0.rgb, .3), (g * step(.86, id) * (.5 + .5 * sin(f.now * 6. + id * 40.)) + .28 * schein(r - .86 * klemm(k), .05) * n) * m * f.glow);
}
vec4 veStrahl(FxIn f) { // Blick als Strahl: schwarzer Mantel, Mondkern, darin laufen Sicheln
  float s = f.uv.x * max(f.mass.x, 1.), y = f.uv.y, an = f.arg.x > 0. ? step(f.uv.x, f.t / f.arg.x) : 1., aus = pow(1. - f.t, .7) * f.c0.a * an, n = wolke(vec3(s * .4 - f.now * 7., y * 1.4, f.seed * 7.)); float ab = abs(y) * (1. + .5 * (n - .5)) / mix(1., .35, f.t); vec4 o = deckung(vec3(.012, .013, .02), glatt(1., .45, ab) * aus * .72); float sx = fract(s * .33 - f.now * 5.) - .5; vec2 q = vec2(sx * 2.6, y * 1.5); float si = glatt(.05, -.02, length(q) - .62) * glatt(-.02, .05, length(q - vec2(-.30, 0.)) - .56);
  o = ueber(glimmen(f.c0.rgb, glatt(.48, .16, ab) * aus * (.6 + .6 * n), f.glow), o); o = ueber(glut(f.c1.rgb, .8, si * aus * .9, f.glow), o); return o + licht(vec3(1., .99, .94), schein(ab, .11) * aus * f.glow * .95) + licht(f.c0.rgb, schein(ab - .62, .05) * n * aus * f.glow * .7);
}
vec4 veNacht(FxIn f) { // die Nacht quillt ueber den Boden: Tusche mit Sternen, die zur Mitte gezogen werden
  vec2 p = f.uv; float r, a, hoch = 1.; if (f.form == F_DECAL || f.form == F_PLANE) { r = length(p); if (r > 1.) return vec4(0.); a = atan(p.y, p.x); } else { r = 1. - f.uv.y * .5; a = f.uv.x * 2. * FX_PI; hoch = glatt(1., .35, f.uv.y); } float k = f.life > 1.01 ? klemm(f.t * 5.) : f.t, aus = f.life > 1.01 ? 1. - glatt(.5, 1., f.t) : 1., R = max(f.mass.x * .5, 1.); vec2 q = vec2(cos(a), sin(a)) * r; float n = wolke(vec3(q * 2.4 + f.now * .10, f.seed * 3. + f.now * .12)), m = wolke(vec3(q * 7. - f.now * .2, 4.)); float frei = f.arg.x, da = glatt(1.1 - 1.15 * k * (1. - frei), .98 - 1.15 * k * (1. - frei), r + .16 * (n - .5)) * glatt(frei, frei + .06, r + .05 * (m - .5)) * glatt(1., .86, r + .12 * (n - .5)) * hoch * aus * f.c0.a;
  vec4 o = deckung(mix(vec3(.004, .005, .010), vec3(.030, .036, .050), n * m), da * (.80 + .16 * n)); vec2 z = vec2(a / (2. * FX_PI) * 40., r * R * .5 + f.now * 1.4), ze = floor(z); float id = veZahl(vec2(mod(ze.x, 40.), ze.y)), st = glatt(.30, .02, length((fract(z) - .5) * vec2(1.6, .45))) * step(.80, id); o += licht(mix(f.c0.rgb, f.c1.rgb, fract(id * 9.)), st * da * f.glow * .9); return o + licht(f.c0.rgb, schein(r + .05 * (m - .5) - frei - .035, .022) * step(.001, frei) * k * aus * f.glow * 1.1);
}
vec4 veKralle(FxIn f) { // vier Risse, in den Boden gezogen: tief schwarz, die Raender gluehen nach
  vec2 p = f.uv; if (max(abs(p.x), abs(p.y)) > 1.) return vec4(0.); float zug_ = klemm(f.life > 1.01 ? f.t * 14. : f.t * 1.4), aus = 1. - glatt(.55, 1., f.t), heiss = exp(-f.age * 2.2); vec4 o = vec4(0.); float n = wolke(vec3(p * 5., f.seed * 7.)), x = p.x * .5 + .5;
  for (int i = 0; i < 4; ++i) { float y0 = -.54 + .36 * float(i) + .10 * (p.x * p.x) * (float(i) - 1.5) * -.5, lang = .92 - .14 * abs(float(i) - 1.4), a = glatt(.06 + .05 * float(i), .12 + .05 * float(i), x) * glatt(lang, lang - .10, x) * step(x, zug_ * 1.05), br = .060 * sin(FX_PI * klemm((x - .06) / lang)) + .006, d = abs(p.y - y0 - .035 * (n - .5)) ; o = ueber(deckung(beschienen(f.wp, f.n, vec3(.17, .14, .10) * (.5 + n)), glatt(br * 2.8, br * 1.2, d) * a * aus * .8), o); o = ueber(deckung(vec3(.006), glatt(br * 1.15, br * .8, d) * a * aus * .96), o); o += licht(hitze(f.c0.rgb, .5 * heiss), schein(d - br, .012 + .02 * heiss) * a * aus * (.12 + heiss) * f.glow); }
  return o;
}
vec4 veGespinst(FxIn f) { // eine Huelle aus Seide, in der gestohlene Lichter wandern. Stoesse laufen als Welle ueber die Faeden
  float hoehe = f.uv.y * 2. - 1., u = f.uv.x; vec3 n = normalize(f.n); float nv = abs(dot(n, f.v)), rand_ = pow(1. - nv, 1.6), zl = 18., g = abs(fract(u * zl + .10 * sin(f.uv.y * 9.)) - .5) / zl * f.mass.x * sqrt(max(.02, 1. - hoehe * hoehe)); float w0 = wolke(vec3(n * 2.1)), sp = f.uv.y * 13. + .35 * sin(u * zl * 2. * FX_PI) * .5 + .8 * (w0 - .5), q = abs(fract(sp) - .5) / 13. * f.mass.y; float fa = max(glatt(.075, .020, g), glatt(.060, .015, q) * step(.25, w0)); float quell = wolke(vec3(n * 1.4 + vec3(0., 0., f.now * .10)));
  float st = f.arg.x < 5. ? acos(clamp(dot(n, normalize(f.arg.yzw + 1e-4)), -1., 1.)) : 9., welle = f.arg.x < 5. ? schein(st - f.arg.x * 3.4, .16) * exp(-f.arg.x * 1.6) : 0.; float ein = f.c0.a; vec4 o = deckung(vec3(.030, .032, .022), glatt(.45, .8, quell) * (.18 + .30 * rand_) * ein); o = ueber(deckung(beschienen(f.wp, n, vec3(.78, .76, .62)) + f.c0.rgb * (.10 + .8 * welle), fa * (.45 + .5 * rand_ + welle) * ein), o);
  float irr = 0.; for (int i = 0; i < 5; ++i) { float a = f.now * (.22 + .05 * float(i)) + float(i) * 2.4; vec3 d = normalize(vec3(cos(a), sin(a), .9 * sin(f.now * .3 + float(i) * 1.7))); irr += exp(-acos(clamp(dot(d, n), -1., 1.)) * 9.); } return o + licht(mix(f.c0.rgb, vec3(.86, .95, .42), .6), irr * (.35 + fa) * ein * f.glow * .55) + licht(f.c0.rgb, (rand_ * .16 + welle * (.4 + fa * 1.5)) * ein * f.glow);
}
vec4 veBrand(FxIn f) { // laufende Wand aus brennender Flughaut: Fetzen, die nach oben reissen
  float u = f.uv.x * f.mass.x, y = f.uv.y, n = wolke(vec3(u * .5, y * 1.2 - f.now * 1.7, f.seed * 5. + f.now * .3)), m = wolke(vec3(u * 1.6, y * 2.6 - f.now * 3.1, f.seed)), z = abs(fract(u * .9 + .3 * sin(y * 4. + u)) - .5) * 2., h = glatt(n * 1.15 + .25, n * 1.15 - .12, y + .35 * z * y + (m - .5) * .3) * f.c0.a; vec4 o = deckung(vec3(.018, .012, .008), h * (.55 + .4 * m)); float gl = schein(m - .5 + .18 * (y - .4), .07); o = ueber(glut(f.c0.rgb, .45 + .5 * (1. - y), gl * h, f.glow), o); return o + licht(hitze(f.c0.rgb, .5), (schein(y - n * .85, .05) * .7 + glatt(.35, 0., y) * .5 * m) * h * f.glow);
}
vec4 veMond(FxIn f) { // eine Sichel, die aufblitzt
  vec2 p = dreh(f.seed * 6.28 + f.t * .6) * f.uv; float a = glatt(.03, -.03, length(p) - .72) * glatt(-.03, .05, length(p - vec2(.34, .10)) - .62), aus = (1. - f.t * f.t) * f.c0.a; return ueber(glimmen(f.c0.rgb, a * aus, f.glow), deckung(tusche(f.c1.rgb), glatt(.10, -.02, length(p) - .74) * glatt(-.10, .04, length(p - vec2(.36, .10)) - .58) * .7 * aus)) + licht(f.c0.rgb, schein(length(p) - .70, .10) * .25 * aus * f.glow);
}
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return veKlinge(f);
    case 1: return veSchrei(f);
    case 2: return veAuge(f);
    case 3: return veSeide(f);
    case 4: return veAsche(f);
    case 5: return veStrahl(f);
    case 6: return veNacht(f);
    case 7: return veKralle(f);
    case 8: return veGespinst(f);
    case 9: return veBrand(f);
    default: return veMond(f);
  }
}
vec4 veFlocke(FxIn f) { // Ascheschuppe mit glimmendem Rand
  vec2 p = f.uv; float a = atan(p.y, p.x), r = length(p) * (1. + .30 * sin(a * 3. + f.seed * 9.) + .16 * sin(a * 7. + f.seed * 31.)); float m = glatt(.78, .68, r), g = schein(r - .70, .07) * (1. - f.t); return ueber(licht(f.c1.rgb, g * f.glow), deckung(mix(vec3(.05, .05, .038), vec3(.42, .39, .29), glatt(-.6, .7, p.x + p.y)) * f.tag, m * f.c0.a * (1. - f.t * f.t)));
}
vec4 veSplitter(FxIn f) { // Lichtsplitter in Sichelform
  vec2 p = f.uv; float a = glatt(.06, -.06, length(p) - .74) * glatt(-.06, .08, length(p - vec2(.36, .12)) - .62), aus = (1. - f.t) * f.c0.a; return ueber(glimmen(mix(f.c0.rgb, f.c1.rgb, f.t), a * aus, f.glow), licht(f.c0.rgb, schein(length(p), .5) * .16 * aus * f.glow));
}
vec4 mote(int id, FxIn f) {
  switch (id) {
    case 0: return veFlocke(f);
    default: return veSplitter(f);
  }
}
