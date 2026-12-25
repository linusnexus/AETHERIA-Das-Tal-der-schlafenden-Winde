// Spielstaende und Einstellungen im Browser: IndexedDB, dazu eine Notiz im localStorage fuer den Augenblick, in dem der Reiter verschwindet.
// Der Kern haelt alle Dateien selbst (datei, Module.sichern), hier wird nur abgelegt und beim Start wieder geholt.
const DB = 'aetheria', LADEN = 'spiel', NOTIZ = 'aetheria.notiz', KOPF = 'datei:';

const alsPromise = req => new Promise((gut, schlecht) => { req.onsuccess = () => gut(req.result); req.onerror = () => schlecht(req.error); });
async function oeffneDb() {
	const req = indexedDB.open(DB, 1); req.onupgradeneeded = () => { if (!req.result.objectStoreNames.contains(LADEN)) req.result.createObjectStore(LADEN); };
	const db = await Promise.race([alsPromise(req), new Promise((_, schlecht) => setTimeout(() => schlecht(Error('IndexedDB antwortet nicht')), 6000))]); db.onversionchange = () => db.close(); return db;
}
function rueckfall() { // manche Fenster (privat, eingebettet) haben keine IndexedDB: localStorage, sonst nur Arbeitsspeicher
	let fest = null; try { localStorage.setItem('aetheria.probe', '1'); localStorage.removeItem('aetheria.probe'); fest = localStorage; } catch { /* bleibt null */ }
	return { fest: !!fest, async alle() { const a = []; if (fest) for (let i = 0; i < fest.length; i++) { const k = fest.key(i); if (k.startsWith('aetheria.' + KOPF)) { try { a.push([k.slice(9), JSON.parse(fest.getItem(k))]); } catch { /* unlesbar: auslassen */ } } } return a; }, async setze(k, v) { fest?.setItem('aetheria.' + k, JSON.stringify(v)); } };
}
async function bank() {
	try {
		const db = await oeffneDb();
		return { fest: true, db,
			async alle() { const s = db.transaction(LADEN).objectStore(LADEN), [k, v] = await Promise.all([alsPromise(s.getAllKeys()), alsPromise(s.getAll())]); return k.map((n, i) => [n, v[i]]); },
			setze: (k, v) => new Promise((gut, schlecht) => { const t = db.transaction(LADEN, 'readwrite'); t.objectStore(LADEN).put(v, k); t.oncomplete = () => gut(); t.onabort = t.onerror = () => schlecht(t.error); }) };
	} catch (e) { console.info('Ohne IndexedDB:', e?.message ?? e); return rueckfall(); }
}

// speicher({ beiFehler }): { dateien, bleibt, sichere(name, text), notiere(name, text), vergissNotiz(), fertig() }
export async function speicher({ beiFehler = () => {} } = {}) {
	const b = await bank(), dateien = new Map(), wann = new Map(), offen = new Map(); let lauf = null, gebeten = false;
	let alle = []; try { alle = await b.alle(); } catch (e) { console.warn('Spielstände nicht lesbar', e); }
	let alt = null, uebernommen = false;
	for (const [k, v] of alle) { if (k === 'tal' && typeof v === 'string') alt = v; else if (k === 'tal.uebernommen') uebernommen = true; else if (typeof k === 'string' && k.startsWith(KOPF) && typeof v?.t === 'string') { dateien.set(k.slice(KOPF.length), v.t); wann.set(k.slice(KOPF.length), v.w ?? 0); } }
	// Eine Fassung vor den Spielplaetzen kannte nur einen Stand
	if (alt && !uebernommen) { const platz = ['platz1', 'platz2', 'platz3'].find(p => !dateien.has(p)); if (platz) { dateien.set(platz, alt); try { await b.setze(KOPF + platz, { t: alt, w: Date.now() }); await b.setze('tal.uebernommen', 1); } catch (e) { console.warn(e); } } }
	// Notiz vom letzten Verschwinden, falls die Bank nicht mehr dazu kam
	try { const n = JSON.parse(localStorage.getItem(NOTIZ) ?? 'null'); if (n?.name && typeof n.t === 'string' && n.w > (wann.get(n.name) ?? 0) + 1) { dateien.set(n.name, n.t); await b.setze(KOPF + n.name, { t: n.t, w: n.w }); } localStorage.removeItem(NOTIZ); } catch { /* ohne Notiz geht es auch */ }

	async function schreibe() {
		while (offen.size) { const [name, t] = offen.entries().next().value; offen.delete(name);
			try { await b.setze(KOPF + name, { t, w: Date.now() }); if (!gebeten && b.db && name !== 'optionen') { gebeten = true; navigator.storage?.persist?.().catch(() => {}); } }
			catch (e) { console.warn('Speichern:', e); beiFehler(name, e); } }
		lauf = null;
	}
	return {
		dateien, bleibt: b.fest,
		sichere(name, t) { dateien.set(name, t); offen.set(name, t); lauf ??= schreibe(); return lauf; },
		notiere(name, t) { try { localStorage.setItem(NOTIZ, JSON.stringify({ name, t, w: Date.now() })); } catch { /* voll oder gesperrt */ } },
		vergissNotiz() { try { localStorage.removeItem(NOTIZ); } catch { /* egal */ } },
		fertig: () => lauf ?? Promise.resolve(),
	};
}

// Nur ein Reiter spielt: sonst ueberschreiben sich zwei Spiele gegenseitig den Stand
export async function einzeln(beiVerlust = () => {}) {
	if (!navigator.locks) return { frei: true, nimm: async () => true };
	const halte = opt => new Promise(gut => { navigator.locks.request('aetheria.spiel', opt, l => { gut(!!l); if (l) return new Promise(() => {}); }).catch(() => beiVerlust()); });
	return { frei: await halte({ ifAvailable: true }), nimm: () => halte({ steal: true }) };
}
