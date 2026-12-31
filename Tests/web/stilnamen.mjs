// spiel.html und die Oberflaeche teilen sich eine Seite. Eine Klasse, die spiel.html fuer den Ladevorhang vergibt, darf in Web/ui nicht vorkommen, ausser die Regel gilt nur unter einer Kennung (#vorhang .lage).
// Anlass: «.lage{display:none}» fuer den Vorhang verbarg im gebauten Spiel auf der Karte Standort, Ziel und alle Namen. Die Vorschau (Web/ui/probe.html) zeigte davon nichts.
import { readdirSync, readFileSync } from 'node:fs'; import { dirname, join } from 'node:path'; import { fileURLToPath } from 'node:url';
const web = join(dirname(fileURLToPath(import.meta.url)), '../../Web'), seite = readFileSync(join(web, 'spiel.html'), 'utf8');
const stil = [...seite.matchAll(/<style[^>]*>([\s\S]*?)<\/style>/g)].map(m => m[1]).join('\n').replace(/\/\*[\s\S]*?\*\//g, ''), frei = new Map();
for (const m of stil.matchAll(/([^{}]+)\{/g)) for (const wahl of m[1].split(',')) { const s = wahl.trim(); if (!s || s.startsWith('@') || s.includes('#')) continue; if (/^\.daumen[ .>]/.test(s)) continue; /* die alten Griffe haben ihren eigenen Kasten */ for (const k of s.matchAll(/\.([A-Za-z][\w-]*)/g)) if (!/\[/.test(s.slice(0, k.index))) frei.set(k[1], s); }
const benutzt = new Map(); for (const n of readdirSync(join(web, 'ui')).filter(n => n.endsWith('.js'))) for (const m of readFileSync(join(web, 'ui', n), 'utf8').matchAll(/\bel\(\s*['"`]([^'"`]*)['"`]/g)) for (const k of m[1].matchAll(/\.([A-Za-z][\w-]*)/g)) benutzt.set(k[1], n);
let schlecht = 0; for (const [k, s] of frei) if (benutzt.has(k)) { console.error(`  FEHLER   spiel.html «${s}» trifft auch .${k} aus Web/ui/${benutzt.get(k)}: unter eine Kennung stellen`); schlecht++; }
if (benutzt.size < 100 || !stil.includes('#vorhang .lage')) { console.error('  FEHLER   Muster finden nichts mehr, Pruefung anpassen'); schlecht++; }
console.log(`${frei.size} freie Klassen der Seite, ${benutzt.size} der Oberflaeche, ${schlecht} Zusammenstoesse`); process.exit(schlecht ? 1 : 0);
