// Dorfbrett: Zettel mit Kopfgeldern, die eigenen Auftraege, der Ruf. Daten: Private/ViewBrett.cpp. Links das Brett, rechts der gewaehlte Zettel gross mit der Handlung.
// Maus und Finger waehlen erst und handeln am Knopf; Eingabe und Controller handeln gleich.
import { stil } from './stil.js';
import { el, blatt, knopf, zeichen, zeile, leer, schreibe } from './bausteine.js';
import { pfadAus } from './zeichen.js';
import { zahl, preis } from './stuecke.js';

let D = null, A = null, S = null;

// ---------------------------------------------------------------- Koepfe mit dem Pinsel, Reihenfolge wie enum NKopf. Was ausgespart ist, leuchtet in der Lichtfarbe des Wesens
const KOPF = [
  'f 9 63 9 63 6 42 11 22 25 11 39 11 53 22 58 42 55 63 55 63|-e 15 28 30 35 18 38|-e 49 28 34 35 46 38|-e 12 45 18 49 22 43 27 50 32 44 37 50 42 43 46 49 52 45 49 57 40 54 32 58 24 54 15 57|z6:.9,0 17 18 6 14 3 2|z6:.9,0 47 18 58 14 61 2',
  'e 32 64 21 50 13 34 6 10 24 19 32 14 40 19 58 10 51 34 43 50|-e 15 26 28 35 20 37|-e 49 26 36 35 44 37|-e 32 62 28 47 30 48 32 44 34 48 36 47|-l1.8 32 20 32 38',
  'f 2 46 2 46 6 28 17 21 22 11 29 18 35 18 42 11 47 21 58 28 62 46 62 46 49 60 15 60|-e 6 42 12 47 17 42 22 48 27 43 32 48 37 43 42 48 47 42 52 47 58 42 51 54 45 51 39 56 32 52 25 56 19 51 13 54|-e 13 26 25 31 17 34|-e 51 26 39 31 47 34',
  'f 32 3 14 9 9 27 17 41 20 58 32 63 44 58 47 41 55 27 50 9|-f 13 26 21 22 29 32 24 38 16 36|-f 51 26 43 22 35 32 40 38 48 36|-e 32 38 28 47 36 47|-l1.8 26 52 26 61|-l1.8 32 52 32 62|-l1.8 38 52 38 61|z5:.9,0 14 13 3 13 0 1|z5:.9,0 50 13 61 13 64 1',
  'l4.5 15 13 11 57|l4.5 49 13 53 57|l3 25 11 23 58|l3 39 11 41 58|l6 10 12 54 12|l6 8 57 56 57|z4.5:.9,.4 32 11 28 1 40 -4 46 3|f 32 21 32 21 41 34 38 46 26 46 23 34|-e 27 35 31 38 27 40|-e 37 35 33 38 37 40',
  'e 32 0 43 18 58 23 47 41 37 64 25 47 7 31 19 17|-l1.8 32 3 34 30 26 45|-l1.8 34 30 55 24|-e 18 28 30 35 21 36|-e 48 26 37 34 45 35|-e 28 47 32 44 36 48 34 56 31 50',
  'f 32 2 13 8 9 34 19 55 32 63 45 55 55 34 51 8|-e 14 27 29 32 27 35 15 32|-e 50 27 35 32 37 35 49 32|-l1.6 32 40 32 60|-l1.4 21 46 43 46|-l1.4 24 51 40 51|-e 32 6 29 20 32 24 35 20',
  'k 32 32 27 7|p 32 32 21|-*12 l2.6 32 14 32 18.5|-l3.6:.9,.2 32 33 20 19|-l3.6:.9,.2 32 33 46 21|-e 21 41 27 44 32 41 37 44 43 41 38 48 26 48|-p 32 33 2.4',
  'f 1 36 1 36 11 13 32 3 53 13 63 36 63 36 45 41 19 41|e 21 40 43 40 48 63 16 63|-e 22 46 30 50 23 52|-e 42 46 34 50 41 52|-p 18 22 3.6|-p 37 15 4.6|-p 48 28 3|-e 25 57 29 55 32 58 35 55 39 57 36 60 28 60',
  '*6 f 32 28 32 28 19 20 24 5 32 1 32 1 40 5 45 20|-p 32 32 12.5|*9 e 28.6 20 35.4 20 32 28.5|-l1.6 32 4 32 12',
  'f 32 1 9 12 3 34 14 57 32 63 50 57 61 34 55 12|-f 32 13 16 21 12 36 21 50 32 53 43 50 52 36 48 21|*10 e 28 12 36 12 32 25|p 32 33 4.5',
  'f 32 9 15 16 11 35 21 49 43 49 53 35 49 16|-e 16 25 29 32 19 34|-e 48 25 35 32 45 34|-e 25 41 28 38 32 42 36 38 39 41 36 45 28 45|z9:.9,.02 15 39 1 49 9 63 29 60|z9:.9,.02 49 39 63 49 55 63 35 60',
];
const ALT = { russling: KOPF[2], falter: 'f 32 20 32 20 22 6 4 4 6 26 16 38 10 54 28 52 32 40 36 52 54 54 48 38 58 26 60 4 42 6|-e 13 18 25 26 15 29|-e 51 18 39 26 49 29|e 28 30 36 30 34 60 30 60', mahr: 'e 12 63 5 40 12 18 26 6 43 8 55 21 60 42 52 63|-e 15 29 29 34 17 37|-e 49 29 35 34 47 37|-l2.2 26 8 31 22 27 30|-e 18 48 46 48 42 54 22 54' };
const SCHMUCK = [ // Reihenfolge wie enum NZier: Narben, Krone, Ketten, Standarte, Spiesse, Flammen
  '-l2.6:.1,.4 42 10 53 44|-l2:.1,.3 48 11 57 33', 'e 12 9 7 -9 18 2 22 -13 29 0 32 -15 35 0 42 -13 46 2 57 -9 52 9 32 4', 'k 6 57 4.6 2.4|k 13 62 4.6 2.4|k 21 65 4.6 2.4|k 58 57 4.6 2.4|k 51 62 4.6 2.4', 'l3 60 64 62 -12|e 62 -12 79 -7 70 -1 78 6 62 5', 'l3.4:.2,.9 63 -8 46 19|l3.4:.2,.9 1 -6 17 17|e 63 -8 58 -5 66 -14|e 1 -6 5 -4 -3 -12', 'z6:.9,0 11 22 0 9 7 -9|z4.5:.9,0 5 30 -5 20 -3 8|z6:.9,0 53 22 64 9 57 -9|z4.5:.9,0 59 30 69 20 67 8'];
const PAKET = 'e 5 24 32 13 59 24 59 51 32 63 5 51|-l2 5 24 32 35 59 24|-l2 32 35 32 62|-l3.4 18 18.5 45 30 45 57|z4:.3,.3 32 14 22 2 16 9 32 14 44 1 49 9 32 14', NS = 'http://www.w3.org/2000/svg';
const HUETER = 'f 32 64 32 64 18 51 11 30 20 18 32 24 44 18 53 30 46 51|z8:.95,0 17 25 4 18 5 0|z8:.95,0 47 25 60 18 59 0|z5:.9,0 24 20 20 8 25 -2|z5:.9,0 40 20 44 8 39 -2|-e 17 32 30 39 20 42|-e 47 32 34 39 44 42|-e 24 50 28 47 32 51 36 47 40 50 34 57 30 57';
function kopfbild(q) {
  const b = q.bild || {}, teile = [q.art === 3 ? HUETER : q.art === 4 ? PAKET : b.kopf !== undefined ? KOPF[b.kopf] : ALT[b.alt] || KOPF[2]]; if (b.zier) SCHMUCK.forEach((s, i) => { if (b.zier >> i & 1) teile.push(s); });
  const s = document.createElementNS(NS, 'svg'), p = document.createElementNS(NS, 'path'); s.setAttribute('viewBox', '-14 -18 94 88'); s.setAttribute('aria-hidden', 'true'); s.append(p); p.setAttribute('d', pfadAus(teile.join('|'))); return el('span.kopfbild' + (q.art === 4 ? '.ding' : ''), { stil: { '--glut': b.glut || (q.art === 3 ? '#ffc36a' : '#ffd9a0') } }, s, q.art === 1 ? [s.cloneNode(true), s.cloneNode(true)] : null);
}

// ---------------------------------------------------------------- Brett
const kreuze = q => el('span.schwere', { title: q.wie, 'aria-label': q.wie }, [0, 1, 2].map(i => el('i' + (i <= q.s ? '.an' : ''))));
const lohn = q => preis(q.funken);
function waehle(id) { if (S.wahl === id) return; S.wahl = id; for (const e of S.links.querySelectorAll('.gewaehlt')) e.classList.remove('gewaehlt'); const e = S.links.querySelector(`[data-id="${CSS.escape(id)}"]`); if (e) e.classList.add('gewaehlt'); rechts(); }
function ding(e, id, tat) { e.addEventListener('focus', () => waehle(id)); e.addEventListener('click', () => { e.focus({ preventScroll: true }); waehle(id); }); e._ok = tat; if (S.wahl === id) e.classList.add('gewaehlt'); return e; }
const auftrag = (t, klang = 'ui.ok') => { A.auftrag(t); if (klang) A.klang(klang); };
const nein = t => { A.klang('ui.nein'); A.hinweis(t); };
const nimm = q => q.nein ? nein(q.nein) : auftrag(`kopfgeld.nimm.${D.id} ${q.nr}`, '');
function tatMein(q) { if (q.fertig) return q.lohn ? auftrag('kopfgeld.lohn ' + q.id, '') /* Papier und Muenzen klingen am Brett selbst */ : nein(q.nein); if (q.paket) return auftrag('kopfgeld.paket ' + q.id, 'nehmen'); if (q.folgt) return nein('Dieser Auftrag steht schon am Kompass.'); auftrag('kopfgeld.folgen ' + q.id); }

function zettel(q) {
  const id = 'z' + q.nr, e = el('button.f.steckbrief.a' + q.art + (q.weg ? '.weg' : ''), { type: 'button', 'data-id': id, 'data-rand': 3, 'aria-label': `${q.an}: ${q.n}, Stufe ${q.st}`, stil: { '--dreh': [-1.6, 1.1, -.7, 1.8, -1.2][q.nr % 5] + 'deg' } }, el('i.nagel'), el('small', q.an), kopfbild(q), el('b', q.n), el('span.ende', el('span', 'Stufe ' + q.st), kreuze(q), lohn(q)));
  return ding(e, id, () => nimm(q));
}
function mein(q) {
  const id = 'm' + q.id, e = zeile(q.n, () => {}, { id, zeichen: q.fertig ? 'haken' : q.folgt ? 'nadel' : 'kopfgeld', klang: '', art: q.fertig ? 'bereit' : q.folgt ? 'folgt' : '', unter: el('span', el('em', q.fertig ? 'Erledigt' : [q.dorf, q.weit].filter(Boolean).join(', ')), q.tun), wert: q.fertig ? lohn(q) : 'Stufe ' + q.st });
  return ding(e, id, () => tatMein(q));
}
function links() {
  const leerstand = el('p.ruhig-text', 'Heute hängt hier noch nichts. Am Morgen kommen neue Zettel.');
  const brett = el('div.tafelholz', { 'data-gruppe': '' }, D.zettel.length ? D.zettel.map(zettel) : leerstand), meine = el('div.meine', { 'data-gruppe': '' }, el('h3', 'Bei dir ', el('span', `${D.traegt} von ${D.platz}`)), D.mein.length ? D.mein.map(mein) : el('p.leise', 'Du trägst noch keinen Zettel. Bis zu drei kannst du zugleich annehmen, und keiner verfällt.'));
  S.links.append(el('div.rollt', D.mein.length ? [meine, brett] : [brett, meine])); // wer etwas traegt, sieht es zuerst: der Lohn liegt obenauf
}

// ---------------------------------------------------------------- Der gewaehlte Zettel gross
function rechts() {
  const a = document.activeElement, id = a && S.rechts.contains(a) ? a.dataset.id : ''; leer(S.rechts); const ist = S.wahl[0] === 'm', F = S.fuss && S.fuss.lastChild, q = ist ? D.mein.find(q => 'm' + q.id === S.wahl) : D.zettel.find(q => 'z' + q.nr === S.wahl); if (!q) return;
  if (F) F.textContent = !ist ? 'Annehmen' : q.fertig ? 'Lohn holen' : q.paket ? 'Neues Paket' : 'An den Kompass';
  const angabe = (z, n, w) => w && el('p.angabe', zeichen(z), el('span', el('small', n), w)), taten = [];
  if (!ist) taten.push(knopf('Annehmen', () => nimm(q), { id: 'tun', art: 'haupt', klang: '', aus: !!q.nein, warum: q.nein }));
  else if (q.fertig) taten.push(knopf('Lohn holen', () => tatMein(q), { id: 'tun', art: 'haupt', klang: '', aus: !q.lohn, warum: q.nein }));
  else { if (q.paket) taten.push(knopf('Ein neues Paket nehmen', () => tatMein(q), { id: 'tun', art: 'haupt', klang: '' })); taten.push(q.folgt ? knopf('Vom Kompass nehmen', () => auftrag('kopfgeld.folgen 0'), { id: 'folgen', klang: '' }) : knopf('An den Kompass heften', () => auftrag('kopfgeld.folgen ' + q.id), { id: 'folgen', klang: '', art: q.paket ? '' : 'haupt' }), knopf('Zurückhängen', () => A.frage({ titel: 'Zettel zurückhängen?', text: 'Das kostet nichts. Was du schon geschafft hast, zählt dann aber nicht mehr.', ja: 'Zurückhängen' }).then(ja => { if (ja) auftrag('kopfgeld.weg ' + q.id); }), { id: 'weg', klang: '' })); }
  S.rechts.append(el('article.papier.grosszettel.a' + q.art, el('i.nagel'), el('header', kopfbild(q), el('div', el('small', q.an), el('h2', q.n), el('p', `Stufe ${q.st}, ${q.wie} `, kreuze(q)))), el('p.tat', q.t), ist && !q.fertig && angabe('ziel', 'Jetzt', q.tun), angabe('karte', q.art === 4 ? 'Weg' : 'Zuletzt gesehen', q.wo), angabe('kraft', 'Begleitet von', q.diener && q.diener + (q.schutz ? '. Sie schützen ihn' : '')), angabe('nacht', 'Zeit', q.nachts && 'Nur in der Nacht'), angabe('hueter', 'Zahl', q.zahl && `${q.zahl} Wesen, eines davon führt`), q.rat && el('p.rat', '«' + q.rat + '»'), q.stark && !q.fertig && el('p.warn', zeichen('schaedel'), 'Das ist zu stark für dich. Komm wieder, wenn du gewachsen bist.'), el('footer', el('div.lohnzeile', el('small', 'Lohn'), lohn(q), el('span', q.beute), el('span', q.ruf === 1 ? '1 Punkt Ansehen' : q.ruf + ' Punkte Ansehen')), el('div.taten', taten), !ist && q.nein && el('small.nein', q.nein))));
  if (id) { const e = S.rechts.querySelector(`[data-id="${CSS.escape(id)}"]`); if (e) e.focus({ preventScroll: true }); }
}
function kopf() {
  const R = D.ruf, k = R.bis > R.ab ? (R.p - R.ab) / (R.bis - R.ab) : 1; schreibe(S.titel, 'Dorfbrett ' + D.name); schreibe(S.unter, R.t);
  leer(S.ruf).append(el('div.rang', [1, 2, 3].map(i => el('i' + (i <= R.st ? '.an' : ''), zeichen('stern')))), el('div', el('b', R.n), el('div.rufband', { stil: { '--k': Math.max(0, Math.min(1, k)).toFixed(3) } }, el('i')), el('small', R.st < 3 ? `${R.p} von ${R.bis} Ansehen` : `${zahl(R.p)} Ansehen`, R.rabatt ? `, Läden ${R.rabatt} % günstiger` : '')));
}
function male() {
  const r = S.links.querySelector('.rollt'), h = r ? r.scrollTop : 0, a = document.activeElement, id = a && S.links.contains(a) ? a.dataset.id : ''; leer(S.links); links(); const alle = [...S.links.querySelectorAll('[data-id]')], da = alle.find(e => e.dataset.id === S.wahl) || alle[0]; S.wahl = da ? da.dataset.id : ''; for (const e of alle) { e.classList.toggle('gewaehlt', e === da); if (e === da) e.dataset.zuerst = ''; } S.links.querySelector('.rollt').scrollTop = h; if (id && da) da.focus({ preventScroll: true }); rechts();
}

export default {
  id: 'brett', titel: 'Dorfbrett',
  aufbau(w, api) {
    stil('brett.css'); stil('laden.css'); A = api; S = { wahl: '', links: el('div.links'), rechts: el('div.rechts'), titel: el('h1'), unter: el('p'), ruf: el('div.dorfruf') };
    const b = blatt({ fuss: [{ taste: 'ok', text: 'Annehmen', tat: () => { const e = S.links.querySelector('.gewaehlt'); if (e && e._ok) e._ok(); } }, { taste: 'zurueck', text: 'Weitergehen', tat: () => A.zu() }] }); b.classList.add('dorfbrett'); S.fuss = b.querySelector('[data-fuss="ok"]'); b.querySelector('.titel').append(S.titel, S.unter); b.querySelector('.kopf').append(S.ruf); b.inhalt.append(S.links, S.rechts); w.append(b);
  },
  neu(d) {
    if (!S) return; if (!d) { queueMicrotask(() => A.zu()); return; } const erst = !D; D = d; if (erst) { const q = D.mein.find(q => q.lohn); if (q) S.wahl = 'm' + q.id; } kopf(); male(); const e = S.links.querySelector('.gewaehlt'); if (e && !document.activeElement?.closest?.('.dorfbrett')) A.fokus(e);
  },
  zu() { S = D = null; },
};
export { kopfbild };
