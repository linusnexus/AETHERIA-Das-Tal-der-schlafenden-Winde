// Bilder der Oberflaeche: node Tools/Preview/oberflaeche.mjs <ziel.png> 'lage=kampf&hinter=../../out/x.png' [BREITExHOEHE] [Sekunden] ['Ausdruck'] , beliebig oft hintereinander mit -- getrennt.
// Der Ausdruck laeuft vor der Aufnahme in der Seite (z. B. "ui.taste('runter')"). Grossbild je Punkt: DICHTE=2
import http from 'http'; import fs from 'fs'; import path from 'path'; import { createRequire } from 'module';
const require = createRequire(import.meta.url), { chromium } = require('playwright'), wurzel = path.resolve(import.meta.dirname, '../..'), art = { '.js': 'text/javascript', '.mjs': 'text/javascript', '.wasm': 'application/wasm', '.html': 'text/html', '.json': 'application/json', '.css': 'text/css', '.png': 'image/png', '.ttf': 'font/ttf' };
const dienst = http.createServer((q, r) => { const f = path.join(wurzel, decodeURIComponent(q.url.split('?')[0])); if (!f.startsWith(wurzel) || !fs.existsSync(f) || fs.statSync(f).isDirectory()) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': art[path.extname(f)] || 'application/octet-stream', 'cache-control': 'no-store' }); fs.createReadStream(f).pipe(r); }).listen(0);
const jobs = [[]]; for (const a of process.argv.slice(2)) if (a === '--') jobs.push([]); else jobs[jobs.length - 1].push(a);
const b = await chromium.launch(); let schlecht = 0;
for (const [ziel, frage = '', mass = '1920x1080', sek = '1.5', tat = ''] of jobs) {
  const [w, h] = mass.split('x').map(Number), finger = process.env.FINGER ? process.env.FINGER === '1' : w < 1000, k = await b.newContext({ viewport: { width: w, height: h }, deviceScaleFactor: +(process.env.DICHTE || (finger ? 2 : 1)), hasTouch: finger, isMobile: finger }), p = await k.newPage();
  p.on('console', m => { if (m.type() === 'error' || m.type() === 'warning') { if (/favicon/.test(m.text() + m.location().url)) return; console.log(m.text().slice(0, 600), m.location().url.split('/').pop()); schlecht++; } }); p.on('pageerror', e => { console.log('SEITENFEHLER', e.message, (e.stack || '').split('\n')[1]); schlecht++; });
  await p.goto(`http://localhost:${dienst.address().port}/Web/ui/probe.html?still=1&${frage}`); await p.waitForFunction('window.ready', null, { timeout: 60000 }); await p.evaluate(s => window.vor(s), +sek); if (tat) { const r = await p.evaluate(tat); if (r !== undefined && r !== null && typeof r !== 'object') console.log(ziel, r); await p.evaluate(() => window.vor(.05)); }
  await p.waitForTimeout(+(process.env.WARTE || 450)); await p.evaluate(() => window.vor(.02)); fs.mkdirSync(path.dirname(path.resolve(ziel)), { recursive: true }); await p.screenshot({ path: ziel }); console.log(ziel); await k.close();
}
await b.close(); dienst.close(); process.exit(schlecht ? 1 : 0);
