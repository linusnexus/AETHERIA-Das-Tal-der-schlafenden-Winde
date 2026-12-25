// Allererstes Skript der Seite: faengt Fehler ab, prueft den Browser, holt den Code sicher heran und startet ihn dann.
//   <script src="./anlauf.js" data-los="./spiel.js"></script>
// Web/paket.mjs setzt es in die Seite selbst ein und nennt in data-vorab alle Module. Damit ist es immer da, auch wenn sonst nichts ankommt.
// Klassisches Skript mit altem Wortschatz (kein ?. und ??), damit auch ein alter Browser die Absage noch lesen kann.
(function () {
	'use strict';
	const ich = document.currentScript, los = ich.dataset.los, vorab = JSON.parse(ich.dataset.vorab || '[]');
	const kennung = (/\/f\/([0-9a-f]+)\//.exec(los) || [])[1] || '';
	const A = window.anlauf = {fehler: [], hinweise: [], geholt: 0, gesamt: vorab.length, kennung: kennung, zeige: zeige, zu: zu, sag: sag, neuladen: neuladen};

	// Fruehe Fehler sammeln. bericht.js uebernimmt spaeter diese Liste und das Lauschen (A.nehmer)
	const nimm = function (e) { if (A.nehmer) A.nehmer(e); else A.fehler.push(e); };
	addEventListener('error', function (e) { if (e.error || e.message) nimm({fehler: e.error || Error(e.message), ort: e.filename + ':' + e.lineno, weit: false}); }, true);
	addEventListener('unhandledrejection', function (e) { nimm({fehler: e.reason instanceof Error ? e.reason : Error(String(e.reason)), ort: '', weit: true}); });

	function sag(text) { const s = document.getElementById(ich.dataset.text || 'state'); if (s) s.textContent = text; }

	/* Karte ueber allem. o: {titel, absaetze: [], knoepfe: [[Text, Handlung, wichtig]], genau: Text, zu: Handlung bei Esc} */
	let karte = null, vorher = null;
	function el(art, klasse, text) { const e = document.createElement(art); if (klasse) e.className = klasse; if (text) e.textContent = text; return e; }
	function zeige(o) {
		if (!document.body) return addEventListener('DOMContentLoaded', function () { zeige(o); });
		zu();
		if (!document.getElementById('faden-stil')) { const s = el('style'); s.id = 'faden-stil'; s.textContent = stil; document.head.append(s); }
		vorher = document.activeElement;
		karte = el('div', 'faden-schleier'); const k = el('section', 'faden-karte'); karte.append(k);
		k.setAttribute('role', 'alertdialog'); k.setAttribute('aria-modal', 'true'); k.setAttribute('aria-labelledby', 'faden-titel');
		k.innerHTML = riss; // fester Text, keine Daten
		const t = el('h2', '', o.titel); t.id = 'faden-titel'; k.append(t);
		(o.absaetze || []).forEach(function (x) { if (x) k.append(el('p', '', x)); });
		const reihe = el('div', 'faden-knoepfe'); k.append(reihe);
		(o.knoepfe || []).forEach(function (b) {
			const n = el('button', b[2] ? 'wichtig' : '', b[0]); n.type = 'button'; reihe.append(n);
			n.addEventListener('click', function () {
				const r = b[1](n); // eine Handlung darf warten lassen und einen neuen Text fuer den Knopf liefern
				if (r && r.then) { n.disabled = true; r.then(function (neu) { n.disabled = false; if (neu) n.textContent = neu; }, function (e) { n.disabled = false; n.textContent = 'Hat nicht geklappt'; nimm({fehler: e, ort: b[0], weit: false, still: true}); }); }
			});
		});
		if (o.genau) {
			const d = el('details'), pre = el('pre', '', typeof o.genau === 'function' ? '' : o.genau); d.append(el('summary', '', 'Für Neugierige'), pre);
			d.addEventListener('toggle', function () { if (d.open && typeof o.genau === 'function') pre.textContent = o.genau(); });
			const c = el('button', 'klein', 'Bericht kopieren'); c.type = 'button';
			c.addEventListener('click', function () {
				if (!pre.textContent && typeof o.genau === 'function') pre.textContent = o.genau();
				const fertig = function () { c.textContent = 'Kopiert'; }, sonst = function () { d.open = true; getSelection().selectAllChildren(pre); c.textContent = 'Markiert, jetzt kopieren'; };
				if (navigator.clipboard) navigator.clipboard.writeText(pre.textContent).then(fertig, sonst); else sonst();
			});
			d.append(c, el('small', '', 'Dieser Bericht bleibt auf deinem Gerät. Nichts wird verschickt.')); k.append(d);
		}
		// Tasten gehoeren der Karte, nicht dem Spiel dahinter; Tab bleibt drin
		karte.addEventListener('keydown', function (e) {
			e.stopPropagation();
			if (e.key === 'Escape' && o.zu) { zu(); o.zu(); }
			if (e.key !== 'Tab') return;
			const alle = [].slice.call(k.querySelectorAll('button:not(:disabled),summary')), i = alle.indexOf(document.activeElement);
			e.preventDefault(); if (alle.length) alle[(i + (e.shiftKey ? alle.length - 1 : 1)) % alle.length].focus();
		});
		['keyup', 'pointerdown', 'pointerup', 'mousedown', 'mouseup', 'wheel', 'touchstart'].forEach(function (n) { karte.addEventListener(n, function (e) { e.stopPropagation(); }); });
		if (document.pointerLockElement) document.exitPointerLock();
		(document.fullscreenElement || document.body).append(karte);
		const erst = k.querySelector('.wichtig') || k.querySelector('button'); if (erst) erst.focus({preventScroll: true});
		return karte;
	}
	function zu() { if (!karte) return; karte.remove(); karte = null; if (vorher && vorher.focus) vorher.focus({preventScroll: true}); }

	/* Von selbst neu laden, aber nie im Kreis: je Grund hoechstens n-mal in dieser Sitzung */
	function neuladen(grund, n) {
		let bisher = 0;
		try { bisher = Number(sessionStorage.getItem('anlauf.' + grund)) || 0; sessionStorage.setItem('anlauf.' + grund, bisher + 1); } catch (e) { bisher = n; }
		if (bisher >= n) return false;
		location.reload(); return true;
	}

	function mangel() {
		const ok = window.HTMLScriptElement && HTMLScriptElement.supports && HTMLScriptElement.supports('importmap') && window.WebAssembly && window.indexedDB &&
			WebAssembly.validate(new Uint8Array([0, 97, 115, 109, 1, 0, 0, 0, 1, 5, 1, 96, 0, 1, 123, 3, 2, 1, 0, 10, 10, 1, 8, 0, 65, 0, 253, 15, 253, 98, 11])); // Rechnen in Viererpaketen (SIMD)
		if (!ok) return {titel: 'Dieser Browser ist zu alt für das Tal.', absaetze: ['Das Spiel braucht Chrome oder Edge ab Fassung 111, Firefox ab 113 oder Safari ab 16.4.', 'Am besten den Browser erneuern und diese Seite noch einmal öffnen.']};
		const gl = document.createElement('canvas').getContext('webgl2');
		if (!gl || !(gl.getExtension('EXT_color_buffer_float') || gl.getExtension('EXT_color_buffer_half_float')))
			return {titel: 'Dieser Browser gibt keine 3D-Grafik frei.', absaetze: ['Das Tal wird mit WebGL 2 gezeichnet, und das ist hier ' + (gl ? 'nur teilweise vorhanden.' : 'nicht vorhanden oder abgeschaltet.'), 'Meist hilft eines davon: in den Einstellungen des Browsers die Hardwarebeschleunigung einschalten, den Grafiktreiber erneuern, den Browser neu starten.']};
		const wer = String(gl.getParameter(gl.RENDERER)) + ' ' + (gl.getExtension('WEBGL_debug_renderer_info') ? gl.getParameter(37446) : '');
		A.karte = wer.trim();
		if (/swiftshader|llvmpipe|basic render|software/i.test(wer)) A.hinweise.push('Dieser Browser zeichnet ohne Grafikkarte. Das Spiel läuft so nur sehr langsam. Einschalten lässt sie sich in den Einstellungen unter «Hardwarebeschleunigung».');
		if (navigator.deviceMemory && navigator.deviceMemory < 4) A.hinweise.push('Dieses Gerät hat wenig Arbeitsspeicher. Andere Reiter zu schliessen hilft.');
		const weg = gl.getExtension('WEBGL_lose_context'); if (weg) weg.loseContext();
		return null;
	}

	const pause = function (ms) { return new Promise(function (f) { const u = setTimeout(f, ms); addEventListener('online', function () { clearTimeout(u); f(); }, {once: true}); }); };
	async function eins(url) {
		for (let n = 0; ; ++n) {
			let antwort = null;
			try {
				antwort = await fetch(url, n > 2 ? {cache: 'reload'} : {});
				if (antwort.ok) { await antwort.arrayBuffer(); ++A.geholt; dispatchEvent(new Event('anlauf')); if (A.riss) { A.riss = false; sag('Die Verbindung steht wieder.'); } return; }
			} catch (e) { antwort = null; }
			if (antwort && antwort.status === 404) { const neu = await fetch('./fassung.json', {cache: 'no-store'}).then(function (a) { return a.json(); }).catch(function () { return null; }); if (neu && neu.kennung !== kennung) throw {neu: true}; if (neu && n > 1) throw Error('Auf dem Server fehlt ' + url); }
			A.riss = true; sag(antwort ? 'Der Server antwortet gerade nicht richtig. Neuer Versuch …' : 'Die Verbindung ist abgerissen. Neuer Versuch …');
			await pause(Math.min(8000, 500 * Math.pow(1.7, n)));
		}
	}

	async function start() {
		const fehlt = mangel(); if (fehlt) { sag(''); A.halt = true; return zeige(fehlt); }
		try {
			await Promise.all(vorab.map(eins)); // danach liegt alles im Zwischenspeicher, der Import kann nicht mehr abreissen
			await import(los);
		} catch (e) {
			if (e.neu) { if (!neuladen('neu.' + kennung, 1)) zeige({titel: 'Es gibt eine neue Fassung.', absaetze: ['Der Server hat das Spiel gerade erneuert. Einmal neu laden, dann geht es weiter.'], knoepfe: [['Neu laden', function () { location.reload(); }, true]]}); return; }
			if (e instanceof TypeError && /import|module|fetch|load/i.test(e.message) && neuladen('import', 2)) return;
			nimm({fehler: e, ort: los, weit: true, start: true});
			if (!A.nehmer) zeige({titel: 'Das Spiel kommt nicht in Gang.', absaetze: ['Beim Laden ist etwas schiefgegangen. Deine Spielstände sind davon nicht betroffen.', 'Neu laden hilft meistens.'], knoepfe: [['Neu laden', function () { location.reload(); }, true]], genau: String(e.stack || e) + '\n' + navigator.userAgent});
		}
	}

	// Ein Faden, der gerissen ist: das Zeichen der Karte. Rot tragen im Spiel nur Drachen, Schnuere, Wimpel und Baender
	const riss = '<svg viewBox="0 0 320 34" aria-hidden="true"><g fill="none" stroke="#d8432b" stroke-linecap="round"><path stroke-width="3.2" d="M-4 14C40 6 74 25 112 17c12-3 19-7 25-3"/><path stroke-width="1.5" d="M134 13c5-4 8-7 13-7M136 15c6 0 9 3 14 2M134 16c3 4 5 8 10 10"/><path stroke-width="3.2" d="M324 20c-41 9-77-13-112-6-9 2-15 6-21 5"/><path stroke-width="1.5" d="M193 18c-5-1-9-6-15-6M192 20c-6 1-8 5-14 4"/></g></svg>';
	const stil = '.faden-schleier{position:fixed;inset:0;z-index:99999;display:grid;place-items:center;overflow:auto;padding:16px;background:#0d1724b8;backdrop-filter:blur(3px);touch-action:auto;user-select:text;-webkit-user-select:text;pointer-events:auto}' +
		'.faden-karte{box-sizing:border-box;width:min(560px,100%);padding:22px 30px 24px;color:#1d2636;background:radial-gradient(120% 90% at 20% 0,#fbf3df,#efe2c4);border:1px solid #a9833a;outline:1px solid #a9833a66;outline-offset:-7px;border-radius:5px;box-shadow:0 18px 60px #000a;font:500 17px/1.5 "Alegreya Sans",system-ui,sans-serif;text-align:left}' +
		'.faden-karte svg{display:block;width:calc(100% + 60px);margin:0 -30px 6px}.faden-karte h2{margin:0 0 10px;font-size:27px;line-height:1.15;font-weight:800;text-wrap:balance}.faden-karte p{margin:0 0 10px;max-width:none}' +
		'.faden-knoepfe{display:flex;flex-wrap:wrap;gap:10px;margin:18px 0 0}.faden-karte button{min-height:48px;padding:8px 18px;font:inherit;font-weight:800;color:#1d2636;background:#fffaf0;border:1px solid #a9833a;border-radius:4px;cursor:pointer;touch-action:manipulation}' +
		'.faden-karte button.wichtig{color:#fff8e6;background:#24405c;border-color:#24405c}.faden-karte button:hover{filter:brightness(1.07)}.faden-karte button:focus-visible,.faden-karte summary:focus-visible{outline:3px solid #c8922e;outline-offset:2px}.faden-karte button:disabled{opacity:.6;cursor:default}' +
		'.faden-karte details{margin-top:18px;border-top:1px solid #a9833a66;padding-top:12px}.faden-karte summary{cursor:pointer;width:max-content}.faden-karte pre{max-height:32vh;overflow:auto;margin:10px 0;padding:10px;font:12px/1.45 ui-monospace,Consolas,monospace;white-space:pre-wrap;overflow-wrap:anywhere;background:#fffaf0;border:1px solid #a9833a55}' +
		'.faden-karte button.klein{min-height:44px;margin:0 12px 0 0;font-size:15px}.faden-karte small{display:inline-block;font-size:14px;opacity:.8;margin-top:8px}@media(max-height:460px){.faden-karte{padding:12px 22px 14px;font-size:15px}.faden-karte svg{display:none}.faden-karte h2{font-size:21px}.faden-karte p{margin-bottom:6px}.faden-knoepfe{margin-top:10px}}';

	start();
})();
