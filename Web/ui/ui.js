// Oberflaeche: Seiten, Fokus, Tasten, Uebergaenge. HTML ueber dem Spielbild, kein Rahmenwerk.
//
//   const ui = await oberflaeche({ wurzel, kern, klang, figur, druck });   einmal
//   ui.takt(dt);                                                          je Bild, nach dem Schritt des Kerns
//   ui.faengt                                                             wahr: Eingaben gehoeren der Oberflaeche, der Kern bekommt keine
//
// kern:  { fest(): Text, bild(): Text, seite(name): Text, auftrag(text): Zahl, befehl(name, wert): Zahl }, alles JSON als Text (Public/Aether/HudData.h)
// klang: (kennung) => …  ui.waehlen ui.ok ui.zurueck ui.auf ui.zu ui.nein ui.reiter ui.regler ui.schalter ui.moment, fund.0 … fund.5
// druck: (handlung, an) => …  fuer Knoepfe im Spielbild auf dem Handy; handlung wie in der Tastenbelegung («benutzen»)
//
// Seite: export default { id, titel, aufbau(wurzel, api, wert) {}, neu(daten, api) {}, taste(name) { return false; }, takt(dt) {}, zu() {} }
//   Wahlfrei: buch: true (steht im Reiterband oben), licht: true (Spielbild bleibt sichtbar), daten: 'name' (statt id fuer uiSeite), fest: true (geht nicht mit Esc zu)
// taste(name) bekommt hoch runter links rechts ok zurueck vor weiter vor2 weiter2 eins zwei; wahr heisst: erledigt.
import * as B from './bausteine.js';
import { weben, faerben } from './gewebe.js';
import anzeige from './anzeige.js';
import momente from './momente.js';
import bauleiste from './bauleiste.js';
import { geladen } from './stil.js';
const { el, zeichen, schreibe, klasse } = B;

// Eine Zeile je Seite. Geladen wird erst beim Oeffnen.
const SEITEN = {
  titel: () => import('./titel.js'), pause: () => import('./pause.js'), einstellungen: () => import('./einstellungen.js'), staende: () => import('./staende.js'), koop: () => import('./koop.js'), konto: () => import('./konto.js'), mitwirkende: () => import('./mitwirkende.js'), fingerlage: () => import('./fingerlage.js'),
  tasche: () => import('./tasche.js'), werte: () => import('./werte.js'), fertigkeiten: () => import('./fertigkeiten.js'),
  karte: () => import('./karte.js'), tagebuch: () => import('./tagebuch.js'), hueterbuch: () => import('./hueterbuch.js'),
  gespraech: () => import('./gespraech.js'), abspann: () => import('./abspann.js'), laden: () => import('./laden.js'), grund: () => import('./grund.js'), schmiede: () => import('./schmiede.js'), brett: () => import('./brett.js'), kochen: () => import('./kochen.js'), schatz: () => import('./schatz.js'), bauen: () => import('./bauen.js'), muster: () => import('./muster.js'), held: () => import('./held.js'),
};
// Das Buch: Seiten, zwischen denen die Schultertasten blaettern. Was der Kern noch nicht freigibt, fehlt hier einfach
export const BUCH = [['tasche', 'Tasche', 'tasche'], ['werte', 'Werte', 'werte'], ['fertigkeiten', 'Fertigkeiten', 'fertigkeit'], ['karte', 'Karte', 'karte'], ['tagebuch', 'Tagebuch', 'buch'], ['hueterbuch', 'Hüter', 'hueter'], ['schatz', 'Schätze', 'truhe'], ['grund', 'Land', 'schild2']];

export { SEITEN };

const TASTEN = { ArrowUp: 'hoch', KeyW: 'hoch', ArrowDown: 'runter', KeyS: 'runter', ArrowLeft: 'links', KeyA: 'links', ArrowRight: 'rechts', KeyD: 'rechts', Enter: 'ok', NumpadEnter: 'ok', Space: 'ok', Escape: 'zurueck', Backspace: 'zurueck', KeyQ: 'vor', PageUp: 'vor', KeyE: 'weiter', PageDown: 'weiter', KeyR: 'eins', KeyX: 'eins', KeyF: 'zwei', Tab: 'weiter2' };
const KNOEPFE = ['ok', 'zurueck', 'eins', 'zwei', 'vor', 'weiter', 'vor2', 'weiter2', 'ansicht', 'zurueck', '', '', 'hoch', 'runter', 'links', 'rechts'];
const RICHTUNG = { hoch: [0, -1], runter: [0, 1], links: [-1, 0], rechts: [1, 0] };
const FOKUS = '.f:not([hidden]),button:not([tabindex="-1"]):not([hidden]),input:not([hidden]),[tabindex="0"]:not([hidden])';

export async function oberflaeche({ wurzel = document.body, kern, klang = () => {}, figur = () => {}, druck = () => {}, seiten = {}, schrift } = {}) {
  await schriften(schrift); await weben();
  const E = { spiel: el('div.ui-spiel'), moment: el('div.ui-moment'), seiten: el('div.ui-seiten'), naht: el('div.ui-naht', { 'aria-hidden': 'true' }), hinweise: el('div.ui-hinweise', { role: 'status' }), vorhang: el('div.ui-vorhang') };
  const haus = el('div.ui', E.spiel, E.moment, E.seiten, E.naht, E.hinweise, E.vorhang); wurzel.append(haus);
  const weg = { ...SEITEN, ...seiten }, fehlt = new Set(), stapel = [], opt = { text: 1, ruhig: false, immer: false, zahlen: true, untertitel: true, farben: '', ortstafeln: true }; let geraet = matchMedia('(pointer:coarse)').matches ? 'finger' : 'maus', fest = {}, festRev = -1, u = 1, lauf = 0, neuT = 0;

  // ---------------------------------------------------------------- Mass: 1rem sind 16 Punkte bei 1080 Zeilen; auf dem Handy bleibt es lesbar
  function messen() { const w = innerWidth, h = innerHeight, roh = Math.min(h / 1080, w / 1500), hoch = h > w * 1.1; u = Math.max(roh, Math.min(.66, w / (hoch && stapel.length ? 580 : 1180)), .5) /* hochkant ordnen sich die Seiten untereinander, darum darf die Schrift dort groesser bleiben; die Anzeige im Spiel braucht die Breite */ * (geraet === 'finger' ? Math.min(1.1, opt.text) : opt.text); /* am Handy ist die Schrift schon gross; mehr drueckte die Griffe ineinander */ document.documentElement.style.fontSize = (u * 16).toFixed(3) + 'px'; klasse(haus, 'flach', h / u < 800); klasse(haus, 'eng', w / u < 1380); klasse(haus, 'hochkant', hoch); ui.breite = w; ui.hoehe = h; ui.u = u; spiel.groesse(w, h, u); }

  // ---------------------------------------------------------------- Hinweise: hoechstens drei, gleiche frischen sich auf. Auf einer offenen Seite suchen sie sich eine Stelle, an der sie nichts Bedienbares verdecken
  const zettel = new Map(), STELLEN = ['', 'or', 'o', 'ur', 'u', 'm']; let stelleT = 0; const KNOPF = 1e7, spanne = document.createRange(); // ein verdeckter Knopf wiegt mehr als aller Text
  function dinge(seite) { const L = []; for (const e of seite.querySelectorAll('button,.f,input,.reiter')) if (!e.closest('[hidden]') && sichtbar(e)) L.push([e.getBoundingClientRect(), KNOPF]); for (const e of seite.querySelectorAll('h1,h2,p,small')) if (sichtbar(e)) { spanne.selectNodeContents(e); L.push([spanne.getBoundingClientRect(), 0]); } return L; }
  const verdeckt = (L, r, y = r.top) => { let n = 0; for (const [q, w] of L) { const b = Math.min(q.right, r.right) - Math.max(q.left, r.left), h = Math.min(q.bottom, y + r.height) - Math.max(q.top, y); if (b > 0 && h > 0) n += w + b * h; } return n; };
  function stelle() { // bleibt, wo sie ist, solange dort nichts verdeckt wird. Sonst die beste feste Stelle, dann die erste freie Hoehe in der Mitte; reicht der Platz nirgends, weicht der aelteste Hinweis
    const s = oben(), H = E.hinweise; if (!zettel.size) return; if (!s) { delete H.dataset.ort; klasse(H, 'dicht', false); return; } const L = dinge(s.wurzel), miss = () => { const r = H.getBoundingClientRect(); return new DOMRect(r.x, r.y, r.width, r.height + 14 * u); }; /* ein neuer Hinweis gleitet .8rem von unten herein, auch dieser Weg bleibt frei */
    for (;;) {
      let best = H.dataset.ort ?? '', wert = verdeckt(L, miss()); if (wert) for (const o of STELLEN) { H.dataset.ort = o; const n = verdeckt(L, miss()); if (n < wert) { wert = n; best = o; } }
      if (wert) { H.dataset.ort = 'frei'; const r = miss(), unten = innerHeight - r.height; let hoehe = null; for (let y = unten; y >= 8 && wert; y -= 6) { const n = verdeckt(L, r, y); if (n < wert) { wert = n; hoehe = y; } } if (hoehe !== null) { best = 'frei'; H.style.setProperty('--hoehe', hoehe + 'px'); } }
      H.dataset.ort = best; klasse(H, 'dicht', wert > 0); /* liegt doch Text darunter, scheint er nicht durch */ if (wert < KNOPF || zettel.size < 2) return; const [t, z] = zettel.entries().next().value; zettel.delete(t); clearTimeout(z.t); z.e.remove();
    }
  }
  function hinweis(t, art = '') { if (!t) return; let z = zettel.get(t); if (!z) { z = { e: el('div.hinweis' + (art ? '.' + art : ''), el('span', t)) }; E.hinweise.append(z.e); zettel.set(t, z); while (zettel.size > 3) lass(zettel.keys().next().value); } else { z.e.classList.remove('puls'); void z.e.offsetWidth; z.e.classList.add('puls'); } clearTimeout(z.t); z.t = setTimeout(() => lass(t), 2600 + t.length * 48); stelle(); }
  function lass(t) { const z = zettel.get(t); if (!z) return; zettel.delete(t); clearTimeout(z.t); z.e.classList.add('weg'); setTimeout(() => z.e.remove(), opt.ruhig ? 0 : 260); }
  B.verbinde(klang, hinweis);

  // ---------------------------------------------------------------- Fokus
  const oben = () => stapel[stapel.length - 1], grund = () => { const s = oben(); return s && s.wurzel; };
  const sichtbar = e => { const r = e.getBoundingClientRect(); return r.width > 0 && r.height > 0 && getComputedStyle(e).visibility !== 'hidden'; };
  const ziele = () => { const g = grund(); return g ? [...g.querySelectorAll(FOKUS)].filter(e => !e.closest('[inert],[hidden]') && !e.closest('.reiter') && sichtbar(e)) : []; };
  const jetzt = () => { const g = grund(), a = document.activeElement; return g && a && g.contains(a) && a.matches(FOKUS) ? a : null; };
  function fokus(e, leise = true) { if (!e || !e.isConnected) return; if (!leise && e !== document.activeElement) klang('ui.waehlen'); e.focus({ preventScroll: true }); e.scrollIntoView({ block: 'nearest', inline: 'nearest', behavior: opt.ruhig || leise ? 'auto' : 'smooth' }); const s = oben(); if (s) s.id = e.dataset.id || ''; }
  // Naechstes Ding in einer Richtung: zuerst innerhalb der Gruppe, dann ueberall. Entfernung laengs, quer dazu zaehlt schwerer
  function gehe(name) {
    const [dx, dy] = RICHTUNG[name], a = jetzt(), Z = ziele(); if (!Z.length) return rolle(dy); if (!a) return fokus(Z.find(e => 'zuerst' in e.dataset) || Z[0], false); if (dx && a._quer) return a._quer(dx);
    const suche = L => { const f = a.getBoundingClientRect(), cx = f.x + f.width / 2, cy = f.y + f.height / 2; let best = null, bw = 1e9; for (const e of L) { if (e === a || a.contains(e)) continue; const r = e.getBoundingClientRect(), ex = r.x + r.width / 2 - cx, ey = r.y + r.height / 2 - cy, l = dx ? ex * dx : ey * dy, gx = Math.max(0, Math.abs(ex) - (r.width + f.width) / 2), gy = Math.max(0, Math.abs(ey) - (r.height + f.height) / 2); if (l <= 3 || (dx && gy > 0 && Math.abs(ey) > Math.abs(ex)) || (dx ? gx === 0 && Math.abs(ex) < f.width * .4 : gy === 0 && Math.abs(ey) < f.height * .4)) continue; const w = l + (dx ? gy * 6 + Math.abs(ey) * .4 : gx * 3 + Math.abs(ex) * .08); if (w < bw) { bw = w; best = e; } } return best; };
    const g = a.closest('[data-gruppe]'), n = (g && suche(Z.filter(e => g.contains(e)))) || suche(Z); if (n) fokus(n, false); else if (dy) { const s = a.closest('.rollt,.liste,.inhalt'); if (s) s.scrollBy({ top: dy * 90 * u }); }
  }
  const rolle = d => { const g = grund(), s = g && [...g.querySelectorAll('.rollt,.liste,.inhalt')].find(e => e.scrollHeight > e.clientHeight + 2 && sichtbar(e)); if (s && d) s.scrollBy({ top: d * 120 * u, behavior: opt.ruhig ? 'auto' : 'smooth' }); };

  // ---------------------------------------------------------------- Tasten: Name rein, Seite zuerst, dann der gemeinsame Weg
  function taste(name) {
    const s = oben(); if (moment.offen && (s || moment.faengt)) { if (name === 'ok' || name === 'zurueck') { const haelt = moment.faengt; moment.weiter(); if (haelt || !s || name === 'ok') return true; /* zurueck ueber einer offenen Seite raeumt die Meldung weg und geht in derselben Bewegung zurueck */ } else return false; }
    if (!s) { if (laedt && name === 'zurueck') raus = laedt; /* wieder zu, bevor sie da war: dann geht sie gar nicht erst auf */ return false; } if (s.def.taste && s.def.taste(name, s.api)) return true;
    const F = s.wurzel.querySelector(`[data-fuss="${name}"]`);
    switch (name) {
      case 'hoch': case 'runter': case 'links': case 'rechts': gehe(name); break;
      case 'ok': { const a = jetzt(); if (!a) gehe('runter'); else if (a._ok) a._ok(); else if (a.tagName === 'INPUT') a.focus(); else a.click(); break; }
      case 'zurueck': if (!s.def.fest) zu(); break;
      case 'vor': case 'weiter': { const r = s.wurzel.querySelector('.reiter:not(.innen)') || s.wurzel.querySelector('.reiter'); if (r) r.rutsche(name === 'vor' ? -1 : 1); else if (F) F.click(); else if (name === 'weiter') taste('ok'); break; }
      case 'vor2': case 'weiter2': { const r = s.wurzel.querySelector('.reiter.innen'); if (r) r.rutsche(name === 'vor2' ? -1 : 1); else if (F) F.click(); break; }
      default: if (F) F.click(); else return false;
    } return true;
  }
  addEventListener('keydown', e => { if (!ui.faengt || e.ctrlKey || e.metaKey || (e.target instanceof HTMLInputElement && e.key !== 'Tab')) return; setzeGeraet('maus'); let n = TASTEN[e.code]; if ((e.code === 'KeyJ' || e.code === 'KeyI' || e.code === 'KeyM') && oben() && oben().def.buch) n = 'zurueck'; /* dieselbe Taste schlaegt das Buch auf und zu */ if (n === 'weiter2' && e.shiftKey) n = 'vor2'; if (!n) return; e.preventDefault(); e.stopPropagation(); if (e.repeat && !RICHTUNG[n]) return; taste(n); }, true);
  addEventListener('pointermove', e => { if (e.pointerType === 'touch') return; if (Math.abs(e.movementX) + Math.abs(e.movementY) > 0) setzeGeraet('maus'); const s = oben(); if (!s) return; const f = e.target.closest && e.target.closest(FOKUS); if (f && f !== document.activeElement && s.wurzel.contains(f) && !f.closest('.reiter') && !(document.activeElement instanceof HTMLInputElement)) { f.focus({ preventScroll: true }); s.id = f.dataset.id || ''; } }, { passive: true });
  addEventListener('pointerdown', e => { setzeGeraet(e.pointerType === 'touch' ? 'finger' : 'maus'); moment.weiter(); }, { passive: true, capture: true });

  // Controller: Druck sofort, Richtung mit Wiederholung, rechter Stick rollt
  const alt = {}; let ri = '', riT = 0;
  function controller(dt) {
    const P = [...(navigator.getGamepads ? navigator.getGamepads() : [])].find(p => p && p.connected && p.mapping === 'standard'); if (!P) return; let ging = false;
    const an = i => P.buttons[i] && (P.buttons[i].pressed || P.buttons[i].value > .5); for (let i = 0; i < 16; ++i) { const jetztAn = an(i); if (jetztAn && !alt[i]) { ging = true; if (ui.faengt && KNOEPFE[i] && !RICHTUNG[KNOEPFE[i]]) taste(KNOEPFE[i]); } alt[i] = jetztAn; }
    const x = P.axes[0] || 0, y = P.axes[1] || 0, r = an(12) || y < -.55 ? 'hoch' : an(13) || y > .55 ? 'runter' : an(14) || x < -.55 ? 'links' : an(15) || x > .55 ? 'rechts' : ''; if (Math.hypot(x, y) > .4 || Math.hypot(P.axes[2] || 0, P.axes[3] || 0) > .4) ging = true; if (ging) setzeGeraet('pad'); if (!ui.faengt) { ri = r; riT = .4; return; }
    if (r !== ri) { ri = r; riT = .36; if (r) taste(r); } else if (r && (riT -= dt) <= 0) { riT += .085; taste(r); } const ry = P.axes[3] || 0; if (Math.abs(ry) > .2) { const g = grund(), s = g && [...g.querySelectorAll('.rollt,.liste,.inhalt')].find(e => e.scrollHeight > e.clientHeight + 2 && sichtbar(e)); if (s) s.scrollTop += ry * Math.abs(ry) * 1500 * dt * u; }
  }
  function setzeGeraet(g) { if (g === geraet && haus.dataset.geraet) return; geraet = g; haus.dataset.geraet = g; document.documentElement.classList.toggle('mit-finger', g === 'finger'); messen(); B.belege(null, g); spiel.geraet(g); }

  // ---------------------------------------------------------------- Seiten
  const text = n => kern.seite(n) || '';
  function lies(s) { const n = s.def.daten || s.def.id, t = text(n); if (t === s.text) return false; s.text = t; let d = null; try { d = t ? JSON.parse(t) : null; } catch (f) { console.error('Seite ' + n + ': ' + f.message); } const id = s.id, a = jetzt(); if (s.def.neu) s.def.neu(d, s.api); if ((!a || !a.isConnected) && s === oben()) zurecht(s, id); return true; }
  function zurecht(s, id) { const Z = ziele(); fokus((id && Z.find(e => e.dataset.id === id)) || Z.find(e => 'zuerst' in e.dataset) || Z[0]); }
  async function auf(name, wert) {
    if (oben() && oben().name === name) { oben().api.wert = wert; if (oben().def.neu) { oben().text = null; lies(oben()); } return true; } const lauft = ++lauf; let def = weg[name]; if (!def) { fehlt.add(name); return false; }
    if (typeof def === 'function') try { laedt = lauft; /* bis die Seite da ist, gehoert ihr jede Taste: sonst antwortete der Kern mit dem naechsten Druck auf eine Frage, die noch niemand sieht */ try { def = (await def()).default; } finally { if (laedt === lauft) laedt = 0; } weg[name] = def; } catch (f) { if (raus === lauft) raus = 0; delete weg[name]; fehlt.add(name); console.info('Seite ' + name + ' gibt es noch nicht: ' + f.message); return false; } if (lauft !== lauf) return false; if (raus === lauft) { raus = 0; if (!def.fest) { if (kern.befehl) kern.befehl('seite', ''); return false; } }
    const s = { name, def, id: '', text: null, vorher: document.activeElement, wurzel: el('section.seite', { 'data-seite': name, role: 'dialog', 'aria-label': def.titel || name }) }; s.api = baueApi(s, wert); if (oben()) oben().wurzel.inert = true; stapel.push(s); if (def.licht) s.wurzel.classList.add('licht'); if (def.buch) s.wurzel.append(buchband(name)); const leib = def.buch ? el('div.leib') : s.wurzel; if (def.buch) s.wurzel.append(leib);
    E.seiten.append(s.wurzel); klang('ui.auf'); if (kern.befehl) kern.befehl('seite', name); if (def.aufbau) def.aufbau(leib, s.api, wert); if (!lies(s)) zurecht(s, ''); else if (!jetzt()) zurecht(s, ''); stand(); if (document.pointerLockElement) document.exitPointerLock(); await geladen(); return true; // offen heisst: samt Formaten. Vorher stimmt keine Hoehe, und nichts laesst sich rollen
  }
  function zu(name) {
    const i = name ? stapel.findIndex(s => s.name === name) : stapel.length - 1; if (i < 0) return; const [s] = stapel.splice(i, 1); if (s.def.zu) s.def.zu(); s.wurzel.classList.add('weg'); s.wurzel.inert = true; setTimeout(() => s.wurzel.remove(), opt.ruhig ? 0 : 200); klang('ui.zu'); ++lauf;
    const o = oben(); if (o) { o.wurzel.inert = false; o.text = null; lies(o); if (!jetzt()) zurecht(o, o.id); } else if (document.activeElement && document.activeElement !== document.body) document.activeElement.blur(); if (kern.befehl) kern.befehl('seite', o ? o.name : ''); stand();
  }
  const alleZu = () => { while (stapel.length) zu(); };
  function stand() { const s = oben(); klasse(haus, 'offen', !!s); klasse(haus, 'licht', !!s && !!s.def.licht); spiel.verdeckt(!!s && !s.def.licht); if (haus.classList.contains('hochkant')) messen(); stelle(); }
  // Blaettern im Buch tauscht die Seite aus, statt sie zu stapeln
  function buchband(name) { const da = BUCH.filter(b => !fest.buch || fest.buch.includes(b[0]) || b[0] === name).map(b => ({ id: b[0], name: b[1], zeichen: b[2] })); return el('header.buchband', B.reiter(da, name, id => { const s = oben(); if (s && s.name === name) { stapel.pop(); if (s.def.zu) s.def.zu(); s.wurzel.remove(); } auf(id); })); }
  function baueApi(s, wert) {
    return { ...B, wert, fest: () => fest, opt, auftrag: t => { const r = kern.auftrag(t); neuT = 2; return r; }, befehl: (n, w = '') => { const r = kern.befehl(n, String(w)); neuT = 2; return r; }, klang, hinweis, figur, fokus: e => fokus(e), zu: () => zu(s.name), auf, frage, neu: () => { s.text = null; lies(s); }, geraet: () => geraet, seite: n => { try { return JSON.parse(text(n) || 'null'); } catch (f) { console.error('Seite ' + n + ': ' + f.message); return null; } }, moment: m => moment.neu(m) };
  }
  // Rueckfrage als Zettel ueber allem; antwortet mit wahr oder falsch
  function frage({ titel, text: t, ja = 'Ja', nein = 'Lieber nicht', gefahr = false } = {}) {
    return new Promise(fertig => { let gut = false; const name = 'frage' + ++frageNr; weg[name] = { id: name, titel, licht: true, daten: '', aufbau(w, api) { const b = B.blatt({ titel, unter: t, art: 'zettel' }); b.inhalt.append(el('div.knopfreihe', B.knopf(nein, () => api.zu(), { zuerst: gefahr, klang: '' }), B.knopf(ja, () => { gut = true; api.zu(); }, { art: gefahr ? 'gefahr' : 'haupt', zuerst: !gefahr }))); w.classList.add('mitte'); w.append(b); }, zu() { delete weg[name]; fertig(gut); } }; auf(name); });
  } let frageNr = 0;

  // ---------------------------------------------------------------- Naht: der rote Faden naeht sich um das, was gewaehlt ist
  const naht = { x: 0, y: 0, w: 0, h: 0, e: null };
  function naehe() { const a = oben() && !moment.offen ? jetzt() : null; if (!a) { klasse(E.naht, 'an', false); naht.e = null; return; } const r = a.getBoundingClientRect(), p = (a.dataset.rand !== undefined ? +a.dataset.rand : 5) * u, x = r.x - p, y = r.y - p, w = r.width + 2 * p, h = r.height + 2 * p; if (a !== naht.e) { klasse(E.naht, 'springt', !naht.e); if (!naht.e) void E.naht.offsetWidth; naht.e = a; naht.t = 9; } if (Math.abs(x - naht.x) + Math.abs(y - naht.y) + Math.abs(w - naht.w) + Math.abs(h - naht.h) > .4) { klasse(E.naht, 'mitgehen', --naht.t < 0); E.naht.style.transform = `translate(${x.toFixed(1)}px,${y.toFixed(1)}px)`; E.naht.style.width = w.toFixed(1) + 'px'; E.naht.style.height = h.toFixed(1) + 'px'; Object.assign(naht, { x, y, w, h }); } klasse(E.naht, 'an', true); }
  for (const n of ['animationend', 'transitionend']) E.seiten.addEventListener(n, naehe); // faehrt eine Seite nach dem letzten Takt noch zu Ende, rueckt die Naht nach

  // ---------------------------------------------------------------- Einstellungen, die nur die Oberflaeche betreffen, und solche aus dem Kern
  function einstellen(o) { Object.assign(opt, o); klasse(haus, 'ruhig', opt.ruhig); klasse(haus, 'immer', opt.immer); klasse(haus, 'ohne-zahlen', !opt.zahlen); haus.dataset.farben = opt.farben || ''; faerben(opt.farben || '', getComputedStyle(haus)); messen(); spiel.einstellen(opt); }
  function festlesen(rev) { if (rev === festRev) return; festRev = rev; try { fest = JSON.parse(kern.fest() || '{}'); } catch (f) { console.error('uiFest: ' + f.message); return; } B.belege(fest.tasten, geraet); if (fest.opt) einstellen(fest.opt); spiel.fest(fest); }

  // ---------------------------------------------------------------- Takt
  let kSeite = '', kAlt = '', kernMalt = false, redet = false, laedt = 0, raus = 0; const bauen = bauleiste({ E: E.spiel, klang, befehl: (n, w) => kern.befehl && kern.befehl(n, w) });
  function takt(dt) {
    controller(dt); let d = null; const t = kern.bild(); if (t) try { d = JSON.parse(t); } catch (f) { console.error('uiBild: ' + f.message); } if (d) { kAlt = d.alt || ''; if (d.ereignis && (d.seite ? fehlt.has(d.seite) : kAlt && !stapel.length)) d.ereignis = d.ereignis.filter(e => e.e !== 'meldung'); const m = d.seite ? fehlt.has(d.seite) : !!kAlt && !stapel.length; if (m !== kernMalt) haus.classList.toggle('kernmalt', kernMalt = m); } // zeichnet der Kern, zeigt er auch die Meldungen und Ansagen
    if (d) { if (d.rev !== undefined) festlesen(d.rev); if (d.seite !== undefined && d.seite !== kSeite) { kSeite = d.seite; if (kSeite && stapel.some(s => s.name === kSeite)) { while (oben().name !== kSeite) zu(); } /* zurueck auf eine Seite, die noch darunter liegt */ else if (kSeite) auf(kSeite, d.wert); else if (!kSeite && oben() && !oben().name.startsWith('frage')) alleZu(); } if (d.ereignis) for (const e of d.ereignis) if (e.e === 'meldung') hinweis(e.t); }
    spiel.takt(dt, d); if (d) { if (d.rede && !redet && typeof weg.gespraech === 'function') weg.gespraech().catch(() => {}); /* schon holen: am Ende kommt vielleicht eine Frage */ redet = !!d.rede; } if (d) bauen.zeig(stapel.length ? null : d.bauen); moment.takt(dt); const s = oben(); if (s) { if (s.def.takt) s.def.takt(dt, s.api); s.t = (s.t || 0) + dt; if ((neuT > 0 && --neuT === 0) || s.t > .5) { s.t = 0; lies(s); } } if (zettel.size && (stelleT += dt) > .2) { stelleT = 0; stelle(); } naehe();
  }

  const moment = momente({ E: E.moment, opt, klang, haus, seite: () => stapel.length > 0, spricht: () => redet || oben()?.name === 'gespraech' }), ui = { takt, auf, zu, alleZu, taste, hinweis, frage, fokus, einstellen, opt, messen, element: haus, bausteine: B, moment: m => moment.neu(m), get offen() { const s = oben(); return s ? s.name : ''; }, get faengt() { return stapel.length > 0 || laedt > 0 || moment.faengt; }, get geraet() { return geraet; }, set geraet(g) { setzeGeraet(g); }, /* Was der Kern jetzt selbst zeichnen muss (hud.ui): eine Seite, die hier fehlt, oder 'bauen', 'fernrohr', 'vorspann'. Leer: die Oberflaeche zeigt alles */ get alt() { return kSeite ? fehlt.has(kSeite) ? kSeite : '' : stapel.length ? '' : kAlt; }, get fest() { return fest; }, breite: 1, hoehe: 1, u: 1 }, spiel = anzeige({ E: E.spiel, ui, opt, klang, druck, moment, seite: n => kern.seite(n) });
  ui.anzeige = spiel; ui.vorhang = k => { B.mass(E.vorhang, 'opacity', k); }; addEventListener('resize', messen); messen(); setzeGeraet(geraet); festlesen(0); einstellen({}); return ui;
}

async function schriften(basis) { // liegt neben der Oberflaeche; beim Entwickeln im Projektordner
  const orte = basis ? [basis] : [new URL('schrift/', import.meta.url), new URL('../../Content/Fonts/', import.meta.url)]; if (document.fonts.check('800 20px "Alegreya Sans"') && [...document.fonts].some(f => /Alegreya Sans/.test(f.family))) return;
  for (const [datei, dicke] of [['AlegreyaSans-Medium.ttf', '500'], ['AlegreyaSans-ExtraBold.ttf', '800']]) for (const o of orte) try { const f = new FontFace('Alegreya Sans', `url(${new URL(datei, new URL(o, location.href))})`, { weight: dicke }); await f.load(); document.fonts.add(f); break; } catch { /* naechster Ort */ }
}
