// Der Klangvorrat haelt seine Grenze auch, wenn das Spiel keine Bilder zeichnet (verdecktes Fenster, sehr langsame Grafik): node Tests/klang_vorrat.mjs
// Ohne Browser: Arbeiter, Klangpuffer und Geraet sind nachgestellt. Die Arbeiter antworten sofort, das Spiel nimmt nichts ab.
import path from 'node:path';
globalThis.navigator ??= {}; Object.defineProperty(globalThis.navigator, 'hardwareConcurrency', { value: 4, configurable: true }); globalThis.matchMedia = () => ({ matches: false });
globalThis.AudioBuffer = class { constructor({ length }) { this.length = length; } copyToChannel() {} };
const { Vorrat } = await import(path.resolve(import.meta.dirname, '../Web/klang/vorrat.js'));
const ZAHL = 300, LANG = 262144, MB = 16; let gerechnet = 0, schlecht = 0; // 300 Klaenge zu 1 MB, Grenze 16 MB
const pruefe = (gut, text) => { console.log((gut ? '  ok      ' : '  FEHLER  ') + text); if (!gut) ++schlecht; };
const arbeiter = () => { const w = { onmessage: null, terminate() {}, postMessage(m) {
	if (m.tu === 'auf') queueMicrotask(() => w.onmessage({ data: { tu: 'bereit', rate: 48000, ablage: false, liste: Array.from({ length: ZAHL }, (_, i) => ['klang' + i, 1, 0, 0]), abgelegt: [] } }));
	else if (m.tu === 'mach') queueMicrotask(() => { ++gerechnet; w.onmessage({ data: { tu: 'fertig', k: m.k, v: m.v, her: m.her, s: new Float32Array(LANG), aus: 'rechner', ms: 1, abgelegt: false } }); }); } }; return w; };
const v = new Vorrat({ zahl: 2, mb: MB, arbeiter }); await v.bereit; v.beginnt(); clearTimeout(v.uhr); v.ordne(Array(ZAHL).fill(1)); // alle sofort gewuenscht, das Spiel laeuft, aber kein Bild holt den Eingang ab
const zeit = setTimeout; globalThis.setTimeout = () => 0; for (let i = 0; i < 2000; i++) await null; globalThis.setTimeout = zeit; // der Zeitgeber kommt nicht dran, wie bei einem blockierten Hauptfaden
const liegt = v.eingang.reduce((s, e) => s + e.s.length * 4, 0) + v.bytes;
pruefe(liegt <= (MB + 4) * 1048576, `ohne Bilder bleiben ${liegt >> 20} MB liegen, Grenze ${MB} MB (gerechnet ${gerechnet} von ${ZAHL})`);
pruefe(gerechnet >= MB - 2, 'bis zur Grenze wird trotzdem vorgerechnet');
for (let i = 0; i < 40; i++) { v.nimm(50); v.bild(false); await null; await null; } // jetzt zeichnet das Spiel wieder: der Eingang leert sich, der Vorrat bleibt an der Grenze
pruefe(v.eingang.length === 0 && v.bytes <= (MB + 4) * 1048576, `mit Bildern: Eingang leer, ${v.bytes >> 20} MB im Vorrat`);
console.log(schlecht ? `${schlecht} Fehler` : 'Klangvorrat: Grenze hält'); process.exit(schlecht ? 1 : 0);
