// Tasche: links die Figur im Spielbild, daneben der Anhaenger des gewaehlten Stuecks, rechts Plaetze und Beute.
// Alles, was hier steht, liefert view::bagJson. Ein Druck legt an, ein zweiter Griff sperrt oder zerlegt.
import './zeichen-tasche.js';
import { stil, rahmenWeben, feld, leerfeld, bildfeld, pfeil, wort, zahl, mitVorzeichen, MASSE, satzpunkt, tu, gesamt } from './beutel.js';
import { drehfeld } from './figurfeld.js';
await Promise.all([stil('beutel.css'), rahmenWeben()]);

const ARTEN = [['alles', 'Alles'], ['waffen', 'Waffen'], ['ruestung', 'Rüstung'], ['talismane', 'Talismane'], ['vorrat', 'Vorrat']];
const FOLGE = [['fund', 'Neueste zuerst'], ['wert', 'Stärkste zuerst'], ['selten', 'Seltenste zuerst'], ['stufe', 'Höchste Stufe zuerst'], ['art', 'Nach Art']];
const GRUPPEN = [['trank', 'Tränke'], ['krug', 'Krüge'], ['stoff', 'Rohstoffe'], ['fund', 'Fundstücke']];
const ZEICHEN = { nachteisen: 'eisen', eisen: 'eisen', erz: 'eisen', seide: 'stoff', schattenseide: 'stoff', stoff: 'stoff', stoffrest: 'stoff', faden: 'garn', garn: 'garn', huetergarn: 'garn', lichtkrug: 'krug', glutwasser: 'trank', trank: 'trank' };
const vorratszeichen = s => ZEICHEN[s.id] || ZEICHEN[s.id.split('.')[0]] || (s.id.startsWith('drachen') ? 'drachen' : s.gruppe === 'fund' ? 'stern' : s.gruppe === 'trank' ? 'trank' : s.gruppe === 'krug' ? 'krug' : 'beutel');
const platzgruppe = i => i < 2 ? 'waffen' : i < 6 ? 'ruestung' : 'talismane', PLATZART = ['schwert', 'schwert', 'kopf', 'brust', 'haende', 'beine', 'talisman', 'talisman'];

let api, D, W, gemerkt = { filter: 'alles', folge: 0 };
const Z = () => W.wahl; // was gewaehlt ist: { art: 'stueck' | 'platz' | 'vorrat', id }
const stueck = id => D.stuecke.find(p => p.id === id), getragen = p => p.an >= 0;
const bestes = p => p.mit.reduce((a, b) => b.u > a.u || (b.u === a.u && b.d[b.z] > a.d[a.z]) ? b : a); // von zwei Plaetzen der, an dem es mehr bringt
const passt = p => W.platz >= 0 ? p.mit.some(m => m.platz === W.platz) : gemerkt.filter === 'alles' || platzgruppe(p.mit[0].platz) === gemerkt.filter;
const vergleich = p => W.platz >= 0 ? p.mit.find(m => m.platz === W.platz) || bestes(p) : bestes(p);

function sortiert(l) {
  const f = FOLGE[gemerkt.folge][0], art = Object.keys(D.arten), o = { fund: (a, b) => b.fund - a.fund, wert: (a, b) => b.wert - a.wert, selten: (a, b) => b.selten - a.selten || b.wert - a.wert, stufe: (a, b) => b.stufe - a.stufe || b.selten - a.selten, art: (a, b) => art.indexOf(a.art) - art.indexOf(b.art) || b.wert - a.wert }[f]; return l.sort((a, b) => o(a, b) || b.fund - a.fund);
}

// ------------------------------------------------------------------ Gitter
function plaetzeZeichnen() {
  const { el } = api, e = W.plaetze; e.textContent = '';
  D.plaetze.forEach(([, name], i) => {
    const p = stueck(D.getragen[i]), hand = i < 2 && D.getragen[0] && D.getragen[1] && D.hand === i; const f = p ? feld(p, { id: 'platz' + i, titel: `${name}: ${p.name}` }) : leerfeld(PLATZART[i], name, { id: 'platz' + i }); if (hand) f.append(el('i.inhand', { title: 'In der Hand' }, api.zeichen('hand')));
    f.dataset.platz = i; if (i === 2 || i === 6) f.classList.add('abstand'); if (W.platz === i) f.classList.add('offen'); f.addEventListener('click', () => { if (W.viele) return; api.klang('ui.reiter'); W.platz = W.platz === i ? -1 : i; gitterZeichnen(); kopfZeichnen(); plaetzeZeichnen(); api.fokus(W.plaetze.children[i]); }); e.append(f);
  });
}
function kopfZeichnen() {
  const { el, zeichen } = api; W.platzfilter.textContent = ''; W.reiter.hidden = W.platz >= 0; W.platzfilter.hidden = W.platz < 0;
  if (W.platz >= 0) { const b = el('button.schildchen.f', { type: 'button', 'data-id': 'platzweg' }, el('span', 'Passt hierher: ' + D.plaetze[W.platz][1]), zeichen('kreuz')); b.addEventListener('click', () => platzWeg()); W.platzfilter.append(b); }
  api.schreibe(W.folge.querySelector('span'), FOLGE[gemerkt.folge][1]); W.folge.hidden = W.platz < 0 && gemerkt.filter === 'vorrat'; W.vieleKnopf.hidden = W.folge.hidden || !D.stuecke.some(p => !getragen(p));
  const lose = D.stuecke.length, voll = D.platz[1]; api.schreibe(W.platzzahl, voll ? `${lose} von ${voll} Plätzen` : ''); api.klasse(W.platzzahl, 'voll', voll && lose > voll * .92);
}
function platzWeg() { const i = W.platz; W.platz = -1; api.klang('ui.zurueck'); gitterZeichnen(); kopfZeichnen(); plaetzeZeichnen(); api.fokus(W.plaetze.children[i]); }
function vergleichszeichen(p) { const m = vergleich(p); return m.u || m.d[m.z] ? pfeil(m.u, m.d[m.z] ? zahl(m.d[m.z]) + (m.z === 2 ? ' %' : '') : '') : pfeil(0); }
function gitterZeichnen() {
  const { el } = api, g = W.gitter, von = g.scrollTop; g.textContent = ''; W.leer.hidden = true;
  if (gemerkt.filter === 'vorrat' && W.platz < 0) {
    for (const [gr, name] of GRUPPEN) { const l = D.vorrat.filter(s => s.gruppe === gr); if (!l.length) continue; g.append(el('h3.trenner', name)); for (const s of l) g.append(vorratsfeld(s)); } if (!D.vorrat.length) leer('Noch kein Vorrat. Der Wald ist voll davon.');
  } else {
    const l = sortiert(D.stuecke.filter(p => !getragen(p) && passt(p))); for (const p of l) g.append(beutefeld(p)); if (!l.length) leer(D.stuecke.some(p => !getragen(p)) ? 'Davon hast du nichts dabei.' : D.stuecke.length ? 'Nichts übrig. Alles, was du hast, trägst du.' : 'Noch leer. Was Gegner fallen lassen, landet hier.');
  } g.scrollTop = von; vieleZeichnen();
}
function leer(t) { W.leer.hidden = false; api.schreibe(W.leerText, t); }
function vorratsfeld(s) { const f = feld({ bild: s.id, art: vorratszeichen(s), selten: 0, zahl: s.zahl, name: s.name }, { id: 'v.' + s.id, klassen: '.ware', titel: `${s.name}, ${s.zahl}` }); f.dataset.vorrat = s.id; if (s.voll) f.classList.toggle('voll', s.zahl >= s.voll); return f; }
function beutefeld(p) {
  const f = feld(p, { id: 'p' + p.id, vergleich: vergleichszeichen(p) }); f.dataset.stueck = p.id; if (W.viele && W.viele.has(p.id)) f.classList.add('gewaehlt'); if (W.viele && p.sperre) f.classList.add('fest');
  f.addEventListener('click', () => { if (W.viele) return merken(p); if (api.geraet() === 'finger' && W.zuletzt !== p.id) { W.zuletzt = p.id; return; } anlegen(p); }); return f;
}

// ------------------------------------------------------------------ Handlungen
function anlegen(p, platz) {
  if (p.ab) { api.klang('ui.nein'); api.hinweis(p.grund); const f = W.gitter.querySelector(`[data-stueck="${p.id}"]`); if (f) { f.classList.remove('nein'); void f.offsetWidth; f.classList.add('nein'); } return; }
  const m = platz === undefined ? vergleich(p) : p.mit.find(q => q.platz === platz); if (getragen(p) && p.an === m.platz) return ablegen(p); if (tu(api, 'anlegen', p.id, m.platz)) { api.klang('ui.ok'); W.blitz = m.platz; }
}
function ablegen(p) { if (tu(api, 'ablegen', p.an)) api.klang('ui.zurueck'); }
function sperren(p) { if (tu(api, 'sperren', p.id, p.sperre ? 0 : 1)) api.klang('ui.schalter'); }
const gewinn = l => { const n = new Map(); for (const p of l) for (const [id, name, k] of p.erlag || []) { const e = n.get(id) || { name, k: 0 }; e.k += k; n.set(id, e); } return [...n.values()]; };
const aufzaehlung = l => l.map(e => zahl(e.k) + ' ' + e.name).join(', ').replace(/, ([^,]*)$/, ' und $1');
async function zerlegen(l) {
  l = l.filter(p => !p.sperre && !getragen(p)); if (!l.length) return; const teuer = l.filter(p => p.selten >= 3).length, eins = l.length === 1;
  if (!eins || teuer) { const ja = await api.frage({ titel: eins ? `${l[0].name} zerlegen?` : `${l.length} Stücke zerlegen?`, text: `Du bekommst ${aufzaehlung(gewinn(l))}.` + (teuer && !eins ? (teuer === 1 ? ' Ein kostbares Stück ist dabei.' : ` ${teuer} kostbare Stücke sind dabei.`) : '') + ' Zurück geht es nicht.', ja: 'Zerlegen', nein: 'Behalten', gefahr: true }); if (!ja) return; }
  if (tu(api, 'zerlegen', ...l.map(p => p.id))) { api.hinweis(`${aufzaehlung(gewinn(l))} gewonnen.`); vieleEnde(); }
}
function vieleAn() { W.viele = new Set(); W.platz = -1; if (gemerkt.filter === 'vorrat') { gemerkt.filter = 'alles'; W.reiter.waehle('alles'); } api.klang('ui.reiter'); kopfZeichnen(); plaetzeZeichnen(); gitterZeichnen(); const f = W.gitter.querySelector('[data-stueck]'); if (f) api.fokus(f); }
function vieleEnde() { if (!W.viele) return false; W.viele = null; gitterZeichnen(); kopfZeichnen(); const f = W.gitter.querySelector('[data-stueck]'); if (f && !W.gitter.contains(document.activeElement)) api.fokus(f); return true; }
function merken(p, an) { if (p.sperre) { if (an === undefined) { api.klang('ui.nein'); api.hinweis('Gesperrt. Zuerst das Schloss lösen.'); } return; } const m = W.viele; if (an === undefined) an = !m.has(p.id); an ? m.add(p.id) : m.delete(p.id); const f = W.gitter.querySelector(`[data-stueck="${p.id}"]`); if (f) f.classList.toggle('gewaehlt', an); api.klang('ui.waehlen'); vieleZeichnen(); }
const AUSWAHL = [['Schlichte', p => p.selten === 0], ['Solide', p => p.selten <= 1], ['Alles Schwächere', p => p.mit.every(m => m.u < 0) && !p.ab && p.selten < 4]];
function vieleZeichnen() {
  const v = W.viele; W.leiste.hidden = !v; api.klasse(W.wurzel, 'viele', !!v); if (!v) return; const l = [...v].map(stueck).filter(Boolean), g = gewinn(l); api.schreibe(W.vieleText, l.length ? `${l.length === 1 ? 'Ein Stück' : l.length + ' Stücke'}: ${aufzaehlung(g)}` : 'Wähle, was du nicht mehr brauchst.'); api.sperre(W.vieleTat, !l.length, 'Noch nichts gewählt.');
}

// ------------------------------------------------------------------ Anhaenger
function anhaenger() {
  const { el, zeichen, knopf } = api, a = W.anhaenger, w = Z(); let p = null, s = null, platz = -1; if (w) { if (w.art === 'stueck') p = stueck(w.id); else if (w.art === 'platz') { platz = w.id; p = stueck(D.getragen[platz]); } else s = D.vorrat.find(q => q.id === w.id); }
  W.masse.schau(p && !getragen(p) ? vergleich(p).d : null); a.textContent = ''; a.className = 'anhaenger' + (p ? ' s' + p.selten : s ? ' s0' : ' ohne'); if (!p && !s) { if (platz >= 0) { a.className = 'anhaenger s0'; a.append(el('div.zettelkopf', el('span.bildrahmen.s0', bildfeld('', PLATZART[platz]), el('i.rahmen')), el('div', el('h2', D.plaetze[platz][1]), el('p.art', 'Noch frei'))), el('div.zettelleib.rollt', el('p', D.stuecke.some(q => q.mit.some(m => m.platz === platz)) ? 'Wähle rechts etwas aus, das hierher passt.' : 'Du hast noch nichts, das hierher passt.'))); } return; }
  if (s) { a.append(el('div.zettelkopf', el('span.bildrahmen.s0', bildfeld(s.id, vorratszeichen(s)), el('i.rahmen')), el('div', el('h2', s.name), el('p.art', s.voll ? `${zahl(s.zahl)} von ${s.voll}` : `${zahl(s.zahl)} dabei`))), el('div.zettelleib.rollt', el('p', s.text))); return; }
  const art = D.arten[p.art], leib = el('div.zettelleib.rollt'), an = getragen(p);
  a.append(el('div.zettelkopf', el('span.bildrahmen.s' + p.selten, bildfeld(p.bild, p.art), el('i.rahmen'), p.selten === 5 && el('i.schimmer')), el('div', el('h2', p.name, p.plus ? el('span.plus', ' +' + p.plus) : null), el('p.seltenheit', D.seltenheiten[p.selten]), el('p.art', art[0] + ', Stufe ' + p.stufe, p.element && el('span.element.' + p.element, zeichen(p.element))))), leib);
  if (p.ab) leib.append(el('p.zustark', zeichen('schloss'), el('span', p.grund)));
  if (!an) for (const m of W.platz >= 0 ? [vergleich(p)] : p.mit) { const alt = stueck(D.getragen[m.platz]); leib.append(el('div.vergleich.' + (m.u > 0 ? 'auf' : m.u < 0 ? 'ab' : 'eben'), el('div.urteil', zeichen(m.u > 0 ? 'staerker' : m.u < 0 ? 'schwaecher' : 'minus'), el('span', wort(m.u), el('small', alt ? 'als ' + alt.name : 'als ' + (m.platz < 2 ? 'leere Hände' : 'nichts')))), el('div.zahlen', m.d.map((d, i) => d ? el('span.' + (d > 0 ? 'auf' : 'ab'), zeichen(MASSE[i][1]), el('b', mitVorzeichen(d) + MASSE[i][2]), el('small', MASSE[i][0])) : null)), (m.dazu || []).map(t => el('p.dazu', zeichen('plus'), el('span', t))), (m.weg || []).map(t => el('p.wegfall', zeichen('minus'), el('span', t))))); }
  if (p.eig) leib.append(el('ul.eigenschaften', p.eig.map(t => el('li', satzpunkt(t))))); if (art[4]) leib.append(el('p.artwort', art[4]));
  if (p.satz && D.saetze[p.satz]) { const S = D.saetze[p.satz]; leib.append(el('div.satz', el('h3', S.name, el('span.flicken', { 'aria-label': `${S.hat} von ${S.teile} Teilen` }, Array.from({ length: S.teile }, (_, i) => el('i' + (i < S.hat ? '.da' : ''))))), S.wirkung.map(([n, t, da]) => el('p' + (da ? '.da' : ''), el('b', n + ' Teile'), el('span', t))))); }
  if (p.von) leib.append(el('p.herkunft', p.von));
  const taten = el('div.taten', { 'data-gruppe': '' }); if (an) { taten.append(knopf('Ablegen', () => ablegen(p), { klang: '', id: 't.ab' })); if (p.an < 2 && D.getragen[0] && D.getragen[1] && D.hand !== p.an) taten.append(knopf('In die Hand', () => tu(api, 'hand', p.an), { art: 'haupt', id: 't.hand', zeichen: 'hand' })); }
  else if (p.mit.length > 1 && W.platz < 0) p.mit.forEach(m => taten.append(knopf(m.platz < 2 ? (m.platz ? 'Zweite Hand' : 'Erste Hand') : (m.platz === 6 ? 'Erster Platz' : 'Zweiter Platz'), () => anlegen(p, m.platz), { klang: '', id: 't.an' + m.platz, art: m === bestes(p) && !p.ab ? 'haupt' : '', aus: !!p.ab, warum: p.grund })));
  else taten.append(knopf('Anlegen', () => anlegen(p), { klang: '', id: 't.an', art: 'haupt', aus: !!p.ab, warum: p.grund }));
  const klein = (z, t, tat, id, o = {}) => { const b = el('button.kleinknopf.f', { type: 'button', 'data-id': id, 'aria-label': t, title: t }, zeichen(z), el('span', t)); api.sperre(b, !!o.aus, o.warum); b.addEventListener('click', () => b.getAttribute('aria-disabled') === 'true' ? (api.klang('ui.nein'), api.hinweis(o.warum)) : tat()); return b; };
  taten.append(el('span.kleinkram', klein(p.sperre ? 'schloss' : 'schlossauf', p.sperre ? 'Entsperren' : 'Sperren', () => sperren(p), 't.riegel'), !an && klein('zerlegt', 'Zerlegen', () => zerlegen([p]), 't.weg', { aus: p.sperre, warum: 'Gesperrt. Zuerst das Schloss lösen.' }))); a.append(taten);
}
function waehle(w) { const v = W.wahl; if (v && w && v.art === w.art && v.id === w.id) return; W.wahl = w; if (!w || w.art !== 'stueck') W.zuletzt = 0; anhaenger(); W.figur.blick(w && w.art === 'platz' ? w.id : -1); const p = w && w.art === 'stueck' && stueck(w.id); if (p && p.neu && !W.gesehen.has(p.id)) { W.gesehen.add(p.id); const f = W.gitter.querySelector(`[data-stueck="${p.id}"] .band`); if (f) f.classList.add('gesehen'); } }

export default {
  id: 'tasche', titel: 'Tasche', buch: true, licht: true,
  aufbau(wurzel, a) {
    api = a; const { el, zeichen, knopf, reiter, fuss } = a; W = { wurzel, wahl: null, platz: -1, viele: null, gesehen: new Set(), zuletzt: 0, blitz: -1 }; wurzel.classList.add('beutel');
    W.figur = drehfeld(a, { rechts: () => W.anhaenger.getBoundingClientRect().left }); W.masse = gesamt(a); W.wer = el('div.wer', el('h1'), el('p'), el('div.stufenfaden', el('i'))); W.anhaenger = el('aside.anhaenger.ohne', { 'data-gruppe': '' }); W.plaetze = el('div.plaetze', { 'data-gruppe': '' }); W.gitter = el('div.gitterfeld.rollt', { 'data-gruppe': '' });
    W.reiter = reiter(ARTEN.map(([id, name]) => ({ id, name })), gemerkt.filter, id => { gemerkt.filter = id; W.gitter.scrollTop = 0; gitterZeichnen(); kopfZeichnen(); const f = W.gitter.querySelector('.f'); if (f) a.fokus(f); }, { innen: true }); W.platzfilter = el('div.platzfilter', { hidden: true }); W.platzzahl = el('span.platzzahl'); W.leerText = el('p'); W.leer = el('div.leerstelle', { hidden: true }, zeichen('beutel'), W.leerText);
    W.folge = el('button.kleinknopf.f', { type: 'button', 'data-id': 'folge' }, zeichen('sortieren'), el('span')); W.folge.addEventListener('click', () => { gemerkt.folge = (gemerkt.folge + 1) % FOLGE.length; a.klang('ui.regler'); W.gitter.scrollTop = 0; gitterZeichnen(); kopfZeichnen(); });
    W.vieleKnopf = el('button.kleinknopf.f', { type: 'button', 'data-id': 'viele' }, zeichen('zerlegt'), el('span', 'Mehrere zerlegen')); W.vieleKnopf.addEventListener('click', vieleAn);
    W.vieleText = el('p'); W.vieleTat = knopf('Zerlegen', () => zerlegen([...W.viele].map(stueck).filter(Boolean)), { art: 'gefahr', id: 'viele.tat', klang: '' });
    W.leiste = el('div.vieleleiste', { hidden: true, 'data-gruppe': '' }, W.vieleText, el('div.auswahl', AUSWAHL.map(([n, f], i) => { const b = el('button.schildchen.f', { type: 'button', 'data-id': 'aus' + i }, n); b.addEventListener('click', () => { const l = D.stuecke.filter(p => !getragen(p) && !p.sperre && !p.neu && passt(p) && f(p)); if (!l.length) { a.klang('ui.nein'); return a.hinweis('Davon ist nichts da.'); } for (const p of l) { W.viele.add(p.id); const q = W.gitter.querySelector(`[data-stueck="${p.id}"]`); if (q) q.classList.add('gewaehlt'); } a.klang('ui.schalter'); vieleZeichnen(); }); return b; }), el('span.luecke'), knopf('Fertig', () => vieleEnde(), { art: 'leise', id: 'viele.ende' }), W.vieleTat));
    wurzel.append(W.figur.element, el('div.figurfuss', W.wer, W.masse), W.anhaenger, el('section.tuchbahn', W.plaetze, el('div.filterzeile', W.reiter, W.platzfilter, W.platzzahl), el('div.ordnung', W.folge, W.vieleKnopf), el('div.gitterrahmen', W.gitter, W.leer), W.leiste, fuss([{ taste: 'ok', text: 'Anlegen' }, { taste: 'eins', text: 'Sperren', tat: () => W.eins() }, { taste: 'zwei', text: 'Zerlegen', tat: () => W.zwei() }, { taste: 'zurueck', text: 'Zurück', tat: () => a.taste ? a.zu() : a.zu() }])));
    W.eins = () => { const w = Z(), p = w && (w.art === 'stueck' ? stueck(w.id) : w.art === 'platz' && stueck(D.getragen[w.id])); if (p) sperren(p); }; W.zwei = () => { if (W.viele) return zerlegen([...W.viele].map(stueck).filter(Boolean)); const w = Z(), p = w && w.art === 'stueck' && stueck(w.id); if (!p) return; if (p.sperre) { a.klang('ui.nein'); return a.hinweis('Gesperrt. Zuerst das Schloss lösen.'); } zerlegen([p]); };
    wurzel.addEventListener('focusin', e => { const f = e.target.closest('.stueck'); if (!f) return; waehle(f.dataset.stueck ? { art: 'stueck', id: +f.dataset.stueck } : f.dataset.vorrat ? { art: 'vorrat', id: f.dataset.vorrat } : { art: 'platz', id: +f.dataset.platz }); });
  },
  neu(d) {
    if (!d || !d.stuecke) return; const erstes = !D || !W.daten; D = d; W.daten = true; if (W.viele) for (const id of [...W.viele]) if (!stueck(id)) W.viele.delete(id);
    api.schreibe(W.wer.querySelector('h1'), d.name); api.schreibe(W.wer.querySelector('p'), (d.stufe ? 'Stufe ' + d.stufe : '') + (d.funken ? (d.stufe ? ', ' : '') + zahl(d.funken) + ' Funken' : '')); const f = W.wer.querySelector('.stufenfaden'); f.hidden = !d.stufe; api.mass(f, '--k', d.ep);
    W.masse.setze(d.jetzt[d.hand], d.warum); plaetzeZeichnen(); gitterZeichnen(); kopfZeichnen(); if (W.wahl && W.wahl.art === 'stueck' && (!stueck(W.wahl.id) || getragen(stueck(W.wahl.id)))) { const p = stueck(W.wahl.id); W.wahl = p ? { art: 'platz', id: p.an } : null; } anhaenger();
    if (W.blitz >= 0) { const q = W.plaetze.children[W.blitz]; if (q) q.classList.add('frisch'); W.blitz = -1; } if (erstes) { const e = W.gitter.querySelector('.stueck') || W.plaetze.querySelector('.stueck'); if (e) e.dataset.zuerst = ''; }
  },
  taste(name) {
    if (name === 'zurueck') { if (W.masse.zu()) return true; if (vieleEnde()) { api.klang('ui.zurueck'); return true; } if (W.platz >= 0) { platzWeg(); return true; } return false; }
    if (name === 'eins') { W.eins(); return true; } if (name === 'zwei') { W.zwei(); return true; } return false;
  },
  takt(dt) { W.figur.takt(dt); },
  zu() { W.figur.zu(); if (W.gesehen.size) api.auftrag('gesehen ' + [...W.gesehen].join(' ')); D = null; },
};
