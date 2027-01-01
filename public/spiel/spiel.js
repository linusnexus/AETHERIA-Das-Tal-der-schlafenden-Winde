// Das Spiel im Browser: laden, dann je Bild Eingaben an den Kern, Schritt, Bild, Tafel. Keine Spielregeln hier, die stehen alle im Kern.
// Adresse: ?bild=alt alter Zeichner, ?guete=voll|hoch|mittel|leicht, ?sofort=1 beginnt ohne Klick, ?rate=1 zeigt die Bildrate, ?probe=1 laeuft nur auf Abruf
import { prepare, baue, start, pruefe, alsStoerung, Stoerung, merkeAusfall, letzterAusfall, sperre } from './start.js';
import { ersteStufe } from './bild/stufe.js';
import * as Datei from './speicher.js';
import { steuerung, STAND } from './steuerung.js';
import { tafel, schrift } from './tafel.js';
import { Klang, ausKern as klangQuelle } from './klang/klang.js';
import { oberflaeche, SEITEN } from './ui/ui.js';
import vorhanden from './ui/da.js'; // Dateien in ui/, schreibt Web/spiel.sh

const $ = id => document.getElementById(id), Q = new URLSearchParams(location.search), STUFEN = ['leicht', 'mittel', 'hoch', 'voll'], ALT = Q.get('bild') === 'alt', warte = ms => new Promise(r => setTimeout(r, ms)), rahmen = () => new Promise(r => requestAnimationFrame(r));
const grob = matchMedia('(pointer: coarse)').matches, spur = { zeiten: {}, fehler: [] };
let core, quelle, Z, T, E, D, U = null, A = null, foto = null, alterZeichner = null; // Tafel des Kerns, Eingabe, Dateien, Oberflaeche, Anschluss der Menueseiten
const klang = new Klang(); // rechnet schon, waehrend die Welt entsteht, und wartet auf die erste Beruehrung
// Seiten, die es als HTML gibt, zeichnet der Kern nicht mehr (Befehl «aussen»); alle anderen zeichnet er weiter selbst
const AUSSEN = { titel: 'titel', pause: 'menue', tagebuch: 'tagebuch', einstellungen: 'einstellungen steuerung', staende: 'sichern laden', koop: 'koop', muster: 'muster', laden: 'handel', brett: 'brett', gespraech: 'gespraech', held: 'held', grund: 'land', abspann: 'abspann', karte: 'karte', tasche: 'tasche', werte: 'werte', fertigkeiten: 'fertigkeiten' };

// ------------------------------------------------------------------ Vorhang
const vorhang = { // eine Schnur laeuft ueber das Webfach, so weit wie geladen ist
	x: 0, text: '', sag(x, text) { if (x > this.x) { this.x = x; $('schnur').style.transform = `scaleX(${x})`; $('schiffchen').style.transform = `translateX(${x * 100}%)`; $('fach').setAttribute('aria-valuenow', Math.round(x * 100)); } if (text && text !== this.text) { this.text = text; $('stand').textContent = text; } },
	fehler(e) { const s = alsStoerung(e); console.error(s.cause ?? s); spur.fehler.push(String((s.cause ?? s).stack ?? s)); document.body.dataset.lage = 'fehler'; $('vorhang').hidden = false; $('hinweis').hidden = true; $('fehlerTitel').textContent = s.message; $('fehlerRat').textContent = s.rat ?? ''; $('neuLaden').focus();
		if (s.wieder) { const bis = Date.now() + s.wieder, w = letzterAusfall(); $('einfach').hidden = false; $('fehlerWas').hidden = false; const z = () => { const n = Math.ceil((bis - Date.now()) / 1000); if (n <= 0) { location.reload(); return; } $('fehlerWas').textContent = `Es geht weiter in ${Math.floor(n / 60)}:${String(n % 60).padStart(2, '0')}.${w ? ' Für die Fehlersuche: ' + w : ''}`; setTimeout(z, 500); }; z(); } },
};
$('neuLaden').onclick = () => location.reload();

// ------------------------------------------------------------------ Bildgroesse
let breite = 0, hoehe = 0, schaerfe = 1, groesseNeu = true;
const PUNKTE = { leicht: 2.1e6, mittel: 3e6, hoch: 3.7e6, voll: 5.6e6 }; // so viele Bildpunkte hoechstens
function masse() { // Bildpunkte: volle Schaerfe bis zum Doppelten, auf dem Handy etwas weniger
	const f = $('feld'), d = Math.min(devicePixelRatio || 1, grob ? 1.75 : 2), viel = f.clientWidth * f.clientHeight * d * d, max = sparsam ? 1e6 : PUNKTE[guete] ?? 5.6e6, s = viel > max ? d * Math.sqrt(max / viel) : d; const b = Math.max(320, Math.round(f.clientWidth * s)), h = Math.max(200, Math.round(f.clientHeight * s)); schaerfe = s;
	if (b === breite && h === hoehe) return; breite = b; hoehe = h; groesseNeu = true; core._bildGroesse(b, h); core._masse(Math.min(1.7, Math.max(1, 620 / Math.max(300, f.clientHeight)))); T?.groesse(b, h); Z?.groesse(b, h);
}

// ------------------------------------------------------------------ Zeichner
let guete = null, baut = false, nochBau = false, bleibt = null, andere = 0, stumm = false; // bleibt: Abzug des letzten Bilds, bis das neue steht
const wunschStufe = () => STUFEN[core.ccall('option', 'number', ['string'], ['guete'])];
// Eine andere Guete braucht andere Programme und Ziele: neu aufbauen auf frischer Leinwand, auch waehrend das Spiel hinter einem Menue ruht. Kommt derweil schon der naechste Wunsch, geht es danach gleich weiter
async function richte(stufe, { sag, neu = false, ...frueh } = {}) { // frueh: spaeter, angestossen, heize fuer den ersten Aufbau (Web/bild/kette.js)
	if (ALT || (stufe === guete && !neu)) return; if (baut) { nochBau = true; return; } baut = true;
	try {
		if (kernSteht && STUFEN.indexOf(stufe) > (gemerkt()?.stufe ?? 9)) { sparsam = false; merke(null); } // von Hand wieder hoeher gestellt
		const K = await import('./bild/kette.js'), wahl = foto ? await import('./ui/wahl.js') : null; do {
			nochBau = false; if (Z) { haltFest(); Z.frei(); Z = null; const n = $('bild').cloneNode(); $('bild').replaceWith(n); }
			guete = stufe; Z = await K.zeichner({ leinwand: $('bild'), quelle, guete: sparsam ? K.SPARSAM : wahl ? wahl.guete(stufe, K.GUETE) : stufe, melde: sag, ...frueh, selbst: true, beiVerlust: verlust,
				vorschlag: n => core.ccall('melde', null, ['string'], [`Das Bild stockt. In den Einstellungen hilft die Bildqualität «${n}».`]) });
			if (T) masse(); if (breite) Z.groesse(breite, hoehe); if (T) await laufeAn(); groesseNeu = true; seit = performance.now(); A?.gebaut(); if (kernSteht) stufe = wunschStufe();
		} while (nochBau);
	} finally { baut = false; if (document.body.dataset.lage === 'spielt') heizeVor(); }
}
// Das erste Bild in Haeppchen (Web/bild/schonend.js). Nur zur Fehlersuche (?anlauf=1): der Absturz unter Windows kam nicht von der Menge, sondern von einem Eckenshader, den Direct3D nicht uebersetzen kann (glsl/schatten.glsl)
const laufeAn = async sag => { if (!ALT && Z && Q.has('anlauf')) { const t = performance.now(); await Z.anlauf?.(sag); spur.zeiten.anlauf = Math.round(performance.now() - t); spur.halt = Z.tor?.laengster; } };
// Der Browser hat dem Spiel die Grafikkarte entzogen: zu viel auf einmal, zu wenig Speicher, ein neuer Treiber oder der Ruhezustand. Die alte Leinwand kommt oft nie zurueck, darum eine neue, und nach einem Verlust kurz nach dem
// Aufbau eine Stufe leichter: Dieselbe Last holte denselben Ausfall. Die leichtere Stufe steht auch in localStorage, falls nur noch Neuladen hilft
const MERK = 'aetheria.grafik.3', ALT_MERK = ['aetheria.grafik', 'aetheria.grafik.2']; /* 3: Was vor dem 1. Januar 2027 gemerkt wurde, kam von dem Eckenshader, den Direct3D nicht uebersetzen konnte, und sagt nichts ueber die Karte. Es hielt auch starke Karten auf der Notstufe fest, darum einmal heilen */ let sparsam = false, seit = 0, verluste = 0, senke = -1, kernSteht = false, rettung = null, geraet = { karte: '' };
const gemerkt = () => { try { return JSON.parse(localStorage.getItem(MERK)) ?? null; } catch { return null; } }, merke = w => { try { if (w) localStorage.setItem(MERK, JSON.stringify(w)); else localStorage.removeItem(MERK); } catch { /* gesperrt: dann eben nur fuer diesmal */ } };
function leichter(ganz) { // naechste Stufe nach unten, true, solange es eine gibt; ganz: gleich die kleinste
	const n = STUFEN.indexOf(guete); if (sparsam) return false; if (ganz) { senke = 0; sparsam = true; } else if (n > 0) senke = n - 1; else sparsam = true; merke({ stufe: ganz ? 0 : Math.max(0, n - 1), sparsam }); if (senke >= 0 && kernSteht) befehl('regler', 'guete ' + senke); return true;
}
const wo = () => `${geraet.karte || 'unbekannte Grafikkarte'}, ${sparsam ? 'sparsam' : guete}, ${breite} × ${hoehe}, ${document.body.dataset.lage}${document.body.dataset.lage === 'laedt' ? ' ' + Math.round(vorhang.x * 100) + ' %' : ''}`;
// Auf das Ende der Sperre warten und sagen, wie lange es noch geht
async function warteSperre(streng) { for (let n; (n = sperre(streng)) > 0;) { const s = Math.ceil(n / 1000); $('hinweis').hidden = false; $('hinweis').textContent = `Der Browser hält die Grafikkarte noch ${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')} zurück. Danach geht es von selbst weiter.`; await warte(250); } }
function verlust(grund) {
	verluste++; (spur.verluste ??= []).push({ guete: sparsam ? 'sparsam' : guete, nach: Math.round((performance.now() - seit) / 1000), grund }); merkeAusfall(`${wo()}${grund ? ', ' + grund : ''}`); $('hinweis').textContent = 'Die Grafikkarte hat ausgesetzt. Das Bild kommt gleich zurück …'; $('hinweis').hidden = false; rettung ??= rette().finally(() => { rettung = null; });
}
async function rette() {
	const wach = async () => { while (document.hidden) await warte(400); }, spielt = () => document.body.dataset.lage === 'spielt'; let mehr = !document.hidden && performance.now() - seit < 240000, gesenkt = false, gescheitert = false;
	for (const [nr, pause] of [900, 6000].entries()) { // nur zwei Versuche: Nach wenigen Ausfaellen hintereinander sperrt Chrome 3D fuer alle Seiten. Gibt er keine Leinwand mehr her, wartet der zweite, bis die Sperre vorbei ist
		await warte(pause); await warteSperre(nr > 0 && gescheitert); await wach(); while (baut || !kernSteht) await warte(200); if (mehr) gesenkt = leichter(nr > 0) || gesenkt; mehr = true; const vorher = verluste; let fehler = null;
		try { await richte(senke >= 0 ? STUFEN[senke] : guete, { neu: true }); } catch (e) { fehler = e; gescheitert = true; console.warn('Kein neues Bild:', e); }
		if (!fehler && Z?.stand === 'bereit') { stille = 0; if (spielt()) for (let t = 0; t < 4000 && verluste === vorher; t += 200) await warte(200); if (verluste === vorher) { $('hinweis').hidden = true; if (gesenkt && spielt()) core.ccall('melde', null, ['string'], ['Die Grafikkarte war überlastet. Das Bild läuft jetzt eine Stufe leichter, in den Einstellungen lässt es sich ändern.']); return true; } }
	}
	sichereJetzt(); $('einfach').hidden = false; $('fehlerWas').hidden = false; $('fehlerWas').textContent = `Für die Fehlersuche: ${verluste} Aussetzer, ${letzterAusfall()}`;
	vorhang.fehler(new Stoerung('Der Browser gibt die Grafikkarte nicht mehr frei.', 'Dein Spiel ist gesichert. Gib in der Adresszeile chrome://restart ein (in Edge edge://restart) und komm wieder her, das Bild startet dann leichter. Hilft das nicht: den Treiber der Grafikkarte aktualisieren oder einen anderen Browser nehmen.', Error('Grafikkarte entzogen'))); return false;
}
$('einfach').onclick = () => { const u = new URL(location.href); u.searchParams.set('bild', 'alt'); location.href = u.href; };
function haltFest() { // die alte Leinwand ist gleich leer; ihr letztes Bild bleibt als Abzug liegen, sonst klaffte hinter dem Menue ein schwarzes Loch
	if (bleibt || Z.bild() === false) return; const c = document.createElement('canvas'); c.width = breite; c.height = hoehe; c.getContext('2d', { alpha: false }).drawImage($('bild'), 0, 0, breite, hoehe); c.className = 'bleibt'; $('bild').after(c); bleibt = c;
}

// ------------------------------------------------------------------ Laden
async function lade() {
	const uhr = (n, t) => { spur.zeiten[n] = Math.round(performance.now() - t); }, t0 = performance.now(); vorhang.sag(.01, 'Das Webfach wird bespannt'); geraet = pruefe();
	const allein = await Datei.einzeln(() => { angehalten = 'anderswo'; zeigeSperre(); }); if (!allein.frei) { document.body.dataset.lage = 'zweimal'; await new Promise(r => { $('hier').onclick = r; }); await allein.nimm(); document.body.dataset.lage = 'laedt'; }
	if (!ALT) { import('./bild/kette.js').then(K => K.holeTeile()).catch(() => {}); import('./bild/rechner.js').then(R => R.NAMEN.forEach(R.rechne)).catch(() => {}); } // neben dem Kern her; was hier fehlt, meldet der Zeichner
	const paket = await prepare(x => vorhang.sag(.02 + x * .28, 'Der Spielkern lädt')); core = paket.core;
	if (core._standKarte && Datei.verbinde) { const m = await import('./ui/anschluss.js'); foto = m.fotograf({ leinwand: () => bleibt ?? $('bild'), nochmal: () => { stille = 0; } }); Datei.verbinde(Datei.ausKern(core, foto.bitte)); } // der Kern prueft jeden Stand
	const [dateien] = await Promise.all([Datei.speicher({ beiFehler: () => A || core.ccall('melde', null, ['string'], ['Speichern hat nicht geklappt. Der Speicher des Browsers ist voll oder gesperrt.']) }), schrift(n => '../schrift/' + n).catch(e => console.warn('Schrift fehlt', e))]); uhr('geholt', t0);
	D = dateien; for (const [n, t] of D.dateien) core.ccall('datei', null, ['string', 'string'], [n, t]); core.sichern = (n, t) => D.sichere(n, t);
	const krank = (() => { try { return ALT_MERK.some(k => localStorage.getItem(k)); } catch { return false; } })(), frisch = krank || !D.dateien.has('optionen'), war = gemerkt(), erste = Math.min(ersteStufe(geraet.karte, grob), war?.stufe ?? 3), gewaehlt = STUFEN.indexOf(Q.get('guete')); sparsam = gewaehlt < 0 && !!war?.sparsam; if (war && gewaehlt < 0) senke = war.stufe; /* letztes Mal ging die Grafikkarte verloren */ let steht = null, zeichnet = null;
	if (!ALT) { // Der Zeichner beginnt vor der Welt: seine Programme uebersetzt die Grafikkarte, waehrend der Kern rechnet
		const { ausKern } = await import('./bild/quelle.js'), t = performance.now(); quelle = ausKern(core); const welt = new Promise(r => { steht = r; }), los = new Promise(r => { zeichnet = richte(STUFEN[gewaehlt >= 0 ? gewaehlt : frisch ? erste : Math.min(war?.stufe ?? 3, Math.max(0, Math.round(+(/^w guete ([\d.]+)/m.exec(D.dateien.get('optionen'))?.[1] ?? 3))))], { spaeter: welt, angestossen: r, heize: MENSCHEN, sag: x => { if (!steht) vorhang.sag(.74 + x * .22, 'Licht und Farben mischen sich'); } }); });
		zeichnet.catch(() => {}); await Promise.race([los, zeichnet.catch(() => {}), warte(6000)]); uhr('angestossen', t); // ein Fehler kommt unten an die Reihe
	}
	const t1 = performance.now(); spur.teile = (await baue(core, (x, text) => vorhang.sag(.30 + x * .40, text))).map(Math.round); uhr('welt', t1);
	const t2 = performance.now();
	if (ALT) { alterZeichner = await import('./viewer.js'); core._altesBild(); core.mesh = alterZeichner.receive.bind(null, false); core.lights = []; start(core, paket.light); alterZeichner.setLights(core.lights); core.mesh = alterZeichner.receive.bind(null, true); }
	else quelle.sammle(() => start(core, paket.light));
	uhr('start', t2); klang.verbinde(klangQuelle(core));
	if (frisch) befehl('regler', 'guete ' + erste); if (krank) try { ALT_MERK.forEach(k => localStorage.removeItem(k)); } catch { /* gesperrt */ } if (gewaehlt >= 0) befehl('regler', 'guete ' + gewaehlt); if (senke >= 0) befehl('regler', 'guete ' + Math.min(senke, core.ccall('option', 'number', ['string'], ['guete']))); kernSteht = true; steht?.(); steht = null; // ab hier darf der Zeichner die Welt lesen
	const ruf = core.ccall, kern = { fest: () => ruf('uiFest', 'string'), bild: () => ruf('uiBild', 'string'), seite: n => ruf('uiSeite', 'string', ['string'], [n]), auftrag: x => ruf('uiAuftrag', 'number', ['string'], [x]), befehl }, da = new Set(vorhanden);
	E = steuerung({ flaeche: $('feld'), schicht: $('schicht'), schreibfeld: $('schreibfeld'), masse: () => schaerfe, hinweis: an => { $('hinweis').textContent = 'Klicken zum Weiterspielen'; $('hinweis').hidden = !an; } });
	U = await oberflaeche({ wurzel: $('ui'), kern, klang: id => klang.spiel(id), druck: E.druck, schrift: '../schrift/', seiten: Object.fromEntries(Object.keys(SEITEN).filter(n => !da.has(n)).map(n => [n, null])) }); befehl('aussen', ['spiel', ...(da.has('bauleiste') ? ['bauen'] : []), ...Object.keys(AUSSEN).filter(n => da.has(n)).map(n => AUSSEN[n])].join(' '));
	if (foto) { const m = await import('./ui/anschluss.js'); A = m.anschluss({ ui: U, option: n => ruf('option', 'number', ['string'], [n]), nach: () => Z?.B?.teile.nach, nochmal: () => { stille = 0; }, neuBauen: () => richte(wunschStufe(), { neu: true }).catch(e => vorhang.fehler(e)) }); kern.befehl = A.befehl(kern.befehl); }
	import('./dienst.js').then(d => d.verbindeKonto(() => !(stand & STAND.titel))).catch(e => console.warn('Konto', e)); // ohne Dienst bleibt alles in diesem Browser
	const t4 = performance.now(), sag = x => vorhang.sag(.74 + x * .22, 'Licht und Farben mischen sich'); await zeichnet; while (rettung) if (!await rettung) return; await richte(wunschStufe(), { sag }); A?.gebaut(); uhr('zeichner', t4); // die zweite Zeile baut nur, wenn der Kern eine andere Guete will als oben geraten
	if (!ALT) { const t = performance.now(), uhrwerk = setInterval(() => vorhang.sag(.965, 'Die Leute ziehen sich an'), 500); await Promise.race([Promise.all(MENSCHEN.map(n => Z.B?.teile.koerper?.vorheizen(n))), new Promise(r => setTimeout(r, 90000))]); clearInterval(uhrwerk); uhr('menschen', t); } // ohne ihre Programme staende man nach dem Laden ohne Koerper da, nur der Gleiter schwebte
	T = tafel($('tafel'), core); masse(); new ResizeObserver(masse).observe($('feld')); addEventListener('resize', masse);
	await paket.vorrat; while (rettung) if (!await rettung) return; const t5 = performance.now(); ein(1 / 30, true); await laufeAn(x => vorhang.sag(.965 + x * .004, 'Das Tal erwacht')); while (rettung) if (!await rettung) return; for (let i = 0; i < 3; i++) { ein(1 / 30); await rahmen(); vorhang.sag(.97 + i * .01, 'Das Tal erwacht'); } uhr('erstesBild', t5); vorhang.sag(1, 'Das Tal ist bereit'); spur.zeiten.ganz = Math.round(performance.now() - t0);
	while (rettung) if (!await rettung) return; document.body.dataset.lage = 'bereit'; fuelleVorrat(); if (Q.has('sofort')) beginne(); else { $('los').hidden = false; $('los').focus({ preventScroll: true }); await new Promise(r => { $('los').onclick = r; }); beginne(true); }
}
const befehl = (n, w = '') => { const r = core.ccall('uiBefehl', 'number', ['string', 'string'], [n, w]); if (r && n === 'laden') Datei.geladen(w); if (r && n === 'neu') Datei.neuerLauf(); return r; }; // ein anderes Spiel ist ein anderer Durchgang, seine Staende duerfen die bisherigen nicht verdraengen
function beginne(mitGeste = false) {
	document.body.dataset.lage = 'spielt'; $('vorhang').addEventListener('transitionend', () => { $('vorhang').hidden = true; }, { once: true }); setTimeout(() => { $('vorhang').hidden = true; }, 1200);
	if (mitGeste && grob) { const g = document.documentElement; (g.requestFullscreen?.({ navigationUI: 'hide' }) ?? Promise.resolve()).then(() => screen.orientation?.lock?.('landscape')).catch(() => {}); navigator.wakeLock?.request('screen').catch(() => {}); }
	vor = performance.now(); if (!Q.has('probe')) requestAnimationFrame(bild); heizeVor(Q.has('probe')); // ?probe=1: den Takt gibt Tests/browser.mjs
}
// Waehrend das Titelbild laeuft: Programme aller Tiere und Hueter bauen; die Menschen sind schon vor «bereit» dran, nach einem Wechsel der Guete kommen sie hier zuerst, damit keiner beim ersten Anblick fehlt
const MENSCHEN = ['figur', 'kleid', 'haar'];
// Tiere und die grossen Gegner im Voraus bauen, hinter dem fertigen Bild (die Hueter bauen sich im Kern, wenn man auf sie zugeht): am Anfang steht keiner in Sicht, und wer doch frueher gebraucht wird, baut sich beim ersten Blick selbst (Aether/Larder.h). Je Bild hoechstens ein Stueck
let vorrat = null; const fuelleVorrat = () => vorrat ??= (async () => { const t = performance.now(); for (let k = 0, n = core._vorratTeile(); k < n; k++) { await rahmen(); await warte(0); core._vorratTeil(k); } spur.zeiten.vorrat = Math.round(performance.now() - t); })();
async function heizeVor(nurMenschen = false) {
	const z = Z, namen = new Set(MENSCHEN), heize = async () => { for (const n of namen) { if (Z !== z || ALT) return false; await z.B?.teile.koerper?.vorheizen(n); } return Z === z; }; if (!nurMenschen) namen.add('ruestung+kleid');
	if (!await heize() || nurMenschen) return; await vorrat; namen.clear(); for (let k = 0, n; (n = core.UTF8ToString(core._vorratHaut(k))); k++) namen.add(n); await heize(); // nach den Stuecken stehen die Haeute der Hueter, '' nach der letzten
}
document.addEventListener('fullscreenchange', () => { if (document.fullscreenElement) navigator.keyboard?.lock?.(['Escape']).catch(() => {}); else navigator.keyboard?.unlock?.(); });

// ------------------------------------------------------------------ Takt
let vor = 0, stand = STAND.titel | STAND.zeiger, rest = 0, haelt = 0, angehalten = '', stille = 0, letzte = 0, wachse = 0; const luecken = [];
// Ein Bild: Eingaben, Schritte des Kerns, Anzeige. ohneBild: nur rechnen (Gastgeber mit verdecktem Reiter)
function ein(dt, ohneBild = false) {
	const e = E.lies(), c = core.ccall; if (U.faengt) { e.press.length = 0; e.tipp = ''; e.mx = e.my = e.lx = e.ly = e.rx = e.ry = 0; e.bewegt = false; } // die offene Seite bekommt die Eingaben, Loslassen geht immer durch
	 if (e.press.length || e.release.length) c('tasten', null, ['string', 'string'], [e.press.join(' '), e.release.join(' ')]); if (e.tipp) c('tippen', null, ['string'], [e.tipp]); if (e.verloren) core._verloren();
	const t = performance.now(); stand = core._schritt(dt, e.mx, e.my, e.cx, e.cy, e.lx, e.ly, e.rx, e.ry, (e.bewegt ? 1 : 0) | (e.finger ? 2 : 0)); spur.kern = performance.now() - t; E.neuerStand(stand); if (stand & STAND.neu) stille = 0;
	haelt = Math.min(.07, core._halt()); const w = core._stoss(); if (w > .12 && !(stand & STAND.haelt)) E.ruettle(w * .9, w * .6 + .1, 90 + w * 160);
	for (let r = c('wunsch', 'string'); r; r = c('wunsch', 'string')) erfuelle(r);
	if (ohneBild) return; const ruht = !!(stand & STAND.haelt) && !groesseNeu; stille = ruht ? stille + 1 : 0; const t2 = performance.now();
	if (stille < 3) { if (ALT) altesBild(); else if (Z && Z.bild() !== false) { groesseNeu = false; bleibt?.remove(); bleibt = null; foto?.nachBild(); } else if (bleibt) foto?.nachBild(); } spur.zeichner = performance.now() - t2; T.bild(); const t3 = performance.now(); U.takt(dt); klang.bild(ruht); if (klang.vorrat.stumm !== stumm && (stumm = klang.vorrat.stumm)) core.ccall('melde', null, ['string'], ['Der Ton lädt gerade nicht. Es wird weiter versucht.']); spur.seite = performance.now() - t3; // angehalten bleibt das letzte Bild stehen, nur die Tafel lebt
}
function altesBild() { // der alte Zeichner nimmt Auftraege wie die Vorschau (Tools/Preview/viewer.js)
	alterZeichner.clearMoving(); core.lights = []; core._draw(); const p = core._sicht() >>> 2, v = Array.from(core.HEAPF32.subarray(p, p + 32)), hide = [...alterZeichner.names()].filter(id => !core.ccall('visible', 'number', ['string'], [id]));
	window.shot({ w: breite, h: hoehe, from: v.slice(0, 3), to: v.slice(3, 6), fov: Math.atan(Math.tan(v[6] * Math.PI / 360) * hoehe / breite) * 360 / Math.PI, hour: v[7], rain: v[8], wet: v[9], over: v[10], t: v[11], exp: v[12], under: v[13], sunv: v.slice(14, 17), body: v.slice(17, 20), world: v.slice(20, 24), sight: v.slice(24, 28), push: v.slice(28), lights: core.lights, hide })?.catch?.(e => vorhang.fehler(e)); groesseNeu = false;
}
function bild(jetzt) {
	if (angehalten || document.body.dataset.lage === 'fehler') return; requestAnimationFrame(bild); let dt = (jetzt - vor) / 1000; vor = jetzt; if (dt <= 0) return; if (letzte++ > 2) { luecken.push(dt); if (luecken.length > 240) luecken.shift(); }
	if (haelt > 0) { haelt -= dt; rest = Math.min(.1, rest + dt); if (haelt > 0) { T.bild(); return; } dt = 0; } // Innehalten nach dem Treffer: nur das Bild, die Rechnung holt danach auf, Eingaben sammeln sich
	dt = Math.min(.1, dt + rest); rest = 0;
	try { ein(dt); } catch (e) { angehalten = 'fehler'; vorhang.fehler(e); return; }
	if (++wachse % 30 === 0) { rateZeigen(); andere = wunschStufe() === guete ? 0 : andere + 1; if (andere > 1) { andere = 0; richte(wunschStufe()).catch(e => vorhang.fehler(e)); } } // meist war anschluss.js schneller; hier kommt nach, was der Kern selbst umstellt
}
function rateZeigen() { const an = Q.has('rate') || core.ccall('option', 'number', ['string'], ['bildrate']) > 0; $('rate').hidden = !an; if (!an || !luecken.length) return; const s = [...luecken].sort((a, b) => a - b), m = s.reduce((a, b) => a + b, 0) / s.length; $('rate').textContent = `${Math.round(1 / m)} Bilder/s · Kern ${spur.kern.toFixed(1)} ms · Zeichner ${spur.zeichner.toFixed(1)} ms`; }

// Wuensche des Kerns an das Programm
function erfuelle(r) {
	const [art] = r.split(' ');
	if (art === 'ende') { if (document.fullscreenElement) document.exitFullscreen().catch(() => {}); befehl('titel'); core.ccall('melde', null, ['string'], ['Gesichert. Du kannst den Reiter schliessen.']); }
	else if (art === 'gastgeber' || art === 'beitreten') core.ccall('wunschNein', null, ['string'], ['Gemeinsam spielen geht im Browser noch nicht.']);
}

// Verdeckter Reiter: sichern und ruhen. Ein Gastgeber rechnet weiter, seine Uhr laeuft im Worker, weil der Browser hier die Zeit anhaelt
let uhr = null;
const sichereJetzt = () => { if (!core || document.body.dataset.lage !== 'spielt') return; if (core._sichern()) { const t = core.ccall('dateiText', 'string', ['string'], ['auto']); if (t) D.notiere('auto', t); D.fertig().then(() => { if (!document.hidden) D.vergissNotiz(); }); } };
document.addEventListener('visibilitychange', () => {
	if (document.hidden) { sichereJetzt(); if (stand & STAND.wirt) { uhr = new Worker(URL.createObjectURL(new Blob(['setInterval(() => postMessage(0), 50)'], { type: 'text/javascript' }))); let v = performance.now(); uhr.onmessage = () => { const t = performance.now(); ein(Math.min(.1, (t - v) / 1000), true); v = t; }; } }
	else { uhr?.terminate(); uhr = null; vor = performance.now(); letzte = 0; stille = 0; D?.vergissNotiz(); if (grob && document.fullscreenElement) navigator.wakeLock?.request('screen').catch(() => {}); }
});
addEventListener('pagehide', sichereJetzt);
function zeigeSperre() { document.body.dataset.lage = 'anderswo'; $('vorhang').hidden = false; sichereJetzt(); }

window.aetheria = { spur, get core() { return core; }, get stand() { return stand; }, get zeichner() { return Z; }, get eingabe() { return E; }, get ui() { return U; }, klang, ein, luecken, STAND }; // fuer Proben
lade().catch(e => vorhang.fehler(e));
