// Seite des Studios: nimmt Auftraege von Tools/studio.mjs an, zeichnet Dateien aus aether_studio, misst, setzt Boegen und Filmstreifen zusammen.
// Arten: spiel (der Spielzeichner), riss (Schattenriss schwarz auf hell), ton (Form ohne Stoff), ecken (Eckfarben), netz (Drahtnetz).
import { lesen } from './studio/datei.js';

const adresse = (art, p) => `/@/${art}?p=${encodeURIComponent(p)}`, zeichner = {};
async function hole(p) { const r = await fetch(adresse('datei', p)); if (!r.ok) throw new Error('Datei fehlt: ' + p); return r.arrayBuffer(); }
async function waehle(a) { // Der Spielzeichner: der neue, sobald es ihn in dieser Arbeitskopie gibt, sonst der bisherige
  let n = a.art === 'spiel' ? a.zeichner || 'auto' : 'riss'; if (n === 'auto') n = (await fetch('/Web/bild/kette.js', { method: 'HEAD' })).ok ? 'neu' : 'alt';
  if (!zeichner[n]) { const t = performance.now(); if (n === 'alt') zeichner[n] = await (await import('./studio/alt.js')).macheAlt(); else if (n === 'riss') zeichner[n] = (await import('./studio/riss.js')).macheRiss(); else zeichner[n] = await (await import('./studio/neu.js')).macheNeu(a); zeichner[n].start = performance.now() - t; }
  return zeichner[n];
}

// ---------------------------------------------------------------- Messen
const helle = (r, g, b) => (.2126 * r + .7152 * g + .0722 * b) / 255, zeig = (x, n = 1) => (x * 100).toFixed(n).replace('.', ',') + ' %';
export function messen(px, w, h) {
  let weiss = 0, hell = 0, dunkel = 0, summe = 0, mx = 0, my = 0; const stufen = new Uint32Array(256), n = w * h;
  for (let k = 0; k < n; k++) { const r = px[k * 4], g = px[k * 4 + 1], b = px[k * 4 + 2], y = helle(r, g, b); stufen[Math.min(255, y * 255 | 0)]++; summe += y; if (r >= 250 && g >= 250 && b >= 250) { weiss++; mx += k % w; my += k / w | 0; } if (y > .9) hell++; if (y < .03) dunkel++; }
  const anteil = q => { let s = 0; for (let k = 0; k < 256; k++) if ((s += stufen[k]) >= n * q) return k / 255; return 1; };
  return { weiss: weiss / n, hell: hell / n, dunkel: dunkel / n, mittel: summe / n, p5: anteil(.05), p95: anteil(.95), weissBei: weiss ? [mx / weiss / w, my / weiss / h] : null };
}
const lin = v => { v /= 255; return v <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4; };
const lab = (r, g, b) => { const l = Math.cbrt(.4122 * r + .5363 * g + .0515 * b), m = Math.cbrt(.2119 * r + .6807 * g + .1074 * b), s = Math.cbrt(.0883 * r + .2817 * g + .6300 * b); return [.2105 * l + .7936 * m - .0041 * s, 1.9780 * l - 2.4286 * m + .4506 * s, .0259 * l + .7828 * m - .8087 * s]; };
const rotgruenblind = (r, g, b) => [.367 * r + .861 * g - .228 * b, .280 * r + .673 * g + .047 * b, -.012 * r + .043 * g + .969 * b].map(x => Math.max(0, x)); // Deuteranopie, linear
// Bodenzeichen: dasselbe Bild mit und ohne Zeichen. Wo sich etwas aendert, steht das Zeichen; verglichen wird Bildpunkt gegen Boden an derselben Stelle.
export function zeichenmass(mit, ohne, w, h) {
  const n = w * h, da = new Uint8Array(n); let flaeche = 0; for (let k = 0; k < n; k++) { const d = Math.abs(mit[k * 4] - ohne[k * 4]) + Math.abs(mit[k * 4 + 1] - ohne[k * 4 + 1]) + Math.abs(mit[k * 4 + 2] - ohne[k * 4 + 2]); if (d > 12) { da[k] = 1; flaeche++; } } if (flaeche < 40) return null;
  const mass = (b, k) => { const f = p => { let q = [lin(p[k * 4]), lin(p[k * 4 + 1]), lin(p[k * 4 + 2])]; if (b) q = rotgruenblind(...q); return q; }, x = f(mit), y = f(ohne), X = .2126 * x[0] + .7152 * x[1] + .0722 * x[2], Y = .2126 * y[0] + .7152 * y[1] + .0722 * y[2], p = lab(...x), q = lab(...y); return [(Math.max(X, Y) + .05) / (Math.min(X, Y) + .05), Math.hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2])]; };
  const rand = [], fl = [], blind = []; for (let y = 2; y < h - 2; y++) for (let x = 2; x < w - 2; x++) { const k = y * w + x; if (!da[k]) continue; const m = mass(false, k); fl.push(m); if (!da[k - 2] || !da[k + 2] || !da[k - 2 * w] || !da[k + 2 * w]) { rand.push(m); blind.push(mass(true, k)); } }
  const mitte = (l, j) => { if (!l.length) return 0; const s = l.map(q => q[j]).sort((a, b) => a - b); return s[s.length >> 1]; };
  return { flaeche: flaeche / n, rand: mitte(rand, 0), randFarbe: mitte(rand, 1), fuellung: mitte(fl, 0), blind: mitte(blind, 0), blindFarbe: mitte(blind, 1) }; // Leuchtdichteverhaeltnis und Farbabstand in OKLab, je Median
}

// ---------------------------------------------------------------- Bogen
const zeit = t => t.toFixed(t < 10 ? 2 : 1).replace('.', ',') + ' s';
function schild(c, text, x, y, gross) { c.font = `600 ${gross}px "Alegreya Sans", "DejaVu Sans", sans-serif`; c.textBaseline = 'middle'; const b = c.measureText(text).width, r = gross * .45; c.fillStyle = 'rgba(16,14,22,.72)'; c.beginPath(); c.roundRect(x, y, b + r * 2, gross * 1.5, r * .8); c.fill(); c.fillStyle = '#f3e9d6'; c.fillText(text, x + r, y + gross * .80); }

window.auftrag = async a => {
  const t0 = performance.now(), w = a.w, h = a.h, n = a.dateien.length, sp = Math.max(1, Math.min(n, a.spalten || (n <= 1 ? 1 : n <= 4 ? 2 : n <= 9 ? 3 : 4))), zw = a.zelle || w, zh = Math.round(zw * h / w), luecke = n > 1 ? 4 : 0;
  const Z = await waehle({ ...a, w, h }), erg = { zeichner: Z.name, start: Math.round(Z.start), bilder: [] }; Z.start = 0;
  const bogen = new OffscreenCanvas(sp * zw + (sp - 1) * luecke, Math.ceil(n / sp) * (zh + luecke) - luecke), B = bogen.getContext('2d'); B.fillStyle = '#0e0c12'; B.fillRect(0, 0, bogen.width, bogen.height); B.imageSmoothingQuality = 'high';
  const mal = new OffscreenCanvas(w, h), M = mal.getContext('2d', { willReadFrequently: true }), lies = () => { M.drawImage(Z.canvas, 0, 0, w, h); return M.getImageData(0, 0, w, h).data; };
  for (let k = 0; k < n; k++) {
    const t1 = performance.now(), D = lesen(await hole(a.dateien[k])), I = D.info; if (a.gleich) { D.kopf.size[0] = w; D.kopf.size[1] = h; } const r = { nr: k, t: I.t, ansicht: I.ansicht || 0 };
    r.zahl = await Z.bild(D, { w, h, art: a.art, abstand: I.abstand, guete: a.guete }) || {}; const px = lies(); r.masse = messen(px, w, h);
    if (a.zeichenmass && D.listen.sign?.n) { await Z.bild(D, { w, h, art: a.art, abstand: I.abstand, guete: a.guete, ohne: ['zeichen'] }); const ohne = new OffscreenCanvas(w, h).getContext('2d'); ohne.drawImage(Z.canvas, 0, 0, w, h); r.zeichen = zeichenmass(px, ohne.getImageData(0, 0, w, h).data, w, h); }
    const x = k % sp * (zw + luecke), y = (k / sp | 0) * (zh + luecke); B.drawImage(mal, 0, 0, w, h, x, y, zw, zh);
    if (n > 1 || a.schild) schild(B, a.schilder?.[k] ?? (I.ansichten > 1 ? Math.round(360 * I.ansicht / I.ansichten) + '°' : zeit(I.t)), x + 8, y + 8, Math.max(13, Math.round(zh * .052)));
    if (a.einzeln) { await sende(a.einzeln.replace('#', String(k).padStart(3, '0')), await mal.convertToBlob({ type: 'image/png' })); } r.ms = Math.round(performance.now() - t1); erg.bilder.push(r); await fetch(adresse('fort', String(k)), { method: 'POST' });
  }
  if (a.ziel) await sende(a.ziel, await bogen.convertToBlob({ type: 'image/png' })); erg.groesse = [bogen.width, bogen.height]; erg.ms = Math.round(performance.now() - t0); return erg;
};
async function sende(p, blob) { const r = await fetch(adresse('ziel', p), { method: 'POST', body: blob }); if (!r.ok) throw new Error('Schreiben misslungen: ' + p); }
window.bereit = true;
