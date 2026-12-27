// Fingerknoepfe verschieben: die echten Knoepfe der Anzeige (oder aus Web/finger.js) stehen da, ein Zug mit dem Finger setzt sie um. Gespeichert in wahl.js, in Hundertsteln der kuerzeren Bildseite.
import { stil } from './stil.js';
import * as W from './wahl.js';

let P = null; const ARTEN = [['kampf', 'Im Kampf'], ['frei', 'Unterwegs'], ['bau', 'Beim Bauen']]; // Im Kampf und unterwegs zeigt die Anzeige ihre Griffe, im Baumodus finger.js seine
function richte() { // jedes Bild: die Anzeige und finger.js richten ihre Klassen selbst nach dem Spiel, hier gilt die gewaehlte Art
	const { F, H, art } = P; document.body.classList.toggle('legtBau', art === 'bau'); if (F) { F.hidden = art !== 'bau'; F.classList.add('bau'); } H?.classList.toggle('kampf', art === 'kampf');
}
export default {
	id: 'fingerlage', titel: 'Knöpfe verschieben', daten: '', licht: true,
	aufbau(w, api) {
		stil('menue.css'); const { el } = api, F = document.querySelector('.daumen'), H = document.querySelector('.hud.finger'); P = { api, w, F, H, art: H || !F ? 'kampf' : 'bau', vorher: { hidden: F?.hidden, bau: F?.classList.contains('bau'), kampf: H?.classList.contains('kampf') }, zieht: null, lage: { ...W.wahl.finger.lage } }; const arten = ARTEN.filter(([id]) => id === 'bau' ? F : H);
		const wort = el('p', arten.length ? 'Zieh jeden Knopf dorthin, wo dein Daumen ihn sucht.' : 'Die Knöpfe erscheinen, sobald du das Spiel mit dem Finger berührst.'), feld = el('div.fingerfeld', el('div.fingerwort', el('h1', 'Knöpfe verschieben'), wort, arten.length > 1 && api.reiter(arten.map(([id, name]) => ({ id, name })), P.art, art => { P.art = art; richte(); }, { innen: true }), el('div.knopfreihe', api.knopf('Alles zurück', () => { P.lage = {}; W.setzeFinger({ lage: {} }); }, { art: 'leise' }), api.knopf('Fertig', () => api.zu(), { art: 'haupt', zuerst: true }))));
		document.body.classList.add('fingerlage'); richte(); w.append(feld); feld.addEventListener('pointerdown', fass); feld.addEventListener('pointermove', zieh); for (const n of ['pointerup', 'pointercancel']) feld.addEventListener(n, lass);
	},
	takt() { if (P) richte(); },
	zu() { if (!P) return; const { F, H, vorher } = P; document.body.classList.remove('fingerlage', 'legtBau'); if (F) { F.hidden = vorher.hidden; F.classList.toggle('bau', vorher.bau); } H?.classList.toggle('kampf', vorher.kampf); P = null; },
};
const nah = () => Math.min(innerWidth, innerHeight) / 100;
function fass(e) { if (!P || e.target.closest('.fingerwort')) return; let best = null, weit = 34; for (const b of document.querySelectorAll(W.KNOEPFE)) { const r = b.getBoundingClientRect(); if (!r.width) continue; const d = Math.hypot(e.clientX - r.x - r.width / 2, e.clientY - r.y - r.height / 2) - r.width / 2; if (d < weit) { weit = d; best = b; } } if (!best) return; e.currentTarget.setPointerCapture(e.pointerId); const r = best.getBoundingClientRect(), l = P.lage[W.knopfname(best)] ?? [0, 0]; P.zieht = { b: best, x: e.clientX, y: e.clientY, l, r }; best.classList.add('an'); P.api.klang('ui.waehlen'); }
function zieh(e) { const q = P?.zieht; if (!q) return; const n = nah(), dx = Math.min(innerWidth - 4 - q.r.right, Math.max(4 - q.r.left, e.clientX - q.x)), dy = Math.min(innerHeight - 4 - q.r.bottom, Math.max(4 - q.r.top, e.clientY - q.y)); P.lage[W.knopfname(q.b)] = [+(q.l[0] + dx / n).toFixed(2), +(q.l[1] + dy / n).toFixed(2)]; W.wahl.finger.lage = { ...P.lage }; W.richteFinger(); }
function lass() { const q = P?.zieht; if (!q) return; q.b.classList.remove('an'); P.zieht = null; W.setzeFinger({ lage: { ...P.lage } }); P.api.klang('ui.ok'); }
