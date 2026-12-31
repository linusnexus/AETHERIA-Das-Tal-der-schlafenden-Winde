// Pinsel: Werkzeuge fuer alle Effektzeichnungen. Tusche deckt, Licht leuchtet, Faden haelt beides zusammen.
// Eine Zeichnung entsteht in Lagen, von unten nach oben, alles vormultipliziert:
//   vec4 o = deckung(tusche(c), .6 * m);              // dunkler Grund: haelt das Licht auf heller Wiese lesbar
//   o = ueber(glimmen(c, x, f.glow), o);              // Licht darueber. Es deckt mit, sonst wird es vor hellem Himmel weiss
//   o = ueber(licht(hitze(c, 1.), kern * f.glow), o); // nur kleine Kerne leuchten ohne zu decken
//   return o;
// Kartenarten: Karte uv -1..1. Band x 0..1 laengs (1 = frische Spitze), y -1..1 quer. Rund x 0..1 Umfang, y -1..1 Breite oder 0..1 Hoehe.
#define FX_PI 3.14159265
#define F_CARD 0
#define F_PLANE 1
#define F_BEAM 2
#define F_TUBE 3
#define F_DOME 4
#define F_BALL 5
#define F_CONE 6
#define F_RING 7
#define F_WALL 8
#define F_ARC 9
#define F_DECAL 10
#define F_STRIP 100
#define F_MOTE 101
uniform sampler2D uFaser, uRauch1, uRauch2; // Tafeln aus tafeln.js
uniform highp sampler3D uRaum; uniform vec4 uBogen;
#include <rauschen>
#include <AeAmbient>
#ifdef ECKEN
#include <schattenecke>
#else
#include <schatten>
#endif
uniform vec4 uFxLampe[24]; uniform int uFxLampen;   // die zwoelf staerksten Lichter: Ort + Reichweite, Farbe
float fxSonne = 1.;                                  // Sonne an dieser Stelle 0..1, setzt der Zeichner vor look()
#define SONNENLICHT (uSonneC * fxSonne)
#define HIMMELSLICHT AeAmbient(.8, uWolken, uNacht, uWelt)

struct FxIn {
  vec2 uv; float t; float age, life, seed, glow, now; vec4 c0, c1, arg; vec3 wp, n, v; float weich;
  vec2 mass;    // wahre Groesse in Metern: laengs oder Umfang, quer oder Hoehe. Damit Borsten bei jeder Groesse gleich fein bleiben
  int form;     // F_...: auf welchem Netz gezeichnet wird
  vec3 tx, ty;  // Richtungen von uv.x und uv.y in der Welt
  vec3 tag;     // Teilchen: Licht der Szene an dieser Stelle (kLit), sonst 1
};

// ------------------------------------------------------------------ Grundrechnen
float klemm(float x) { return clamp(x, 0., 1.); }
float ramp(float a, float b, float x) { return clamp((x - a) / (b - a), 0., 1.); }               // gerade 0..1
float glatt(float a, float b, float x) { float t = clamp((x - a) / (b - a), 0., 1.); return t * t * (3. - 2. * t); } // weich, a > b erlaubt: glatt(1., .8, r)
float puls(float a, float b, float c, float d, float x) { return glatt(a, b, x) * (1. - glatt(c, d, x)); } // auf, halten, ab. puls(0., .1, .6, 1., f.t)
float hinaus(float t, float k) { return 1. - pow(1. - klemm(t), k); }                             // schnell los, langsam aus. hinaus(f.t, 3.)
mat2 dreh(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }                    // uv = dreh(f.now) * f.uv
vec2 pol(vec2 p) { return vec2(atan(p.y, p.x) / (2. * FX_PI) + .5, length(p)); }                 // x Winkel 0..1, y Abstand
uint fxMix(uint h) { h ^= h >> 15u; h *= 0x2C1B3C6Du; h ^= h >> 12u; h *= 0x297A2D39u; h ^= h >> 15u; return h; }
float zufall(float n) { return float(fxMix(uint(int(floor(n * 16. + .5))) * 0x9E3779B1u + 0x27D4EB2Fu) >> 8u) / 16777216.; } // fester Zufall je Nummer
float zufall(vec2 p) { ivec2 i = ivec2(floor(p + .5)); return float(fxMix(uint(i.x) * 0x9E3779B1u + uint(i.y) * 0x85EBCA77u + 0x165667B1u) >> 8u) / 16777216.; }
vec2 zufall2(vec2 p) { return vec2(zufall(p), zufall(p + vec2(37., 113.))); }

// ------------------------------------------------------------------ Rauschen aus Tafeln: Rang 0..1, die Schwelle t deckt den Anteil t der Flaeche. Eine Zelle je Einheit
float rausch(vec2 p) { return texture(uFaser, p * .25).r; }                                        // weiche Flecken mit feinem Korn
float rausch(vec3 p) { return texture(uRaum, p * .25).g; }                                         // weich, im Raum: rausch(vec3(f.uv * 2., f.now))
float ballen(vec3 p) { return texture(uRaum, p * .25).r; }                                         // gebauscht wie Rauch
float wolke(vec3 p) { return texture(uRaum, p * .25).r * .62 + texture(uRaum, p * .61 + .37).r * .26 + texture(uRaum, p * 1.43 + .71).r * .12; }
float faser(vec2 p) { return texture(uFaser, p).g; }                                               // Borsten laengs x. Ein Pinsel nimmt rund .2 der Hoehe: faser(vec2(x * .3, y * .1 + saat))
float adern(vec2 p, float w) { float d = texture(uFaser, p * .1667).b; return 1. - glatt(w * .35, w, d); } // helle Linien, w .05 bis .3
float sprung(vec2 p) { return texture(uFaser, p * .08333).a; }                                     // 0 auf der Bruchkante, 1 mitten in der Scherbe. Eine Scherbe je Einheit
vec2 wirbel(vec2 p, float t) { return vec2(texture(uRaum, vec3(p * .25, t * .05)).b, texture(uRaum, vec3(p * .25 + .37, t * .05)).a) - .5; } // verzieht Karten: uv += .3 * wirbel(uv * 2., f.now)

// ------------------------------------------------------------------ Kanten und Linien
float strich(float d, float w) { float a = max(fwidth(d), 1e-5); return 1. - smoothstep(w - a * .5, w + a, abs(d)); }  // Linie mit Halbbreite w, nie duenner als ein Bildpunkt: strich(f.uv.y, .02)
float flaeche(float d) { float a = max(fwidth(d), 1e-5); return smoothstep(-a * .6, a * .6, d); }                    // innen d > 0
float schein(float d, float w) { d /= w; return exp(-d * d); }                                                       // Lichthof um eine Linie
float hof(float d, float w) { d = abs(d) / w; return 1. / (1. + d * d * d) * klemm(1.6 - d * .16); }                 // Lichthof mit langem Auslauf fuer Kerne
float rand(FxIn f) { return pow(1. - klemm(abs(dot(f.n, f.v))), 2.2); }                                              // Saum von Kugel, Kuppel, Roehre

// ------------------------------------------------------------------ Farbe und Lagen
vec3 tusche(vec3 c) { float m = max(max(c.r, c.g), max(c.b, 1e-3)); return mix(vec3(.020, .016, .026), c / m * vec3(.050, .040, .065), .6); } // dunkles Eigenviolett der Farbe, nie reines Schwarz
vec3 hitze(vec3 c, float x) { float m = max(max(c.r, c.g), max(c.b, 1e-3)); vec3 h = c / m, tief = h * h * .50 + h * .05, kern = pow(h, vec3(.38)) * 1.15; x = klemm(x); return m * (x < .55 ? mix(tief, h, x / .55) : mix(h, kern, (x - .55) / .45)); } // 0 dunkel und satt, .55 volle Farbe, 1 heller Kern: Orange wird Gold, Blau wird Eis, nie Weiss
vec4 licht(vec3 c, float m) { return vec4(c * max(m, 0.), 0.); }                                    // leuchtet, deckt nicht
vec4 deckung(vec3 c, float a) { a = klemm(a); return vec4(c * a, a); }                              // deckt, leuchtet nicht
vec4 ueber(vec4 oben, vec4 unten) { return oben + unten * (1. - oben.a); }
vec4 farbe(FxIn f, float x) { return mix(f.c0, f.c1, klemm(x)); }                                   // vom Anfang zum Ende
vec4 glimmen(vec3 c, float x, float glow) { x = klemm(x); return vec4(hitze(c, x) * (glow * x * (.40 + .90 * x * x)), .82 * glatt(0., .75, x)); } // ein Mass x 0..1 -> Licht mit heissem Kern, das seinen Grund mit abdeckt
vec4 glut(vec3 c, float heiss, float m, float kraft) { m = klemm(m); return vec4(hitze(c, heiss) * (kraft * m), m * .92); } // Flaeche m aus reiner Glut: heiss 0..1, kraft um 1 satt, ab 4 blendend
vec3 beschienen(vec3 wp, vec3 n, vec3 c) { // Licht der Szene auf Rauch, Staub, Eis: Sonne umlaufend, Himmel, Boden, nahe Lichter
  float s = dot(n, uLicht) * .5 + .5; vec3 l = SONNENLICHT * s * s + AeAmbient(n.z, uWolken, uNacht, uWelt), z = vec3(0.); for (int i = 0; i < uFxLampen; ++i) { vec3 d = uFxLampe[i * 2].xyz - wp; float r = uFxLampe[i * 2].w, q = dot(d, d), k = klemm(1. - q / (r * r)); z += uFxLampe[i * 2 + 1].rgb * k * k / (1. + q * .35) * (dot(n, d) / sqrt(q + .01) * .5 + .5); } float m = max(max(z.r, z.g), z.b); return c * (l + z * (m > 1.2 ? (2.2 - exp(1.2 - m)) / m : 1.)); }

float wuchs(FxIn f, float tempo) { return f.life > 0. ? hinaus(f.age * tempo + .03, 2.4) : f.t > 0. ? f.t : 1.; } // Wachstum am Boden: geborene Formen nach Alter, gehaltene (hold) nach age01, 0 heisst fertig

// ------------------------------------------------------------------ Pinselzug
// Deckung eines Zugs auf einer Bandkarte. trocken 0 satt bis 1 fast leer, m = f.mass. zug(f.uv, f.mass, .2 + .7 * f.t, f.seed)
float borsten(vec2 uv, vec2 m, float saat) { float k = clamp(m.x / max(m.y, .02) * .11, .12, 6.); return faser(vec2(uv.x * k + saat * 5.3, uv.y * .085 + saat * 3.7)); }
float zug(vec2 uv, vec2 m, float trocken, float saat) { float b = borsten(uv, m, saat), y = abs(uv.y), e = 1. - y * y * y; float w = trocken * 1.15 + (1. - e) * .75; return glatt(w - .10, w + .08, b + e * .15) * glatt(1., .90, y); }
float zerfall(float m, float t, vec2 p) { float n = rausch(p); return m * glatt(t * 1.3 - .30, t * 1.3, n + (1. - t) * .02); } // loest eine Flaeche mit weicher Kante auf, t 0..1

// ------------------------------------------------------------------ Faden: n Straehnen winden sich umeinander. x Kern, y Hof, z vorn 1 / hinten 0
vec3 faeden(vec2 uv, int n, float wind, float weite, float dick, float phase) { vec3 o = vec3(0.); float vorn = -9.; for (int i = 0; i < n; ++i) { float a = (uv.x * wind + float(i) / float(n)) * 2. * FX_PI + phase, y = sin(a) * weite, z = cos(a), d = abs(uv.y - y), k = strich(d, dick * (.8 + .25 * z)); o.y = max(o.y, schein(d, dick * 4.5)); if (k > .01 && z > vorn) { vorn = z; o.x = mix(o.x * (1. - k), 1., k) * (z * .3 + .7); o.z = z * .5 + .5; } } return o; }
// Gewebe: ein Faden je Einheit in beide Richtungen, abwechselnd oben und unten. x Deckung, y Helligkeit (Rundung und Kreuzung), z 0 Kette / 1 Schuss
vec3 gewebe(vec2 p, float dick) { vec2 i = floor(p), q = fract(p) - .5; float g = mod(i.x + i.y, 2.) * 2. - 1., aa = max(max(fwidth(p.x), fwidth(p.y)), 1e-4), fern = glatt(.35, .8, aa); float a = 1. - smoothstep(dick - aa * .5, dick + aa, abs(q.x)), b = 1. - smoothstep(dick - aa * .5, dick + aa, abs(q.y)); float ha = g * cos(q.y * FX_PI), hb = -g * cos(q.x * FX_PI), ra = 1. - q.x * q.x / (dick * dick) * .6, rb = 1. - q.y * q.y / (dick * dick) * .6; bool oben = a * (ha + 2.) >= b * (hb + 2.); vec3 o = oben ? vec3(max(a, b), ra * (.68 + .32 * ha), 0.) : vec3(max(a, b), rb * (.68 + .32 * hb), 1.); return mix(o, vec3(klemm(dick * 3.2), .7, .5), fern); }

// ------------------------------------------------------------------ Blitz: gezackte Mittellinie, dazu Aeste. Beide Abstaende in Einheiten der halben Breite
float zacken(float x, float saat) { float i = floor(x), f = x - i; return mix(zufall(i + saat * 61.), zufall(i + 1. + saat * 61.), f) - .5; } // gerade Stuecke mit Knicken
float blitzlinie(float x, float zahl, float rauh, float saat) { float e = klemm(x * 8.) * klemm((1. - x) * 8.); return (zacken(x * zahl, saat) * 1.25 + zacken(x * zahl * 2.7, saat + 3.) * .55 + zacken(x * zahl * 7.1, saat + 7.) * .22) * rauh * e; }
vec2 blitz(vec2 uv, float zahl, float rauh, float saat) { float m = uv.y - blitzlinie(uv.x, zahl, rauh, saat), n = 9.; for (int k = 0; k < 4; ++k) { float fk = float(k), a = .12 + .2 * fk + zufall(fk + saat * 91.) * .12, l = .10 + .16 * zufall(fk + saat * 47.), s = zufall(fk * 3. + saat * 29.) < .5 ? -1. : 1., u = (uv.x - a) / l; if (u < 0. || u > 1.) continue; float y = blitzlinie(a, zahl, rauh, saat) + s * u * (.45 + .35 * zufall(fk + saat * 13.)) + zacken(u * 5., saat + fk) * .16 * u; n = min(n, abs(uv.y - y) + u * .02); } return vec2(m, n); }

// ------------------------------------------------------------------ Flamme: Karte x -1..1, y 0 unten bis 1 oben. x Hitze 0..1, y Russ am Saum
vec2 flamme(vec2 p, float zeit, float saat) { float y = klemm(p.y); vec2 z = wirbel(vec2(p.x * 1.4 + saat * 9., p.y * 1.6 - zeit * 1.7), zeit * 3. + saat * 40.); float x = p.x + z.x * (.25 + y * 1.35) + sin(zeit * 5. + saat * 30. + y * 4.) * .08 * y; float b = sqrt(max(y + .02, 0.)) * pow(max(1. - y, 0.), .75) * 1.28 + .02; float n = wolke(vec3(x * 1.7 + saat * 7., p.y * 1.5 - zeit * 2.3, zeit * .8 + saat * 5.)); float h = 1. - abs(x) / max(b, .02) + (n - .52) * (1.05 + y * .9) - y * .28; h *= glatt(-.02, .08, p.y); return vec2(klemm(h * 1.15), glatt(-.32, -.02, h) * (1. - glatt(.02, .22, h)) * y); }

// ------------------------------------------------------------------ Rune: Zeichen aus einem Webknoten, Karte -1..1. Gibt den Abstand zur Linie. strich(rune(p, 4.), .06)
float strecke(vec2 p, vec2 a, vec2 b) { vec2 q = p - a, d = b - a; return length(q - d * klemm(dot(q, d) / dot(d, d))); }
float rune(vec2 p, float nr) { float h1 = zufall(nr * 7. + 1.), h2 = zufall(nr * 7. + 2.), h3 = zufall(nr * 7. + 3.), h4 = zufall(nr * 7. + 4.); float d = strecke(p, vec2(-.05, -.85), vec2(-.05, .85)); vec2 a = vec2(-.05, h1 < .5 ? .8 : .25), b = vec2(h2 < .5 ? .55 : .42, h1 < .5 ? .25 : .75); d = min(d, strecke(p, a, b)); d = min(d, strecke(p, b, vec2(h3 < .5 ? -.05 : .5, h3 < .5 ? -.15 : -.35))); if (h4 < .6) d = min(d, strecke(p, vec2(-.55, h2 * .6 - .5), vec2(-.05, h3 * .5 - .1))); if (h4 > .35) d = min(d, abs(length(p - vec2(h1 < .5 ? .28 : -.36, h4 < .7 ? -.55 : .52)) - .17)); return d; }

// ------------------------------------------------------------------ Bodenbilder, Karte -1..1
// Risse: Strahlen, die sich verzweigen, in der Mitte zersplittert. x Tiefe der Fuge 0..1, y Hof um die Fuge, z Abstand 0..1 laengs. r: wie weit der Riss schon laeuft
vec3 risse(vec2 p, float r, float saat) { float R = length(p), A = atan(p.y, p.x) + saat * 40.; vec2 v = wirbel(p * 2.1 + saat * 17., saat * 90.); float N = 7. + floor(saat * 4.99), best = 9., hof_ = 9.; for (int k = 0; k < 2; ++k) for (int q = 0; q < 2; ++q) { float n = N * (k == 0 ? 1. : 2.), z = A / (2. * FX_PI) * n + float(k) * .5 + v.x * (k == 0 ? .55 : 1.0) * (.3 + R); float i = floor(z) + float(q), h = zufall(vec2(mod(i, n) + float(k) * 31., saat * 255.)), l = (k == 0 ? mix(.62, 1.02, h) : mix(.18, .66, h)) * r, ab = (z - i - (h - .5) * .55) / n * 2. * FX_PI * R; float knick = (zacken(R * 9. + h * 17., h) * .10 + zacken(R * 21., h + 5.) * .045) * klemm(R * 3.); ab = abs(ab + knick); float w = (k == 0 ? .034 : .018) * pow(klemm(1. - R / l), .7) * (.7 + .6 * h); if (R < l) { best = min(best, ab / max(w, 1e-4)); hof_ = min(hof_, ab / (w * 3.5 + .02)); } }
  float s = sprung(p * 4.2 + saat * 23.), kr = glatt(.46, .12, R / max(r, .01)); float sp = s / max(.10 * kr, 1e-3); if (kr > .01) { best = min(best, sp); hof_ = min(hof_, s / (.4 * kr + .02)); } float aa = max(fwidth(best), 1e-3); return vec3(1. - smoothstep(1. - aa, 1. + aa, best), 1. / (1. + hof_ * hof_ * 2.), R); }
// Eisblumen: Faecher aus Wedeln. x Linie, y Flaeche des Wedels, z Abstand zur Wachstumsfront
vec3 frost(vec2 p, float r, float saat) { float R = length(p), A = atan(p.y, p.x) / (2. * FX_PI) + saat; vec2 v = wirbel(p * 1.6 + saat * 11., saat * 70.); float N = 7. + floor(saat * 3.99), z = A * N, i = floor(z), h = zufall(vec2(mod(i, N), saat * 255.)), l = r * mix(.70, 1.0, h); float a = (z - i - .5) / N * 2. * FX_PI + v.x * .35 + (h - .5) * .2; vec2 q = vec2(cos(a), abs(sin(a))) * R; float w = 1. - R / max(l, .001); float d1 = q.y; float sp = .085, s = (q.x - q.y * .62) / sp, e = abs(fract(s) - .5) * sp, len = (.10 + .30 * klemm(q.x / max(l, .001))) * klemm(w * 2.2); float d2 = q.y < len ? .5 * sp - e : 9.; vec2 c = vec2(q.y * 1.18, abs(fract(s + .5) - .5) * sp); float s2 = (c.x - c.y * .7) / .030, d3 = (q.y < len && c.y < .030) ? abs(fract(s2) - .5) * .030 : 9.; float aa = max(fwidth(R), 1e-3); float k = max(1. - smoothstep(.006, .006 + aa * 1.5, d1), max(.85 * (1. - smoothstep(.0045, .0045 + aa * 1.5, d2)), .5 * (1. - smoothstep(.003, .003 + aa * 1.5, abs(.015 - d3))) * step(d3, 1.))); return vec3(k * step(0., w), glatt(-.02, .10, len - q.y) * glatt(0., .12, w), w); }
// Ranken: gewundene Triebe mit Dornen und Blaettern. x Trieb (rund: Helligkeit), y Blatt, z Abstand zur wachsenden Spitze
vec3 ranken(vec2 p, float r, float saat) { float R = length(p) + 1e-4; vec3 o = vec3(0., 0., 1.); for (int k = 0; k < 2; ++k) { float fk = float(k), dir = k == 0 ? 1. : -1., N = k == 0 ? 5. : 4.; float A = atan(p.y, p.x) / (2. * FX_PI) + saat + fk * .13, spi = dir * (.17 * log(R * 6. + .25) + .055 * sin(R * 14. + saat * 40. + fk * 2.)); float z = (A + spi) * N, i = floor(z + .5), h = zufall(vec2(mod(i, N) + fk * 9., saat * 255.)), l = r * mix(.68, 1., h); if (R > l) continue; float d = (z - i) / N * 2. * FX_PI * R * .82, w = .040 * pow(1. - R / l, .55) + .009, rund = klemm(1. - d * d / (w * w)); float b = 1. - smoothstep(w, w + max(fwidth(d), 1e-3), abs(d)); if (b > .01) o = vec3(max(o.x, b * (.35 + .65 * sqrt(rund))), o.y, min(o.z, 1. - R / l));
    float s = R * 9. + h * 5., j = floor(s), u = fract(s) - .5, seite = mod(j, 2.) * 2. - 1.; float dd = d * seite; vec2 q = vec2(u / 9., dd - w * .8); if (dd > 0. && R < l * .84) { float zart = pow(1. - R / l, .4), dorn = .022 * zart * (1. - klemm(q.y / (.045 * zart))); if (q.y < .045 * zart && abs(q.x - q.y * .35) < dorn * .55) o.x = max(o.x, .8); vec2 bl = dreh(-.6) * (q - vec2(.0, .012)); bl /= .085 * (.5 + .7 * h); float blatt = bl.y > 0. && bl.y < 1. ? .36 * sin(bl.y * FX_PI) * (1. - bl.y * .35) - abs(bl.x) : -1.; if (mod(j, 3.) < 1. && blatt > 0. && R < l * .9) o.y = max(o.y, .45 + .55 * smoothstep(0., .1, blatt) - .35 * (1. - smoothstep(0., .035, abs(bl.x)))); } } return o; }
float kaustik(vec2 p, float t) { p += .55 * wirbel(p * .6, t * 6.); float a = sprung(p + vec2(t * .22, 0.)), b = sprung(p * .83 + vec2(3.1, -t * .19)); return pow(klemm(1. - min(a, b) * 1.7), 3.); } // Lichtnetz unter Wasser

// ------------------------------------------------------------------ Rauchballen aus dem Bogen: Karte -1..1. x Rechts-, y Oben-, z Gegenlicht, w Deckung
struct Ballen { vec4 a, b; };
Ballen ballenBild(vec2 uv, float ph, float art) { ph = klemm(ph) * (uBogen.x - 1.); float i = floor(ph), k = ph - i; vec2 q = vec2(uv.x * .5 + .5, .5 - uv.y * .5) * .97 + .015, z = vec2(1. / uBogen.x, 1. / uBogen.y); float s = floor(mod(art, uBogen.y)); vec2 u0 = (vec2(i, s) + q) * z, u1 = (vec2(min(i + 1., uBogen.x - 1.), s) + q) * z; Ballen o; o.a = mix(texture(uRauch1, u0), texture(uRauch1, u1), k); o.b = mix(texture(uRauch2, u0), texture(uRauch2, u1), k); return o; }
