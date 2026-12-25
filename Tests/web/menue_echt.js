// Der echte Kern (WebAssembly aus Tests/web/kern.sh, ohne Bild und Klang) hinter den Menueseiten, mit denselben Handgriffen wie nachbau()
import * as S from '/Web/speicher.js';
export async function echt() {
	const K = await (await import('/out/kernprobe/kern.mjs')).default(), ruf = K.ccall; S.verbinde(S.ausKern(K, () => null, 'probe')); const D = await S.speicher(); for (const [n, t] of D.dateien) ruf('probeDatei', null, ['string', 'string'], [n, t]); K.sichern = (n, t) => D.sichere(n, t); ruf('probeStart', 'number', [], []);
	const k = { K, fest: () => ruf('uiFest', 'string', [], []), bild: () => ruf('uiBild', 'string', [], []), seiteLesen: n => ruf('uiSeite', 'string', ['string'], [n]), befehl: (n, w = '') => ruf('uiBefehl', 'number', ['string', 'string'], [n, w]), standText: () => ruf('standText', 'string', [], []), schritt: dt => K._probeSchritt(dt), daten: n => JSON.parse(k.seiteLesen(n)) };
	k.befehl('aussen', 'spiel titel menue einstellungen steuerung sichern laden koop'); return k;
}
