// Haar, Bart und Brauen (Kern: Aether/Hair.h). Das Netz traegt keine Farben, sondern Daten:
//   uv.x = Nummer der Straehne + quer 0..1      uv.y = Breite (0..15, je 3 mm) + 16 * Laenge (0..15, je 6 cm) + laengs 0..1 (mal .98)
//   c.rgb = Faserrichtung in Ruhelage (0..1)    c.a = Verdeckung
//   look: 0 Straehne, 1 Kappe auf der Kopfhaut (laengs = Abstand vom Haaransatz), 2 Stoppeln, 3 feines Haar, 4 Band, 5 Spange (bleibt Metall)
// arg (hairFx): x Ansatz, y Spitze, z Straehnen als 0xRRGGBB (Wurzel der Farbe), w = Grau 0..63 + 64 * Anteil Straehnen 0..63 + 4096 * Bandfarbe 0xRGB
uint haarKern(uint h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }
float haarZ(float a, float b) { return float(haarKern(uint(int(a)) * 0x9E3779B1u + uint(int(b)) * 0x85EBCA77u) & 0xffffu) / 65535.0; }
float haarN(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); return mix(mix(haarZ(i.x, i.y), haarZ(i.x + 1.0, i.y), f.x), mix(haarZ(i.x, i.y + 1.0), haarZ(i.x + 1.0, i.y + 1.0), f.x), f.y); }
vec3 haarF(float q) { vec3 c = vec3(floor(q / 65536.0), mod(floor(q / 256.0), 256.0), mod(q, 256.0)) / 255.0; return c * c; }
// Faserrichtung aus der Ruhelage in die Haltung: Ableitungen von Ruheort und Ort beschreiben dieselbe Flaeche
vec3 haarFaser(in SkinIn i) {
  vec3 t = i.c.rgb * 2.0 - 1.0, a = dFdx(i.p), b = dFdy(i.p), n = normalize(i.pn), k = cross(b, n); float d = dot(a, k); if (abs(d) < 1e-16) return normalize(t);
  vec3 r = (dFdx(i.wp) * dot(t, k) + dFdy(i.wp) * dot(t, cross(n, a))) / d + normalize(i.n) * dot(t, n); float l = length(r); return l > 1e-5 ? r / l : normalize(t);
}
// Glanz quer zur Faser: hell, wo die Faser senkrecht auf dem Halbwinkel steht. schub schiebt das Band zur Spitze oder zum Ansatz
float haarBand(vec3 T, vec3 n, vec3 H, float schub, float p) { vec3 t = normalize(T + n * schub); float c = dot(t, H); return pow(max(1.0 - c * c, 0.0), p) * smoothstep(-0.6, 0.1, dot(n, H)); }

void look(inout Surf s, in SkinIn i) {
  if (i.look == 5) return;
  float w = i.arg.w, grau = mod(w, 64.0) / 63.0, anteil = mod(floor(w / 64.0), 64.0) / 63.0, bandfarbe = floor(w / 4096.0);
  if (i.look == 4) { vec3 b = vec3(floor(bandfarbe / 256.0), mod(floor(bandfarbe / 16.0), 16.0), mod(bandfarbe, 16.0)) / 15.0; float web = 0.86 + 0.14 * sin(i.uv.y * 190.0) * sin(i.uv.x * 40.0); s.c = b * b * web * i.c.r; s.rau = 0.75; s.ao = i.c.a; return; }
  vec3 ansatz = haarF(i.arg.x), spitze = haarF(i.arg.y), hell = haarF(i.arg.z);
  float nr = floor(i.uv.x), x = i.uv.x - nr, q = floor(i.uv.y), v = clamp((i.uv.y - q) / 0.98, 0.0, 1.0), breit = (mod(q, 16.0) + 1.0) * 0.003, lang = (floor(q / 16.0) + 1.0) * 0.06;
  float z0 = haarZ(nr, 3.0), z1 = haarZ(nr, 11.0), z2 = haarZ(nr, 23.0);
  // Einzelne Haare: Buendel von rund 2.5 mm, darin feine Linien. Beides laeuft leicht gewellt mit der Straehne
  float well = (haarN(vec2(v * lang * 26.0 + z0 * 40.0, nr)) - 0.5) * 0.10, xs = x + well * (1.0 - v * 0.4);
  float nb = max(3.0, breit / 0.0026), nf = nb * 4.0, fb = clamp(0.9 - fwidth(xs * nb) * 1.1, 0.0, 1.0), ff = clamp(0.9 - fwidth(xs * nf) * 1.1, 0.0, 1.0);
  float buendel = mix(0.5, haarN(vec2(xs * nb + nr * 17.0, v * lang * 5.0)), fb), fein = mix(0.5, haarN(vec2(xs * nf + nr * 31.0, v * lang * 9.0)), ff);
  vec3 T = haarFaser(i), n = normalize(i.n);
  float rueck = gl_FrontFacing ? 0.0 : 1.0;

  // Farbe: dunkler Ansatz, hellere Spitze, einzelne Straehnen, graue Haare
  float g = smoothstep(0.06, 0.95, v + (z0 - 0.5) * 0.30 + (buendel - 0.5) * 0.25); vec3 c = mix(ansatz, spitze, g);
  float str = step(1.0 - anteil, z1) + 0.6 * step(1.0 - anteil * 0.5, buendel); c = mix(c, hell, clamp(str, 0.0, 1.0) * smoothstep(0.05, 0.45, v) * 0.8);
  float alt = smoothstep(1.02 - grau * 1.04, 1.10 - grau * 1.04, fein * 0.55 + z2 * 0.30 + buendel * 0.25) * step(0.004, grau); c = mix(c, vec3(0.60, 0.585, 0.57) * (0.8 + 0.4 * fein), alt * 0.92);
  c *= (0.80 + 0.40 * z2) * (0.74 + 0.36 * buendel + 0.16 * fein); c *= 1.0 + (z1 - 0.5) * vec3(0.10, 0.02, -0.08);
  float ao = i.c.a * mix(1.0, 0.55, rueck);

  // Deckung: Straehnen fransen erst an der Spitze aus, jedes Buendel endet anders
  float a = 1.0;
  if (i.look == 0) { float e = 1.0 - 0.42 * pow(haarN(vec2(xs * nb * 1.6 + nr * 7.0, 2.0)), 1.6) - 0.16 * fein - 0.30 * pow(abs(x * 2.0 - 1.0), 2.5); a = 1.0 - smoothstep(e - 0.03, e + 0.03, v); }
  else if (i.look == 1) { float e = 0.05 + 0.80 * haarN(vec2(i.uv.x * 7.0, 5.0)) * haarN(vec2(i.uv.x * 2.1, 9.0)) + 0.25 * haarN(vec2(i.uv.x * 21.0, 1.0)); a = smoothstep(e * 0.55, e * 0.55 + 0.10, v); c = ansatz * (0.62 + 0.3 * haarN(vec2(i.uv.x * 9.0, v * 3.0))); }
  else if (i.look == 3) { a = 1.0 - smoothstep(0.55, 1.0, v) * 0.7; }
  s.c = c; s.a = a; s.ao = ao; s.rau = 0.62; s.metall = 0.0; s.haut = 0.30;
  // Feine Rundung je Buendel
  vec3 S = normalize(cross(n, T)); s.n = normalize(n + S * ((buendel - 0.5) * 0.34 + (fein - 0.5) * 0.18));

  // Zwei Glanzlagen: vorn schmal und fast lichtfarben, dahinter breit und in Haarfarbe. Buendelweise zerrissen wie ein Pinselzug
  vec3 L = haarLicht(), V = normalize(i.v), H = normalize(L + V); float riss = (buendel - 0.5) * 0.16 + (z0 - 0.5) * 0.10 + (fein - 0.5) * 0.05;
  float b1 = haarBand(T, s.n, H, -0.10 + riss, 70.0), b2 = haarBand(T, s.n, H, 0.14 + riss, 11.0);
  b1 = smoothstep(0.30, 0.80, b1 * (0.72 + 0.5 * buendel)); b2 = smoothstep(0.18, 0.95, b2 * (0.8 + 0.3 * fein));
  float nl = smoothstep(-0.25, 0.45, dot(n, L)) * haarSchatten(i.wp, n) * ao * (1.0 - rueck) * smoothstep(0.02, 0.22, v) * (1.0 - 0.6 * smoothstep(0.75, 1.0, v)); vec3 lc = haarLichtC();
  s.glut += lc * nl * (b1 * 0.16 * mix(vec3(1.0), sqrt(c), 0.45) + b2 * 0.34 * sqrt(max(c, vec3(0.002))) * mix(vec3(1.0), c / max(max(c.r, max(c.g, c.b)), 1e-3), 0.6));
}
