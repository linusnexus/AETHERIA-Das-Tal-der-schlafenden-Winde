// Bedienung mit den Fingern: links entsteht der Knueppel unter dem Daumen, rechts dreht Wischen den Blick, dazu Knoepfe im Bogen um den rechten Daumen.
// Knoepfe melden «Finger_<Schluessel>» (Schluessel wie in Options.cpp), damit eine umbelegte Tastatur hier nichts veraendert.
const S = 'http://www.w3.org/2000/svg';
const ZEICHEN = { // 24 x 24, gezogen wie mit der Feder
	hieb: 'M4 20l3-3M5 15l4 4M7.5 16.5L19 5l1-1-1 5L9.500 18.500', schwer: 'M5 19l4-4M11 5l8 8-3 3-8-8zM13 3l8 8', windsprung: 'M3 8h10a3 3 0 1 0-3-3M3 12h15a3 3 0 1 1-3 3M3 16h7a2.500 2.500 0 1 1-2.500 2.500', springen: 'M12 20V5M6 10.500L12 4.500l6 6M7 20h10',
	block: 'M12 3l7.500 2.500v6c0 4.500-3 7.500-7.500 9.500-4.500-2-7.500-5-7.500-9.500v-6zM12 7v9', kraft: 'M12 12a2 2 0 1 1 2 2 4.500 4.500 0 1 1 3-7.500A7.500 7.500 0 1 0 19.500 13', ziel: 'M4 8V4h4M16 4h4v4M20 16v4h-4M8 20H4v-4M12 10.200v3.600M10.200 12h3.600', wurf: 'M9 4h6M10 4v3c-3 1.500-4.500 4-4.500 7a6.500 6.500 0 0 0 13 0c0-3-1.500-5.500-4.500-7V4M9 13l2 2 1.500-3 2.500 3', gleiter: 'M2.500 11C6 6 18 6 21.500 11L12 9.500zM7 9l5 10 5-10', benutzen: 'M8 12V6.500a1.500 1.500 0 0 1 3 0V11m0-5.500a1.500 1.500 0 0 1 3 0V11m0-3.500a1.500 1.500 0 0 1 3 0V14c0 4-2 6.500-5.500 6.500S7 19 5.500 16L4 13a1.500 1.500 0 0 1 2.500-1.500L8 13.500',
	'kraft.vor': 'M8 5l7 7-7 7', pause: 'M5 7c4-2 10 2 14 0M5 12c4-2 10 2 14 0M5 17c4-2 10 2 14 0', tagebuch: 'M12 6c-2-1.500-5-2-8-1.500v13c3-.500 6 0 8 1.500 2-1.500 5-2 8-1.500v-13c-3-.500-6 0-8 1.500zM12 6v13', bauen: 'M4 11l8-7 8 7M6 10v10h12V10M10 20v-6h4v6', waffenwechsel: 'M4 8h13l-3-3M20 16H7l3 3', drehen: 'M19 12a7 7 0 1 1-2.500-5.400M17 3v4h-4', undo: 'M8 6L4 10l4 4M4 10h10a5 5 0 0 1 0 10h-3', fertig: 'M5 13l4.500 4.500L19 7', sprint: 'M5 6l6 6-6 6M12 6l6 6-6 6' };
// Knopf: Schluessel, Name, Klasse, wann sichtbar (k Kampf, f ohne Waffe, i immer im Spiel, b Bau, a Handlung)
const KNOEPFE = [['hieb', 'Hieb', 'gross k1', 'k'], ['schwer', 'Schwerer Hieb', 'k2', 'k'], ['windsprung', 'Ausweichen', 'k3', 'k'], ['springen', 'Springen', 'k4', 'i'], ['block', 'Block', 'k5', 'k'], ['fertigkeit1', 'Erste Fertigkeit', 'klein k6', 'k', '1'], ['fertigkeit2', 'Zweite Fertigkeit', 'klein k7', 'k', '2'], ['lichtwelle', 'Dritte Fertigkeit', 'klein k8', 'k', '3'], ['kraft', 'Kraft', 'k9', 'i'], ['kraft.vor', 'Nächste Kraft', 'klein k10', 'i'], ['ziel', 'Ziel festhalten', 'klein k11', 'k'], ['wurf', 'Lichtkrug', 'klein k12', 'k'], ['waffenwechsel', 'Waffe wechseln', 'klein k13', 'k'], ['gleiter', 'Gleiter', 'k14', 'i'],
	['benutzen', 'Benutzen', 'hand', 'a'], ['pause', 'Menü', 'oben o1', 'x'], ['tagebuch', 'Tagebuch', 'oben o2', 'x'], ['bauen', 'Bauen', 'oben o3', 'x'], ['drehen', 'Drehen', 'k3', 'b'], ['undo', 'Rückgängig', 'k2', 'b'], ['kraft.vor', 'Nächstes', 'k5', 'b'], ['benutzen', 'Setzen', 'gross k1', 'b', null, 'fertig']];

export function finger({ schicht, flaeche, an, aus, zeige }) {
	let aktiv = false, stand = 1, mx = 0, my = 0, lx = 0, ly = 0, sprint = false; const halten = new Map(), feld = document.createElement('div'); feld.className = 'finger'; feld.hidden = true;
	const stock = document.createElement('div'), knauf = document.createElement('i'); stock.className = 'stock'; stock.append(knauf); feld.append(stock);
	for (const [id, name, klasse, wann, text, bild] of KNOEPFE) { const b = document.createElement('button'); b.type = 'button'; b.className = klasse; b.dataset.taste = id; b.dataset.wann = wann; b.setAttribute('aria-label', name); if (text) b.textContent = text; else { const s = document.createElementNS(S, 'svg'), p = document.createElementNS(S, 'path'); s.setAttribute('viewBox', '0 0 24 24'); p.setAttribute('d', ZEICHEN[bild ?? id] ?? ''); s.append(p); b.append(s); } feld.append(b); }
	schicht.append(feld);
	const wach = x => { if (aktiv === x) return; aktiv = x; document.body.classList.toggle('mitFinger', x); zeichne(); }, spielt = () => !(stand & 1);
	function zeichne() { feld.hidden = !aktiv || !spielt(); feld.dataset.art = stand & 32 ? 'bau' : stand & 128 ? 'kampf' : 'frei'; feld.classList.toggle('hat', !!(stand & (64 | 1024))); feld.classList.toggle('erfasst', !!(stand & 512)); }
	const taste = (n, e) => { halten.set(e.pointerId, { art: 'knopf', n, ziel: e.target }); an('Finger_' + n); e.target.classList.add('an'); };
	function steh() { lx = ly = 0; knauf.style.transform = ''; stock.classList.remove('an'); if (sprint) { sprint = false; aus('Finger_sprint'); } }

	const beginn = e => {
		if (e.pointerType === 'mouse') return; e.preventDefault(); wach(true); const b = e.target.closest?.('button[data-taste]'), x = e.clientX, y = e.clientY;
		if (!spielt()) { zeige(x, y); halten.set(e.pointerId, { art: 'seite', x, y, x0: x, y0: y, zieht: 0 }); flaeche.setPointerCapture?.(e.pointerId); return; }
		if (b) { b.setPointerCapture?.(e.pointerId); taste(b.dataset.taste, { pointerId: e.pointerId, target: b }); return; }
		if (x < innerWidth * .42 && ![...halten.values()].some(h => h.art === 'stock')) { const r = stock.offsetWidth / 2, mxx = Math.max(r + 8, Math.min(innerWidth * .42, x)), myy = Math.max(r + 8, Math.min(innerHeight - r - 8, y)); stock.style.left = mxx + 'px'; stock.style.top = myy + 'px'; stock.classList.add('an'); halten.set(e.pointerId, { art: 'stock', x: mxx, y: myy, r: r * .62 }); zieh(e); return; }
		halten.set(e.pointerId, { art: 'blick', x, y, x0: x, y0: y, t: performance.now() });
	};
	const zieh = e => {
		const h = halten.get(e.pointerId); if (!h) return; const x = e.clientX, y = e.clientY;
		if (h.art === 'stock') { let a = (x - h.x) / h.r, b = (y - h.y) / h.r; const l = Math.hypot(a, b), weit = l > 1.28; if (l > 1) { a /= l; b /= l; } const k = l < .12 ? 0 : 1; lx = a * k; ly = -b * k; knauf.style.transform = `translate(${a * h.r}px, ${b * h.r}px)`; if (weit !== sprint && (weit || l < 1.05)) { sprint = weit; (sprint ? an : aus)('Finger_sprint'); } stock.classList.toggle('eilt', sprint); }
		else if (h.art === 'blick') { const f = 1.9 * 900 / Math.max(700, innerWidth); mx += (x - h.x) * f; my -= (y - h.y) * f; h.x = x; h.y = y; }
		else if (h.art === 'seite') { const dx = x - h.x0, dy = y - h.y0; if (!h.zieht && Math.hypot(dx, dy) > 11) { h.zieht = Math.abs(dx) > Math.abs(dy) * 1.3 ? 1 : 2; if (h.zieht === 1) an('LeftMouseButton'); h.y = y; } if (h.zieht === 1) zeige(x, y); else if (h.zieht === 2) while (Math.abs(y - h.y) > 34) { const n = y < h.y ? 'MouseScrollDown' : 'MouseScrollUp'; an(n); aus(n); h.y += Math.sign(y - h.y) * 34; } }
	};
	const ende = (e, ab = false) => {
		const h = halten.get(e.pointerId); if (!h) return; halten.delete(e.pointerId);
		if (h.art === 'knopf') { aus('Finger_' + h.n); h.ziel.classList.remove('an'); } else if (h.art === 'stock') { stock.classList.remove('eilt'); steh(); }
		else if (h.art === 'seite') { if (h.zieht === 1) aus('LeftMouseButton'); else if (!h.zieht && !ab) { an('LeftMouseButton'); aus('LeftMouseButton'); } }
		else if (h.art === 'blick' && !ab && performance.now() - h.t < 260 && Math.hypot(e.clientX - h.x0, e.clientY - h.y0) < 10 && stand & (64 | 1024)) { an('Finger_benutzen'); aus('Finger_benutzen'); } // kurzes Tippen: sprechen, benutzen, weiter
	};
	for (const f of [flaeche, feld]) f.addEventListener('pointerdown', beginn); addEventListener('pointermove', zieh); addEventListener('pointerup', e => ende(e)); addEventListener('pointercancel', e => ende(e, true));
	addEventListener('touchstart', e => { if (e.target === flaeche || feld.contains(e.target)) e.preventDefault(); }, { passive: false }); // kein Doppeltipp-Zoom, keine nachgereichten Mausereignisse
	return {
		aktiv: () => aktiv, ruhe: () => { if (aktiv && !halten.size) wach(false); }, stand(s) { if (s === stand) return; const vor = stand; stand = s; if ((vor ^ s) & 1) this.los(); zeichne(); },
		los() { for (const [id, h] of halten) { if (h.art === 'knopf') { aus('Finger_' + h.n); h.ziel.classList.remove('an'); } else if (h.zieht === 1) aus('LeftMouseButton'); halten.delete(id); } stock.classList.remove('eilt'); steh(); },
		lies() { const q = { mx, my, lx, ly }; mx = my = 0; return q; },
	};
}
