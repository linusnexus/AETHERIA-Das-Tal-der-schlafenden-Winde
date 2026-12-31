// Kochen am Feuer: links die Speisen und was im Korb liegt, rechts die gewaehlte Speise mit allem, was hinein gehoert. Daten: Private/ViewAngeln.cpp
// Maus und Finger waehlen erst und handeln am Knopf; Eingabe und Controller handeln gleich.
import { stil } from './stil.js';
import { el, blatt, knopf, zeichen, zeile, leer } from './bausteine.js';
import { fischbild } from './fisch.js';

let D = null, A = null, S = null;
const nein = t => { A.klang('ui.nein'); A.hinweis(t); }, koche = q => !q.kennt ? nein(q.t) : q.nein ? nein(q.nein) : A.auftrag('angeln.koche.' + q.id);
const dauer = q => q.min + ' Minuten', gewaehlt = () => D.speisen.find(q => 's' + q.id === S.wahl) || D.speisen[0];
function waehle(id) { if (S.wahl === id) return; S.wahl = id; for (const e of S.links.querySelectorAll('.zeile')) e.classList.toggle('gewaehlt', e.dataset.id === id); rechts(); }
function speise(q) {
  const id = 's' + q.id, e = zeile(q.n, () => {}, { id, klang: '', zeichen: q.kennt ? 'satt' : 'schloss', art: !q.kennt ? 'fremd' : q.nein ? 'fehlt' : '', unter: q.kennt ? q.w : 'Noch nicht gefunden', wert: q.kennt ? dauer(q) : '' });
  e.addEventListener('focus', () => waehle(id)); e.addEventListener('click', () => { e.focus({ preventScroll: true }); waehle(id); }); e._ok = () => koche(q); if (S.wahl === id) e.classList.add('gewaehlt'); return e;
}
function links() {
  const mit = D.korb.filter(f => f.m > 0); S.links.append(el('div.rollt', el('div.speisen', { 'data-gruppe': '' }, D.speisen.map(speise)),
    el('div.korb', el('h3', 'Im Korb'), mit.length ? el('div.fischreihe', mit.map(f => el('figure.s' + f.s, fischbild(f.bild, f.n), el('figcaption', el('b', f.n), el('span', f.m + (f.m === 1 ? ' Fisch' : ' Fische')))))) : el('p.leise', 'Der Korb ist leer. Am Weiher beissen sie zu jeder Stunde, abends andere als am Morgen.'))));
}
function rechts() {
  const q = gewaehlt(), a = document.activeElement, war = a && S.rechts.contains(a); leer(S.rechts); if (!q) return;
  const taten = el('div.taten', knopf('Kochen', () => koche(q), { id: 'tun', art: 'haupt', klang: '', aus: !q.kennt || !!q.nein, warum: q.kennt ? q.nein : q.t }));
  S.rechts.append(el('article.papier.rezept', el('header', el('i.feuer', zeichen(q.kennt ? 'glut' : 'schloss')), el('h2', q.n)), el('p.tat', q.t), q.kennt && el('div.hinein', el('h3', 'Hinein kommt'), q.aus.map(z => el('p.zutat' + (z.hat < z.braucht ? '.fehlt' : ''), zeichen(z.fisch ? 'fisch' : 'wurzel'), el('span', z.n), el('b', `${z.braucht}, du hast ${z.hat}`)))), q.kennt && el('p.merkmal', zeichen('satt'), el('span', q.w), el('b', dauer(q))), q.kennt && D.wirkt && el('p.leise', `Du bist noch satt von: ${D.wirkt.n}. Eine neue Mahlzeit löst sie ab.`), q.nein && q.kennt && el('p.warn', q.nein), el('footer', taten)));
  if (war) S.rechts.querySelector('button').focus({ preventScroll: true });
}
function male() {
  const r = S.links.querySelector('.rollt'), h = r ? r.scrollTop : 0, a = document.activeElement, war = a && S.links.contains(a); if (!D.speisen.some(q => 's' + q.id === S.wahl)) S.wahl = 's' + (D.speisen.find(q => q.kennt && !q.nein) || D.speisen[0]).id; leer(S.links); links(); S.links.querySelector('.rollt').scrollTop = h;
  const e = S.links.querySelector('.gewaehlt'); e.dataset.zuerst = ''; if (war) e.focus({ preventScroll: true }); rechts(); S.satt.replaceChildren(...(D.wirkt ? [zeichen('satt'), el('span', `${D.wirkt.w}, ${D.wirkt.min} min`)] : [])); if (!war && !document.activeElement?.closest?.('.kochseite')) A.fokus(e);
}
export default {
  id: 'kochen', titel: 'Am Feuer',
  aufbau(w, api) {
    stil('laden.css'); stil('kochen.css'); A = api; S = { wahl: '', links: el('div.links'), rechts: el('div.rechts'), satt: el('div.sattband') };
    const b = blatt({ titel: 'Am Feuer', unter: 'Eine Mahlzeit wirkt auf einmal, die nächste löst sie ab.', fuss: [{ taste: 'ok', text: 'Kochen', tat: () => { const e = S.links.querySelector('.gewaehlt'); if (e) e._ok(); } }, { taste: 'zurueck', text: 'Weitergehen', tat: () => A.zu() }] }); b.classList.add('kochseite'); b.querySelector('.kopf').append(S.satt); b.inhalt.append(S.links, S.rechts); w.append(b);
  },
  neu(d) { if (!S) return; if (!d || !d.feuer || d.kocht) { queueMicrotask(() => A.zu()); return; } D = d; male(); },
  zu() { S = D = null; },
};
