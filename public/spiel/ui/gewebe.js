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
export const LEBEN = raute(16, 9, 7.1, 4.1); // eine Raute je Licht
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

// Ein Stich mit gezwirntem Faden: Schatten, Faden, Glanz, Drall
export function stich(x, x0, y0, x1, y1, d, f = ['#d8452c', '#ff9a78', '#7c1c10']) {
  const w = Math.atan2(y1 - y0, x1 - x0), l = Math.hypot(x1 - x0, y1 - y0); x.save(); x.translate(x0, y0); x.rotate(w); x.lineCap = 'round'; const zug = (a, b, y, dicke, farbe) => { x.strokeStyle = farbe; x.lineWidth = dicke; x.beginPath(); x.moveTo(a, y); x.lineTo(b, y); x.stroke(); };
  zug(0, l, d * .30, d * 1.06, 'rgba(30,12,8,.42)'); zug(0, l, 0, d, f[2]); zug(0, l, -d * .06, d * .80, f[0]); zug(d * .2, l - d * .2, -d * .24, d * .22, f[1]); x.globalAlpha = .34; for (let a = d * .1; a < l; a += d * .52) { x.strokeStyle = f[2]; x.lineWidth = d * .13; x.beginPath(); x.moveTo(a - d * .16, d * .36); x.lineTo(a + d * .22, -d * .36); x.stroke(); } x.restore();
}
// Neunteiliger Saumstich fuer border-image: Seiten kacheln, Ecken schliessen schraeg
function naht() { const c = leinwand(96, 96), x = c.getContext('2d'), d = 8.5, m = 16; for (const k of [0, 1, 2, 3]) { x.save(); x.translate(48, 48); x.rotate(k * Math.PI / 2); x.translate(-48, -48); stich(x, 38, m, 58, m, d); stich(x, 9 + 3, m + 8, m + 8, 9 + 3, d); x.restore(); } return c; }
function heft(n, farben) { const c = leinwand(64, 24), x = c.getContext('2d'); stich(x, 10, 12, 44, 12, n, farben); return c; }

// Buettenrand fuer border-image, neunteilig. Innen gleichmaessig: Fasern und Wolken liegen als eigene Lagen darueber (.papier::before), sonst saehe man die Kacheln
function buetten(saat) {
  const n = 512, r = 64, mitte = n - 2 * r, f = fasern(mitte, saat), fx = f.getContext('2d').getImageData(0, 0, mitte, mitte).data, a = rauschfeld(12, saat), b = rauschfeld(48, saat + 1), hell = rgb('#f7eed9'), dunkel = rgb('#dfcda6'), braun = rgb('#a27c45');
  const rand = s => 15 + (a(s / mitte * 12, 3) - .5) * 11 + (b(s / mitte * 48, 9) - .5) * 5.5; // Abstand der Papierkante vom Bildrand
  return pixel(n, n, (x, y, o) => {
    const u = ((x - r) % mitte + mitte) % mitte, v = ((y - r) % mitte + mitte) % mitte, l = x - rand(v), t = y - rand(u + 77), re = n - 1 - x - rand(v + 190), un = n - 1 - y - rand(u + 290), q = 26, ecke = (p, s) => p > q || s > q ? Math.min(p, s) : q - Math.hypot(Math.max(0, q - p), Math.max(0, q - s)); // runde Ecken
    const d = Math.min(ecke(l, t), ecke(re, t), ecke(l, un), ecke(re, un)); if (d <= 0) { o[3] = 0; return; }
    const korn = b(u / 4, v / 4) - .5, alt = Math.exp(-d / 15) * .55 + Math.exp(-d / 3) * .35, k = (v * mitte + u) * 4, fa = fx[k + 3] / 255; for (let i = 0; i < 3; ++i) { let c = misch(dunkel[i], hell[i], klemm(PAPIER + korn * .10)); c = misch(c, fx[k + i], fa); c = misch(c, braun[i], alt * (.75 + .5 * korn)); o[i] = c; } if (d < 1.6 && t > 0 && t < 3) for (let i = 0; i < 3; ++i) o[i] = misch(o[i], 255, .5); o[3] = 255 * klemm(d / 1.4);
  });
}
const PAPIER = .72; // Grundton zwischen dunkel und hell, derselbe wie in ui.css (.papier::before)
// Wolken im Papier: nur Deckung, hell und dunkel. Weich, darum genuegt ein kleines Bild
function wolken(b, saat) { const g = rauschfeld(5, saat), f = rauschfeld(13, saat + 1); return pixel(b, b, (x, y, o) => { const k = (g(x / b * 5, y / b * 5) - .5) * 1.5 + (f(x / b * 13, y / b * 13) - .5) * .5; o[0] = k > 0 ? 255 : 150; o[1] = k > 0 ? 250 : 112; o[2] = k > 0 ? 232 : 58; o[3] = 255 * klemm(Math.abs(k) * (k > 0 ? .6 : .24)); }); }
// Gezwirnte Schnur, waagrecht kachelnd
function schnur(farben, h = 20, st = 22) { const [f0, f1, f2] = farben.map(rgb); return pixel(st * 4, h, (x, y, o) => { const v = (y + .5) / h * 2 - 1, r = Math.sqrt(Math.max(0, 1 - v * v)), p = ((x + v * st * .62) % st + st) % st / st, k = Math.sin(p * Math.PI), l = klemm(.30 + .72 * k * r - v * .28); for (let i = 0; i < 3; ++i) o[i] = l < .5 ? misch(f2[i], f0[i], l * 2) : misch(f0[i], f1[i], l * 2 - 1); o[3] = 255 * glatt(0, .22, r); }); }
// Getriebenes Messing: Scheibe mit Randwulst, Hammerspuren und Glanz von links oben
function messing(n, saat) { const g = rauschfeld(9, saat), h = rauschfeld(40, saat + 1), t = rgb('#5f4118'), m = rgb('#c2924a'), l = rgb('#ffefc2'); return pixel(n, n, (x, y, o) => { const u = (x + .5) / n * 2 - 1, v = (y + .5) / n * 2 - 1, r = Math.hypot(u, v); if (r > 1) { o[3] = 0; return; } const wulst = Math.exp(-Math.pow((r - .90) / .055, 2)), kehle = Math.exp(-Math.pow((r - .79) / .035, 2)), dir = (-u * .62 - v * .78) / Math.max(r, .05), beule = (g(u * 4 + 5, v * 4 + 5) - .5) * .30 + (h(x / n * 40, y / n * 40) - .5) * .10, k = klemm(.50 + dir * (.55 * wulst - .42 * kehle) + (-u * .30 - v * .38) * (1 - wulst) + beule - .55 * glatt(.965, 1, r)); for (let i = 0; i < 3; ++i) o[i] = k < .5 ? misch(t[i], m[i], k * 2) : misch(m[i], l[i], Math.pow(k * 2 - 1, 1.5)); o[3] = 255 * klemm((1 - r) * n * .5); }); }
// Massband des Kompasses: Leinenband mit Tuschestrichen, einmal ringsum (Sued bei 0, Ost ist +X, Nord ist +Y wie Nordkanzel und Sonnenlauf), waagrecht kachelnd
function massband(b, h) {
  const c = leinwand(b, h), x = c.getContext('2d'), l = leinen(4, .34, 77), r = wuerfel(8); x.fillStyle = '#e9dfc6'; x.fillRect(0, 0, b, h); x.fillStyle = x.createPattern(l, 'repeat'); x.fillRect(0, 0, b, h); const v = x.createLinearGradient(0, 0, 0, h); v.addColorStop(0, 'rgba(255,255,255,.35)'); v.addColorStop(.25, 'rgba(255,255,255,0)'); v.addColorStop(1, 'rgba(70,45,15,.34)'); x.fillStyle = v; x.fillRect(0, 0, b, h);
  for (const y of [h * .07, h * .93]) for (let i = 0; i < b; i += 16) stich(x, i + 3, y, i + 11, y, 2.6, ['#2f6570', '#8fcbd3', '#173740']); x.fillStyle = '#2a2130'; x.textAlign = 'center'; x.textBaseline = 'alphabetic'; x.lineCap = 'round'; x.strokeStyle = '#2a2130';
  for (let g = 0; g < 360; g += 5) { const p = g / 360 * b; if (g % 45 === 0) continue; x.globalAlpha = g % 15 ? .42 : .8; x.lineWidth = g % 15 ? 2 : 3; x.beginPath(); x.moveTo(p + r() - .5, h * .20); x.lineTo(p + r() * 1.4 - .7, h * (g % 15 ? .36 : .50)); x.stroke(); } x.globalAlpha = 1;
  for (const [i, t] of ['S', 'SO', 'O', 'NO', 'N', 'NW', 'W', 'SW'].entries()) for (const o of [0, b]) { const p = i / 8 * b + o, g = !(i % 2); x.font = `800 ${h * (g ? .66 : .46)}px "Alegreya Sans"`; x.fillStyle = g ? '#2a2130' : '#5b4c50'; x.fillText(t, p, h * (g ? .73 : .66)); } return c;
}
// Name im Band: Schrift auf dem Webstuhl. Gibt Zeilen fuer webmuster und den Webstuhl
export function webschrift(text, { hoch = 23, dick = 800, zeichen = 'o', rand = 3 } = {}) { const c = leinwand(8, 8), x = c.getContext('2d', { willReadFrequently: true }), f = `${dick} ${hoch}px "Alegreya Sans"`; x.font = f; const b = Math.ceil(x.measureText(text).width) + rand * 2, h = Math.round(hoch * 1.12); c.width = b; c.height = h; x.font = f; x.textBaseline = 'alphabetic'; x.fillText(text, rand, hoch * .84); const d = x.getImageData(0, 0, b, h).data; return Array.from({ length: h }, (_, j) => Array.from({ length: b }, (_, i) => d[(j * b + i) * 4 + 3] > 112 ? zeichen : '.').join('')); }
// Webstuhl: webt Spalte um Spalte auf eine Leinwand, mit vorbereiteten Stichen. So entsteht ein grosses Band ueber viele Bilder verteilt, ohne zu ruckeln
export function webstuhl(zeilen, farben, { stich: p = 6, saat = 5 } = {}) {
  const b = zeilen[0].length, h = zeilen.length, c = leinwand(b * p, h * p), x = c.getContext('2d'), r = wuerfel(saat), bild = {}; for (const k in farben) bild[k] = [0, 1, 2].map(i => webmuster([k + k, k + k], { [k]: farben[k] }, { stich: p, saat: saat + i })); let s = 0;
  return { bild: c, spalten: b, get fertig() { return s >= b; }, weiter(n) { for (const e = Math.min(b, s + n); s < e; ++s) for (let j = 0; j < h; ++j) { const q = bild[zeilen[j][s]]; if (!q) continue; const w = q[r() * 3 | 0]; x.drawImage(w, (s % 2) * p, (j % 2) * p, p, p, s * p, j * p, p, p); } return s / b; } };
}

// Farbwahl: Balken der Gegner und Webkanten je Seltenheit. Die Vorgabe hat eigene Farben, jede andere Palette webt aus ihren --s0 … --s5 (ui.css)
const FEIND = { '': { '.': '#a8305f', l: '#f4a9c4', d: '#611538' }, rotgruen: { '.': '#3f86c4', l: '#eaf6ff', d: '#173a5c' }, blau: { '.': '#12999b', l: '#d2fffb', d: '#07474a' }, stark: { '.': '#ffe92e', l: '#ffffff', d: '#8a6d00' } };
const EIGENE = { nyxar: { '.': '#6a48c4', l: '#ddcdff', d: '#2f1f68' }, aurelion: { '.': '#f0d27c', l: '#fffdf0', d: '#b98a2c' } }; // in der Vorgabe behalten die beiden ihre Farbe
const mischfarbe = (a, b, k) => { const p = rgb(a), q = rgb(b); return '#' + [0, 1, 2].map(i => Math.round(misch(p[i], q[i], k)).toString(16).padStart(2, '0')).join(''); };
const kantenfarben = (h, i) => ({ '.': mischfarbe(h, '#0c151c', .58), a: h, b: mischfarbe(h, '#ffffff', i === 5 ? .7 : .5), c: mischfarbe(h, '#ffffff', .82), d: mischfarbe(h, '#2b4a58', .4) });
const gewebt = new Map(); // je Palette einmal
export async function faerben(farben, stil, ziel = document.documentElement) {
  if (faerben.jetzt === farben) return; faerben.jetzt = farben; let T = gewebt.get(farben);
  if (!T) { const e = FEIND[farben] ? farben : '', L = {}; for (const n of ['', 'nyxar', 'aurelion']) L['feind' + (n && '-' + n)] = webmuster(LEBEN, e === '' && n ? EIGENE[n] : FEIND[e]); KANTEN.forEach((m, i) => { const h = e === '' ? '' : stil.getPropertyValue('--s' + i).trim(), f = !/^#[0-9a-f]{6}$/i.test(h) ? KANTENFARBEN[i] : kantenfarben(h, i); L['kante' + i] = webmuster(m, f); L['quer' + i] = webmuster(drehe(m), f); }); T = Promise.all(Object.entries(L).map(async ([n, c]) => [n, await adresse(c)])); gewebt.set(farben, T); }
  const alle = await T; if (faerben.jetzt === farben) for (const [n, a] of alle) ziel.style.setProperty('--g-' + n, a);
}

export async function weben(ziel = document.documentElement) {
  const L = { '.': '#dd9a35', l: '#ffe49a', d: '#a8651c' }, N = { '.': '#8e8a80', l: '#d6d1c2', d: '#6b675f' }, bogen = ['tpt.a.mm', 'tpt.a.mm', 'tptpa.mm', 'tpt.apmm', 'tpt.a.mm', 'tptpa.mm'];
  const alles = {
    leinen: leinen(8, .20, 11), tuch: leinen(8, .42, 23), faser: fasern(512, 5), wolken: wolken(256, 41),
    leben: webmuster(LEBEN, L), nach: webmuster(LEBEN, N, { tiefe: .8 }), kette: kette(5, 14, '#c3b494', 9),
    bogenkante: webmuster(bogen, { t: '#1f4450', p: '#eadfc6', '.': '#2c5a63', a: '#d9a648', m: '#cbbd9b' }), saum: fransen(256, 72, 4, [['#e4d7b8', '#a08c62'], ['#e4d7b8', '#a08c62'], ['#2f6570', '#173740'], ['#e4d7b8', '#a08c62']]),
    pinsel1: pinsel(640, 128, 3, { trocken: .42 }), pinsel2: pinsel(640, 128, 17, { trocken: .62 }), pinsel3: pinsel(320, 160, 29, { trocken: .5 }),
    stich: naht(), heft: heft(9), heftgold: heft(9, ['#e2a63c', '#fff0b8', '#7a4d10']), hefteis: heft(9, ['#6fd0cc', '#e9fffb', '#1f5c62']), heftgrau: heft(9, ['#8c9698', '#d3d9da', '#454f55']), blatt: buetten(41), schnur: schnur(['#86b06a', '#dff0b8', '#2e4a2a']), schnurgold: schnur(['#d59a35', '#fff0b8', '#6b4310']), messing: messing(160, 7),
  };
  if (document.fonts) await document.fonts.load('800 20px "Alegreya Sans"').catch(() => {}); alles.massband = massband(3072, 56);
  await Promise.all([faerben('', null, ziel), ...Object.entries(alles).map(async ([n, c]) => ziel.style.setProperty('--g-' + n, await adresse(c)))]);
}
