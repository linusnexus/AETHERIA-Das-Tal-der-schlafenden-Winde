// Muster: Vorlage fuer einen eigenen Effektsatz. Kopieren nach fx/<kennung>.glsl, ansehen mit effekte.html?schau=satz&satz=<kennung>. Anleitung: Docs/Web-Aufbau.md, Abschnitt 4.
// Die Zeile «schau» sagt dem Schauraum, auf welcher Form und wie gross er jede Zeichnung zeigt.
// schau: 0 Decal 2.2, 1 Dome 1.1, 2 Strip, 3 Ring 0.9, mote 0
vec4 msKreis(FxIn f) { // Aufkleber: ein Fadenkreis spinnt sich in den Boden. c0 Grund, c1 Glut
  vec2 p = f.uv; float r = length(p), a = atan(p.y, p.x) / (2. * FX_PI), w = wuchs(f, 2.2), heiss = glatt(1., .3, f.t), m = glatt(w, w - .10, r) * glatt(1., .93, r);
  float fleck = wolke(vec3(p * 3.4, f.seed * 9.)), speiche = strich(abs(fract(a * 24. + r * .5) - .5) * r * .26, .006) * glatt(.10, .3, r) * glatt(.74, .66, r); vec3 z = faeden(vec2(a, r - .80), 3, 9., .075, .013, f.now * .8);
  vec4 o = deckung(tusche(f.c0.rgb), m * glatt(.30, .62, fleck + (1. - r) * .25) * .80);                                        // dunkler Grund, damit das Licht auch am Tag traegt
  o = ueber(glimmen(f.c1.rgb, m * speiche * (.35 + .65 * fleck) * heiss, f.glow), o);                                          // Binnenform
  return ueber(glut(f.c1.rgb, .35 + .6 * z.z, m * z.x, f.glow * (.25 + heiss)), o) + licht(f.c1.rgb, m * z.y * .22 * heiss * f.glow); // Umriss und sein Hof
}
vec4 msGespinst(FxIn f) { // Kuppel aus Gewebe, die sich in Flocken aufloest
  vec3 g = gewebe(vec2(f.uv.x * 56., f.uv.y * 13.), .34); float s = rand(f), m = f.life > 0. ? zerfall(1., f.t, vec2(f.uv.x * 16., f.uv.y * 4.)) : 1.;
  return ueber(glimmen(mix(f.c0.rgb, f.c1.rgb, g.z), g.x * g.y * (.30 + .70 * s) * m, f.glow), deckung(tusche(f.c0.rgb), g.x * m * .55)) + licht(f.c0.rgb, s * s * m * .5 * f.glow);
}
vec4 msPeitsche(FxIn f) { // Band: zwei gezwirnte Straehnen auf einem trockenen Tuschestrich, x laeuft laengs
  vec3 z = faeden(f.uv, 2, 2.2, .34, .085, -f.now * 5.); float e = glatt(0., .12, f.uv.x);
  return ueber(glut(f.c0.rgb, .3 + .7 * z.z, z.x * e, f.glow), deckung(tusche(f.c0.rgb), zug(f.uv, f.mass, .35, f.seed) * e * .75)) + licht(f.c0.rgb, z.y * e * .25 * f.glow);
}
vec4 msKranz(FxIn f) { // Ring, dessen Aussenrand lift() zu Zacken hochzieht: y -1 innen, 1 aussen
  float u = f.uv.x * 14., b = faser(vec2(f.uv.x * 4., f.uv.y * .12 + f.seed)), y = f.uv.y * .5 + .5, aus = glatt(1., .55, f.t), m = glatt(0., .15, y) * glatt(1.02, .86, y + b * .18);
  return ueber(glut(mix(f.c0.rgb, f.c1.rgb, y), .9 - y * .7, m * (.35 + .65 * b) * aus, f.glow), deckung(tusche(f.c1.rgb), m * aus * .8)) + licht(f.c0.rgb, schein(fract(u) - .5, .06) * m * aus * .6 * f.glow);
}
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return msKreis(f);
    case 1: return msGespinst(f);
    case 2: return msPeitsche(f);
    default: return msKranz(f);
  }
}
vec4 mote(int id, FxIn f) { // Knoten: zwei Schlaufen und ein heller Punkt
  vec2 p = dreh(f.seed * 6.) * f.uv; float d = min(abs(length(p - vec2(.34, 0.)) - .30), abs(length(p + vec2(.34, 0.)) - .30)), e = puls(0., .1, .55, 1., f.t); vec3 c = mix(f.c0.rgb, f.c1.rgb, f.t);
  return glimmen(c, (schein(d, .10) + schein(length(p), .16)) * e, f.glow) + licht(c, schein(length(p), .5) * .12 * e * f.glow);
}
#define FX_LIFT
vec3 lift(int id, vec3 p, FxIn f) { // versetzt Ecken im Raum, hier nur Bild 3
  if (id != 3) return p; float y = f.uv.y * .5 + .5; return p + f.n * (y * y * f.mass.y * (.35 + .65 * abs(sin(f.uv.x * FX_PI * 14.))) * puls(0., .15, .5, 1., f.t));
}
