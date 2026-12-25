// Datei des Studios (writeFrame, Aufbau in Docs/Web-Aufbau.md Abschnitt 2): dieselben Sichten wie im laufenden Spiel, ohne Kopien.
const zahl = { f32: Float32Array, u32: Uint32Array, i32: Int32Array, i8: Int8Array, u8: Uint8Array };

function* stuecke(buf, von, bis) { // {4 Zeichen, u32 a, u32 b, u32 Bytes, Inhalt auf 4 aufgefuellt}
  const u8 = new Uint8Array(buf);
  for (let p = von; p + 16 <= bis;) {
    const k = new Uint32Array(buf, p + 4, 3), art = String.fromCharCode(u8[p], u8[p + 1], u8[p + 2], u8[p + 3]);
    yield { art, a: k[0], b: k[1], n: k[2], p: p + 16 }; p += 16 + ((k[2] + 3) >> 2) * 4;
  }
}

export class Liste {
  constructor(name, buf, p, bytes, stride, feld) { this.name = name; this.stride = stride; this.n = stride ? Math.floor(bytes / stride) : 0; this.feld = feld; this.u8 = new Uint8Array(buf, p, this.n * stride); this.f32 = new Float32Array(buf, p, this.n * stride >> 2); this.u32 = new Uint32Array(buf, p, this.n * stride >> 2); }
  wert(i, name, k = 0) { const [o, art] = this.feld[name], q = i * this.stride + o; return art === 'f32' ? this.f32[(q >> 2) + k] : art === 'u32' ? this.u32[(q >> 2) + k] : art === 'i32' ? this.u32[(q >> 2) + k] | 0 : art === 'i8' ? this.u8[q + k] << 24 >> 24 : this.u8[q + k]; }
  ort(i, name) { const o = (i * this.stride + this.feld[name][0]) >> 2; return [this.f32[o], this.f32[o + 1], this.f32[o + 2]]; }
}

export function lesen(buf) {
  const text = (p, n) => new TextDecoder().decode(new Uint8Array(buf, p, n)); if (text(0, 4) !== 'AEF1') throw new Error('Das ist keine Datei des Studios');
  const D = { fassung: new Uint32Array(buf, 4, 1)[0], aufbau: null, info: {}, kopf: null, listen: {}, netze: { skin: [], prop: [], geo: [] }, vorlauf: [], bytes: buf.byteLength };
  const kopf = p => Object.fromEntries(Object.entries(D.aufbau.head.fields).map(([n, [o, art, k]]) => [n, new zahl[art](buf, p + o, k)]));
  const liste = s => { const L = D.aufbau.lists[s.a]; return new Liste(L.name, buf, s.p, s.n, s.b || L.stride, L.fields); };
  for (const s of stuecke(buf, 8, buf.byteLength)) {
    if (s.art === 'LAYO') D.aufbau = JSON.parse(text(s.p, s.n)); else if (s.art === 'INFO') D.info = s.n ? JSON.parse(text(s.p, s.n)) : {};
    else if (s.art === 'HEAD') D.kopf = kopf(s.p); else if (s.art === 'LIST') { const l = liste(s); D.listen[l.name] = l; }
    else if (s.art === 'SKIN' || s.art === 'PROP' || s.art === 'GEOM') {
      const N = { v: null, i: null }; for (const q of stuecke(buf, s.p, s.p + s.n)) if (q.art === 'NAME') Object.assign(N, JSON.parse(text(q.p, q.n))); else if (q.art === 'VERT') N.v = new Uint8Array(buf, q.p, q.n); else if (q.art === 'INDX') N.i = new Uint32Array(buf, q.p, q.n >> 2);
      const wo = D.netze[s.art === 'GEOM' ? 'geo' : s.art.toLowerCase()]; (wo[s.a] ||= [])[s.b] = N;
    } else if (s.art === 'VORL') { const V = { schritt: s.a, kopf: null, listen: {} }; for (const q of stuecke(buf, s.p, s.p + s.n)) if (q.art === 'HEAD') V.kopf = kopf(q.p); else if (q.art === 'LIST') { const l = liste(q); V.listen[l.name] = l; } D.vorlauf.push(V); }
  }
  if (!D.aufbau || !D.kopf) throw new Error('Datei des Studios ohne Kopf'); return D;
}

// Dreht um q = [x, y, z, w]
export const drehe = (q, v) => { const tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]), tz = 2 * (q[0] * v[1] - q[1] * v[0]); return [v[0] + q[3] * tx + q[1] * tz - q[2] * ty, v[1] + q[3] * ty + q[2] * tx - q[0] * tz, v[2] + q[3] * tz + q[0] * ty - q[1] * tx]; };

// Alle festen Dreiecke eines Bildes als Eckpunkte in Weltkoordinaten (28 Byte: Ort, uv, Normale i8, Farbe u8), nach Stoff. Koerper werden dafuer im Rechner gebeugt; das kostet Millisekunden und haelt die beiden einfachen Zeichner klein.
export function dreiecke(D, stufe = 0) {
  const out = [], { geo, fluxV, fluxI, flux, body, prop, bone } = D.listen, N = D.netze;
  const nimm = (wer, mat, v, i, merk = {}) => { if (i.length) out.push({ wer, mat, v, i, ...merk }); };
  const teil = (n, first, count) => { // Bereich herausloesen, damit jeder Stoff nur seine Ecken traegt
    const src = n.i.subarray(first, first + count); let lo = 1e9, hi = 0; for (const k of src) { if (k < lo) lo = k; if (k > hi) hi = k; } const i = new Uint32Array(count); for (let k = 0; k < count; k++) i[k] = src[k] - lo; return { lo, hi: hi + 1, i };
  };
  if (geo) for (let g = 0; g < geo.n; g++) {
    const n = N.geo[geo.wert(g, 'slot')]?.[0]; if (!n) continue; const p = geo.ort(g, 'p'), o = (g * geo.stride + geo.feld.q[0]) >> 2, q = [0, 1, 2, 3].map(k => geo.f32[o + k]), s = geo.wert(g, 'scale');
    const ruht = !p[0] && !p[1] && !p[2] && Math.abs(q[3] - 1) < 1e-6 && s === 1, v = ruht ? n.v : n.v.slice();
    if (!ruht) { const f = new Float32Array(v.buffer, v.byteOffset, v.length >> 2), b = new Int8Array(v.buffer, v.byteOffset, v.length); for (let k = 0; k < n.nv; k++) { const a = drehe(q, [f[k * 7] * s, f[k * 7 + 1] * s, f[k * 7 + 2] * s]), m = drehe(q, [b[k * 28 + 20], b[k * 28 + 21], b[k * 28 + 22]]); f[k * 7] = a[0] + p[0]; f[k * 7 + 1] = a[1] + p[1]; f[k * 7 + 2] = a[2] + p[2]; b[k * 28 + 20] = m[0]; b[k * 28 + 21] = m[1]; b[k * 28 + 22] = m[2]; } }
    for (const [mat, first, count] of n.parts) { const t = teil(n, first, count); nimm(n.id, mat, v.subarray(t.lo * 28, t.hi * 28), t.i); }
  }
  if (flux?.n) for (let k = 0; k < flux.n; k++) { const t = teil({ i: fluxI.u32 }, flux.wert(k, 'first'), flux.wert(k, 'count')); nimm('fluss:' + flux.wert(k, 'key'), flux.wert(k, 'mat'), fluxV.u8.subarray(t.lo * 28, t.hi * 28), t.i); }
  const haut = (n, M, wer, merk) => { // Ecken zu 36 Byte: Ort, Normale i8, uv, Farbe, Knochen, Gewichte
    const v = new Uint8Array(n.nv * 28), f = new Float32Array(v.buffer), b = new Int8Array(v.buffer), F = new Float32Array(n.v.buffer, n.v.byteOffset, n.v.length >> 2), B = n.v, I = new Int8Array(n.v.buffer, n.v.byteOffset, n.v.length), m = new Float64Array(12);
    for (let k = 0; k < n.nv; k++) {
      const e = k * 9, z = k * 36; m.fill(0); for (let j = 0; j < 4; j++) { const w = B[z + 32 + j] / 255; if (!w) continue; const o = B[z + 28 + j] * 12; for (let x = 0; x < 12; x++) m[x] += M[o + x] * w; }
      const x = F[e], y = F[e + 1], c = F[e + 2], nx = I[z + 12], ny = I[z + 13], nz = I[z + 14]; let ax = m[0] * nx + m[1] * ny + m[2] * nz, ay = m[4] * nx + m[5] * ny + m[6] * nz, az = m[8] * nx + m[9] * ny + m[10] * nz; const l = 126 / (Math.hypot(ax, ay, az) || 1);
      f[k * 7] = m[0] * x + m[1] * y + m[2] * c + m[3]; f[k * 7 + 1] = m[4] * x + m[5] * y + m[6] * c + m[7]; f[k * 7 + 2] = m[8] * x + m[9] * y + m[10] * c + m[11]; f[k * 7 + 3] = F[e + 4]; f[k * 7 + 4] = F[e + 5]; b[k * 28 + 20] = ax * l; b[k * 28 + 21] = ay * l; b[k * 28 + 22] = az * l; v.set(B.subarray(z + 24, z + 28), k * 28 + 24);
    }
    for (const [mat, first, count] of n.parts) { const t = teil(n, first, count); nimm(wer, mat, v.subarray(t.lo * 28, t.hi * 28), t.i, merk); }
  };
  const waehl = l => l && (l[Math.min(stufe, l.length - 1)] || l.find(Boolean));
  if (body) for (let k = 0; k < body.n; k++) { const n = waehl(N.skin[body.wert(k, 'mesh')]); if (n) haut(n, bone.f32.subarray(body.wert(k, 'bone0') * 12), 'koerper:' + n.id, { schein: body.wert(k, 'glow'), blitz: body.wert(k, 'flash') }); }
  if (prop) for (let k = 0; k < prop.n; k++) { const n = waehl(N.prop[prop.wert(k, 'mesh')]); if (n) haut(n, prop.f32.subarray((k * prop.stride + prop.feld.m[0]) >> 2), 'teil:' + n.id, { schein: prop.wert(k, 'glow'), blitz: prop.wert(k, 'flash') }); }
  return out;
}

// Kopf fuer beide einfachen Zeichner: Kamera als Auge, Blickziel und senkrechter Oeffnungswinkel. Im Kopf steht der waagrechte.
export function kamera(D) { const K = D.kopf, vorn = drehe(K.turn, [1, 0, 0]), hoch = drehe(K.turn, [0, 0, 1]), auge = [...K.eye], h = K.fov[0] * Math.PI / 180, hoehe = 2 * Math.atan(Math.tan(h / 2) * K.size[1] / K.size[0]); return { auge, vorn, hoch, blick: auge.map((x, i) => x + vorn[i] * 10), fovH: hoehe }; }
