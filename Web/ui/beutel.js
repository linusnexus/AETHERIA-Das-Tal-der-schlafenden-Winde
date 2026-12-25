// Gemeinsames fuer Tasche, Werte, Fertigkeiten, Sammlung und Schnellwahl: Webrahmen je Seltenheit, Felder fuer Gegenstaende, Pfeile, Zahlen, Auftraege.
// Zahlen, Pfeile und Gruende kommen fertig aus dem Kern (Public/Aether/ViewBag.h). Hier wird nichts nachgerechnet.
import { el, zeichen, klasse, SELTEN } from './bausteine.js';
import { webmuster, adresse, KANTENFARBEN } from './gewebe.js';
import { gegenstand } from './bilder.js';

const geladen = new Map();
export function stil(datei) { // Stilblatt der Seite, bevor sie zum ersten Mal erscheint
  const url = new URL(datei, import.meta.url).href; if (!geladen.has(url)) geladen.set(url, new Promise(ja => { const l = document.createElement('link'); l.rel = 'stylesheet'; l.href = url; l.onload = l.onerror = ja; document.head.append(l); })); return geladen.get(url);
}

// ------------------------------------------------------------------ Webrahmen: je Seltenheit ein Faden mehr und ein reicheres Muster, die Ecken verstaerkt
const STICH = [
  (s, d) => d ? (s % 3 ? 'a' : 'b') : '.',
  (s, d) => d === 1 ? (s % 2 ? 'a' : 'b') : '.',
  (s, d) => d === 0 || d === 3 ? (s % 4 === 1 ? 'a' : '.') : (s + d) % 4 < 2 ? 'a' : 'b',
  (s, d) => { const q = Math.abs(s % 6 - 3) + Math.abs(d - 2); return q === 0 ? 'c' : q < 2 ? 'b' : q === 3 ? '.' : 'a'; },
  (s, d) => { const h = 2.5 + 1.5 * Math.cos(s * Math.PI / 4), q = Math.abs(d - h); return d === 0 || d === 5 ? (s % 2 ? 'b' : 'a') : q < .75 ? 'c' : q < 1.6 ? 'b' : '.'; },
  (s, d) => { const x = Math.abs(s % 10 - 5), q = x + Math.abs(d - 3); return q < 1 ? 'c' : q < 2 ? 'd' : q === 2 ? 'c' : q === 3 ? 'a' : q === 4 ? '.' : d === 0 || d === 6 ? 'b' : x % 2 ? 'd' : 'b'; },
];
const LAUF = [6, 4, 8, 12, 16, 20]; // Stiche, bis sich die Kante wiederholt
function rahmen(r) {
  const t = r + 2, c = t + Math.max(0, r - 1), n = 2 * c + LAUF[r], z = []; for (let j = 0; j < n; ++j) { let s = ''; for (let i = 0; i < n; ++i) { const a = Math.min(i, n - 1 - i), b = Math.min(j, n - 1 - j), d = Math.min(a, b), l = Math.abs((a < b ? j : i) - (n >> 1)); s += d < t ? STICH[r](l, d) : r > 1 && a + b < c + t - 1 ? (a + b === c + t - 2 ? 'a' : 'b') : ' '; } z.push(s); } return { z, ecke: c * 8 };
}
let gewoben; export const ECKEN = [];
export function rahmenWeben() { return gewoben || (gewoben = Promise.all(KANTENFARBEN.map(async (f, r) => { const { z, ecke } = rahmen(r); ECKEN[r] = ecke; document.documentElement.style.setProperty('--g-rahmen' + r, await adresse(webmuster(z, f, { stich: 8, saat: r + 5 }))); }))); }

// ------------------------------------------------------------------ Zahlen und Pfeile
export const zahl = n => String(Math.abs(Math.round(n))).replace(/\B(?=(\d{3})+$)/g, '’'); // 12’480
export const mitVorzeichen = n => (n < 0 ? '−' : '+') + zahl(n);
export const MASSE = [['Schaden', 'schwert', ''], ['Leben', 'licht', ''], ['Schutz', 'schild', ' %']]; // Reihenfolge wie im Kern
export const wort = u => u > 0 ? 'Besser' : u < 0 ? 'Schwächer' : 'Gleich gut';
export function pfeil(u, text = '') { return el('span.pf.' + (u > 0 ? 'auf' : u < 0 ? 'ab' : 'eben'), zeichen(u > 0 ? 'staerker' : u < 0 ? 'schwaecher' : 'minus'), text !== '' && el('b', text)); }
export const satzpunkt = t => t && !/[.!?»]$/.test(t) ? t + '.' : t;

// ------------------------------------------------------------------ Ein Gegenstand als Feld. o: Stueck aus dem Kern oder { bild, art, selten, name, zahl … }
const ART = { sword: 'schwert', great: 'grossschwert', twin: 'zwillinge', spear: 'speer', hammer: 'hammer', bow: 'bogen', staff: 'stab', scythe: 'sense', kopf: 'kopf', brust: 'brust', haende: 'haende', beine: 'beine', talisman: 'talisman' };
export const artzeichen = a => ART[a] || a;
export function bildfeld(look, art, klassen = '') { const i = el('i.bild' + klassen, zeichen(artzeichen(art))); gegenstand(look, url => { if (!url) return; i.style.backgroundImage = `url(${url})`; i.classList.add('da'); }); return i; }
export function feld(o, { art = 'button', klassen = '', id, titel, vergleich, extra } = {}) {
  const r = o.selten || 0, e = el(art + '.stueck.f.s' + r + klassen, { 'data-id': id, 'aria-label': titel || `${o.name || ''}, ${SELTEN[r]}`, type: art === 'button' ? 'button' : undefined }, el('i.grund'), bildfeld(o.bild, o.art), el('i.rahmen'), r === 5 && el('i.schimmer'));
  if (o.stufe) e.append(el('b.stufe' + (o.ab ? '.schwer' : ''), o.stufe)); if (o.plus) e.append(el('b.plus', '+' + o.plus)); if (o.zahl !== undefined) e.append(el('b.zahl', zahl(o.zahl))); if (o.sperre) e.append(zeichen('schloss', 'riegel')); if (o.neu) e.append(el('i.band')); if (o.ab) e.append(el('i.schleier', zeichen('schloss')));
  if (vergleich) e.append(vergleich); if (extra) e.append(extra); return e;
}
export function leerfeld(art, name, { klassen = '', id } = {}) { return el('button.stueck.leer.f' + klassen, { 'data-id': id, 'aria-label': name + ', leer', type: 'button' }, el('i.grund'), zeichen(artzeichen(art)), el('i.rahmen')); }

// ------------------------------------------------------------------ Auftraege
export function tu(api, ...teile) { const r = api.auftrag(teile.join(' ')); if (r === 0 || r === false) { api.klang('ui.nein'); api.hinweis('Das geht gerade nicht.'); return false; } return true; }

// ------------------------------------------------------------------ Drei Zahlen mit Vorschau und Aufschluesselung
export function gesamt(api) {
  const w = { offen: -1, warum: [[], [], []] }, blatt = el('div.woraus.papier', { hidden: true }), kn = MASSE.map(([n, z], i) => { const k = el('button.masszahl.f', { type: 'button', 'data-id': 'mass' + i, 'aria-expanded': 'false', 'aria-label': n }, zeichen(z), el('span', el('small', n), el('b')), el('span.neu')); k.addEventListener('click', () => { api.klang('ui.schalter'); zeige(w.offen === i ? -1 : i); }); return k; }), e = el('div.gesamt', { 'data-gruppe': '' }, blatt, el('div.masse', kn));
  function zeige(i) { w.offen = i; kn.forEach((k, n) => k.setAttribute('aria-expanded', String(n === i))); blatt.hidden = i < 0; if (i < 0) return; blatt.textContent = ''; blatt.append(el('h3', MASSE[i][0] + ' kommt von'), (w.warum[i] || []).map(([n, v, k]) => el('div.quelle', { stil: { '--k': k } }, el('span', n), el('i'), el('b', v))), !(w.warum[i] || []).length && el('p', 'Noch von nirgends.')); }
  e.setze = (werte, warum) => { w.werte = werte; if (warum) w.warum = warum; kn.forEach((k, i) => { k.querySelector('b').textContent = zahl(werte[i]) + MASSE[i][2]; }); if (w.offen >= 0) zeige(w.offen); };
  e.schau = d => kn.forEach((k, i) => { const n = k.querySelector('.neu'), x = d ? d[i] : 0; n.textContent = ''; if (x) n.append(pfeil(x, zahl(w.werte[i] + x) + MASSE[i][2])); klasse(k, 'aendert', !!x); });
  e.zu = () => { if (w.offen < 0) return false; zeige(-1); return true; }; return e;
}
