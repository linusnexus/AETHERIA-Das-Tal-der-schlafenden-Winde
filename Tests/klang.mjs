// Klangprobe: spielt fuenf Aufnahmen des Kerns durch das echte Pult im Browser und vergleicht mit dem Mischer des Kerns.
//   out/cc/aether_sound out/klang szenen && Web/klang.sh && node Tests/klang.mjs [szene ...] [kalt wechsel stoerung voll]
// kalt: erster Besuch mit leerer Ablage in Echtzeit. wechsel: Pult dreimal neu. stoerung: der Klangrechner laedt nicht. voll: der Browserspeicher reicht nicht.
// Schreibt out/klang/<szene>_browser.wav. Prueft Pegel, Uebersteuern, Knackser, Stille, Takt und die Zeit im Hauptfaden.
import http from 'http'; import fs from 'fs'; import path from 'path'; import {createRequire} from 'module';
const wurzel = path.resolve(import.meta.dirname, '..'), require = createRequire(path.join(wurzel, 'Tools/Preview/x.js')), {chromium} = require('playwright');
const seite = path.join(wurzel, 'out/web/spiel'), probe = path.join(wurzel, 'out/klang'), RATE = 48000;
const art = {'.js': 'text/javascript', '.mjs': 'text/javascript', '.wasm': 'application/wasm', '.json': 'application/json', '.html': 'text/html'};
let kaputt = 0; // so viele Anfragen nach dem Klangrechner scheitern noch
const fehlt = ['klang/rechner.wasm'].filter(f => !fs.existsSync(path.join(seite, f)));
if (fehlt.length || !fs.existsSync(path.join(probe, 'aufbau.json'))) { console.error('Zuerst Web/klang.sh und out/cc/aether_sound out/klang szenen'); process.exit(2); }
const empfangen = new Map();
const dienst = http.createServer((q, r) => {
  const u = decodeURIComponent(q.url.split('?')[0]);
  if (q.method === 'POST') { const t = []; q.on('data', d => t.push(d)).on('end', () => { empfangen.set(u.slice(1), Buffer.concat(t)); r.end(); }); return; }
  if (u === '/') { r.writeHead(200, {'content-type': 'text/html', 'cross-origin-opener-policy': 'same-origin', 'cross-origin-embedder-policy': 'require-corp'}); return r.end('<!doctype html><title>Klangprobe</title><button id=k>Ton</button>'); }
  if (kaputt > 0 && u.endsWith('/rechner.wasm')) { --kaputt; r.writeHead(503); return r.end(); }
  const f = u.startsWith('/aufnahme/') ? path.join(probe, u.slice(10)) : path.join(seite, u);
  if (!f.startsWith(wurzel) || !fs.existsSync(f) || fs.statSync(f).isDirectory()) { r.writeHead(404); return r.end(); }
  r.writeHead(200, {'cross-origin-opener-policy': 'same-origin', 'cross-origin-embedder-policy': 'require-corp', 'content-type': art[path.extname(f)] || 'application/octet-stream'}); fs.createReadStream(f).pipe(r);
}).listen(0);
const ort = `http://localhost:${dienst.address().port}/`;
let schlecht = 0;
const pruefe = (gut, text) => { console.log((gut ? '  ok      ' : '  FEHLER  ') + text); if (!gut) ++schlecht; };

// ---------------------------------------------------------------- in der Seite: Aufnahme als Quelle des Kerns
const aufnahme = async name => { // haengt sich als window.aufnahme in die Seite
  const aufbau = await (await fetch('/aufnahme/aufbau.json')).json(), roh = await (await fetch('/aufnahme/' + name + '.kla')).arrayBuffer();
  const kopfB = aufbau.head.bytes, satz = aufbau.cue.stride, u = new Uint32Array(roh), n = u[1], bilder = []; let i = 2;
  for (let b = 0; b < n; ++b) { const [nc, nl, nr] = [u[i], u[i + 1], u[i + 2]]; i += 3; const k = i * 4; bilder.push({nc, nl, nr, k, c: k + kopfB, l: k + kopfB + nc * satz, r: k + kopfB + (nc + nl) * satz}); i += (kopfB + (nc + nl) * satz + nr) / 4; }
  const platz = new ArrayBuffer(kopfB + 256 * satz + 1024), ziel = new Uint8Array(platz), von = new Uint8Array(roh), P = {cues: kopfB, loops: kopfB + 128 * satz, rang: kopfB + 256 * satz}, zu = new Set(); let nr = 0;
  const quelle = {aufbau, f32: new Float32Array(platz), u32: new Uint32Array(platz), u16: new Uint16Array(platz), f64: new Float64Array(platz), kopf: 0, ...P,
    hole() { const b = bilder[Math.min(nr++, n - 1)]; ziel.set(von.subarray(b.k, b.k + kopfB), 0); let nc = 0; for (let j = 0; j < b.nc; ++j) { const a = b.c + j * satz; if (!zu.has(u[a >> 2])) { ziel.set(von.subarray(a, a + satz), P.cues + nc * satz); ++nc; } } quelle.u32[aufbau.head.fields.cues[0] >> 2] = nc; ziel.set(von.subarray(b.l, b.l + b.nl * satz), P.loops); for (let j = Math.min(nr, n) - 1; j >= 0; --j) if (bilder[j].nr) { ziel.set(von.subarray(bilder[j].r, bilder[j].r + bilder[j].nr), P.rang); break; } /* auch wenn das Bild mit der neuen Reihenfolge uebersprungen wurde */ },
    rangliste: z => new Uint8Array(platz, P.rang, z), ende: k => zu.add(k), spiel() {}, regler() {}};
  return {aufbau, roh, bilder, satz, u, n, quelle, zu, spring: b => { nr = b; }};
};
const inSeite = async ({name, rate, rund}) => {
  const {Klang} = await import('/klang/klang.js'), {Vorrat} = await import('/klang/vorrat.js');
  const lager = window.lager ||= new Vorrat({mb: 400}); await lager.bereit;
  const {aufbau, roh, bilder, satz, n, quelle} = await window.aufnahme(name);
  // Alles, was vorkommt, vorher rechnen lassen: geprueft wird das Pult, nicht die Wartezeit
  const F = aufbau.cue.fields, u16 = new Uint16Array(roh), brauche = new Set(); for (const b of bilder) for (const [a, z] of [[b.c, b.nc], [b.l, b.nl]]) for (let j = 0; j < z; ++j) brauche.add(u16[(a + j * satz + F.id[0]) >> 1] + ':' + u16[(a + j * satz + F.variant[0]) >> 1]);
  const paare = [...brauche].map(x => x.split(':').map(Number)).map(([k, v]) => [lager.nummer.get(aufbau.sounds[k][0]), v]); for (let w = 0; w < 1200; ++w) { let offen = 0; for (const [k, v] of paare) if (lager.klang[k].teile[v].st !== 3) { ++offen; lager.bestelle(k, v); } if (!offen) break; if (w === 1199) throw Error(offen + ' Klaenge fehlen'); await new Promise(r => setTimeout(r, 50)); }
  const ctx = new OfflineAudioContext(2, n * rate / 60, rate), klang = new Klang({kontext: ctx, vorrat: lager, kopf: rund}); await klang.bereit; await new Promise(r => setTimeout(r, 400)); klang.verbinde(quelle);
  const zeiten = []; let most = 0, kopf = 0;
  const halt = b => ctx.suspend(b / 60).then(() => { window.bei = b; const t = performance.now(); klang.bild(); zeiten.push(performance.now() - t); most = Math.max(most, klang.stimmen.size); kopf = Math.max(kopf, klang.hrtf); if (b + 1 < n) halt(b + 1); ctx.resume(); }); // immer nur ein Halt im Voraus
  halt(1);
  klang.bild(); const t0 = performance.now(), aus = await ctx.startRendering(), l = aus.getChannelData(0), r = aus.getChannelData(1), w = new Float32Array(l.length * 2); for (let j = 0; j < l.length; ++j) { w[j * 2] = l[j]; w[j * 2 + 1] = r[j]; }
  await fetch('/' + name, {method: 'POST', body: w.buffer}); zeiten.sort((a, b) => a - b);
  return {ms: zeiten.reduce((a, b) => a + b, 0) / zeiten.length, p99: zeiten[Math.floor(zeiten.length * .99)], most, kopf, dauer: (performance.now() - t0) / 1000, gestoert: klang.gestoert, stand: lager.stand()};
};

// Echtzeit: das Pult laeuft wie im Spiel, mit eigener Ausgabe und eigenem Vorrat. Notiert, was beim ersten Bedarf nicht bereitlag
const echt = async ({name, sekunden, wechsel = 0, warte = 'grundstock'}) => {
  const {Klang} = await import('/klang/klang.js'), {quelle, aufbau, n, spring} = await window.aufnahme(name), klang = window.klang = new Klang(), V = klang.vorrat;
  await V.bereit; const early = () => V.klang.every(q => !q.frueh || q.teile.every(t => t.st === 3)); if (warte === 'grundstock') while (!early()) await new Promise(r => setTimeout(r, 50)); else { const da = V.nimm; V.nimm = () => {}; while (V.klang.some((q, k) => q.frueh && q.teile.some((t, v) => t.st !== 3 && !V.eingang.some(e => e.k === k && e.v === v)))) await new Promise(r => setTimeout(r, 50)); V.nimm = da; } // eingang: die Welt entstand, der Hauptfaden kam nicht dazu
  const bereit = V.stand(); window.bittet = true; while (!klang.laeuft) await new Promise(r => setTimeout(r, 20)); klang.verbinde(quelle);
  const erst = new Map(), spaet = [], verloren = [], los = new Set(), beginne = klang.beginne, namen = aufbau.sounds, wechselZahlen = [];
  klang.beginne = function (key, p, dauer, ...r) { const id = namen[this.q.u16[p * 2 + this.F.id]][0], da = beginne.call(this, key, p, dauer, ...r), jetzt = performance.now(); if (da) { if (!dauer) los.add(key); if (erst.has(key)) { spaet.push([id, Math.round(jetzt - erst.get(key)[1]), dauer]); erst.delete(key); } } else if (!erst.has(key)) erst.set(key, [id, jetzt, dauer]); return da; };
  const ende = quelle.ende; quelle.ende = k => { if (erst.has(k)) { verloren.push(erst.get(k)[0]); erst.delete(k); } ende(k); };
  const t0 = performance.now(), zaehle = () => { let nah = 0, spielt = 0; for (const s of klang.leben) nah += s.art === 2; for (const q of V.klang) for (const t of q.teile) spielt += t.spielt; return {nah, hrtf: klang.hrtf, leben: klang.leben.size, spielt}; };
  let naechster = 1, stimmt = true; for (let b = 0; ;) { const t = (performance.now() - t0) / 1000; if (t > sekunden) break; b = Math.min(n - 1, Math.floor(t * 60)); spring(b); klang.bild(); if (wechsel && naechster <= wechsel && t > naechster * 1.5) { const vorher = zaehle(); klang.neu(); klang.ctx.resume(); ++naechster; wechselZahlen.push({vorher, leer: zaehle(), danach: vorher}); } else if (naechster > 1) { const z = zaehle(), w = wechselZahlen[naechster - 2]; if (w.danach === w.vorher || z.nah >= w.danach.nah) w.danach = z; stimmt &&= z.nah === z.hrtf && z.leben === z.spielt; } await new Promise(r => setTimeout(r, 8)); }
  for (let w = 0; w < 1200; ++w) { const v = V.stand(); if (!v.unterwegs && !v.offen) break; klang.bild(); await new Promise(r => setTimeout(r, 50)); } // was jetzt noch unterwegs ist, kommt nie mehr
  for (const [k, x] of erst) if (!x[2]) verloren.push(x[0]);
  return {bereit, los: los.size, gestoert: klang.gestoert, spaet, verloren, wechselZahlen, stimmt, zahl: zaehle(), stand: klang.stand(), offenFrueh: V.klang.filter(q => q.frueh && q.teile.some(t => t.st !== 3)).map(q => q.id)};
};

// ---------------------------------------------------------------- Messen
const db = x => 20 * Math.log10(Math.max(1e-7, x));
function miss(w) {
  let s = 0, spitze = 0, spruenge = 0, l = 0; const sek = [], n = w.length / 2;
  for (let k = 0; k < n; k += RATE) { let q = 0; for (let i = k; i < Math.min(n, k + RATE); ++i) q += w[i * 2] ** 2 + w[i * 2 + 1] ** 2; sek.push(Math.sqrt(q / 2 / RATE)); s += q; }
  for (let c = 0; c < 2; ++c) { l = 0; for (let i = 0; i < n; ++i) { const x = w[i * 2 + c]; spitze = Math.max(spitze, Math.abs(x)); if (Math.abs(x - l) > .5) ++spruenge; l = x; } }
  // Baender: einfache Paare aus Tiefpaessen
  const band = [120, 500, 2000, 7000].map(f => { const k = 1 - Math.exp(-2 * Math.PI * f / RATE); let a = 0, b = 0, q = 0; for (let i = 0; i < n; ++i) { const x = (w[i * 2] + w[i * 2 + 1]) / 2; a += k * (x - a); b += k * (a - b); q += b * b; } return q / n; }); const alle = (() => { let q = 0; for (let i = 0; i < n; ++i) q += ((w[i * 2] + w[i * 2 + 1]) / 2) ** 2; return q / n; })();
  const baender = [band[0], band[1] - band[0], band[2] - band[1], band[3] - band[2], alle - band[3]].map(x => db(Math.sqrt(Math.max(0, x))));
  let klick = 0; { // Knackser: ein Sprung, der weit aus seiner Umgebung ragt
    for (let i = 40, zuletzt = -1e9; i < n - 40; ++i) { const x = (w[i * 2] + w[i * 2 + 1]) / 2, v = (w[i * 2 - 2] + w[i * 2 - 1]) / 2, d = Math.abs(x - v); if (d < .06 || i - zuletzt < 400) continue; let m = 0; for (let j = -36; j < 36; ++j) if (Math.abs(j) > 3) m = Math.max(m, Math.abs(w[(i + j) * 2] + w[(i + j) * 2 + 1] - w[(i + j - 1) * 2] - w[(i + j - 1) * 2 + 1]) / 2); if (d > 6 * m) { ++klick; zuletzt = i; } } }
  return {rms: db(Math.sqrt(s / 2 / n)), spitze, spruenge, sek, baender, klick};
}
function wav(datei, w) { const b = Buffer.alloc(44 + w.length * 2); b.write('RIFF', 0); b.writeUInt32LE(36 + w.length * 2, 4); b.write('WAVEfmt ', 8); b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(2, 22); b.writeUInt32LE(RATE, 24); b.writeUInt32LE(RATE * 4, 28); b.writeUInt16LE(4, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(w.length * 2, 40); for (let i = 0; i < w.length; ++i) b.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(w[i] * 32767))), 44 + i * 2); fs.writeFileSync(datei, b); }

{ // jeder Klang, den eine Seite der Oberflaeche nennt, muss es im Kern geben
  const kennt = new Set(JSON.parse(fs.readFileSync(path.join(probe, 'aufbau.json'))).sounds.map(s => s[0])), nennt = new Map(), geh = d => { for (const e of fs.existsSync(d) ? fs.readdirSync(d, {withFileTypes: true}) : []) { const f = path.join(d, e.name); if (e.isDirectory()) geh(f); else if (/\.m?js$/.test(e.name)) for (const m of fs.readFileSync(f, 'utf8').matchAll(/['"`](ui\.[a-z.]+)['"`]/g)) nennt.set(m[1], e.name); } };
  geh(path.join(wurzel, 'Web')); const fremd = [...nennt].filter(([id]) => !kennt.has(id)); pruefe(!fremd.length, `Oberflaeche nennt ${nennt.size} Klaenge` + (fremd.length ? ', unbekannt: ' + fremd.map(x => x.join(' in ')).join(', ') : ', alle bekannt'));
}
const browser = await chromium.launch({args: ['--autoplay-policy=user-gesture-required']}), p = await browser.newPage(), meldungen = [];
p.on('console', m => { if (process.env.LAUT) console.log('  [' + m.type() + '] ' + m.text()); if (m.type() === 'warning' || m.type() === 'error') meldungen.push(m.text()); }); p.on('pageerror', e => meldungen.push('SEITENFEHLER ' + e.message));
p.setDefaultTimeout(150000); await p.goto(ort);
const alle = ['platz', 'grotte', 'nacht', 'nyxar', 'muehle'], proben = ['kalt', 'wechsel', 'stoerung', 'voll'], will = process.argv.slice(2), nur = will.some(x => alle.includes(x) || proben.includes(x)), wunsch = will.filter(x => alle.includes(x));
await p.evaluate('window.aufnahme = ' + aufnahme);
for (const name of nur ? wunsch : alle) {
  const z = await Promise.race([p.evaluate(inSeite, {name, rate: RATE, rund: +(process.env.KOPF ?? 12)}), new Promise((_, nein) => setTimeout(async () => nein(Error(name + ': haengt bei Bild ' + await p.evaluate('window.bei'))), +(process.env.FRIST ?? 90) * 1000))]), b = empfangen.get(name), w = new Float32Array(b.buffer.slice(b.byteOffset, b.byteOffset + b.length)), k = fs.readFileSync(path.join(probe, name + '.f32')), v = new Float32Array(k.buffer.slice(k.byteOffset, k.byteOffset + k.length));
  wav(path.join(probe, name + '_browser.wav'), w); const A = miss(w), B = miss(v), ab = A.sek.map((x, i) => Math.max(db(x), -60) - Math.max(db(B.sek[i]), -60));
  console.log(`${name}: ${z.most} Stimmen, ${z.kopf} rund um den Kopf, gerechnet in ${z.dauer.toFixed(1)} s; Baender ${A.baender.map((x, i) => (x - B.baender[i]).toFixed(1)).join(' ')} dB; je Sekunde ${ab.map(x => x.toFixed(1)).join(' ')}`);
  pruefe(Math.abs(A.rms - B.rms) <= 2, `Pegel ${A.rms.toFixed(1)} dB, Mischer ${B.rms.toFixed(1)} dB`);
  pruefe(ab.filter(x => Math.abs(x) > 4).length === 0, `Verlauf folgt dem Mischer (${ab.filter(x => Math.abs(x) > 4).length} von ${ab.length} Sekunden weiter als 4 dB weg)`);
  pruefe(A.spitze < .999, `Spitze ${A.spitze.toFixed(2)}, Mischer ${B.spitze.toFixed(2)}`);
  pruefe(A.spruenge <= B.spruenge && A.klick <= B.klick + 1, `Spruenge ueber .5: ${A.spruenge} (Mischer ${B.spruenge}), Knackser ${A.klick} (Mischer ${B.klick})`);
  pruefe(A.sek.every((x, i) => db(x) > -62 || db(B.sek[i]) < -58), 'keine stumme Sekunde');
  pruefe(z.ms < .4 && !z.gestoert, `Hauptfaden ${z.ms.toFixed(3)} ms je Bild, 99 % unter ${z.p99.toFixed(2)} ms`);
}
// ---------------------------------------------------------------- Echtzeit, jede Probe in einem frischen Browserprofil
async function frisch(auftrag, {mb = 0, weg = 0} = {}) {
  const k = await browser.newContext(), q = await k.newPage(); q.setDefaultTimeout(200000); q.on('pageerror', e => meldungen.push('SEITENFEHLER ' + e.message)); if (process.env.LAUT) q.on('console', m => console.log('  [' + m.type() + '] ' + m.text()));
  kaputt = weg; await q.goto(ort); if (mb) { const c = await k.newCDPSession(q); await c.send('Storage.overrideQuotaForOrigin', {origin: ort.slice(0, -1), quotaSize: mb * 1048576}); }
  await q.evaluate('window.aufnahme = ' + aufnahme); const lauf = q.evaluate(echt, auftrag); await q.waitForFunction(() => window.bittet); await q.click('#k'); const e = await lauf; await k.close(); return e;
}
const probe2 = x => !nur || will.includes(x), kurz = l => l.map(x => Array.isArray(x) ? x[0] + ' ' + x[1] + ' ms' : x).join(', ');
if (probe2('kalt')) for (const [name, warte] of [['nacht', 'grundstock'], ['nacht', 'eingang'], ['platz', 'grundstock'], ['muehle', 'grundstock']]) {
  const e = await frisch({name, warte, sekunden: 20}), schlag = e.spaet.filter(x => !x[2]); console.log(`kalt ${name}${warte === 'eingang' ? ' gleich nach dem Laden' : ''}: Grundstock ${e.bereit.da} Klaenge, ${e.bereit.mb.toFixed(0)} MB, gerechnet ${(e.bereit.ms / 1000).toFixed(1)} s; spaeter Einsatz: ${kurz(e.spaet) || 'keiner'}; ausgefallen: ${kurz(e.verloren) || 'keiner'}`);
  pruefe(e.los > 20 && !e.gestoert && !e.verloren.length && !schlag.length, `erster Besuch ${name}: alle ${e.los} Klaenge setzen beim ersten Mal sofort ein`);
}
if (probe2('wechsel')) {
  const e = await frisch({name: 'nacht', sekunden: 8, wechsel: 3}), z = x => `${x.nah}/${x.hrtf} nah, ${x.leben}/${x.spielt} Stimmen`; console.log('wechsel: ' + e.wechselZahlen.map(w => `${z(w.vorher)} -> ${z(w.leer)} -> ${z(w.danach)}`).join('; '));
  pruefe(e.wechselZahlen.length === 3 && e.stimmt && e.zahl.nah === e.zahl.hrtf && e.zahl.leben === e.zahl.spielt, 'nach drei neuen Pulten stimmen Zaehler und Klangpuffer in jedem Bild mit den Stimmen ueberein'); pruefe(e.wechselZahlen.every(w => w.vorher.leben > 0 && !w.leer.leben && !w.leer.hrtf && !w.leer.spielt && w.danach.nah > 0), 'das alte Pult hinterlaesst nichts, das neue ortet wieder rund um den Kopf');
}
if (probe2('stoerung')) for (const [weg, text] of [[4, 'zwei kurze Stoerungen'], [10, 'alle Arbeiter fallen aus']]) { // zwei Arbeiter mit je fuenf Versuchen
  const e = await frisch({name: 'platz', sekunden: 4}, {weg}); console.log(`stoerung: ${text}, danach ${e.bereit.da} Klaenge bereit`); pruefe(!kaputt && !e.stand.stumm && e.bereit.da > 90 && e.stand.stimmen > 0, text + ': das Tal klingt trotzdem');
}
if (probe2('voll')) {
  const e = await frisch({name: 'platz', sekunden: 10}, {mb: 3}); console.log(`voll: ${JSON.stringify(e.stand.vorrat)}`); pruefe(e.stand.vorrat.voll && !e.offenFrueh.length && !e.stand.vorrat.unterwegs && !e.verloren.length && e.los > 10, `Browserspeicher voll: der Grundstock wird trotzdem fertig${e.offenFrueh.length ? ', offen: ' + e.offenFrueh.join(' ') : ''}${e.verloren.length ? ', ausgefallen: ' + e.verloren.join(' ') : ''}`);
}
pruefe(!meldungen.length, 'keine Meldung in der Konsole' + (meldungen.length ? ': ' + meldungen.slice(0, 3).join(' | ').slice(0, 600) : ''));
await browser.close(); dienst.close(); console.log(schlecht ? schlecht + ' Fehler' : 'Klangprobe gut'); process.exit(schlecht ? 1 : 0);
