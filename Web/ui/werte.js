// Werte: vier Eigenschaften, offene Punkte vormerken, Wirkung sehen, dann setzen. Daten: Private/ViewTasche.cpp. Die Vorschau rechnet der Kern: «werte 3 0 1 0» fragt mit vorgemerkten Punkten.
import { el, blatt, knopf, zeichen, balken, leer, schreibe, klasse } from './bausteine.js';
import { stil } from './stil.js';
import { zahl, preis } from './stuecke.js';

const BILDER = { kraft: 'schwert', licht: 'licht', ausdauer: 'wind', glueck: 'stern' }, KEINE = () => [0, 0, 0, 0];
let D, A, S, vor = KEINE();
const summe = () => vor.reduce((a, b) => a + b, 0), frei = () => D.offen - summe();

function merke(i, d) { const n = Math.max(0, Math.min(vor[i] + d, vor[i] + frei())); if (n === vor[i]) { A.klang('ui.nein'); if (d > 0) A.hinweis(D.offen ? 'Alle Punkte sind schon vorgemerkt.' : `Mit jeder Stufe kommen ${D.jeStufe} neue Punkte dazu.`); return; } vor[i] = n; A.klang('ui.regler'); A.neu(); }
function setzen() { const L = D.werte.map((w, i) => [w.id, vor[i]]).filter(w => w[1]); if (!L.length) return; for (const [id, n] of L) A.auftrag(`rpg.punkt.${id} ${n}`); vor = KEINE(); A.klang('ui.moment'); A.neu(); }
async function neuVerteilen() { if (await A.frage({ titel: 'Alle Punkte neu verteilen?', text: `Du bekommst ${D.neu.n === 1 ? 'deinen Punkt' : `alle ${D.neu.n} Punkte`} zurück und setzt sie von vorn. Das kostet ${zahl(D.neu.p)} Funken.`, ja: `Für ${zahl(D.neu.p)} Funken`, nein: 'So lassen' })) { vor = KEINE(); A.auftrag('rpg.punkte.neu 0'); A.klang('ui.moment'); } }

// Eine Zeile je Wert: links und rechts nimmt und gibt Punkte, wie bei einem Regler
function wert(w, i) {
  const n = w.p + w.vor, e = el('div.wertzeile.f', { tabindex: 0, 'data-id': 'w' + w.id, role: 'spinbutton', 'aria-label': w.n, 'aria-valuenow': n }, zeichen(BILDER[w.id] || 'stern'), el('div.name', el('b', w.n), el('small', w.t)),
    el('div.punktwahl', knopf('', () => merke(i, -1), { id: 'm' + i, zeichen: 'minus', titel: 'Einen Punkt weniger', klang: '' }), el('b' + (w.vor ? '.neu' : ''), n), knopf('', () => merke(i, 1), { id: 'g' + i, zeichen: 'plus', titel: 'Einen Punkt mehr', klang: '' })),
    el('div.wirkt', el('small', w.was), el('span', w.jetzt, w.dann !== w.jetzt ? [zeichen('rechts'), el('b', w.dann)] : null)));
  e.addEventListener('focus', () => { S.zuletzt = 'w' + w.id; }); e._quer = d => { merke(i, d); return true; }; e._ok = () => merke(i, 1); for (const k of e.querySelectorAll('.knopf')) { k.classList.remove('f'); k.tabIndex = -1; k.addEventListener('click', () => e.focus({ preventScroll: true })); } return e;
}
function male() {
  const a = document.activeElement, id = a && S.leib.contains(a) ? a.dataset.id : ''; leer(S.leib); const f = frei(), v = summe();
  S.leib.append(el('div.stufenblatt.papier', el('p.gross', el('small', 'Stufe'), el('b', D.st)), el('div', balken('mess').setze(D.xp), el('small', D.fehlt ? `Noch ${zahl(D.fehlt)} Erfahrung bis Stufe ${D.st + 1}.` : 'Höher geht es nicht.')), el('p.offen' + (f ? '.da' : ''), el('b', f), el('span', f === 1 ? 'Punkt frei' : 'Punkte frei', el('small', D.offen ? 'Solange sie frei sind, zählen sie zu gleichen Teilen für alle vier.' : `Mit jeder Stufe kommen ${D.jeStufe} dazu.`)))),
    el('div.wertliste', { 'data-gruppe': '' }, D.werte.map(wert)),
    el('div.wertfuss', { 'data-gruppe': '' }, el('div', knopf('Neu verteilen', neuVerteilen, { id: 'neu', art: 'leise', zeichen: 'wieder', aus: !!D.neu.nein, warum: D.neu.nein }), D.neu.n ? preis(D.neu.p, D.neu.nein ? 'knapp' : '') : null, D.neu.nein && D.neu.n ? el('small', D.neu.nein) : null), el('div', v ? knopf('Zurücknehmen', () => { vor = KEINE(); A.neu(); }, { id: 'weg', klang: 'ui.zurueck' }) : null, knopf(v ? (v === 1 ? 'Punkt setzen' : `${v} Punkte setzen`) : 'Punkte setzen', setzen, { id: 'setzen', art: 'haupt', aus: !v, warum: D.offen ? 'Merke zuerst Punkte vor.' : `Mit jeder Stufe kommen ${D.jeStufe} neue Punkte dazu.`, klang: '' }))));
  const e = id && S.leib.querySelector(`[data-id="${id}"]`); if (e) e.focus({ preventScroll: true });
}
export default {
  id: 'werte', titel: 'Werte', buch: true, get daten() { return summe() ? 'werte ' + vor.join(' ') : 'werte'; },
  aufbau(w, api) {
    A = api; D = null; vor = KEINE(); stil('laden.css'); stil('werte.css'); S = { leib: el('div.werteleib'), beutel: el('div.geldbeutel'), unter: el('p') }; const b = blatt({ titel: 'Werte', fuss: [{ taste: 'ok', text: 'Punkt vormerken', tat: () => { const i = D ? Math.max(0, D.werte.findIndex(w => 'w' + w.id === S.zuletzt)) : -1; if (i >= 0) merke(i, 1); } }, { taste: 'eins', text: 'Setzen', tat: () => summe() ? setzen() : A.klang('ui.nein') }, { taste: 'zurueck', text: 'Zurück', tat: () => A.zu() }] });
    b.classList.add('werteblatt'); b.querySelector('.titel').append(S.unter); b.querySelector('.kopf').append(S.beutel); b.inhalt.append(S.leib); w.append(b);
  },
  neu(d) { if (!d) { A.zu(); return; } const erst = !D; D = d; if (summe() > d.offen) { vor = KEINE(); } schreibe(S.unter, 'Wer du bist, wenn es darauf ankommt.'); leer(S.beutel).append(preis(d.funken)); klasse(S.leib, 'mitoffen', d.offen > 0); male(); if (erst) { const e = S.leib.querySelector('.wertzeile'); if (e) A.fokus(e); } },
  zu() { vor = KEINE(); },
};
