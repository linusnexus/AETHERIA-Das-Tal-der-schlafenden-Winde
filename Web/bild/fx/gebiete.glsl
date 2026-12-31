// Gebiete: 0 Sturmwand vor verschlossenem Land (arg.x Lage 0 vorn, 1 hinten; arg.y Wetterleuchten), 1 Lichtkranz im Stein ums Rastlicht (arg.x Richtung), 2 Riss in der Wand, wenn ein Tor aufgeht, 3 Rauchsaeule (arg.y halbe Breite in m)
// schau: 0 Strip, 1 Decal 2.2, 2 Plane 20, 3 Strip
float gbWolke(vec3 q, float lage) { return ballen(q * .034 + lage * 7.3) * .50 + ballen(q * .092 + vec3(3.1, 0., 5.)) * .30 + rausch(q * .27) * .20; }
vec4 gbSturm(FxIn f) { // Wolken im Raum statt auf dem Band: das Band darf sich mit dem Auge verschieben, ohne dass die Wand schwimmt
  float h = f.uv.y * .5 + .5, lage = -f.arg.x; vec3 zug_ = vec3(3.1, 1.9, -1.2) * f.now * (1. + .5 * lage), q = f.wp + zug_; q.z *= 1.35; q.xy += 9. * (vec2(rausch(f.wp.xy * .021 + f.now * .05), rausch(f.wp.yx * .021 - f.now * .04)) - .5);
  float d = gbWolke(q, lage), weich = min(26., .45 * max(f.mass.x, 1.)) / max(f.mass.x, 1.), rand = glatt(0., weich, f.uv.x) * glatt(1., 1. - weich, f.uv.x) /* in Metern: an kurzen Stuecken stand sonst eine senkrechte Kante */, oben = pow(h, 1.7); float dicht = d + .46 - oben * (.86 - .10 * lage) - (1. - rand) * .80; float a = glatt(.26, .50, dicht) * glatt(0., .30, rand); if (a < .004) return vec4(0.);
  vec3 L = uLicht, sx = f.tx; float d1 = gbWolke(q + vec3(L.xy, L.z * 1.35) * 7., lage), d2 = gbWolke(q + sx * 5., lage), d3 = gbWolke(q + vec3(0., 0., 6.), lage); vec3 n = normalize(f.n * sign(dot(f.n, f.v)) * .55 + sx * (d - d2) * 3.2 + vec3(0., 0., 1.) * (d - d3) * 3.2 + vec3(0., 0., .15));
  float tief = exp(-max(d1 - d + .10, 0.) * 7.) , bauch = glatt(.30, .75, dicht); vec3 grund = mix(f.c0.rgb, f.c0.rgb * 2.6 + .05, glatt(.25, .95, h) * (.35 + .65 * tief)); vec3 c = beschienen(f.wp, n, grund * (.45 + .85 * tief) * (1. - .45 * bauch));
  /* rings ums Tal gezaehlt, nicht laengs der Wand: sx dreht sich von Stueck zu Stueck, mal ein paar hundert Meter Abstand wurden daraus senkrechte Streifen wie ein Strichcode */ float u1 = atan(f.wp.y, f.wp.x) / (2. * FX_PI), u2 = fract(u1), um = fwidth(u1) <= fwidth(u2) ? u1 : u2; float streif = faser(vec2(um * 30. + f.now * .22, h * .9 + lage * .3)); c *= .80 + .40 * streif; // vom Wind gekaemmt
  float staub = glatt(.16, .0, h) * (1. - lage); c = mix(c, beschienen(f.wp, vec3(0., 0., 1.), vec3(.20, .18, .15)), staub * .55 * streif); a = max(a, staub * .8 * glatt(.25, .6, d + .2 * streif) * rand);
  float zuck = f.arg.y * glatt(.45, .85, ballen(f.wp * .012 + floor(f.now * 1.7) * 3.7)); vec4 o = deckung(c, a * f.c0.a * (.985 - .10 * lage)); return o + licht(vec3(.62, .74, 1.), zuck * a * (.35 + 1.6 * glatt(.62, .40, d)) * .9);
}
vec4 gbKranz(FxIn f) { // in den Stein geritzt: zwei Ringe, dazwischen acht Fadenzeichen, das Licht laeuft langsam um
  vec2 p = dreh(-f.arg.x) * f.uv; float r = length(p); if (r > 1.) return vec4(0.); vec2 u = pol(p); float lauf = .55 + .45 * sin((u.x - f.now * .06) * 2. * FX_PI), px = fwidth(r); float ring = strich(r - .93, .008) + strich(r - .72, .006), feld = (fract(u.x * 8.) - .5) * 2.; float knoten = strich(abs(feld * r * .39) + abs(r - .825) * 1.25 - .07, .008) + strich(abs(feld) - .86, .012) * step(.72, r) * step(r, .93); float speiche = strich(feld * r * .39, .005) * step(.40, r) * step(r, .70) * glatt(.40, .55, r);
  float m = klemm(ring + knoten + speiche) * (.55 + .45 * rausch(p * 6.)); vec4 o = deckung(tusche(f.c0.rgb), m * .45); return o + licht(hitze(f.c0.rgb, .6), (m * (.5 + .9 * lauf) + .10 * glatt(1., .2, r)) * f.glow * f.c0.a) + licht(f.c0.rgb, 0. * px);
}
vec4 gbRiss(FxIn f) { // ein heller Spalt, der sich von der Mitte her oeffnet; der Saum franst aus und glueht nach
  vec2 p = f.uv; float y = p.y * .5 + .5, auf_ = hinaus(f.t * 1.4, 3.), n = (wolke(vec3(p.y * 3., f.seed * 9., f.now * .4)) - .5) * .22 + (rausch(vec2(p.y * 9., f.seed)) - .5) * .06, w = auf_ * .62 * pow(klemm(sin(FX_PI * klemm(y))), .6), x = abs(p.x + n); float innen = glatt(w + .02, w - .06, x), saum = exp(-abs(x - w) / .035) * step(.02, w), aus = 1. - glatt(.35, 1., f.t), rand = glatt(1., .8, abs(p.x)) * glatt(1., .86, abs(p.y));
  vec3 bild = mix(vec3(1., .86, .58), f.c0.rgb, y); return (licht(bild, innen * aus * f.glow * (.22 + .4 * exp(-f.t * 7.))) + licht(hitze(f.c0.rgb, 1.), saum * aus * f.glow * .9)) * rand;
}
vec4 gbRauch(FxIn f) { // Rauchsaeule aus Schlot oder Krater: uv.x 0 unten bis 1 oben, uv.y quer. Von unten leuchtet die Glut hinein
  float h = f.uv.x, y = f.uv.y, k = .5 * f.mass.x / max(f.arg.y, 1.), steig = f.now * 5.5 / max(f.arg.y, 1.); vec3 q = vec3(y * (.45 + 1.05 * h), h * k * 2. - steig, f.seed * 11. + f.now * .02); q.x += .30 * (rausch(vec2(q.y * .8, f.seed * 7.)) - .5) * (1. + 2. * h);
  float a0 = ballen(q * 1.25) * .55 + ballen(q * vec3(2.9, 2.9, 2.) + 3.1) * .30 + rausch(q * 6.3) * .15, rand = 1. - y * y, dicht = a0 + rand * .78 - .62 - .46 * h * h; float a = glatt(.0, .40, dicht) * glatt(0., .025, h) * glatt(1., .72, h); if (a < .004) return vec4(0.);
  float a1 = ballen((q + vec3(.22, .10, 0.)) * 1.25) * .55 + ballen((q + vec3(.12, .06, 0.)) * vec3(2.9, 2.9, 2.) + 3.1) * .30, kante = clamp((a0 - a1 - .07) * 3.4 + .5, 0., 1.); vec3 n = normalize(f.n * sign(dot(f.n, f.v)) * .6 + f.ty * y * .8 + vec3(0., 0., .5) * (kante - .3));
  vec3 c = beschienen(f.wp, n, f.c0.rgb * (.55 + 1.5 * kante) * (.85 + .6 * h)); vec4 o = deckung(c, a * f.c0.a * (.96 - .25 * h)); return o + licht(vec3(1., .40, .07), a * f.c0.a * (exp(-h * 17.) * 1.2 + exp(-h * 5.) * .06) * (.25 + .9 * (1. - kante)) * (.85 + .15 * sin(f.now * 1.3 + f.seed * 20.)));
}
vec4 gbGewitter(FxIn f) { // stehendes Gewitter und treibende Baenke im Sturmreich: gebaut wie die Rauchsaeule, blaugrau, von innen zuckt Licht. arg.y Zucken 0..1, plus 2 fuer eine Bank
  float bank = step(1.5, f.arg.y), zuck = f.arg.y - 2. * bank, h = f.uv.x, y = f.uv.y, k = mix(2.1, .75, bank), dreh = f.now * .05 * (1. + f.seed); vec3 q = vec3(y * (.8 + .5 * h) + dreh * 1.6, h * k * 2. - f.now * .03, f.seed * 11. + f.now * .015);
  float a0 = ballen(q * 1.15) * .55 + ballen(q * vec3(2.7, 2.7, 2.) + 3.1) * .30 + rausch(q * 6.1) * .15, rand = 1. - y * y, oben = bank > .5 ? glatt(1., .55, h) : glatt(1., .86, h), dicht = a0 + rand * .80 - .62; float a = glatt(.0, .34, dicht) * glatt(0., .10, h) * oben * glatt(0., .30, rand); if (a < .004) return vec4(0.);
  float a1 = ballen((q + vec3(.22, .12, 0.)) * 1.15) * .55 + ballen((q + vec3(.12, .06, 0.)) * vec3(2.7, 2.7, 2.) + 3.1) * .30, kante = clamp((a0 - a1 - .07) * 3.6 + .5, 0., 1.); vec3 n = normalize(f.n * sign(dot(f.n, f.v)) * .6 + f.ty * y * .8 + vec3(0., 0., .5) * (kante - .3));
  vec3 c = beschienen(f.wp, n, f.c0.rgb * (.45 + 1.25 * kante) * (.75 + .5 * h)); vec4 o = deckung(c, a * f.c0.a * .97); float herd = glatt(.42, .0, abs(h - .30 - .4 * fract(f.seed * 7.3 + floor(f.now * 1.7) * .37))) * rand, ader = pow(1. - abs(2. * rausch(q * 2.3 + 7.) - 1.), 9.);
  return o + licht(vec3(.42, .66, 1.), a * f.c0.a * (zuck * herd * (.35 + 2.2 * ader) + .035 * (1. - kante))); }
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return gbSturm(f);
    case 1: return gbKranz(f);
    case 3: return gbRauch(f);
    case 4: return gbGewitter(f);
    default: return gbRiss(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
