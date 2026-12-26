// Abschnitt «frueher» aus Tests/browser.mjs am echten Kern (WebAssembly) in Node, ohne Bild: rund zwei Minuten statt einer Stunde.
// Aufruf: node Tests/web/trocken.mjs [wurzel]. Braucht out/web/spiel (Web/spiel.sh); KERN=ordner nimmt einen anderen kern.mjs. Das Bild prueft Tests/browser.mjs frueher.
import fs from 'node:fs'; import path from 'node:path'; import zlib from 'node:zlib'; import { pathToFileURL } from 'node:url';
const w = process.argv[2] ?? path.join(import.meta.dirname, '../..'), web = path.join(w, 'out/web/spiel'), K = await (await import(pathToFileURL(path.join(process.env.KERN ?? web, 'kern.mjs')))).default({ locateFile: n => path.join(process.env.KERN ?? web, n) });
const roh = fs.readFileSync(path.join(web, 'licht.bin'));
let licht = roh; try { licht = zlib.gunzipSync(roh); } catch { try { licht = zlib.inflateSync(roh); } catch {} }
for (const n of ['mesh','netz','sichern','licht','stoff']) K[n] ??= () => {}; K.lights = []; const t0 = Date.now(); for (let k = 0; k < K._bauTeile(); k++) K._bauTeil(k);
const p = K._malloc(licht.length); K.HEAPU8.set(licht, p); console.log('Start', K._start(p, licht.length), Date.now() - t0, 'ms');
const NAMEN = { KeyE: 'E', KeyW: 'W', KeyF: 'F', KeyA: 'A', Escape: 'Escape', Enter: 'Enter', KeyT: 'T', KeyC: 'C' }, WILLZEIGER = 1, SEITE = 16, REDET = 1024, KAMPF = 128, weit = (a, b) => Math.hypot(...a.map((v, i) => v - b[i])); let st = 0, schlecht = 0;
const ruf1 = (n, ...a) => K.ccall(n, 'number', a.map(x => typeof x === 'string' ? 'string' : 'number'), a), schr = (n = 1) => { for (let i = 0; i < n; i++) st = K._schritt(1 / 60, 0, 0, 0, 0, 0, 0, 0, 0, 0); return st; };
const pruefe = (gut, text) => { console.log((gut ? '  gut      ' : '  FEHLER   ') + text); if (!gut) schlecht++; };
const lage = () => { const [x, y, z, gier, licht, art, stunde] = K.ccall('lage', 'string').split(' ').map(Number); return { p: [x, y, z], gier, licht, art, stunde }; };
const s = { click: async () => {}, evaluate: async () => false, waitForTimeout: async () => {}, keyboard: { down: async t => K.ccall('tasten', null, ['string', 'string'], [NAMEN[t], '']), up: async t => K.ccall('tasten', null, ['string', 'string'], ['', NAMEN[t]]), press: async t => { K.ccall('tasten', null, ['string', 'string'], [NAMEN[t], '']); schr(2); K.ccall('tasten', null, ['string', 'string'], ['', NAMEN[t]]); schr(2); } } };
const o = { s, meldungen: [], schritt: async n => schr(n), ruf: async (...a) => ruf1(...a), wort: async n => K.ccall(n, 'string'), lage: async () => lage(), bild: async n => console.log('             ' + n + '  ' + K.ccall('lage', 'string')), tipp: async (t, n = 3) => { await s.keyboard.down(t); schr(n); await s.keyboard.up(t); schr(3); } };
ruf1('uiBefehl', 'aussen', 'spiel handel');
const text = fs.readFileSync(path.join(w, 'Tests/browser.mjs'), 'utf8'), a = text.indexOf("if (proben.includes('frueher'))"), b = text.indexOf("if (proben.includes('stoerung')) {"), proben = ['frueher'], B = 800, H = 450, browser = { newContext: async () => ({ close: async () => {} }) }, oeffne = async () => o, ende = async () => {};
await new (Object.getPrototypeOf(async () => {}).constructor)('proben', 'console', 'browser', 'B', 'H', 'oeffne', 'pruefe', 'weit', 'WILLZEIGER', 'SEITE', 'REDET', 'KAMPF', 'ende', text.slice(a, b))(proben, console, browser, B, H, oeffne, pruefe, weit, WILLZEIGER, SEITE, REDET, KAMPF, ende);
console.log(schlecht + ' Fehler', Date.now() - t0, 'ms'); process.exit(schlecht ? 1 : 0);
