// Beim Bau vorrechnen, was im Browser Sekunden kostet: Licht (Verdeckung je Ecke) und der Vorrat an Koerpern (Tiere, Hueter). Beide gelten nur fuer genau dieses kern.wasm.
import boot from '../out/web/spiel/kern.mjs';
import { readFile, writeFile } from 'node:fs/promises';
import { createHash } from 'node:crypto';
import { gzipSync } from 'node:zlib';

const dir = new URL('../out/web/spiel/', import.meta.url), hash = data => createHash('sha256').update(data).digest('hex'), SEITE = 4096;
const wasm = await readFile(new URL('kern.wasm', dir)), MB = n => (n / 1e6).toFixed(1) + ' MB';

async function vorrat() { // alle Speicherseiten, die sich durch den Bau der Koerper geaendert haben
	const core = await boot({ wasmBinary: wasm }), vorher = core.HEAPU8.slice(); for (let k = 0; k < core._vorratTeile(); k++) { const t = performance.now(); core._vorratTeil(k); console.log(`  ${core.UTF8ToString(core._vorratName(k)).padEnd(18)} ${Math.round(performance.now() - t)} ms`); }
	core._fege(); const [stapelEnde, stapelAnfang, ende] = core.HEAPU32.slice(core._grenzen() >>> 2, (core._grenzen() >>> 2) + 3), M = core.HEAPU8, nr = [];
	for (let s = 0; s * SEITE < ende; s++) { const a = s * SEITE, z = a + SEITE; if (a >= stapelEnde && z <= stapelAnfang) continue; let anders = false; for (let i = a; i < z; i++) if (M[i] !== (vorher[i] ?? 0)) { anders = true; break; } if (anders) nr.push(s); }
	const aus = new Uint8Array(16 + nr.length * (4 + SEITE)), kopf = new Uint32Array(aus.buffer, 0, 4 + nr.length); kopf.set([0x31564541, nr.length, ende, SEITE]); kopf.set(nr, 4); nr.forEach((s, k) => aus.set(M.subarray(s * SEITE, s * SEITE + SEITE), 16 + nr.length * 4 + k * SEITE)); return aus;
}
console.time('Licht'); const core = await boot({ wasmBinary: wasm }); core._bakeLight(); console.timeEnd('Licht'); if (!core.light.length) throw Error('Keine Lichtdaten');
console.time('Vorrat'); const v = await vorrat(), licht = gzipSync(core.light, { level: 9 }), koerper = gzipSync(v, { level: 9 }); console.timeEnd('Vorrat');
await writeFile(new URL('licht.bin', dir), licht); await writeFile(new URL('vorrat.bin', dir), koerper);
await writeFile(new URL('licht.json', dir), JSON.stringify({ kern: hash(wasm), licht: hash(licht), vorrat: hash(koerper), groesse: [wasm.length, licht.length, koerper.length] })); // Groessen fuer den Fortschritt: gepackt gesendet fehlt die Laenge
console.log(`kern ${MB(wasm.length)}, licht ${MB(licht.length)} (offen ${MB(core.light.length)}), vorrat ${MB(koerper.length)} (offen ${MB(v.length)})`);
