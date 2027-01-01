// Landkarte: schieben, naeher holen, Orte ansehen, von Rastlicht zu Rastlicht reisen, eine eigene Marke setzen. Daten: Private/ViewKarte.cpp, Bild: kartenblatt.js.
// Maus und Finger ziehen und tippen; Tasten und Controller schieben die Karte unter dem Kreuz in der Mitte hindurch.
import { el, zeichen, reiter, leer, schreibe, taste, fuss } from './bausteine.js';
import { kartenblatt, dunkel } from './kartenblatt.js';
import { stil } from './stil.js';

const ART = { // Zeichen, Name der Art, Rang beim Beschriften, ab diesem Massstab (Bildpunkte je Meter) mit Namen
  dorf: ['dorf', 'Dorf', 1, 0], hueter: ['hueter', 'Kampfplatz', 2, .5], portal: ['portal', 'Portal', 3, .4], tor: ['sturm', 'Tor', 5, .6], rast: ['rastlicht', 'Rastlicht', 4, .7], riss: ['riss', 'Riss', 6, .7], land: ['schild2', 'Grundstück', 8, 1.1], lager: ['schwert', 'Lager', 7, .9], haus: ['dorf', 'Haus', 7, .9], stelle: ['ausblick', 'Wahrzeichen', 6, .6], turm: ['turm', 'Turm der Winde', 2, .3], stern: ['sternblume', 'Beet der Gärtner', 6, .9], ort: ['ausblick', 'Ort', 7, .9] };
const kunde = o => ART[o.t] || ART.ort, zahl = n => Math.round(n).toLocaleString('de-CH').replace(/['’]/g, ' '), weit = m => m < 1000 ? `${zahl(m / 10) * 10} m` : `${(m / 1000).toFixed(1).replace('.', ',')} km`, klemme = (v, a, b) => Math.min(b, Math.max(a, v));
const NAEHE = 3.2, u = () => parseFloat(getComputedStyle(document.documentElement).fontSize) / 16;
let D = null, A = null, S = null, wege = null; const merke = {}; // Massstab je Blatt bleibt, bis das Spiel neu laedt

function satz(o) {
  if (o.t === 'hueter') return o.fertig ? `${o.wer} ruht.` : `${o.wer}, Stufe ${o.st}.`; if (o.t === 'land') return o.bereit ? 'Gehört euch. In der Kiste liegt Ertrag.' : o.fertig ? 'Gehört euch. Die Kiste ist noch leer.' : o.zu ? 'Noch nicht zu haben. Erst muss der Hüter der Gegend ruhen.' : `Zu verkaufen, Stufe ${o.st}.`;
  if (o.t === 'stern') return ['Der Ring ist leer. Die Erde ist weich.', 'Ein Samen liegt in der Erde. Nachts hört er zu.', 'Ein Keim steht im Ring. Nachts hört er zu.', 'Eine Knospe, fast so weit.', 'Steht offen. In ihrem Licht bleiben die Nachtwesen fern, und der Wind trägt.'][o.w];
  if (o.t === 'rast') return o.an ? o.heim ? 'Es brennt. Wer fällt, kommt hierher zurück.' : 'Es brennt.' : 'Noch dunkel. Entzünde es, dann kannst du hierher reisen.'; if (o.t === 'tor') return o.zu ? 'Hier steht noch der Sturm.' : 'Der Weg ist frei.';
  if (o.t === 'portal') return o.zu ? 'Der Rahmen bleibt noch still.' : o.st ? `Offen. Dahinter wird es ernst ab Stufe ${o.st}.` : 'Offen.'; return o.st ? `Stufe ${o.st}.` : o.k === 2 ? 'Hier warst du schon.' : 'Von weitem gesehen.';
}
const passt = () => Math.min(S.K.breite / (S.b < 3 ? S.b ? 1150 : 2560 : S.b === 6 ? 620 : 560), S.K.hoehe / (S.b < 3 ? S.b ? 760 : 2560 : S.b === 6 ? 620 : 560)), klein = () => passt() * .9;
const mittePunkt = b => { if (b === D.hier) return [D.ich.x, D.ich.y]; const L = D.orte.filter(o => o.b === b); return L.length ? [(Math.min(...L.map(o => o.x)) + Math.max(...L.map(o => o.x))) / 2, (Math.min(...L.map(o => o.y)) + Math.max(...L.map(o => o.y))) / 2] : [0, 0]; };

// ------------------------------------------------------------------ Sicht
function setze(x, y, k = S.zk, sofort = false) { const w = S.b === 0 ? 1250 : 700, [mx, my] = S.b ? S.mitte : [0, 0]; S.zk = klemme(k, klein(), NAEHE); S.zx = klemme(x, mx - w, mx + w); S.zy = klemme(y, my - w, my + w); if (sofort || A.opt.ruhig) Object.assign(S.K.sicht, { x: S.zx, y: S.zy, k: S.zk }); S.neu = true; }
function zoome(f, X = S.K.breite / 2, Y = S.K.hoehe / 2) { const k = klemme(S.zk * f, klein(), NAEHE), dx = Y - S.K.hoehe / 2, dy = X - S.K.breite / 2; setze(S.zx - dx / S.zk + dx / k, S.zy + dy / S.zk - dy / k, k); merke[S.b] = k; }
function blatt(b, x, y) { S.b = b; S.K.sicht.b = b; S.mitte = mittePunkt(b); S.wahl = null; if (b > 2 && !S.K.hatPlan(b)) S.K.plan(A.seite('kartenplan.' + b)); S.feld.classList.toggle('nacht', dunkel(b)); const m = x === undefined ? S.mitte : [x, y]; setze(m[0], m[1], merke[b] || b ? passt() : (D.rast ? .8 : 1.25) * u(), true); nadeln(); tafel(); }
const zuMir = () => { if (S.b !== D.hier) { S.leiste.waehle(String(D.hier)); blatt(D.hier); } else setze(D.ich.x, D.ich.y); };

// ------------------------------------------------------------------ Nadeln: Zeichen und Namen liegen als Elemente ueber dem Bild
function nadeln() {
  const L = [], neu = (id, k, o, z, n, rang, ab, sonst = {}) => L.push({ id, k, o, z, n, rang, ab, ...sonst }); for (const o of D.orte) if (o.b === S.b) { const [z, , r, ab] = kunde(o); neu(o.id, o.t + (o.fertig ? ' fertig' : '') + (o.zu ? ' zu' : '') + (o.k === 1 ? ' fern' : '') + (o.an ? ' an' : '') + (o.reise ? ' reise' : '') + (o.bereit ? ' bereit' : ''), o, z, o.n, o.reise ? 1 : o.bereit ? 3 : r, o.reise ? 0 : o.bereit ? .5 : ab); }
  if (D.bitte && D.bitte.b === S.b) neu('.bitte', 'bitte', { ...D.bitte, t: '.bitte', n: D.bitte.t }, 'bitte', '', 0, 0); const Z = D.ziel; if (Z) { const o = Z.b === S.b ? Z : Z.vor && Z.vor.b === S.b ? Z.vor : null; if (o) neu('.ziel', 'ziel', { ...o, t: '.ziel', n: Z.t, s: Z.s }, 'drachen', Z.t, 0, 0); }
  for (const q of D.kopf || []) if (q.b === S.b) neu('.kopf' + q.id, 'gesuch' + (q.folgt ? ' folgt' : ''), { ...q, t: '.kopf', n: q.t }, q.fertig ? 'haken' : 'kopfgeld', q.folgt ? q.t : '', 0, 0);
  if (D.marke && D.marke.b === S.b) neu('.marke', 'marke', { ...D.marke, t: '.marke', n: 'Deine Marke' }, 'nadel', '', 0, 0); for (const [i, q] of D.leute.entries()) if (q.b === S.b) neu('.p' + i, 'figur freund', { ...q, t: '.freund' }, '', q.n, 0, 0, { w: q.w }); if (D.hier === S.b) neu('.ich', 'figur ich', { ...D.ich, t: '.ich', n: 'Du' }, '', '', 0, 0, { w: D.ich.w });
  const da = new Set(); for (const n of L) { da.add(n.id); let e = S.nadel.get(n.id); if (!e) { e = { e: el('div.nadel', el('i.kopf', n.z ? zeichen(n.z) : null), el('span')) }; S.lage.append(e.e); S.nadel.set(n.id, e); } if (e.kl !== n.k) { e.kl = n.k; e.e.className = 'nadel ' + n.k.split(' ').map(k => 'n-' + k).join(' '); e.name = undefined; } schreibe(e.e.lastChild, n.n || ''); if (e.w !== n.w && n.w !== undefined) { e.w = n.w; e.e.firstChild.style.transform = `rotate(${n.w}rad)`; } Object.assign(e, { o: n.o, rang: n.rang, ab: n.ab, n: n.n, mass: 0 }); }
  for (const [id, e] of S.nadel) if (!da.has(id)) { e.e.remove(); S.nadel.delete(id); } S.reihe = [...S.nadel.values()].sort((a, b) => a.rang - b.rang); S.neu = true;
}
function ordne(ruht) { // Lage jedes Zeichens; Namen nur, wo Platz ist, die wichtigen zuerst
  const K = S.K, U = u(), belegt = [], frei = r => { for (const q of belegt) if (r[0] < q[2] && r[2] > q[0] && r[1] < q[3] && r[3] > q[1]) return false; return true; }, k = K.sicht.k / U;
  for (const q of S.reihe) { const [X, Y] = K.zuBild(q.o.x, q.o.y); q.X = X; q.Y = Y; q.da = X > -40 && Y > -40 && X < K.breite + 40 && Y < K.hoehe + 40; if (q.sicht !== q.da) q.e.hidden = !(q.sicht = q.da); if (q.da) { q.e.style.transform = `translate(${X.toFixed(1)}px,${Y.toFixed(1)}px)`; belegt.push([X - 11 * U, Y - 11 * U, X + 11 * U, Y + 11 * U]); } }
  if (!ruht) return; const G = S.gebiete.map(g => g.r).filter(Boolean); belegt.push(...G); for (const q of S.reihe) { if (!q.da) continue; const zeigt = q.n && (k >= q.ab || q.o.id === S.wahl?.id); let an = false; if (zeigt) { const b = q.breit ||= {}; if (b.n !== q.n || b.u !== U) { b.n = q.n; b.u = U; b.w = q.e.lastChild.offsetWidth; } const r = [q.X - b.w / 2, q.Y + 13 * U, q.X + b.w / 2, q.Y + 35 * U]; if (q.o.id === S.wahl?.id || frei(r)) { an = true; belegt.push(r); } } if (q.name !== an) q.e.classList.toggle('mit-namen', q.name = an); }
}
function gebiete() { if (S.b) { for (const g of S.gebiete) { g.e.hidden = true; g.r = null; } return; } const U = u(), k = S.K.sicht.k / U; for (const g of S.gebiete) { const [X, Y] = S.K.zuBild(g.q.x, g.q.y), an = g.q.k > 0 && k > .24 && k < 1.5 && (g.q.x || g.q.y || k < .5); g.e.hidden = !an; g.r = null; if (an) { g.e.style.transform = `translate(${X.toFixed(1)}px,${Y.toFixed(1)}px) translate(-50%,-50%)`; const w = g.breit || (g.breit = g.e.offsetWidth); g.r = [X - w / 2, Y - 16 * U, X + w / 2, Y + 16 * U]; } } }

// ------------------------------------------------------------------ Wahl und Tafel
const gebietBei = (x, y) => Math.hypot(x, y) < 268 ? D.gebiete[0] : D.gebiete.slice(1).reduce((a, g) => { const w = Math.abs(Math.atan2(Math.sin(Math.atan2(y, x) - Math.atan2(g.y, g.x)), Math.cos(Math.atan2(y, x) - Math.atan2(g.y, g.x)))); return !a || w < a.w ? { g, w } : a; }, null).g;
function treffe(X, Y, r) { let best = null, d = r; for (const q of S.reihe) { if (!q.da || q.o.t === '.ich') continue; const e = Math.hypot(q.X - X, q.Y - Y); if (e < d) { d = e; best = q; } } return best; }
function waehle(X, Y, r = 24 * u()) { const q = treffe(X, Y, r); if (q) { S.wahl = { id: q.o.id ?? q.o.t, x: q.o.x, y: q.o.y }; } else { const [x, y] = S.K.zuWelt(X, Y); S.wahl = { x, y }; } A.klang('ui.waehlen'); S.neu = true; tafel(); }
const wahlOrt = () => S.wahl && S.wahl.id ? S.reihe.find(q => (q.o.id ?? q.o.t) === S.wahl.id)?.o : null;
const marke = (x, y) => { A.auftrag(`0 ${S.b} ${Math.round(x)} ${Math.round(y)} 0 0 marke`); A.klang('ui.ok'); }, ohneMarke = () => { A.auftrag('0 0 0 0 0 0 marke.weg'); A.klang('ui.zurueck'); };
const reise = o => { if (o.nein) { A.klang('ui.nein'); A.hinweis(o.nein); return; } A.auftrag(`0 0 0 0 0 0 reise.${o.id.slice(5)}`); A.klang('ui.moment'); A.zu(); };
function taten(o) { const T = []; if (o && o.reise) T.push(['Hierher reisen', () => reise(o), 'haupt']); if (S.wahl || o) { if (o && o.t === '.marke') T.push(['Marke wegnehmen', ohneMarke, '']); else T.push([D.marke ? 'Marke hierher versetzen' : 'Marke setzen', () => marke((o || S.wahl).x, (o || S.wahl).y), '']); } return T; }
function tafel() {
  const o = wahlOrt(), w = leer(S.tafel), fern = p => S.b === D.hier ? weit(Math.hypot(p.x - D.ich.x, p.y - D.ich.y)) + ' von dir' : '', kopf = (z, n, s) => el('header', zeichen(z), el('div', el('h2', n), s && el('small', s))); S.tafel.hidden = false;
  if (S.wahl && S.wahl.id && !o) S.wahl = null; const g = S.wahl && !o && S.b === 0 ? gebietBei(S.wahl.x, S.wahl.y) : null, B = D.blaetter.find(q => q.nr === S.b);
  if (o) { const [z, art] = o.t[0] === '.' ? { '.ziel': ['drachen', 'Hier geht die Geschichte weiter'], '.bitte': ['bitte', 'Eine Bitte, die du verfolgst'], '.kopf': ['kopfgeld', 'Ein Kopfgeld, das du trägst'], '.marke': ['nadel', 'Der Kompass zeigt dorthin'], '.freund': ['koop', 'Spielt mit dir'] }[o.t] : kunde(o); w.append(kopf(z, o.n, [art, fern(o)].filter(Boolean).join(', ')), el('p', o.t[0] === '.' ? o.s || '' : satz(o))); if (o.t === 'rast' && o.an && !D.rast) w.append(el('p.leise', 'Reisen kannst du von jedem Rastlicht aus, das brennt.')); else if (o.nein) w.append(el('p.leise', o.nein)); }
  else if (S.wahl) { if (g) w.append(kopf('welt', g.k ? g.n : 'Unbekanntes Land', [`Stufe ${g.von} bis ${g.bis}`, fern(S.wahl)].filter(Boolean).join(', ')), el('p', g.warum && g.k < 2 ? g.warum : g.fund !== undefined ? `${g.fund} von ${g.alle} Orten gefunden.` : 'Hier war noch niemand von euch.')); else w.append(kopf('welt', B ? B.n : '', fern(S.wahl))); }
  else if (D.rast) w.append(kopf('rastlicht', 'Wohin?', `Du sitzt am Licht «${D.rastn}»`), el('p', D.orte.some(q => q.reise) ? 'Tippe ein brennendes Rastlicht an. Die Lichter mit dem hellen Ring kannst du von hier erreichen.' : 'Noch brennt kein zweites Licht. Entzünde unterwegs eines, dann führt ein Weg dorthin.'));
  else { const Z = D.ziel; if (Z) w.append(kopf('drachen', Z.t, Z.b === D.hier ? weit(Math.hypot(Z.x - D.ich.x, Z.y - D.ich.y)) + ' von dir' : 'In einer anderen Welt'), el('p', Z.s)); if (B && B.alle) w.append(el('p.leise', `${B.n}: ${B.fund} von ${B.alle} Orten gefunden.`)); }
  const Z = D.ziel, T = S.wahl ? taten(o) : []; if (!S.wahl && Z && D.blaetter.some(q => q.nr === Z.b)) T.push(['Ziel zeigen', () => { if (S.b !== Z.b) { S.leiste.waehle(String(Z.b)); blatt(Z.b, Z.x, Z.y); } else setze(Z.x, Z.y); }, '']); if (!S.wahl && D.marke) T.push(['Marke wegnehmen', ohneMarke, '']); for (const b of S.kopf.querySelectorAll('[data-r]')) b.classList.toggle('mit-ziel', !!Z && +b.dataset.r === Z.b); if (T.length) w.append(el('div.taten', T.map(([t, f, art], i) => { const b = el('button.knopf' + (art ? '.' + art : ''), { type: 'button', tabindex: -1 }, el('span', t), i === 0 && S.wahl ? taste('ok') : null); b.addEventListener('click', f); return b; }))); S.tat = S.wahl && T[0] ? T[0][1] : null; for (const q of S.reihe) q.e.classList.toggle('gewaehlt', !!o && q.o === o && !q.kl.startsWith('figur'));
}

// ------------------------------------------------------------------ Maus und Finger
function gesten(feld) {
  const F = new Map(); let ging = false, spanne = 0, start = null; const ort = e => { const r = feld.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top]; };
  feld.addEventListener('pointerdown', e => { if (e.target.closest('button,.kartentafel')) return; if (e.button === 2) return; feld.setPointerCapture(e.pointerId); const p = ort(e); F.set(e.pointerId, p); if (F.size === 1) { ging = false; start = p; } if (F.size === 2) { ging = true; const [a, b] = [...F.values()]; spanne = Math.hypot(a[0] - b[0], a[1] - b[1]); } S.feld.classList.remove('mit-tasten'); });
  feld.addEventListener('pointermove', e => { const p = ort(e), alt = F.get(e.pointerId); if (!alt) { feld.classList.toggle('trifft', !!treffe(p[0], p[1], 20 * u())); return; } if (!ging && Math.hypot(p[0] - start[0], p[1] - start[1]) < 7) return; if (F.size === 1) { if (!ging) { ging = true; feld.classList.add('zieht'); } setze(S.zx + (p[1] - alt[1]) / S.K.sicht.k, S.zy - (p[0] - alt[0]) / S.K.sicht.k, S.zk, true); F.set(e.pointerId, p); return; }
    F.set(e.pointerId, p); const [a, b] = [...F.values()], n = Math.hypot(a[0] - b[0], a[1] - b[1]), m = [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2]; setze(S.zx + (p[1] - alt[1]) / 2 / S.zk, S.zy - (p[0] - alt[0]) / 2 / S.zk, S.zk, true); if (spanne > 10 && n > 10) { zoome(n / spanne, m[0], m[1]); setze(S.zx, S.zy, S.zk, true); } spanne = n; });
  const los = e => { if (!F.has(e.pointerId)) return; F.delete(e.pointerId); feld.classList.remove('zieht'); if (e.type === 'pointerup' && !ging && !F.size) waehle(...ort(e), (e.pointerType === 'touch' ? 34 : 24) * u()); }; feld.addEventListener('pointerup', los); feld.addEventListener('pointercancel', los);
  feld.addEventListener('wheel', e => { e.preventDefault(); const p = ort(e); zoome(Math.exp(-klemme(e.deltaMode ? e.deltaY * 30 : e.deltaY, -240, 240) * .0022), p[0], p[1]); }, { passive: false }); feld.addEventListener('contextmenu', e => { e.preventDefault(); const p = ort(e), [x, y] = S.K.zuWelt(p[0], p[1]); marke(x, y); });
}
const lupe = e => { if (e.code === 'NumpadAdd' || e.key === '+') zoome(1.4); else if (e.code === 'NumpadSubtract' || e.key === '-') zoome(1 / 1.4); else return; e.preventDefault(); e.stopPropagation(); };

export default {
  id: 'karte', titel: 'Karte', buch: true,
  aufbau(w, api) {
    A = api; D = null; stil('karte.css'); const bild = el('canvas'), griff = (t, z, f, k = '') => { const b = el('button.kartengriff' + k, { type: 'button', tabindex: -1, 'aria-label': t, title: t }, zeichen(z)); b.addEventListener('click', f); return b; };
    S = { K: kartenblatt(bild), b: -1, nadel: new Map(), reihe: [], gebiete: [], lage: el('div.nadellage'), tafel: el('aside.kartentafel.papier', { hidden: true }), kopf: el('div.kartenkopf'), zk: 1, zx: 0, zy: 0, ruh: 0, naht: el('p.stickt', 'Die Karte wird gestickt …') };
    S.feld = el('div.kartenfeld', { 'data-seite2': 'karte' }, bild, S.lage, el('div.rose', { title: 'Oben geht die Sonne auf, unten geht sie unter' }, zeichen('licht'), el('i'), zeichen('nacht')), el('i.mitte'), S.naht, el('div.griffe2', griff('Näher', 'plus', () => zoome(1.5)), griff('Weiter weg', 'minus', () => zoome(1 / 1.5)), griff('Zu dir', 'nadel', zuMir, '.ich')), S.kopf, S.tafel);
    gesten(S.feld); addEventListener('keydown', lupe, true); S.K.neu(() => { if (S) S.neu = true; }); new ResizeObserver(() => { if (S) S.neu = true; }).observe(S.feld);
    w.classList.add('kartenseite'); w.append(S.feld, fuss([{ taste: 'ok', text: 'Ansehen', tat: () => this.taste('ok') }, { taste: 'eins', text: 'Marke', tat: () => this.taste('eins') }, { taste: 'zwei', text: 'Zu dir', tat: zuMir }, { taste: 'zurueck', text: 'Zuklappen', tat: () => A.zu() }]));
    wege ||= A.seite('kartenwege'); S.K.wege(wege);
  },
  neu(d) {
    if (!d) { A.zu(); return; } const erst = !D; D = d; S.zug = A.seite('wegweiser'); for (const b in d.kennt) S.K.kennt(b, d.kennt[b]); S.neu = true;
    const art = d.blaetter.map(b => b.nr).join(); if (S.art !== art) { S.art = art; leer(S.kopf); S.leiste = reiter(d.blaetter.map(b => ({ id: String(b.nr), name: b.nr ? b.n : 'Das Land' })), String(erst ? d.hier : S.b), id => blatt(+id), { innen: true }); S.leiste.hidden = d.blaetter.length < 2; S.kopf.append(S.leiste); }
    if (erst) { leer(S.lage); S.nadel.clear(); S.gebiete = d.gebiete.map(q => { const e = el('b.gebiet', q.n); S.lage.append(e); return { q, e }; }); const r = S.feld.getBoundingClientRect(); S.K.groesse(r.width, r.height); blatt(d.hier); S.K.male(); S.neu = true; /* sonst ist das Blatt bis zum naechsten Takt schwarz */ } else { for (const [i, g] of S.gebiete.entries()) g.q = d.gebiete[i]; nadeln(); const z = JSON.stringify([d.ziel, d.marke, d.rast, d.orte.length, wahlOrt()]); if (z !== S.stand) { S.stand = z; tafel(); } }
  },
  takt(dt) {
    if (!S || !D) return; const s = S.K.sicht, r = S.feld.getBoundingClientRect(); if (Math.abs(r.width - S.K.breite) > .5 || Math.abs(r.height - S.K.hoehe) > .5) { S.K.groesse(r.width, r.height); S.neu = true; setze(S.zx, S.zy); }
    const f = 1 - Math.exp(-dt * 14), rest = Math.abs(S.zx - s.x) * s.k + Math.abs(S.zy - s.y) * s.k + Math.abs(Math.log(S.zk / s.k)) * 300; if (rest > .3) { s.x += (S.zx - s.x) * f; s.y += (S.zy - s.y) * f; s.k *= (S.zk / s.k) ** f; S.neu = true; S.ruh = 0; } else if (s.k !== S.zk || s.x !== S.zx || s.y !== S.zy) { Object.assign(s, { x: S.zx, y: S.zy, k: S.zk }); S.neu = true; }
    S.ruh += dt; if (!S.neu && (S.ruh < .12 || S.geordnet)) return; if (S.neu) { S.neu = false; S.geordnet = false; S.K.zug(S.b === D.hier ? S.zug : null); const fehlt = S.K.male(); S.naht.classList.toggle('da', fehlt && S.K.offen > 1); gebiete(); ordne(false); } if (S.ruh >= .12 || A.opt.ruhig) { ordne(true); S.geordnet = true; }
  },
  taste(n) {
    if (!S || !D) return false; const p = 130 * u() / S.zk, m = () => S.feld.classList.add('mit-tasten'); switch (n) {
      case 'hoch': m(); setze(S.zx + p, S.zy); return true; case 'runter': m(); setze(S.zx - p, S.zy); return true; case 'links': m(); setze(S.zx, S.zy - p); return true; case 'rechts': m(); setze(S.zx, S.zy + p); return true;
      case 'ok': { const X = S.K.breite / 2, Y = S.K.hoehe / 2, q = treffe(X, Y, 46 * u()), gleich = S.wahl && (S.wahl.id ? q && (q.o.id ?? q.o.t) === S.wahl.id || !S.feld.classList.contains('mit-tasten') : !q); if (gleich && S.tat) S.tat(); else { m(); waehle(X, Y, 46 * u()); } return true; }
      case 'eins': { const o = wahlOrt(), w = o && !S.feld.classList.contains('mit-tasten') ? o : S.wahl && !S.feld.classList.contains('mit-tasten') ? S.wahl : { x: S.zx, y: S.zy }; if (D.marke && D.marke.b === S.b && Math.hypot(D.marke.x - w.x, D.marke.y - w.y) * S.zk < 20) ohneMarke(); else marke(w.x, w.y); return true; }
      case 'zwei': zuMir(); return true; case 'ansicht': S.leiste.rutsche(1); return true; case 'vor2': case 'weiter2': if (A.geraet() !== 'pad') return false; zoome(n === 'weiter2' ? 1.5 : 1 / 1.5); return true;
      case 'zurueck': if (S.wahl) { S.wahl = null; S.neu = true; tafel(); A.klang('ui.zurueck'); return true; } return false; } return false;
  },
  zu() { removeEventListener('keydown', lupe, true); if (S) S.K.neu(null); S = null; D = null; },
};
