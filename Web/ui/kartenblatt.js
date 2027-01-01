// Landkarte als Bild: Tuch, gestickte Kacheln aus dem Kartenarbeiter, Wege. Kennt weder Spiel noch Seite.
//   const K = kartenblatt(leinwand); K.sicht = { b, x, y, k }  Blatt, Mitte in Metern der Welt, Bildpunkte je Meter
//   K.kennt(b, text)  Bekanntes; K.plan(daten) Hoehen eines Orts hinter einem Portal; K.wege(daten); K.male() zeichnet und liefert wahr, solange noch Kacheln fehlen
// Blatt: oben +X (dort geht die Sonne auf), rechts +Y. Ein Blatt misst 2560 m, Stufe z hat 2^z Kacheln je Seite.
export const HALB = 1280, STUFEN = 6;
const TUCH = [[238, 227, 204], [217, 228, 231], [44, 42, 72], [233, 214, 188], [36, 40, 68], [48, 56, 54], [226, 228, 232], [40, 34, 62]], DUNKEL = new Set([2, 4, 5, 7]);
export const dunkel = b => DUNKEL.has(b);

// Arbeiter und Kacheln bleiben, wenn die Seite zugeht: beim zweiten Oeffnen steht die Karte sofort da
let arbeiter = null, tot = false, nr = 0; const wartet = new Map(), kacheln = new Map(), plaene = new Set(), kenntnis = {}, hoerer = new Set(), neu = () => { for (const f of hoerer) f(); }; // grosse Karte und Minikarte hoeren beide zu
function starte() {
  if (arbeiter || tot) return; try { arbeiter = new Worker(new URL('./kartenarbeiter.js', import.meta.url), { type: 'module', name: String(globalThis.KARTENZEICHNER || '') }); } catch { tot = true; return; }
  const aus = m => { tot = true; wartet.clear(); console.info('Karte ohne Stickerei: ' + m); neu(); }; arbeiter.onerror = e => aus(e.message || 'Arbeiter fehlt');
  arbeiter.onmessage = ({ data: d }) => { if (d.fehler) return aus(d.fehler); if (d.nr === undefined) return; const w = wartet.get(d.nr); wartet.delete(d.nr); if (!w) return; const alt = kacheln.get(w.id); if (alt && alt.bild) alt.bild.close(); kacheln.delete(w.id); kacheln.set(w.id, { bild: d.bild, art: w.art }); while (kacheln.size > 200) { const [id, k] = kacheln.entries().next().value; k.bild.close(); kacheln.delete(id); } neu(); };
}
// Was eine Kachel vom Bekannten sieht, als kurze Zahl: nur wo sich etwas geaendert hat, wird neu gestickt
function art(b, z, x, y) { const t = kenntnis[b]; if (!t) return 0; const n = 64 / 2 ** z, x0 = Math.max(0, Math.floor(x * n) - 2), x1 = Math.min(63, Math.ceil((x + 1) * n) + 1), y0 = Math.max(0, Math.floor(y * n) - 2), y1 = Math.min(63, Math.ceil((y + 1) * n) + 1); let h = 7; for (let r = y0; r <= y1; ++r) for (let c = x0; c <= x1; ++c) h = (h * 31 + t.charCodeAt(r * 64 + c)) | 0; return h; }

function leinen(ctx, b) { // Gewebe: zwei Punkte breite Faeden, kaum heller und dunkler
  const c = document.createElement('canvas'); c.width = c.height = 64; const g = c.getContext('2d'), d = g.createImageData(64, 64), [r, gr, bl] = TUCH[b] || TUCH[0]; const zuf = i => { const s = Math.sin(i * 127.1 + 11.7) * 43758.5453; return s - Math.floor(s); };
  for (let y = 0; y < 64; ++y) for (let x = 0; x < 64; ++x) { const w = 1 + ((x >> 1) + (y >> 1) & 1 ? .035 : -.035) + .03 * (zuf(x >> 1) + zuf(90 + (y >> 1)) - 1), i = (y * 64 + x) * 4; d.data[i] = r * w; d.data[i + 1] = gr * w; d.data[i + 2] = bl * w; d.data[i + 3] = 255; } g.putImageData(d, 0, 0); return ctx.createPattern(c, 'repeat');
}

export function kartenblatt(leinwand) {
  const ctx = leinwand.getContext('2d', { alpha: false }), muster = {}, K = { sicht: { b: 0, x: 0, y: 0, k: 1 }, offen: 0, dpr: 1, breite: 1, hoehe: 1, get stumm() { return tot; } }; let W = null; starte();
  K.kennt = (b, t) => { kenntnis[b] = t; }; K.wege = d => { W = d; }; K.hatPlan = b => plaene.has(b);
  K.plan = d => { if (!d || plaene.has(d.nr) || !arbeiter || tot) return; plaene.add(d.nr); arbeiter.postMessage({ tu: 'plan', blatt: d.nr, x: d.x, y: d.y, zelle: d.zelle, nx: d.nx, ny: d.ny, see: d.see, h: d.h }); };
  K.groesse = (w, h) => { K.dpr = Math.min(2, devicePixelRatio || 1); K.breite = w; K.hoehe = h; const W = Math.max(1, Math.round(w * K.dpr)), H = Math.max(1, Math.round(h * K.dpr)); if (leinwand.width !== W || leinwand.height !== H) { leinwand.width = W; leinwand.height = H; } };
  K.zuBild = (x, y) => { const s = K.sicht; return [K.breite / 2 + (y - s.y) * s.k, K.hoehe / 2 - (x - s.x) * s.k]; }; K.zuWelt = (X, Y) => { const s = K.sicht; return [s.x - (Y - K.hoehe / 2) / s.k, s.y + (X - K.breite / 2) / s.k]; };
  let mein = null; K.neu = f => { hoerer.delete(mein); mein = f; if (f) hoerer.add(f); }; K.alleWege = false; /* Minikarte: Wege auch dort, wo noch niemand war */ let Z = null; K.zug = z => { Z = z && z.p && z.p.length > 3 ? z : null; }; // { p: [x, y, …], quer: [Nummern der Stuecke ohne Weg] }, der rote Faden zum Ziel

  function kachel(b, z, x, y, wunsch, weit) { const id = `${b}/${z}/${x}/${y}`, k = kacheln.get(id), a = art(b, z, x, y); if (k) { kacheln.delete(id); kacheln.set(id, k); } if (!k || k.art !== a) wunsch.push({ id, b, z, x, y, art: a, weit: weit + (k ? 3000 : 0) }); return k; }
  function weg(l, breit, farbe, strich, nur) { // l: [halbe Breite, x, y, x, y …]; gestickt nur, wo man war, vorgezeichnet, wo man davon weiss
    const s = K.sicht, d = K.dpr, t = kenntnis[s.b]; ctx.beginPath(); let an = false; for (let i = 1; i + 1 < l.length; i += 2) { const x = l[i], y = l[i + 1], c = Math.floor((y + HALB) / 40), r = Math.floor((HALB - x) / 40), da = !t || !nur || +t[r * 64 + c] >= nur, X = (K.breite / 2 + (y - s.y) * s.k) * d, Y = (K.hoehe / 2 - (x - s.x) * s.k) * d; if (da && an) ctx.lineTo(X, Y); else if (da) ctx.moveTo(X, Y); an = da; }
    ctx.lineWidth = breit * d; ctx.strokeStyle = farbe; ctx.setLineDash(strich.map(v => v * d)); ctx.stroke();
  }
  function faden() { // rote Schnur auf dunklem Grund; wo kein Weg ist, nur Stiche
    const d = K.dpr, n = Z.p.length / 2, quer = new Set(Z.quer || []), male = (ohne, breit, farbe, strich) => { ctx.beginPath(); let an = false; for (let i = 0; i + 1 < n; ++i) { if (quer.has(i) !== ohne) { an = false; continue; } const [X, Y] = K.zuBild(Z.p[i * 2], Z.p[i * 2 + 1]), [U, V] = K.zuBild(Z.p[i * 2 + 2], Z.p[i * 2 + 3]); if (!an) ctx.moveTo(X * d, Y * d); ctx.lineTo(U * d, V * d); an = true; } ctx.lineWidth = breit * d; ctx.strokeStyle = farbe; ctx.setLineDash(strich.map(v => v * d)); ctx.stroke(); }, b = Z.breit || 4; ctx.lineCap = 'round'; ctx.lineJoin = 'round';
    for (const o of [false, true]) { const s = o ? [1, b * 2.1] : []; male(o, b + 3, '#3a0d08d0', s); male(o, b, '#e2412a', s); } male(false, b * .34, '#ffb29a', [b * 1.1, b * 1.5]); ctx.setLineDash([]);
  }
  K.male = () => {
    const s = K.sicht, d = K.dpr, B = leinwand.width, H = leinwand.height, skala = s.k * d; ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.imageSmoothingQuality = 'high'; const u0 = s.y + HALB - B / 2 / skala, v0 = HALB - s.x - H / 2 / skala;
    ctx.save(); ctx.fillStyle = muster[s.b] ||= leinen(ctx, s.b); const vx = -(u0 * skala) % 64, vy = -(v0 * skala) % 64; ctx.translate(vx - 64, vy - 64); ctx.fillRect(0, 0, B + 192, H + 192); ctx.restore();
    const z = Math.max(0, Math.min(STUFEN, Math.ceil(Math.log2(10 * skala) - .35))), seite = 2 * HALB / 2 ** z, n = 2 ** z, wunsch = [], cx = u0 + B / 2 / skala, cy = v0 + H / 2 / skala; const x0 = Math.max(0, Math.floor(u0 / seite)), x1 = Math.min(n - 1, Math.floor((u0 + B / skala) / seite)), y0 = Math.max(0, Math.floor(v0 / seite)), y1 = Math.min(n - 1, Math.floor((v0 + H / skala) / seite));
    if (!tot) for (let y = y0; y <= y1; ++y) for (let x = x0; x <= x1; ++x) {
      const X = Math.round((x * seite - u0) * skala), Y = Math.round((y * seite - v0) * skala), X1 = Math.round(((x + 1) * seite - u0) * skala), Y1 = Math.round(((y + 1) * seite - v0) * skala), k = kachel(s.b, z, x, y, wunsch, Math.hypot((x + .5) * seite - cx, (y + .5) * seite - cy)); if (k) { ctx.drawImage(k.bild, X, Y, X1 - X, Y1 - Y); continue; }
      for (let q = z - 1; q >= 0; --q) { const f = 2 ** (z - q), g = kacheln.get(`${s.b}/${q}/${Math.floor(x / f)}/${Math.floor(y / f)}`); if (!g) continue; const e = 256 / f; ctx.drawImage(g.bild, (x % f) * e, (y % f) * e, e, e, X, Y, X1 - X, Y1 - Y); break; } // bis die feine da ist, dient die groebere
    }
    if (!tot && z > 1 && wunsch.length > 3) { const q = z - 2, e = 2 * HALB / 2 ** q; for (let y = Math.max(0, Math.floor(v0 / e)); y <= Math.min(2 ** q - 1, Math.floor((v0 + H / skala) / e)); ++y) for (let x = Math.max(0, Math.floor(u0 / e)); x <= Math.min(2 ** q - 1, Math.floor((u0 + B / skala) / e)); ++x) if (!kacheln.has(`${s.b}/${q}/${x}/${y}`)) wunsch.push({ id: `${s.b}/${q}/${x}/${y}`, b: s.b, z: q, x, y, art: art(s.b, q, x, y), weit: -1 }); }
    if (W) { const L = W[s.b === 0 ? 'tal' : s.b] || [], nacht = dunkel(s.b), breit = l => Math.max(1.5, Math.min(7, l[0] * 1.3 * s.k)); ctx.lineCap = 'round'; ctx.lineJoin = 'round'; if (s.b === 0) for (const l of L) weg(l, 1.1, '#6f8fb088', [3, 4], 1); const nur = K.alleWege ? 0 : 2; for (const l of L) { weg(l, breit(l) + 1.8, nacht ? '#0d0b1caa' : '#4c3a34aa', [], nur); } for (const l of L) weg(l, breit(l), nacht ? '#cfc3e2' : '#f2dfb4', s.k > .5 ? [7, 3] : [5, 2.5], nur); ctx.setLineDash([]); }
    if (Z) faden();
    wunsch.sort((a, b) => a.weit - b.weit); if (arbeiter && !tot) for (const w of wunsch) { if (wartet.size >= 2) break; if ([...wartet.values()].some(q => q.id === w.id)) continue; const m = ++nr; wartet.set(m, w); arbeiter.postMessage({ tu: 'kachel', nr: m, blatt: w.b, z: w.z, x: w.x, y: w.y, kennt: kenntnis[w.b] || '' }); }
    K.offen = tot ? 0 : wunsch.length; return K.offen > 0;
  };
  return K;
}
