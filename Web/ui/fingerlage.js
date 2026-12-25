// Fingerknoepfe verschieben: die echten Knoepfe der Anzeige (oder aus Web/finger.js) stehen da, ein Zug mit dem Finger setzt sie um. Gespeichert in wahl.js, in Hundertsteln der kuerzeren Bildseite.
import { stil } from './stil.js';
import * as W from './wahl.js';

let P = null; const ARTEN = [['kampf', 'Im Kampf'], ['frei', 'Unterwegs'], ['bau', 'Beim Bauen']];
export default {
	id: 'fingerlage', titel: 'Knöpfe verschieben', daten: '', licht: true,
	aufbau(w, api) {
		stil('menue.css'); const { el } = api, F = document.querySelector('.finger:not(.hud)'); P = { api, w, F, vorher: F && { hidden: F.hidden, art: F.dataset.art, hat: F.classList.contains('hat') }, zieht: null, lage: { ...W.wahl.finger.lage } }; const da = F || document.querySelector(W.KNOEPFE);
		const wort = el('p', da ? 'Zieh jeden Knopf dorthin, wo dein Daumen ihn sucht.' : 'Die Knöpfe erscheinen, sobald du das Spiel mit dem Finger berührst.'), feld = el('div.fingerfeld', el('div.fingerwort', el('h1', 'Knöpfe verschieben'), wort, F && api.reiter(ARTEN.map(([id, name]) => ({ id, name })), 'kampf', art => { F.dataset.art = art; }, { innen: true }), el('div.knopfreihe', api.knopf('Alles zurück', () => { P.lage = {}; W.setzeFinger({ lage: {} }); }, { art: 'leise' }), api.knopf('Fertig', () => api.zu(), { art: 'haupt', zuerst: true }))));
		document.body.classList.add('fingerlage'); if (F) { F.hidden = false; F.dataset.art = 'kampf'; F.classList.add('hat'); } w.append(feld); feld.addEventListener('pointerdown', fass); feld.addEventListener('pointermove', zieh); for (const n of ['pointerup', 'pointercancel']) feld.addEventListener(n, lass);
	},
	takt() { if (P?.F?.hidden) P.F.hidden = false; }, // finger.js versteckt sie bei offener Seite
	zu() { if (!P) return; const { F, vorher } = P; document.body.classList.remove('fingerlage'); if (F) { F.hidden = vorher.hidden; if (vorher.art) F.dataset.art = vorher.art; F.classList.toggle('hat', vorher.hat); } P = null; },
};
const nah = () => Math.min(innerWidth, innerHeight) / 100;
function fass(e) { if (!P || e.target.closest('.fingerwort')) return; let best = null, weit = 34; for (const b of document.querySelectorAll(W.KNOEPFE)) { const r = b.getBoundingClientRect(); if (!r.width) continue; const d = Math.hypot(e.clientX - r.x - r.width / 2, e.clientY - r.y - r.height / 2) - r.width / 2; if (d < weit) { weit = d; best = b; } } if (!best) return; e.currentTarget.setPointerCapture(e.pointerId); const r = best.getBoundingClientRect(), l = P.lage[W.knopfname(best)] ?? [0, 0]; P.zieht = { b: best, x: e.clientX, y: e.clientY, l, r }; best.classList.add('an'); P.api.klang('ui.waehlen'); }
function zieh(e) { const q = P?.zieht; if (!q) return; const n = nah(), dx = Math.min(innerWidth - 4 - q.r.right, Math.max(4 - q.r.left, e.clientX - q.x)), dy = Math.min(innerHeight - 4 - q.r.bottom, Math.max(4 - q.r.top, e.clientY - q.y)); P.lage[W.knopfname(q.b)] = [+(q.l[0] + dx / n).toFixed(2), +(q.l[1] + dy / n).toFixed(2)]; W.wahl.finger.lage = { ...P.lage }; W.richteFinger(); }
function lass() { const q = P?.zieht; if (!q) return; q.b.classList.remove('an'); P.zieht = null; W.setzeFinger({ lage: { ...P.lage } }); P.api.klang('ui.ok'); }
