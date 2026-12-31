// Seite «Am Feuer» im Browser: nichts ragt hinaus, das Rezept folgt dem Fokus, Eingabe kocht, Verkauf schickt den Auftrag, Gesperrtes schweigt; dazu Drill und Fang in der Anzeige.
// node Tests/web/kochen.mjs [bild.png]   Daten: Tests/web/kochen_daten.json, geschrieben von «Angeln und Kochen: mit der Tastatur» mit KOCHEN_AUS
import http from 'http'; import fs from 'fs'; import path from 'path'; import { createRequire } from 'module';
const wurzel = path.resolve(import.meta.dirname, '../..'), { chromium } = createRequire(path.join(wurzel, 'Tools/Preview/package.json'))('playwright'), art = { '.js': 'text/javascript', '.html': 'text/html', '.css': 'text/css', '.json': 'application/json' };
const dienst = http.createServer((q, r) => { const f = path.join(wurzel, decodeURIComponent(q.url.split('?')[0])); if (!f.startsWith(wurzel) || !fs.existsSync(f) || fs.statSync(f).isDirectory()) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': art[path.extname(f)] || 'application/octet-stream' }); r.end(fs.readFileSync(f)); }).listen(0); await new Promise(r => dienst.once('listening', r));
const b = await chromium.launch(); let fehler = 0; const pruefe = (gut, was) => { if (!gut) { ++fehler; console.log('  FEHLER ' + was); } }, bild = process.argv[2], daten = 'Tests/web/kochen_daten.json', D = JSON.parse(fs.readFileSync(path.join(wurzel, daten)));
async function auf(frage, w = 1280, h = 720) {
  const k = await b.newContext({ viewport: { width: w, height: h }, hasTouch: w < 1000, isMobile: w < 1000 }), p = await k.newPage(); p.on('pageerror', e => pruefe(false, 'Seitenfehler ' + e.message)); p.on('console', m => { if (m.type() === 'error') pruefe(false, m.text()); });
  await p.goto(`http://localhost:${dienst.address().port}/Web/ui/probe.html?still=1&ruhig=1&${frage}`); await p.waitForFunction('window.ready', null, { timeout: 60000 }); await p.waitForTimeout(400); await p.evaluate(() => vor(.8)); await p.waitForTimeout(200); return p;
}
const seite = (nur, frage = '', w, h) => auf(`seite=kochen&seiten=../../${daten}&nur=${nur}&${frage}`, w, h), foto = async (p, n) => { if (bild) await p.screenshot({ path: bild.replace(/\.png$/, `_${n}.png`) }); };
const taste = async (p, ...n) => { for (const t of n) { await p.evaluate(t => { ui.taste(t); vor(.05); }, t); await p.waitForTimeout(60); } }, post = p => p.evaluate(() => auftraege.splice(0).filter(t => !/^druck/.test(t)).join()), wer = p => p.evaluate(() => document.activeElement?.dataset?.id || '');
{ // am Feuer: Eingabe kocht, unbekannte Rezepte sagen nur, wo man sucht
  const p = await seite('voll'); await foto(p, 'feuer'); pruefe(await wer(p) === 'ssteckfisch', 'zuerst gewaehlt: ' + await wer(p)); await post(p); await taste(p, 'ok'); let a = await post(p); pruefe(/angeln\.koche\.steckfisch/.test(a), 'Eingabe kocht nicht: ' + a);
  const zu = D.voll.speisen.findIndex(q => !q.kennt); pruefe(zu > 0, 'kein unbekanntes Rezept in den Daten'); await p.locator(`[data-id="s${D.voll.speisen[zu].id}"]`).click(); const t = await p.locator('.rezept').textContent(); pruefe(t.includes(D.voll.speisen[zu].t) && !/Hinein kommt/.test(t), 'das unbekannte Rezept verraet sich oder schweigt ganz'); await post(p); await taste(p, 'ok'); a = await post(p); pruefe(!/koche/.test(a), 'gesperrt und doch geschickt: ' + a);
  pruefe(await p.locator('.fischreihe figure').count() === D.voll.korb.filter(f => f.m > 0).length, 'Fische im Korb'); await p.context().close();
}
{ // am Laden: jeden Fisch einzeln oder alle
  const p = await seite('laden'); await foto(p, 'laden'); await post(p); await p.locator('[data-id="valle"]').click(); const f = D.laden.korb.find(f => f.m > 0); await p.locator(`[data-id="v${f.id}"]`).click(); const a = await post(p); pruefe(/angeln\.verkaufe\.alle/.test(a) && a.includes('angeln.verkaufe.' + f.id), 'Verkauf schickt nichts: ' + a); await p.context().close();
}
{ const p = await seite('leer'); await foto(p, 'leer'); await post(p); await taste(p, 'ok'); pruefe(!/koche/.test(await post(p)), 'ohne Fisch gekocht'); await p.context().close(); }
if (D.alle) for (const [w, h] of [[1920, 1300]]) { const p = await seite('alle', '', w, h); await foto(p, 'alle'); await p.context().close(); }
for (const [f, w, h] of [['', 1920, 1080], ['text=1.5', 1280, 720], ['geraet=pad', 1280, 800], ['geraet=finger', 844, 390], ['geraet=finger&text=1.5', 740, 360], ['geraet=finger', 390, 844]]) for (const n of ['voll', 'laden']) {
  const p = await seite(n, f, w, h), aus = await p.evaluate(() => { const L = []; for (const e of document.querySelectorAll('.seite :is(h1,h2,h3,p,small,b,span,button,.papier,figure)')) { const r = e.getBoundingClientRect(); if (!r.width || !r.height || e.closest('svg')) continue; if (r.left < -2 || r.right > innerWidth + 2) L.push('ragt hinaus: ' + (e.textContent || e.className).slice(0, 40)); } for (const e of document.querySelectorAll('.fischreihe figure')) if (e.scrollWidth > e.clientWidth + 2) L.push('Karte zu voll: ' + e.textContent); return L; });
  pruefe(!aus.length, `${n} ${w}x${h} ${f}: ${aus.slice(0, 4).join('; ')}`); await foto(p, `${n}_${w}x${h}${/1\.5/.test(f) ? '_gross' : ''}`); await p.context().close();
}
for (const [lage, text] of [['drill', 'Hol ein'], ['drillFlucht', 'gib Schnur'], ['fang', 'Laternenbarsch']]) for (const [f, w, h] of [['', 1280, 720], ['geraet=finger', 844, 390], ['geraet=finger', 390, 844]]) {
  const p = await auf(`lage=${lage}&${f}`, w, h), q = await p.evaluate(() => { const e = document.querySelector('.angeltafel'), r = e.getBoundingClientRect(); return { da: e.classList.contains('da'), t: e.innerText, l: r.left, r: r.right, o: r.top, u: r.bottom }; }); pruefe(q.da && q.t.includes(text) && q.l >= 0 && q.r <= w && q.o >= 0 && q.u <= h, `${lage} ${w}x${h}: ${JSON.stringify(q)}`); await foto(p, `${lage}_${w}x${h}`); await p.context().close();
}
await b.close(); dienst.close(); console.log(fehler ? fehler + ' Fehler' : 'alles gut'); process.exit(fehler ? 1 : 0);
