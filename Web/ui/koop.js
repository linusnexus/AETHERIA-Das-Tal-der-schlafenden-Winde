// Gemeinsam spielen. Zeigt genau den Stand, den der Kern meldet (viewCoop). Ohne Dienst (dienste.js) sagt die Seite ehrlich, was heute geht und was nicht
import { stil } from './stil.js';
import * as D from './dienste.js';
import * as S from '../speicher.js';

let P = null; const FEHLT = 'Dafür fehlt im Browser noch der Dienst, der euch zusammenbringt.';
export default {
	id: 'koop', titel: 'Gemeinsam spielen', daten: 'koop', licht: true,
	aufbau(w, api) { stil('menue.css'); const { el } = api, b = api.blatt({ titel: 'Gemeinsam spielen', unter: 'Bis zu vier Leute im selben Tal: bauen, wandern, Hüter wecken.', art: 'halb', fuss: [{ taste: 'zurueck', text: 'Zurück', tat: () => api.zu() }] }); b.classList.add('koopblatt'); w.append(b); P = { api, el, b, art: '' }; },
	neu(d) { if (P && d) male(d); },
	zu() { P = null; },
};
function male(d) {
	const { api, el, b } = P, dienst = D.koop(), da = !!dienst?.bereit?.(), adr = (dienst?.einladung?.() || d.adresse) ?? '', L = []; const art = JSON.stringify([d, da, adr]); if (art === P.art) return; P.art = art;
	const name = api.feld({ id: 'name', name: 'Wie die anderen dich sehen', wert: d.name, max: 24, platz: 'Dein Name', tat: v => api.befehl('name', v) });
	if (d.rolle === 0) {
		if (!da) L.push(el('div.zettelwort', el('b', 'Noch spielt hier jeder für sich.'), el('p', FEHLT + ' Das Tal selbst kann es schon: Sobald der Dienst da ist, lädst du von hier aus ein.'), el('p', 'Bis dahin wandert ein Spielstand als Datei von einem zum anderen. Wer ihn einliest, spielt mit deiner Figur in deinem Tal weiter.')), api.zeile('Spielstand weitergeben', weitergeben, { id: 'datei', zeichen: 'sichern', zuerst: true, unter: 'Dein jüngster Stand als Datei, ohne die Figuren anderer.' }));
		L.push(name); if (da) L.push(api.zeile('Einladen', () => api.befehl('koop.auf'), { id: 'auf', zeichen: 'koop', zuerst: true, unter: 'Öffnet dieses Tal für bis zu drei Gäste.', aus: d.titelbild || d.laeuft, warum: d.laeuft ? 'Die Leitung wird gerade gelegt.' : 'Lade zuerst einen Stand, dann lädst du in dieses Tal ein.' }), beitritt(d));
	} else {
		if (d.rolle === 1) L.push(el('div.zettelwort', el('b', adr ? 'Diese Einladung weitergeben' : 'Dein Tal steht offen.'), adr && el('code', adr)), adr && api.zeile('Einladung kopieren', async () => { try { await navigator.clipboard.writeText(adr); api.hinweis('Kopiert.'); } catch { api.hinweis('Der Browser gibt die Zwischenablage nicht frei. Schreib die Einladung ab.'); } }, { id: 'kopie', zeichen: 'karte' })); L.push(name);
	}
	if (d.spieler.length > (d.rolle ? 0 : 1)) L.push(el('div.absatz', el('h2', `Im Tal: ${d.spieler.length} von ${d.plaetze}`)), el('ul.leute', d.spieler.map(s => el('li' + (s.ich ? '.ich' : ''), api.zeichen('koop'), el('span', s.name || 'Ohne Namen'), s.ich && el('small', 'du'))))); if (d.status) L.push(el('p.rat', { role: 'status' }, d.status));
	if (d.rolle) L.push(api.zeile(d.rolle === 1 ? 'Tal schliessen' : 'Nach Hause gehen', async () => { if (await api.frage({ titel: d.rolle === 1 ? 'Das Tal schliessen?' : 'Nach Hause gehen?', text: d.rolle === 1 ? 'Deine Gäste kehren heim, du spielst hier weiter.' : 'Deine Stufe und deine Ausrüstung kommen mit.', ja: d.rolle === 1 ? 'Schliessen' : 'Gehen', nein: 'Bleiben' })) api.befehl('koop.weg'); }, { id: 'weg', zeichen: 'kreuz' }));
	b.inhalt.replaceChildren(api.liste(...L.filter(Boolean)));
}
function beitritt(d) { const { api, el } = P, f = api.feld({ id: 'zu', name: 'Einladung von jemand anderem', wert: '', max: 80, platz: 'Hier einfügen' }), i = f.querySelector('input'); return el('div.beitritt', f, api.knopf('Beitreten', () => { const v = i.value.trim(); if (!v) return api.hinweis('Füge zuerst die Einladung ein, die du bekommen hast.'); api.befehl('koop.zu', v); }, { id: 'los', art: 'haupt', aus: d.laeuft, warum: 'Die Leitung wird gerade gelegt.' })); }
async function weitergeben() { const { api } = P; try { const j = S.juengster(await S.liste()); if (!j) return api.hinweis('Noch gibt es keinen Stand zum Weitergeben.'); const { name, text } = await S.ausfuhr(j.stand.id); S.herunter(name, text); api.hinweis(`«${name}» liegt bei deinen heruntergeladenen Dateien.`); } catch (e) { api.hinweis(e.message); } }
