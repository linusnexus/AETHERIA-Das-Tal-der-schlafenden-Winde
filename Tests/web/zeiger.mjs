// Der kopflose Browser schickt bei gefangenem Zeiger von selbst rund 32000 leere Zeigerereignisse je Sekunde. Steht der Hauptfaden, stauen sie sich: bis zu 7 GB in einer Minute, dann stirbt die Seite.
// Darum faengt der Probelauf den Zeiger nur zum Schein: await kontext.addInitScript(zeigerfang). Fuer die Seite sieht es gleich aus, movementX und movementY liefert mouse.move weiter.
export const zeigerfang = () => {
	let wer = null; const melde = () => document.dispatchEvent(new Event('pointerlockchange'));
	Object.defineProperty(Document.prototype, 'pointerLockElement', { configurable: true, get: () => wer });
	Element.prototype.requestPointerLock = async function () { if (wer !== this) { wer = this; melde(); } }; Document.prototype.exitPointerLock = () => { if (wer) { wer = null; queueMicrotask(melde); } };
};
