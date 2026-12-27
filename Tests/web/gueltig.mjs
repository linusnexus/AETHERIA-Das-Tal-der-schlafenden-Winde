// Jede Datei des Browserspiels muss sich lesen lassen. Zwei Zweige koennen denselben Namen einfuehren, ohne dass git einen Konflikt sieht; dann laedt das ganze Modul nicht.
// node Tests/web/gueltig.mjs   (ohne Browser, wenige Sekunden)
import fs from 'node:fs'; import path from 'node:path'; import { spawnSync } from 'node:child_process';
const wurzel = path.resolve(import.meta.dirname, '../..'); let n = 0, fehler = 0;
const alle = d => fs.readdirSync(d, { withFileTypes: true }).flatMap(e => e.isDirectory() ? alle(path.join(d, e.name)) : /\.m?js$/.test(e.name) ? [path.join(d, e.name)] : []);
for (const f of alle(path.join(wurzel, 'Web'))) {
	++n; const r = spawnSync(process.execPath, ['--input-type=module', '--check'], { input: fs.readFileSync(f), encoding: 'utf8' });
	if (r.status) { ++fehler; console.log(`[FEHLER] ${path.relative(wurzel, f)}: ${r.stderr.split('\n').filter(z => /Error|^\[stdin\]/.test(z)).slice(0, 2).join(' ')}`); }
	// Ein Textstueck, das mit einem //-Kommentar endet, verschluckt alles, was beim Einsetzen dahinter in derselben Zeile steht (so fehlten einmal alle Effektformen)
	const text = fs.readFileSync(f, 'utf8'); for (const m of text.matchAll(/`([^`]*)`/g)) if (/(^|[^:])\/\//.test(m[1].split('\n').pop())) { ++fehler; console.log(`[FEHLER] ${path.relative(wurzel, f)}:${text.slice(0, m.index + m[0].length).split('\n').length}: Textstueck endet mit einem //-Kommentar, nimm /* */`); }
}
console.log(fehler ? `[FEHLER] ${fehler} von ${n} Dateien` : `[ok]     ${n} Dateien lesbar`); process.exit(fehler ? 1 : 0);
