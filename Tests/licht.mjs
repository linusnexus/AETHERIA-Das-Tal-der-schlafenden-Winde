// Beide Startwege muessen den Renderer mit identischen Daten versorgen.
import boot from '../out/web/spiel/kern.mjs';
import {readFile} from 'node:fs/promises';
import {createHash} from 'node:crypto';
import {gunzipSync} from 'node:zlib';
import assert from 'node:assert/strict';

const light = gunzipSync(await readFile(new URL('../out/web/spiel/licht.bin', import.meta.url)));
async function measure(title, cached) {
  const core = await boot();
  const hash = createHash('sha256');
  let meshes = 0;
  core.mesh = (id, mat, vertices, indices, instances) => {
    ++meshes;
    hash.update(id).update(String(mat)).update(vertices).update(indices);
    if (instances) hash.update(instances);
  };
  core.lights = [];
  const ptr = cached ? core._malloc(light.length) : 0;
  if (cached) core.HEAPU8.set(light, ptr);
  console.time(title);
  assert.equal(core._start(ptr, cached ? light.length : 0), 1);
  console.timeEnd(title);
  if (ptr) core._free(ptr);
  assert.ok(meshes && core.lights.length);
  hash.update(JSON.stringify(core.lights));
  return {meshes, hash: hash.digest('hex')};
}
const original = await measure('Start mit Lichtberechnung', false);
const prepared = await measure('Start mit vorberechnetem Licht', true);
assert.deepEqual(prepared, original);
console.log(original.meshes, 'Netze und alle Lichtquellen stimmen ueberein.');
