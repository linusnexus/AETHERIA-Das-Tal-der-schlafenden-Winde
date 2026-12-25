// Studio: macht aus Dateien von aether_studio Bilder, Boegen und Filmstreifen. Der Browser bleibt dafuer offen, darum dauert ein Bild Sekunden.
//   node Tools/studio.mjs <ziel.png> [name=wert ...] datei.aef ...     Auftrag; startet den Dienst, wenn keiner laeuft
//   node Tools/studio.mjs stand | ende                                 was laeuft; alle Dienste beenden
// Hoechstens zwei Dienste fuer alle Arbeitskopien auf dem Rechner, jeder mit einer Warteschlange. Nach zehn Minuten ohne Auftrag beendet sich ein Dienst selbst.
// Schalter: breite hoehe spalten zelle art=spiel|riss|ton|ecken|netz zeichner=auto|neu|alt guete einzeln=1 zeichenmass=1 json=1. Anleitung: Docs/Studio.md
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path'; import os from 'node:os'; import { spawn } from 'node:child_process'; import { createRequire } from 'node:module';
const FASSUNG = 1, PLAETZE = 2, RUHE = 600e3, SEITEN = 3, hier = import.meta.filename, wurzel = path.resolve(import.meta.dirname, '..'), ablage = process.env.AETHER_STUDIO || path.join(os.tmpdir(), 'aether-studio');
const schlaf = ms => new Promise(r => setTimeout(r, ms)), frei = () => { try { return +/MemAvailable:\s+(\d+)/.exec(fs.readFileSync('/proc/meminfo', 'utf8'))[1] / 1024; } catch { return 1e9; } }, karte = k => path.join(ablage, `dienst-${k}.json`);
fs.mkdirSync(ablage, { recursive: true });

// ------------------------------------------------------------------ Dienst
async function dienst(platz) {
  const { chromium } = createRequire(import.meta.url)('playwright'), schlange = [], kopien = new Map(); let browser = null, zuletzt = Date.now(), laeuft = null, bilder = 0; const seit = Date.now();
  const mime = { '.js': 'text/javascript', '.mjs': 'text/javascript', '.html': 'text/html; charset=utf-8', '.json': 'application/json', '.css': 'text/css', '.png': 'image/png', '.webp': 'image/webp', '.wasm': 'application/wasm', '.woff2': 'font/woff2' };
  const oeffne = async () => { if (browser?.isConnected()) return browser; browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--js-flags=--max-old-space-size=4000'] }); return browser; };
  // Jede Arbeitskopie bekommt einen eigenen Anschluss, damit absolute Pfade (/Shaders, /Web) auf ihre eigenen Dateien zeigen
  async function kopie(root) {
    let K = kopien.get(root); if (K) return K; K = { root, page: null, stand: 0, erlaubt: new Set(), ziele: new Set(), meldungen: [], fort: null }; kopien.set(root, K);
    K.server = http.createServer(async (q, r) => {
      const u = new URL(q.url, 'http://x'), p = decodeURIComponent(u.pathname), ende = (code, text = '') => { r.writeHead(code, { 'cache-control': 'no-store' }); r.end(text); };
      if (p.startsWith('/@/')) {
        const wo = u.searchParams.get('p');
        if (p === '/@/datei' && K.erlaubt.has(wo) && fs.existsSync(wo)) { r.writeHead(200, { 'content-type': 'application/octet-stream', 'cache-control': 'no-store' }); return fs.createReadStream(wo).pipe(r); }
        if (p === '/@/fort') { K.fort?.(+wo); return ende(204); }
        if (p === '/@/ziel' && q.method === 'POST' && K.ziele.has(wo)) { const b = []; for await (const s of q) b.push(s); fs.mkdirSync(path.dirname(wo), { recursive: true }); fs.writeFileSync(wo + '.neu', Buffer.concat(b)); fs.renameSync(wo + '.neu', wo); return ende(204); } return ende(404);
      }
      const f = path.join(root, p); if (!f.startsWith(root + path.sep) || !fs.existsSync(f) || !fs.statSync(f).isFile()) return ende(404); r.writeHead(200, { 'content-type': mime[path.extname(f)] || 'application/octet-stream', 'cache-control': 'no-store' }); if (q.method === 'HEAD') return r.end(); fs.createReadStream(f).pipe(r);
    }); await new Promise(ok => K.server.listen(0, '127.0.0.1', ok)); return K;
  }
  const neueste = root => { let m = 0; const geh = d => { let l = []; try { l = fs.readdirSync(d, { withFileTypes: true }); } catch {} for (const e of l) { const p = path.join(d, e.name); if (e.isDirectory()) { if (e.name !== 'node_modules') geh(p); } else if (/\.(js|mjs|glsl|html|json|ush)$/.test(e.name)) m = Math.max(m, fs.statSync(p).mtimeMs); } }; geh(path.join(root, 'Web/bild')); geh(path.join(root, 'Shaders')); try { m = Math.max(m, fs.statSync(path.join(root, 'Tools/Preview/viewer.js')).mtimeMs); } catch {} return m; };
  async function seite(K) { // frisch laden, wenn sich Zeichner oder Shader dieser Arbeitskopie geaendert haben
    const stand = neueste(K.root); if (K.page && !K.page.isClosed() && K.stand === stand) return false; if (K.page) await K.page.close().catch(() => {});
    const warm = [...kopien.values()].filter(q => q.page && q !== K).sort((a, b) => a.wann - b.wann); while (warm.length >= SEITEN) { const q = warm.shift(); await q.page.close().catch(() => {}); q.page = null; }
    const b = await oeffne(); K.page = await b.newPage(); K.page.setDefaultTimeout(240e3); K.meldungen = []; const merke = t => { t = String(t).slice(0, 2400); if (K.meldungen.length < 12 && !K.meldungen.includes(t) && !/GPU stall|favicon|status of 404|WebGL: too many errors/.test(t)) K.meldungen.push(t); };
    K.page.on('console', m => { if (m.type() === 'error' || m.type() === 'warning') merke(m.text()); }); K.page.on('pageerror', e => merke('Seitenfehler: ' + (e.stack || e.message))); K.page.on('crash', () => { merke('Die Seite ist abgestuerzt'); K.page = null; });
    await K.page.goto(`http://127.0.0.1:${K.server.address().port}/Web/bild/studio.html`); await K.page.waitForFunction('window.bereit', null, { timeout: 60e3 }); K.stand = stand; return true;
  }
  async function arbeite(j) {
    const a = j.auftrag, K = await kopie(a.kopie); K.erlaubt = new Set(a.dateien); K.ziele = new Set([a.ziel, ...a.dateien.map((_, k) => a.einzeln?.replace('#', String(k).padStart(3, '0')))].filter(Boolean)); K.wann = Date.now();
    for (let mal = 0; ; mal++) { let t = 0; try {
      const frisch = await seite(K); K.meldungen.length = frisch ? K.meldungen.length : 0; const wacht = new Promise((_, nein) => { const los = () => { clearTimeout(t); t = setTimeout(() => nein(new Error('Kein Fortschritt seit 180 Sekunden')), 180e3); }; K.fort = k => { los(); j.melde({ bild: k }); }; los(); });
      const e = await Promise.race([K.page.evaluate(q => window.auftrag(q).catch(f => ({ fehler: f.stack || String(f) })), a), wacht]); clearTimeout(t); bilder += e.bilder?.length || 0; return { ...e, meldungen: [...K.meldungen], frisch };
    } catch (f) { clearTimeout(t); const m = [...K.meldungen]; await K.page?.close().catch(() => {}); K.page = null; if (mal || /Fortschritt/.test(f.message)) return { fehler: f.message, meldungen: m }; await schlaf(300); } }
  }
  (async () => { for (;;) { const j = schlange.shift(); if (!j) { await schlaf(15); continue; } if (j.weg) continue; laeuft = j; const t = Date.now(); const e = await arbeite(j).catch(f => ({ fehler: f.stack || String(f) })); laeuft = null; zuletzt = Date.now(); j.fertig({ ...e, wartezeit: t - j.seit, dienst: platz }); } })();
  const server = http.createServer(async (q, r) => {
    if (q.url === '/stand') return r.end(JSON.stringify({ fassung: FASSUNG, pid: process.pid, platz, seit, bilder, warten: schlange.length + (laeuft ? 1 : 0), kopien: [...kopien.values()].filter(k => k.page).map(k => k.root), laeuft: laeuft && { kopie: laeuft.auftrag.kopie, ziel: laeuft.auftrag.ziel } }));
    if (q.url === '/ende') { r.end('{}'); return schluss(); }
    if (q.url !== '/auftrag' || q.method !== 'POST') { r.writeHead(404); return r.end(); }
    const b = []; for await (const s of q) b.push(s); const j = { auftrag: JSON.parse(Buffer.concat(b)), seit: Date.now(), melde: o => r.write(JSON.stringify(o) + '\n'), fertig: o => r.end(JSON.stringify({ fertig: true, ...o }) + '\n') }; zuletzt = Date.now(); r.writeHead(200, { 'content-type': 'application/x-ndjson' }); r.on('close', () => { j.weg = true; }); j.melde({ platz: schlange.length + (laeuft ? 1 : 0) }); schlange.push(j);
  });
  server.keepAliveTimeout = 1000; server.requestTimeout = 0; await new Promise(ok => server.listen(0, '127.0.0.1', ok)); fs.writeFileSync(karte(platz), JSON.stringify({ fassung: FASSUNG, pid: process.pid, port: server.address().port, seit }));
  async function schluss() { try { if (JSON.parse(fs.readFileSync(karte(platz), 'utf8')).pid === process.pid) fs.unlinkSync(karte(platz)); } catch {} await Promise.race([browser?.close(), schlaf(4000)]).catch(() => {}); process.exit(0); }
  for (const s of ['SIGTERM', 'SIGINT', 'SIGHUP']) process.on(s, schluss); process.on('uncaughtException', e => console.error(e)); process.on('unhandledRejection', e => console.error(e));
  setInterval(() => { if (!laeuft && !schlange.length && Date.now() - zuletzt > RUHE) schluss(); fs.utimes(karte(platz), new Date(), new Date(), () => {}); }, 5000);
  await oeffne().catch(e => console.error(e)); console.log(new Date().toISOString(), 'bereit', platz, server.address().port);
}

// ------------------------------------------------------------------ Kunde
const frage = (port, wohin, koerper, zeile) => new Promise((ok, nein) => { // http statt fetch: keine Zeitgrenze, solange der Dienst rechnet
  const q = http.request({ host: '127.0.0.1', port, path: wohin, method: koerper ? 'POST' : 'GET' }, r => { let rest = '', letzte = null; r.setEncoding('utf8'); r.on('data', s => { rest += s; for (let k; (k = rest.indexOf('\n')) >= 0; rest = rest.slice(k + 1)) { letzte = JSON.parse(rest.slice(0, k)); zeile?.(letzte); } }); r.on('end', () => ok(rest.trim() ? JSON.parse(rest) : letzte)); r.on('error', nein); });
  q.on('error', nein); if (!koerper) q.setTimeout(4000, () => q.destroy(new Error('stumm'))); q.end(koerper ? JSON.stringify(koerper) : undefined);
});
async function lebende() { const l = []; for (let k = 0; k < PLAETZE; k++) { let d; try { d = JSON.parse(fs.readFileSync(karte(k), 'utf8')); } catch { continue; } try { process.kill(d.pid, 0); const s = await frage(d.port, '/stand'); l.push({ ...d, ...s, port: d.port, platz: k }); } catch (e) { if (e.code === 'ESRCH' || e.code === 'ECONNREFUSED') try { fs.unlinkSync(karte(k)); } catch {} } } return l; }
async function starte(platz) { // genau einer startet, die anderen warten auf ihn
  const riegel = path.join(ablage, `start-${platz}`); try { fs.closeSync(fs.openSync(riegel, 'wx')); } catch { try { if (Date.now() - fs.statSync(riegel).mtimeMs > 40e3) fs.unlinkSync(riegel); } catch {} await schlaf(250); return; }
  try { if (fs.existsSync(karte(platz))) return; const log = fs.openSync(path.join(ablage, `dienst-${platz}.log`), 'w'); spawn('nice', ['-n', '5', process.execPath, hier, '--dienst', String(platz)], { detached: true, stdio: ['ignore', log, log], cwd: wurzel }).unref(); for (let k = 0; k < 200 && !fs.existsSync(karte(platz)); k++) await schlaf(100); } finally { try { fs.unlinkSync(riegel); } catch {} }
}
async function waehle(root) { // am liebsten der Dienst, der diese Arbeitskopie schon offen hat; ein zweiter kommt erst dazu, wenn sich drei Auftraege stauen
  for (let mal = 0; mal < 60; mal++) {
    const l = (await lebende()).filter(d => d.fassung === FASSUNG); const leer = [...Array(PLAETZE).keys()].find(k => !l.some(d => d.platz === k)); const stau = l.length ? Math.min(...l.map(d => d.warten)) : 99;
    if (leer !== undefined && stau >= 3 && (l.length === 0 || frei() > 4500)) { await starte(leer); if (!l.length) continue; }
    if (l.length) return l.sort((a, b) => a.warten * 3 + (a.kopien.includes(root) ? 0 : 4) - b.warten * 3 - (b.kopien.includes(root) ? 0 : 4))[0]; await schlaf(200);
  } throw new Error('Der Dienst startet nicht, siehe ' + path.join(ablage, 'dienst-0.log'));
}
const komma = (x, n = 1) => x.toFixed(n).replace('.', ','), teil = x => komma(x * 100, x < .1 ? 1 : 0) + ' %';
function bericht(e, a, sek) { // eine Zeile fuer das Ganze, Warnungen darunter
  const M = e.bilder.map(b => b.masse), viel = f => Math.max(...M.map(f)), z = []; z.push(`${path.relative(process.cwd(), a.ziel || a.einzeln)}  ${e.bilder.length} Bild${e.bilder.length > 1 ? 'er' : ''}, ${e.groesse.join(' x ')}, Zeichner ${e.zeichner}, ${komma(sek)} s${e.wartezeit > 400 ? ` (davon ${komma(e.wartezeit / 1000)} s gewartet)` : ''}`);
  if (a.art === 'spiel') { z.push(`  Licht: weiss bis ${teil(viel(m => m.weiss))}, sehr hell bis ${teil(viel(m => m.hell))}, fast schwarz bis ${teil(viel(m => m.dunkel))}, Spanne ${komma(M[0].p5, 2)} bis ${komma(M[0].p95, 2)}`);
    e.bilder.forEach((b, k) => { const wo = e.bilder.length > 1 ? `Bild ${k + 1} (${komma(b.t, 2)} s): ` : ''; if (b.masse.weiss > .015) z.push(`  Achtung ${wo}ausgebrannt, ${teil(b.masse.weiss)} reines Weiss um ${Math.round(b.masse.weissBei[0] * 100)} % von links, ${Math.round(b.masse.weissBei[1] * 100)} % von oben`); if (b.masse.p95 - b.masse.p5 < .18) z.push(`  Achtung ${wo}flau, Helligkeit nur ${komma(b.masse.p5, 2)} bis ${komma(b.masse.p95, 2)}`);
      if (b.zeichen) { const q = b.zeichen, gut = Math.max(q.rand - 1, q.randFarbe * 4) >= .6, blind = Math.max(q.blind - 1, q.blindFarbe * 4) >= .5; z.push(`  Bodenzeichen ${wo}Rand ${komma(q.rand, 2)} : 1, Farbabstand ${komma(q.randFarbe, 2)}, bei Rotgruenblindheit ${komma(q.blind, 2)} : 1, Fuellung ${komma(q.fuellung, 2)} : 1 -> ${gut && blind ? 'gut lesbar' : gut ? 'fuer Rotgruenblinde zu schwach' : 'ZU SCHWACH'}`); } }); }
  if (a.zeichenmass && !e.bilder.some(b => b.zeichen)) z.push('  Keine Bodenzeichen im Bild'); return z.join('\n');
}

const args = process.argv.slice(2);
if (args[0] === '--dienst') await dienst(+args[1]);
else if (args[0] === 'stand') { const l = await lebende(); if (!l.length) console.log('Kein Dienst laeuft'); for (const d of l) console.log(`Dienst ${d.platz} (pid ${d.pid}): ${d.bilder} Bilder seit ${Math.round((Date.now() - d.seit) / 60e3)} min, ${d.warten} Auftraege, offen: ${d.kopien.map(k => path.basename(k)).join(', ') || '-'}`); }
else if (args[0] === 'ende') { for (const d of await lebende()) { await frage(d.port, '/ende').catch(() => {}); console.log('beendet:', d.pid); } }
else {
  const o = {}, plain = []; for (const x of args) { const m = /^([a-z]+)=(.*)$/.exec(x); if (m && !fs.existsSync(x)) o[m[1]] = m[2]; else plain.push(x); } const [ziel, ...dateien] = plain; if (!ziel || !dateien.length) { console.error('Aufruf: node Tools/studio.mjs <ziel.png> [name=wert ...] datei.aef ...'); process.exit(2); }
  const fehlt = dateien.find(f => !fs.existsSync(f)); if (fehlt) { console.error('Datei fehlt: ' + fehlt); process.exit(2); } const w = +(o.breite || 640), h = +(o.hoehe || Math.round(w * 9 / 16));
  const a = { kopie: fs.realpathSync(o.kopie || wurzel), dateien: dateien.map(f => path.resolve(f)), ziel: ziel === '-' ? null : path.resolve(ziel), w, h, art: o.art || 'spiel', zeichner: o.zeichner || 'auto', guete: o.guete || 'voll', spalten: +(o.spalten || 0), zelle: +(o.zelle || 0), einzeln: o.einzeln ? path.resolve(o.einzeln === '1' ? ziel.replace(/\.png$/, '') + '_#.png' : o.einzeln) : null, zeichenmass: o.zeichenmass === '1', schild: o.schild === '1' }, t = Date.now(); let e = null;
  for (let mal = 0; mal < 3 && !e; mal++) try { const d = await waehle(a.kopie); e = await frage(d.port, '/auftrag', a); } catch (f) { if (mal === 2) { console.error('Studio: ' + f.message); process.exit(1); } await schlaf(400); }
  for (const m of e.meldungen || []) console.log('  ' + m.replace(/\n/g, '\n  ')); if (e.fehler) { console.error('Studio: ' + e.fehler); process.exit(1); } if (o.json === '1') console.log(JSON.stringify(e)); else console.log(bericht(e, a, (Date.now() - t) / 1000)); process.exit(0);
}
