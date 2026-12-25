// Stoffe der Oberflaeche: einmal beim Start gewebt, gemalt und gezogen, danach nur noch Bild-Adressen in CSS (--g-…).
// Fuer eigene Seiten: webmuster(zeilen, farben, { stich }) webt aus Zeichen, adresse(leinwand) macht daraus url(…) fuer CSS.

export const wuerfel = s => () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
export const rgb = h => { const n = parseInt(h.slice(1), 16); return [n >> 16 & 255, n >> 8 & 255, n & 255]; };
const klemm = (x, a = 0, b = 1) => x < a ? a : x > b ? b : x, glatt = (a, b, x) => { const t = klemm((x - a) / (b - a)); return t * t * (3 - 2 * t); }, misch = (a, b, k) => a + (b - a) * k;
export function leinwand(b, h) { const c = document.createElement('canvas'); c.width = b; c.height = h; return c; }
export async function adresse(c) { return new Promise(ja => c.toBlob(k => ja(`url(${URL.createObjectURL(k)})`), 'image/png')); }
function pixel(b, h, f) { const c = leinwand(b, h), x = c.getContext('2d'), d = x.createImageData(b, h), o = [0, 0, 0, 0]; for (let j = 0, n = 0; j < h; ++j) for (let i = 0; i < b; ++i, n += 4) { f(i, j, o); d.data[n] = o[0]; d.data[n + 1] = o[1]; d.data[n + 2] = o[2]; d.data[n + 3] = o[3]; } x.putImageData(d, 0, 0); return c; }

// Kacheln aus gleichmaessigem Rauschen, das an den Raendern aufgeht
function rauschfeld(n, saat) { const r = wuerfel(saat), f = new Float32Array(n * n); for (let i = 0; i < f.length; ++i) f[i] = r(); return (x, y) => { x = (x % n + n) % n; y = (y % n + n) % n; const i = x | 0, j = y | 0, u = x - i, v = y - j, a = u * u * (3 - 2 * u), b = v * v * (3 - 2 * v), p = (i + 1) % n, q = (j + 1) % n; return misch(misch(f[j * n + i], f[j * n + p], a), misch(f[q * n + i], f[q * n + p], a), b); }; }

// Leinwandbindung als Schatten und Licht ohne eigene Farbe: liegt ueber jedem gefaerbten Grund
function leinen(p, kraft, saat) {
  const n = 32, b = p * n, kett = [], schuss = [], r = wuerfel(saat), a = rauschfeld(8, saat + 1), g = rauschfeld(32, saat + 2); for (let i = 0; i < n; ++i) { kett.push((r() - .5) * 2, r()); schuss.push((r() - .5) * 2, r()); }
  return pixel(b, b, (x, y, o) => {
    const i = x / p | 0, j = y / p | 0, u = (x + .5) / p % 1 * 2 - 1, v = (y + .5) / p % 1 * 2 - 1, oben = (i + j) % 2, q = oben ? u : v, l = oben ? v : u;
    let k = (1 - q * q) * .9 - .52 - .34 * l * l * l * l + (oben ? kett[i * 2] : schuss[j * 2]) * .30 + (g(x / b * 32, y / b * 32) - .5) * .34 + (a(x / b * 8, y / b * 8) - .5) * .5;
    k *= kraft; o[0] = o[1] = o[2] = k > 0 ? 255 : 22; if (k <= 0) { o[1] = 20; o[2] = 10; } o[3] = Math.min(255, Math.abs(k) * 255);
  });
}

// Fasern wie in geschoepftem Papier: duenne, gebogene Haerchen, hell und dunkel
function fasern(b, saat) {
  const c = leinwand(b, b), x = c.getContext('2d'), r = wuerfel(saat); x.lineCap = 'round';
  for (let i = 0; i < 150; ++i) { const px = r() * b, py = r() * b, w = r() * 6.3, l = 8 + r() * 34, k = (r() - .5) * 1.6, hell = r() < .42; x.strokeStyle = hell ? `rgba(255,252,238,${.16 + r() * .3})` : `rgba(88,62,30,${.05 + r() * .13})`; x.lineWidth = .7 + r() * 1.1; for (const dx of [-b, 0, b]) for (const dy of [-b, 0, b]) { const ax = px + dx, ay = py + dy; if (ax < -50 || ay < -50 || ax > b + 50 || ay > b + 50) continue; x.beginPath(); x.moveTo(ax, ay); x.quadraticCurveTo(ax + Math.cos(w) * l * .5, ay + Math.sin(w) * l * .5, ax + Math.cos(w + k) * l, ay + Math.sin(w + k) * l); x.stroke(); } }
  return c;
}

// Webt eine Zeichnung: je Zeichen ein Stich. farben: { '.': '#…', o: '#…' }, unbekannte Zeichen bleiben Loch
export function webmuster(zeilen, farben, { stich = 8, tiefe = 1, saat = 3 } = {}) {
  const b = zeilen[0].length, h = zeilen.length, f = {}, r = wuerfel(saat), ton = []; for (const k in farben) f[k] = rgb(farben[k]); for (let i = 0; i < b * h; ++i) ton.push((r() - .5) * .13);
  return pixel(b * stich, h * stich, (x, y, o) => {
    const i = x / stich | 0, j = y / stich | 0, c = f[zeilen[j][i]]; if (!c) { o[3] = 0; return; }
    const u = (x + .5) / stich % 1 * 2 - 1, v = (y + .5) / stich % 1 * 2 - 1, quer = (i + j) % 2, q = quer ? v : u, l = quer ? u : v, dreh = Math.sin((l * 1.4 + q * .9) * 5.2);
    const k = 1 + tiefe * ((1 - q * q) * .34 - .24 - .20 * Math.pow(Math.abs(l), 5) + dreh * .045 + ton[j * b + i]), w = tiefe * klemm((1 - q * q) * .2 - .06 - l * l * .1); for (let n = 0; n < 3; ++n) o[n] = klemm(misch(c[n] * k, 255, w * .55), 0, 255); o[3] = 255;
  });
}

// Nackte Kette: waagrechte Faeden mit Luft dazwischen. Hier war einmal Tuch.
function kette(faeden, p, farbe, saat) {
  const b = 256, h = faeden * p, c = rgb(farbe), r = wuerfel(saat), w = Array.from({ length: faeden }, () => [r() * 6.3, r() * 6.3, .5 + r() * .5]), g = rauschfeld(32, saat);
  return pixel(b, h, (x, y, o) => { const i = y / p | 0, m = w[i], my = (i + .5) * p + Math.sin(x / b * 6.283 * 2 + m[0]) * p * .10 + Math.sin(x / b * 6.283 * 5 + m[1]) * p * .05, d = (y + .5 - my) / (p * .27), k = 1 - glatt(.75, 1.15, Math.abs(d)), s = .72 + .42 * (1 - d * d) - .18 * d + .12 * Math.sin((x + y * 1.6) * .9) + (g(x / 8, y / 8) - .5) * .3; for (let n = 0; n < 3; ++n) o[n] = klemm(c[n] * s, 0, 255); o[3] = 255 * k * (.72 + .28 * m[2]); });
}

// Lasierter Pinselzug: satter Bauch, trockener Auslauf mit einzelnen Haaren. Nur Deckung, die Farbe kommt aus CSS.
function pinsel(b, h, saat, { trocken = .5, voll = .9, farbe = '#101d26' } = {}) {
  const g = rauschfeld(64, saat), f = rauschfeld(16, saat + 5), c = rgb(farbe);
  return pixel(b, h, (x, y, o) => {
    const u = x / b, v = y / h * 2 - 1, haar = g(u * 5, (v + 1) * 13) * .62 + g(u * 11 + 9, (v + 1) * 27) * .38, wolke = f(u * 5, v * 1.4 + 3);
    const rand = .80 + .13 * (f(u * 7, 2) - .5) + .08 * (f(u * 15, 9) - .5), bauch = 1 - glatt(rand - .34, rand, Math.abs(v + .06 * Math.sin(u * 4 + saat))), an = glatt(.0, .10 + .05 * haar, u - .02 * haar - .035 * v * v), aus = 1 - glatt(1 - trocken, 1, u + (haar - .45) * trocken * 1.15 + v * v * .05);
    const streif = misch(1, glatt(.30, .60, haar), glatt(1 - trocken * 1.6, 1, u) * .9), k = klemm(bauch * an * aus * streif * (.86 + .28 * (wolke - .5))); o[0] = c[0]; o[1] = c[1]; o[2] = c[2]; o[3] = 255 * voll * k;
  });
}

// Fransen am Saum
function fransen(b, h, saat, farben) {
  const c = leinwand(b, h), x = c.getContext('2d'), r = wuerfel(saat), n = 16, st = b / n; x.lineCap = 'round';
  for (let i = 0; i < n; ++i) { const f = farben[i % farben.length], x0 = (i + .5) * st, l = h * (.62 + .30 * r()), s = (r() - .5) * st * .9; for (let k = 0; k < 3; ++k) { const dx = (k - 1) * st * .20, e = (k - 1) * st * .16 + s; for (const [w, a, o] of [[st * .30, f[1], .9], [st * .15, f[0], -.4]]) { x.strokeStyle = a; x.lineWidth = w; x.beginPath(); x.moveTo(x0 + dx + o, -2); x.bezierCurveTo(x0 + dx + o, h * .22, x0 + dx + e * .4 + o, l * .6, x0 + dx + e + o, l * (.92 + .08 * k)); x.stroke(); } } x.fillStyle = f[1]; x.beginPath(); x.ellipse(x0, h * .16, st * .33, h * .085, 0, 0, 7); x.fill(); x.fillStyle = f[0]; x.beginPath(); x.ellipse(x0 - 1, h * .145, st * .24, h * .055, 0, 0, 7); x.fill(); }
  return c;
}

// Zeichnungen. Die Motive stammen aus den Bannern des Tals: Wellen, Schwalben, Rauten, Glocken.
export const SCHWALBE = ['....o....', '...ooo...', '.ooooooo.', 'ooo.o.ooo', 'o...o...o', '...o.o...', '..o...o..'];
const drehe = z => Array.from({ length: z[0].length }, (_, i) => z.map(r => r[i]).join(''));
const raute = (b, h, a, c) => Array.from({ length: h }, (_, y) => Array.from({ length: b }, (_, x) => { const d = Math.abs(x - (b >> 1)) / a + Math.abs(y - (h - 1) / 2) / c; return d < .34 ? 'l' : d < .67 ? 'd' : d < 1.02 ? 'l' : (x % b === 0) && y > 1 && y < h - 2 && y % 2 === 0 ? 'l' : '.'; }).join(''));
export const LEBEN = raute(12, 9, 5.2, 4.1); // eine Raute je Licht
// Webkante je Seltenheit: senkrecht gewebt, je Stufe ein Faden mehr und ein reicheres Muster
export const KANTEN = [
  ['.a.', '.a.', '.b.', '.a.', '.a.', '.b.'],
  ['.a.a.', '.b.a.', '.a.b.', '.a.a.', '.b.a.', '.a.b.'],
  ['a..b..a', '.a.b.a.', '..aba..', '...a...', '..aba..', '.a.b.a.', 'a..b..a', 'b.....b'],
  ['a...b...a', '.a.b.b.a.', '..b.a.b..', '.b.a.a.b.', 'b.a.c.a.b', '.b.a.a.b.', '..b.a.b..', '.a.b.b.a.', 'a...b...a', 'a.......a'],
  ['a.........a', 'b....c....b', 'a...ccc...a', 'b.ccccccc.b', 'accc.c.ccca', 'bc...c...cb', 'a...c.c...a', 'b..c...c..b', 'a.........a', 'b...a.a...b', 'a....a....a', 'b...a.a...b'],
  ['a.d.......d.a', 'b..d..c..d..b', 'a...dcccd...a', 'b.cccccccccb.', 'accc.ccc.ccca', 'bc..d.c.d..cb', 'a..d.c.c.d..a', 'b.d.c...c.d.b', 'ad.........da', 'bd...a.a...db', 'a.d...a...d.a', 'b..d.a.a.d..b', 'a...d...d...a', 'b..d.....d..b'],
];
export const KANTENFARBEN = [
  { '.': '#55606a', a: '#aab4ba', b: '#d3d9da' }, { '.': '#3d5a3f', a: '#8fbf7a', b: '#cfe6ae' }, { '.': '#23466b', a: '#5f9fd6', b: '#bfe0f2' }, { '.': '#43305f', a: '#9a6fd0', b: '#d9c0f4', c: '#f4e4ff' },
  { '.': '#6b4310', a: '#c98a2c', b: '#e9b84a', c: '#fff0b8' }, { '.': '#4a5b72', a: '#e6c4d8', b: '#b7dfe6', c: '#fffaf2', d: '#cbbdf0' }];

export async function weben(ziel = document.documentElement) {
  const L = { '.': '#dd9a35', l: '#ffe49a', d: '#a8651c' }, N = { '.': '#8e8a80', l: '#d6d1c2', d: '#6b675f' }, bogen = ['tpt.a.mm', 'tpt.a.mm', 'tptpa.mm', 'tpt.apmm', 'tpt.a.mm', 'tptpa.mm'];
  const alles = {
    leinen: leinen(8, .20, 11), tuch: leinen(8, .42, 23), faser: fasern(512, 5),
    leben: webmuster(LEBEN, L), nach: webmuster(LEBEN, N, { tiefe: .8 }), kette: kette(5, 14, '#c3b494', 9),
    bogenkante: webmuster(bogen, { t: '#1f4450', p: '#eadfc6', '.': '#2c5a63', a: '#d9a648', m: '#cbbd9b' }), saum: fransen(256, 72, 4, [['#e4d7b8', '#a08c62'], ['#e4d7b8', '#a08c62'], ['#2f6570', '#173740'], ['#e4d7b8', '#a08c62']]),
    pinsel1: pinsel(640, 128, 3, { trocken: .42 }), pinsel2: pinsel(640, 128, 17, { trocken: .62 }), pinsel3: pinsel(320, 160, 29, { trocken: .5 }),
  };
  KANTEN.forEach((m, i) => { alles['kante' + i] = webmuster(m, KANTENFARBEN[i]); alles['quer' + i] = webmuster(drehe(m), KANTENFARBEN[i]); });
  await Promise.all(Object.entries(alles).map(async ([n, c]) => ziel.style.setProperty('--g-' + n, await adresse(c))));
}
