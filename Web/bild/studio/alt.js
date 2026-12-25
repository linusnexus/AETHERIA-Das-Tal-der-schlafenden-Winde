// Der bisherige Zeichner (Tools/Preview/viewer.js) bedient Auftraege, bis der neue uebernimmt. Festes sieht aus wie bisher im Spiel.
// Teilchen, Formen, Baender und Bodenzeichen der Buehne kennt er nicht: Sie erscheinen als einfache Platzhalter an der richtigen Stelle, in Farbe, Groesse und Zeit richtig, ohne ihre Zeichnung.
import { dreiecke, drehe, kamera } from './datei.js';
const V = { plus: (a, b, k = 1) => [a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k], minus: (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], mal: (a, k) => [a[0] * k, a[1] * k, a[2] * k], kreuz: (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], lang: a => Math.hypot(...a), eins: a => { const l = Math.hypot(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; }, misch: (a, b, k) => [0, 1, 2].map(i => a[i] + (b[i] - a[i]) * k) };
const TAU = Math.PI * 2, bildVon = [10, 0, 10, 0, 10, 5, 10, 4, 4, 4, 10, 4, 2, 4, 5, 10, 2, 5, 6, 10, 0, 9, 2, 0]; // Mote -> Zeichnung des alten Effektstoffs

class Netz { // Flaechen mit dem alten Effektstoff: uv traegt Zeichnung, Saat und Riss
  constructor() { this.p = []; this.i = []; }
  ecke(o, x, y, art, saat, riss, c) { this.p.push([o, x + art * 4, y + (Math.floor(saat) * 16 + Math.round(riss * 15)) * 4, c]); return this.p.length - 1; }
  viereck(o, art, c, saat = 0, riss = 0, xy = [[-1, -1], [1, -1], [1, 1], [-1, 1]]) { const k = o.map((q, j) => this.ecke(q, xy[j][0], xy[j][1], art, saat, riss, Array.isArray(c[0]) ? c[j] : c)); this.i.push(k[0], k[1], k[2], k[0], k[2], k[3]); }
  roh() { const v = new Uint8Array(this.p.length * 28), f = new Float32Array(v.buffer), b = new Int8Array(v.buffer); this.p.forEach(([o, x, y, c], k) => { f.set([...o, x, y], k * 7); b[k * 28 + 22] = 127; v.set(c, k * 28 + 24); }); return [v, new Uint32Array(this.i)]; }
}
const farbe = (c0, c1, k, glow, deck = 1) => { const q = s => ((c0 >>> s & 255) * (1 - k) + (c1 >>> s & 255) * k), h = .8 * Math.sqrt(1 + Math.min(glow, 6) * .12); return [q(0) * h, q(8) * h, q(16) * h, q(24) * deck].map(x => Math.max(0, Math.min(255, x))); };

function funken(D, liste, jetzt, N, K, zahl) {
  const quer = V.eins(V.kreuz(K.hoch, K.vorn)), hoch = K.hoch;
  for (let i = 0; i < liste.n; i++) {
    const w = (n, k) => liste.wert(i, n, k), life = w('life'), t = (jetzt - w('t0') + 4096) % 4096; if (t > life || t > 4000) continue; const k = t / life, kind = w('kind'), satz = kind >>> 8 & 255, merk = kind >>> 24, p0 = liste.ort(i, 'p'), v = liste.ort(i, 'v'), f = n => liste.feld[n] ? w(n) : 0; let p, tempo;
    if (merk & 1) { const e = k * k, r = V.minus(p0, v), a = f('orbit') * t, c = Math.cos(a), s = Math.sin(a), d = [r[0] * c - r[1] * s, r[0] * s + r[1] * c, r[2]]; p = V.plus(v, d, 1 - e); tempo = V.mal(d, -2 * k / life); }
    else { const dr = f('drag'), g = f('grav'), q = dr > 1e-3 ? (1 - Math.exp(-dr * t)) / dr : t; p = V.plus(p0, v, q); p[2] -= g * t * t / 2; p[0] += f('wind') * t * .8; p[1] += f('wind') * t * .6; tempo = V.mal(v, Math.exp(-dr * t)); tempo[2] -= g * t; if (p[2] < f('floor') && liste.feld.floor) { p[2] = f('floor'); tempo = [0, 0, 0]; } }
    const gr = w('size') * (1 + (w('grow') - 1) * k), sp = V.lang(tempo), st = f('stretch') * sp, deck = Math.min(1, k * 12) * (1 - k * k), c = farbe(w('c0'), w('c1'), k, w('glow'), deck); let a = quer, b = hoch, lang = gr;
    if (st > gr * .3) { const inBild = V.eins(V.plus(V.mal(quer, tempo[0] * quer[0] + tempo[1] * quer[1] + tempo[2] * quer[2]), hoch, tempo[0] * hoch[0] + tempo[1] * hoch[1] + tempo[2] * hoch[2])); b = inBild; a = V.eins(V.kreuz(b, K.vorn)); lang = gr + st; } else { const s = f('spin') * t + (kind >>> 16 & 255), C = Math.cos(s), S = Math.sin(s); a = V.plus(V.mal(quer, C), hoch, S); b = V.plus(V.mal(hoch, C), quer, -S); }
    if (merk & 8) { a = [1, 0, 0]; b = [0, 1, 0]; }
    N.viereck([[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([x, y]) => V.plus(V.plus(p, a, x * gr), b, y * lang)), satz ? 10 : bildVon[kind & 255] ?? 10, c, (kind >>> 16 & 15), k); zahl.funken++;
  }
}
function formen(liste, jetzt, N, K, fest, zahl, leben) {
  for (let i = 0; i < liste.n; i++) {
    const w = (n, k) => liste.wert(i, n, k), life = w('life'), t = leben ? w('t0') * life : (jetzt - w('t0') + 4096) % 4096; if (!leben && (t > life + 1e-4 || t > 4000)) continue; const k = life > 0 ? Math.min(1, t / life) : 0, kind = w('kind'), form = kind & 255, bild = kind >>> 8 & 255, satz = kind >>> 16 & 255, ease = w('ease'), e = ease * (1 - (1 - k) ** 3) + (1 - ease) * k, s = w('s0') + (w('s1') - w('s0')) * e, br = w('w'), p = liste.ort(i, 'p'), d = liste.ort(i, 'd'), arg = [0, 1, 2, 3].map(q => w('arg', q)); if (w('flags') & 1) continue; zahl.formen++;
    const deck = leben ? 1 : Math.min(1, k * 20 + .3) * (1 - k ** 2), c = farbe(w('c0'), w('c1'), k, w('glow'), deck), saat = kind >>> 24 & 15; let n = V.eins(form === 2 || form === 3 || form === 6 ? V.minus(d, p) : d), a = V.eins(V.kreuz(Math.abs(n[2]) > .9 ? [1, 0, 0] : [0, 0, 1], n)), b = V.kreuz(n, a); const u0 = liste.ort(i, 'u');
    const rund = (r0, r1, h0, h1, art, von = 0, bis = TAU, teile = 40, spitz = false) => { for (let j = 0; j < teile; j++) { const x0 = von + (bis - von) * j / teile, x1 = von + (bis - von) * (j + 1) / teile, o = (x, r, h) => V.plus(V.plus(V.plus(p, a, Math.cos(x) * r), b, Math.sin(x) * r), n, h), sp = q => spitz ? Math.sin(Math.PI * q / teile) : 1; N.viereck([o(x0, r1 - (r1 - r0) * sp(j), h0), o(x0, r1, h1), o(x1, r1, h1), o(x1, r1 - (r1 - r0) * sp(j + 1), h0)], art, c, saat, spitz ? k * .5 : k * .8, [[-1, j / teile], [1, j / teile], [1, (j + 1) / teile], [-1, (j + 1) / teile]]); } };
    if (form === 0 || form === 1 || form === 10) { let x = V.eins(V.kreuz(K.hoch, K.vorn)), y = K.hoch; if (form) { x = a; y = b; } const dunkel = form === 10 && [11, 12, 14].includes(bild); N.viereck([[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([q, r]) => V.plus(V.plus(form === 10 ? V.plus(p, [0, 0, .02]) : p, x, q * s), y, r * s)), satz ? 10 : dunkel ? 11 : 10, dunkel ? [c[0] * .35, c[1] * .3, c[2] * .3, c[3]] : c, saat, k); }
    else if (form === 2 || form === 3) { const z = V.eins(V.kreuz(V.minus(d, p), V.minus(p, K.auge))), r = (form === 2 ? s : Math.max(s, br)) * .5; N.viereck([V.plus(p, z, -r), V.plus(p, z, r), V.plus(d, z, r), V.plus(d, z, -r)], 10, c, saat, k, [[-1, 0], [1, 0], [1, 0], [-1, 0]]); }
    else if (form === 4 || form === 5) for (let j = 0; j < (form === 4 ? 4 : 8); j++) { const w0 = j / 4 * Math.PI / 2 - (form === 5 ? Math.PI / 2 : 0), w1 = w0 + Math.PI / 8; const cc = [...c.slice(0, 3), c[3] * .35]; for (let q = 0; q < 24; q++) { const x0 = q / 24 * TAU, x1 = (q + 1) / 24 * TAU, o = (x, h) => V.plus(V.plus(V.plus(p, a, Math.cos(x) * Math.cos(h) * s), b, Math.sin(x) * Math.cos(h) * s), n, Math.sin(h) * s); N.viereck([o(x0, w0), o(x1, w0), o(x1, w1), o(x0, w1)], 10, cc, saat, k, [[.2, .2], [.2, .2], [.2, .2], [.2, .2]]); } }
    else if (form === 6) { const L = V.lang(V.minus(d, p)); rund(0, s, 0, L, 1, 0, TAU, 24); } else if (form === 7) rund(Math.max(0, s - br / 2), s + br / 2, 0, 0, 3); else if (form === 8) rund(s, s, 0, br, 1);
    else if (form === 9) { b = V.eins(V.kreuz(n, u0)); a = V.eins(u0); const halb = arg[0] || 1; rund(Math.max(0, s - br), s, 0, 0, 1, -halb, halb, 36, true); }
    else { const h = s * .5, q = [[-1, -1, -1], [1, -1, -1], [1, 1, -1], [-1, 1, -1], [-1, -1, 1], [1, -1, 1], [1, 1, 1], [-1, 1, 1]].map(([x, y, z]) => V.plus(V.plus(V.plus(p, a, x * h), b, y * h), n, z * h * .5)); for (const [x, y, z, l] of [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]]) fest.viereck([q[x], q[y], q[z], q[l]], 0, c, 0, 0); }
  }
}
function baender(D, N, zahl) { const { strip, stripV } = D.listen; if (strip) for (let i = 0; i < strip.n; i++) { const f = strip.wert(i, 'first'), n = strip.wert(i, 'count'), g = strip.wert(i, 'glow'); zahl.baender++; for (let k = f; k + 1 < f + n; k++) { const c = [0, 1].map(j => { const q = stripV.wert(k + j, 'c'); return farbe(q, q, 0, g); }), a = [0, 1].map(j => stripV.ort(k + j, 'a')), b = [0, 1].map(j => stripV.ort(k + j, 'b')), y = [0, 1].map(j => (k + j - f) / Math.max(1, n - 1)); N.viereck([a[0], b[0], b[1], a[1]], 1, [c[0], c[0], c[1], c[1]], i & 15, .2, [[-.9, y[0]], [.9, y[0]], [.9, y[1]], [-.9, y[1]]]); } } }
function zeichen(D, N, zahl) {
  const l = D.listen.sign; if (l) for (let i = 0; i < l.n; i++) {
    const w = n => l.wert(i, n), p = V.plus(l.ort(i, 'p'), [0, 0, .03]), form = w('form'), r0 = w('r0'), r1 = w('r1'), yaw = w('yaw'), half = w('half'), fill = w('fill'), c = farbe(w('c'), w('c'), 0, 1, w('fade')), matt = [...c.slice(0, 3), c[3] * .30]; zahl.zeichen++;
    const ring = (a, b, f, von = 0, bis = TAU) => { const n = 64; for (let j = 0; j < n; j++) { const x0 = von + (bis - von) * j / n, x1 = von + (bis - von) * (j + 1) / n, o = (x, r) => [p[0] + Math.cos(x) * r, p[1] + Math.sin(x) * r, p[2]]; N.viereck([o(x0, a), o(x0, b), o(x1, b), o(x1, a)], 5, f, 0, 0, [[0, 0], [0, 0], [0, 0], [0, 0]]); } };
    if (form === 3) { const x = [Math.cos(yaw), Math.sin(yaw), 0], y = [-x[1], x[0], 0], L = w('len'), q = (a, b) => V.plus(V.plus(p, x, a), y, b), f = (a0, a1, b0, b1, k) => N.viereck([q(a0, b0), q(a1, b0), q(a1, b1), q(a0, b1)], 5, k, 0, 0, [[0, 0], [0, 0], [0, 0], [0, 0]]); f(0, L * fill, -half, half, matt); f(0, L, -half, -half + .1, c); f(0, L, half - .1, half, c); f(L - .1, L, -half, half, c); continue; }
    const von = form === 2 ? yaw - half : 0, bis = form === 2 ? yaw + half : TAU, innen = form === 1 || form === 5 ? r0 : 0; ring(innen, innen + (r1 - innen) * fill, matt, von, bis); ring(r1 - .1, r1, c, von, bis); if (innen > .1) ring(innen, innen + .1, c, von, bis);
  }
}

export async function macheAlt() {
  document.body.dataset.game = ''; const holen = async u => { const r = await fetch(u); if (!r.ok) throw new Error('Fehlt: ' + u); return r.text(); };
  let q = await holen('/Tools/Preview/viewer.js'); q = q.replace('sh0 = mkSh(4096), sh1 = mkSh(4096)', 'sh0 = mkSh(1536), sh1 = mkSh(256)').replace('document.body.append(renderer.domElement);', ''); // kleine Schattenkarten: hier steht nur eine Buehne
  q += '\nexport const canvas = renderer.domElement;'; const v = await import(URL.createObjectURL(new Blob([q], { type: 'text/javascript' })));
  return {
    name: 'alt', canvas: v.canvas,
    async bild(D, a) {
      v.clearMoving(); const K = D.kopf, C = kamera(D), jetzt = K.clock[0], N = new Netz(), fest = new Netz(), zahl = { funken: 0, formen: 0, baender: 0, zeichen: 0 };
      for (const t of dreiecke(D)) v.receive(true, t.wer, t.mat, t.v.slice(), t.i);
      for (const V_ of D.vorlauf) { if (V_.listen.spark) funken(D, V_.listen.spark, jetzt, N, C, zahl); if (V_.listen.born) formen(V_.listen.born, jetzt, N, C, fest, zahl, false); }
      const L = D.listen; funken(D, L.spark, jetzt, N, C, zahl); formen(L.born, jetzt, N, C, fest, zahl, false); formen(L.live, jetzt, N, C, fest, zahl, true); baender(D, N, zahl); if (!a.ohne?.includes('zeichen')) zeichen(D, N, zahl);
      if (N.i.length) v.receive(true, 'effekte.neu', 23, ...N.roh()); if (fest.i.length) v.receive(true, 'brocken', 5, ...fest.roh());
      const lp = L.lamp, lichter = []; for (let i = 0; i < lp.n; i++) lichter.push([...lp.ort(i, 'p'), ...lp.ort(i, 'c'), lp.wert(i, 'radius'), lp.wert(i, 'power'), lp.wert(i, 'art') | 0]); v.setLights(lichter);
      const e = n => K[n][0], nah = Math.min(26, Math.max(4, a.abstand ?? 10));
      await window.shot({ w: a.w, h: a.h, from: C.auge, to: C.blick, fov: C.fovH * 180 / Math.PI, near: nah, shR: Math.max(8, nah * 1.3), hour: e('hour'), rain: e('rain'), wet: e('wet'), over: e('over'), t: e('time'), exp: e('exposure'), push: [...K.push], body: [...K.body], sunv: [...K.sun], under: e('under'), dusk: e('dusk'), world: [e('heaven'), e('abyss'), e('veil'), 0], sight: [...K.sight], lights: [] });
      return zahl;
    },
  };
}
