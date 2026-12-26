// Gebiete: 0 Sturmwand vor verschlossenem Land (arg.x Lage 0 vorn, 1 hinten; arg.y Wetterleuchten), 1 Lichtkranz im Stein ums Rastlicht (arg.x Richtung), 2 Riss in der Wand, wenn ein Tor aufgeht
// schau: 0 Strip, 1 Decal 2.2, 2 Plane 20
float gbWolke(vec3 q, float lage) { return ballen(q * .034 + lage * 7.3) * .50 + ballen(q * .092 + vec3(3.1, 0., 5.)) * .30 + rausch(q * .27) * .20; }
vec4 gbSturm(FxIn f) { // Wolken im Raum statt auf dem Band: das Band darf sich mit dem Auge verschieben, ohne dass die Wand schwimmt
  float h = f.uv.y * .5 + .5, lage = -f.arg.x; vec3 zug_ = vec3(3.1, 1.9, -1.2) * f.now * (1. + .5 * lage), q = f.wp + zug_; q.z *= 1.35; q.xy += 9. * (vec2(rausch(f.wp.xy * .021 + f.now * .05), rausch(f.wp.yx * .021 - f.now * .04)) - .5);
  float d = gbWolke(q, lage), rand = glatt(0., .035, f.uv.x) * glatt(1., .965, f.uv.x), oben = pow(h, 1.7); float dicht = d + .46 - oben * (.86 - .10 * lage) - (1. - rand) * .55; float a = glatt(.26, .50, dicht); if (a < .004) return vec4(0.);
  vec3 L = uLicht, sx = f.tx; float d1 = gbWolke(q + vec3(L.xy, L.z * 1.35) * 7., lage), d2 = gbWolke(q + sx * 5., lage), d3 = gbWolke(q + vec3(0., 0., 6.), lage); vec3 n = normalize(f.n * sign(dot(f.n, f.v)) * .55 + sx * (d - d2) * 3.2 + vec3(0., 0., 1.) * (d - d3) * 3.2 + vec3(0., 0., .15));
  float tief = exp(-max(d1 - d + .10, 0.) * 7.) , bauch = glatt(.30, .75, dicht); vec3 grund = mix(f.c0.rgb, f.c0.rgb * 2.6 + .05, glatt(.25, .95, h) * (.35 + .65 * tief)); vec3 c = beschienen(f.wp, n, grund * (.45 + .85 * tief) * (1. - .45 * bauch));
  float streif = faser(vec2(dot(f.wp.xy, sx.xy) * .012 + f.now * .22, h * .9 + lage * .3)); c *= .80 + .40 * streif; // vom Wind gekaemmt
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
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return gbSturm(f);
    case 1: return gbKranz(f);
    default: return gbRiss(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
