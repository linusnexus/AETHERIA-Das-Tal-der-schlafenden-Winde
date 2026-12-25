// Server fuer das Browserspiel, zum Entwickeln und fuer die Proben. Keine Abhaengigkeiten.
//
//   node Tools/web_server.mjs [--port 8080]              Werkstatt: Quellen aus Web/ zuerst, dann das Gebaute aus out/web. Datei aendern, Seite neu laden, fertig.
//   node Tools/web_server.mjs out/paket [--port 8080]    Paket: gleiche Kopfzeilen, Umleitungen und Komprimierung wie auf Vercel (vercel.json)
//
// Proben stoeren die Leitung ueber server.stoert = pfad => ({tempo: 50000}) oder {abriss: 1000}, {warte: 500}, {status: 503}, {stumm: true}.
import {createServer} from 'node:http';
import {createHash} from 'node:crypto';
import {readFile, stat} from 'node:fs/promises';
import {existsSync, readFileSync} from 'node:fs';
import {promisify} from 'node:util';
import {brotliCompress, brotliDecompressSync, constants} from 'node:zlib';
import path from 'node:path';

const presse = promisify(brotliCompress), wurzel = path.resolve(import.meta.dirname, '..'), ab = (...p) => path.join(wurzel, ...p);
const arten = {html: 'text/html; charset=utf-8', js: 'text/javascript; charset=utf-8', mjs: 'text/javascript; charset=utf-8', css: 'text/css; charset=utf-8', json: 'application/json; charset=utf-8', txt: 'text/plain; charset=utf-8',
  svg: 'image/svg+xml', wasm: 'application/wasm', ttf: 'font/ttf', woff2: 'font/woff2', jpg: 'image/jpeg', png: 'image/png', webp: 'image/webp', wav: 'audio/wav', map: 'application/json'};
const presst = /^(text\/|application\/(json|wasm|x-javascript)|image\/svg)/; // was Vercel von sich aus komprimiert

/** Wo eine Adresse in der Werkstatt liegt. Quellen gehen vor, damit niemand eine veraltete Kopie aus out/ sieht. */
function werkstatt(pfad) {
  const [erst, ...rest] = pfad.replace(/^\/+/, '').split('/'), rumpf = rest.join('/');
  if (erst === 'spiel') {
    const p = rumpf || 'spiel.html';
    return [ab('Web', p), ab('out/web/spiel', p), ...(/^three\.\w+\.js$/.test(p) ? [ab('Tools/Preview/node_modules/three/build', p)] : []), ...(p === 'viewer.js' ? [ab('Tools/Preview/viewer.js')] : []),
      ...(p.startsWith('schrift/') ? [ab('Content/Fonts', p.slice(8))] : [])];
  }
  const ort = {bilder: 'Docs/Bilder', schrift: 'Content/Fonts', Shaders: 'Shaders', proben: 'Tests/web'}[erst];
  return [ab('out/web', pfad.endsWith('/') ? pfad + 'index.html' : pfad), ...(ort ? [ab(ort, rumpf)] : []), ...(pfad === '/' ? [ab('Web/index.html')] : [])];
}

/** Regeln aus vercel.json: nur, was unsere Pakete benutzen ((.*), feste Pfade, Kopfzeilen, Umleitungen, trailingSlash). */
export function regelwerk(datei) {
  const v = existsSync(datei) ? JSON.parse(readFileSync(datei, 'utf8')) : {}, muster = s => RegExp('^' + s + '$');
  return {schraeg: v.trailingSlash, kopf: (v.headers ?? []).map(h => [muster(h.source), h.headers]), um: (v.redirects ?? []).map(r => [muster(r.source), r.destination, r.permanent ? 308 : 307])};
}

export async function diene({paket = '', port = 0, ort = '127.0.0.1'} = {}) {
  const oeffentlich = paket && path.resolve(paket, 'public'), regeln = paket ? regelwerk(path.join(paket, 'vercel.json')) : {kopf: [], um: []}, lager = new Map();
  const ich = {stoert: null, anfragen: []};
  async function finde(pfad) {
    const orte = paket ? [path.join(oeffentlich, pfad.endsWith('/') ? pfad + 'index.html' : pfad)] : werkstatt(pfad);
    for (const o of orte) if (o.startsWith(paket ? oeffentlich : wurzel)) { const s = await stat(o).catch(() => null); if (s?.isFile()) return {datei: o, stand: s.mtimeMs + '.' + s.size}; }
    return null;
  }
  const server = createServer(async (frage, antwort) => {
    const pfad = decodeURIComponent(new URL(frage.url, 'http://x').pathname), stoerung = ich.stoert?.(pfad, frage) || {};
    ich.anfragen.push({pfad, methode: frage.method, zeit: performance.now()});
    try {
      if (stoerung.warte) await new Promise(f => setTimeout(f, stoerung.warte));
      if (stoerung.stumm) return;                       // nimmt an und antwortet nie
      if (stoerung.weg) return antwort.destroy();       // Verbindung sofort weg
      if (stoerung.status) return antwort.writeHead(stoerung.status).end();
      const um = regeln.um.find(([m]) => m.test(pfad));
      if (um) return antwort.writeHead(um[2], {location: um[1]}).end();
      if (regeln.schraeg && !pfad.endsWith('/') && !path.extname(pfad)) return antwort.writeHead(308, {location: pfad + '/'}).end();
      const da = await finde(pfad);
      if (!da) return antwort.writeHead(404, {'content-type': 'text/plain; charset=utf-8', 'cache-control': 'no-store'}).end('Nicht gefunden: ' + pfad);
      const kopf = {'content-type': arten[path.extname(da.datei).slice(1)] ?? 'application/octet-stream', 'cache-control': paket ? 'public, max-age=0, must-revalidate' : 'no-store'};
      for (const [m, zeilen] of regeln.kopf) if (m.test(pfad)) for (const {key, value} of zeilen) kopf[key.toLowerCase()] = value;
      let inhalt = await readFile(da.datei); const br = /\bbr\b/.test(frage.headers['accept-encoding'] ?? '');
      kopf.etag = `"${createHash('sha1').update(inhalt).digest('base64url').slice(0, 16)}"`;
      if (frage.headers['if-none-match'] === kopf.etag) return antwort.writeHead(304, kopf).end();
      if (kopf['content-encoding'] === 'br' && !br) { inhalt = brotliDecompressSync(inhalt); delete kopf['content-encoding']; }
      else if (paket && br && !kopf['content-encoding'] && inhalt.length > 1000 && presst.test(kopf['content-type'])) {
        const name = da.datei + da.stand;
        if (!lager.has(name)) lager.set(name, await presse(inhalt, {params: {[constants.BROTLI_PARAM_QUALITY]: 5}}));
        inhalt = lager.get(name); kopf['content-encoding'] = 'br';
      }
      antwort.writeHead(200, {...kopf, 'content-length': inhalt.length});
      if (frage.method === 'HEAD') return antwort.end();
      const {tempo, abriss} = stoerung;
      if (abriss !== undefined) { antwort.write(inhalt.subarray(0, abriss)); return setTimeout(() => antwort.destroy(), 20); }
      if (!tempo) return antwort.end(inhalt);
      for (let n = 0, st = Math.max(1, Math.round(tempo / 20)); n < inhalt.length && !antwort.destroyed; n += st) { antwort.write(inhalt.subarray(n, n + st)); await new Promise(f => setTimeout(f, 50)); }
      antwort.end();
    } catch (e) { if (!antwort.headersSent) antwort.writeHead(500); antwort.end(String(e)); }
  });
  await new Promise((f, r) => server.once('error', r).listen(port, ort, f));
  return Object.assign(ich, {port: server.address().port, url: `http://${ort}:${server.address().port}`, zu: () => new Promise(f => { server.close(f); server.closeAllConnections(); })});
}

if (process.argv[1] === import.meta.filename) {
  const w = process.argv.slice(2), i = w.indexOf('--port'), port = i < 0 ? 8080 : Number(w.splice(i, 2)[1]);
  const s = await diene({paket: w[0], port}).catch(e => { console.error(e.code === 'EADDRINUSE' ? `Anschluss ${port} ist besetzt, mit --port einen anderen nehmen.` : e.message); process.exit(1); });
  console.log(`${w[0] ? 'Paket ' + w[0] : 'Werkstatt'}: ${s.url}/spiel/`);
}
