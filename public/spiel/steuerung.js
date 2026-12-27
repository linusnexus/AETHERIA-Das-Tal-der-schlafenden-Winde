// Eingaben: Tastatur, Maus mit Zeigerfang, Controller und Finger werden zu einer Eingabe je Bild (Namen der Tasten wie in Options.cpp).
// Jeder Druck kommt in eine Liste und geht nie verloren, auch wenn Druecken und Loslassen zwischen zwei Bilder fallen. Regeln stehen im Kern.
import { finger as fingerbedienung } from './finger.js';

const NAMEN = { Space: 'SpaceBar', ShiftLeft: 'LeftShift', ShiftRight: 'RightShift', ControlLeft: 'LeftControl', ControlRight: 'RightControl', AltLeft: 'LeftAlt', AltRight: 'RightAlt', ArrowUp: 'Up', ArrowDown: 'Down', ArrowLeft: 'Left', ArrowRight: 'Right', Enter: 'Enter', NumpadEnter: 'Enter', Escape: 'Escape', Tab: 'Tab', Backspace: 'BackSpace', Delete: 'Delete', Insert: 'Insert', Home: 'Home', End: 'End', PageUp: 'PageUp', PageDown: 'PageDown', CapsLock: 'CapsLock', Minus: 'Hyphen', Equal: 'Equals', BracketLeft: 'LeftBracket', BracketRight: 'RightBracket', Semicolon: 'Semicolon', Quote: 'Apostrophe', Comma: 'Comma', Period: 'Period', Slash: 'Slash', Backslash: 'Backslash', IntlBackslash: 'Backslash', Backquote: 'Tilde', NumpadAdd: 'Add', NumpadSubtract: 'Subtract', NumpadMultiply: 'Multiply', NumpadDivide: 'Divide', NumpadDecimal: 'Decimal' };
const ZIFFER = ['Zero', 'One', 'Two', 'Three', 'Four', 'Five', 'Six', 'Seven', 'Eight', 'Nine'], MAUS = ['LeftMouseButton', 'MiddleMouseButton', 'RightMouseButton', 'ThumbMouseButton', 'ThumbMouseButton2'];
const PAD = ['FaceButton_Bottom', 'FaceButton_Right', 'FaceButton_Left', 'FaceButton_Top', 'LeftShoulder', 'RightShoulder', 'LeftTrigger', 'RightTrigger', 'Special_Left', 'Special_Right', 'LeftThumbstick', 'RightThumbstick', 'DPad_Up', 'DPad_Down', 'DPad_Left', 'DPad_Right'].map(n => 'Gamepad_' + n);
export const STAND = { zeiger: 1, text: 2, haelt: 4, titel: 8, seite: 16, baut: 32, ziel: 64, kampf: 128, neu: 256, erfasst: 512, redet: 1024, wirt: 2048 };

export function tastenname(e) { // Buchstaben nach Beschriftung (auf Schweizer Tastaturen liegen Z und Y anders), alles andere nach Lage
	if (/^[a-z]$/i.test(e.key ?? '') && /^Key/.test(e.code)) return e.key.toUpperCase(); if (/^Key[A-Z]$/.test(e.code)) return e.code[3]; if (/^Digit\d$/.test(e.code)) return ZIFFER[+e.code[5]]; if (/^Numpad\d$/.test(e.code)) return 'NumPad' + ZIFFER[+e.code[6]]; if (/^F\d{1,2}$/.test(e.code)) return e.code; return NAMEN[e.code] ?? null;
}
// Runder toter Bereich: innen nichts, dahinter sanft ab null, aussen ganz
export function knueppel(x, y, innen = .14, aussen = .94) { const l = Math.hypot(x, y); if (l < innen) return [0, 0]; const k = Math.min(1, (l - innen) / (aussen - innen)) / l; return [x * k, y * k]; }

// steuerung({ flaeche, schicht, schreibfeld, masse: () => Bildpunkte der Tafel je CSS-Punkt, hinweis(an) })
export function steuerung({ flaeche, schicht, schreibfeld, masse, hinweis = () => {}, beiGeste = () => {} }) {
	let stand = STAND.zeiger, druck = [], los = [], tipp = '', mx = 0, my = 0, cx = 0, cy = 0, bewegt = false, verloren = false, rad = 0, radZeit = 0, will = false, selbst = false, ohneFang = false, schluck = -1;
	const unten = new Map(), padUnten = new Set(); let padNr = -1, padSticks = [0, 0, 0, 0], brumm = 0;
	const an = n => { druck.push(n); }, aus = n => { los.push(n); }, spielt = () => !(stand & STAND.zeiger), gefangen = () => document.pointerLockElement === flaeche;
	const F = fingerbedienung({ schicht, flaeche, an, aus, zeige: (x, y) => { const m = masse(); cx = x * m; cy = y * m; bewegt = true; } });
	const alleLos = () => { for (const n of unten.values()) aus(n); unten.clear(); F.los(); verloren = true; };

	// Zeigerfang. Esc nimmt der Browser an sich: Wer damit den Zeiger befreit, wollte das Menue
	async function fange(versuch = 0) {
		if (gefangen() || !will || F.aktiv() || document.hidden || ohneFang) return;
		try { try { await flaeche.requestPointerLock({ unadjustedMovement: true }); } catch (e) { if (e?.name !== 'NotSupportedError') throw e; await flaeche.requestPointerLock(); } }
		catch { if (versuch < 2 && will && navigator.userActivation?.hasBeenActive) setTimeout(() => fange(versuch + 1), 700); hinweis(will && !gefangen()); }
	}
	document.addEventListener('pointerlockchange', () => { if (gefangen()) { hinweis(false); if (!will) loese(); return; } if (selbst) { selbst = false; return; } if (will && spielt()) { an('Escape'); aus('Escape'); } });
	function loese() { if (!gefangen()) return; selbst = true; document.exitPointerLock(); }

	addEventListener('keydown', e => {
		if (e.isComposing) return; if (e.metaKey && e.key !== 'Meta') return; beiGeste(); const n = tastenname(e); if (!n) return;
		if (document.activeElement === schreibfeld && !['Enter', 'Escape', 'Tab', 'Up', 'Down'].includes(n)) return; // Schreiben laeuft ueber das Feld
		if (/^F\d/.test(n) && n !== 'F1') return; if (e.ctrlKey && !/Control/.test(n) && 'RLTNCVXA0+-'.includes(e.key.toUpperCase())) return; // was dem Browser gehoert, bleibt ihm
		e.preventDefault(); F.ruhe(); if (e.repeat || unten.has(e.code)) return; unten.set(e.code, n); an(n);
	});
	addEventListener('keyup', e => { const n = unten.get(e.code); if (n === undefined) return; unten.delete(e.code); aus(n); if (e.altKey || e.code === 'AltLeft') e.preventDefault(); });

	schreibfeld.addEventListener('beforeinput', e => { e.preventDefault(); if (e.inputType?.startsWith('delete')) { an('BackSpace'); aus('BackSpace'); } else { const t = e.data ?? e.dataTransfer?.getData('text') ?? ''; if (t) tipp += t.replace(/[\r\n]/g, ''); } });

	const taste = b => MAUS[b];
	flaeche.addEventListener('mousedown', e => {
		if (e.sourceCapabilities?.firesTouchEvents) return; e.preventDefault(); beiGeste(); F.ruhe(); if (!spielt()) { setzeZeiger(e); }
		if (spielt() && !gefangen() && !ohneFang) { schluck = e.button; fange(); if (!document.hasFocus()) window.focus(); return; } // der erste Klick holt nur den Zeiger, er schlaegt nicht
		const n = taste(e.button); if (n) { unten.set('m' + e.button, n); an(n); }
	});
	addEventListener('mouseup', e => { if (e.button > 2) e.preventDefault(); if (schluck === e.button) { schluck = -1; return; } const n = unten.get('m' + e.button); if (n) { unten.delete('m' + e.button); aus(n); } });
	for (const art of ['auxclick', 'contextmenu', 'dragstart']) addEventListener(art, e => { if (e.target !== schreibfeld) e.preventDefault(); });
	const setzeZeiger = e => { const m = masse(); cx = e.clientX * m; cy = e.clientY * m; bewegt = true; };
	addEventListener('mousemove', e => {
		if (e.sourceCapabilities?.firesTouchEvents) return; if (!spielt()) { setzeZeiger(e); return; }
		if (!gefangen() && !ohneFang) return; if (Math.abs(e.movementX) > 500 || Math.abs(e.movementY) > 500) return; /* manche Browser melden beim Fangen einen Sprung */ mx += e.movementX; my -= e.movementY;
	});
	addEventListener('wheel', e => { if (e.target !== flaeche && e.target !== schicht) return; e.preventDefault(); const d = e.deltaY * (e.deltaMode === 1 ? 33 : e.deltaMode === 2 ? 400 : 1), t = performance.now(); if (t - radZeit > 240) rad = 0; radZeit = t; rad += d; const stufe = 60; for (let i = 0; i < 4 && Math.abs(rad) >= stufe; i++) { const n = rad > 0 ? 'MouseScrollDown' : 'MouseScrollUp'; an(n); aus(n); rad -= Math.sign(rad) * stufe; if (spielt()) { rad = 0; break; } } }, { passive: false }); // im Spiel hoechstens eine Kraft je Ereignis

	addEventListener('blur', alleLos); document.addEventListener('visibilitychange', () => { if (document.hidden) alleLos(); });
	addEventListener('gamepaddisconnected', e => { if (e.gamepad.index === padNr) { for (const n of padUnten) aus(n); padUnten.clear(); padSticks = [0, 0, 0, 0]; padNr = -1; if (spielt()) { an('Escape'); aus('Escape'); } } });

	function pad() {
		const alle = navigator.getGamepads?.() ?? []; let g = alle[padNr]; for (const q of alle) if (q && q.connected && q !== g && (q.buttons.some(b => b.pressed) || q.axes.slice(0, 4).some(a => Math.abs(a) > .5)) && (!g || !g.connected || q.timestamp > g.timestamp + 500)) { for (const n of padUnten) aus(n); padUnten.clear(); g = q; padNr = q.index; } if (!g?.connected) { padSticks = [0, 0, 0, 0]; return; }
		for (let i = 0; i < Math.min(PAD.length, g.buttons.length); i++) { const b = g.buttons[i], n = PAD[i], war = padUnten.has(n), jetzt = b.pressed && (i < 6 || i > 7) ? true : b.value > (war ? .25 : .45); if (jetzt && !war) { padUnten.add(n); an(n); beiGeste(); F.ruhe(); } else if (!jetzt && war) { padUnten.delete(n); aus(n); } }
		const [lx, ly] = knueppel(g.axes[0] ?? 0, g.axes[1] ?? 0), [rx, ry] = knueppel(g.axes[2] ?? 0, g.axes[3] ?? 0); padSticks = [lx, -ly, rx, -ry]; if (Math.hypot(lx, ly, rx, ry) > .4) F.ruhe();
	}
	return {
		neuerStand(s) { // Bits des Kerns nach jedem Bild
			const vor = stand; stand = s; const w = !(s & STAND.zeiger); F.stand(s); if (w !== will) { will = w; if (will) fange(); else { loese(); hinweis(false); } }
			const text = !!(s & STAND.text); if (text !== !!(vor & STAND.text)) { schreibfeld.hidden = !text; if (text) { schreibfeld.value = ''; schreibfeld.focus({ preventScroll: true }); } else schreibfeld.blur(); }
		},
		lies() { // was seit dem letzten Bild geschah
			pad(); const f = F.lies(), q = { press: druck, release: los, tipp, mx: mx + f.mx, my: my + f.my, cx, cy, bewegt, lx: f.lx || padSticks[0], ly: f.ly || padSticks[1], rx: padSticks[2], ry: padSticks[3], finger: F.aktiv(), verloren }; druck = []; los = []; tipp = ''; mx = my = 0; bewegt = verloren = false; return q;
		},
		ruettle(stark, schwach, ms) { const jetzt = performance.now(); if (jetzt < brumm || !(stark > .02 || schwach > .02)) return; brumm = jetzt + ms * .6; const g = navigator.getGamepads?.()[padNr]; if (g && !F.aktiv()) g.vibrationActuator?.playEffect?.('dual-rumble', { duration: ms, strongMagnitude: Math.min(1, stark), weakMagnitude: Math.min(1, schwach) })?.catch?.(() => {}); else if (F.aktiv() && stark > .3) navigator.vibrate?.(Math.min(60, ms * .4)); },
		druck: (id, x) => (x ? an : aus)('Finger_' + id), // Griffe der Anzeige (Web/ui/anzeige.js)
		fange, get gefangen() { return gefangen(); }, get finger() { return F.aktiv(); }, ohneFang(x) { ohneFang = x; if (x) loese(); }, padAn: () => padNr >= 0,
	};
}
