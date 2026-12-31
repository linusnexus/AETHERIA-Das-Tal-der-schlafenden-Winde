// Schonender Anlauf. Unter Windows wird ein Programm erst bei seinem ersten Zeichnen wirklich fertig (Direct3D und der Treiber uebersetzen dann nach), und zwar auf dem Hauptfaden der Grafikseite des Browsers.
// Kommen im ersten Bild hundert neue Programme auf einmal, steht dieser Faden so lange still, dass Chrome die Grafikseite abschiesst: Das Bild ist weg, auch auf der staerksten Karte (31. Dezember 2026, RTX 5080).
// Darum zaehlt dieses Tor mit, welches Programm schon einmal gezeichnet hat, und laesst je Bild nur wenige neue durch. Der Rest wartet auf das naechste Bild, und dieses kommt erst, wenn die Grafikseite Luft hat.
// Nebenbei weiss es immer, woran sie gerade arbeitet: Das steht auf der Fehlerseite, wenn die Karte doch einmal verloren geht.
export function schonend(gl, renderer) {
	const kennt = new WeakMap(), artVon = new WeakMap(); let programm = null, art = '', ziel, rest = Infinity, neue = 0, weg = 0, stufe = 1, marke = null, ab = 0, werk = '', laengster = { ms: 0, name: '' }, offen = [], nurNeue = false; const uebersetzt = new Map();
	const name = p => renderer.info.programs?.find(x => x.program === p)?.name || 'ohne Namen', jetzt = () => performance.now();
	const zielArt = () => { const t = renderer.getRenderTarget(); if (t === ziel) return art; ziel = t; if (!t) return art = 'leinwand'; let a = artVon.get(t); if (a === undefined) artVon.set(t, a = [t.textures?.length ?? 1, t.texture?.format, t.texture?.type, +t.depthBuffer].join('.')); return art = a; }; // dasselbe Programm auf ein anderes Ziel uebersetzt Direct3D noch einmal
	function darf() { // true: zeichnen
		if (!programm) return true; const a = zielArt(); let s = kennt.get(programm); if (s?.has(a)) return !nurNeue; if (rest <= 0) { weg++; return false; } rest--; neue++; if (!s) kennt.set(programm, s = new Set()); s.add(a); offen.push(name(programm)); werk = offen.at(-1); return true;
	}
	const nutze = gl.useProgram; gl.useProgram = function (p) { programm = p; return nutze.call(gl, p); };
	const vor = (o, n) => { const alt = o?.[n]; if (alt) o[n] = function (...a) { if (darf()) alt.apply(o, a); }; };
	for (const n of ['drawElements', 'drawArrays', 'drawElementsInstanced', 'drawArraysInstanced', 'drawRangeElements']) vor(gl, n); { const m = gl.getExtension('WEBGL_multi_draw'); for (const n of ['multiDrawElementsWEBGL', 'multiDrawArraysWEBGL', 'multiDrawElementsInstancedWEBGL', 'multiDrawArraysInstancedWEBGL']) vor(m, n); }
	const setze = () => { if (marke) gl.deleteSync(marke); marke = gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0); gl.flush(); ab = jetzt(); };
	const durch = () => { if (!marke) return true; if (gl.isContextLost()) return true; if (gl.getSyncParameter(marke, gl.SYNC_STATUS) !== gl.SIGNALED) return false; const ms = jetzt() - ab; gl.deleteSync(marke); marke = null; if (ms > laengster.ms) laengster = { ms, name: [...new Set(offen)].slice(0, 4).join(', ') }; offen = []; werk = ''; stufe = ms < 60 ? Math.min(32, stufe * 2) : ms > 250 ? 1 : stufe; return true; };
	const T = {
		beginne(wieviele, nur = false) { const frei = durch(); rest = wieviele ?? (frei ? stufe : 0); nurNeue = nur; neue = weg = 0; }, // vor einem Bild: so viele neue Programme duerfen mit. nur: was schon einmal gezeichnet hat, bleibt weg, das Bild ist dann nur zum Aufwaermen gut
		fertig() { rest = Infinity; nurNeue = false; durch(); if (neue && !marke) setze(); return weg; }, // danach: so viele Aufrufe mussten warten
		immer(tun) { const r = rest, n = nurNeue; rest = Infinity; nurNeue = false; try { return tun(); } finally { rest = r; nurNeue = n; } }, // Aufnahmen, die liegen bleiben: nie auslassen
		async luft() { // warten, bis die Grafikseite alles bisherige erledigt hat
			if (gl.isContextLost()) return; const s = gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0), t = jetzt(), wo = [...new Set(offen)].slice(0, 4).join(', '); gl.flush(); ab ||= t; if (!marke) ab = t; do await new Promise(r => setTimeout(r)); while (!gl.isContextLost() && gl.getSyncParameter(s, gl.SYNC_STATUS) !== gl.SIGNALED);
			if (gl.isContextLost()) return; gl.deleteSync(s); const ms = jetzt() - t; if (ms > laengster.ms && wo) laengster = { ms, name: wo }; durch(); if (!marke) { offen = []; werk = ''; } },
		uebersetzung(namen, an) { for (const n of namen) if (an) uebersetzt.set(n, jetzt()); else uebersetzt.delete(n); },
		lage() { // ein Satz fuer die Fehlerseite
			const t = jetzt(), a = []; if (werk || offen.length) a.push(`zeichnete zum ersten Mal ${[...new Set(offen)].slice(-3).join(', ')} (seit ${((t - (ab || t)) / 1000).toFixed(1)} s)`); if (uebersetzt.size) a.push(`uebersetzte ${[...uebersetzt].slice(0, 3).map(([n, s]) => `${n} (${((t - s) / 1000).toFixed(0)} s)`).join(', ')}${uebersetzt.size > 3 ? ` und ${uebersetzt.size - 3} weitere` : ''}`.replace('uebersetzte', 'übersetzte'));
			if (laengster.ms > 200) a.push(`längster Halt ${(laengster.ms / 1000).toFixed(1)} s bei ${laengster.name}`); return a.join('; '); },
		get laengster() { return laengster; },
	};
	return T;
}
