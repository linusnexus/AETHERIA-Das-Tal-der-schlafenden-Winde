// Pause: schmales Tuch am linken Rand, das Spiel bleibt daneben stehen. Oben, wo man ist und was ansteht, darunter die Wege hinaus.
import { stil } from './stil.js';
import { uhr, wann, dauer } from './worte.js';
import * as S from '../speicher.js';
import * as K from '../konto.js';
import { liegt, alsDatei } from './rettung.js';

let P = null;
const GAST = 'Zu Gast sichert, wer eingeladen hat.';
export default {
	id: 'pause', titel: 'Pause', daten: 'pause', licht: true,
	aufbau(w, api) {
		stil('menue.css'); const { el } = api, b = api.blatt({ titel: 'Pause', art: 'schmal' }); P = { api, b, kopf: b.querySelector('.titel'), rast: el('p.gesichert', { role: 'status' }), ort: el('h1'), zeit: el('p'), schritt: el('div.ansteht', el('b'), el('span')), liste: api.liste(), rolle: 0, ab: [S.bei('geaendert', stand), K.bei(() => P && wege(P.d ?? {}))] };
		P.kopf.replaceChildren(P.ort, P.zeit); b.inhalt.classList.add('pauseblatt'); b.inhalt.append(P.schritt, P.liste, P.rast); w.append(b); api.schreibe(P.ort, 'Pause'); P.schritt.hidden = true; wege({}); stand(); // die Knoepfe stehen sofort, auch wenn der Kern noch nichts sagt
	},
	neu(d) { if (!P || !d || d.titelbild) return; const { api } = P; P.d = d; P.rolle = d.rolle ?? 0; api.schreibe(P.ort, d.ort); api.schreibe(P.zeit, [d.welt !== d.ort ? d.welt : '', `Tag ${d.tag}, ${uhr(d.stunde)} Uhr`, `${dauer(d.gespielt)} gespielt`].filter(Boolean).join(' · ')); api.schreibe(P.schritt.firstChild, d.schritt ?? ''); api.schreibe(P.schritt.lastChild, d.rat ?? ''); P.schritt.hidden = !d.schritt; wege(d); },
	zu() { if (!P) return; for (const f of P.ab) f(); clearInterval(P.uhr); P = null; },
};
function wege(d) {
	const { api, liste } = P, gast = d.rolle === 2; const not = liegt(), konto = K.stand(), art = JSON.stringify([d.rolle ?? 0, not?.zeit, konto.da, konto.wer?.id, konto.fragen.length]); if (P.art === art) return; P.art = art; const Z = (id, zeichen, name, tat, o = {}) => api.zeile(name, tat, { id, zeichen, ...o });
	liste.replaceChildren(Z('weiter', 'rechts', 'Weiterspielen', () => api.zu(), { zuerst: true, klang: 'ui.zu' }), Z('tasche', 'tasche', 'Tasche', () => api.auf('tasche')), Z('tagebuch', 'buch', 'Tagebuch', () => api.auf('tagebuch')), Z('sichern', 'sichern', 'Sichern', () => api.auf('staende', 'sichern'), { aus: gast, warum: GAST }), ...(not ? [Z('retten', 'karte', 'Tal als Datei sichern', () => { const n = alsDatei(); if (n) api.hinweis(`«${n}» liegt bei deinen heruntergeladenen Dateien.`); api.neu(); }, { unter: not.grund })] : []), Z('laden', 'wieder', 'Spielstände', () => api.auf('staende', 'laden')), Z('einstellungen', 'einstellungen', 'Einstellungen', () => api.auf('einstellungen')), Z('tasten', 'hand', 'Steuerung', () => api.auf('einstellungen', 'tasten')), Z('koop', 'koop', 'Gemeinsam spielen', () => api.auf('koop'), { wert: d.rolle ? 'läuft' : undefined }), ...(konto.da ? [Z('konto', 'schloss', konto.wer ? 'Konto' : 'Anmelden', () => api.auf('konto'), { wert: konto.fragen.length ? 'Frage offen' : konto.wer ? 'angemeldet' : undefined })] : []), Z('titel', 'dorf', gast ? 'Nach Hause gehen' : 'Zum Titelbild', heim));
}
async function stand() { let j = null; try { j = S.juengster(await S.liste()); } catch { /* sagt die Seite der Staende */ } if (!P) return; P.zuletzt = j?.stand.zeit ?? 0; const zeig = () => { if (P) P.api.schreibe(P.rast, P.rolle === 2 ? GAST : P.zuletzt ? 'Zuletzt gesichert ' + wann(P.zuletzt) + '.' : 'Noch nicht gesichert.'); }; zeig(); P.uhr ??= setInterval(zeig, 15e3); }
let geht = false;
async function heim() { // erst sichern, dann gehen. Klappt das Sichern nicht, entscheidet der Mensch
	if (geht || !P) return; geht = true; const { api, rolle } = P; try {
		if (rolle === 1 && !await api.frage({ titel: 'Das gemeinsame Spiel beenden?', text: 'Du hast eingeladen. Gehst du, ist für alle Schluss. Dein Tal wird vorher gesichert.', ja: 'Beenden', nein: 'Weiterspielen' })) return;
		if (rolle !== 2) try { await S.lege('auto'); } catch (e) { if (e.text) { const n = S.dateiname(null, Date.now()); if (await api.frage({ titel: 'Dein Tal liess sich nicht sichern', text: e.message + ' Nimm den Stand als Datei mit, dann ist nichts verloren.', ja: 'Als Datei sichern und gehen', nein: 'Weiterspielen' })) S.herunter(n, e.text); else return; } else if (!await api.frage({ titel: 'Dein Tal liess sich nicht sichern', text: e.message, ja: 'Trotzdem gehen', nein: 'Weiterspielen', gefahr: true })) return; }
		api.befehl('titel');
	} finally { geht = false; }
}
