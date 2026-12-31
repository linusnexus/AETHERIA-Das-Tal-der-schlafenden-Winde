// Beim Bau vorrechnen, was im Browser Sekunden kostet: Licht (Verdeckung je Ecke) und der Vorrat an Koerpern (Tiere, Hueter). Beide gelten nur fuer genau dieses kern.wasm.
import boot from '../out/web/spiel/kern.mjs';
import { readFile, writeFile } from 'node:fs/promises';
import { createHash } from 'node:crypto';
import { gzipSync } from 'node:zlib';

const dir = new URL('../out/web/spiel/', import.meta.url), hash = data => createHash('sha256').update(data).digest('hex');
const wasm = await readFile(new URL('kern.wasm', dir)), MB = n => (n / 1e6).toFixed(1) + ' MB';

console.time('Licht'); const core = await boot({ wasmBinary: wasm }); core._bakeLight(); console.timeEnd('Licht'); if (!core.light.length) throw Error('Keine Lichtdaten');
console.time('Vorrat'); const core2 = await boot({ wasmBinary: wasm }); core2._vorratPacken(); const v = core2.vorrat, licht = gzipSync(core.light, { level: 9 }), koerper = gzipSync(v, { level: 9 }); console.timeEnd('Vorrat');
await writeFile(new URL('licht.bin', dir), licht); await writeFile(new URL('vorrat.bin', dir), koerper);
const figur = gzipSync(await readFile(new URL('../Source/AetheriaCore/Data/koerper.bin', import.meta.url)), { level: 9 }); await writeFile(new URL('koerper.bin', dir), figur); // Koerper der Menschen, haengt nicht am Kern
await writeFile(new URL('licht.json', dir), JSON.stringify({ kern: hash(wasm), licht: hash(licht), vorrat: hash(koerper), koerper: hash(figur), groesse: [wasm.length, licht.length, koerper.length, figur.length] })); // Groessen fuer den Fortschritt: gepackt gesendet fehlt die Laenge
console.log(`kern ${MB(wasm.length)}, licht ${MB(licht.length)} (offen ${MB(core.light.length)}), vorrat ${MB(koerper.length)} (offen ${MB(v.length)}), koerper ${MB(figur.length)}`);
// Nimmt der Kern an, was er eben gerechnet hat? Sonst zeigt die Seite nur eine Stoerung (31. Dezember: die Lesegrenze kannte fuenf ferne Orte, gebaut waren acht)
console.time('Probe'); const { start } = await import('../out/web/spiel/start.js'); const still = () => {}, probe = await boot({ wasmBinary: wasm, mesh: still, netz: still, sichern: still, licht: still, stoff: still, lights: [] }); start(probe, core.light); // ohne Zeichner console.timeEnd('Probe');
