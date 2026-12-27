// Klangarbeiter: rechnet Klaenge vor oder holt sie aus der Ablage im Browser (IndexedDB). Laeuft neben dem Spiel, haelt das Bild nie auf.
// Beginnt von selbst mit seinem Anteil am Grundstock, denn waehrend die Welt entsteht, antwortet der Hauptfaden viele Sekunden lang nicht.
// Auftraege: {tu:'auf', teil, von} zuerst; {tu:'mach', k, v} Werte von Klang k in Fassung v schicken; {tu:'hall', rate} die zwei Raeume;
// {tu:'auf', neu: true} springt fuer ausgefallene Arbeiter ein und wartet auf Auftraege; {tu:'spielt', allein, ruhe} das Spiel laeuft: Vorrat nur noch mit Pausen rechnen, allein: diesen Rest uebernehmen, sonst den eigenen zurueckgeben.
import boot from './rechner.mjs';

const text = async () => { // eine kurze Netzstoerung darf das Spiel nicht stumm lassen: fuenf Versuche in rund acht Sekunden
  for (let i = 0, warte = 500; ; ++i, warte *= 2) try {
    const antwort = await fetch(new URL('rechner.wasm', import.meta.url), i ? {cache: 'reload'} : {});
    if (!antwort.ok) throw Error('rechner.wasm: ' + antwort.status);
    return await antwort.arrayBuffer();
  } catch (e) { if (i === 4) throw e; await new Promise(ja => setTimeout(ja, warte)); }
};
function summe(bytes) { // erkennt eine neue Fassung der Rezepte; ohne crypto.subtle, das es nur auf gesicherten Seiten gibt
  const w = new Uint32Array(bytes, 0, bytes.byteLength >> 2);
  let a = 0x811c9dc5, b = 0x1b873593;
  for (let i = 0; i < w.length; ++i) { a = Math.imul(a ^ w[i], 0x01000193); b = Math.imul(b + w[i], 0x9e3779b1) ^ (b >>> 15); }
  return bytes.byteLength.toString(36) + '-' + (a >>> 0).toString(36) + (b >>> 0).toString(36);
}
const wunsch = r => new Promise((ja, nein) => { r.onsuccess = () => ja(r.result); r.onerror = () => nein(r.error); });
async function oeffne(stand) { // null, wenn der Browser nichts aufheben will (privates Fenster, voller Speicher)
  try {
    const auf = indexedDB.open('aetheria-klang', 1);
    auf.onupgradeneeded = () => { auf.result.createObjectStore('klang'); auf.result.createObjectStore('stand'); };
    const db = await Promise.race([wunsch(auf), new Promise((_, nein) => setTimeout(nein, 4000, Error('Ablage antwortet nicht')))]);
    db.onversionchange = () => db.close();
    const t = db.transaction(['klang', 'stand'], 'readwrite'), s = t.objectStore('stand');
    if (await wunsch(s.get('fassung')) !== stand) { t.objectStore('klang').clear(); s.put(stand, 'fassung'); }
    return db;
  } catch { return null; }
}

let kern, db, liste, voll = false, allein = true; // voll: der Browser hebt nichts Neues mehr auf, Abgelegtes bleibt lesbar
const da = new Set(); // Schluessel in der Ablage
async function mach({k, v, her}) {
  if (!her && (!db || voll)) return {aus: 'nichts', abgelegt: false}; // rechnen, um nichts aufzuheben, lohnt sich nicht
  const id = liste[k][0], name = id + '/' + v, t0 = performance.now();
  if (db) {
    if (!her && da.has(name)) return {aus: 'ablage', abgelegt: true};
    try { // auch nachsehen, wenn ein anderer Arbeiter ihn gerechnet haben koennte: Lesen kostet eine Millisekunde, Rechnen fuenfzig
      const lager = db.transaction('klang').objectStore('klang'), q = await wunsch(her ? lager.get(name) : lager.getKey(name));
      if (q && !her) { da.add(name); return {aus: 'ablage', abgelegt: true}; }
      if (q) { const s = new Float32Array(q.w.length), g = q.g; for (let i = 0; i < s.length; ++i) s[i] = q.w[i] * g; return {s, aus: 'ablage', abgelegt: true, ms: performance.now() - t0}; }
    } catch { /* dann eben rechnen */ }
  }
  const n = kern.ccall('rechne', 'number', ['string', 'number'], [id, v]), ms = performance.now() - t0;
  const p = kern._werte() >>> 2, s = her ? kern.HEAPF32.slice(p, p + n) : null;
  if (db && !voll && n) {
    const w = kern._knapp() >>> 1, eintrag = {g: kern._staerke(), w: kern.HEAP16.slice(w, w + n)};
    try {
      const t = db.transaction('klang', 'readwrite'); t.objectStore('klang').put(eintrag, name);
      t.oncomplete = () => da.add(name); t.onabort = () => { voll = true; postMessage({tu: 'voll', k, v}); }; // der Grundstock wird trotzdem fertig gerechnet, nur nicht mehr aufgehoben
    } catch { db = null; }
  }
  return {s, aus: 'rechner', ms, abgelegt: !!db && !voll};
}
function hall({rate}) {
  const raum = gross => {
    const n = kern._hallLaenge(gross, rate);
    return [0, 1].map(c => { const p = kern._hallWerte(c) >>> 2; return kern.HEAPF32.slice(p, p + n); });
  };
  const kurz = raum(0), lang = raum(1);
  postMessage({tu: 'hall', rate, kurz, lang}, [...kurz, ...lang].map(a => a.buffer));
}

const vorn = [], hinten = [], tuer = new MessageChannel();
let laeuft = false, ruhe = 0, wecken = () => {}, einlass = () => {};
tuer.port2.onmessage = () => einlass();
const luft = () => new Promise(ja => { einlass = ja; tuer.port1.postMessage(0); }); // wartende Auftraege hereinlassen
const pause = ms => new Promise(ja => { const uhr = setTimeout(ja, ms); wecken = () => { clearTimeout(uhr); ja(); }; });
async function lauf() {
  if (laeuft || !kern) return;
  laeuft = true;
  while (vorn.length || hinten.length) {
    const neben = !vorn.length, a = vorn.shift() ?? hinten.shift();
    if (a.tu === 'hall') hall(a);
    else {
      let r;
      try { r = await mach(a); } catch (e) { r = {fehler: String(e?.message ?? e)}; }
      if (a.her || r.aus === 'rechner' || r.fehler) postMessage({tu: 'fertig', k: a.k, v: a.v, her: !!a.her, ...r}, r.s ? [r.s.buffer] : []);
      if (neben && ruhe && r.ms && !a.her && !vorn.length) await pause(r.ms * ruhe);
    }
    await luft();
  }
  laeuft = false;
}

async function beginne({teil, von, neu}) {
  const bytes = await text();
  kern = await boot({wasmBinary: bytes});
  liste = JSON.parse(kern.UTF8ToString(kern._liste()));
  db = await oeffne(summe(bytes));
  if (db) try { for (const k of await wunsch(db.transaction('klang').objectStore('klang').getAllKeys())) da.add(k); } catch { db = null; }
  postMessage({tu: 'bereit', liste, rate: kern._klangRate(), abgelegt: [...da], ablage: !!db});
  const frueh = [], rest = [], mein = l => l.flatMap(k => Array.from({length: liste[k][1]}, (_, v) => ({k, v}))).filter((_, i) => i % von === teil);
  if (!neu) frueh.push(...mein(liste.map((_, k) => k).filter(k => liste[k][3]).sort((a, b) => liste[a][3] - liste[b][3] || a - b)));
  if (db) rest.push(...mein(liste.map((_, k) => k).filter(k => !liste[k][3])));
  hinten.push(...frueh.map(a => ({...a, her: true})));
  if (allein) hinten.push(...rest); else if (rest.length) postMessage({tu: 'rest', liste: rest}); // das Spiel laeuft schon: einer genuegt
  lauf();
}

onmessage = ({data}) => {
  if (data.tu === 'auf') return beginne(data).catch(e => postMessage({tu: 'fehler', text: String(e?.message ?? e)}));
  if (data.tu === 'spielt') {
    ruhe = data.ruhe; allein = data.allein;
    if (!allein) { const rest = hinten.filter(a => !a.her); hinten.splice(0, hinten.length, ...hinten.filter(a => a.her)); if (rest.length) postMessage({tu: 'rest', liste: rest}); }
  } else if (data.tu === 'rest') hinten.push(...data.liste);
  else vorn.push(data);
  wecken();
  lauf();
};
