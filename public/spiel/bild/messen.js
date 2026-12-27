// Messseite: echter Kern, echte Welt, acht feste Orte. Zeigt Bildfolge, Zeit auf der Karte je Durchgang, Rechenzeit, Aufrufe, Speicher.
// ?guete=, ?masse=1280x720, ?sofort=1 beginnt von selbst. window.shot({ ort: 0..7 | Name, w, h, bilder }) liefert ein Bild, window.messung das Ergebnis der letzten Runde.
import { zeichner } from './kette.js';
import { ladeKern } from './kern.js';
const $ = id => document.getElementById(id), Q = new URLSearchParams(location.search), GRENZE = 1000 / 60;
// Ort der Figur, Blickrichtung, Neigung, Stunde, Regen
const ORTE = [
	['Dorfplatz am Abend', 'platz', -2.5, 13, 21.64, 1.2, -.1, 19.2, 0], ['Dorf bei Nacht', 'nacht', -9, 13, 20.6, .7, -.1, 22.6, 0], ['Weberei von innen', 'webstube', 26.4, 26.4, 28.4, -.55, -.1, 10, 0], ['Regen im Dorf', 'regen', 5.7, 19.9, 21.8, .9, -.1, 13, 1],
	['Bach im Tal', 'bach', 47, -4.4, 21.6, 2.4, -.12, 11, 0], ['Grotte', 'grotte', 112, 4, 28, .07, -.1, 12, 0], ['Elysara', 'elysara', 300, 92, 329.3, .7, -.12, 9.6, 0], ['Umbrael', 'umbrael', 121, 29.5, -396, .3, -.1, 14, 0],
];
const GANG = { daten: 'Daten übernehmen', schatten: 'Schatten', himmelstafel: 'Himmel vorbereiten', tiefe: 'Tiefe vorab', fest: 'Boden, Häuser, Pflanzen, Figuren', himmel: 'Himmel und Wolken', tusche: 'Tuschelinien', wasser: 'Wasser', effekte: 'Glas, Lichter, Effekte', zeichen: 'Zeichen am Boden', verzerrung: 'Luftflimmern', nach: 'Glättung, Lichthof, Farben' };
const zahl = (x, n = 1) => x.toLocaleString('de-CH', { minimumFractionDigits: n, maximumFractionDigits: n }), warte = ms => new Promise(r => setTimeout(r, ms)), rahmen = () => new Promise(r => requestAnimationFrame(r)), folge = ms => (ms > 100 ? zahl(1000 / ms) : zahl(1000 / ms, 0)), sag = t => { $('stand').textContent = t; };
let core, quelle, Z, guete = Q.get('guete') ?? 'voll';

const schritt = (dt, dreh = 0) => { const t = performance.now(); core._frame(dt, 0, 0, dreh, 0, 0, 0, 0, 0, 0); return performance.now() - t; };
function stelle(o) { core._bildOrt(...o.slice(2)); for (let i = 0; i < 20; i++) schritt(1 / 30); } // die Figur faellt auf den Boden, die Kamera kommt zur Ruhe
async function richte(g) { if (Z && g === guete) return; Z?.frei(); if (Z) { const n = $('bild').cloneNode(); $('bild').replaceWith(n); } guete = g; Z = await zeichner({ leinwand: $('bild'), quelle, guete, messen: true, melde: w => sag(`Programme für die Grafikkarte entstehen … ${Math.round(w * 100)} %`), beiVerlust: () => sag('Die Grafikkarte war kurz weg, das Bild wird neu aufgebaut …'), beiRueckkehr: () => sag('') }); }
const masse = () => $('masse').value.split('x').map(Number);

async function runde() {
	for (const e of [$('los'), $('guete'), $('masse')]) e.disabled = true; $('ergebnis').hidden = $('kopie').hidden = true;
	try {
		await richte($('guete').value); const [w, h] = masse(), dauer = +(Q.get('dauer') ?? 4000), orte = []; Z.groesse(w, h); core._bildGroesse(w, h);
		for (const [nr, o] of ORTE.entries()) {
			sag(`${o[0]} (${nr + 1} von ${ORTE.length})`); stelle(o); for (let i = 0; i < 12; i++) { schritt(1 / 60); Z.bild(); await rahmen(); } // Programme und Schatten einspielen
			const M = Z.B.mess, luecken = [], kern = []; M.leeren(); let vor = await rahmen(), ende = vor + dauer; for (;;) { const jetzt = await rahmen(), d = jetzt - vor; vor = jetzt; luecken.push(d); kern.push(schritt(Math.min(.1, d / 1000), .0035)); Z.bild(); if (jetzt > ende && luecken.length > 4) break; }
			await warte(60); M.bild(); const m = M.werte(), z = Z.zahlen(); luecken.sort((a, b) => a - b); const mittel = a => a.reduce((s, x) => s + x, 0) / a.length;
			orte.push({ name: o[0], takt: mittel(luecken), zaeh: luecken[Math.floor(luecken.length * .95)], karte: M.kannKarte && m.karteGesamt ? m.karteGesamt : null, zeichner: m.gesamt, kern: mittel(kern), aufrufe: z.aufrufe, dreiecke: z.dreiecke, gaenge: M.kannKarte && m.karteGesamt ? m.karte : m.rechner });
		}
		const z = Z.zahlen(), gl = Z.B.gl, info = gl.getExtension('WEBGL_debug_renderer_info'); window.messung = { guete, w, h, orte, speicher: z.puffer, bilder: Z.B.bildbytes?.() ?? 0, stoffe: z.programme, geraet: info ? gl.getParameter(info.UNMASKED_RENDERER_WEBGL) : gl.getParameter(gl.RENDERER), wann: new Date().toISOString() };
		zeige(window.messung); sag('');
	} catch (e) { console.error(e); sag('Die Messung ist abgebrochen: ' + e.message); }
	for (const e of [$('los'), $('guete'), $('masse')]) e.disabled = false;
}

function tabelle(id, kopf, zeilen) {
	const [k, r] = $(id).children, tr = document.createElement('tr'); k.replaceChildren(tr); for (const [t, klasse] of kopf) { const th = document.createElement('th'); th.scope = 'col'; th.textContent = t; if (klasse) th.className = klasse; tr.append(th); }
	r.replaceChildren(...zeilen.map(z => { const tr = document.createElement('tr'); z.forEach((x, i) => { const td = document.createElement('td'); if (kopf[i][1]) td.className = kopf[i][1]; if (typeof x === 'object') { td.classList.add('zug'); const b = document.createElement('div'), f = document.createElement('i'); b.className = 'bahn'; b.title = x.titel; f.style.width = Math.min(100, x.wert * 100) + '%'; b.append(f); if (x.marke) { const m = document.createElement('b'); m.style.left = x.marke * 100 + '%'; b.append(m); } td.append(b); } else td.textContent = x; tr.append(td); }); return tr; }));
}
function zeige(E) {
	const karte = E.orte[0].karte !== null, last = o => (karte ? Math.max(o.karte, o.kern + o.zeichner) : o.takt), schwer = E.orte.reduce((a, o) => (last(o) > last(a) ? o : a)), l = last(schwer), langsam = E.orte.filter(o => o.takt > GRENZE * 1.15).length;
	$('urteil').textContent = !langsam ? 'Überall flüssig.' : langsam < E.orte.length / 2 ? `An ${langsam === 1 ? 'einem Ort' : langsam + ' Orten'} nicht ganz flüssig.` : 'Auf diesem Gerät zu langsam für diese Güte.';
	$('satz').textContent = `Am meisten zu tun gibt «${schwer.name}»: ${zahl(l)} Millisekunden je Bild. Für 60 Bilder in der Sekunde stehen ${zahl(GRENZE)} zur Verfügung.` + (langsam ? (/swiftshader|llvmpipe|software/i.test(E.geraet) ? ' Dieser Browser zeichnet ohne Grafikkarte. Meist hilft es, in seinen Einstellungen die Hardwarebeschleunigung einzuschalten.' : ' Eine Stufe weniger Güte oder eine kleinere Auflösung hilft.') : '');
	const max = Math.max(GRENZE * 1.25, ...E.orte.map(last)); $('erklaerung').textContent = `Balken: Zeit je Bild ${karte ? 'auf der Grafikkarte oder im Rechner, was länger dauert' : 'von einem Bild zum nächsten'}. Der Strich steht bei ${zahl(GRENZE)} Millisekunden, links davon ist es flüssig.`;
	tabelle('orte', [['Ort'], ['Zeit je Bild', 'zug'], ['ms'], ['Bilder je Sekunde'], ['Spielregeln ms', 'breit'], ['Zeichner ms', 'breit'], ['Aufrufe', 'breit'], ['Dreiecke in Mio.', 'breit']], E.orte.map(o => [o.name, { wert: last(o) / max, marke: GRENZE / max, titel: `${o.name}: ${zahl(last(o))} ms, langsame Bilder ${zahl(o.zaeh)} ms` }, zahl(last(o)), folge(o.takt), zahl(o.kern), zahl(o.zeichner), String(o.aufrufe), zahl(o.dreiecke / 1e6)]));
	const summe = new Map(); for (const o of E.orte) for (const [n, v] of Object.entries(o.gaenge)) summe.set(n, (summe.get(n) ?? 0) + v / E.orte.length); const g = [...summe].sort((a, b) => b[1] - a[1]), ganz = g.reduce((s, x) => s + x[1], 0) || 1, gm = g[0]?.[1] || 1;
	$('woher').textContent = karte ? 'Mittel über alle Orte, gemessen auf der Grafikkarte.' : 'Dieser Browser verrät die Zeit auf der Grafikkarte nicht. Die Liste zeigt darum nur die Rechenzeit im Zeichner.';
	tabelle('gaenge', [['Durchgang'], ['Zeit', 'zug'], ['ms'], ['Anteil']], g.map(([n, v]) => [GANG[n] ?? n, { wert: v / gm, titel: `${GANG[n] ?? n}: ${zahl(v, 2)} ms` }, zahl(v, 2), (v / ganz < .005 ? 'unter 1' : zahl(v / ganz * 100, 0)) + ' %']));
	$('geraet').textContent = `${E.geraet}. ${E.w} × ${E.h}, Güte «${E.guete}». Netze ${zahl(E.speicher / 1048576, 0)} MB, Bilder und Tafeln ${zahl(E.bilder / 1048576, 0)} MB, ${E.stoffe} Programme.`; $('ergebnis').hidden = $('kopie').hidden = false;
}
$('wahl').onsubmit = e => { e.preventDefault(); runde(); };
$('kopie').onclick = async () => { const t = JSON.stringify(window.messung, (k, v) => (typeof v === 'number' ? +v.toFixed(3) : v)); try { await navigator.clipboard.writeText(t); $('kopie').textContent = 'Kopiert'; } catch { prompt('Ergebnis zum Kopieren', t); } setTimeout(() => { $('kopie').textContent = 'Ergebnis kopieren'; }, 2000); };
window.shot = async o => { const w = o.w ?? 1280, h = o.h ?? 720; Z.groesse(w, h); core._bildGroesse(w, h); if (o.ort !== undefined) stelle(ORTE.find((x, i) => i === o.ort || x[1] === o.ort)); let n = o.bilder ?? 2; while (n--) { schritt(o.dt ?? 1 / 60); Z.bild(); } return $('bild').toDataURL('image/png'); };

try {
	$('guete').value = guete; if (Q.has('masse')) $('masse').value = Q.get('masse'); ({ core, quelle } = await ladeKern({ ordner: window.kernOrdner, melde: sag })); window.quelle = quelle; core._bildGroesse(1280, 720); schritt(1 / 60);
	guete = null; await richte($('guete').value); Object.defineProperty(window, 'Z', { get: () => Z }); Object.defineProperty(window, 'B', { get: () => Z.B }); stelle(ORTE[0]); Z.groesse(1280, 720); Z.bild(); sag(''); $('los').disabled = false; window.ready = true; if (Q.has('sofort')) runde();
} catch (e) { console.error(e); sag('Das Tal konnte nicht geladen werden: ' + e.message); window.kaputt = String(e.stack ?? e); }
