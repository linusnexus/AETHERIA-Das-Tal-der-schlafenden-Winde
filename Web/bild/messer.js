// Zeitmesser je Durchgang: Rechenzeit in JavaScript, Aufrufe und Dreiecke, dazu die Zeit auf der Karte, wo EXT_disjoint_timer_query_webgl2 vorhanden ist. Aus = kostet nichts.
// werte(): { bilder, gesamt, rechner: { name: ms }, karte: { name: ms }, aufrufe: { name: zahl }, dreiecke: { name: zahl }, karteGesamt }
export function messer(gl, renderer, an) {
	const nichts = () => {}; if (!an) return { an: nichts, aus: nichts, bild: nichts, rechenzeit: nichts, leeren: nichts, werte: () => null, laeuft: false };
	const E = gl.getExtension('EXT_disjoint_timer_query_webgl2'), info = renderer.info.render, offen = [], frei = [], karte = new Map(), rechner = new Map(), aufrufe = new Map(), dreiecke = new Map(); let jetzt = null, t0 = 0, a0 = 0, d0 = 0, gesamt = 0, bilder = 0;
	const glatt = (m, n, w) => m.set(n, m.has(n) ? m.get(n) * .9 + w * .1 : w);
	return { laeuft: true, kannKarte: !!E,
		an(n) { jetzt = n; a0 = info.calls; d0 = info.triangles; t0 = performance.now(); if (E) { const q = frei.pop() ?? gl.createQuery(); gl.beginQuery(E.TIME_ELAPSED_EXT, q); offen.push([n, q]); } },
		aus() { if (E) gl.endQuery(E.TIME_ELAPSED_EXT); glatt(rechner, jetzt, performance.now() - t0); aufrufe.set(jetzt, info.calls - a0); dreiecke.set(jetzt, info.triangles - d0); },
		bild() { bilder++; if (!E) return; if (gl.getParameter(E.GPU_DISJOINT_EXT)) { for (const [, q] of offen) gl.deleteQuery(q); offen.length = 0; return; } while (offen.length && gl.getQueryParameter(offen[0][1], gl.QUERY_RESULT_AVAILABLE)) { const [n, q] = offen.shift(); glatt(karte, n, gl.getQueryParameter(q, gl.QUERY_RESULT) / 1e6); frei.push(q); } },
		rechenzeit(ms) { gesamt = gesamt ? gesamt * .9 + ms * .1 : ms; },
		leeren() { karte.clear(); rechner.clear(); aufrufe.clear(); dreiecke.clear(); gesamt = bilder = 0; for (const [, q] of offen) gl.deleteQuery(q); offen.length = 0; },
		werte: () => ({ bilder, gesamt, rechner: Object.fromEntries(rechner), karte: Object.fromEntries(karte), aufrufe: Object.fromEntries(aufrufe), dreiecke: Object.fromEntries(dreiecke), karteGesamt: [...karte.values()].reduce((s, x) => s + x, 0) }) };
}
// Speicher aller Texturen mitzaehlen (nur Messseite): haengt sich vor die Anlegebefehle von GL. three nennt bei krummen Kanten gebrochene Stufenzahlen
export function bildspeicher(gl) {
	const je = new Map(); let summe = 0; const byte = f => ({ [gl.RGBA16F]: 8, [gl.RGBA32F]: 16, [gl.RG16F]: 4, [gl.RG32F]: 8, [gl.R16F]: 2, [gl.R8]: 1, [gl.RG8]: 2, [gl.RGBA16UI]: 8, [gl.RGBA32UI]: 16, [gl.R16UI]: 2, [gl.RGB]: 3 })[f] ?? 4, setze = (t, n) => { if (!t) return; summe += n - (je.get(t) ?? 0); je.set(t, n); };
<<<<<<< HEAD
	const an = z => gl.getParameter({ [gl.TEXTURE_2D]: gl.TEXTURE_BINDING_2D, [gl.TEXTURE_3D]: gl.TEXTURE_BINDING_3D, [gl.TEXTURE_2D_ARRAY]: gl.TEXTURE_BINDING_2D_ARRAY, [gl.TEXTURE_CUBE_MAP]: gl.TEXTURE_BINDING_CUBE_MAP }[z] ?? gl.TEXTURE_BINDING_CUBE_MAP), stufen = (l, n) => { let s = 0; while (l-- >= 1) { s += n; n /= 4; } return s; };
=======
	const an = z => gl.getParameter({ [gl.TEXTURE_2D]: gl.TEXTURE_BINDING_2D, [gl.TEXTURE_3D]: gl.TEXTURE_BINDING_3D, [gl.TEXTURE_2D_ARRAY]: gl.TEXTURE_BINDING_2D_ARRAY, [gl.TEXTURE_CUBE_MAP]: gl.TEXTURE_BINDING_CUBE_MAP }[z] ?? gl.TEXTURE_BINDING_CUBE_MAP), stufen = (l, n) => { let s = 0; for (l = Math.floor(l); l > 0; l--) { s += n; n /= 4; } return s; }; // three gibt log2(Seite) + 1, bei krummen Seiten also eine gebrochene Zahl
>>>>>>> w/koerperbild
	const vor = (name, tun) => { const alt = gl[name]; gl[name] = function (...a) { const r = alt.apply(gl, a); tun(...a); return r; }; };
	vor('texStorage2D', (z, l, f, b, h) => setze(an(z), stufen(l, b * h * byte(f)) * (z === gl.TEXTURE_CUBE_MAP ? 6 : 1))); vor('texStorage3D', (z, l, f, b, h, t) => setze(an(z), stufen(l, b * h * t * byte(f)))); vor('texImage2D', (z, l, f, ...r) => { if (l === 0 && r.length > 4) setze(an(z), r[0] * r[1] * byte(f)); }); vor('texImage3D', (z, l, f, b, h, t) => { if (l === 0) setze(an(z), b * h * t * byte(f)); }); vor('deleteTexture', t => { summe -= je.get(t) ?? 0; je.delete(t); });
	return () => summe;
}
