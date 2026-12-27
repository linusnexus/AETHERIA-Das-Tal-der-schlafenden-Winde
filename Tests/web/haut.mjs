// Uebersetzt jede Hautdatei (Web/bild/haut) wie koerper.js zur Probe mit glslangValidator, ohne Browser. Fehlt das Werkzeug, wird uebersprungen und das gesagt
import { mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs'; import { execFileSync, spawnSync } from 'node:child_process'; import { tmpdir } from 'node:os'; import { dirname, join } from 'node:path'; import { fileURLToPath, pathToFileURL } from 'node:url';
if (spawnSync('glslangValidator', ['--version']).error) { console.log('uebersprungen: glslangValidator fehlt'); process.exit(0); }
const web = join(dirname(fileURLToPath(import.meta.url)), '../../Web'), { stoffe } = await import(pathToFileURL(join(web, 'bild/stoffe.js')));
class Stoff { constructor(o) { Object.assign(this, o); } addEventListener() {} dispose() {} } class Leer { texture = {}; add() {} setAttribute() {} dispose() {} }
const THREE = new Proxy({ RawShaderMaterial: Stoff, BufferGeometry: Leer, BufferAttribute: Leer, DataTexture: Leer, WebGL3DRenderTarget: Leer, Mesh: Leer, Scene: Leer, Camera: Leer }, { get: (t, k) => t[k] ?? 0, has: () => true });
const B = { THREE, renderer: new Proxy({}, { get: () => () => null }), gl: new Proxy({}, { get: () => () => null }), u: {}, guete: { rauschen: 32, glaettung: true, schalen: 14 }, fehler: [], quad() {}, text: async n => readFileSync(join(web, 'bild', '..', n), 'utf8') }; await stoffe(B);
await Promise.all(['zustand', 'koerper'].map(n => B.baustein(n))); const ordner = mkdtempSync(join(tmpdir(), 'haut-')); let schlecht = 0, zahl = 0;
const pruefe = (name, art, text) => { zahl++; const p = join(ordner, `p.${art}`); writeFileSync(p, '#version 300 es\n' + text); const r = spawnSync('glslangValidator', [p], { encoding: 'utf8' }); if (r.status) { schlecht++; console.error(`  FEHLER   ${name} (${art})\n${r.stdout.split('\n').filter(z => z.startsWith('ERROR')).slice(0, 4).map(z => '    ' + z.replace(ordner, '')).join('\n')}`); } };
for (const datei of [...readdirSync(join(web, 'bild/haut')).filter(n => n.endsWith('.glsl')), 'ruestung+kleid']) { // die letzte wie haut() in koerper.js zusammengesetzt
	const paar = datei.split('+'), text = (paar.length > 1 ? '#define HAUT_FOLGT\n' : '') + paar.map(n => readFileSync(join(web, 'bild/haut', n.endsWith('.glsl') ? n : n + '.glsl'), 'utf8')).join('\n'), hat = k => new RegExp(`^\\s*#define ${k}`, 'm').test(text), fell = /^\s*#define SKIN_FELL (\d+)/m.test(text), leer = datei === 'leer.glsl';
	for (const art of ['farbe', hat('SKIN_LOCH') ? 'loch' : 'tiefe', ...(fell ? ['schale'] : []), 'geist']) {
		const tief = art === 'tiefe' || art === 'loch', beide = hat('SKIN_DOPPELT'), defs = { REIHEN: 8, BEWEGT: 1, ...(leer ? { MAT_FEST: 0 } : {}), ...(beide ? { DOPPELT: 1 } : {}), ...(hat('SKIN_LIFT') || fell ? { HAUT_ECKEN: 1 } : {}), ...(hat('SKIN_DUAL') ? { DUAL: 1 } : {}), ...(art === 'loch' ? { LOCH: 1 } : {}), ...(art === 'schale' ? { SCHALEN: 14 } : {}), ...(art === 'geist' ? { GEIST: 1 } : {}), ...(tief ? { BEWEGT: false, TEMPO: false } : {}) };
		const m = B.stoff({ name: `haut ${datei}`, ecken: '#include <koerper>', farbe: art === 'tiefe' ? undefined : '#include <koerper>', bausteine: { hautdatei: text }, defines: defs, mischung: tief ? 'tiefe' : art === 'geist' ? 'schein' : 'fest', voll: false });
		pruefe(`${datei} ${art}`, 'vert', m.vertexShader); pruefe(`${datei} ${art}`, 'frag', m.fragmentShader);
	}
}
rmSync(ordner, { recursive: true }); console.log(`${zahl} Programme, ${schlecht} uebersetzen nicht`); process.exit(schlecht ? 1 : 0);
