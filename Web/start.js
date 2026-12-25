import boot from './kern.mjs';
import {fassung, hole, json, wasm} from './ablage.js';

async function digest(bytes) {
  const result = await crypto.subtle.digest('SHA-256', bytes);
  return Array.from(new Uint8Array(result), b => b.toString(16).padStart(2, '0')).join('');
}

// Im Paket passen Kern und Licht immer zusammen (Web/paket.mjs prueft das). In der Werkstatt kann ein neuer Kern neben altem Licht liegen.
async function readLight() {
  try {
    const [manifest, data] = await Promise.all([json('licht.json'), hole('licht.bin')]);
    if (!data.length || !fassung.nummer && manifest.kern !== await digest(await hole('kern.wasm'))) throw Error('Lichtdaten passen nicht zum Spielkern');
    return data;
  } catch (error) {
    console.warn('Das Licht wird lokal berechnet.', error);
    return null;
  }
}

export async function prepare() {
  const [modul, light] = await Promise.all([wasm('kern.wasm'), readLight()]);
  const core = await boot({instantiateWasm(importe, fertig) { WebAssembly.instantiate(modul, importe).then(i => fertig(i, modul)); return {}; }});
  return {core, light};
}

export function start(core, light) {
  const ptr = light ? core._malloc(light.length) >>> 0 : 0;
  try {
    if (ptr) core.HEAPU8.set(light, ptr);
    if (!core._start(ptr, light?.length ?? 0)) throw Error('Ungültige Lichtdaten');
  } finally {
    if (ptr) core._free(ptr);
  }
}
