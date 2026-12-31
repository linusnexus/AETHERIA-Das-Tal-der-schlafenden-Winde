// Was Laden, Werkbank, Tasche und Fertigkeiten von einem Stueck zeigen: Zahl, Preis, Zeichen, Eigenschaften. Felder: Private/ViewStueck.h
import { el, zeichen } from './bausteine.js';
import './zeichen-tasche.js';

export const zahl = n => Math.round(n).toLocaleString('de-CH').replace(/['’]/g, ' ');
export const STOFF = { tau: 'wasser', windglas: 'wind', frostkern: 'frost', glutsplitter: 'glut', sturmsilber: 'sturm', leerenseide: 'faden', rest: 'hueter' };
const WARE = { flachs: 'wurzel', garn: 'faden', bretter: 'bauen', krug: 'krug', ton: 'krug', ziegel: 'stein', lichtsplitter: 'licht2', segeltuch: 'gleiter', segel: 'gleiter', seil: 'faden', vorrat: 'truhe', gemuese: 'satt', schattenseide: 'faden', nachteisen: 'nacht' };
export const bildVon = q => q.was === 'stoff' ? STOFF[q.id] || 'stern' : q.was === 'ware' ? WARE[q.id] || 'beutel' : q.was === 'essen' ? 'satt' : q.was === 'karte' ? 'karte' : q.z;
export const preis = (n, art = '') => el('span.preis' + (art ? '.' + art : ''), zeichen('funken'), zahl(n));
export const kosten = w => el('span.kosten', preis(w.p, ''), w.m ? el('span', { class: w.da < w.m ? 'fehlt' : '' }, `${w.stoff} ${w.da}/${w.m}`) : null, w.rest ? el('span', { class: w.restda < w.rest ? 'fehlt' : '' }, `Hüterrest ${w.restda}/${w.rest}`) : null);
// Element, Eigenschaften, Signatur und Ruestungssatz als Zeilen fuers Etikett
export function merkmale(q) {
  const Z = []; if (q.el) Z.push(el('p.merkmal', zeichen(q.el), el('span', 'Trägt ' + q.eln))); for (const k of q.e || []) Z.push(el('p.merkmal', el('i.guete', { stil: { '--k': k.k } }), el('span', k.n), el('b', k.w)));
  if (q.sig) Z.push(el('p.satz', el('b', `«${q.sig}»`), ' Signatur', el('small', { class: 'an' }, q.sigt))); // Boss-Waffe: ihr eigener grosser Zug statt der dritten Fertigkeit
  if (q.satz) Z.push(el('p.satz', el('b', q.satz), ` ${q.satzn} von 4`, el('small', { class: q.satzn >= 2 ? 'an' : '' }, '2 Teile: ' + q.satz2), el('small', { class: q.satzn >= 4 ? 'an' : '' }, '4 Teile: ' + q.satz4))); return Z;
}
