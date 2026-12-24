import boot from './kern.mjs';

async function read(name) {
  const response = await fetch(new URL(name, import.meta.url));
  if (!response.ok) throw Error(name + ' fehlt');
  return response;
}

async function digest(bytes) {
  const result = await crypto.subtle.digest('SHA-256', bytes);
  return Array.from(new Uint8Array(result), b => b.toString(16).padStart(2, '0')).join('');
}

async function readLight(wasm) {
  try {
    const [manifest, data] = await Promise.all([
      read('licht.json').then(r => r.json()),
      read('licht.bin').then(r => r.arrayBuffer())
    ]);
    if (data.byteLength && manifest.kern === await digest(wasm) && manifest.licht === await digest(data))
      return new Uint8Array(data);
    throw Error('Lichtdaten passen nicht zum Spielkern');
  } catch (error) {
    console.warn('Das Licht wird lokal berechnet.', error);
    return null;
  }
}

export async function prepare() {
  const wasmBinary = await (await read('kern.wasm')).arrayBuffer();
  const [core, light] = await Promise.all([boot({wasmBinary}), readLight(wasmBinary)]);
  return {core, light};
}

export function start(core, light) {
  const ptr = light ? core._malloc(light.length) : 0;
  try {
    if (ptr) core.HEAPU8.set(light, ptr);
    if (!core._start(ptr, light?.length ?? 0)) throw Error('Ungültige Lichtdaten');
  } finally {
    if (ptr) core._free(ptr);
  }
}
