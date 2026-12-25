// Letzter Saeumer: 0 Schlinge (Strick am Boden, arg.x wie weit er schon liegt), 1 Litzen (Spur von Haken und Laterne), 2 frei, 3 Lampenkreis (t wie weit abgebrannt, arg.x 1 Kuppel), 4 Totenfeuer (arg.x Kaelte), 5 Huf, 6 Nebelleib, 7 Hakenriss (laengs u)
// schau: 0 Decal 2.2, 1 Strip, 3 Decal 2.2, 4 Card 1, 5 Decal 1, 6 Ball 1, 7 Decal 2
vec4 sdSeil(vec2 uv, float gang, float m, FxIn f) { // gedrehter Strick mit Tuscheschatten, uv.x laengs in Umlaeufen, uv.y quer -1..1
  vec3 z = faeden(vec2(uv.x, uv.y), 3, gang, .42, .20, f.now * 2.2); vec4 o = deckung(vec3(.016, .020, .020), glatt(1.5, .55, abs(uv.y)) * m * .85); return ueber(glut(f.c0.rgb, .30 + .60 * z.z, z.x * m, f.glow * .8), o) + licht(f.c0.rgb, z.y * m * .28 * f.glow);
}
vec4 sdSchlinge(FxIn f) {
  if (f.form != F_DECAL) { float u = f.uv.x, aus = f.life > 1.01 ? 1. - f.t : 1.; return sdSeil(vec2(u, f.uv.y * 1.2), 14., aus * f.c0.a, f); }
  vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x) / (2. * FX_PI) + .5, voll = klemm(f.arg.x), alt = f.life > 0. ? f.t : 0.; float liegt = glatt(voll * 1.04, voll * 1.04 - .04, fract(a + f.seed)), b = .055, y = (r - .86 - .012 * sin(a * 31. + f.seed * 9.)) / b; float aus = 1. - glatt(.45, 1., alt), m = liegt * aus * f.c0.a;
  vec4 o = deckung(vec3(.018, .022, .022), glatt(.98, .55, r) * glatt(.10, .7, r) * (.20 + .45 * glatt(.4, .7, wolke(vec3(p * 2.6, f.seed * 7.)))) * voll * aus * f.c0.a); if (abs(y) < 1.7) o = ueber(sdSeil(vec2(a, y), 34., m, f), o); // dunkler Grund und der Strick
  float knoten = length(p - vec2(cos((voll - f.seed - .5) * 2. * FX_PI), sin((voll - f.seed - .5) * 2. * FX_PI)) * .86); o += licht(f.c0.rgb, schein(knoten, .09) * f.glow * step(voll, .98) * aus * 1.4); float zug_ = strich(abs(fract(a * 18. + r * .8) - .5) * r * .34, .007) * glatt(.18, .4, r) * glatt(.80, .70, r) * voll; return ueber(glimmen(f.c0.rgb, zug_ * m * .75, f.glow * .9), o);
}
vec4 sdLitzen(FxIn f) { // drei bis vier gezwirnte Straehnen ueber einem trockenen Tuschezug, vorn heiss
  bool band = f.form == F_STRIP; float s = f.uv.x, y = f.uv.y, w = band ? pow(klemm(s), .55) : pow(klemm(sin(FX_PI * klemm(s))), .55); if (w < .03) return vec4(0.); if (band) y /= w; else y = 1. - (1. - (y * .5 + .5)) / w * 2.; if (abs(y) > 1.25) return vec4(0.); float alt = band ? 1. - s : f.t, laenge = max(f.mass.x, .6);
  float n = wolke(vec3(s * laenge * .5, y * 1.6, f.seed * 9. + f.now * .4)), fr = faser(vec2(s * laenge * .07 + f.seed * 5., y * .20 + f.seed * 3.)); vec3 z = faeden(vec2(s, y), 4, laenge * .22, .62, .085, f.now * 6.); float leib = glatt(1.1, .5, abs(y) + .5 * (n - .5)) * glatt(alt * 1.25 - .28, alt * 1.25 + .16, fr * .6 + n * .4), kante = schein(y - .80, .13) * (1. - alt) ;
  vec4 o = deckung(vec3(.016, .022, .024), leib * .80 * f.c0.a); o = ueber(glut(f.c0.rgb, .35 + .6 * z.z * (1. - alt), z.x * leib * f.c0.a, f.glow * .75), o); o += licht(f.c0.rgb, (z.y * .22 * leib + fr * fr * leib * .45) * f.glow * f.c0.a * (1. - .5 * alt)); return o + licht(hitze(f.c0.rgb, 1.), kante * f.glow * 1.3 * f.c0.a);
}
vec4 sdLampe(FxIn f) {
  if (f.form != F_DECAL) { float h = f.uv.y, r = rand(f), n = wolke(f.wp * .8 + vec3(0., 0., -f.now * .5)); return licht(f.c0.rgb, (r * .55 + glatt(.35, 0., h) * .5) * (.3 + .9 * n) * f.c0.a * f.glow); }
  vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x) / (2. * FX_PI) + .5, rest = 1. - klemm(f.t), n = wolke(vec3(p * 2.4, f.now * .25)); float m = glatt(1., .93, r); vec4 o = deckung(vec3(.34, .20, .035), m * .26 * f.c0.a) + licht(f.c0.rgb, m * (.10 + .30 * glatt(.9, 0., r)) * (.6 + .6 * n) * f.c0.a);
  float ring_ = strich(r - .945, .020), uhr = step(a, rest); o = ueber(deckung(vec3(.03, .022, .012), glatt(.075, .03, abs(r - .945)) * .8 * f.c0.a), o); o = ueber(glut(f.c0.rgb, .55 + .45 * uhr, ring_ * (.18 + .82 * uhr) * f.c0.a, f.glow * 1.5), o); o += licht(f.c0.rgb, schein(r - .945, .05) * uhr * f.glow * .5 * f.c0.a); // der Rand brennt ab wie eine Lunte
  float kopf = length(p - .945 * vec2(cos((rest - .5) * 2. * FX_PI), sin((rest - .5) * 2. * FX_PI))); o += licht(vec3(1., .85, .5), hof(kopf, .035) * f.glow * f.c0.a); float strahl = strich(abs(fract(a * 24.) - .5) * r * .26, .010) * puls(.50, .56, .80, .87, r); return ueber(glimmen(f.c0.rgb, strahl * .7 * f.c0.a, f.glow), o);
}
vec4 sdFeuer(FxIn f) {
  vec2 p = f.uv; p.y = p.y * .5 + .5; float aus = f.life > 1.01 ? glatt(1., .6, f.t) * glatt(0., .06, f.t) : 1.; vec2 z = flamme(vec2(p.x * 1.25, p.y / max(.25 + .75 * aus, .1)), f.now + f.seed * 13., f.seed); float h = z.x * f.c0.a * aus; vec3 saum = mix(f.c0.rgb * vec3(1., .55, .25), vec3(.10, .62, .58), klemm(f.arg.x)); vec3 c = mix(saum, f.c0.rgb, glatt(.10, .55, h));
  return ueber(glut(c, .30 + .75 * h, glatt(.03, .35, h), f.glow * (.55 + .75 * h)), deckung(vec3(.02, .025, .022), z.y * .6 * aus * f.c0.a)) + licht(f.c0.rgb, schein(length(f.uv + vec2(0., .35)), .55) * .16 * f.glow * aus * f.c0.a);
}
vec4 sdHuf(FxIn f) { vec2 p = f.uv; float aus = 1. - glatt(.5, 1., f.t), r = length(p * vec2(1., 1.25)), a = atan(p.y, p.x); float eisen = glatt(.22, .12, abs(r - .56)) * step(abs(a), 2.45), tief = glatt(.62, .40, r); return deckung(vec3(.030, .026, .020), (eisen * .9 + tief * .5) * aus) + licht(hitze(f.c0.rgb, .7), eisen * exp(-f.t * 4.) * f.glow * .9); }
vec4 sdNebel(FxIn f) { // Kugel aus ziehenden Schwaden, zum Rand hin dicht, in der Mitte frei: man sieht seine Gestalt und die Augen
  float a = atan(f.n.y, f.n.x), nv = klemm(abs(dot(f.n, f.v))); vec3 q = vec3(cos(a + f.now * .5) * 1.5, sin(a + f.now * .5) * 1.5, f.n.z * 2.1 - f.now * .22); float n = wolke(q), n2 = wolke(q * 2.3 + 3.); float t = n * .65 + n2 * .35, m = glatt(.47, .74, t) * glatt(.12, .46, nv) * (.16 + .84 * glatt(.86, .40, nv)) * glatt(1.05, .2, f.n.z); vec3 c = beschienen(f.wp, f.n, mix(f.c1.rgb * 3. + .05, f.c0.rgb * 1.15, glatt(.45, .75, t)));
  return deckung(c, m * .66 * f.c0.a);
}
vec4 sdRiss(FxIn f) { // aufgerissener Boden: Furche mit Wall, darin kaltes Licht, das verglimmt
  vec2 p = f.uv; float y = p.y * f.mass.x * .5, x = p.x, w = .30 * (1. - pow(abs(x), 3.)) + .02, k = (rausch(vec2(x * f.mass.x * .8, f.seed * 7.)) - .5) * .45 + zacken(x * f.mass.x * 1.3, f.seed) * .16; y += k; float aus = 1. - glatt(.55, 1., f.t), l = glatt(1., .85, abs(x)), tief = glatt(w, w * .35, abs(y)) * l, wall_ = schein(abs(y) - w * 1.35, .10) * l * (.4 + .9 * wolke(vec3(p * f.mass.x * .7, f.seed))), quer = strich(abs(fract(x * f.mass.x * .9 + y * .6) - .5) * 1.1, .05) * glatt(w * 3.6, w, abs(y)) * l * step(.45, zufall(floor(x * f.mass.x * .9 + y * .6) + f.seed * 40.));
  vec4 o = deckung(beschienen(f.wp, f.n, vec3(.13, .10, .072)), wall_ * .75 * aus); o = ueber(deckung(vec3(.018, .016, .014), max(tief, quer * .8) * .92 * aus), o); float g = exp(-f.t * 4.5); return o + licht(hitze(f.c0.rgb, .4 + .6 * g), (glatt(w * .55, 0., abs(y)) * l + quer * .3) * g * f.glow);
}
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return sdSchlinge(f);
    case 1: return sdLitzen(f);
    case 3: return sdLampe(f);
    case 4: return sdFeuer(f);
    case 5: return sdHuf(f);
    case 6: return sdNebel(f);
    default: return sdRiss(f);
  }
}
vec4 mote(int id, FxIn f) { return vec4(0.); }
