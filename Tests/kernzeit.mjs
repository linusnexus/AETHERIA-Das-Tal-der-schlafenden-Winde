// Rechenzeit des Kerns je Bild in Node: ein Schritt der Sitzung samt aller Listen fuer den Zeichner und die Tafel. Aufruf nach Web/spiel.sh: node Tests/kernzeit.mjs [streng]
import boot from '../out/web/spiel/kern.mjs';
import { readFile } from 'node:fs/promises';
import { gunzipSync } from 'node:zlib';
import { performance } from 'node:perf_hooks';
import { legeVorrat, start } from '../out/web/spiel/start.js';

const dir = new URL('../out/web/spiel/', import.meta.url), lies = async n => new Uint8Array(gunzipSync(await readFile(new URL(n, dir)))), ms = x => x.toFixed(1).padStart(6) + ' ms', uhr = t => Math.round(performance.now() - t) + ' ms';
let t = performance.now(); const core = await boot({ wasmBinary: await readFile(new URL('kern.wasm', dir)) }); console.log('Modul', uhr(t)); const [licht, vorrat] = [await lies('licht.bin'), await lies('vorrat.bin')];
t = performance.now(); const haeute = legeVorrat(core, vorrat); if (!haeute) throw Error('Vorrat passt nicht'); const stueck = []; for (let k = 0; k < core._vorratTeile(); k++) { const q = performance.now(); core._vorratTeil(k); stueck.push(Math.round(performance.now() - q)); } console.log('Vorrat', haeute, 'Häute', uhr(t), stueck.join(' ')); core.mesh = () => {}; core.lights = [];
t = performance.now(); const teile = []; for (let k = 0; k < core._bauTeile(); k++) { const q = performance.now(); core._bauTeil(k); teile.push(Math.round(performance.now() - q)); } console.log('Welt', uhr(t), teile.join(' ')); t = performance.now(); start(core, licht); console.log('Start', uhr(t), 'Speicher', Math.round(core.HEAPU8.length / 1048576), 'MB');
core._bildGroesse(1920, 1080); const ruf = (n, ...a) => core.ccall(n, 'number', a.map(x => (typeof x === 'string' ? 'string' : 'number')), a), L = JSON.parse(core.UTF8ToString(core._bildAufbau())).lists.length;
// 60 Bilder einspielen, dann 300 messen. Netze werden wie im Zeichner nur geholt, wenn ihr Stand steigt
function miss(name, tun = () => {}, ziel = 0) {
	const stand = new Map(), Z = [], T = []; let geholt = 0, schlimmste = 0; for (let i = 0; i < 360; i++) {
		tun(i); const a = performance.now(); core._schritt(1 / 60, i % 40 < 20 ? 3 : -3, 0, 0, 0, 0, 0, 0, 0, 0); core._bildKopf(); core._bildListen(); const b = performance.now(); let n = 0; for (let art = 0; art < 3; art++) for (let p = 0, z = core._bildPlaetze(art); p < z; p++) { const s = core._bildNetzstand(art, p); if (s && stand.get(art * 4096 + p) !== s) { stand.set(art * 4096 + p, s); for (let st = 0; core._bildNetz(art, p, st); st++) n++; } } core._tafel(); const c = performance.now();
		if (i >= 60) { Z.push(b - a); T.push(c - b); geholt += n; } schlimmste = Math.max(schlimmste, c - a);
	}
	Z.sort((a, b) => a - b); const mittel = Z.reduce((a, b) => a + b, 0) / Z.length, netze = T.reduce((a, b) => a + b, 0) / T.length; const frei = Z[Math.floor(Z.length / 4)]; /* bestes Viertel: was der Kern braucht, wenn gerade niemand sonst rechnet */ console.log(`${name.padEnd(26)} Kern ${ms(mittel)}  bestes Viertel ${ms(frei)}  95 % ${ms(Z[Math.floor(Z.length * .95)])}  Netze und Tafel ${ms(netze)}  laengstes Bild ${ms(schlimmste)}${ziel ? `  Ziel ${ziel} ms ${frei < ziel ? 'erreicht' : 'VERFEHLT'}` : ''}`);
	if (ziel && process.argv.includes('streng') && frei >= ziel) process.exitCode = 1; return mittel;
}
const ort = (...o) => { core._bildOrt(...o); for (let i = 0; i < 20; i++) core._schritt(1 / 30, 0, 0, 0, 0, 0, 0, 0, 0, 0); };
console.log(L, 'Listen'); miss('Titel'); ort(-2.5, 13, 21.64, 1.2, -.1, 15, 0); miss('Dorfplatz am Tag', undefined, 6); ort(-9, 13, 20.6, .7, -.1, 22.6, 0); miss('Dorf bei Nacht', undefined, 6); ort(46, -13, -999, 0, -.1, 11, 0); miss('Bachwiese', undefined, 6); ort(300, 92, 329.3, .7, -.12, 9.6, 0); miss('Elysara'); ort(121, 29.5, -396, .3, -.1, 14, 0); miss('Umbrael');
for (const h of ['mahlgast', 'eldorn']) { ort(46, -13, -999, 0, -.1, 22, 0); ruf('merke', 'p.spieler.klinge', 1); if (!ruf('probeHueter', h)) { console.log(h, 'kommt nicht'); continue; } const d = i => { if (i % 40 === 0) { ruf('tasten', 'LeftMouseButton', ''); } if (i % 40 === 2) ruf('tasten', '', 'LeftMouseButton'); }; miss('Hüterkampf ' + h, d, 9); }
