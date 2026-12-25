// Einstellungen: linkes Tuch, rechts bleibt das Spiel sichtbar und zeigt jede Aenderung sofort. Was der Kern kennt, kommt als Daten (viewOptions, viewKeys), der Rest aus wahl.js
import { stil } from './stil.js';
import { tastenname, MAUS, PAD } from './tastennamen.js';
import { tastenbild, setzeZeichensatz } from './bausteine.js';
import * as W from './wahl.js';

const TAFELN = [{ id: 'bild', name: 'Bild', zeichen: 'auge' }, { id: 'klang', name: 'Klang', zeichen: 'ohr' }, { id: 'steuerung', name: 'Steuerung', zeichen: 'hand' }, { id: 'spiel', name: 'Spiel', zeichen: 'fertigkeit' }, { id: 'zugang', name: 'Zugänglichkeit', zeichen: 'sprechen' }], INNEN = [{ id: 'allgemein', name: 'Allgemein' }, { id: 'tasten', name: 'Tastatur und Maus' }, { id: 'pad', name: 'Controller' }, { id: 'finger', name: 'Finger' }];
const MASS = { prozent: v => Math.round(v * 100) + ' %', grad: v => Math.round(v) + '°', mal: v => v.toFixed(1).replace('.', ',') + ' ×' }, REIHE = ['guete', 'sichtfeld', 'licht', 'dichte', 'unschaerfe', 'bildrate'];
let P = null;

export default {
	id: 'einstellungen', titel: 'Einstellungen', daten: 'einstellungen', licht: true,
	aufbau(w, api, wert) {
		stil('menue.css'); const { el } = api, start = wert === 'tasten' ? 'steuerung' : TAFELN.some(t => t.id === wert) ? wert : 'bild'; P = { w, api, el, d: null, tafel: start, innen: wert === 'tasten' ? (api.geraet() === 'pad' ? 'pad' : api.geraet() === 'finger' ? 'finger' : 'tasten') : 'allgemein', zeilen: new Map(), horcht: null, neu: false, ab: [] };
		P.reiter = api.reiter(TAFELN, start, id => { P.tafel = id; male(true); }); P.blatt = api.blatt({ titel: 'Einstellungen', art: 'halb', reiter: P.reiter, fuss: [{ taste: 'eins', text: 'Diese auf Vorgabe', tat: eineZurueck }, { taste: 'zwei', text: 'Alle auf Vorgabe', tat: alleZurueck }, { taste: 'zurueck', text: 'Zurück', tat: () => api.zu() }] }); P.blatt.classList.add('einstellblatt'); w.append(P.blatt);
		const voll = () => P?.zeilen.get('vollbild')?.setze(!!document.fullscreenElement), ort = () => { if (P) P.api.befehl('optionen.sichern'); }; document.addEventListener('fullscreenchange', voll); addEventListener('pagehide', ort); P.ab.push(() => document.removeEventListener('fullscreenchange', voll), () => removeEventListener('pagehide', ort));
	},
	neu(d) { if (!P || !d) return; const erst = !P.d; P.d = d; if (erst) return male(false); for (const q of [...d.regler, ...d.schalter]) P.zeilen.get(q.id)?.setze(q.mass === 'wahl' ? Math.round(q.wert) : q.wert ?? q.an); ruht(); },
	taste() { return !!P?.horcht; }, // solange eine neue Taste gesucht wird, gehoert jeder Druck ihr
	takt(dt) { if (P?.horcht) P.horcht.takt(dt); },
	zu() { if (!P) return; P.horcht?.ende(); for (const f of P.ab) f(); if (P.neu) P.api.befehl('optionen.sichern'); P = null; },
};

// ------------------------------------------------------------------ Tafeln
const setze = (id, v) => { P.neu = true; P.api.befehl('option', `${id}=${v}`); };
function ausKern(q) { // eine Zeile aus viewOptions
	const { api } = P, o = { id: q.id, name: q.name, unter: q.satz }; let e; if ('an' in q) e = api.schalter({ ...o, an: q.an, tat: v => setze(q.id, v ? 1 : 0) }); else if (q.mass === 'wahl') e = api.wahl({ ...o, werte: q.werte, i: Math.round(q.wert), tat: v => setze(q.id, v) }); else e = api.regler({ ...o, wert: q.wert, von: q.von, bis: q.bis, schritt: q.schritt, zeige: MASS[q.mass] ?? MASS.prozent, tat: v => setze(q.id, v) });
	e._vorgabe = () => { const v = q.vorgabe; e.setze('an' in q ? v : q.mass === 'wahl' ? Math.round(v) : v); setze(q.id, 'an' in q ? (v ? 1 : 0) : v); }; P.zeilen.set(q.id, e); return e;
}
const ZUG_AB = 2; // die Nachbearbeitung verwischt erst ab «Hoch» (Web/bild/nach.js); darunter sagt die Zeile, woran es liegt
function ruht() { const e = P.zeilen.get('unschaerfe'), d = P.d, q = d.regler.find(r => r.id === 'unschaerfe'), g = d.regler.find(r => r.id === 'guete'); if (!e || !q || !g) return; const aus = g.wert < ZUG_AB; e.classList.toggle('ruht', aus); const s = e.querySelector('.name small'); if (s) s.textContent = aus ? `Zeigt sich erst ab der Bildqualität «${g.werte[ZUG_AB]}».` : q.satz; }
function eigene(id, name, unter, werte, jetzt, tat) { const i = Math.max(0, werte.findIndex((q, k) => k > 0 && q[1] === jetzt)), e = P.api.wahl({ id, name, unter, werte: werte.map(q => q[0]), i, tat: k => tat(werte[k][1]) }); e._vorgabe = () => { e.setze(0); tat(werte[0][1]); }; P.zeilen.set(id, e); return e; }
const absatz = (t, u) => P.el('div.absatz', P.el('h2', t), u && P.el('p', u));
function male(fokus) {
	const { api, el, d, tafel } = P, voll = [...d.regler, ...d.schalter], meine = voll.filter(q => (q.gruppe || 'spiel') === tafel), rang = q => { const i = REIHE.indexOf(q.id); return i < 0 ? 99 : i; }; P.zeilen.clear(); let innen = null, L;
	if (tafel === 'bild') {
		meine.sort((a, b) => rang(a) - rang(b)); L = meine.map(ausKern);
		if (document.fullscreenEnabled) { const v = api.schalter({ id: 'vollbild', name: 'Vollbild', unter: 'Das Tal bis an den Rand des Bildschirms.', an: !!document.fullscreenElement, tat: an => { (an ? document.documentElement.requestFullscreen({ navigationUI: 'hide' }) : document.exitFullscreen()).catch(() => { v.setze(!!document.fullscreenElement); api.hinweis('Für das Vollbild braucht der Browser einen Klick oder eine Taste.'); }); } }); P.zeilen.set('vollbild', v); L.splice(1, 0, v); }
		L.push(absatz('Im Einzelnen', 'Wer mag, weicht hier von der Stufe ab. Das Bild daneben zieht gleich nach.'), ...W.EINZELN.map(e => eigene(e.id, e.name, e.unter, e.werte, W.wahl.bild[e.id], v => W.setzeBild(e.id, v))));
	} else if (tafel === 'steuerung') {
		innen = api.reiter(INNEN, P.innen, id => { P.innen = id; male(true); }, { innen: true }); if (P.innen === 'allgemein') L = [...meine.map(ausKern), eigene('zeichen', 'Zeichen des Controllers', 'Welche Knöpfe in Texten und Menüs stehen.', [['Selbst erkennen', 'auto'], ['A B X Y', 'xbox'], ['PlayStation', 'ps']], W.wahl.zeichen, z => { W.setzeZeichen(z); setzeZeichensatz(W.zeichensatz()); })]; else if (P.innen === 'finger') L = finger(); else L = tasten(P.innen === 'pad');
	} else L = meine.map(ausKern);
	P.liste = api.liste(...L); P.liste.classList.add('t-' + (tafel === 'steuerung' ? P.innen : tafel)); P.blatt.inhalt.replaceChildren(...[innen, P.liste].filter(Boolean)); ruht(); const eins = P.blatt.querySelector('[data-fuss=eins]'); eins.hidden = tafel === 'steuerung' && P.innen !== 'allgemein'; if (fokus) api.fokus(P.liste.querySelector('.f'));
}
function eineZurueck() { const e = P.zeilen.get(document.activeElement?.dataset?.id); if (e?._vorgabe) { e._vorgabe(); P.api.klang('ui.ok'); } else P.api.klang('ui.nein'); }
async function alleZurueck() {
	const { api, tafel, innen } = P, belegung = tafel === 'steuerung' && ['tasten', 'pad'].includes(innen), t = TAFELN.find(q => q.id === tafel).name; if (!await api.frage({ titel: belegung ? 'Alle Tasten wie am ersten Tag?' : `«${t}» auf Vorgabe?`, text: belegung ? 'Tastatur, Maus und Controller bekommen ihre erste Belegung zurück.' : tafel === 'steuerung' && innen === 'finger' ? 'Alle Knöpfe kehren an ihren Platz zurück.' : 'Alles auf dieser Tafel beginnt neu, die anderen bleiben.', ja: 'Auf Vorgabe', nein: 'Lassen' }) || !P) return;
	if (belegung) { api.befehl('tasten.neu'); P.neu = true; } else if (tafel === 'steuerung' && innen === 'finger') W.setzeFinger({ groesse: 1, deck: 1, lage: {} }); else for (const e of P.zeilen.values()) e._vorgabe?.(); male(true);
}

// ------------------------------------------------------------------ Tasten und Knoepfe
function tasten(pad) {
	const { api, el } = P, t = P.t = api.seite('tasten'), L = [], wahl = (q, slot, s) => { const leer = !s.k, b = el('button.belegung' + (leer ? '.leer' : ''), { type: 'button', 'data-id': `${q.id}.${slot}`, 'aria-label': `${q.name}: ${leer ? 'nichts' : s.t}` }, leer ? '+' : tastenbild(s.t, pad)); b.classList.add('f'); b.addEventListener('click', () => horche(q, slot)); return b; };
	if (!t) return [el('p', 'Der Kern verrät seine Tasten gerade nicht.')]; if (pad && ![...(navigator.getGamepads?.() ?? [])].some(p => p?.connected)) L.push(el('p.rat', 'Gerade meldet sich kein Controller. Verbinde ihn und drücke einen Knopf, dann hört ihn auch der Browser.')); if (pad) L.push(el('p.rat', 'Gelaufen wird mit dem linken Stick, geschaut mit dem rechten.'));
	for (const g of t.gruppen) { const Z = g.tasten.filter(q => !pad || !['vor', 'zurueck', 'links', 'rechts'].includes(q.id)); if (!Z.length) continue; L.push(absatz(g.name, g.satz)); for (const q of Z) L.push(el('div.tastenzeile' + (q.eigen ? '.eigen' : ''), el('span.name', q.name), ...(pad ? [wahl(q, 2, q.pad)] : [wahl(q, 0, q.a), wahl(q, 1, q.b)]))); } return L;
}
const alle = () => P.t.gruppen.flatMap(g => g.tasten), FELD = ['a', 'b', 'pad'];
function horche(q, slot) { // wartet auf den naechsten Druck, hoechstens acht Sekunden
	if (P.horcht) return; const { api, el } = P, pad = slot === 2, faden = el('i.faden'), kann = !(q.muss && FELD.filter((f, i) => i < 2 && i !== slot).every(f => !q[f].k)) && q[FELD[slot]].k, tafel = el('div.horcht', { role: 'alertdialog', 'aria-label': 'Neue Taste' }, el('div', el('p', pad ? 'Drücke einen Knopf für' : 'Drücke eine Taste für'), el('h2', q.name), el('div.uhr', faden), el('small', pad ? 'Esc oder Warten bricht ab.' : `Esc bricht ab.${kann ? ' Entf macht den Platz leer.' : ''}`)));
	let rest = 8, frei = !pad || !gedrueckt().size, fertig = false; const fang = (e, k) => { e.preventDefault(); e.stopImmediatePropagation(); if (k) nimm(k); };
	const T = e => { if (e.repeat || fertig) return e.preventDefault(); if (e.code === 'Escape') return fang(e, 'ab'); if ((e.code === 'Delete' || e.code === 'Backspace') && kann) return fang(e, '-'); if (pad) return fang(e); const n = tastenname(e); fang(e, n); if (!n && !/^(Meta|OS|ContextMenu)/.test(e.code)) api.hinweis('Diese Taste behält der Browser für sich.'); }, M = e => { if (e.pointerType === 'touch') return fang(e, 'ab'); fang(e, pad ? 'ab' : MAUS[e.button]); }, R = e => fang(e, pad || !e.deltaY ? null : e.deltaY > 0 ? 'MouseScrollDown' : 'MouseScrollUp'), K = e => { e.preventDefault(); e.stopImmediatePropagation(); };
	const L = [['keydown', T], ['pointerdown', M], ['wheel', R], ['contextmenu', K], ['auxclick', K]]; setTimeout(() => { if (!fertig) for (const [n, f] of L) addEventListener(n, f, { capture: true, passive: false }); }, 0);
	const ende = () => { fertig = true; setTimeout(() => { for (const [n, f] of L) removeEventListener(n, f, { capture: true }); if (P?.horcht === ich) P.horcht = null; }, 60); tafel.classList.add('weg'); setTimeout(() => tafel.remove(), 160); }, nimm = k => { if (fertig) return; ende(); if (k === 'ab') return api.klang('ui.zu'); setTimeout(() => belege(q, slot, k), 70); };
	const ich = P.horcht = { ende, takt(dt) { if (fertig) return; rest -= dt; faden.style.transform = `scaleX(${Math.max(0, rest / 8).toFixed(3)})`; if (rest <= 0) return nimm('ab'); if (!pad) return; const g = gedrueckt(); if (!frei) { frei = !g.size; return; } const [k] = g; if (k) nimm(k); } }; api.klang('ui.auf'); P.w.append(tafel);
}
function gedrueckt() { const s = new Set(); for (const g of navigator.getGamepads?.() ?? []) if (g?.connected) g.buttons.forEach((b, i) => { if ((b.pressed || b.value > .5) && PAD[i]) s.add(PAD[i]); }); return s; }
async function belege(q, slot, k) {
	if (!P) return; const { api } = P, mein = q[FELD[slot]]; if (k === mein.k) return zeigeNeu(q, slot); if (k !== '-') { // gleiche Regeln wie Options::rebind: getauscht wird, wenn die alte Taste beim andern frei ist
		const hat = (o, t) => FELD.find(f => o[f].k === t), L = alle().filter(o => o !== q && o.wann & q.wann && hat(o, k)).map(o => { const wo = hat(o, k), gleich = (wo === 'pad') === (slot === 2), kriegt = gleich && !!mein.k && !alle().some(c => c !== o && c !== q && c.wann & o.wann && hat(c, mein.k)), hatNoch = FELD.some(f => f !== wo && (f === 'pad') === (wo === 'pad') && o[f].k); return { o, kriegt, hatNoch }; });
		if (L.length) {
			const art = L[0].o[hat(L[0].o, k)].t, namen = l => l.map(x => `«${x.o.name}»`).join(', ').replace(/, ([^,]*)$/, ' und $1'), not = L.find(x => x.o.muss && !x.kriegt && !x.hatNoch), tausch = L.filter(x => x.kriegt), ohne = L.filter(x => !x.kriegt && !x.hatNoch), noch = L.filter(x => !x.kriegt && x.hatNoch);
			if (not) { api.klang('ui.nein'); await api.frage({ titel: `«${art}» gehört zu ${namen([not])}`, text: `Ohne Taste für «${not.o.name}» kämst du nicht mehr weiter. Gib dafür zuerst eine andere an.`, ja: 'Verstanden', nein: 'Zurück' }); return zeigeNeu(q, slot); }
			const sagt = tausch.length === L.length && L.length > 1 ? `Sie bekommen dafür «${mein.t}».` : [tausch.length && `${namen(tausch)} ${tausch.length > 1 ? 'bekommen' : 'bekommt'} dafür «${mein.t}».`, noch.length && `${namen(noch)} ${noch.length > 1 ? 'behalten' : 'behält'} die andere Taste.`, ohne.length && `${namen(ohne)} ${ohne.length > 1 ? 'haben' : 'hat'} danach keine Taste mehr.`].filter(Boolean).join(' ');
			if (!await api.frage({ titel: `«${art}» gehört schon zu ${namen(L)}`, text: sagt, ja: tausch.length ? 'Tauschen' : 'Trotzdem nehmen', nein: 'Lassen' })) return P && zeigeNeu(q, slot); if (!P) return;
		}
	}
	if (api.befehl('taste', `${q.id} ${slot} ${k}`)) { P.neu = true; api.klang('ui.ok'); } else { api.klang('ui.nein'); api.hinweis('Das ging nicht. Diese Handlung braucht eine Taste.'); } zeigeNeu(q, slot);
}
function zeigeNeu(q, slot) { if (!P) return; const y = P.liste.scrollTop; male(false); P.liste.scrollTop = y; P.api.fokus(P.liste.querySelector(`[data-id="${q.id}.${slot}"]`) ?? P.liste.querySelector('.f')); }

// ------------------------------------------------------------------ Finger
function finger() {
	const { api, el } = P, f = W.wahl.finger, r = (id, name, unter, von, bis) => { const e = api.regler({ id, name, unter, wert: f[id], von, bis, schritt: .05, tat: v => W.setzeFinger({ [id]: v }) }); e._vorgabe = () => { e.setze(1); W.setzeFinger({ [id]: 1 }); }; P.zeilen.set(id, e); return e; };
	return [el('p.rat', 'Links laufen, rechts schauen: Der Knüppel entsteht dort, wo dein Daumen aufsetzt.'), r('groesse', 'Grösse der Knöpfe', 'Grosse Daumen, grosse Knöpfe.', .8, 1.4), r('deck', 'Deckkraft', 'Durchscheinende Knöpfe geben mehr Bild frei.', .3, 1), api.zeile('Knöpfe verschieben', () => api.auf('fingerlage'), { id: 'verschieben', zeichen: 'hand', unter: 'Jeden Knopf dorthin ziehen, wo der Daumen ihn sucht.' })];
}
