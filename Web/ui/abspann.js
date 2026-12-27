// Abspann der Geschichte: ein gewebtes Band, das langsam vorbeizieht. Der Text kommt aus dem Kern und haengt an den eigenen Antworten (Private/ViewSaga.cpp, Saga/Abspann.cpp).
// Geht nach dem letzten Stich von selbst auf und steht danach im Tagebuch.
import { stil } from './stil.js';
import { dauer } from './worte.js';

let P = null;
const TON = { gross: 'h1', titel: 'h2' };
export default {
	id: 'abspann', titel: 'Abspann', licht: true,
	aufbau(w, api) {
		const { el } = api, band = el('div.webtext'), roll = el('div.rollt.bandlauf', { tabindex: 0, 'data-rand': 0, 'aria-label': 'Abspann' }, el('div.webband.sagaband', band)); w.append(el('div.mitblatt', roll, api.fuss([{ taste: 'zurueck', text: 'Ins Tal zurück', tat: () => api.zu() }])));
		P = { api, roll, band, y: 0, halt: 1.6, da: false }; const ich = P; Promise.all([stil('menue.css'), stil('saga.css')]).then(() => { ich.da = true; }); // ohne Formate ist nichts zu rollen, das Band wartet
		for (const n of ['wheel', 'pointerdown', 'touchmove']) roll.addEventListener(n, () => { if (P) P.halt = 5; }, { passive: true });
	},
	neu(d) {
		if (!P || !d) return; const { el } = P.api; P.band.replaceChildren(...d.band.map(q => el(TON[q.a] || 'p' + (q.a ? '.' + q.a : ''), q.t.replace(/([^:·]) · /g, '$1\u00a0· '))), el('h2', 'Und jetzt?'), ...d.offen.map(q => el('p.offen', el('b', q.a), q.t)), el('p.luecke'), ...(d.gespielt > 600 ? [el('p.spielzeit', `Du hast ${dauer(d.gespielt)} im Tal verbracht. Danke, dass du geblieben bist.`)] : []));
	},
	taste(n) { if (!P || (n !== 'hoch' && n !== 'runter')) return n === 'ok' && !!P; P.halt = 5; P.roll.scrollBy({ top: (n === 'hoch' ? -1 : 1) * P.roll.clientHeight * .3, behavior: P.api.opt.ruhig ? 'auto' : 'smooth' }); return true; },
	takt(dt) { if (!P || !P.da) return; if (P.halt > 0) { P.halt -= dt; P.y = P.roll.scrollTop; return; } if (P.api.opt.ruhig) return; if (Math.abs(P.y - P.roll.scrollTop) > 3) P.y = P.roll.scrollTop; P.y += dt * P.roll.clientHeight * .045; P.roll.scrollTop = P.y; },
	zu() { P = null; },
};
