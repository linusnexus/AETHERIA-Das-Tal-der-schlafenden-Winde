// Bilder der Menueseiten: node Tests/web/menue_bilder.mjs <ziel.png> 'seite=titel&hinter=/Docs/Bilder/tal.jpg' [1920x1080] [Sekunden] ['Ausdruck'] , mehrere mit -- getrennt. DICHTE und WARTE wie in Tools/Preview/oberflaeche.mjs
import fs from 'node:fs'; import path from 'node:path'; import { browser } from './browser.mjs';
const jobs = [[]]; for (const a of process.argv.slice(2)) if (a === '--') jobs.push([]); else jobs.at(-1).push(a); const { b, url, zu } = await browser(); let schlecht = 0;
for (const [ziel, frage = '', mass = '1920x1080', sek = '4', tat = ''] of jobs) {
	const [w, h] = mass.split('x').map(Number), finger = w < 1000, c = await b.newContext({ viewport: { width: w, height: h }, deviceScaleFactor: +(process.env.DICHTE || (finger ? 2 : 1)), hasTouch: finger, isMobile: finger }), p = await c.newPage();
	p.on('console', m => { if (['error', 'warning'].includes(m.type()) && !/favicon/.test(m.text() + m.location().url)) { console.log(m.text().slice(0, 500)); ++schlecht; } }); p.on('pageerror', e => { console.log('SEITENFEHLER', e.message, (e.stack ?? '').split('\n')[1]); ++schlecht; });
	await p.goto(`${url}Tests/web/menue.html?still=1&${finger ? 'geraet=finger&' : ''}${frage}`); await p.waitForFunction('window.ready', null, { timeout: 60000 }); await p.waitForTimeout(250); await p.evaluate(s => vor(s), +sek); if (tat) { const r = await p.evaluate(tat); if (r != null && typeof r !== 'object') console.log(ziel, r); await p.evaluate(() => vor(.05)); }
	await p.waitForTimeout(+(process.env.WARTE || 450)); await p.evaluate(() => vor(.05)); fs.mkdirSync(path.dirname(path.resolve(ziel)), { recursive: true }); await p.screenshot({ path: ziel }); console.log(ziel); await c.close();
} await zu(); process.exit(schlecht ? 1 : 0);
