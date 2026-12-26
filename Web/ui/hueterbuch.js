// Hueterbuch: alle 37 nach Stufe, rechts die aufgeschlagene Seite. Was man noch nicht weiss, schickt der Kern gar nicht erst. Daten: Private/ViewSaga.cpp.
import { stil } from './stil.js';
import { el, zeichen, zeile, reiter, blatt, leer, schreibe } from './bausteine.js';

const FACH = [['alle', 'Alle', 'buch'], ['wach', 'Wachen noch', 'hueter'], ['ruht', 'Ruhen', 'stern']], STAND = ['unbekannt', 'Gerücht', 'gesehen', 'besiegt'];
let D = null, A = null, S = null, fach = 'alle', offen = '';
const teil = (art, ...k) => el('div.f' + art, { tabindex: 0 }, ...k);

const passt = q => fach === 'alle' || (fach === 'ruht') === (q.k === 3);
function reihe(q) {
  const e = zeile(q.n || 'Noch ein leeres Blatt', () => { waehle(q.id); if (document.documentElement.classList.contains('mit-finger')) S.seite.scrollTop = 0; }, { id: 'h.' + q.id, klang: '', unter: q.k ? q.ort : undefined, wert: q.st, art: 'k' + q.k + (q.offen ? '.offen' : '') }); e.prepend(el('i.siegel')); e.setAttribute('aria-label', `${q.n || 'Unbekannt'}, Stufe ${q.st}, ${STAND[q.k]}`); e.addEventListener('focus', () => waehle(q.id)); e.classList.toggle('gewaehlt', q.id === offen); return e;
}
function waehle(id) { if (offen === id) return; offen = id; for (const e of S.liste.querySelectorAll('.zeile')) e.classList.toggle('gewaehlt', e.dataset.id === 'h.' + id); seite(); }

const fund = q => teil('.fund' + (q.hat ? '.hat' : ''), zeichen(q.z), el('span', el('b', q.n), el('small', q.art)), el('em', q.hat ? 'in deiner Tasche' : 'noch nicht gefunden'), q.sig && el('p', el('b', `«${q.sig}» `), q.sigt));
function seite() {
  const q = D.liste.find(q => q.id === offen), w = leer(S.seite); S.seite.scrollTop = 0; if (!q) return; const ort = q.k ? `Stufe ${q.st}, ${q.ort}${q.land && q.land !== q.ort ? ` (${q.land})` : ''}` : `Stufe ${q.st}`; S.blatt.dataset.k = q.k;
  w.append(el('header', el('span.nummer', q.nr), el('div', el('h2', q.n || 'Noch ein leeres Blatt'), q.t && el('p.beiname', q.t), el('small', ort)), el('span.stempel', STAND[q.k], q.mal > 1 ? ` (${q.mal}-mal)` : '')));
  if (!q.k) w.append(el('p.leise', 'Von diesem hat dir noch niemand erzählt. Hör dich in den Dörfern um.')); if (q.text) w.append(teil('.erzaehlt', q.text.map((t, i) => el('p' + (i === 2 ? '.wahr' : ''), t)))); if (q.hin) w.append(teil('.hinweiszettel', el('b', q.k === 3 ? 'So ging es' : 'Hinweis'), el('p', q.hin)));
  w.append(el('h3', 'Fundstück'), q.fund ? el('div.funde', q.fund.map(fund)) : el('p.leise', 'Was er hinterlässt, steht erst hier, wenn er ruht.')); if (q.k < 3) w.append(el('p.zustand' + (q.offen ? '.offen' : ''), zeichen(q.offen ? 'schlossauf' : 'schloss'), q.offen ? 'Wacht noch. Der Weg ist frei.' : q.nein || 'Der Weg zu ihm liegt noch im Dunkeln.'));
}
function male() {
  const h = S.liste.scrollTop, a = document.activeElement, hatte = a && S.liste.contains(a), L = D.liste.filter(passt); if (!L.some(q => q.id === offen)) offen = (L.find(q => q.offen) ?? L[0])?.id ?? ''; leer(S.liste).append(...(L.length ? L.map(reihe) : [el('p.ruhig-text', fach === 'ruht' ? 'Noch ruht keiner.' : 'Es wacht niemand mehr.')])); S.liste.scrollTop = h;
  schreibe(S.unter, D.ruhen === D.von ? 'Alle siebenunddreissig ruhen. Das Buch darf jetzt zu sein.' : `${D.ruhen} von ${D.von} Hütern ruhen, von ${D.gehoert} hast du gehört.`); seite(); if (hatte) zeig();
}
const zeig = () => { const e = S.liste.querySelector('.gewaehlt'); if (e) A.fokus(e); };

export default {
  id: 'hueterbuch', titel: 'Hüterbuch', buch: true,
  aufbau(w, api) {
    stil('saga.css'); A = api; S = { unter: el('p'), liste: el('div.liste.hueterliste', { 'data-gruppe': '' }), seite: el('div.rollt', { 'data-gruppe': '' }) }; S.blatt = el('article.papier.hueterseite', S.seite);
    const b = blatt({ titel: 'Hüterbuch', reiter: reiter(FACH.map(([id, name, z]) => ({ id, name, zeichen: z })), fach, id => { fach = id; if (D) { male(); zeig(); } }, { innen: true }), fuss: [{ taste: 'zurueck', text: 'Zurück', tat: () => api.zu() }] }); b.classList.add('hueterbuch'); b.querySelector('.titel').append(S.unter); b.inhalt.append(S.liste, S.blatt); w.append(b);
  },
  neu(d, api) { if (!S) return; D = d; if (!d) { queueMicrotask(() => api.zu()); return; } const neu = !S.da; S.da = true; male(); if (neu) zeig(); },
  zu() { S = D = null; },
};
