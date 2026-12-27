// Titelseite: der Schriftzug wird gestickt, sein letzter Faden ist die Schnur eines roten Drachens, das andere Ende knotet sich an den gewaehlten Eintrag.
// Wer losgeht, dem zieht der Drachen die ganze Stickerei aus dem Bild.
import { schriftzug } from './stick.js';
import { tuch, seil, vorstich, knoten, klammer, drachen, nadel, schnur, wind } from './leine.js';
import { standbild } from './standbild.js';
import { steckbrief, wann } from './worte.js';
import { stil } from './stil.js';
import { raum } from './wechsel.js';
import * as S from '../speicher.js';
import * as K from '../konto.js';

const NAEHT = 2.3, REISST = .85; // Sekunden
let T = null;

export default {
	id: 'titel', titel: 'Aetheria', daten: '', licht: true, fest: true,
	aufbau(w, api) {
		w.style.opacity = 0; stil('menue.css').then(() => { w.style.opacity = ''; }); /* nie nackt zeigen; der Fokus geht schon */ const { el } = api, marke = el('h1.marke', { 'aria-label': 'Aetheria' }), foto = el('button.titelfoto', { type: 'button', tabindex: -1, hidden: true, 'aria-hidden': 'true' }), wahl = el('nav.titelwahl', { 'data-gruppe': '', 'aria-label': 'Hauptmenü' });
		T = { w, api, el, marke, wahl, foto, t: 0, an: 0, st: 'naeht', reisst: 0, ruhig: api.opt.ruhig, tuch: null, kx: 0, ky: 0, kvx: 0, kvy: 0, zieh: seil(34, { lang: 1.02, schwere: 420 }), halt: seil(20, { lang: 1.10, schwere: 1500 }), drachen: drachen(), schwung: 0, schwungV: 0, ab: [] };
		w.append(el('div.titelblatt', el('header', marke, el('p.unterzeile', 'Das Tal der schlafenden Winde')), wahl, foto, el('footer.titelfuss', el('span.titelnote'), api.taste('ok', '.leise'), el('span', 'wählen')))); T.tuch = tuch(w.firstChild); foto.addEventListener('click', () => w.querySelector('[data-id=weiter]')?.click());
		eintraege(null); auffrischen(); T.ab.push(S.bei('geaendert', auffrischen), K.bei(auffrischen)); const neu = () => { T && (T.masz = ''); }; addEventListener('resize', neu); T.ab.push(() => removeEventListener('resize', neu)); const heim = () => { if (!T || T.st !== 'reisst') return; T.st = 'naeht'; T.t = 0; T.reisst = 0; T.masz = ''; T.gewaehlt = true; T.w.classList.remove('geht'); auffrischen(); }; /* aus dem Baukasten zurueck: die Stickerei entsteht neu */ addEventListener('heldzu', heim); T.ab.push(() => removeEventListener('heldzu', heim));
	},
	neu() { if (T) auffrischen(); },
	taste(n) { if (!T) return false; if (n !== 'ok') T.gewaehlt = true; if (T.st === 'reisst') return true; if (T.st === 'naeht' && n === 'ok' && !T.gewaehlt && T.t < NAEHT * .6) { T.eilig = true; return true; } return n === 'zurueck'; },
	takt(dt) { if (T) zeichne(Math.min(dt, .05)); },
	zu() { if (!T) return; for (const f of T.ab) f(); T.foto.firstChild?.weg?.(); T = null; },
};

// ------------------------------------------------------------------ Eintraege
let holt = 0;
async function auffrischen() { const n = ++holt; let l; try { l = await S.liste(); } catch (e) { l = []; T?.api.hinweis(e.message); } if (!T || n !== holt) return; T.liste = l; eintraege(S.juengster(l)); }
function eintraege(j) {
	const { el, wahl, api, foto } = T, war = wahl.contains(document.activeElement) ? document.activeElement.dataset.id : '', k = j?.stand.karte, zeile = (id, name, tat, o = {}) => { const b = el('button.titelzeile' + (o.gross ? '.gross' : ''), { type: 'button', 'data-id': id, 'data-zuerst': o.zuerst || undefined, 'data-rand': 0 }, el('span', name), o.unter && el('small', o.unter), o.neben && el('small.neben', o.neben)); b.classList.add('f'); b.addEventListener('click', () => { if (T?.st === 'reisst') return; api.klang('ui.ok'); tat(); }); return b; };
	const da = !!j, stimmt = T.liste, hatWas = stimmt?.some(p => p.kopf);
	wahl.replaceChildren(...[
		da && zeile('weiter', 'Weiterspielen', () => weiter(j.stand.id), { gross: true, zuerst: true, unter: steckbrief(k), neben: j.ersatz ? 'Der jüngste Stand ist beschädigt, dieser hier ist heil.' : (j.name && !['auto', 'schnell'].includes(j.platz) ? `«${j.name}», ` : '') + 'gesichert ' + wann(j.stand.zeit) }),
		zeile('neu', 'Neues Spiel', neuesSpiel, { gross: !da, zuerst: !da, unter: da ? '' : 'Ein Tal, eine Weberei und ein Wind, der nicht aufwacht.' }),
		(hatWas || !stimmt) && zeile('laden', 'Spielstände', () => api.auf('staende', 'laden')), !hatWas && stimmt && zeile('laden', 'Spielstand aus Datei holen', () => api.auf('staende', 'laden')),
		K.eingerichtet() && zeile('konto', K.stand().wer ? 'Konto' : 'Anmelden', () => api.auf('konto'), { unter: K.stand().fragen.length ? 'Zwei Fassungen eines Standes. Wähle, welche gilt.' : K.stand().wer ? K.stand().wer.anzeige : '' }),
		zeile('koop', 'Gemeinsam spielen', () => api.auf('koop')), zeile('einstellungen', 'Einstellungen', () => api.auf('einstellungen')), zeile('mitwirkende', 'Mitwirkende', () => api.auf('mitwirkende')),
	].filter(Boolean)); const f = wahl.querySelector(`[data-id="${war}"]`) ?? (document.activeElement === document.body || war ? wahl.querySelector('[data-zuerst]') : null), erst = !T.gewaehlt && wahl.querySelector('[data-zuerst]'); if ((erst || f) && !T.w.inert) api.fokus(erst || f);
	if (foto.dataset.stand !== (j?.stand.id ?? '')) { foto.firstChild?.weg?.(); foto.dataset.stand = j?.stand.id ?? ''; foto.hidden = !da; foto.replaceChildren(...da ? [standbild(j.stand)] : []); }
}
// Was nur in Selbstsicherung oder Schnellstand liegt, bekommt vorher einen eigenen Platz
async function weiter(id) { const { api } = T; try { if (!await raum(api, id)) return; } catch (e) { api.hinweis(e.message); return auffrischen(); } if (T) los(() => S.oeffneStand(id, { trotzdem: true })); }
async function neuesSpiel() {
	const { api } = T; try { if (!await raum(api)) return; } catch (e) { if (!await api.frage({ titel: 'Der alte Stand liess sich nicht zur Seite legen', text: e.message + ' Neu beginnen kannst du trotzdem, der alte Stand bleibt in der Selbstsicherung.', ja: 'Neu beginnen', nein: 'Zurück', gefahr: true })) return; }
	if (T) los(() => { if (!api.befehl('neu')) throw new Error('Das Spiel antwortet nicht.'); S.neuerLauf(); });
}
async function los(tat) {
	const X = T, { api } = X; X.api.klang('ui.moment'); X.st = 'reisst'; X.reisst = 0; X.w.classList.add('geht'); const warte = new Promise(f => { X.weg = f; }); if (X.ruhig) X.weg(); await warte;
	try { await tat(); } catch (e) { if (T !== X) return; X.st = 'naeht'; X.t = 0; X.reisst = 0; X.masz = ''; X.w.classList.remove('geht'); api.hinweis(e.message); auffrischen(); }
}

// ------------------------------------------------------------------ Zeichnen
function vermessen() {
	const X = T, m = `${innerWidth}x${innerHeight}x${devicePixelRatio}x${document.documentElement.style.fontSize}`; if (X.masz === m) return true; const rem = parseFloat(getComputedStyle(document.documentElement).fontSize), hoch = parseFloat(getComputedStyle(X.marke).getPropertyValue('--versal')) * rem; if (!(hoch > 0)) return false; /* menue.css ist noch unterwegs */ X.masz = m; X.rem = rem; X.hoch = hoch;
	const alt = X.zug; X.zug = schriftzug('AETHERIA', hoch, devicePixelRatio || 1); X.zug.bild.setAttribute('aria-hidden', 'true'); X.zug.bild.style.cssText = `width:${X.zug.breit}px;height:${X.zug.hoch}px;margin:${-X.zug.rand}px`; X.marke.replaceChildren(X.zug.bild); if (alt && X.st !== 'naeht') X.zug.weiter(1e6); else X.an = 0;
	const r = X.tuch.ort(X.marke), F = X.zug.fuss, x1 = r.x + F[0] - X.zug.rand, y = r.y + hoch * 1.17; X.p1 = [x1 + hoch * .12, r.y + hoch * .99]; X.strich = []; for (let i = 0; i <= 40; ++i) { const k = i / 40; X.strich.push([x1 + hoch * .02 + (r.x - hoch * .06 - rem * 1.1 - x1) * k, y + hoch * .035 * Math.sin(k * 15) * (1 - k * .4) - (1 - k) * (1 - k) * hoch * .03]); } X.p0 = X.strich[40]; X.breit = x1 - r.x; return true;
}
function zeichne(dt) {
	const X = T; if (!vermessen()) return; X.t += dt * (X.eilig ? 4 : 1); const t = X.t, z = X.tuch.neu().z, h = X.hoch, d = Math.max(2, h * .040), G = Math.min(innerWidth, innerHeight * 1.9), unten = X.w.inert && X.st !== 'reisst'; let nadelOrt = null;
	if (X.st === 'naeht') { const soll = X.ruhig ? 1 : Math.min(1, t / NAEHT), n = Math.round((soll * soll * (3 - 2 * soll) * .35 + soll * .65) * X.zug.stiche) - X.an; if (n > 0) { const p = X.zug.weiter(n), r = X.tuch.ort(X.marke); X.an += n; nadelOrt = [r.x + p[0] - X.zug.rand, r.y + p[1] - X.zug.rand]; } if (X.zug.fertig) { X.st = 'ruht'; X.seit = t; } }
	const ruht = X.st === 'naeht' ? 0 : Math.min(1, (t - (X.seit ?? t)) / .7); if (X.st === 'reisst') { X.reisst += dt; X.zug.trenne(Math.ceil(X.zug.stiche * dt / (REISST * .72))); if (X.reisst > REISST) X.weg(); } const fort = X.st === 'reisst' ? Math.min(1, X.reisst / REISST) : 0;
	// Drachen: haengt im Wind, bis jemand losgeht
	const hochkant = innerHeight > innerWidth * 1.1, kx = innerWidth * (hochkant ? .8 : .815), ky = innerHeight * (hochkant ? .33 : .215), g = G * (hochkant ? .075 : .044); X.drachen.schritt(dt, kx, ky, g, X.ruhig ? 1.2 : t, fort * fort * 1.6); const halt = X.drachen.halt;
	if (X.st === 'naeht') { X.zieh.setze(X.p1, halt, .02); } else { const k = ruht, frei = [X.p1[0] + (halt[0] - X.p1[0]) * k, X.p1[1] + (halt[1] - X.p1[1]) * k]; X.zieh.lang = 1.02 - .018 * fort; const fuss = fort ? [X.p1[0] + (halt[0] - X.p1[0]) * fort * .35, X.p1[1] + (halt[1] - X.p1[1]) * fort * .35] : X.p1; X.zieh.schritt(dt, fuss, k < 1 ? frei : halt, t, G * .034); }
	// Knoten springt an den gewaehlten Eintrag und zieht die Schnur nach
	const a = document.activeElement, e = X.wahl.contains(a) ? a : X.wahl.querySelector(`[data-id="${X.letzt}"]`) ?? X.wahl.querySelector('[data-zuerst]') ?? X.wahl.firstChild; if (e) { X.letzt = e.dataset.id; const r = X.tuch.ort(e), s = X.tuch.ort(e.firstChild), zx = r.x - X.rem * 1.75, zy = s.y + s.height * .54; if (!X.kn) { X.kx = zx; X.ky = zy; X.kn = true; } const f = Math.min(dt, 1 / 30), ks = X.ruhig ? 1e4 : 1; if (X.ruhig) { X.kx = zx; X.ky = zy; } else for (let i = 0; i < 2; ++i) { X.kvx += ((zx - X.kx) * 520 - X.kvx * 30) * f / 2 * ks; X.kvy += ((zy - X.ky) * 520 - X.kvy * 30) * f / 2 * ks; X.kx += X.kvx * f / 2; X.ky += X.kvy * f / 2; } for (const b of X.wahl.children) b.classList.toggle('an', b === e); }
	const kn = [X.kx + (X.p0[0] - X.kx) * fort, X.ky + (X.p0[1] - X.ky) * fort]; X.halt.schritt(dt, X.p0, kn, t, G * .008);
	X.naht = X.st === 'naeht' ? 0 : ruht; if (!unten) {
		if (X.st !== 'naeht') { X.zieh.zeichne(z, d * .72); vorstich(z, X.strich, d, X.naht * (1 - fort)); if (X.naht > .85 && fort < .8) { X.halt.zeichne(z, d * .86); knoten(z, kn[0], kn[1], d * 1.15, t); } X.drachen.zeichne(z, X.ruhig ? 1.2 : t); }
		else if (nadelOrt || X.ort) { X.ort = nadelOrt ?? X.ort; const p = X.ort, w = -.9 + .5 * Math.sin(t * 38), l = h * .5; schnur(z, [[p[0] - Math.cos(w) * l * .92, p[1] - Math.sin(w) * l * .92], [p[0] - l * .9, p[1] + l * .25 + l * .15 * Math.sin(t * 9)], [p[0] - l * 1.6, p[1] + l * .1]], d * .4, { tief: '#8a744a', mitte: '#efe0bb', hell: '#fffaf0' }); nadel(z, p[0], p[1], l, w); }
	}
	foto(dt, t, z, d, fort, unten);
}
function foto(dt, t, z, d, fort, unten) { // haengt an zwei Klammern unter dem Vorstich und schaukelt
	const X = T, f = X.foto, b = f.offsetWidth; if (f.hidden || !b) return; const k = X.naht * (1 - fort), rx = X.p0[0] + (X.strich[0][0] - X.p0[0]) - b, oben = X.strich[4][1]; if (X.fx !== rx || X.fy !== oben) { X.fx = rx; X.fy = oben; f.style.left = rx + 'px'; f.style.top = oben + X.rem * .75 + 'px'; }
	if (!X.ruhig) { X.schwungV += (-X.schwung * 26 - X.schwungV * 1.1 + wind(t * 1.2, 400) * .55) * dt; X.schwung += X.schwungV * dt; } const w = X.schwung * .045; f.style.transform = `rotate(${w.toFixed(5)}rad) translateY(${((1 - k) * -1.2).toFixed(2)}rem)`; f.style.opacity = Math.max(0, k * 1.6 - .6).toFixed(3); if (unten || k < .9) return;
	for (const s of [.16, .84]) { const x = rx + b * s, i = (1 - (x - X.p0[0]) / (X.strich[0][0] - X.p0[0])) * 40, y = X.strich[Math.max(0, Math.min(40, Math.round(i)))][1]; klammer(z, x, y + X.rem * .5, X.rem * 1.9, w + (s < .5 ? -.05 : .06)); }
}
