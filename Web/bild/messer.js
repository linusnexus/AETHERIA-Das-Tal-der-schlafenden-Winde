// Zeitmesser: Rechenzeit in JavaScript und, wo vorhanden, Zeit auf der Karte je Durchgang (EXT_disjoint_timer_query_webgl2). Aus = kostet nichts.
export function messer(gl, an) {
	const nichts = () => {}; if (!an) return { an: nichts, aus: nichts, bild: nichts, rechenzeit: nichts, werte: () => null, laeuft: false };
	const E = gl.getExtension('EXT_disjoint_timer_query_webgl2'), offen = [], frei = [], karte = new Map(), rechner = new Map(); let jetzt = null, t0 = 0, gesamt = 0, bilder = 0;
	const glatt = (m, n, w) => m.set(n, m.has(n) ? m.get(n) * .9 + w * .1 : w);
	return { laeuft: true, kannKarte: !!E,
		an(n) { jetzt = n; t0 = performance.now(); if (E) { const q = frei.pop() ?? gl.createQuery(); gl.beginQuery(E.TIME_ELAPSED_EXT, q); offen.push([n, q]); } },
		aus() { if (E) gl.endQuery(E.TIME_ELAPSED_EXT); glatt(rechner, jetzt, performance.now() - t0); },
		bild() { bilder++; if (!E) return; if (gl.getParameter(E.GPU_DISJOINT_EXT)) { for (const [, q] of offen) gl.deleteQuery(q); offen.length = 0; return; } while (offen.length && gl.getQueryParameter(offen[0][1], gl.QUERY_RESULT_AVAILABLE)) { const [n, q] = offen.shift(); glatt(karte, n, gl.getQueryParameter(q, gl.QUERY_RESULT) / 1e6); frei.push(q); } },
		rechenzeit(ms) { gesamt = gesamt ? gesamt * .9 + ms * .1 : ms; }, werte: () => ({ bilder, rechner: Object.fromEntries(rechner), karte: Object.fromEntries(karte), gesamt }) };
}
