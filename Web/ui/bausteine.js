// Bausteine der Oberflaeche. Alles entsteht aus el(); Daten kommen nur als Text hinein, nie als HTML.
// Jedes Ding zum Bedienen traegt die Klasse «f» (fokussierbar) und, wenn die Seite neu aufgebaut werden kann, ein data-id: Danach findet der Fokus zurueck.
import { zeichen, wechsle } from './zeichen.js';
export { zeichen, wechsle };

export const SELTEN = ['Schlicht', 'Solide', 'Selten', 'Kostbar', 'Sagenhaft', 'Himmelsgewebt'];

// el('div.karte.s3', { 'data-id': 'x', onclick: f, stil: { '--k': .4 } }, kind, 'Text', [weitere])
export function el(art, ...kinder) {
  const [tag, ...kl] = art.split('.'), e = document.createElement(tag || 'div'); if (kl.length) e.className = kl.join(' ');
  for (const k of kinder.flat(9)) { if (k === null || k === undefined || k === false) continue; if (k instanceof Node) e.append(k); else if (typeof k === 'object') setze(e, k); else e.append(String(k)); }
  return e;
}
function setze(e, o) {
  for (const k in o) { const v = o[k]; if (v === undefined) continue; if (k.startsWith('on')) e.addEventListener(k.slice(2), v); else if (k === 'stil') for (const s in v) e.style.setProperty(s, v[s]); else if (k === 'quer') e._quer = v; else if (v === false || v === null) e.removeAttribute(k); else e.setAttribute(k, v === true ? '' : v); }
  return e;
}
// Schreiben nur bei neuem Wert: das haelt die Anzeige billig
export const schreibe = (e, t) => { if (e._t !== t) { e._t = t; e.textContent = t; } return e; };
export const klasse = (e, k, an) => { const m = e._k || (e._k = {}); an = !!an; if (m[k] !== an) { m[k] = an; e.classList.toggle(k, an); } return e; };
export const mass = (e, k, v) => { const m = e._m || (e._m = {}); if (m[k] !== v) { m[k] = v; e.style.setProperty(k, v); } return e; };
export const leer = e => { e.textContent = ''; return e; };

// ------------------------------------------------------------------ Tasten
// Namen: die der Belegung im Kern (springen, benutzen, kraft …) und die eigenen der Oberflaeche. [Tastatur, Controller]
const EIGEN = { ok: ['Eingabe', 'A'], zurueck: ['Esc', 'B'], vor: ['Q', 'LB'], weiter: ['E', 'RB'], vor2: ['⇧ Tab', 'LT'], weiter2: ['Tab', 'RT'], eins: ['R', 'X'], zwei: ['F', 'Y'], richtung: ['Pfeile', 'Steuerkreuz'] };
// Wo ein Wort zu lang waere, steht ein Bild auf der Taste
const BILDER = { 'Linke Maustaste': 'mausl', 'Rechte Maustaste': 'mausr', 'Mittlere Maustaste': 'mausm', 'Mausrad auf': 'mausrad', 'Mausrad ab': 'mausrad', 'Steuerkreuz hoch': 'padhoch', 'Steuerkreuz runter': 'padrunter', 'Steuerkreuz links': 'padlinks', 'Steuerkreuz rechts': 'padrechts', Steuerkreuz: 'kreuzpad', 'Pfeil hoch': 'hoch', 'Pfeil runter': 'runter', 'Pfeil links': 'links', 'Pfeil rechts': 'rechts' };
let belegung = {}, geraet = 'maus', satzart = 'xbox';
// Knopfzeichen des Controllers: 'xbox' (A B X Y, wie der Kern sie schreibt) oder 'ps'
const PS = { A: '✕', B: '○', X: '□', Y: '△', LB: 'L1', RB: 'R1', LT: 'L2', RT: 'R2', Start: 'Options', Zurück: 'Create' }, PSBILD = { '✕': 'pskreuz', '○': 'pskreis', '□': 'psviereck', '△': 'psdreieck' };
export const padzeichen = t => satzart === 'ps' ? t.split(' + ').map(x => PS[x] ?? x).join(' + ') : t;
export function setzeZeichensatz(art) { if (satzart === art) return; satzart = art; for (const k of document.querySelectorAll('.taste[data-do]')) beschrifte(k); }
// ':vor' meint die Taste im Spiel, 'vor' das Blaettern in der Oberflaeche (nur diese beiden Paare heissen gleich: vor, zurueck). Gehen ist auf dem Controller ein Stick, kein Knopf
const GEHEN = ['vor', 'zurueck', 'links', 'rechts'];
export const tasteText = (name, g = geraet) => { const s = name[0] === ':', n = s ? name.slice(1) : name, b = s ? belegung[n] || EIGEN[n] : EIGEN[n] || belegung[n]; if (s && g === 'pad' && GEHEN.includes(n)) return n === 'vor' ? 'Linker Stick' : ''; return b ? (g === 'pad' ? padzeichen(b[1] || b[0]) : b[0]) : n; };
export function taste(name, zusatz = '') { const k = el('kbd.taste' + zusatz); k.dataset.do = name; return beschrifte(k); }
// Auf dem Handy steht statt der Taste das Zeichen des Griffs, den man druecken soll
const GRIFF = { springen: 'hoch', windsprung: 'eile', hieb: 'schwert', schwer: 'staerker', block: 'schild', benutzen: 'hand', kompass: 'nadel', pause: 'einstellungen', wurf: 'krug', gleiter: 'gleiter', loslassen: 'runter', tauchen: 'runter', ziel: 'ziel', 'kraft.vor': 'rechts', tagebuch: 'buch', tasche: 'tasche', bauen: 'bauen', greif: 'greif' };
function beschrifte(k) {
  const g = geraet === 'finger' && k.dataset.do[0] === ':' && GRIFF[k.dataset.do.slice(1)]; k.classList.toggle('griffbild', !!g); if (g) { k.hidden = false; k._t = null; k.className = 'taste griffbild rund'; leer(k).append(zeichen(g)); return k; }
  const t = tasteText(k.dataset.do); k.hidden = !t; if (k._t === t && k._g === geraet) return k; k._t = t; k._g = geraet; return male(k, t, geraet === 'pad');
}
// Eine Taste mit fester Aufschrift, unabhaengig von der Belegung
export const tastenbild = (t, pad = false) => male(el('kbd.taste'), pad ? padzeichen(t) : t, pad);
function male(k, t, pad) {
  const m = BILDER[t] ?? PSBILD[t]; leer(k);
  k.classList.toggle('pad', pad); k.classList.toggle('rund', pad && t.length === 1); k.classList.toggle('bild', !!m && !PSBILD[t]); if (pad && t.length === 1) k.dataset.p = t; else delete k.dataset.p;
  k.append(m ? zeichen(m) : t); return k;
}
export function belege(tasten, g) { if (tasten) { belegung = {}; for (const t of tasten) belegung[t.id] = [t.a || t.b || '–', t.pad || '–']; } if (g) geraet = g; for (const k of document.querySelectorAll('.taste[data-do]')) beschrifte(k); }
// «{springen} springen»: Tasten mitten im Satz
export function satz(e, t) { if (e._s === t) return e; e._s = t; leer(e); let i = 0; while (i < t.length) { let a = t.indexOf('{', i); if (a < 0) a = t.length; if (a > i) e.append(t.slice(i, a)); if (a >= t.length) break; const b = t.indexOf('}', a); if (b < 0) break; e.append(taste(':' + t.slice(a + 1, b))); i = b + 1; } return e; }

// ------------------------------------------------------------------ Knoepfe und Zeilen
let ruf = () => {}, sag = () => {};
export const verbinde = (klang, hinweis) => { ruf = klang; sag = hinweis; };
// Ein gesperrter Knopf bleibt erreichbar und sagt, warum er nicht geht
function bedienbar(e, tat, { aus = false, warum = '', klang = 'ui.ok' } = {}) { e.classList.add('f'); e.setAttribute('type', 'button'); sperre(e, aus, warum); e.addEventListener('click', q => { if (e.getAttribute('aria-disabled') === 'true') { ruf('ui.nein'); if (e._warum) sag(e._warum); e.classList.remove('nein'); void e.offsetWidth; e.classList.add('nein'); return; } if (klang) ruf(klang); if (tat) tat(q); }); return e; }
export function sperre(e, aus, warum = '') { e._warum = warum; if (aus) e.setAttribute('aria-disabled', 'true'); else e.removeAttribute('aria-disabled'); return e; }
export function knopf(text, tat, o = {}) { const e = el('button.knopf' + (o.art ? '.' + o.art : ''), { 'data-id': o.id, title: o.titel, 'data-zuerst': o.zuerst || undefined }, o.zeichen && zeichen(o.zeichen), text !== '' && el('span', text), o.taste && taste(o.taste)); return bedienbar(e, tat, o); }
// Zeile einer Liste: Zeichen, Name, kleine Zeile darunter, Wert rechts
export function zeile(name, tat, o = {}) { const e = el('button.zeile' + (o.art ? '.' + o.art : ''), { 'data-id': o.id, 'data-zuerst': o.zuerst || undefined }, o.zeichen && zeichen(o.zeichen), el('span.name', name, o.unter && el('small', o.unter)), o.wert !== undefined && el('span.wert', o.wert)); return bedienbar(e, tat, o); }

// Reiter: liste [{ id, name, zeichen, neu }]. innen: zweite Ebene, wechselt mit Tab und den Schultertasten LT RT statt Q E und LB RB
export function reiter(liste, wahl, tat, { innen = false } = {}) {
  const e = el('nav.reiter' + (innen ? '.innen' : ''), { role: 'tablist' }), w = { wert: wahl }; e.append(taste(innen ? 'vor2' : 'vor', '.leise'));
  for (const r of liste) { const b = el('button', { type: 'button', role: 'tab', 'data-r': r.id }, r.zeichen && zeichen(r.zeichen), el('span', r.name), r.neu ? el('i.neu') : null); b.addEventListener('click', () => { if (w.wert === r.id) return; ruf('ui.reiter'); e.waehle(r.id); tat(r.id); }); e.append(b); }
  e.append(taste(innen ? 'weiter2' : 'weiter', '.leise')); e.waehle = id => { w.wert = id; for (const b of e.querySelectorAll('[data-r]')) { const an = b.dataset.r === id; b.setAttribute('aria-selected', an); b.classList.toggle('an', an); if (an && e.isConnected) b.scrollIntoView({ block: 'nearest', inline: 'nearest' }); } };
  e.rutsche = d => { const i = liste.findIndex(r => r.id === w.wert), n = liste[(i + d + liste.length) % liste.length]; if (n && n.id !== w.wert) { ruf('ui.reiter'); e.waehle(n.id); tat(n.id); } }; e.waehle(wahl);
  const rand = () => { e.classList.toggle('mehr-links', e.scrollLeft > 2); e.classList.toggle('mehr-rechts', e.scrollLeft < e.scrollWidth - e.clientWidth - 2); }; e.addEventListener('scroll', rand, { passive: true }); new ResizeObserver(() => { const a = e.querySelector('.an'); if (a && !innen) e.scrollLeft = Math.max(0, a.offsetLeft + a.offsetWidth / 2 - e.clientWidth / 2); rand(); }).observe(e); return e; // passt nicht alles hinein, blendet der Rand weich aus, statt ein Zeichen abzuschneiden
}
export const liste = (...kinder) => el('div.liste', { 'data-gruppe': '' }, ...kinder);

// ------------------------------------------------------------------ Einstellungen: Regler, Schalter, Auswahl, Textfeld
export function regler({ id, name, unter, wert, von = 0, bis = 1, schritt = .05, zeige = v => Math.round(v * 100) + ' %', tat }) {
  const w = { v: wert }, zahl = el('span.wert'), bahn = el('div.bahn', el('i.strecke'), el('i.perle')), e = el('div.regler.f', { tabindex: 0, role: 'slider', 'aria-label': name, 'data-id': id }, el('span.name', name, unter && el('small', unter)), bahn, zahl), runde = v => Math.min(bis, Math.max(von, Math.round((v - von) / schritt) * schritt + von));
  const mal = () => { mass(e, '--k', ((w.v - von) / (bis - von)).toFixed(4)); schreibe(zahl, zeige(w.v)); e.setAttribute('aria-valuetext', zeige(w.v)); }, neu = v => { v = +runde(v).toFixed(4); if (v === w.v) return false; w.v = v; mal(); ruf('ui.regler'); tat && tat(v); return true; };
  e._quer = d => { if (!neu(w.v + d * schritt)) ruf('ui.nein'); return true; }; const zieh = q => { const r = bahn.getBoundingClientRect(); neu(von + (bis - von) * (q.clientX - r.left) / r.width); };
  bahn.addEventListener('pointerdown', q => { bahn.setPointerCapture(q.pointerId); e.focus({ preventScroll: true }); zieh(q); }); bahn.addEventListener('pointermove', q => { if (bahn.hasPointerCapture(q.pointerId)) zieh(q); }); e.setze = v => { w.v = v; mal(); }; mal(); return e;
}
export function schalter({ id, name, unter, an, tat }) { const w = { v: !!an }, t = el('span.wert'), e = el('button.schalter', { 'data-id': id, role: 'switch' }, el('span.name', name, unter && el('small', unter)), el('i.knebel'), t); const mal = () => { e.setAttribute('aria-checked', w.v); schreibe(t, w.v ? 'an' : 'aus'); }; e.setze = v => { w.v = !!v; mal(); }; e._quer = d => { if (d > 0 !== w.v) e.click(); return true; }; mal(); return bedienbar(e, () => { w.v = !w.v; mal(); tat && tat(w.v); }, { klang: 'ui.schalter' }); }
export function wahl({ id, name, unter, werte, i = 0, tat }) {
  const w = { i }, t = el('span.wert'), e = el('div.wahl.f', { tabindex: 0, 'data-id': id, role: 'listbox', 'aria-label': name }, el('span.name', name, unter && el('small', unter)), el('i.pfeil', zeichen('links'), { onclick: () => e._quer(-1) }), t, el('i.pfeil', zeichen('rechts'), { onclick: () => e._quer(1) }), el('span.punkte', werte.map(() => el('i'))));
  const mal = () => { schreibe(t, werte[w.i]); e.querySelectorAll('.punkte i').forEach((p, k) => p.classList.toggle('an', k === w.i)); }; e._quer = d => { w.i = (w.i + d + werte.length) % werte.length; mal(); ruf('ui.regler'); tat && tat(w.i); return true; }; e._ok = () => e._quer(1); e.setze = k => { w.i = k; mal(); }; mal(); return e;
}
export function feld({ id, name, wert = '', max = 24, platz = '', tat }) { const i = el('input.f', { type: 'text', maxlength: max, placeholder: platz, 'data-id': id, spellcheck: 'false', autocomplete: 'off', 'aria-label': name }); i.value = wert; i.addEventListener('change', () => tat && tat(i.value.trim())); i.addEventListener('keydown', q => { q.stopPropagation(); if (q.key === 'Enter' || q.key === 'Escape') i.blur(); }); return el('label.feld', el('span.name', name), i); }

// ------------------------------------------------------------------ Karten, Etiketten, Balken
// Gegenstand als Feld im Gitter. Die Webkante links zeigt die Seltenheit: je Stufe mehr Faeden, darum auch ohne Farbe lesbar
export function karte(o, tat) {
  const r = o.selten || 0, e = el('button.karte.s' + r, { 'data-id': o.id, 'aria-label': (o.name || '') + ', ' + SELTEN[r] }, el('i.kante'), o.bild ? el('i.bild', { stil: { 'background-image': o.bild } }) : zeichen(o.zeichen || 'beutel'), o.plus ? el('b.plus', '+' + o.plus) : null, o.zahl > 1 ? el('b.zahl', o.zahl) : null, o.stufe ? el('b.stufe' + (o.schwer ? '.schwer' : ''), o.stufe) : null, o.neu ? el('i.neu') : null, o.sperre ? zeichen('schloss', 'riegel') : null, o.pfeil ? zeichen(o.pfeil > 0 ? 'hoch' : 'runter', 'pfeil ' + (o.pfeil > 0 ? 'besser' : 'schlechter')) : null);
  if (o.an) e.classList.add('getragen'); return bedienbar(e, tat, { klang: 'ui.ok', aus: o.aus, warum: o.warum });
}
// Papieranhaenger mit Schnur: Fundmeldungen, Erklaerungen, Laden
export function etikett({ selten = 0, zeichen: z, name, art, zeilen = [], fuss }) { return el('article.etikett.s' + selten, el('i.kante'), el('header', z && zeichen(z), el('span', el('b', name), art && el('small', art))), zeilen.map(t => typeof t === 'string' ? el('p', t) : t), fuss && el('footer', fuss)); }
export function balken(art = '') { const e = el('div.balken' + (art ? '.' + art : ''), el('i.nach'), el('i.voll')); e.setze = (k, nach = k) => { mass(e, '--k', (+k).toFixed(3)); mass(e, '--n', (+nach).toFixed(3)); return e; }; return e.setze(1); }
export const leiste = (name, wert, k) => el('div.leiste', el('span.name', name), balken().setze(k), el('span.wert', wert));

// ------------------------------------------------------------------ Blaetter
// Rahmen jeder Seite: { titel, unter, art: 'voll' | 'halb' | 'schmal' | 'zettel', reiter, fuss }. Zurueck: das Blatt; hinein kommt alles in .inhalt
export function blatt({ titel, unter, art = 'voll', reiter: r, fuss: f } = {}) { const b = el('section.blatt.' + art, el('header.kopf', el('div.titel', titel && el('h1', titel), unter && el('p', unter)), r), el('div.inhalt'), f && fuss(f)); b.inhalt = b.querySelector('.inhalt'); return b; }
// Fusszeile: [{ taste, text, tat }]. Tippbar, damit jede Handlung auch ohne Tasten geht
export function fuss(eintraege) { return el('footer.fuss', eintraege.map(t => { const b = el('button', { type: 'button', tabindex: -1, 'data-fuss': t.taste }, taste(t.taste), el('span', t.text)); b.addEventListener('click', () => t.tat && t.tat()); return b; })); }
