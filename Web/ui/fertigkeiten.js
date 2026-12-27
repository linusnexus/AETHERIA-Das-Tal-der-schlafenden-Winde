// Fertigkeiten: die drei der Waffe in der Hand und die der zweiten, mit Taste, Glanz und Wirkung. Daten: Private/ViewTasche.cpp
import { el, blatt, karte, knopf, zeichen, taste, leer, schreibe, SELTEN } from './bausteine.js';
import { stil } from './stil.js';
import { bildVon } from './stuecke.js';
import './zeichen-kunst.js';

let D, A, S;
const kunst = (k, i, vorn) => el('article.papier.f.kunstblatt' + (k.ab ? '.zu' : ''), { tabindex: 0, 'data-id': 'k' + (vorn ? '' : 'z') + i, 'data-zuerst': vorn && !i ? '' : undefined }, el('header', zeichen(k.id), el('h3', k.n), taste(':' + k.taste), el('small', k.sig ? `Signatur dieser Waffe, statt «${k.sonst}»` : ['Erste Fertigkeit', 'Zweite Fertigkeit', 'Dritte Fertigkeit'][i])), el('p', k.t),
  el('footer', k.ab ? [zeichen('schloss'), el('span', `Lernst du mit Stufe ${k.ab}.`)] : [el('span', 'Braucht Glanz'), el('div.glanzbahn', { stil: { '--k': k.glanz / 100 } }, el('i')), el('b', k.glanz + ' %')]));
function waffe(w) {
  const bild = karte({ zeichen: bildVon(w), selten: w.r, stufe: w.st, plus: w.plus, name: w.n }, () => {}); bild.classList.remove('f'); bild.tabIndex = -1; bild.disabled = true;
  return el('section.waffenteil', { 'data-gruppe': '' }, el('header', bild, el('div', el('h2', w.n), el('small', `${w.vorn ? 'In deiner Hand' : 'Am Gürtel'}. ${SELTEN[w.r]}, Stufe ${w.st}${w.eln ? ', trägt ' + w.eln : ''}`)), !w.vorn && knopf('In die Hand nehmen', () => { A.auftrag('tasche.hand 0'); A.klang('ui.moment'); }, { id: 'hand', klang: '' })), el('div.kuenste', w.kunst.map((k, i) => kunst(k, i, w.vorn))));
}
export default {
  id: 'fertigkeiten', titel: 'Fertigkeiten', buch: true,
  aufbau(w, api) { A = api; D = null; stil('laden.css'); stil('werte.css'); S = { leib: el('div.rollt'), unter: el('p') }; const b = blatt({ titel: 'Fertigkeiten', fuss: [{ taste: 'eins', text: 'Andere Waffe in die Hand', tat: () => { if (D && D.waffen.length > 1) { A.auftrag('tasche.hand 0'); A.klang('ui.moment'); } else { A.klang('ui.nein'); A.hinweis('Du trägst nur eine Waffe.'); } } }, { taste: 'zurueck', text: 'Zurück', tat: () => A.zu() }] }); b.querySelector('.titel').append(S.unter); b.inhalt.append(S.leib); w.append(b); },
  neu(d) { if (!d) { A.zu(); return; } D = d; const a = document.activeElement, id = a && S.leib.contains(a) ? a.dataset.id : ''; schreibe(S.unter, 'Jede Waffenart bringt ihre eigenen drei mit.'); leer(S.leib).append(...d.waffen.map(waffe), el('p.glanzwort', 'Glanz sammelst du mit Treffern, Paraden und knappem Ausweichen. Die Fertigkeit verbraucht ihn.')); if (id) { const e = S.leib.querySelector(`[data-id="${id}"]`); if (e) e.focus({ preventScroll: true }); } },
};
