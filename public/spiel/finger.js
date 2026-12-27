// Bedienung mit den Fingern: links entsteht der Knueppel unter dem Daumen, rechts dreht Wischen den Blick, im Baumodus dazu Knoepfe im Bogen um den rechten Daumen.
// Knoepfe melden «Finger_<Schluessel>» (Schluessel wie in Options.cpp), damit eine umbelegte Tastatur hier nichts veraendert.
import { zeichen } from './ui/bausteine.js';
// Knoepfe fuer den Baumodus: Schluessel, Name, Klasse, Zeichen. Alle anderen Griffe gehoeren zur Anzeige (Web/ui/anzeige.js), dort sieht man auch Ladung und Vorrat
const KNOEPFE = [['benutzen', 'Setzen', 'gross k1', 'haken'], ['drehen', 'Drehen', 'k2', 'wieder'], ['undo', 'Rückgängig', 'k3', 'zurueck'], ['kraft.vor', 'Nächstes Teil', 'k4', 'rechts'], ['kraft.zurueck', 'Voriges Teil', 'k5', 'links'], ['entfernen', 'Entfernen', 'k6', 'schere'], ['gleiter', 'Farbe wechseln', 'k7', 'farbe'], ['kompass', 'Ansicht wechseln', 'k8', 'auge'], ['bauen', 'Baumodus verlassen', 'oben o1', 'kreuz']];

export function finger({ schicht, flaeche, an, aus, zeige }) {
	let aktiv = false, stand = 1, mx = 0, my = 0, lx = 0, ly = 0, sprint = false; const halten = new Map(), feld = document.createElement('div'); feld.className = 'daumen'; feld.hidden = true;
	const stock = document.createElement('div'), knauf = document.createElement('i'); stock.className = 'stock'; stock.append(knauf); feld.append(stock);
	for (const [id, name, klasse, bild] of KNOEPFE) { const b = document.createElement('button'); b.type = 'button'; b.className = klasse; b.dataset.taste = id; b.dataset.wann = 'b'; b.setAttribute('aria-label', name); b.append(zeichen(bild)); feld.append(b); }
	schicht.append(feld);
	const wach = x => { if (aktiv === x) return; aktiv = x; document.body.classList.toggle('mitFinger', x); zeichne(); }, spielt = () => !(stand & 1);
	function zeichne() { feld.hidden = !aktiv || !spielt(); feld.classList.toggle('bau', !!(stand & 32)); }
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
	addEventListener('pointerdown', e => { if (e.pointerType !== 'mouse') wach(true); }, { capture: true, passive: true }); // auch wenn der erste Finger eine Tafel oder einen Hinweis trifft, sind die Griffe danach da
	for (const f of [flaeche, feld]) f.addEventListener('pointerdown', beginn); addEventListener('pointermove', zieh); addEventListener('pointerup', e => ende(e)); addEventListener('pointercancel', e => ende(e, true));
	addEventListener('touchstart', e => { if (e.target === flaeche || feld.contains(e.target)) e.preventDefault(); }, { passive: false }); // kein Doppeltipp-Zoom, keine nachgereichten Mausereignisse
	return {
		aktiv: () => aktiv, ruhe: () => { if (aktiv && !halten.size) wach(false); }, stand(s) { if (s === stand) return; const vor = stand; stand = s; if ((vor ^ s) & 1) this.los(); zeichne(); },
		los() { for (const [id, h] of halten) { if (h.art === 'knopf') { aus('Finger_' + h.n); h.ziel.classList.remove('an'); } else if (h.zieht === 1) aus('LeftMouseButton'); halten.delete(id); } stock.classList.remove('eilt'); steh(); },
		lies() { const q = { mx, my, lx, ly }; mx = my = 0; return q; },
	};
}
