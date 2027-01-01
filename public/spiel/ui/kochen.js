// Kochen am Feuer und Verkauf im Rasthaus oder am Laden: links die Speisen und was im Korb liegt, rechts die gewaehlte Speise mit allem, was hinein gehoert. Daten: Private/ViewAngeln.cpp
// Maus und Finger waehlen erst und handeln am Knopf; Eingabe und Controller handeln gleich.
import { stil } from './stil.js';
import { el, blatt, knopf, zeichen, zeile, leer, schreibe } from './bausteine.js';
import { fischbild } from './fisch.js';
import { preis } from './stuecke.js';

let D = null, A = null, S = null;
const nein = t => { A.klang('ui.nein'); A.hinweis(t); }, koche = q => !q.kennt ? nein(q.t) : q.nein ? nein(q.nein) : A.auftrag('angeln.koche.' + q.id + ' 1');
const dauer = q => q.min + ' Minuten', gewaehlt = () => D.speisen.find(q => 's' + q.id === S.wahl) || D.speisen[0];
function waehle(id) { if (S.wahl === id) return; S.wahl = id; for (const e of S.links.querySelectorAll('.zeile')) e.classList.toggle('gewaehlt', e.dataset.id === id); rechts(); }
function speise(q) {
  const id = 's' + q.id, e = zeile(q.n, () => {}, { id, klang: '', zeichen: q.kennt ? 'satt' : 'schloss', art: !q.kennt ? 'fremd' : q.nein ? 'fehlt' : '', unter: q.kennt ? q.w : 'Noch nicht gefunden', wert: q.kennt ? dauer(q) : '' });
  e.addEventListener('focus', () => waehle(id)); e.addEventListener('click', () => { e.focus({ preventScroll: true }); waehle(id); }); e._ok = () => koche(q); if (S.wahl === id) e.classList.add('gewaehlt'); return e;
}
function links() {
  const mit = D.korb.filter(f => f.m > 0), weg = f => D.kauft && knopf(el('span.alles', 'Verkaufen ', preis(f.p)), () => A.auftrag('angeln.verkaufe.' + f.id + ' 1'), { id: 'v' + f.id, klang: '', art: 'haupt' }); S.links.append(el('div.rollt', D.feuer && el('div.speisen', { 'data-gruppe': '' }, D.speisen.map(speise)),
    el('div.korb', { 'data-gruppe': '' }, el('h3', 'Im Korb', el('small', D.rang), D.kauft && mit.length > 1 && knopf(el('span.alles', 'Alles verkaufen ', preis(D.alles)), () => A.auftrag('angeln.verkaufe.alle 1'), { id: 'valle', klang: '' })), mit.length ? el('div.fischreihe', mit.map(f => el('figure.s' + f.s, fischbild(f.bild, f.n), el('figcaption', el('b', f.n), el('span', f.m + (f.m === 1 ? ' Fisch' : ' Fische'))), weg(f)))) : el('p.leise', 'Der Korb ist leer. Am Weiher beissen sie zu jeder Stunde, abends andere als am Morgen.')), D.kraut.length ? el('div.kraeuter', el('h3', 'Kräuter und Beeren'), el('div.krautreihe', D.kraut.map(k => el('span.kraut', { title: k.t }, zeichen('wurzel'), k.n, el('b', k.m))))) : null));
}
function rechts() {
  if (!D.feuer) { leer(S.rechts).append(el('article.papier.rezept', el('header', el('i.feuer', zeichen('beutel')), el('h2', D.kauft || 'Niemand da')), el('p.tat', 'Fisch geht hier immer. Bezahlt wird nach Grösse und danach, wie schwer er zu fangen war.'), el('p.leise', 'Kochen kannst du an jedem Feuer. Ein paar Fische lohnt es sich dafür zu behalten.'))); return; }
  const q = gewaehlt(), a = document.activeElement, war = a && S.rechts.contains(a); leer(S.rechts); if (!q) return;
  const taten = el('div.taten', knopf('Kochen', () => koche(q), { id: 'tun', art: 'haupt', klang: '', aus: !q.kennt || !!q.nein, warum: q.kennt ? q.nein : q.t }));
  S.rechts.append(el('article.papier.rezept', el('header', el('i.feuer', zeichen(q.kennt ? 'glut' : 'schloss')), el('h2', q.n)), el('p.tat', q.t), q.kennt && el('div.hinein', el('h3', 'Hinein kommt'), q.aus.map(z => el('p.zutat' + (z.hat < z.braucht ? '.fehlt' : ''), zeichen(z.fisch ? 'fisch' : 'wurzel'), el('span', z.n), el('b', `${z.braucht}, du hast ${z.hat}`)))), q.kennt && el('p.merkmal', zeichen('satt'), el('span', q.w), el('b', dauer(q))), q.kennt && D.wirkt && el('p.leise', `Du bist noch satt von: ${D.wirkt.n}. Eine neue Mahlzeit löst sie ab.`), q.nein && q.kennt && el('p.warn', q.nein), el('footer', taten)));
  if (war) S.rechts.querySelector('button').focus({ preventScroll: true });
}
function male() {
  const r = S.links.querySelector('.rollt'), h = r ? r.scrollTop : 0, a = document.activeElement, war = a && S.links.contains(a); schreibe(S.titel, D.feuer ? 'Am Feuer' : 'Fischverkauf'); schreibe(S.unter, D.feuer ? 'Eine Mahlzeit wirkt auf einmal, die nächste löst sie ab.' : 'Was im Korb liegt, wird frisch bezahlt.'); schreibe(S.fuss.lastChild, D.feuer ? 'Kochen' : 'Verkaufen'); if (!D.speisen.some(q => 's' + q.id === S.wahl)) S.wahl = 's' + (D.speisen.find(q => q.kennt && !q.nein) || D.speisen[0]).id; leer(S.links); links(); S.links.querySelector('.rollt').scrollTop = h;
  const e = S.links.querySelector('.gewaehlt') || S.links.querySelector('button') || document.querySelector('.kochseite [data-fuss]'); e.dataset.zuerst = ''; if (war) e.focus({ preventScroll: true }); rechts(); S.satt.replaceChildren(...(D.wirkt ? [zeichen('satt'), el('span', `${D.wirkt.w}, ${D.wirkt.min} min`)] : [])); if (!war && !document.activeElement?.closest?.('.kochseite')) A.fokus(e);
}
export default {
  id: 'kochen', titel: 'Am Feuer',
  aufbau(w, api) {
    stil('laden.css'); stil('kochen.css'); A = api; S = { wahl: '', links: el('div.links'), rechts: el('div.rechts'), satt: el('div.sattband') };
    const b = blatt({ titel: 'Am Feuer', unter: 'Eine Mahlzeit wirkt auf einmal, die nächste löst sie ab.', fuss: [{ taste: 'ok', text: 'Kochen', tat: () => { const e = S.links.querySelector('.gewaehlt'); if (e) e._ok(); else document.activeElement?.click?.(); } }, { taste: 'zurueck', text: 'Weitergehen', tat: () => A.zu() }] }); b.classList.add('kochseite'); S.titel = b.querySelector('h1'); S.unter = b.querySelector('.titel p'); S.fuss = b.querySelector('[data-fuss="ok"]'); b.querySelector('.kopf').append(S.satt); b.inhalt.append(S.links, S.rechts); w.append(b);
  },
  neu(d) { if (!S) return; if (!d || !(d.feuer || d.kauft) || d.kocht) { queueMicrotask(() => A.zu()); return; } D = d; male(); },
  zu() { S = D = null; },
};
