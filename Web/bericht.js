// Fehlerbericht im Spiel: faengt Fehler ab, erklaert sie, laesst weiterspielen oder sichern. Nichts davon verlaesst das Geraet.
//
//   bericht.anbinden({sichern, datei, weiter, lage})   was das Spiel dazu beitraegt, alles freiwillig:
//        sichern()   Promise auf den Namen des Platzes, an dem der jetzige Moment nun liegt
//        rette()     letzter Versuch nach einem Sturz des Kerns: den Moment in einen EIGENEN Platz legen, Promise auf dessen Namen; darf scheitern
//        datei()     Promise auf {name, text}: der Spielstand zum Mitnehmen
//        weiter()    nach «Weiterspielen»: Takt wieder aufnehmen. Solange es fehlt, gilt das Spiel als noch nicht begonnen
//        lage()      {Ort: 'Lärchenfall', ...} fuer den Bericht;  kern  das WebAssembly-Modul, fuer die Speicherangabe
//   const zeichne = bericht.wache('zeichner', roh)      ruft roh() und faengt Fehler; nach drei Fehlern in Folge kommt die Karte
//   bericht.melde(fehler, 'klang')                      einen selbst gefangenen Fehler melden
//   bericht.notiz('Riss geöffnet')                      Spur fuer den Bericht, die letzten 60 bleiben
//   bericht.steht                                       true, solange die Karte offen ist (Takt anhalten)
//
// Teile: start, kern (danach geht nichts mehr), zeichner, klang, oberflaeche, speicher, netz, seite (alles Uebrige).
import {fassung, leitung} from './ablage.js';

const A = globalThis.anlauf ?? {fehler: [], hinweise: [], zeige: () => {}, zu: () => {}, karte: ''};
const beginn = Date.now(), spur = [], zaehler = new Map(), reihe = new Map();
const uhr = t => new Date(t).toLocaleTimeString('de-CH', {hour: '2-digit', minute: '2-digit', second: '2-digit'});
let spiel = {}, offen = null, stumm = new Set(), naechste = null;

const saetze = {
  start: ['Das Spiel kommt nicht in Gang.', 'Beim Laden ist etwas schiefgegangen. Deine Spielstände sind davon nicht betroffen, und neu laden hilft meistens.'],
  kern: ['Der Spielkern ist gestolpert.', 'Er kann von hier aus nicht weiterrechnen. Neu laden holt den letzten gesicherten Stand zurück.'],
  speichervoll: ['Dem Browser ist der Arbeitsspeicher ausgegangen.', 'Andere Reiter schliessen und in den Einstellungen eine leichtere Bildstufe wählen hilft. Danach neu laden, der letzte Stand ist gesichert.'],
  zeichner: ['Das Bild macht nicht mehr mit.', 'Das Tal selbst läuft noch, nur das Zeichnen klemmt. Oft reicht ein neuer Versuch.'],
  karte: ['Die Grafikkarte ist kurz eingenickt.', 'Das passiert, wenn der Treiber neu startet oder ein anderes Programm sie ganz für sich will. Neu laden bringt das Bild zurück.'],
  klang: ['Der Ton ist weg.', 'Das Spiel läuft ohne ihn weiter. Neu laden bringt ihn zurück.'],
  oberflaeche: ['In der Oberfläche hat sich etwas verhakt.', 'Das Spiel dahinter läuft weiter.'],
  platz: ['Der Browser lässt nichts mehr speichern.', 'Sein Platz für diese Seite ist voll oder gesperrt, etwa in einem privaten Fenster. Der Stand lässt sich als Datei mitnehmen und später wieder einlesen.'],
  netz: ['Eine Datei des Spiels fehlt.', 'Weiterspielen geht, etwas in der Umgebung sieht vielleicht unfertig aus. Neu laden hilft meistens.'],
  neu: ['Es gibt eine neue Fassung.', 'Der Server hat das Spiel inzwischen erneuert, und eine Datei dieser alten Fassung ist nicht mehr da. Zuerst sichern, dann neu laden.'],
  seite: ['Da ist etwas schiefgegangen.', 'Das Spiel kann vielleicht trotzdem weiterlaufen. Zur Sicherheit vorher sichern.']
};

/** Woran es liegt: Schluessel in saetze. Ein Fehler im Rechenwerk ist endgueltig, denn der Speicher des Kerns ist danach nicht mehr vertrauenswuerdig. */
export function deute(fehler, teil = 'seite') {
  const s = String(fehler?.message ?? fehler);
  if (/out of memory|OOM|allocation failed|cannot enlarge memory|Array buffer allocation|Invalid array buffer length/i.test(s)) return 'speichervoll';
  if (typeof WebAssembly === 'object' && fehler instanceof WebAssembly.RuntimeError || /^Aborted\(/.test(s) || teil === 'kern') return 'kern';
  if (fehler?.name === 'QuotaExceededError' || teil === 'speicher') return 'platz';
  if (fehler?.name === 'Ladefehler') return fehler.art === 'veraltet' ? 'neu' : spiel.weiter ? 'netz' : 'start';
  return saetze[teil] ? teil : 'seite';
}
const endgueltig = art => ['start', 'kern', 'speichervoll', 'karte'].includes(art);
/** Fehler aus Erweiterungen des Browsers und harmlose Meldungen gehen uns nichts an. */
const fremd = (fehler, ort) => /-extension:|^chrome:|^about:/.test(ort + (fehler?.stack ?? '')) || /ResizeObserver loop|^Script error\.?$/.test(fehler?.message ?? '') || fehler?.name === 'AbortError' || fehler?.name === 'NotAllowedError' && !fehler.eigen;

function notiz(text) { spur.push([Date.now(), String(text).slice(0, 400)]); if (spur.length > 60) spur.shift(); }

function text() {
  const n = navigator, m = performance.memory, spielzeit = Math.round((Date.now() - beginn) / 1000), kern = spiel.kern?.HEAPU8?.length ?? 0;
  let lage = {}; try { lage = spiel.lage?.() ?? {}; } catch { lage = {Lage: 'nicht lesbar'}; }
  return ['AETHERIA, Fehlerbericht', `Fassung ${fassung.nummer} (${fassung.kennung}${fassung.stand && ', Stand ' + fassung.stand})`, `Browser ${n.userAgent}`, `Grafik ${A.karte || 'unbekannt'}`,
    `Fenster ${innerWidth} × ${innerHeight}, Bildpunkte × ${devicePixelRatio}, Kerne ${n.hardwareConcurrency ?? '?'}, Arbeitsspeicher ${n.deviceMemory ? n.deviceMemory + ' GB' : '?'}`,
    `Läuft seit ${Math.floor(spielzeit / 60)} min ${spielzeit % 60} s` + (kern ? `, Kern ${Math.round(kern / 1e6)} MB` : '') + (m ? `, Skripte ${Math.round(m.usedJSHeapSize / 1e6)} MB` : ''), `Leitung ${leitung.zustand}, ${leitung.offen} Dateien offen`,
    ...Object.entries(lage).map(([k, v]) => `${k} ${v}`), '', ...spur.map(([t, s]) => `${uhr(t)}  ${s}`)].join('\n');
}

function melde(fehler, teil = 'seite', ort = '') {
  if (fremd(fehler, ort)) return false;
  const art = deute(fehler, teil), spurtext = String(fehler?.stack ?? '').includes(fehler?.message ?? '\0') ? fehler.stack : `${fehler?.name ?? 'Fehler'}: ${fehler?.message ?? fehler}\n${fehler?.stack ?? ''}`, kurz = `${teil} ${spurtext.split('\n').slice(0, 2).join(' ').trim()}`;
  const n = (zaehler.get(kurz) ?? 0) + 1; zaehler.set(kurz, n);
  if (n === 1) { notiz(`${teil}: ${spurtext.trim()}${ort && ' bei ' + ort}`); console.error(`[${teil}]`, fehler); }
  else if (n === 10 || n === 100 || n % 1000 === 0) notiz(`${teil}: derselbe Fehler zum ${n}. Mal`);
  // Eine offene Karte bleibt stehen, ausser es kommt schlimmer
  if (offen && (endgueltig(offen) || !endgueltig(art)) || stumm.has(art) && !endgueltig(art)) return true;
  zeige(art); return true;
}

function zeige(art) {
  offen = art; const [titel, satz] = saetze[art], tot = endgueltig(art) || !spiel.weiter, knoepfe = [];
  const zu = () => { offen = null; A.zu(); }, weiter = () => { zu(); stumm.add(art); clearTimeout(naechste); naechste = setTimeout(() => stumm.clear(), 60e3); reihe.clear(); spiel.weiter?.(); };
  const neu = async () => { if (!tot && spiel.sichern) await spiel.sichern().catch(e => notiz('Sichern vor dem Neuladen: ' + e.message)); location.reload(); return new Promise(() => {}); };
  if (!tot) knoepfe.push([art === 'zeichner' ? 'Noch einmal versuchen' : 'Weiterspielen', weiter, art !== 'neu' && art !== 'platz']);
  if (!tot && spiel.sichern && art !== 'platz') knoepfe.push(['Sichern', async () => { const wo = await spiel.sichern(); notiz('Von der Karte aus gesichert'); return wo ? `Gesichert: ${wo}` : 'Gesichert'; }]);
  if (spiel.datei) knoepfe.push(['Stand als Datei', async () => { const d = await spiel.datei(); if (!d?.text) return 'Kein Stand vorhanden'; herunter(d.name, d.text); return 'Datei gespeichert'; }, art === 'platz']);
  knoepfe.push([tot || art === 'neu' ? 'Neu laden' : 'Sichern und neu laden', neu, tot || art === 'neu']);
  const karte = A.zeige({titel, absaetze: [satz, art === 'zeichner' && spiel.sichern ? 'Sichern geht auf jeden Fall noch.' : ''], knoepfe, genau: text, zu: tot ? null : weiter});
  if (art === 'kern' && spiel.rette) (async () => spiel.rette())().then(wo => { // der Kern kann dabei noch einmal stuerzen, dann bleibt es beim letzten Stand
    const p = document.createElement('p'); p.textContent = `Der letzte Moment liegt als «${wo}» bei deinen Spielständen.`; karte?.querySelector('p')?.after(p); notiz('Gerettet: ' + wo);
  }, e => notiz('Rettung misslungen: ' + e.message));
}

export function herunter(name, inhalt) {
  const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([inhalt], {type: 'text/plain'})); a.download = name; a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 10e3);
}

/** Huelle um einen Teil, der jedes Bild laeuft. Ein einzelner Fehler kostet hoechstens ein Bild, erst mehrere hintereinander halten an. */
function wache(teil, roh, {nach = 3, sonst} = {}) {
  const gut = r => { reihe.delete(teil); return r; };
  const schlecht = e => {
    const n = (reihe.get(teil) ?? 0) + 1; reihe.set(teil, n);
    if (n >= nach || endgueltig(deute(e, teil))) melde(e, teil); else if (n === 1) notiz(`${teil}: ${e?.stack ?? e}`);
    return sonst;
  };
  return (...w) => { try { const r = roh(...w); return r?.then ? r.then(gut, schlecht) : gut(r); } catch (e) { return schlecht(e); } };
}

export const bericht = {melde, wache, notiz, text, zeige, anbinden(o) { spiel = {...spiel, ...o}; }, get steht() { return offen; }};

// Was vor diesem Modul schiefging, und alles, was sonst niemand faengt
A.nehmer = e => { if (e.still) notiz(`${e.ort}: ${e.fehler?.message}`); else melde(e.fehler, e.start ? 'start' : 'seite', e.ort); };
for (const e of A.fehler.splice(0)) A.nehmer(e);

// Eine verlorene Grafikkarte meldet sich nur an der Leinwand selbst; einfangen geht trotzdem hier. Kommt sie in acht Sekunden nicht zurueck, braucht es die Karte
if (globalThis.document) {
  let warte = 0;
  document.addEventListener('webglcontextlost', e => {
    if (!e.target.isConnected) return;
    e.preventDefault(); notiz('Grafikkarte weg'); clearTimeout(warte);
    warte = setTimeout(() => zeige('karte'), 8000);
  }, true);
  document.addEventListener('webglcontextrestored', () => { clearTimeout(warte); notiz('Grafikkarte wieder da'); if (offen === 'karte') { offen = null; A.zu(); spiel.weiter?.(); } }, true);
  leitung.addEventListener('wechsel', () => notiz('Leitung ' + leitung.zustand));
}
