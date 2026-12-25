// Laeufer der Browserproben, gerufen von Tools/web_test.sh. Ein Browser fuer alle, je Probe ein eigenes, leeres Profil.
//   node Tests/web/lauf.mjs [--sichtbar] [--liste] [--streng] [--paket out/paket] [Titelteil ...]
import {createRequire} from 'node:module';
import {existsSync, mkdirSync, readdirSync, rmSync, writeFileSync} from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {diene} from '../../Tools/web_server.mjs';
import {Entfaellt, Hilfe, kurz, proben, wurzel} from './rahmen.mjs';

const w = process.argv.slice(2), schalter = n => { const i = w.indexOf(n); return i >= 0 && !!w.splice(i, 1); }, wert = (n, sonst) => { const i = w.indexOf(n); return i < 0 ? sonst : w.splice(i, 2)[1]; };
const sichtbar = schalter('--sichtbar'), liste = schalter('--liste'), streng = schalter('--streng'), paket = path.resolve(wurzel, wert('--paket', 'out/paket')), ordner = path.join(wurzel, 'out/web_test');
for (const f of readdirSync(import.meta.dirname).filter(f => f.endsWith('.probe.mjs')).sort()) await import(pathToFileURL(path.join(import.meta.dirname, f)));
const wahl = proben.filter(p => !w.length || w.some(x => p.titel.includes(x)));
if (liste) { for (const p of wahl) console.log(p.titel); process.exit(0); }
if (!wahl.length) { console.error('Keine Probe passt zu ' + w.join(', ')); process.exit(1); }
mkdirSync(ordner, {recursive: true});

let playwright; try { playwright = createRequire(import.meta.url)('playwright'); } catch { console.error('Playwright fehlt. Es wird nicht mitgeliefert; NODE_PATH auf einen Ordner setzen, in dem es liegt.'); process.exit(2); }
const server = {werkstatt: await diene(), paket: existsSync(path.join(paket, 'vercel.json')) ? await diene({paket}) : null}, gebaut = existsSync(path.join(wurzel, 'out/web/spiel/kern.wasm'));
let browser = null; // erst, wenn die erste Probe ihn braucht: Rechenproben laufen ohne
const starte = async () => browser?.isConnected() ? browser : browser = await playwright.chromium.launch({headless: !sichtbar, args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required', '--js-flags=--max-old-space-size=6000']});

const ergebnis = []; let schlecht = 0, weg = 0; const beginn = performance.now();
for (const {titel, tun, wahl: o} of wahl) {
  const name = kurz(titel), t0 = performance.now(); let grund = '', fehler = null, h = null;
  for (const e of ['.png', '.log']) rmSync(path.join(ordner, name + e), {force: true});
  if (o.paket && !server.paket) grund = 'kein Paket, zuerst Web/paket.sh';
  else if (o.baut && !gebaut) grund = 'Spiel nicht gebaut, zuerst Web/spiel.sh';
  if (!grund) {
    const s = o.paket ? server.paket : server.werkstatt; s.stoert = null; s.anfragen.length = 0;
    h = new Hilfe(o.ohneBrowser ? null : await starte(), s, o, ordner, name); let uhr;
    try {
      await Promise.race([tun(h), new Promise((_, r) => { uhr = setTimeout(() => r(Error(`nach ${o.zeit} s nicht fertig`)), o.zeit * 1000); })]);
      const u = h.unerwartet(); if (u.length) throw Error('Fehler in der Konsole:\n' + u.slice(0, 6).map(m => '  ' + m.text.slice(0, 600)).join('\n'));
    } catch (e) { if (e instanceof Entfaellt) grund = e.message; else fehler = e; }
    clearTimeout(uhr);
    if (fehler && h.letzte && !h.letzte.isClosed()) await h.bild(h.letzte).catch(() => {});
    if (fehler) writeFileSync(path.join(ordner, name + '.log'), `${titel}\n${fehler.stack}\n\n${h.meldungen.map(m => `${new Date(m.zeit).toISOString().slice(11, 23)} ${m.art} ${m.text}`).join('\n')}\n`);
    await h.ende();
  }
  const dauer = (performance.now() - t0) / 1000, art = fehler ? 'FEHLER' : grund ? 'entfällt' : 'gut'; if (fehler || grund && streng) ++schlecht; if (grund) ++weg;
  console.log(`${art.padEnd(9)}${dauer.toFixed(1).padStart(6)} s  ${titel}${grund ? ' – ' + grund : ''}${h?.werte.length ? '  [' + h.werte.map(x => `${x.name} ${typeof x.wert === 'number' ? +x.wert.toPrecision(4) : x.wert}${x.einheit && ' ' + x.einheit}`).join(', ') + ']' : ''}`);
  if (fehler) console.log('  ' + String(fehler.message ?? fehler).split('\n').slice(0, 12).join('\n  ') + `\n  Bild und Protokoll: out/web_test/${name}.*`);
  ergebnis.push({titel, art, dauer, grund, fehler: fehler ? String(fehler.stack) : '', werte: h?.werte ?? []});
}
writeFileSync(path.join(ordner, 'ergebnis.json'), JSON.stringify(ergebnis, null, 1));
await browser?.close(); await server.werkstatt.zu(); await server.paket?.zu();
console.log(`${wahl.length} Proben, ${schlecht} fehlerhaft${weg ? `, ${weg} entfallen` : ''}, ${((performance.now() - beginn) / 1000).toFixed(0)} s`);
process.exit(schlecht ? 1 : 0);
