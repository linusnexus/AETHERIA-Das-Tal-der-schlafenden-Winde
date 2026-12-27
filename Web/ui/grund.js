// Grundstuecke: am Schild gelesen, gekauft und ausgebaut; aus dem Tagebuch die Liste aller vierzehn. Daten: Private/ViewGrund.cpp.
// Links alle Grundstuecke, rechts das gewaehlte mit Ertrag, Stufen und Handlung. Maus und Finger waehlen erst und handeln am Knopf; Eingabe und Controller handeln gleich.
import { el, blatt, zeile, knopf, zeichen, balken, leer, schreibe } from './bausteine.js';
for (const n of ['laden', 'grund']) if (!document.querySelector(`link[data-${n}]`)) document.head.append(el('link', { rel: 'stylesheet', href: new URL(n + '.css', import.meta.url).href, ['data-' + n]: 1 }));

const zahl = n => Math.round(n).toLocaleString('de-CH').replace(/['’]/g, ' ');
const ART = { feld: 'aehren', wald: 'wald', bruch: 'stein', kristall: 'licht2', ufer: 'wasser' };
const STOFF = { tau: 'wasser', windglas: 'wind', frostkern: 'frost', glutsplitter: 'glut', sturmsilber: 'sturm', leerenseide: 'faden' };
const WARE = { flachs: 'wurzel', bretter: 'bauen', ton: 'krug', ziegel: 'stein', lichtsplitter: 'licht2', gemuese: 'satt' };
const preis = (n, art = '') => el('span.preis' + (art ? '.' + art : ''), zeichen('funken'), zahl(n));
let D, A, S;

// Was ein Tag bringt: Funken, Rohstoff, Ware. mehr: Vergleichswert, davon steht nur der Zuwachs da
const bringt = (l, g, mehr) => { const t = (z, n, name, war) => { const k = mehr ? n - war : n; return k > 0 ? el('span', { title: name }, zeichen(z), el('b', (mehr ? '+' : '') + zahl(k)), el('small', name)) : null; }; return el('div.bringt', t('funken', g.fu, 'Funken', mehr?.fu), t(STOFF[l.rohid] || 'stern', g.roh, l.roh, mehr?.roh), g.ware !== undefined ? t(WARE[l.wareid] || 'beutel', g.ware, l.ware, mehr?.ware) : null); };
const naechste = l => l.bau.find(b => b.dran);
const lage = l => (l.weit === undefined ? 'In einer anderen Welt' : l.weit < 12 ? 'Du stehst davor' : `${l.weit < 950 ? zahl(l.weit / 10) * 10 + ' m' : (l.weit / 1000).toFixed(1).replace('.', ',') + ' km'} nach ${l.wohin}`);
const kurz = l => (l.mein ? (l.bereit ? 'Die Kiste ist ' + (l.voll >= .99 ? 'voll' : 'nicht leer') : `Stufe ${l.stufe} von 3`) : !l.frei ? 'Noch nicht zu haben' : lage(l));
// Eine Handlung je Lage: kaufen, ausbauen, abholen. Fern vom Schild bleibt nur der Hinweis, wohin man muss
function taten(l) {
  const T = [], fern = !l.da && !l.kiste; if (l.mein && l.bereit) T.push({ id: 'leeren', text: 'Ertrag abholen', t: `grund.leeren ${l.nr}`, nein: l.kiste ? '' : 'Dafür musst du bei der Kiste stehen.' });
  if (!l.mein) T.push({ id: 'kauf', text: 'Kaufen', p: l.p, t: `grund.kauf ${l.nr}`, nein: l.nein && !l.frei ? l.nein : fern ? 'Kaufen kannst du am Schild.' : l.nein || '', haupt: true }); else { const b = naechste(l); if (b) T.push({ id: 'ausbau', text: 'Ausbauen', p: b.p, t: `grund.ausbau ${l.nr}`, nein: fern ? 'Ausbauen kannst du am Schild.' : b.nein || '', haupt: true }); }
  return T;
}
const tu = t => { if (t.nein) { A.klang('ui.nein'); A.hinweis(t.nein); } else { A.auftrag(t.t); A.klang(t.id === 'leeren' ? 'ui.ok' : 'ui.moment'); } };

function waehle(nr, e) { if (S.nr === nr) return; S.nr = nr; for (const k of S.links.querySelectorAll('.gewaehlt')) k.classList.remove('gewaehlt'); if (e) e.classList.add('gewaehlt'); rechts(); }
function eintrag(l) {
  const e = zeile(l.n, () => {}, { id: 'l' + l.nr, zeichen: ART[l.art], unter: kurz(l), wert: l.mein ? (l.bereit ? zeichen('truhe') : '') : !l.frei ? zeichen('schloss') : preis(l.p, l.p > D.funken ? 'knapp' : '') });
  if (l.mein) e.classList.add('mein'); if (l.nr === S.nr) e.classList.add('gewaehlt'); e.addEventListener('focus', () => waehle(l.nr, e)); e.addEventListener('click', () => { e.focus({ preventScroll: true }); waehle(l.nr, e); }); e._ok = () => { const t = taten(l).find(t => !t.nein) || taten(l)[0]; if (t) tu(t); }; return e;
}
function links() {
  const eigen = D.land.filter(l => l.mein), rest = D.land.filter(l => !l.mein && l.nr !== D.hier), hier = D.land.filter(l => !l.mein && l.nr === D.hier), r = S.links.querySelector('.rollt'), h = r ? r.scrollTop : 0, a = document.activeElement, id = a && S.links.contains(a) ? a.dataset.id : ''; leer(S.links);
  const teil = (t, L) => L.length ? el('div', { 'data-gruppe': '' }, el('h3', t), L.map(eintrag)) : null, arm = rest.some(l => l.frei && l.p > D.funken); S.links.append(el('div.rollt', teil('Hier vor dir', hier), teil('Euer Land', eigen), teil(arm ? ['Zu verkaufen', el('small', 'matt: dafür fehlen noch Funken')] : 'Zu verkaufen', rest)));
  S.links.querySelector('.rollt').scrollTop = h; const da = id && S.links.querySelector(`[data-id="${id}"]`); if (da) da.focus({ preventScroll: true });
}
function stufe(l, b, i) {
  const vor = i ? l.bau[i - 1].tag : l.mein && !l.stufe ? l.tag : l.mein ? null : l.tag, e = el('div.stufe' + (b.steht ? '.steht' : b.dran ? '.dran' : ''), el('i.nr', b.steht ? zeichen('haken') : i + 1), el('b', b.n), el('p', b.t));
  if (vor) e.append(bringt(l, b.tag, vor)); if (!b.steht) e.append(el('div.braucht', preis(b.p, b.p > D.funken ? 'knapp' : ''), b.braucht.map(q => el('span', { class: b.dran && q.da < q.m ? 'fehlt' : '', title: q.dorf ? 'Aus dem Lager von Lärchenfall' : 'Aus deiner Tasche' }, `${q.n} ${b.dran ? `${zahl(q.da)}/${q.m}` : q.m}`)))); return e;
}
function rechts() {
  const l = D.land.find(q => q.nr === S.nr), a = document.activeElement, id = a && S.rechts.contains(a) ? a.dataset.id : ''; leer(S.rechts); if (!l) return; const T = taten(l);
  S.rechts.append(el('article.grundblatt.papier',
    el('header', zeichen(ART[l.art]), el('div', el('h2', l.n), el('small', `${l.artn}, ${l.mass}`)), el('span.stand' + (l.mein ? '.mein' : ''), l.mein ? 'Gehört euch' : l.frei ? 'Zu verkaufen' : 'Noch nicht zu haben')),
    el('p.line', l.t), el('div.fakten', el('p', zeichen('ziel'), el('span', l.wo, el('small', lage(l)))), l.mein ? el('p', zeichen('hand'), el('span', 'Gekauft von ' + (l.wer === 'Du' ? 'dir' : l.wer), el('small', 'Der Ertrag gehört dem, der die Kiste leert.'))) : l.hueter ? el('p', zeichen(l.frei ? 'haken' : 'schloss'), el('span', l.frei ? `${l.hueter.split(',')[0]} ruht.` : `Erst muss ${l.hueter.split(',')[0]} Ruhe finden.`, el('small', l.frei ? 'Das Land ist frei.' : 'Vorher bleibt hier niemand.'))) : el('p', zeichen('haken'), el('span', 'Frei zu haben', el('small', 'Es braucht nur die Funken.')))),
    el('div.ertrag', el('h3', 'Bringt jeden Tag'), bringt(l, l.tag), l.mein ? el('div.kiste', el('span', 'In der Kiste'), balken('mess').setze(l.voll), el('small', l.bereit ? [l.drin.fu && `${zahl(l.drin.fu)} Funken`, l.drin.roh && `${l.drin.roh} × ${l.roh}`, l.drin.ware && `${l.drin.ware} × ${l.ware}`].filter(Boolean).join(', ') : 'Noch leer. Nach drei Tagen ist sie voll.')) : el('small', 'Sammelt sich drei Tage lang in der Kiste am Tor.')),
    el('div.stufen', l.bau.map((b, i) => stufe(l, b, i))),
    el('footer.kasse', T.map(t => el('div.tat', t.p !== undefined && preis(t.p, t.p > D.funken ? 'knapp' : ''), knopf(t.text, () => tu(t), { art: t.haupt ? 'haupt' : '', aus: !!t.nein, warum: t.nein, id: t.id }), t.nein && el('small', t.nein))), l.mein && l.stufe === 3 && !T.length ? el('small.fertig', 'Hier ist alles gebaut. Vorn rechts ist Platz für eigene Anbauten.') : null)));
  if (id) { const e = S.rechts.querySelector(`[data-id="${CSS.escape(id)}"]`) || S.rechts.querySelector('.knopf'); if (e) e.focus({ preventScroll: true }); }
}

export default {
  id: 'grund', titel: 'Land', buch: true,
  aufbau(w, api) {
    A = api; S = { nr: -1, links: el('div.links'), rechts: el('div.rechts'), beutel: el('div.geldbeutel'), unter: el('p') };
    const b = blatt({ titel: 'Land', fuss: [{ taste: 'ok', text: 'Handeln', tat: () => { const e = S.links.querySelector('.gewaehlt'); if (e && e._ok) e._ok(); } }, { taste: 'zurueck', text: 'Weitergehen', tat: () => A.zu() }] }); b.classList.add('handel', 'grund'); b.querySelector('.titel').append(S.unter); b.querySelector('.kopf').append(S.beutel); b.inhalt.append(S.links, S.rechts); w.append(b);
  },
  neu(d) {
    if (!d) { A.zu(); return; } const erst = !D || S.nr < 0; D = d; if (erst) S.nr = d.hier >= 0 ? d.hier : (d.land.find(l => l.bereit) || d.land.find(l => l.mein) || d.land[0]).nr;
    schreibe(S.unter, d.eigen ? `${d.eigen === 1 ? 'Ein Grundstück gehört' : d.eigen + ' Grundstücke gehören'} euch, zusammen ${zahl(d.tag)} Funken am Tag.` : 'Vierzehn Grundstücke warten auf jemanden, der bleibt.'); leer(S.beutel).append(preis(d.funken)); links(); rechts();
    if (erst) { const e = S.links.querySelector('.gewaehlt'); if (e) { A.fokus(e); e.scrollIntoView({ block: 'center' }); } }
  },
};
