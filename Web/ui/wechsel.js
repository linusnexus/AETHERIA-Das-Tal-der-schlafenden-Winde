// Zwischen zwei Spielen wechseln: vorher bekommt das andere einen eigenen Platz. Ist keiner frei, entscheidet der Mensch, verloren geht auch dann nichts.
import * as S from '../speicher.js';
import { steckbrief } from './worte.js';
const wer = s => `«${s.karte ? `${s.karte.ort}, Tag ${s.karte.tag}` : steckbrief(null)}»`;
export function sagGelegt(api, gelegt) { for (const g of gelegt ?? []) api.hinweis(`${wer(g.stand)} hängt jetzt sicher auf ${S.platztitel(g.platz)}.`); }
const frage = (api, staende, neu) => api.frage({ titel: 'Alle acht Plätze sind besetzt', text: `${staende.map(wer).join(' und ')} ${staende.length > 1 ? 'liegen' : 'liegt'} nur in der ${S.platztitel(staende[0].platz)} und ${staende.length > 1 ? 'bekämen' : 'bekäme'} sonst einen eigenen Platz. Räume zuerst einen frei, oder geh trotzdem weiter: Dann bleibt der Stand bei den früheren liegen.`, ja: neu ? 'Trotzdem beginnen' : 'Trotzdem öffnen', nein: 'Zurück' });
/** Vor einem neuen Spiel (ohne id) oder bevor id aufgeht. Falsch: der Mensch will zuerst aufraeumen. */
export async function raum(api, id) { const r = await S.bewahre(id ? await S.durchgang(id) : {}); sagGelegt(api, r.gelegt); return !r.fehlt.length || frage(api, r.fehlt, !id); }
/** Oeffnet einen Stand aus dem laufenden Spiel heraus. Falsch: abgebrochen. */
export async function wechsle(api, id, wie) {
	let r; try { r = await S.oeffneStand(id, wie); } catch (e) { if (e.art !== 'belegt') throw e; sagGelegt(api, e.gelegt); if (!await frage(api, e.staende, false)) return false; r = await e.weiter(); } sagGelegt(api, r.gelegt); return true;
}
