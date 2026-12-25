// Laufender Kern fuer den Zeichner: laedt kern.mjs samt vorgerechnetem Licht, baut die Welt und liefert { core, quelle }. quelle hat die Schnittstelle aus quelle.js.
// Benutzung: const { core, quelle } = await ladeKern({ ordner: './', melde: text => … }); const Z = await zeichner({ leinwand, quelle, … }); je Bild core._frame(…) und danach Z.bild()
import { ausKern } from './quelle.js';
export async function ladeKern({ ordner, melde = () => {} }) {
	const ort = n => new URL(n, new URL(ordner, location.href)).href; melde('Der Spielkern lädt …');
	const { prepare, start } = await import(ort('start.js')), { core, light } = await prepare();
	melde('Das Tal entsteht …'); await new Promise(r => setTimeout(r, 30)); const quelle = ausKern(core); quelle.sammle(() => start(core, light)); return { core, quelle };
}
