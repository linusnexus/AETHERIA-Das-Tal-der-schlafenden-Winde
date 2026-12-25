// Mitwirkende: ein langes gewebtes Band, das langsam vorbeizieht. Wer selbst rollt, haelt es an.
import { stil } from './stil.js';
import { dauer } from './worte.js';

const BAND = [
	['gross', 'Aetheria'], ['', 'Das Tal der schlafenden Winde'], ['luecke'],
	['titel', 'Berge, Bäche und Häuser'], ['', 'Gerechnet, nicht gemessen. Kein Stein im Tal liegt als Bild bei.'],
	['titel', 'Stimmen, Glocken und Musik'], ['', 'Entstehen aus Zahlen, jeder Ton. Die Kühe haben trotzdem auf einer eigenen Garderobe bestanden.'],
	['titel', 'Leute, Hüter und Tiere'], ['', 'Bewegen sich nach Regeln, nicht nach Aufnahmen. Stolpern ist echte Arbeit.'], ['luecke'],
	['titel', 'Schrift'], ['', 'Alegreya Sans, The Alegreya Sans Project Authors'], ['lizenz', 'SIL Open Font License 1.1'],
	['titel', 'Bild'], ['', 'three.js, three.js authors'], ['lizenz', 'MIT License'],
	['titel', 'Vom Tal in den Browser'], ['', 'Emscripten, The Emscripten Authors'], ['lizenz', 'MIT License und University of Illinois/NCSA Open Source License'], ['luecke'],
	['titel', 'Dank'], ['', 'An alle, die Fehler gefunden und trotzdem weitergespielt haben.'], ['', 'Und an den Wind. Er kam spät, aber er kam.'], ['luecke'], ['spielzeit', ''],
];
let P = null;
export default {
	id: 'mitwirkende', titel: 'Mitwirkende', daten: 'pause', licht: true,
	aufbau(w, api) {
		stil('menue.css'); const { el } = api, band = el('div.webband', el('div.webtext', BAND.map(([art, t]) => el(art === 'gross' ? 'h1' : art === 'titel' ? 'h2' : 'p' + (art ? '.' + art : ''), t)))), roll = el('div.rollt.bandlauf', { tabindex: 0, 'data-rand': 0, 'aria-label': 'Mitwirkende' }, band); w.append(el('div.mitblatt', roll, api.fuss([{ taste: 'zurueck', text: 'Zurück', tat: () => api.zu() }])));
		P = { api, roll, y: 0, halt: 1.6 }; for (const n of ['wheel', 'pointerdown', 'touchmove']) roll.addEventListener(n, () => { if (P) P.halt = 5; }, { passive: true });
	},
	neu(d) { const e = P?.roll.querySelector('.spielzeit'); if (e) e.textContent = d && !d.titelbild && d.gespielt > 600 ? `Du bist seit ${dauer(d.gespielt)} dabei. Danke.` : 'Schön, dass du da bist.'; },
	taste(n) { if (!P || (n !== 'hoch' && n !== 'runter')) return n === 'ok' && !!P; P.halt = 5; P.roll.scrollBy({ top: (n === 'hoch' ? -1 : 1) * P.roll.clientHeight * .3, behavior: P.api.opt.ruhig ? 'auto' : 'smooth' }); return true; },
	takt(dt) { if (!P) return; if (P.halt > 0) { P.halt -= dt; P.y = P.roll.scrollTop; return; } if (P.api.opt.ruhig) return; if (Math.abs(P.y - P.roll.scrollTop) > 3) P.y = P.roll.scrollTop; P.y += dt * P.roll.clientHeight * .045; P.roll.scrollTop = P.y; },
	zu() { P = null; },
};
