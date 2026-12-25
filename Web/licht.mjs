// Die Verdeckung gehoert genau zu dieser Fassung des Kerns.
import boot from '../out/web/spiel/kern.mjs';
import {readFile, writeFile} from 'node:fs/promises';
import {createHash} from 'node:crypto';

const dir = new URL('../out/web/spiel/', import.meta.url);
const hash = data => createHash('sha256').update(data).digest('hex');
const wasm = await readFile(new URL('kern.wasm', dir));
const core = await boot({wasmBinary: wasm});
console.time('Welt mit Verdeckung');
core._bakeLight();
console.timeEnd('Welt mit Verdeckung');
if (!core.light.length) throw Error('Keine Lichtdaten');
await writeFile(new URL('licht.bin', dir), core.light);
await writeFile(new URL('licht.json', dir), JSON.stringify({
  kern: hash(wasm), licht: hash(core.light), groesse: [wasm.length, core.light.length] // Groessen fuer den Fortschritt: gepackt gesendet fehlt die Laenge
}));
