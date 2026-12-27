// Tasche: links die acht Plaetze am Koerper, in der Mitte die Beute, rechts das gewaehlte Stueck mit Vergleich und Handlung. Daten: Private/ViewTasche.cpp, hier wird nichts nachgerechnet.
// Maus: Zeigen schaut an, ein Klick haelt fest, Doppelklick legt an. Finger: Tippen waehlt, gehandelt wird am Knopf. Eingabe und Controller handeln gleich.
import { el, blatt, karte, zeile, knopf, etikett, zeichen, reiter, leer, schreibe, klasse, SELTEN } from './bausteine.js';
import { stil } from './stil.js';
import { zahl, STOFF, bildVon, preis, kosten, merkmale } from './stuecke.js';

const FACH = [['alle', 'Alles', 'tasche'], ['waffen', 'Waffen', 'schwert'], ['ruestung', 'Rüstung', 'brust'], ['talismane', 'Talismane', 'talisman'], ['stoffe', 'Rohstoffe', 'eisen']];
const FOLGE = [['Neueste zuerst', (a, b) => b.nr - a.nr], ['Stärkste zuerst', (a, b) => b.w - a.w], ['Seltenste zuerst', (a, b) => b.r - a.r || b.w - a.w]];
const PLATZ = ['schwert', 'schwert', 'kopf', 'brust', 'haende', 'beine', 'talisman', 'talisman'], SCHLUESSEL = i => D.plaetze[i].s;
let D, A, S, gemerkt = { fach: 'alle', folge: 0 };

const stueck = nr => D.stuecke.find(q => q.nr === nr), pfeil = u => zeichen(u > 0 ? 'staerker' : u < 0 ? 'schwaecher' : 'minus'), art = u => u > 0 ? '.besser' : u < 0 ? '.schlechter' : '.gleich';
const tu = (t, klang = 'ui.ok') => { A.auftrag(t); A.klang(klang); }, nein = t => { A.klang('ui.nein'); A.hinweis(t); };
// Wohin ein Stueck von selbst kommt: auf den gewaehlten Platz, sonst auf einen leeren, sonst in die Hand oder dorthin, wo es am meisten bringt
function wohin(q) { const K = q.kann || []; return K.find(k => k.i === S.platz) || K.find(k => !k.statt) || (q.g === 'waffen' ? K.find(k => k.i === D.hand) : [...K].sort((a, b) => b.u - a.u || b.um - a.um)[0]) || K[0]; }
const sichtbar = () => D.stuecke.filter(q => q.platz === undefined && (S.platz >= 0 ? q.kann.some(k => k.i === S.platz) : gemerkt.fach === 'alle' || q.g === gemerkt.fach)).sort((a, b) => FOLGE[gemerkt.folge][1](a, b) || b.nr - a.nr);

// ---------------------------------------------------------------- Handlungen
function anlegen(q, i) { if (q.schwer) return nein(`«${q.n}» ist dir noch zu schwer. ${q.schwer}`); const k = i === undefined ? wohin(q) : { i }; S.frisch = k.i; tu(`tasche.anlegen.${SCHLUESSEL(k.i)} ${q.nr}`, 'ui.moment'); }
function ablegen(q) { if (q.bleibt) return nein(q.bleibt); tu(`tasche.ablegen.${SCHLUESSEL(q.platz)} 0`, 'ui.zurueck'); }
const sperren = q => tu('tasche.sperren ' + q.nr, 'ui.schalter');
async function zerlegen(q) {
  if (q.zu) return nein('Dieses Stück ist gesperrt. Zuerst das Schloss lösen.'); if (q.platz !== undefined) return nein('Was du trägst, zerlegst du nicht.');
  if (q.r >= 2 || q.plus) if (!await A.frage({ titel: `«${q.n}» zerlegen?`, text: `${SELTEN[q.r]}, Stufe ${q.st}. Du bekommst ${zahl(q.erloes.p)} Funken und ${q.erloes.m} × ${q.erloes.stoff}. Zurück geht es nicht.`, ja: 'Zerlegen', nein: 'Behalten', gefahr: true })) return;
  tu('tasche.zerlegen ' + q.nr);
}
async function ausmisten() {
  const L = D.schwach.map(stueck).filter(Boolean); if (!L.length) return; const f = L.reduce((n, q) => n + q.erloes.p, 0);
  if (await A.frage({ titel: L.length === 1 ? 'Ein schwächeres Stück zerlegen?' : `${L.length} schwächere Stücke zerlegen?`, text: `Schlichtes und Solides, das weniger taugt als das, was du trägst. Du bekommst ${zahl(f)} Funken und Rohstoffe. Seltenes und Gesperrtes bleibt.`, ja: 'Zerlegen', nein: 'Behalten', gefahr: true })) { for (const q of L) A.auftrag('tasche.zerlegen ' + q.nr); A.klang('ui.ok'); }
}

// ---------------------------------------------------------------- Waehlen
function waehle(id, e) { if (S.wahl === id) return; S.wahl = id; zeigeWahl(); rechts(); }
function zeigeWahl() { for (const k of S.wurzel.querySelectorAll('.gewaehlt')) k.classList.remove('gewaehlt'); const e = S.wurzel.querySelector(`[data-id="${S.wahl}"]`); for (const k of S.wurzel.querySelectorAll('[data-zuerst]')) delete k.dataset.zuerst; if (e) { e.classList.add('gewaehlt'); e.dataset.zuerst = ''; } }
function ding(e, id, tat) { e.addEventListener('focus', () => { if (S.zeiger && S.fest && S.fest !== id) return; waehle(id, e); }); e.addEventListener('click', () => { S.fest = id; e.focus({ preventScroll: true }); waehle(id, e); }); e._ok = tat; return e; }

// ---------------------------------------------------------------- Links: Plaetze und die beiden Zahlen
function links() {
  leer(S.plaetze).append(...D.plaetze.map((p, i) => {
    const q = p.nr && stueck(p.nr), id = 'p' + i, filter = () => { S.platz = S.platz === i ? -1 : i; if (S.platz >= 0 && gemerkt.fach === 'stoffe') { gemerkt.fach = 'alle'; S.reiter.waehle('alle'); } A.klang('ui.reiter'); male(); };
    const e = ding(q ? karte({ id, zeichen: bildVon(q), selten: q.r, stufe: q.st, plus: q.plus, name: `${p.n}: ${q.n}`, sperre: q.zu }, filter) : karte({ id, zeichen: PLATZ[i], name: p.n + ', leer' }, filter), id, filter);
    if (!q) e.classList.add('frei'); if (S.platz === i) e.classList.add('offen'); if (S.frisch === i) e.classList.add('frisch'); return el('div.platz' + (i < 2 && q && D.hand === i ? '.vorn' : ''), e, el('small', i < 2 && q ? (D.hand === i ? 'In der Hand' : 'Am Gürtel') : p.n));
  })); S.frisch = -1; schreibe(S.angriff, zahl(D.a)); schreibe(S.abwehr, zahl(D.w));
}

// ---------------------------------------------------------------- Mitte: die Beute
function mitte() {
  const h = S.gitter.scrollTop, L = gemerkt.fach === 'stoffe' && S.platz < 0 ? null : sichtbar(); leer(S.gitter);
  if (!L) { S.gitter.append(D.stoffe.length ? el('div.vorrat', { 'data-gruppe': '' }, D.stoffe.map(m => zeile(m.n, () => {}, { id: 's' + m.id, zeichen: STOFF[m.id] || 'stern', unter: m.id === 'rest' ? 'Vom Hüter. Ab +7 braucht das Härten davon.' : 'Damit härtest du, was du trägst.', wert: '× ' + zahl(m.m), klang: '' }))) : ruhig('Noch keine Rohstoffe. Gegner lassen sie fallen, und beim Zerlegen bleiben welche übrig.')); }
  else if (!L.length) S.gitter.append(ruhig(S.platz >= 0 ? 'Nichts in der Tasche passt auf diesen Platz.' : gemerkt.fach === 'alle' ? 'Die Tasche ist leer. Was Gegner fallen lassen, landet hier.' : 'Davon hast du nichts übrig.'));
  else S.gitter.append(el('div.gitter', { 'data-gruppe': '' }, L.map(q => { const k = wohin(q), e = ding(karte({ id: 'n' + q.nr, zeichen: bildVon(q), selten: q.r, stufe: q.st, plus: q.plus, name: q.n, pfeil: k.u, schwer: !!q.schwer, sperre: q.zu }, () => {}, {}), 'n' + q.nr, () => anlegen(q)); if (q.schwer) e.classList.add('zuschwer'); e.addEventListener('dblclick', () => { if (S.zeiger) anlegen(q); }); return e; })));
  S.gitter.scrollTop = h; schreibe(S.filter.querySelector('span'), S.platz >= 0 ? 'Passt auf: ' + D.plaetze[S.platz].n : FOLGE[gemerkt.folge][0]); klasse(S.filter, 'an', S.platz >= 0); S.filter.hidden = !L; S.misten.hidden = !L || S.platz >= 0 || !D.schwach.length; schreibe(S.misten.querySelector('span'), `Schwächere zerlegen (${D.schwach.length})`);
}
const ruhig = t => el('p.ruhig-text', t);

// ---------------------------------------------------------------- Rechts: der Anhaenger
const mass = (z, name, d) => el('span.mass' + art(d), zeichen(z), el('span', name), el('b', d ? (d > 0 ? '+' : '−') + zahl(Math.abs(d)) : 'gleich'), d ? pfeil(d) : null);
function vergleich(q, k) { return el('div.vergleich' + art(k.u), el('p', pfeil(k.u), el('b', !k.statt ? 'Dieser Platz ist noch leer' : k.u > 0 ? 'Besser' : k.u < 0 ? 'Schwächer' : 'Gleich gut'), k.statt && el('span', `als «${k.statt}»`)), el('div.masse', mass('schwert', 'Angriff', k.a), mass('schild', 'Abwehr', k.w), k.e.map(e => el('span.mass' + art(e.g ? 1 : -1), zeichen('stern'), el('span', e.n), el('b', e.w), pfeil(e.g ? 1 : -1))))); }
const haerten = q => { const w = q.haerten, e = zeile((q.plus || 0) >= 10 ? 'Vollendet' : `Härten auf +${(q.plus || 0) + 1}`, () => tu('tasche.verstaerken ' + q.nr, 'ui.moment'), { id: 't.plus', zeichen: 'staerker', unter: w.nein || 'Vier Prozent mehr Kampfwert, bei jedem Mal.', wert: '', aus: !!w.nein, warum: w.nein, klang: '' }); if ((q.plus || 0) < 10) e.append(kosten(w)); return e; };
const WO = { waffen: ['In die erste Hand', 'In die zweite Hand'], talismane: ['Auf den ersten Platz', 'Auf den zweiten Platz'] };
function anhaenger(q) {
  const an = q.platz !== undefined, K = an ? [] : S.platz >= 0 ? [wohin(q)] : q.kann, erste = !an && wohin(q), T = [];
  if (an) { if (q.platz < 2 && q.platz !== D.hand) T.push(knopf('In die Hand nehmen', () => tu('tasche.hand 0'), { art: 'haupt', id: 't.hand', klang: '' })); T.push(knopf('Ablegen', () => ablegen(q), { id: 't.ab', klang: '', aus: !!q.bleibt, warum: q.bleibt })); }
  else if (K.length > 1) for (const k of [...K].sort((a, b) => (b === erste) - (a === erste))) T.push(knopf(WO[q.g][k.i % 2], () => anlegen(q, k.i), { art: k === erste ? 'haupt' : '', id: 't.an' + (k === erste ? '' : k.i), klang: '', aus: !!q.schwer, warum: q.schwer })); else T.push(knopf('Anlegen', () => anlegen(q), { art: 'haupt', id: 't.an', klang: '', aus: !!q.schwer, warum: q.schwer }));
  const Z = [el('div.kampfwert', el('b', zahl(q.w)), el('small', 'Kampfwert'), an ? el('span', q.platz < 2 ? (q.platz === D.hand ? 'Hältst du in der Hand.' : 'Steckt am Gürtel.') : 'Trägst du am Leib.') : null)]; if (q.schwer) Z.push(el('p.warn', zeichen('schloss'), el('span', `${q.schwer} Du bist Stufe ${D.st}.`))); if (K.length) Z.push(el('div.vergleiche' + (K.length > 1 ? '.zwei' : ''), K.map(k => vergleich(q, k)))); Z.push(...merkmale(q));
  return [etikett({ selten: q.r, zeichen: bildVon(q), name: q.n, art: `${SELTEN[q.r]}, Stufe ${q.st}`, zeilen: Z, fuss: el('div.taten', { 'data-gruppe': '' }, T) }), el('div.werk.papier', { 'data-gruppe': '' }, haerten(q),
    zeile(q.zu ? 'Schloss lösen' : 'Sperren', () => sperren(q), { id: 't.zu', zeichen: q.zu ? 'schloss' : 'schlossauf', unter: q.zu ? 'So kann man es wieder zerlegen und verkaufen.' : 'Dann geht es nicht aus Versehen verloren.', klang: '' }), !an && el('div', zeile('Zerlegen', () => zerlegen(q), { id: 't.weg', zeichen: 'zerlegt', unter: q.zu ? 'Gesperrt.' : `Gibt ${zahl(q.erloes.p)} Funken und ${q.erloes.m} × ${q.erloes.stoff}.`, klang: '', aus: q.zu, warum: 'Dieses Stück ist gesperrt. Zuerst das Schloss lösen.' })))];
}
function gewaehlt() { const n = +S.wahl.slice(1); return S.wahl[0] === 'p' ? stueck(D.plaetze[n].nr) : S.wahl[0] === 'n' ? stueck(n) : null; }
function rechts() {
  const a = document.activeElement, id = a && S.rechts.contains(a) ? a.dataset.id : '', q = S.wahl && gewaehlt(), selbst = S.gezeigt === S.wahl, h = selbst ? S.rechts.scrollTop : 0; S.gezeigt = S.wahl; leer(S.rechts);
  if (q) S.rechts.append(...anhaenger(q)); else if (S.wahl[0] === 'p') { const p = D.plaetze[+S.wahl.slice(1)], n = D.stuecke.filter(q => q.kann && q.kann.some(k => SCHLUESSEL(k.i) === p.s)).length; S.rechts.append(etikett({ zeichen: PLATZ[+S.wahl.slice(1)], name: p.n, art: 'Noch frei', zeilen: [n ? `${n === 1 ? 'Ein Stück' : n + ' Stücke'} in deiner Tasche ${n === 1 ? 'passt' : 'passen'} hierher.` : 'Du hast noch nichts, das hierher passt.'] })); }
  S.rechts.scrollTop = h; if (id) { const e = S.rechts.querySelector(`[data-id="${CSS.escape(id)}"]`) || S.rechts.querySelector('.f'); if (e) e.focus({ preventScroll: true }); }
}

// ---------------------------------------------------------------- Seite
function male() {
  const a = document.activeElement, id = a && S.wurzel.contains(a) && !S.rechts.contains(a) ? a.dataset.id : '', alt = S.reihe || [], wo = alt.indexOf(S.wahl); links(); mitte(); S.reihe = [...S.gitter.querySelectorAll('.karte')].map(e => e.dataset.id);
  if (S.wahl[0] === 'n' && !S.reihe.includes(S.wahl)) { const q = stueck(+S.wahl.slice(1)); /* angelegt: die Maus bleibt beim Stueck, sonst geht es mit dem naechsten in der Reihe weiter */ S.wahl = q && q.platz !== undefined && (!id || S.zeiger) ? 'p' + q.platz : S.reihe[Math.min(Math.max(0, wo), S.reihe.length - 1)] || 'p' + (q && q.platz !== undefined ? q.platz : D.hand); S.fest = S.fest && S.wahl; }
  if (!S.wahl) S.wahl = S.reihe[0] || 'p' + D.hand; zeigeWahl(); rechts(); if (id) { const e = S.wurzel.querySelector(`[data-id="${CSS.escape(id)}"]`) || S.wurzel.querySelector(`[data-id="${S.wahl}"]`); if (e) e.focus({ preventScroll: true }); }
}
export default {
  id: 'tasche', titel: 'Tasche', buch: true,
  aufbau(w, api) {
    A = api; stil('laden.css'); stil('tasche.css'); D = null; S = { wurzel: w, wahl: '', platz: -1, frisch: -1, fest: '', zeiger: false, plaetze: el('div.plaetze', { 'data-gruppe': '' }), angriff: el('b'), abwehr: el('b'), gitter: el('div.rollt.beute'), rechts: el('div.rechts'), beutel: el('div.geldbeutel'), unter: el('p') };
    S.reiter = reiter(FACH.map(([id, name, z]) => ({ id, name, zeichen: z })), gemerkt.fach, id => { gemerkt.fach = id; S.platz = -1; S.wahl = ''; S.fest = ''; S.gitter.scrollTop = 0; male(); const e = S.gitter.querySelector('.f'); if (e && !S.zeiger) A.fokus(e); }, { innen: true });
    S.filter = knopf('', () => { if (S.platz >= 0) S.platz = -1; else gemerkt.folge = (gemerkt.folge + 1) % FOLGE.length; S.gitter.scrollTop = 0; male(); }, { art: 'leise', id: 'folge', zeichen: 'sortieren', klang: 'ui.regler' }); S.filter.append(el('span')); S.misten = knopf('', ausmisten, { art: 'leise', id: 'misten', zeichen: 'zerlegt' }); S.misten.append(el('span'));
    const mit = f => () => { const q = S.wahl && gewaehlt(); if (q) f(q); }, b = blatt({ titel: 'Tasche', reiter: S.reiter, fuss: [{ taste: 'ok', text: 'Anlegen', tat: mit(q => q.platz === undefined ? anlegen(q) : nein('Das trägst du schon.')) }, { taste: 'eins', text: 'Sperren', tat: mit(sperren) }, { taste: 'zwei', text: 'Zerlegen', tat: mit(zerlegen) }, { taste: 'zurueck', text: 'Zurück', tat: () => A.zu() }] }); b.classList.add('handel', 'tasche'); b.querySelector('.titel').append(S.unter); b.querySelector('.titel').after(S.beutel);
    b.inhalt.append(el('div.links', el('div.zahlen', el('p', zeichen('schwert'), el('span', 'Angriff'), S.angriff), el('p', zeichen('schild'), el('span', 'Abwehr'), S.abwehr)), S.plaetze), el('div.mitte2', el('div.ordnung', S.filter, S.misten), S.gitter), S.rechts); w.append(b);
    w.addEventListener('pointermove', e => { if (e.pointerType !== 'touch' && Math.abs(e.movementX) + Math.abs(e.movementY) > 0) S.zeiger = true; }, { capture: true, passive: true });
  },
  neu(d) {
    if (!d) { A.zu(); return; } const erst = !D; D = d; const [n, voll] = d.platz; schreibe(S.unter, `Stufe ${d.st}, ${n} von ${voll} Plätzen belegt${n >= voll ? '. Was du jetzt noch findest, wird zu Funken' : ''}.`); klasse(S.unter, 'voll', n >= voll * .92); leer(S.beutel).append(preis(d.funken)); male();
    if (erst) { const e = S.wurzel.querySelector(`[data-id="${S.wahl}"]`); if (e) A.fokus(e); }
  },
  taste(name) { S.zeiger = false; S.fest = ''; if (name === 'zurueck' && S.platz >= 0) { const i = S.platz; S.platz = -1; A.klang('ui.zurueck'); male(); const e = S.plaetze.querySelector(`[data-id="p${i}"]`); if (e) A.fokus(e); return true; } return false; },
};
