// Schalter gegen doppeltes Einbinden (#define NAME ohne Wert) duerfen in keiner Haut- oder Effektdatei als Name vorkommen: der Vorverarbeiter ersetzt sie durch nichts, das Programm uebersetzt nicht mehr
import { readdirSync, readFileSync } from 'node:fs'; import { dirname, join } from 'node:path'; import { fileURLToPath } from 'node:url';
const bild = join(dirname(fileURLToPath(import.meta.url)), '../../Web/bild'), lies = d => readdirSync(join(bild, d), { recursive: true }).filter(n => n.endsWith('.glsl')).map(n => [d + '/' + n, readFileSync(join(bild, d, n), 'utf8').replace(/\/\*[\s\S]*?\*\//g, ' ').replace(/\/\/.*$/gm, '')]);
const wache = new Map(); for (const [n, t] of lies('glsl')) for (const m of t.matchAll(/^#ifndef (\w+)\s*\n#define \1\s*$/gm)) wache.set(m[1], n);
let schlecht = 0; for (const [n, t] of [...lies('haut'), ...lies('fx'), ...lies('glsl')]) for (const [w, wo] of wache) { if (n === wo) continue; const zeilen = t.split('\n').filter(z => !/^\s*#/.test(z)); if (zeilen.some(z => new RegExp(`\\b${w}\\b`).test(z))) { console.error(`  FEHLER   ${n} benutzt ${w}, das ist der Schalter von ${wo}`); schlecht++; } }
if (wache.size < 1) { console.error('  FEHLER   keine Schalter gefunden, Muster pruefen'); schlecht++; }
console.log(`${wache.size} Schalter, ${schlecht} Kollisionen`); process.exit(schlecht ? 1 : 0);
