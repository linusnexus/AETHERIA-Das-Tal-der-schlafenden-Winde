// Seite zusammenstellen und fertiges Paket schnueren. Dateien .mjs in Web/ sind Werkzeuge fuer Node, Dateien .js laufen im Browser.
//
//   node Web/paket.mjs seite                          Quellen nach out/web/spiel legen (Werkstattfassung, Pfade wie in Web/)
//   node Web/paket.mjs paket [--ziel out/paket]       auslieferbares Paket aus out/web, dazu groesse.txt und groesse.json
//        --roh       nichts vorpressen, der Server komprimiert selbst (falls er Content-Encoding aus vercel.json nicht annimmt)
//        --guete 5   schneller pressen, nur zum Ausprobieren (sonst 11)
//
// Aufbau des Pakets:
//   spiel/index.html, fassung.json      immer frisch
//   spiel/f/<kennung>/...               Code, Shader und alles Kleine einer Fassung; relative Pfade gelten weiter, zwei Fassungen mischen sich nie
//   spiel/lager/br|roh/<pfad>.<summe>.* alles Grosse mit seiner Pruefsumme im Namen; bleibt ueber Fassungen hinweg im Zwischenspeicher
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {copyFileSync, cpSync, existsSync, mkdirSync, readFileSync, readdirSync, renameSync, rmSync, statSync, writeFileSync} from 'node:fs';
import {promisify} from 'node:util';
import {brotliCompress, brotliCompressSync, constants} from 'node:zlib';
import path from 'node:path';

const wurzel = path.resolve(import.meta.dirname, '..'), ab = (...p) => path.join(wurzel, ...p), web = ab('out/web'), spiel = ab('out/web/spiel');
const baum = (ort, vorn = '') => existsSync(ort) ? readdirSync(ort, {withFileTypes: true}).sort((a, b) => a.name < b.name ? -1 : 1).flatMap(e => e.name.startsWith('.') ? [] : e.isDirectory() ? baum(path.join(ort, e.name), vorn + e.name + '/') : [vorn + e.name]) : [];
const lege = (ziel, inhalt) => { mkdirSync(path.dirname(ziel), {recursive: true}); writeFileSync(ziel, inhalt); };
const summe = d => createHash('sha256').update(d).digest('base64url').slice(0, 12), gross = n => n < 1e4 ? (n / 1e3).toFixed(1) + ' kB' : n < 1e6 ? Math.round(n / 1e3) + ' kB' : (n / 1e6).toFixed(n < 1e7 ? 2 : 1) + ' MB';
function halt(satz) { console.error(satz); process.exit(1); }

/** Quellen, die unveraendert auf die Seite gehen: [Pfad im Spiel, Datei]. */
export function quellen() {
  const three = ab('Tools/Preview/node_modules/three');
  if (!existsSync(three)) halt('three fehlt: einmal «npm ci» in Tools/Preview');
  return [...baum(ab('Web')).filter(p => /\.(js|css|html|glsl|json|svg|png|jpg|webp|woff2)$/.test(p) && p !== 'index.html').map(p => [p === 'spiel.html' ? 'index.html' : p, ab('Web', p)]),
    ...['three.module.js', 'three.core.js'].map(p => [p, path.join(three, 'build', p)]), ['three-LICENSE.txt', path.join(three, 'LICENSE')], ['viewer.js', ab('Tools/Preview/viewer.js')],
    ...baum(ab('Content/Fonts')).filter(p => /\.(ttf|woff2|txt)$/.test(p)).map(p => ['schrift/' + p, ab('Content/Fonts', p)])];
}

/** Werkstattfassung auf Stand bringen. Gebautes (kern.*, licht.*, klang.*, welt/) bleibt liegen, verschwundene Quellen verschwinden auch hier. */
function seite() {
  const merk = path.join(spiel, '.quellen.json'), alt = existsSync(merk) ? JSON.parse(readFileSync(merk, 'utf8')) : [], neu = quellen();
  for (const p of alt) if (!neu.some(([q]) => q === p)) rmSync(path.join(spiel, p), {force: true});
  for (const [p, datei] of neu) { const ziel = path.join(spiel, p), inhalt = readFileSync(datei); if (!existsSync(ziel) || !readFileSync(ziel).equals(inhalt)) lege(ziel, inhalt); }
  lege(merk, JSON.stringify(neu.map(([p]) => p)));
  for (const f of ['Common', 'Surface', 'Post']) { mkdirSync(path.join(web, 'Shaders'), {recursive: true}); copyFileSync(ab(`Shaders/Aether${f}.ush`), path.join(web, `Shaders/Aether${f}.ush`)); }
  return neu.length;
}

const istText = p => /\.(js|mjs|css|html|glsl|ush|json|svg|txt)$/.test(p), klein = 32 << 10; // so klein lohnt sich keine eigene Pruefsumme
const istCode = p => !/^three\.\w+\.js$/.test(p) && (istText(p) || statSync(path.join(spiel, p)).size <= klein), gepresst = /\.(jpg|jpeg|png|webp|avif|woff2|mp3|ogg|m4a|opus|br|gz)$/;
const stueck = 4 << 20; // groessere Dateien reisen in Stuecken, ein Abriss kostet hoechstens eines davon. Ausnahme: wasm, damit der Browser es beim Laden uebersetzt und fertig behaelt

function fassung() {
  const git = (...w) => { try { return execFileSync('git', w, {cwd: wurzel, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore']}).trim(); } catch { return ''; } };
  return {nummer: Number(git('rev-list', '--count', 'HEAD')) || 0, stand: git('rev-parse', '--short', 'HEAD') + (git('status', '--porcelain', '--untracked-files=no') ? '+' : ''), zeit: git('log', '-1', '--format=%cI')};
}

/** Verweise auf Lagerdateien in CSS und HTML umschreiben; alles andere bleibt relativ im Ordner der Fassung. */
function verweise(text, pfad, nach) {
  const neu = (ganz, vorn, ziel, hinten) => { if (/^([a-z]+:|\/|#)/i.test(ziel)) return ganz; const n = nach(path.posix.normalize(path.posix.join(path.posix.dirname(pfad), ziel))); return n ? vorn + n + hinten : ganz; };
  return text.replace(/(url\(\s*["']?)([^"')]+?)(["']?\s*\))/g, neu).replace(/(")(\.{1,2}\/[^"]+)(")/g, neu).replace(/((?:src|href)=")(\w[^"]*)(")/g, neu);
}

async function paket({ziel = 'out/paket', roh = false, guete = 11, faeden = 2} = {}) {
  ziel = path.resolve(wurzel, ziel);
  const da = baum(spiel);
  for (const p of ['index.html', 'kern.mjs', 'kern.wasm']) if (!da.includes(p)) halt(`Web/spiel.sh zuerst ausführen: ${p} fehlt`);
  if (!existsSync(path.join(web, 'index.html'))) halt('Web/bauen.sh zuerst ausführen: die Bilderseite fehlt');
  const neu = ziel + '.neu', oben = path.join(neu, 'public'), hier = path.join(oben, 'spiel'), vorrat = ab('out/paket.presse');
  rmSync(neu, {recursive: true, force: true}); mkdirSync(hier, {recursive: true}); mkdirSync(vorrat, {recursive: true});

  // Lager: Pruefsumme ueber den Inhalt, dann pressen. Was schon einmal gepresst wurde, kommt aus out/paket.presse
  const lager = {}, posten = [], arbeit = [], presse = promisify(brotliCompress), benutzt = new Set();
  // three.js aendert sich selten: ins Lager damit. Der Kern von three zuerst, seine Summe steht im Import des zweiten Teils
  const kern3 = summe(readFileSync(path.join(spiel, 'three.core.js'))), lies = p => p !== 'three.module.js' ? readFileSync(path.join(spiel, p)) : Buffer.from(readFileSync(path.join(spiel, p), 'utf8').replaceAll('./three.core.js', `./three.core.${kern3}.js`));
  for (const p of da.filter(p => !istCode(p) && !/\.(map|d\.ts)$/.test(p))) {
    const inhalt = lies(p), n = p.endsWith('.wasm') ? inhalt.length : stueck, teile = [];
    for (let i = 0; i === 0 || i < inhalt.length; i += n) teile.push(inhalt.subarray(i, i + n));
    lager[p] = [inhalt.length, 0, roh || gepresst.test(p) ? 'roh' : 'br', ...teile.map(summe)];
    arbeit.push(...teile.map(t => async () => {
      const [, , ordner] = lager[p], s = summe(t), punkt = p.lastIndexOf('.'), merk = path.join(vorrat, `${s}.${guete}`); let fertig = t;
      if (ordner === 'br') {
        benutzt.add(path.basename(merk));
        if (existsSync(merk)) fertig = readFileSync(merk);
        else { fertig = await presse(t, {params: {[constants.BROTLI_PARAM_QUALITY]: guete, [constants.BROTLI_PARAM_LGWIN]: 24, [constants.BROTLI_PARAM_SIZE_HINT]: t.length}}); writeFileSync(merk, fertig); }
      }
      lager[p][1] += fertig.length; lege(path.join(hier, 'lager', ordner, `${p.slice(0, punkt)}.${s}${p.slice(punkt)}`), fertig);
    }));
  }
  arbeit.reverse(); await Promise.all(Array.from({length: faeden}, async () => { while (arbeit.length) await arbeit.pop()(); }));
  for (const f of readdirSync(vorrat)) if (!benutzt.has(f)) rmSync(path.join(vorrat, f));

  const code = new Map(da.filter(p => istCode(p) && p !== 'index.html' && p !== 'teile.js').map(p => [p, readFileSync(path.join(spiel, p), istText(p) ? 'utf8' : null)]));
  const start = readFileSync(path.join(spiel, 'index.html'), 'utf8'), f = fassung(), h = createHash('sha256');
  for (const [p, t] of code) h.update(p).update('\0').update(t).update('\0');
  f.kennung = h.update(start).update(JSON.stringify(lager)).digest('hex').slice(0, 10);
  const zuLager = (p, vorn) => { const e = lager[p]; if (!e) return null; if (e.length > 4) halt(`${p} ist zu gross für einen festen Verweis`); const punkt = p.lastIndexOf('.'); return `${vorn}lager/${e[2]}/${p.slice(0, punkt)}.${e[3]}${p.slice(punkt)}`; };
  for (const [p, t] of code) if (/\.(css|html)$/.test(p)) code.set(p, verweise(t, p, q => zuLager(q, '../'.repeat(p.split('/').length + 1))));
  code.set('teile.js', `// Von Web/paket.mjs erzeugt: [Bytes, Bytes unterwegs, Ordner, Pruefsumme je Stueck ...]\nexport default ${JSON.stringify({fassung: f, ort: '../../lager/', kopf: '../../fassung.json', lager})};\n`);
  for (const [p, t] of code) lege(path.join(hier, 'f', f.kennung, p), t);

  // Startseite: eigene Pfade beginnen mit "./"; anlauf.js wandert in die Seite, damit es nie allein fehlen kann
  const folge = importe(code, 'spiel.js'), vorn = `./f/${f.kennung}/`;
  let kopf = start.replace(/(["'(])\.\/([^"')]+)/g, (ganz, a, p) => a + (code.has(p) ? vorn + p : zuLager(p, './') ?? ganz));
  kopf = kopf.replace(/<script src="[^"]*anlauf\.js"([^>]*)><\/script>/, (_, rest) => `<script${rest} data-vorab='${JSON.stringify([...folge.map(p => vorn + p), zuLager('three.core.js', './'), zuLager('three.module.js', './')])}'>\n${code.get('anlauf.js').replaceAll('</script', '<\\/script')}</script>`);
  const erlaubt = [...kopf.matchAll(/<script(?![^>]*\bsrc=)[^>]*>([\s\S]*?)<\/script>/g)].map(m => `'sha256-${createHash('sha256').update(m[1]).digest('base64')}'`);
  lege(path.join(hier, 'index.html'), kopf); lege(path.join(hier, 'fassung.json'), JSON.stringify(f));

  // Bilderseite davor
  for (const o of ['bilder', 'schrift', 'Shaders']) if (existsSync(path.join(web, o))) cpSync(path.join(web, o), path.join(oben, o), {recursive: true, dereference: true});
  lege(path.join(oben, 'index.html'), bilderseite(readFileSync(path.join(web, 'index.html'), 'utf8')));
  lege(path.join(neu, 'vercel.json'), JSON.stringify(vercel(erlaubt, f.kennung, code), null, 2) + '\n');

  // Groessenbericht. Code komprimiert der Server selbst, dafuer steht hier Stufe 5
  for (const [p, t] of [...code, ['index.html', kopf]]) posten.push([/^(bild|ui|klang)\//.exec(p)?.[1] ?? 'Seite', Buffer.byteLength(t), brotliCompressSync(t, {params: {[constants.BROTLI_PARAM_QUALITY]: 5}}).length]);
  for (const [p, e] of Object.entries(lager)) posten.push([/^(bild|ui|klang|welt|schrift)\//.exec(p)?.[1] ?? (p.startsWith('three') ? 'three.js' : p.replace(/\..*/, '')), e[0], e[1]]);
  const gruppen = {}; for (const [g, a, b] of posten) { const x = gruppen[g] ??= {dateien: 0, bytes: 0, unterwegs: 0}; ++x.dateien; x.bytes += a; x.unterwegs += b; }
  const alles = Object.values(gruppen).reduce((s, x) => ({dateien: s.dateien + x.dateien, bytes: s.bytes + x.bytes, unterwegs: s.unterwegs + x.unterwegs}), {dateien: 0, bytes: 0, unterwegs: 0});
  const zeile = (n, x) => `${n.padEnd(12)}${String(x.dateien).padStart(5)} Dateien ${gross(x.bytes).padStart(9)} entpackt ${gross(x.unterwegs).padStart(9)} unterwegs`;
  const bericht = [`Fassung ${f.nummer} (${f.kennung}, Stand ${f.stand})`, ...Object.entries(gruppen).sort((a, b) => b[1].unterwegs - a[1].unterwegs).map(([n, x]) => zeile(n, x)), zeile('zusammen', alles)].join('\n');
  lege(path.join(neu, 'groesse.txt'), bericht + '\n'); lege(path.join(neu, 'groesse.json'), JSON.stringify({fassung: f, gruppen, alles}, null, 1));
  rmSync(ziel, {recursive: true, force: true}); renameSync(neu, ziel);
  console.log(bericht); console.log(path.relative(process.cwd(), ziel) || '.');
}

/** Alle Module, die von hier aus fest eingebunden sind: die Seite holt sie gleichzeitig statt Ebene fuer Ebene. */
function importe(code, von) {
  const fertig = new Set(), offen = [von];
  while (offen.length) {
    const p = offen.pop(); if (fertig.has(p) || !code.has(p)) continue; fertig.add(p);
    for (const m of code.get(p).matchAll(/(?:^|[;}\s])(?:import|export)\s*(?:[\w*${}\s,]*?\bfrom\s*)?["']([^"']+)["']/g)) if (m[1] !== 'three') offen.push(path.posix.join(path.posix.dirname(p), m[1]));
  }
  return [...fertig];
}

function vercel(erlaubt, kennung, code) {
  const ewig = {key: 'Cache-Control', value: 'public, max-age=31536000, immutable'}, k = (source, ...headers) => ({source, headers});
  // connect-src 'self': was die Seite auch tut, sie spricht nur mit dem eigenen Server. Koop und Konto tragen ihre Adressen spaeter hier ein
  const regeln = ["default-src 'self'", `script-src 'self' 'wasm-unsafe-eval' ${erlaubt.join(' ')}`, "style-src 'self' 'unsafe-inline'", "img-src 'self' data: blob:", "font-src 'self' data:", "media-src 'self' blob:", "connect-src 'self' data: blob:", "worker-src 'self' blob:", "object-src 'none'", "base-uri 'none'", "form-action 'none'"].join('; ');
  return {$schema: 'https://openapi.vercel.sh/vercel.json', framework: null, buildCommand: '', installCommand: '', outputDirectory: 'public', trailingSlash: true,
    redirects: code.has('bild/messen.html') ? [{source: '/spiel/messen/', destination: `/spiel/f/${kennung}/bild/messen.html`, permanent: false}] : [],
    headers: [k('/spiel/(.*)', {key: 'X-Content-Type-Options', value: 'nosniff'}, {key: 'Referrer-Policy', value: 'no-referrer'}), k('/spiel/', {key: 'Content-Security-Policy', value: regeln}),
      k('/spiel/f/(.*)', ewig), k('/spiel/f/(.*)\\.(glsl|ush)', {key: 'Content-Type', value: 'text/plain; charset=utf-8'}), k('/spiel/lager/(.*)', ewig), k('/spiel/lager/br/(.*)', {key: 'Content-Encoding', value: 'br'}), k('/spiel/lager/(.*)\\.wasm', {key: 'Content-Type', value: 'application/wasm'}), k('/spiel/fassung.json', {key: 'Cache-Control', value: 'no-store'})]};
}

const bilderseite = html => html.replace('Ein Aufbauspiel in Unreal Engine 5', 'Ein Aufbauspiel').replace(/^\s*<nav>/m, `	<p><a href="/spiel/" style="display:inline-block;margin:.65em 0 .3em;padding:.55em 1.15em;background:var(--tinte);color:white;border-radius:.45em;font-weight:800;text-decoration:none">Lärchenfall spielen</a></p>
	<p style="font-size:1.05rem">Läuft im Browser, ohne Installation. Spielstände bleiben in diesem Browser.</p>
$&`);

if (process.argv[1] === import.meta.filename) {
  const [was, ...w] = process.argv.slice(2), wert = n => { const i = w.indexOf(n); return i < 0 ? undefined : w[i + 1]; };
  if (was === 'seite') console.log(`${seite()} Quelldateien in out/web/spiel`);
  else if (was === 'paket') await paket({ziel: wert('--ziel'), roh: w.includes('--roh'), guete: Number(wert('--guete') ?? 11), faeden: Number(process.env.FAEDEN ?? 2)});
  else halt('node Web/paket.mjs seite | paket [--ziel ordner] [--roh] [--guete n]');
}
