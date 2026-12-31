// Schaetze: links die Karten der Gruppe, rechts die gewaehlte Karte gross. Zweites Fach: die Sammlung. Daten: Private/ViewSchatz.cpp, das Blatt malt schatzblatt.js.
// Eine Karte sagt nie, wo sie gilt: Den Ort muss man wiedererkennen. Auf der Rueckseite steht ein Hinweis auf das Land.
import { stil } from './stil.js';
import { el, blatt, knopf, reiter, zeichen, zeile, leer, schreibe } from './bausteine.js';
import { male } from './schatzblatt.js';

let D = null, A = null, S = null, fach = 'karten', wahl = 0; const bilder = new Map(); // fertig gemalte Blaetter, nach Karte und Fetzen
const FACH = [['karten', 'Karten', 'karte'], ['sammlung', 'Sammlung', 'truhe']], ZEICHEN = { 'tal.kreisel': 'wieder', 'tal.glocke': 'glocke', 'tal.brief': 'drachen', 'nebel.pfeife': 'wind', 'nebel.moosbuch': 'buch', 'nebel.eichel': 'wurzel', 'kueste.kamm': 'flut', 'kueste.logbuch': 'buch', 'kueste.flasche': 'trank', 'gras.pfeil': 'bogen', 'gras.schelle': 'glocke', 'gras.uhrgras': 'aehren', 'dorn.fingerhut': 'faden', 'dorn.maske': 'auge', 'dorn.duft': 'krug', 'glas.linse': 'lupe', 'glas.stimmgabel': 'echo', 'glas.scherbe': 'licht', 'frost.handschuh': 'hand', 'frost.schlittschuh': 'eile', 'frost.atem': 'frost', 'asche.muenze': 'funken', 'asche.samen': 'glut', 'asche.spieluhr': 'einstellungen', 'uhr.sand': 'uhr', 'uhr.zeiger': 'nadel', 'uhr.kalender': 'haken', 'dorn.krone': 'dorn', 'glas.herz': 'stein', 'frost.laterne': 'rastlicht', 'asche.hammer': 'hammer', 'uhr.werk': 'uhr' };
const teile = q => [0, 1, 2, 3].filter(i => q.hat >> i & 1).length, ganz = q => q.hat === 15;

function bild(q) { // das Blatt aendert sich nie: einmal lesen, einmal malen
  const k = q.saat + ':' + q.hat; let c = bilder.get(k); if (c) return c; const B = A.seite('schatzblatt.' + q.id); if (!B) return null; c = male(B, 1200, q.hat); if (bilder.size > 8) bilder.delete(bilder.keys().next().value); bilder.set(k, c); return c;
}
function waehle(id) { if (wahl === id) return; wahl = id; for (const e of S.liste.querySelectorAll('.zeile')) e.classList.toggle('gewaehlt', e.dataset.id === 'k' + id); rechts(); }
function links() {
  leer(S.liste); if (!D.karten.length) { S.liste.append(el('p.ruhig-text', 'Du hast noch keine Schatzkarte.'), el('p.leise', 'Manchmal trägt ein Gegner eine bei sich, öfter liegt eine in einer Truhe oder bei einem Hüter. Halt die Augen offen nach gerolltem Papier mit rotem Band.')); return; }
  for (const q of D.karten) { const e = zeile(q.n, () => { waehle(q.id); if (document.documentElement.classList.contains('mit-finger')) S.leib.scrollTop = 0; }, { id: 'k' + q.id, zeichen: q.gross ? 'truhe' : 'karte', klang: '', unter: q.stand ? (q.stand === 1 ? 'Die Truhe ist oben. Wächter stehen dabei.' : 'Die Truhe steht offen da und wartet.') : !ganz(q) ? `${teile(q)} von 4 Fetzen` : q.grab ? 'Angefangen zu graben' : q.gross ? 'Vollständig' : undefined, wert: 'Stufe ' + q.st }); e.addEventListener('focus', () => waehle(q.id)); e.classList.toggle('gewaehlt', q.id === wahl); if (q.id === wahl) e.dataset.zuerst = ''; S.liste.append(e); }
  S.liste.append(el('p.leise', `${D.klein} von ${D.platz} einfachen Karten. Grosse Karten zählen nicht dazu.`));
}
function gross() { S.blatt.classList.toggle('gross'); A.klang('zettel'); }
function rechts() {
  const q = D.karten.find(q => q.id === wahl), a = document.activeElement, id = a && S.rechts.contains(a) ? a.dataset.id : ''; leer(S.rechts); if (!q) { S.rechts.append(el('div.keinekarte', zeichen('karte'))); return; }
  const c = bild(q), t = el('button.f.schatzkarte' + (ganz(q) ? '' : '.fetzen'), { type: 'button', 'data-id': 'blatt', 'aria-label': q.n + '. Vergrössern' }); if (c) { const k = el('canvas'); k.width = c.width; k.height = c.height; k.getContext('2d').drawImage(c, 0, 0); t.append(k); } t.addEventListener('click', gross);
  S.rechts.append(t, el('div.rueckseite', el('small', 'Auf der Rückseite'), el('p.vers', q.vers), !ganz(q) && el('p.leise', 'Graben kannst du erst, wenn alle vier Fetzen beisammen sind. Wer stark genug ist, trägt sie: Hüter, Gesuchte, volle Truhen in fernen Ländern.'), q.stark && el('p.warn', zeichen('schaedel'), 'Dort, wo das liegt, ist es noch zu gefährlich für dich.'), !q.stand && el('div.taten', knopf('Wegwerfen', () => A.frage({ titel: 'Karte wegwerfen?', text: 'Dann ist dieser Schatz für euch verloren. Dafür wird Platz für eine neue Karte.', ja: 'Wegwerfen' }).then(ja => { if (ja) A.auftrag('schatz.weg ' + q.id); }), { id: 'weg', art: 'leise', klang: '' }))));
  if (id) { const e = S.rechts.querySelector(`[data-id="${CSS.escape(id)}"]`); if (e) e.focus({ preventScroll: true }); }
}
const stueck = q => el('div.f.fundstueck' + (q.n ? '.hat' : ''), { tabindex: 0, 'data-id': 'f.' + q.id }, zeichen(q.n ? ZEICHEN[q.id] || 'stern' : 'truhe'), el('div', el('b', q.n || 'Noch vergraben'), q.t && el('p', q.t)));
function sammlung() {
  leer(S.sammlung).append(el('div.fundsaetze', { 'data-gruppe': '' }, D.saetze.map(s => el('section.papier.fundsatz' + (s.voll ? '.ganz' : ''), el('header', el('h2', s.n), el('small', s.ort), el('span.satzlohn', zeichen(s.voll ? 'haken' : 'schloss'), s.b)), s.f.map(stueck))), el('section.papier.fundsatz.grosse', el('header', el('h2', 'Grosse Schätze'), el('small', 'Aus fernen Ländern, jeder mit eigenem Vorteil')), D.grosse.map(q => { const e = stueck(q); e.firstChild.nextSibling.prepend(el('span.satzlohn', q.n ? q.b : q.ort)); return e; }))));
}
function zeige() {
  const k = fach === 'karten'; S.blatt.classList.toggle('sammelt', !k); S.liste.hidden = S.rechts.hidden = !k; S.sammlung.hidden = k; schreibe(S.unter, k ? (D.zahl ? `${D.zahl} ${D.zahl === 1 ? 'Truhe' : 'Truhen'} gehoben.` : 'Ein Kreuz, ein paar Striche, und irgendwo sieht es genau so aus.') : `${D.funde} von ${D.von} Fundstücken. Was vollständig ist, hilft euch für immer.`); if (k) { links(); rechts(); } else sammlung();
}
const zeig = () => { const e = fach === 'karten' ? S.liste.querySelector('.gewaehlt') : S.sammlung.querySelector('.f'); if (e) A.fokus(e); };

export default {
  id: 'schatz', titel: 'Schätze', buch: true,
  aufbau(w, api) {
    stil('saga.css'); stil('schatz.css'); A = api; S = { unter: el('p'), liste: el('div.liste.schatzliste', { 'data-gruppe': '' }), rechts: el('div.schatzrechts', { 'data-gruppe': '' }), sammlung: el('div.rollt.sammlung') };
    const b = S.blatt = blatt({ titel: 'Schätze', reiter: reiter(FACH.map(([id, name, z]) => ({ id, name, zeichen: z })), fach, id => { fach = id; S.blatt.classList.remove('gross'); if (D) { zeige(); zeig(); } }, { innen: true }), fuss: [{ taste: 'ok', text: 'Karte vergrössern', tat: () => { if (fach === 'karten' && D.karten.length) gross(); } }, { taste: 'zurueck', text: 'Zurück', tat: () => S.blatt.classList.contains('gross') ? gross() : api.zu() }] }); b.classList.add('schatzseite'); b.querySelector('.titel').append(S.unter); S.leib = b.inhalt; b.inhalt.append(S.liste, S.rechts, S.sammlung); w.append(b);
  },
  neu(d, api) { if (!S) return; if (!d) { queueMicrotask(() => api.zu()); return; } const erst = !D; D = d; if (!d.karten.some(q => q.id === wahl)) wahl = d.karten.length ? d.karten[d.karten.length - 1].id : 0; const a = document.activeElement, hatte = a && S.liste.contains(a), h = S.sammlung.scrollTop; zeige(); S.sammlung.scrollTop = h; if (erst || hatte) zeig(); },
  zu() { S = D = null; },
};
