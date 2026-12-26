// Laden, Werkbank und Rasthaus. Daten: Private/ViewHandel.cpp. Links die Auslage, rechts der Anhaenger zum Gewaehlten mit der Handlung.
// Maus und Finger waehlen erst und handeln am Knopf; Eingabe und Controller handeln gleich.
import { el, blatt, karte, zeile, knopf, etikett, zeichen, reiter, leer, liste, schreibe, SELTEN } from './bausteine.js';
if (!document.querySelector('link[data-laden]')) document.head.append(el('link', { rel: 'stylesheet', href: new URL('laden.css', import.meta.url).href, 'data-laden': 1 }));

const zahl = n => Math.round(n).toLocaleString('de-CH').replace(/['’]/g, ' ');
const STOFF = { tau: 'wasser', windglas: 'wind', frostkern: 'frost', glutsplitter: 'glut', sturmsilber: 'sturm', leerenseide: 'faden', rest: 'hueter' };
const WARE = { flachs: 'wurzel', garn: 'faden', bretter: 'bauen', krug: 'krug', ton: 'krug', ziegel: 'stein', lichtsplitter: 'licht2', segeltuch: 'gleiter', segel: 'gleiter', seil: 'faden', vorrat: 'truhe', gemuese: 'satt', schattenseide: 'faden', nachteisen: 'nacht' };
const TEIL = { kopf: 'tasche-kopf', brust: 'schild', haende: 'hand', beine: 'eile', talisman: 'stern' };
const bildVon = q => q.was === 'stoff' ? STOFF[q.id] || 'stern' : q.was === 'ware' ? WARE[q.id] || 'beutel' : q.was === 'essen' ? 'satt' : TEIL[q.z] === 'tasche-kopf' ? 'kraft' : TEIL[q.z] || q.z;
const preis = (n, art = '') => el('span.preis' + (art ? '.' + art : ''), zeichen('funken'), zahl(n));
const FACH = { laden: [['auslage', 'Auslage', 'laden'], ['verkaufen', 'Verkaufen', 'tasche'], ['zurueck', 'Zurückkaufen', 'wieder'], ['sucht', 'Das Dorf sucht', 'brett']] };
const ELEMENTE = [['licht', 'Licht'], ['glut', 'Glut'], ['frost', 'Frost'], ['sturm', 'Sturm'], ['dorn', 'Dorn'], ['flut', 'Flut']];

let D, A, S; // Daten, Zugang zur Oberflaeche, Zustand der Seite

const kaufbar = q => q.id === undefined ? q.nr : q.id;
function waehle(id, e) { if (S.wahl === id) return; S.wahl = id; for (const k of S.links.querySelectorAll('.gewaehlt')) k.classList.remove('gewaehlt'); if (e) e.classList.add('gewaehlt'); rechts(); }
// Karte oder Zeile, die beim Fokus rechts erscheint. tat: was Eingabe und A auf dem Controller tun
function ding(e, id, tat) { e.addEventListener('focus', () => waehle(id, e)); e.addEventListener('click', () => { e.focus({ preventScroll: true }); waehle(id, e); }); e._ok = tat; if (S.wahl === id) e.classList.add('gewaehlt'); return e; }
const auftrag = (t, klang = 'ui.ok') => { A.auftrag(t); A.klang(klang); };
const oderNein = (q, t, klang) => () => { if (q.nein) { A.klang('ui.nein'); A.hinweis(q.nein); } else auftrag(t, klang); };

const stueck = (q, id, tat, p) => el('div.stand' + (q.rest === 0 ? '.weg' : ''), ding(karte({ id, zeichen: bildVon(q), selten: q.r, stufe: q.st, plus: q.plus, name: q.n, an: q.an, pfeil: q.an ? 0 : q.b, schwer: !!q.schwer, neu: q.fund && q.rest, sperre: q.zu }, () => {}), id, tat), S.art !== 'schmiede' && el('span.sorte', q.n), p !== undefined && (q.rest === 0 ? el('small', 'weg') : preis(p, q.nein && !q.zu ? 'knapp' : '')));
const reihe = (q, id, tat, unter, wert) => ding(zeile(q.n, () => {}, { id, zeichen: bildVon(q), unter, wert }), id, tat);

// Anhaenger zu einem Stueck: was es kann und wie es sich zum Getragenen verhaelt
function anhaenger(q, fuss) {
  const Z = [el('div.kampfwert', el('b', zahl(q.w)), el('small', 'Kampfwert'), q.an ? el('span', 'Das trägst du.') : q.um ? el('span.' + (q.b > 0 ? 'besser' : q.b < 0 ? 'schlechter' : 'gleich'), zeichen(q.b > 0 ? 'staerker' : q.b < 0 ? 'schwaecher' : 'minus'), `${q.um > 0 ? '+' : ''}${q.um} % gegenüber «${q.statt}»`) : q.statt ? el('span', `Gleich gut wie «${q.statt}».`) : el('span.besser', 'Diesen Platz trägst du noch leer.'))];
  if (q.el) Z.push(el('p.merkmal', zeichen(q.el), el('span', 'Trägt ' + q.eln))); for (const k of q.e || []) Z.push(el('p.merkmal', el('i.guete', { stil: { '--k': k.k } }), el('span', k.n), el('b', k.w)));
  if (q.sig) Z.push(el('p.satz', el('b', `«${q.sig}»`), ' Signatur', el('small', { class: 'an' }, q.sigt))); // Boss-Waffe: ihr eigener grosser Zug statt der dritten Fertigkeit
  if (q.satz) Z.push(el('p.satz', el('b', q.satz), ` ${q.satzn} von 4`, el('small', { class: q.satzn >= 2 ? 'an' : '' }, '2 Teile: ' + q.satz2), el('small', { class: q.satzn >= 4 ? 'an' : '' }, '4 Teile: ' + q.satz4))); if (q.schwer) Z.push(el('p.warn', q.schwer));
  return etikett({ selten: q.r, zeichen: bildVon(q), name: q.n, art: `${SELTEN[q.r]}, Stufe ${q.st}`, zeilen: Z, fuss });
}
const schild = (q, zeilen, fuss) => etikett({ selten: 0, zeichen: bildVon(q), name: q.n, zeilen, fuss });
const kasse = (text, p, q, t, o = {}) => el('div.kasse', p !== undefined && preis(p, q.nein ? 'knapp' : ''), knopf(text, () => auftrag(t, o.klang), { art: 'haupt', aus: !!q.nein, warum: q.nein, id: o.id || 'tun' }), q.nein && el('small', q.nein));

// ---------------------------------------------------------------- Laden
function laden() {
  const f = S.fach, L = S.links; if (f === 'auslage') {
    const st = D.ware.filter(q => q.was === 'stueck'), rest = D.ware.filter(q => q.was !== 'stueck'), kauf = q => oderNein(q, 'handel.kauf ' + q.nr);
    L.append(el('div.rollt', el('div.gitter.auslage', { 'data-gruppe': '' }, st.map(q => stueck(q, 'w' + q.nr, kauf(q), q.p))), el('div.spalten', [['stoff', 'Rohstoffe'], ['ware', 'Aus dem Dorf'], ['essen', 'Frisch gekocht']].map(([a, t]) => { const R = rest.filter(q => q.was === a); return R.length ? el('div', { 'data-gruppe': '' }, el('h3', t), R.map(q => reihe(q, 'w' + q.nr, kauf(q), a === 'essen' ? q.wirkt : q.rest ? `noch ${q.rest}, du hast ${zahl(q.da)}` : 'ausverkauft', preis(q.p, q.nein ? 'knapp' : '')))) : null; }))));
  } else if (f === 'verkaufen') L.append(D.habe.length ? el('div.rollt', el('div.gitter.auslage', { 'data-gruppe': '' }, D.habe.map(q => stueck(q, 'h' + q.nr, oderNein(q, 'handel.verkauf ' + q.nr), q.p)))) : ruhig('Alles, was du hast, trägst du gerade am Leib.'));
  else if (f === 'zurueck') L.append(D.zurueck.length ? el('div.rollt', el('div.gitter.auslage', { 'data-gruppe': '' }, D.zurueck.map(q => stueck(q, 'z' + q.nr, oderNein(q, 'handel.zurueck ' + q.nr), q.p)))) : ruhig('Was du verkaufst, liegt hier noch eine Weile bereit, zum selben Preis.'));
  else L.append(D.sucht.length ? liste(D.sucht.map(q => reihe({ ...q, was: 'ware' }, 's' + q.id, oderNein(q, `handel.abgeben.${q.id} 1`), q.heute ? 'heute besonders gesucht' : `noch ${q.rest} gebraucht`, preis(q.p)))) : ruhig('Heute fehlt dem Dorf nichts.'));
}
const ruhig = t => el('p.ruhig-text', t);
function ladenRechts() {
  const a = S.wahl[0], n = S.wahl.slice(1); if (a === 'w') { const q = D.ware.find(q => 'w' + q.nr === S.wahl); if (!q) return null; if (q.was === 'stueck') return anhaenger(q, kasse('Kaufen', q.p, q, 'handel.kauf ' + q.nr)); return schild(q, q.was === 'essen' ? [q.t, el('p.merkmal', zeichen('satt'), el('span', q.wirkt), el('b', '20 Minuten'))] : [q.was === 'stoff' ? 'Damit arbeitest du an der Werkbank.' : 'Kommt ins Lager von Lärchenfall.', `Du hast ${zahl(q.da)}.`], kasse(q.was === 'essen' ? 'Essen' : 'Kaufen', q.p, q, 'handel.kauf ' + q.nr)); }
  if (a === 'h') { const q = D.habe.find(q => String(q.nr) === n); return q && anhaenger(q, kasse('Verkaufen', q.p, q, 'handel.verkauf ' + q.nr)); } if (a === 'z') { const q = D.zurueck.find(q => String(q.nr) === n); return q && anhaenger(q, kasse('Zurückkaufen', q.p, q, 'handel.zurueck ' + q.nr)); }
  const q = D.sucht.find(q => q.id === n); if (!q) return null; const k = Math.min(q.da, q.rest); return schild({ ...q, was: 'ware' }, [`Lärchenfall hat ${zahl(q.da)}, das Dorf nimmt noch ${q.rest}.`, q.heute && 'Heute zahlen sie anderthalbmal so viel.', 'Der Erlös geht an alle, die mitspielen.'].filter(Boolean), el('div.kasse', preis(q.p), knopf('Eins abgeben', () => auftrag(`handel.abgeben.${q.id} 1`), { art: 'haupt', aus: !!q.nein, warum: q.nein, id: 'tun' }), k > 1 && knopf(`Alle ${k}`, () => auftrag(`handel.abgeben.${q.id} ${k}`), { id: 'alle' }), q.nein && el('small', q.nein)));
}

// ---------------------------------------------------------------- Werkbank
function schmiede() { S.links.append(D.habe.length ? el('div.rollt', el('div.gitter', { 'data-gruppe': '' }, D.habe.map(q => stueck(q, 'h' + q.nr, () => { const k = S.rechts.querySelector('.f:not([aria-disabled])') || S.rechts.querySelector('.f'); if (k) A.fokus(k); })))) : ruhig('Du hast nichts dabei, was auf die Bank passt.')); }
const kosten = w => el('span.kosten', preis(w.p, ''), w.m ? el('span', { class: w.da < w.m ? 'fehlt' : '' }, `${w.stoff} ${w.da}/${w.m}`) : null, w.rest ? el('span', { class: w.restda < w.rest ? 'fehlt' : '' }, `Hüterrest ${w.restda}/${w.rest}`) : null);
const arbeit = (id, z, name, unter, w, t) => { const e = zeile(name, () => auftrag(t, 'ui.ok'), { id, zeichen: z, unter: w.nein || unter, wert: '' }); e.append(kosten(w)); if (w.nein) { e.setAttribute('aria-disabled', 'true'); e._warum = w.nein; } return e; };
function schmiedeRechts() {
  const q = D.habe.find(q => 'h' + q.nr === S.wahl); if (!q) return null; const m = [anhaenger(q)], P = el('div.werk.papier', { 'data-gruppe': '' });
  P.append(arbeit('a.plus', 'staerker', q.haerten.nein && (q.plus || 0) >= 10 ? 'Vollendet' : `Härten auf +${(q.plus || 0) + 1}`, 'Vier Prozent mehr Kampfwert, bei jedem Mal.', q.haerten, 'tasche.verstaerken ' + q.nr), arbeit('a.stufe', 'hoch', q.heben.nein ? 'Stufe nachziehen' : `Auf Stufe ${q.heben.st} nachziehen`, 'Ein liebes Stück wächst mit dir mit.', q.heben, 'handel.aufwerten ' + q.nr));
  (q.e || []).forEach((k, i) => P.append(arbeit('a.e' + i, 'wieder', `«${k.n} ${k.w}» neu weben`, i ? '' : 'Etwas anderes kommt heraus. Was, weiss niemand.', q.stimmen, `handel.stimmen.${i} ${q.nr}`)));
  if (q.fassen.p) P.append(el('div.fassen', el('span.name', 'Element einfassen', el('small', q.fassen.nein || 'Die Klinge nimmt seine Farbe und seine Wirkung an.')), kosten(q.fassen), el('div.elemente', ELEMENTE.map(([id, n]) => knopf(n, () => auftrag(`handel.fassen.${id} ${q.nr}`), { id: 'a.' + id, zeichen: id, aus: !!q.fassen.nein || q.el === id, warum: q.el === id ? 'Dieses Element trägt die Waffe schon.' : q.fassen.nein })))));
  m.push(P); return m;
}

// ---------------------------------------------------------------- Rasthaus
function rast() {
  const b = D.bett, B = { n: 'Schlafen', was: 'bett', nein: b.nein }; S.links.append(el('div.rollt', el('div.spalten', el('div', { 'data-gruppe': '' }, el('h3', 'Aus dem Kessel'), D.essen.map(q => reihe({ ...q, was: 'essen' }, 'e' + q.nr, oderNein(q, 'handel.essen ' + q.nr), q.wirkt, preis(q.p, q.nein ? 'knapp' : '')))), el('div', { 'data-gruppe': '' }, el('h3', 'Ein Bett unter dem Dach'), ding(zeile('Schlafen bis zum Morgen', () => {}, { id: 'b7', zeichen: 'hoch', unter: 'Du wachst erholt auf.', wert: preis(b.p, b.nein ? 'knapp' : '') }), 'b7', oderNein(B, 'handel.nacht 7')), ding(zeile('Ausruhen bis zum Abend', () => {}, { id: 'b19', zeichen: 'nacht', unter: 'Für alles, was erst im Dunkeln kommt.', wert: preis(b.p, b.nein ? 'knapp' : '') }), 'b19', oderNein(B, 'handel.nacht 19')))),
    D.hoere.length ? el('div.gerede.papier', el('h3', 'Was man in der Stube hört'), D.hoere.map(r => el('p', { class: r.offen ? 'offen' : '' }, zeichen(r.offen ? 'hueter' : 'schloss'), el('span', r.t)))) : null));
}
function rastRechts() {
  if (S.wahl[0] === 'b') { const b = D.bett, h = S.wahl.slice(1); return etikett({ zeichen: 'nacht', name: h === '7' ? 'Schlafen bis zum Morgen' : 'Ausruhen bis zum Abend', zeilen: ['Alle Lichter brennen wieder, du bist erholt.', el('p.merkmal', zeichen('stern'), el('span', b.wirkt), el('b', '20 Minuten'))], fuss: kasse('Ins Bett', b.p, b, 'handel.nacht ' + h) }); }
  const q = D.essen.find(q => 'e' + q.nr === S.wahl); return q && schild({ ...q, was: 'essen' }, [q.t, el('p.merkmal', zeichen('satt'), el('span', q.wirkt), el('b', '20 Minuten')), 'Nur eine Mahlzeit wirkt auf einmal.'], kasse('Essen', q.p, q, 'handel.essen ' + q.nr));
}

// ---------------------------------------------------------------- Seite
const TEILE = { laden: [laden, ladenRechts], schmiede: [schmiede, schmiedeRechts], rast: [rast, rastRechts] };
function rechts() { const a = document.activeElement, id = a && S.rechts.contains(a) ? a.dataset.id : ''; leer(S.rechts); const m = S.wahl && TEILE[D.art][1](); if (m) S.rechts.append(...[m].flat()); if (id) { const e = S.rechts.querySelector(`[data-id="${CSS.escape(id)}"]`); if (e) e.focus({ preventScroll: true }); } }
function male() {
  const r = S.links.querySelector('.rollt,.liste'), h = r ? r.scrollTop : 0, a = document.activeElement, id = a && S.links.contains(a) ? a.dataset.id : ''; leer(S.links); TEILE[D.art][0](); const alle = [...S.links.querySelectorAll('[data-id]')], da = alle.find(e => e.dataset.id === S.wahl) || alle[0]; S.wahl = da ? da.dataset.id : ''; if (da) da.classList.add('gewaehlt'); const n = S.links.querySelector('.rollt,.liste'); if (n) n.scrollTop = h;
  if (id && da) da.focus({ preventScroll: true }); rechts();
}
function kopf() { schreibe(S.titel, D.name); schreibe(S.gruss, '«' + D.gruss + '»'); leer(S.beutel).append(preis(D.funken), ...(D.stoffe || []).map(m => el('span.stoff', { title: m.n }, zeichen(STOFF[m.id] || 'stern'), m.n + ' ' + m.m)), ...D.wirkt.map(w => el('span.stoff', zeichen('satt'), `${w.w}, ${w.min} min`))); }

export default {
  id: 'laden', titel: 'Handel',
  aufbau(w, api) { A = api; S = { fach: 'auslage', wahl: '', art: '', links: el('div.links'), rechts: el('div.rechts'), titel: el('h1'), gruss: el('p'), beutel: el('div.geldbeutel'), wurzel: w }; },
  neu(d) {
    if (!d) { A.zu(); return; } D = d; if (S.art !== d.art) { S.art = d.art; S.wahl = ''; const b = blatt({ reiter: FACH[d.art] && (S.reiter = reiter(FACH[d.art].map(([id, name, z]) => ({ id, name, zeichen: z })), S.fach, id => { S.fach = id; S.wahl = ''; male(); const e = S.links.querySelector('.gewaehlt'); if (e) A.fokus(e); })), fuss: [{ taste: 'ok', text: d.art === 'laden' ? 'Handeln' : 'Wählen', tat: () => { const e = S.links.querySelector('.gewaehlt'); if (e && e._ok) e._ok(); } }, { taste: 'zurueck', text: 'Weitergehen', tat: () => A.zu() }] }); b.classList.add('handel', d.art); b.querySelector('.titel').append(S.titel, S.gruss); b.querySelector('.kopf').append(S.beutel); b.inhalt.append(S.links, S.rechts); leer(S.wurzel).append(b); }
    kopf(); male(); const e = S.links.querySelector('.gewaehlt'); if (e && !S.wurzel.contains(document.activeElement)) A.fokus(e);
  },
};
