// Der Speicher des Kerns waechst mitten im Bild (ein neues Netz genuegt): die Listen muessen danach weiter lesbar sein, sonst fielen Koerper, Formen, Spuren und Lampen fuer den Rest des Spiels aus. node Tests/web/quelle.mjs
import { ausKern } from '../../Web/bild/quelle.js';
let schlecht = 0; const pruefe = (gut, t) => { if (!gut) { schlecht++; console.log('FEHLER ' + t); } };
const KOPF = 1024, TAFEL = 2048, LISTE = 4096, NETZ = 8192, AUFBAU = 16384, felder = { mesh: [0, 'i32', 1], mid: [4, 'f32', 3] };
const core = { sichten(b) { core.HEAPU8 = new Uint8Array(b); core.HEAPF32 = new Float32Array(b); core.HEAPU32 = new Uint32Array(b); }, UTF8ToString(p) { let e = p; while (core.HEAPU8[e]) e++; return new TextDecoder().decode(core.HEAPU8.slice(p, e)); }, ccall: () => 1,
	waechst() { const alt = core.HEAPU8.buffer, neu = new ArrayBuffer(alt.byteLength + 65536); new Uint8Array(neu).set(core.HEAPU8); core.sichten(neu); structuredClone(alt, { transfer: [alt] }); }, // wie WebAssembly.Memory.grow: das alte Stueck ist danach abgeloest
	_bildAufbau: () => AUFBAU, _bildKopf: () => { core.waechst(); return KOPF; }, _bildListen: () => { core.waechst(); return TAFEL; }, _bildNetzstand: () => 1, _bildNetz() { core.waechst(); return NETZ; } };
core.sichten(new ArrayBuffer(65536)); core.HEAPU8.set(new TextEncoder().encode(JSON.stringify({ head: { fields: { eye: [0, 'f32', 3] } }, lists: [{ name: 'body', stride: 16, fields: felder }, { name: 'leer', stride: 8, fields: {} }], flat: {}, packs: [], mats: [] })), AUFBAU);
core.HEAPF32.set([1, 2, 3], KOPF / 4); core.HEAPU32.set([LISTE, 2, 16, 0, 0, 0], TAFEL / 4); for (let j = 0; j < 2; j++) { core.HEAPU32[LISTE / 4 + j * 4] = 7 + j; core.HEAPF32.set([j, 10 + j, 20 + j], LISTE / 4 + j * 4 + 1); }
const q = ausKern(core); for (let bild = 0; bild < 2; bild++) {
	q.naechstes(); pruefe(q.kopf.eye[2] === 3, 'Kopf nach dem Wachsen'); const L = q.liste('body'); pruefe(L.n === 2 && L.i32[0] === 7, 'Liste vor dem Netz');
	q.netz('skin', 7, 0); pruefe(L.i32[4] === 8, 'zweiter Eintrag nach einem neuen Netz'); let m = []; try { m = [...L.f32.subarray(5, 8)]; } catch (e) { m = [e.message]; } pruefe(m.join() === '1,11,21', 'Mitte nach einem neuen Netz: ' + m); pruefe(L.u8.length === 32 && L.feld.mid[2] === 3, 'Bytes und Felder'); pruefe(q.liste('leer').n === 0, 'leere Liste');
}
console.log(schlecht ? schlecht + ' Fehler' : 'Quelle: alles gut'); process.exit(schlecht ? 1 : 0);
