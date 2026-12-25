// Nachbau des Kerns fuer die Menueseiten: haelt Einstellungen, Tasten und Seite wie der echte, Beispiele kommen aus menue_daten.json (vom Kern geschrieben, Tests/menue_tests.cpp).
import * as S from '/Web/speicher.js';
const D = await (await fetch('/Tests/web/menue_daten.json')).json(); if (!D.einstellungen.regler.some(r => r.id === 'guete')) D.einstellungen.regler.unshift({ id: 'guete', name: 'Bildqualität', satz: 'Wie fein das Tal gezeichnet wird. Weniger hilft langsamen Rechnern.', gruppe: 'bild', mass: 'wahl', wert: 2, von: 0, bis: 3, schritt: 1, vorgabe: 2, werte: ['Leicht', 'Mittel', 'Hoch', 'Voll'] }); // kennt der Kern nur im Browser
const kopie = o => JSON.parse(JSON.stringify(o));
export const text = k => 'AETHERIA 1\n#' + JSON.stringify(k) + '\n';
export const pruefe = t => { if (!t.startsWith('AETHERIA 1\n#')) return { grund: t.startsWith('AETHERIA') ? 'Spielstand beschädigt.' : 'Das ist kein Spielstand von AETHERIA.' }; try { return { karte: JSON.parse(t.slice(12)) }; } catch { return { grund: 'Spielstand beschädigt.' }; } };
const K = (tag, stunde, ort, welt, schritt, gespielt, stufe, mehr = {}) => ({ tag, stunde, ort, welt, schritt, titel: '', gespielt, stufe, klinge: 'Geschliffene Wegklinge', hueter: 0, bauten: 0, gaeste: 0, name: 'Nora', ich: true, ...mehr });
const STD = 3600e3, EBEN = [ // Platz, Karte, Alter in Stunden, Name, Bild
	['platz1', K(41, 18.3, 'Valdoria', 'Lärchenfall', 'Die Karte, die lügt', 68400, 34, { hueter: 4, bauten: 27, titel: 'Freundin der Winde' }), 26, 'Haus am See', 'valdoria'],
	['platz2', K(12, 11.2, 'Weberei', 'Lärchenfall', 'Tuch für den Segelkranz', 21000, 14, { hueter: 1, bauten: 9 }), 24 * 9, '', 'weberei'],
	['platz3', K(58, 13, 'Seraphina', 'Elysara', 'Wer hütet das Licht?', 104000, 46, { hueter: 9, bauten: 31, gaeste: 1 }), 24 * 3, 'Mit Nora in den Gärten', 'seraphina'],
	['platz5', K(63, 2, 'Nocthollow', 'Umbrael', 'Der Preis der Stille', 131000, 52, { hueter: 12, bauten: 31 }), 24 * 2, '', 'nocthollow'],
	['schnell', K(66, 17.1, 'Glockenturm', 'Lärchenfall', 'Die fünfte Glocke', 139500, 55, { hueter: 13, bauten: 34 }), 3, undefined, 'nordturm'],
	['auto', K(66, 16.2, 'Hängebrücke', 'Lärchenfall', 'Die fünfte Glocke', 138000, 55, { hueter: 13, bauten: 34 }), 1.2, undefined, 'haengebruecke'],
	['auto', K(66, 17.6, 'Himmelsband', 'Lärchenfall', 'Die fünfte Glocke', 141200, 55, { hueter: 13, bauten: 34 }), .06, undefined, 'himmelsband'],
];
export async function fuelle(was = 'voll') { // voll, eins, leer, schaden
	S.verbinde({ pruefe }); if (was === 'leer') return; const l = was === 'eins' ? EBEN.slice(1, 2) : EBEN;
	for (const [platz, k, alt, name, bild] of l) await S.schreibe(platz, text(k), { zeit: Date.now() - alt * STD, name, bild: () => fetch(`/Docs/Bilder/${bild}.jpg`).then(r => r.blob()).then(createImageBitmap).then(b => S.vorschau(b)) });
	if (was === 'schaden') { await S.schreibe('platz1', text({ ...EBEN[0][1], tag: 42, gespielt: 70000 }), { zeit: Date.now() - 20 * STD }); const p = (await S.liste())[2].kopf.id; await new Promise((ja, nein) => { const q = indexedDB.open('aetheria'); q.onsuccess = () => { const tx = q.result.transaction('staende', 'readwrite'), o = tx.objectStore('staende'), g = o.get(p); g.onsuccess = () => o.put({ ...g.result, text: g.result.text.slice(0, 40) }); tx.oncomplete = () => { q.result.close(); ja(); }; tx.onabort = nein; }; }); }
}
export function nachbau({ titel = true, rolle = 0 } = {}) {
	const k = { titel, seite: '', rev: 1, e: kopie(D.einstellungen), t: kopie(D.tasten), pause: { ...D.pause, ort: 'Himmelsband', tag: 66, stunde: 17.6, schritt: 'Die fünfte Glocke', rat: 'Über dem Glockenturm wartet jemand, der seit hundert Jahren nicht mehr geläutet hat.', gespielt: 141200, gesichert: 190, stufe: 55, erfahrung: .62, funken: 1840, punkte: 2, rolle }, koop: { ...D.koop, rolle, name: '' }, auftraege: [], geladen: [], ereignis: [] };
	const wert = id => k.e.regler.find(r => r.id === id)?.wert, an = id => k.e.schalter.find(r => r.id === id)?.an, alle = () => k.t.gruppen.flatMap(g => g.tasten), frisch = new Map(D.tasten.gruppen.flatMap(g => g.tasten).map(t => [t.id, t])), zeige = c => { let t = [['a', c.a], ['b', c.b], ['pad', c.pad]]; return Object.fromEntries([['id', c.id], ...t.filter(q => q[1].k).map(q => [q[0], q[1].t])]); }, eigen = t => { const f = frisch.get(t.id); t.eigen = ['a', 'b', 'pad'].some(n => t[n].k !== f[n].k); k.t.vorgaben = !alle().some(q => q.eigen); };
	const LEER = { k: '', t: '–' }, NAME = { SpaceBar: 'Leertaste', LeftShift: 'Umschalt', Gamepad_FaceButton_Bottom: 'A', Gamepad_FaceButton_Right: 'B', Gamepad_FaceButton_Left: 'X', Gamepad_FaceButton_Top: 'Y' };
	k.fest = () => JSON.stringify({ opt: { text: wert('text'), ruhig: an('reduziert'), immer: an('immer'), zahlen: an('zahlen'), untertitel: an('untertitel'), ortstafeln: an('ortstafeln'), farben: ['', 'rotgruen', 'blaugelb', 'stark'][wert('farben')] }, tasten: alle().map(zeige) });
	k.bild = () => { const e = k.ereignis.splice(0); return JSON.stringify({ rev: k.rev, seite: k.seite, ...(e.length ? { ereignis: e } : {}) }); };
	k.seiteLesen = n => JSON.stringify(n === 'einstellungen' ? k.e : n === 'tasten' ? k.t : n === 'pause' ? { ...k.pause, titelbild: k.titel } : n === 'koop' ? { ...k.koop, titelbild: k.titel } : null);
	k.befehl = (n, w) => {
		k.auftraege.push(w === '' ? n : n + ' ' + w); if (n === 'seite') { k.seite = w; return 1; } if (n === 'neu') { k.titel = false; k.seite = ''; return 1; } if (n === 'titel') { k.titel = true; k.seite = 'titel'; return 1; } if (n === 'name') { k.koop.name = w; k.e.name = w; return 1; }
		if (n === 'option') { const [id, v] = w.split('='), r = k.e.regler.find(q => q.id === id), s = k.e.schalter.find(q => q.id === id); if (r) r.wert = Math.min(r.bis, Math.max(r.von, +v)); else if (s) s.an = v === '1'; else return 0; ++k.rev; return 1; }
		if (n === 'tasten.neu') { k.t = kopie(D.tasten); ++k.rev; return 1; }
		if (n === 'taste') { const [id, sl, key] = w.split(' '), t = alle().find(q => q.id === id), wo = ['a', 'b', 'pad'][sl]; if (!t) return 0; if (key === '-') { if (t.muss) return 0; t[wo] = { ...LEER }; eigen(t); ++k.rev; return 1; } const alt = t[wo], vergeben = q => alle().some(c => c !== q && c !== t && c.wann & q.wann && ['a', 'b', 'pad'].some(m => c[m].k === alt.k)); for (const q of alle()) if (q !== t && q.wann & t.wann) for (const m of ['a', 'b', 'pad']) if (q[m].k === key) { q[m] = (m === 'pad') === (wo === 'pad') && alt.k && !vergeben(q) ? { ...alt } : { ...LEER }; eigen(q); k.ereignis.push({ e: 'meldung', t: `Getauscht mit «${q.name}»` }); } t[wo] = { k: key, t: NAME[key] ?? key.replace('Gamepad_', '') }; eigen(t); ++k.rev; return 1; }
		return ['optionen.sichern', 'koop.auf', 'koop.weg', 'koop.zu', 'ende', 'sichern', 'laden'].includes(n) ? 1 : 0;
	};
	k.standText = () => text({ ...EBEN[6][1], gespielt: k.pause.gespielt += 60 }); S.verbinde({ pruefe, stand: () => k.titel ? '' : text({ ...EBEN[6][1], gespielt: k.pause.gespielt += 60 }), lade: t => { k.geladen.push(t); k.titel = false; k.seite = ''; return true; }, bild: () => fetch('/Docs/Bilder/himmelsband.jpg').then(r => r.blob()).then(createImageBitmap).then(b => S.vorschau(b)) }); return k;
}
