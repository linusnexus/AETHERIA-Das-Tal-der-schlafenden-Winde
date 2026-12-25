// Alles, was die Menueseiten vom laufenden Spiel brauchen, an einer Stelle. Web/spiel.js ruft:
//
//   const foto = fotograf({ leinwand: () => $('bild'), nochmal: () => { stille = 0; } });   vor allem andern
//   verbinde(ausKern(core, foto.bitte));                                                      (Web/speicher.js) vor speicher(), dann prueft der Kern jeden Stand
//   foto.nachBild();                                                                          gleich nach Z.bild(), solange die Leinwand noch gefuellt ist
//   const M = anschluss({ ui, option: id => Zahl aus dem Kern, nach: () => Z?.B?.teile.nach, nochmal, neuBauen });
//   zeichner({ guete: M.guete(stufe, GUETE), … }) und danach M.gebaut()                        statt der blossen Stufe
//   kern.befehl = M.befehl(kern.befehl)                                                        jede Einstellung wirkt gleich, auch auf das angehaltene Bild hinter dem Menue
// neuBauen kommt gebuendelt, wenn sich die Bildqualitaet oder etwas Einzelnes daran aendert. Der Zeichner baut auch bei offenem Menue neu; bis das neue Bild steht, bleibt das alte liegen.
import * as S from '../speicher.js';
import * as W from './wahl.js';
import { setzeZeichensatz } from './bausteine.js';
import { misslungen } from './rettung.js';
import { stil } from './stil.js';
import { sagGelegt } from './wechsel.js';

/** Vorschaubilder fuer die Staende. Die Leinwand ist nur unmittelbar nach dem Zeichnen gefuellt, darum wartet die Bitte auf das naechste Bild. Kommt keines (Reiter verdeckt), wird ohne Bild gesichert. */
export function fotograf({ leinwand, nochmal = () => {}, hoechstens = 700 }) {
	let bitte = null; return {
		bitte() { if (document.hidden) return null; if (bitte) return bitte.wort; const b = bitte = {}; b.wort = new Promise(ja => { b.ja = ja; }); b.uhr = setTimeout(() => { if (bitte === b) bitte = null; b.ja(null); }, hoechstens); nochmal(); return b.wort; },
		nachBild() { if (!bitte) return; const b = bitte; bitte = null; clearTimeout(b.uhr); b.ja(S.vorschau(leinwand())); }, // vorschau malt sofort um und packt danach in Ruhe
	};
}

/** Regler «Bewegungsunschaerfe» (0 bis 1, Vorgabe 0,3) als Staerke fuer nach.js: 0 aus, 1 wie vorgesehen, 2 doppelt */
export const zugVon = v => !(v > .001) ? 0 : v <= .3 ? v / .3 : 1 + (Math.min(1, v) - .3) / .7;

export function anschluss({ ui, option = () => .3, nach = () => null, nochmal = () => {}, neuBauen = () => {} }) {
	stil('menue.css'); const wuensche = () => { const N = nach(); W.wuensche(N); if (N?.wunsch) N.wunsch.zug = zugVon(option('unschaerfe')); nochmal(); }, zeichen = () => setzeZeichensatz(W.zeichensatz()), ab = []; let bau = 0;
	const neu = () => { clearTimeout(bau); bau = setTimeout(neuBauen, 260); }; ab.push(W.bei('wunsch', wuensche), W.bei('guete', neu), W.bei('zeichen', zeichen)); // wer durch mehrere Werte blaettert, baut nur einmal neu
	for (const n of ['gamepadconnected', 'gamepaddisconnected']) { addEventListener(n, zeichen); ab.push(() => removeEventListener(n, zeichen)); } zeichen(); wuensche();
	ab.push(S.bei('fehler', ({ platz, fehler, text }) => { if (!misslungen(platz, fehler, text)) return; ui.hinweis(`${fehler.message} In der Pause kannst du dein Tal als Datei sichern.`, 'warnung'); }));
	ab.push(S.bei('bewahrt', g => sagGelegt(ui, [g])), S.bei('knapp', ({ text }) => ui.hinweis(text)), S.bei('gesperrt', ({ text }) => ui.hinweis(text)), S.bei('fluechtig', ({ text }) => ui.hinweis(text, 'warnung')));
	return { guete: W.guete, gebaut: wuensche, befehl: ruf => (n, w) => { const r = ruf(n, w); if (r && ['option', 'regler', 'schalter'].includes(n)) { const id = /^[\w.]*/.exec(w)[0]; if (id === 'guete') neu(); else if (id === 'unschaerfe') wuensche(); else nochmal(); } return r; }, zu() { clearTimeout(bau); for (const f of ab) f(); } };
}
