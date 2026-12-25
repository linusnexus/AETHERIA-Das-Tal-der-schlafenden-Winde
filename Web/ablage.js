// Wo die Dateien des Spiels liegen und wie sie sicher ankommen. Laeuft im Fenster und in Arbeitern, kennt keine Oberflaeche.
// Im Paket liegt der Code in einem Ordner je Fassung, alles Grosse mit seiner Pruefsumme im Namen in einem gemeinsamen Lager.
// Eine offene Seite fragt damit nie nach Dateien einer anderen Fassung. Beim Entwickeln gilt jeder Pfad, wie er dasteht.
//
//   adresse('bild/fx/vharok.glsl')          wirkliche Adresse, zum Beispiel fuer Bilder und Schriften
//   await hole('welt/tal.bin', {melde})     Uint8Array; melde(geholt, gesamt) in Bytes nach dem Entpacken
//   await text(pfad)  json(pfad)  wasm(pfad)  modul(pfad)
//   leitung                                 Zustand der Verbindung: 'gut', 'zaeh', 'weg' (Ereignis 'wechsel'), Ladestand (Ereignis 'stand')
//   vorrat('bild/')                         nach dem Start den Rest still auf Vorrat holen; wacht(f) meldet eine neue Fassung auf dem Server
//
// hole() gibt bei einem Abriss nicht auf, sondern setzt beim angefangenen Stueck wieder an, bis es geht oder signal abbricht.
import teile from './teile.js';

const hier = new URL('.', import.meta.url);

/** kennung aendert sich mit jeder Datei, nummer zaehlt aufwaerts; beim Entwickeln 'werkstatt' und 0. */
export const fassung = teile?.fassung ?? {kennung: 'werkstatt', nummer: 0, stand: '', zeit: ''};

const rein = pfad => pfad.replace(/^(\.?\/)+/, '');
const eintrag = pfad => teile?.lager[rein(pfad)]; // [Bytes entpackt, Bytes unterwegs, Ordner, Pruefsumme je Stueck ...]

function stuecke(pfad) {
  const p = rein(pfad), e = eintrag(p);
  if (!e) return [{url: new URL(p, hier).href, summe: ''}];
  const punkt = p.lastIndexOf('.');
  return e.slice(3).map(summe => ({url: new URL(`${teile.ort}${e[2]}/${p.slice(0, punkt)}.${summe}${p.slice(punkt)}`, hier).href, summe}));
}

export function adresse(pfad) {
  const alle = stuecke(pfad);
  if (alle.length > 1) throw Error(`${pfad} liegt im Paket in ${alle.length} Stuecken, bitte mit hole() laden`);
  return alle[0].url;
}
/** Bytes nach dem Entpacken; 0, wenn unbekannt (beim Entwickeln). */
export const groesse = pfad => eintrag(pfad)?.[0] ?? 0;
/** Bytes, die dafuer wirklich durch die Leitung gehen; 0, wenn unbekannt. */
export const fracht = pfad => eintrag(pfad)?.[1] ?? 0;
/** Pfade im Lager, die so beginnen. Leer beim Entwickeln. */
export const lager = (anfang = '') => Object.keys(teile?.lager ?? {}).filter(p => p.startsWith(anfang));

const saetze = {
  netz: 'Die Verbindung ist abgerissen.',
  server: 'Der Server antwortet gerade nicht richtig.',
  fehlt: 'Auf dem Server fehlt eine Datei des Spiels.',
  veraltet: 'Auf dem Server liegt inzwischen eine neue Fassung des Spiels.',
  verdorben: 'Eine Datei des Spiels kam beschädigt an.'
};
/** art: netz, server, fehlt, veraltet, verdorben. satz ist fuer Menschen, message nennt auch die Datei. */
export class Ladefehler extends Error {
  constructor(art, pfad, genau = '') {
    super(`${saetze[art]} (${pfad}${genau && ', ' + genau})`);
    Object.assign(this, {name: 'Ladefehler', art, pfad, satz: saetze[art]});
  }
}

class Leitung extends EventTarget {
  zustand = 'gut';
  /** Bytes nach dem Entpacken und offene Dateien, ueber alle laufenden Ladungen dieser Seite */
  geholt = 0; erwartet = 0; offen = 0;
  /** ms: ab wann eine stille Leitung zaeh heisst, wann neu angesetzt wird, Pausen zwischen den Versuchen */
  takt = {zaeh: 5000, still: 20000, pausen: [400, 900, 2000, 4000, 7000, 10000]};
  #zuletzt = 0; #uhr = 0; #wecker = new Set();
  /** Nicht laenger warten, sofort neu versuchen. */
  jetzt() { for (const los of [...this.#wecker]) los(); }
  setze(zustand) {
    if (this.zustand === zustand) return;
    this.zustand = zustand;
    this.dispatchEvent(new Event('wechsel'));
  }
  beginnt(bytes) {
    ++this.offen; this.erwartet += bytes; this.#zuletzt = performance.now();
    this.#uhr ||= setInterval(() => {
      if (this.zustand === 'gut' && performance.now() - this.#zuletzt > this.takt.zaeh) this.setze('zaeh');
    }, 250);
    this.dispatchEvent(new Event('stand'));
  }
  bringt(bytes) {
    this.geholt += bytes;
    if (bytes > 0) { this.#zuletzt = performance.now(); this.setze('gut'); }
    this.dispatchEvent(new Event('stand'));
  }
  endet() {
    if (!--this.offen) { clearInterval(this.#uhr); this.#uhr = 0; this.setze('gut'); }
    this.dispatchEvent(new Event('stand'));
  }
  pause(ms, signal) {
    return new Promise((weiter, ab) => {
      const ende = () => { clearTimeout(uhr); this.#wecker.delete(los); signal?.removeEventListener('abort', halt); };
      const los = () => { ende(); weiter(); }, halt = () => { ende(); ab(signal.reason); };
      const uhr = setTimeout(los, ms);
      this.#wecker.add(los);
      signal?.addEventListener('abort', halt, {once: true});
    });
  }
}
export const leitung = new Leitung();
globalThis.addEventListener?.('online', () => leitung.jetzt());

/** Welche Fassung gerade auf dem Server liegt. */
export async function dort() {
  if (!teile) return fassung;
  const antwort = await fetch(new URL(teile.kopf, hier), {cache: 'no-store'});
  if (!antwort.ok) throw new Ladefehler('server', 'fassung.json', 'Status ' + antwort.status);
  return antwort.json();
}

async function stimmt(bytes, summe) {
  if (!summe || !globalThis.crypto?.subtle) return true; // ohne https gibt es keine Pruefsumme
  const roh = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
  return btoa(String.fromCharCode(...roh.subarray(0, 9))).replaceAll('+', '-').replaceAll('/', '_').startsWith(summe);
}

async function einmal({url, summe}, pfad, bringt, {signal, eilig, frisch}) {
  const wacht = new AbortController(), halt = () => wacht.abort(signal.reason);
  signal?.addEventListener('abort', halt, {once: true});
  let uhr = 0;
  const still = () => { clearTimeout(uhr); uhr = setTimeout(() => wacht.abort(new Ladefehler('netz', pfad, 'es kommt nichts mehr')), leitung.takt.still); };
  try {
    still();
    const antwort = await fetch(url, {signal: wacht.signal, cache: frisch ? 'reload' : 'default', priority: eilig ? 'high' : 'low'});
    if (antwort.status === 404 || antwort.status === 410) {
      const neu = await dort().catch(() => fassung);
      throw new Ladefehler(neu.kennung === fassung.kennung ? 'fehlt' : 'veraltet', pfad);
    }
    if (!antwort.ok) throw new Ladefehler('server', pfad, 'Status ' + antwort.status);
    const leser = antwort.body.getReader(), teil = [];
    let n = 0;
    for (;;) {
      still();
      const {done, value} = await leser.read();
      if (done) break;
      teil.push(value); n += value.length; bringt(value.length);
    }
    clearTimeout(uhr);
    const alles = new Uint8Array(n);
    n = 0;
    for (const t of teil) { alles.set(t, n); n += t.length; }
    if (!await stimmt(alles, summe)) throw new Ladefehler('verdorben', pfad);
    return alles;
  } catch (e) {
    signal?.throwIfAborted();
    throw e instanceof Ladefehler ? e : wacht.signal.aborted ? wacht.signal.reason : new Ladefehler('netz', pfad, e.message);
  } finally { clearTimeout(uhr); signal?.removeEventListener('abort', halt); }
}

async function stueck(ort, pfad, bringt, wahl) {
  for (let versuch = 0, verdorben = 0; ; ++versuch) {
    let bisher = 0;
    try {
      return await einmal(ort, pfad, n => { bisher += n; bringt(n); }, {...wahl, frisch: verdorben > 0});
    } catch (e) {
      bringt(-bisher);
      // Was kaputt ankam, liegt vielleicht so im Zwischenspeicher des Browsers: zweimal frisch holen, dann ehrlich aufgeben
      if (e.art === 'verdorben' && ++verdorben > 2 || !['netz', 'server', 'verdorben'].includes(e.art) || versuch + 1 >= wahl.versuche) throw e;
      if (e.art !== 'verdorben') leitung.setze('weg');
      const {pausen} = leitung.takt;
      await leitung.pause(pausen[Math.min(versuch, pausen.length - 1)] * (.8 + .4 * Math.random()), wahl.signal);
    }
  }
}

/** melde(geholt, gesamt), signal bricht ab, eilig: false stellt hinten an, versuche: 1 gibt beim ersten Abriss auf. */
export async function hole(pfad, {melde, signal, eilig = true, versuche = Infinity} = {}) {
  signal?.throwIfAborted();
  const alle = stuecke(pfad), gesamt = groesse(pfad);
  let geholt = 0;
  const bringt = n => { geholt += n; leitung.bringt(n); melde?.(geholt, Math.max(gesamt, geholt)); };
  leitung.beginnt(gesamt);
  try {
    const fertig = await Promise.all(alle.map(ort => stueck(ort, pfad, bringt, {signal, eilig, versuche})));
    if (!gesamt) leitung.erwartet += geholt;
    if (fertig.length === 1) return fertig[0];
    const ganz = new Uint8Array(gesamt);
    let n = 0;
    for (const t of fertig) { ganz.set(t, n); n += t.length; }
    return ganz;
  } finally { leitung.endet(); }
}

export const text = async (pfad, wahl) => new TextDecoder().decode(await hole(pfad, wahl));
export const json = async (pfad, wahl) => JSON.parse(await text(pfad, wahl));
/** ES-Modul bei Bedarf. Erst sicher holen, dann einbinden: ein abgerissenes import() merkt sich der Browser als Fehler. */
export async function modul(pfad, wahl) {
  await hole(pfad, wahl);
  return import(adresse(pfad));
}
/** Uebersetzter Kern. Der zweite Griff kommt aus dem Zwischenspeicher; nur so behaelt der Browser den fertig uebersetzten Code fuer den naechsten Start. */
export async function wasm(pfad, wahl) {
  const bytes = await hole(pfad, wahl);
  if (stuecke(pfad).length === 1 && WebAssembly.compileStreaming) {
    try { return await WebAssembly.compileStreaming(fetch(adresse(pfad), {cache: 'force-cache'})); } catch { /* dann aus den Bytes */ }
  }
  return WebAssembly.compile(bytes);
}

/**
 * Alles, was so beginnt, nacheinander und nachrangig in den Zwischenspeicher des Browsers holen. Danach stoert weder ein Abriss
 * noch eine neue Fassung auf dem Server, denn offene Seiten haben ihre Dateien schon. Gibt die Zahl der geholten Dateien zurueck.
 */
export async function vorrat(anfang = '', {signal} = {}) {
  let n = 0;
  for (const pfad of lager(anfang)) for (const {url} of stuecke(pfad)) {
    signal?.throwIfAborted();
    try { const a = await fetch(url, {signal, priority: 'low'}); if (!a.ok) return n; await a.arrayBuffer(); ++n; } catch { signal?.throwIfAborted(); return n; }
  }
  return n;
}

/** Fragt ab und zu und bei jeder Rueckkehr auf den Reiter, ob der Server eine neue Fassung hat. melde bekommt sie genau einmal. */
export function wacht(melde, minuten = 15) {
  if (!teile) return () => {};
  let zuletzt = performance.now(), aus = false;
  const frage = async () => {
    if (aus || performance.now() - zuletzt < 60e3) return;
    zuletzt = performance.now();
    const neu = await dort().catch(() => null);
    if (aus || !neu || neu.kennung === fassung.kennung) return;
    ende(); melde(neu);
  };
  const zurueck = () => { if (!document.hidden) frage(); }, uhr = setInterval(frage, minuten * 60e3);
  const ende = () => { aus = true; clearInterval(uhr); document.removeEventListener('visibilitychange', zurueck); };
  document.addEventListener('visibilitychange', zurueck);
  return ende;
}
