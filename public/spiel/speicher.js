// Spielstaende und Einstellungen im Browser: IndexedDB «aetheria», Fassung 2.
// Ein Stand ist unveraenderlich. Sichern legt einen neuen an und haengt den Platz um, zwei Vorgaenger bleiben. Was ein Stand bedeutet, weiss nur der Kern (verbinde).
//   verbinde({ pruefe, weitergabe, eigen, stand, lade, bild, fassung })   aus einem geladenen Kern: verbinde(ausKern(core, bild)), Ausgaenge in Web/stand_aus.h
//     pruefe(text) -> { karte } oder { grund }, weitergabe(text) -> Text ohne Mitspielende, eigen(text) -> Stand eines anderen Rechners fuer diese Figur, stand() -> laufendes Spiel oder '', lade(text) -> wahr, bild() -> Blob des Spielbilds
//   lauf                        jeder Stand traegt die Kennung seines Spieldurchgangs. «Neues Spiel» ruft neuerLauf(), oeffneStand uebernimmt den des Stands
//   Der letzte Stand eines Durchgangs geht nur verloren, wenn ihn jemand wegraeumt: verdraengt ihn ein anderer aus Selbstsicherung oder Schnellstand, wandert er auf einen freien Platz (bei 'bewahrt'), sonst bleibt er in der Kette
//   tabelle()                   Name -> Text fuer die Dateien des Kerns (auto, schnell, platz1 …, optionen)
//   sichern(name, text)         vom Kern gerufen, wartet nicht. Was daraus wurde, sagt bei('gesichert' | 'fehler', …)
//   liste() lies(id) bildVon(id) schreibe(platz, text, …) loesche stelleHer nimmVorgaenger kopiere benenne datei ausfuhr leseDatei bewahre korb
// Laeden: spiel (freie Dateien nach Namen, dazu «korb» mit dem Weggeraeumten; «tal» und «datei:…» sind Staende aelterer Fassungen und bleiben liegen), staende, bilder, plaetze.

export const EIGENE = 8, VORGAENGER = 2, HOECHSTENS = 1 << 20;
export const PLAETZE = ['auto', 'schnell', ...Array.from({ length: EIGENE }, (_, i) => 'platz' + (i + 1))];
export const platztitel = p => p === 'auto' ? 'Selbstsicherung' : p === 'schnell' ? 'Schnellstand' : 'Platz ' + p.slice(5);
const NAME = 'aetheria', FASSUNG = 2, LAEDEN = ['spiel', 'staende', 'bilder', 'plaetze'], RUHE = 12 * 60e3, // so weit liegen die Vorgaenger der Selbstsicherung mindestens auseinander
	ZURUECK = 15 * 60, KORB = 12, KORBZEIT = 14 * 864e5; // Spielzeit, ab der das Zurueckgehen auf einen frueheren Stand als Abzweigung zaehlt; so viel Weggeraeumtes bleibt so lange liegen
export const KORBTAGE = KORBZEIT / 864e5, FLUECHTIG = ['auto', 'schnell']; // was das Spiel ungefragt ueberschreibt

// art: voll, zusammenstoss (ein anderer Reiter war schneller), belegt (vor dem Oeffnen fehlt ein freier Platz), kaputt, gesperrt, neuer (diese Seite ist aelter als die Datenbank), fehlt, sonst
export class Speicherfehler extends Error { constructor(art, text, mehr = {}) { super(text); this.name = 'Speicherfehler'; this.art = art; Object.assign(this, mehr); } }
const SATZ = { voll: 'Auf diesem Gerät ist kein Platz mehr für den Stand.', neuer: 'Eine neuere Fassung des Spiels hat hier schon gesichert. Lade die Seite neu.', fehlt: 'Dieser Browser bewahrt hier nichts auf.', sonst: 'Der Speicher des Browsers antwortet nicht.', kaputt: 'Dieser Stand ist beschädigt.', weg: 'Dieser Stand fehlt.', gesperrt: 'Das Spiel ist noch in einem anderen Reiter offen. Schliesse ihn, dann geht es weiter.', zusammenstoss: 'In einem anderen Reiter wurde inzwischen gesichert.', belegt: 'Alle acht Plätze sind besetzt.' };
function deute(e) { if (e instanceof Speicherfehler) return e; const n = e?.name ?? '', art = n === 'QuotaExceededError' ? 'voll' : n === 'VersionError' ? 'neuer' : n === 'SecurityError' ? 'fehlt' : 'sonst'; return new Speicherfehler(art, SATZ[art], { ursache: e }); }

// ------------------------------------------------------------------ Verbindung zum Kern
function kopfpruefung(text) { // solange der Kern noch laedt: Kopfzeile und Pruefsumme, ohne den Inhalt zu verstehen
	const h = typeof text === 'string' ? text.lastIndexOf('\nh ') : -1; if (typeof text === 'string' && !text.startsWith('AETHERIA 1\n')) return { grund: text.startsWith('AETHERIA ') ? 'Spielstand aus einer neueren Fassung des Spiels.' : 'Das ist kein Spielstand von AETHERIA.' }; if (h < 0) return { grund: 'Spielstand unvollständig.' };
	let s = 2166136261; for (const b of new TextEncoder().encode(text.slice(0, h + 1))) s = Math.imul(s ^ b, 16777619); return (s >>> 0) === parseInt(text.slice(h + 3), 10) ? { karte: null } : { grund: 'Spielstand beschädigt.' };
}
let kern = { pruefe: kopfpruefung, weitergabe: t => t, eigen: t => t, stand: () => '', lade: () => false, bild: () => null, fassung: '' };
/** K: das geladene WebAssembly. Texte wandern ueber den Stapel, darum die Obergrenze. */
export function ausKern(K, bild = () => null, fassung = '') { const ruf = (n, t) => K.ccall(n, 'string', ['string'], [t]), kurzgenug = t => typeof t === 'string' && t.length <= HOECHSTENS; return { pruefe: t => kurzgenug(t) ? JSON.parse(ruf('standKarte', t)) : { grund: 'Das ist kein Spielstand von AETHERIA.' }, weitergabe: t => ruf('standWeiter', t), eigen: t => ruf('standEigen', t), stand: () => K.ccall('standText', 'string', [], []), lade: t => K.ccall('standLade', 'number', ['string'], [t]) === 1, bild, fassung }; }
export function verbinde(k) { kern = { ...kern, ...k }; }
export const karteVon = text => kern.pruefe(text).karte ?? null;

// ------------------------------------------------------------------ Datenbank
const frage = q => 'sofort' in q ? Promise.resolve(q.sofort) : new Promise((ja, nein) => { q.onsuccess = () => ja(q.result); q.onerror = () => nein(q.error); });
class Merkblatt { // ohne IndexedDB: gleiche Aufrufe, haelt aber nur, bis der Reiter schliesst
	laden = Object.fromEntries(LAEDEN.map(l => [l, new Map()]));
	objectStore(l) { const m = this.laden[l], da = w => ({ sofort: w === undefined ? undefined : structuredClone(w) }), k = { staende: 'id', bilder: 'id', plaetze: 'platz' }[l]; return { get: i => da(m.get(i)), getAll: () => da([...m.values()]), getAllKeys: () => da([...m.keys()]), put: (w, i) => { m.set(k ? w[k] : i, structuredClone(w)); return da(i); }, delete: i => { m.delete(i); return da(); } }; }
	async vorgang(tun) { const vorher = Object.fromEntries(LAEDEN.map(l => [l, new Map(this.laden[l])])); try { return await tun(this); } catch (e) { this.laden = vorher; throw deute(e); } }
}
let db = null, oeffnet = null, merkblatt = null;
function aufbau(d, tx, von) {
	if (von < 1) d.createObjectStore('spiel'); if (von < 2) { d.createObjectStore('staende', { keyPath: 'id' }); d.createObjectStore('bilder', { keyPath: 'id' }); d.createObjectStore('plaetze', { keyPath: 'platz' }); }
	if (von === 1) umzug(tx.objectStore('spiel'), tx.objectStore('staende'), tx.objectStore('plaetze'));
}
/** Aus der ersten Fassung: «tal» war der einzige Stand. Eine Zwischenfassung legte Dateien als «datei:auto», «datei:platz1», «datei:optionen» { t, w } ab und merkte sich mit «tal.uebernommen», dass das alte Tal schon auf einem ihrer Plaetze liegt. */
function umzug(D, S, P) { // Karte und Pruefsumme kommen beim ersten Ansehen dazu: hier darf nur die Datenbank arbeiten
	const k = D.getAllKeys(), w = D.getAll(); w.onsuccess = () => {
		const alt = new Map(k.result.map((n, i) => [n, w.result[i]])), da = new Set(), zieht = []; for (const p of PLAETZE) { const d = alt.get('datei:' + p); if (typeof d?.t === 'string' && d.t) { zieht.push({ platz: p, text: d.t, zeit: d.w || 0, name: '' }); da.add(p); } }
		const tal = alt.get('tal'); if (typeof tal === 'string' && tal && !alt.has('tal.uebernommen') && !zieht.some(z => z.text === tal)) { const frei = PLAETZE.find(p => p.startsWith('platz') && !da.has(p)); if (frei) zieht.push({ platz: frei, text: tal, zeit: 0, name: 'Dein bisheriges Tal' }); }
		zieht.sort((a, b) => a.zeit - b.zeit); let nr = 0; for (const z of zieht) { const id = kennung(); S.put({ id, nr: ++nr, platz: z.platz, lauf: kennung(), text: z.text, sha: null, karte: null, zeit: z.zeit, geraet: null, kern: '', eltern: null }); P.put({ platz: z.platz, name: z.name, kopf: id, vorher: [], cloud: null }); } // der juengste bekommt die hoechste Nummer, dorthin fuehrt «Weiterspielen»
		if (nr) D.put(nr, 'nr'); const o = alt.get('datei:optionen'); if (typeof o?.t === 'string' && !alt.has('optionen')) D.put(o.t, 'optionen');
	};
}
function oeffne() {
	if (db) return Promise.resolve(db); if (oeffnet) return oeffnet;
	return oeffnet = new Promise((ja, nein) => {
		const ohne = e => { const f = deute(e); nein(f.art === 'neuer' ? f : new Speicherfehler('fehlt', f.art === 'voll' ? SATZ.voll : SATZ.fehlt, { ursache: e })); };
		let q; try { q = indexedDB.open(NAME, FASSUNG); } catch (e) { return ohne(e); }
		q.onupgradeneeded = e => aufbau(q.result, q.transaction, e.oldVersion); q.onblocked = () => melde('gesperrt', { text: SATZ.gesperrt }); q.onerror = () => ohne(q.error);
		q.onsuccess = () => { const d = db = q.result, los = () => { if (db === d) db = null; }; d.onversionchange = () => { d.close(); los(); }; d.onclose = los; ja(d); };
	}).then(async d => { await heile(d); return d; }).finally(() => { oeffnet = null; });
}
function ausfuehren(d, laeden, art, tun) {
	return new Promise((ja, nein) => { const tx = d.transaction(laeden, art, art === 'readwrite' ? { durability: 'strict' } : {}); let wert, fehler; tx.oncomplete = () => ja(wert); tx.onabort = () => nein(deute(fehler ?? tx.error)); Promise.resolve(tun(tx)).then(w => { wert = w; }, e => { fehler = e; try { tx.abort(); } catch { nein(deute(e)); } }); });
}
async function vorgang(laeden, art, tun) { // tun darf nur auf die Datenbank warten, sonst schliesst sich der Vorgang von selbst
	for (let mal = 0; !merkblatt; ++mal) {
		let d; try { d = await oeffne(); } catch (e) { if (e.art !== 'fehlt') throw e; if (!merkblatt) { merkblatt = new Merkblatt(); melde('fluechtig', { text: e.message }); } break; }
		try { return await ausfuehren(d, laeden, art, tun); } catch (e) { const n = (e.ursache ?? e).name; if (mal || (n !== 'InvalidStateError' && n !== 'UnknownError')) throw deute(e); try { d.close(); } catch { /* war schon zu */ } if (db === d) db = null; } // Verbindung verloren: einmal neu
	}
	return merkblatt.vorgang(tun);
}
async function heile(d) { // nach einem Absturz oder Eingriff: Verweise ohne Stand loesen, Staende ohne Platz wieder einhaengen, Reste wegraeumen
	await ausfuehren(d, LAEDEN, 'readwrite', async tx => {
		const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), B = tx.objectStore('bilder'), alle = new Map((await frage(S.getAll())).map(s => [s.id, s])), da = new Set(), mitPlatz = new Set();
		for (const p of await frage(P.getAll())) { const vor = p.vorher ?? [], kette = [p.kopf, ...vor].filter(i => alle.has(i)); for (const i of kette) da.add(i); if (p.cloud) da.add(p.cloud); if (!kette.length) { if (!p.cloud) P.delete(p.platz); else if (p.kopf) P.put({ ...p, kopf: null, vorher: [] }); continue; } mitPlatz.add(p.platz); if (kette.length !== 1 + vor.length) P.put({ ...p, kopf: kette[0], vorher: kette.slice(1) }); }
		const lose = new Map(); for (const s of alle.values()) if (!da.has(s.id)) { if (mitPlatz.has(s.platz) || !PLAETZE.includes(s.platz)) S.delete(s.id); else lose.set(s.platz, [...lose.get(s.platz) ?? [], s]); }
		for (const [platz, v] of lose) { v.sort((a, b) => (b.nr ?? 0) - (a.nr ?? 0)); for (const s of v.splice(1 + VORGAENGER)) S.delete(s.id); for (const s of v) da.add(s.id); P.put({ platz, name: '', kopf: v[0].id, vorher: v.slice(1).map(s => s.id), cloud: null }); }
		for (const i of await frage(B.getAllKeys())) if (!da.has(i)) B.delete(i);
	}).catch(e => console.warn('Die Spielstände liessen sich nicht nachsehen.', e));
}

// ------------------------------------------------------------------ Kleinteile
const hex = b => Array.from(new Uint8Array(b), x => x.toString(16).padStart(2, '0')).join('');
const kennung = () => globalThis.crypto?.randomUUID?.() ?? hex(crypto.getRandomValues(new Uint8Array(16))).replace(/^(.{8})(.{4})(.{4})(.{4})/, '$1-$2-$3-$4-');
const summe = async t => globalThis.crypto?.subtle ? hex(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(t))) : null;
export const sauber = (s, n) => [...String(s ?? '').replace(/[\u0000-\u001f\u007f\u200b-\u200f\u202a-\u202e\u2066-\u2069]/g, ' ').replace(/\s+/g, ' ').trim()].slice(0, n).join('').trim();
let ich = null;
export async function geraet(name) { // zufaellige Kennung dieses Browsers; der Name ist frei waehlbar
	ich ??= await vorgang(['spiel'], 'readwrite', async tx => { const S = tx.objectStore('spiel'); let g = await frage(S.get('geraet')); if (!g?.id) S.put(g = { id: kennung(), name: 'Dieses Gerät' }, 'geraet'); return g; });
	if (name !== undefined) { const g = { ...ich, name: sauber(name, 32) || 'Dieses Gerät' }; await datei('geraet', g); ich = g; } return ich;
}
export async function datei(name, wert) { return vorgang(['spiel'], wert === undefined ? 'readonly' : 'readwrite', async tx => { const S = tx.objectStore('spiel'); if (wert === undefined) return frage(S.get(name)); await frage(S.put(wert, name)); return wert; }); }

const hoerer = new Map(), kanal = typeof BroadcastChannel === 'function' && typeof document !== 'undefined' ? new BroadcastChannel('aetheria') : null;
/** bei('gesichert', e => …) gibt die Funktion zum Abmelden zurueck. Arten: sichert, gesichert, bewahrt (ein anderes Spiel bekam einen eigenen Platz), fehler, geaendert (fremd: in einem anderen Reiter), gesperrt, fluechtig, knapp */
export function bei(art, tun) { if (!hoerer.has(art)) hoerer.set(art, new Set()); hoerer.get(art).add(tun); return () => hoerer.get(art).delete(tun); }
function melde(art, e = {}) { for (const f of hoerer.get(art) ?? []) try { f({ art, ...e }); } catch (x) { console.error(x); } if (art === 'geaendert' && !e.fremd) kanal?.postMessage({ platz: e.platz }); }
if (kanal) kanal.onmessage = e => melde('geaendert', { platz: e.data?.platz, fremd: true });

// ------------------------------------------------------------------ Durchgaenge
let lauf = null; const bekannt = new Map(); // Kennung des laufenden Spiels; Platz -> Kennung seines Kopfs, wie zuletzt gesehen
export const neuerLauf = () => { lauf = kennung(); return lauf; };
/** Der Kern hat selbst einen Platz geladen (Befehl «laden»): ab jetzt laeuft dessen Spiel. */
export const geladen = platz => { lauf = bekannt.get(platz) ?? kennung(); };
const jetzt = () => lauf ?? neuerLauf(), laufVon = s => s.lauf ?? 'ohne-' + s.platz;
/** Sucht in einer Kette den letzten Stand jedes anderen Spiels, der nirgends auf einem eigenen Platz liegt. fuer: { lauf, ab } des Spiels, das hier weiterschreibt; ab: Spielzeit, von der an auch derselbe Durchgang als verlassene Abzweigung zaehlt.
 *  Aus fluechtigen Plaetzen wandert er samt Vorgaengern auf einen freien Platz. Gibt es keinen, kommt er in fest und darf nicht aus der Kette fallen. */
async function trenne(tx, alt, fuer, name = 'Vor dem Wechsel') {
	const S = tx.objectStore('staende'), P = tx.objectStore('plaetze'), B = tx.objectStore('bilder'); let kette = []; for (const i of [alt.kopf, ...alt.vorher]) { const s = i && await frage(S.get(i)); if (s) kette.push(s); }
	const aus = { fest: new Set(), gelegt: [], fehlt: [] }, fremd = new Map(); for (const s of kette) { const l = laufVon(s); if (l === fuer.lauf && !(s.karte?.gespielt > fuer.ab)) continue; if (!fremd.has(l)) fremd.set(l, []); fremd.get(l).push(s); }
	if (fremd.size) { const eigen = []; for (const p of await frage(P.getAll())) if (p.platz.startsWith('platz') && p.platz !== alt.platz) { const k = []; for (const i of [p.kopf, ...p.vorher ?? []]) { const s = i && await frage(S.get(i)); if (s) k.push(s); } eigen.push({ p, k }); }
		for (const [l, g] of fremd) { const letzter = g.reduce((a, b) => (b.nr ?? 0) > (a.nr ?? 0) ? b : a); if (eigen.some(e => e.k.some(s => (s.sha && s.sha === letzter.sha) || (laufVon(s) === l && (s.nr ?? 0) >= (letzter.nr ?? 0) && !(s.karte?.gespielt < letzter.karte?.gespielt))))) continue; // liegt schon auf einem eigenen Platz
			const belegt = new Set(eigen.filter(e => e.k.length || e.p.cloud).map(e => e.p.platz)), schon = eigen.find(e => e.p.selbst && e.k[0] && laufVon(e.k[0]) === l), ziel = !FLUECHTIG.includes(alt.platz) ? null : schon?.p.platz ?? PLAETZE.find(p => p.startsWith('platz') && !belegt.has(p)); if (!ziel) { aus.fest.add(letzter.id); aus.fehlt.push(letzter); continue; }
			const neu = [...g].sort((a, b) => (b.nr ?? 0) - (a.nr ?? 0)), alle = [...neu, ...schon?.k ?? []]; for (const s of alle.splice(1 + VORGAENGER)) { if (s.id !== schon?.p.cloud) S.delete(s.id); B.delete(s.id); } for (const s of neu) if (alle.includes(s)) S.put({ ...s, platz: ziel });
			const p = { platz: ziel, name: schon?.p.name || name, kopf: alle[0].id, vorher: alle.slice(1).map(s => s.id), cloud: schon?.p.cloud ?? null, selbst: true }; P.put(p); if (schon) { schon.k = alle; schon.p = p; } else eigen.push({ p, k: alle }); kette = kette.filter(s => !g.includes(s)); aus.gelegt.push({ platz: ziel, von: alt.platz, stand: kurz(letzter) }); } } // selbst: von allein angelegt, darum darf dasselbe Spiel ihn spaeter auffrischen statt noch einen Platz zu nehmen
	return { ...aus, kette };
}
/** Bevor ein anderes Spiel beginnt oder aufgeht: was nur in Selbstsicherung oder Schnellstand liegt, auf eigene Plaetze legen. fuer: { lauf, ab } des kommenden Spiels. { gelegt: [{ platz, von, stand }], fehlt: [Staende, fuer die kein Platz frei ist] } */
export async function bewahre(fuer = {}, name) {
	await fertig(); const r = await vorgang(LAEDEN, 'readwrite', async tx => { const P = tx.objectStore('plaetze'), r = { gelegt: [], fehlt: [] }; for (const platz of FLUECHTIG) { const alt = await frage(P.get(platz)); if (!alt?.kopf) continue; const um = await trenne(tx, alt, fuer, name); r.fehlt.push(...um.fehlt.map(kurz)); if (!um.gelegt.length) continue; r.gelegt.push(...um.gelegt); if (um.kette.length || alt.cloud) P.put({ ...alt, kopf: um.kette[0]?.id ?? null, vorher: um.kette.slice(1).map(s => s.id) }); else P.delete(platz); } return r; });
	for (const g of r.gelegt) { melde('geaendert', { platz: g.platz }); melde('geaendert', { platz: g.von }); } return r;
}

// ------------------------------------------------------------------ Schreiben
async function alsDaten(bild) { try { const b = await (typeof bild === 'function' ? bild() : bild); return b?.size ? { art: b.type || 'image/jpeg', daten: await b.arrayBuffer() } : null; } catch (e) { console.warn('Das Vorschaubild fehlt.', e); return null; } } // haelt kein Sichern auf
async function haenge(tx, stand, foto, { erwartet, name, nr }, gelegt) {
	const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), B = tx.objectStore('bilder'), N = tx.objectStore('spiel'), alt = await frage(P.get(stand.platz)) ?? { platz: stand.platz, name: '', kopf: null, vorher: [], cloud: null };
	if (erwartet !== undefined && alt.kopf !== erwartet) throw new Speicherfehler('zusammenstoss', SATZ.zusammenstoss, { kopf: alt.kopf, text: stand.text });
	const kopf = alt.kopf && await frage(S.get(alt.kopf)); if (kopf && stand.sha && kopf.sha === stand.sha) { if (foto) B.put({ id: kopf.id, ...foto }); if (name !== undefined) P.put({ ...alt, name }); return kopf; } // nichts Neues: die Vorgaenger behalten ihren Wert
	const hoch = Math.max(await frage(N.get('nr')) ?? 0, kopf?.nr ?? 0) + 1; N.put(hoch, 'nr'); const um = await trenne(tx, alt, stand), alle = um.kette, kette = [...alle], [a, v] = kette, ruht = s => s && laufVon(s) === stand.lauf && !um.fest.has(s.id);
	if (stand.platz === 'auto' && ruht(a) && ruht(v) && a.zeit >= v.zeit && a.zeit - v.zeit < RUHE && stand.zeit - a.zeit < RUHE) kette.shift(); // sonst laegen alle drei Selbstsicherungen in derselben Viertelstunde. Der letzte Stand vor einer Pause bleibt
	let n = 0; const neu = { ...stand, nr: nr ?? hoch, eltern: alt.kopf }, bleibt = kette.filter(s => um.fest.has(s.id) || n++ < VORGAENGER); for (const s of alle) if (!bleibt.includes(s)) { if (s.id !== alt.cloud) S.delete(s.id); B.delete(s.id); }
	S.put(neu); if (foto) B.put({ id: neu.id, ...foto }); P.put({ ...alt, name: name ?? alt.name, kopf: neu.id, vorher: bleibt.map(s => s.id), selbst: false }); gelegt.push(...um.gelegt); return neu;
}
const altbilder = () => vorgang(LAEDEN, 'readwrite', async tx => { const k = new Set((await frage(tx.objectStore('plaetze').getAll())).map(p => p.kopf)), B = tx.objectStore('bilder'); for (const i of await frage(B.getAllKeys())) if (!k.has(i)) B.delete(i); });
/** erwartet: Kennung des Kopfs, den man zuletzt gesehen hat (null: leerer Platz). Fehlt es, gewinnt der letzte. Ein Ergebnis heisst: liegt auf der Platte. */
export async function schreibe(platz, text, { bild = null, erwartet, name, zeit = Date.now(), nr, id = kennung(), von, lauf: durchgang = jetzt() } = {}) {
	if (!PLAETZE.includes(platz)) throw new Speicherfehler('sonst', 'Diesen Platz gibt es nicht.'); const p = kern.pruefe(text); if (p.grund) throw new Speicherfehler('kaputt', p.grund, { text });
	const [sha, foto, g] = await Promise.all([summe(text), alsDaten(bild), geraet()]), stand = { id, nr: 0, platz, lauf: durchgang ?? kennung(), text, sha, karte: p.karte ?? null, zeit, geraet: von ?? g.id, kern: kern.fassung, eltern: null }, wie = { erwartet, nr, name: name === undefined ? undefined : sauber(name, 40) };
	for (let mal = 0; ; ++mal) try { const gelegt = [], s = await vorgang(LAEDEN, 'readwrite', tx => { gelegt.length = 0; return haenge(tx, stand, mal < 2 ? foto : null, wie, gelegt); }); melde('geaendert', { platz }); for (const g of gelegt) { melde('geaendert', { platz: g.platz }); melde('bewahrt', g); } if (mal) melde('knapp', { platz, text: 'Der Speicher ist fast voll. Ältere Bilder mussten weichen, die Stände sind alle da.' }); return s; }
		catch (e) { if (e.art !== 'voll') throw e; if (mal > 1) throw new Speicherfehler('voll', SATZ.voll, { text, platz, ursache: e }); if (!mal) await altbilder().catch(() => {}); else await datei('korb', []).catch(() => {}); } // zuerst aeltere Bilder opfern, dann das neue und das Weggeraeumte, nie einen Stand, der noch haengt
}

/** Das laufende Spiel auf einen Platz legen. Ein Ergebnis heisst: liegt auf der Platte. */
export function lege(platz, wie = {}) { const text = kern.stand(); if (!text) return Promise.reject(new Speicherfehler('sonst', 'Gerade gibt es nichts zu sichern.')); return schreibe(platz, text, { bild: kern.bild, ...wie }); }
/** Einen Stand oeffnen, auch einen Vorgaenger. Der Kern blendet ab und laedt. vorher: das laufende Spiel zuerst in die Selbstsicherung legen (der gewaehlte Text ist dann schon gelesen und kann nicht mehr verdraengt werden).
 *  Liegt ein anderes Spiel nur in Selbstsicherung oder Schnellstand, bekommt es vorher einen eigenen Platz (gelegt). Ist keiner frei, kommt der Fehler «belegt» mit staende; trotzdem: dann bleibt es als frueherer Stand liegen, bis ein Platz frei wird. */
export async function oeffneStand(id, { vorher = false, trotzdem = false } = {}) {
	const s = await lies(id), ziel = ab(s); if (vorher && kern.stand()) await lege('auto'); const r = await bewahre(ziel), weiter = async () => {
		if (!kern.lade(kern.eigen(s.text))) throw new Speicherfehler('kaputt', 'Das Spiel konnte diesen Stand nicht öffnen.', { id, text: s.text }); lauf = ziel.lauf; if (!s.lauf) await vorgang(['staende'], 'readwrite', async tx => { const T = tx.objectStore('staende'), q = await frage(T.get(id)); if (q) T.put({ ...q, lauf }); }).catch(() => {}); return { ...kurz(s), gelegt: r.gelegt };
	}; if (r.fehlt.length && !trotzdem) throw new Speicherfehler('belegt', SATZ.belegt, { staende: r.fehlt, gelegt: r.gelegt, weiter }); return weiter(); // weiter: der Mensch hat zugestimmt, der Text ist schon gelesen
}
const ab = s => ({ lauf: s.lauf ?? kennung(), ab: s.karte?.gespielt >= 0 ? s.karte.gespielt + ZURUECK : undefined });
/** Wer weiterspielt, wenn dieser Stand aufgeht: das Argument fuer bewahre(). */
export const durchgang = async id => ab(await lies(id));

// Warteschlange fuer den Kern: er schreibt, ohne zu warten. Folgt schon der naechste Stand fuer denselben Platz, zaehlt nur der.
const wartet = new Map(); let laeuft = null;
export function sichern(name, text, bild = kern.bild) { let b = null; if (PLAETZE.includes(name)) try { b = typeof bild === 'function' ? bild() : bild; } catch { /* Bild fehlt */ } wartet.set(name, { text, bild: b, lauf: PLAETZE.includes(name) ? jetzt() : null }); melde('sichert', { platz: name }); return laeuft ??= arbeite().finally(() => { laeuft = null; }); }
async function arbeite() {
	await null; while (wartet.size) { const [name, a] = wartet.entries().next().value; wartet.delete(name);
		try { if (PLAETZE.includes(name)) melde('gesichert', { platz: name, stand: kurz(await schreibe(name, a.text, { bild: a.bild, lauf: a.lauf })) }); else { await datei(name, a.text); melde('gesichert', { platz: name }); } }
		catch (e) { const f = deute(e); console.warn('Sichern misslang:', name, f.art, f.ursache ?? ''); melde('fehler', { platz: name, fehler: f, text: a.text }); } }
}
export async function fertig() { while (laeuft) await laeuft; }

// ------------------------------------------------------------------ Lesen
const kurz = s => ({ id: s.id, nr: s.nr, platz: s.platz, lauf: s.lauf ?? null, zeit: s.zeit, karte: s.karte, geraet: s.geraet, kern: s.kern, sha: s.sha, eltern: s.eltern, gut: s.gut ?? true, grund: s.grund ?? '' });
async function pruefung(s) { if (typeof s?.text !== 'string') return { gut: false, grund: SATZ.weg }; const p = kern.pruefe(s.text); if (p.grund) return { gut: false, grund: p.grund }; if (s.sha && ![null, s.sha].includes(await summe(s.text))) return { gut: false, grund: SATZ.kaputt }; return { gut: true, grund: '', karte: p.karte ?? s.karte ?? null }; }
/** Alle zehn Plaetze in fester Reihenfolge, auch die leeren: { platz, titel, name, kopf, vorher, cloud }. Jeder Stand ist geprueft (gut, grund). */
export async function liste() {
	const [pl, st] = await vorgang(['plaetze', 'staende'], 'readonly', async tx => [await frage(tx.objectStore('plaetze').getAll()), await frage(tx.objectStore('staende').getAll())]), S = new Map(st.map(s => [s.id, s])), P = new Map(pl.map(p => [p.platz, p])), neu = [];
	const mach = async id => { const s = S.get(id), p = await pruefung(s), v = { nr: 0, zeit: 0, karte: null, ...s, id, ...p }; if (p.gut && (!s.sha || !s.karte)) { v.sha ??= await summe(s.text); if (v.sha !== s.sha || v.karte !== s.karte) neu.push({ ...s, sha: v.sha, karte: v.karte }); } return kurz(v); };
	const aus = await Promise.all(PLAETZE.map(async platz => { const p = P.get(platz); return { platz, titel: platztitel(platz), name: p?.name ?? '', kopf: p?.kopf ? await mach(p.kopf) : null, vorher: await Promise.all((p?.vorher ?? []).map(mach)), cloud: p?.cloud ?? null }; }));
	for (const p of aus) if (p.kopf) bekannt.set(p.platz, p.kopf.lauf); else bekannt.delete(p.platz);
	if (neu.length) await vorgang(['staende'], 'readwrite', async tx => { const T = tx.objectStore('staende'); for (const s of neu) if (await frage(T.get(s.id))) T.put(s); }).catch(() => {}); // der umgezogene Stand bekommt Karte und Pruefsumme beim ersten Ansehen
	return aus;
}
/** Wohin «Weiterspielen» fuehrt: der juengste gute Stand. ersatz: der juengste ist beschaedigt, ein anderer springt ein. */
export function juengster(l) { let b = null; for (const p of l) for (const s of [p.kopf, ...p.vorher]) if (s?.gut && (!b || s.nr > b.stand.nr)) b = { platz: p.platz, name: p.name, titel: p.titel, stand: s }; return b && { ...b, ersatz: l.some(p => p.kopf && !p.kopf.gut && (p.kopf.nr > b.stand.nr || !p.kopf.nr)) }; }
const hol = id => vorgang(['staende'], 'readonly', tx => frage(tx.objectStore('staende').get(id)));
export async function lies(id) { const s = await hol(id), p = await pruefung(s); if (!p.gut) throw new Speicherfehler('kaputt', p.grund, { id, text: s?.text ?? '' }); return { ...s, ...p }; }
export async function bildVon(id) { try { const b = await vorgang(['bilder'], 'readonly', tx => frage(tx.objectStore('bilder').get(id))); return b ? new Blob([b.daten], { type: b.art }) : null; } catch { return null; } }
export async function tabelle() { const l = await liste(), t = new Map(); for (const p of l) if (p.kopf?.gut) t.set(p.platz, kern.eigen((await hol(p.kopf.id)).text)); const o = await datei('optionen'); if (typeof o === 'string') t.set('optionen', o); return t; }

// ------------------------------------------------------------------ Aufraeumen und Umhaengen
export async function benenne(platz, name) { await vorgang(['plaetze'], 'readwrite', async tx => { const P = tx.objectStore('plaetze'), p = await frage(P.get(platz)); if (p) P.put({ ...p, name: sauber(name, 40) }); }); melde('geaendert', { platz }); }
/** Raeumt den Platz samt Vorgaengern in den Korb und gibt dessen Kennung zurueck, null: der Platz war schon leer. Dort liegt alles zwei Wochen, auch wenn die Seite zugeht; stelleHer(kennung) holt es zurueck. ohneKorb: sofort und endgueltig (Abmelden an einem fremden Geraet). */
export async function loesche(platz, { ohneKorb = false } = {}) {
	const r = await vorgang(LAEDEN, 'readwrite', async tx => {
		const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), B = tx.objectStore('bilder'), N = tx.objectStore('spiel'), p = await frage(P.get(platz)); if (!p?.kopf) return null; const r = { id: kennung(), weg: Date.now(), platz: p, staende: [], bilder: [] };
		for (const i of new Set([p.kopf, ...p.vorher, p.cloud])) if (i) { const s = await frage(S.get(i)); if (s && s.platz !== platz && i === p.cloud) continue; /* zog auf einen eigenen Platz um */ const b = await frage(B.get(i)); if (s) r.staende.push(s); if (b) r.bilder.push(b); S.delete(i); B.delete(i); }
		if (p.cloud) P.put({ platz, name: '', kopf: null, vorher: [], cloud: p.cloud }); else P.delete(platz); if (!ohneKorb) N.put([r, ...frischerKorb(await frage(N.get('korb')))].slice(0, KORB), 'korb'); return r.id; // ein Rest mit cloud merkt sich, dass hier weggeraeumt wurde
	}); if (r) melde('geaendert', { platz }); return r;
}
const frischerKorb = k => (Array.isArray(k) ? k : []).filter(r => r?.id && r.platz?.kopf && Date.now() - r.weg < KORBZEIT);
/** Weggeraeumtes, das Letzte zuerst: { id, weg, platz, titel, name, stand }. */
export async function korb() { return frischerKorb(await datei('korb')).map(r => { const s = r.staende.find(q => q.id === r.platz.kopf); return { id: r.id, weg: r.weg, platz: r.platz.platz, titel: platztitel(r.platz.platz), name: r.platz.name, stand: s ? kurz(s) : null }; }); }
/** Holt etwas aus dem Korb. Ist sein Platz inzwischen besetzt oder schreibt das Spiel dort selbst, kommt es auf einen freien. Gibt den Platz zurueck, null: keiner frei, undefined: liegt nicht mehr im Korb. */
export async function stelleHer(id) {
	const wo = await vorgang(LAEDEN, 'readwrite', async tx => {
		const P = tx.objectStore('plaetze'), N = tx.objectStore('spiel'), k = frischerKorb(await frage(N.get('korb'))), r = k.find(q => q.id === id); if (!r) return undefined; const alle = await frage(P.getAll()), voll = p => alle.some(q => q.platz === p && q.kopf), da = !voll(r.platz.platz), ziel = da ? r.platz.platz : PLAETZE.find(p => p.startsWith('platz') && !voll(p)); if (!ziel) return null;
		for (const s of r.staende) tx.objectStore('staende').put({ ...s, platz: ziel }); for (const b of r.bilder) tx.objectStore('bilder').put(b); const dort = alle.find(q => q.platz === ziel); P.put(da ? r.platz : { ...r.platz, platz: ziel, name: r.platz.name || (FLUECHTIG.includes(r.platz.platz) ? platztitel(r.platz.platz) : ''), cloud: dort?.cloud ?? null }); N.put(k.filter(q => q !== r), 'korb'); return ziel;
	}); if (wo) melde('geaendert', { platz: wo }); return wo;
}
export async function nimmVorgaenger(platz, id) { // der gewaehlte Vorgaenger wird Kopf und gilt als juengster, der bisherige bleibt dahinter
	await vorgang(LAEDEN, 'readwrite', async tx => { const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), N = tx.objectStore('spiel'), p = await frage(P.get(platz)); if (!p?.vorher.includes(id)) throw new Speicherfehler('sonst', 'Diesen Vorgänger gibt es nicht mehr.'); const s = await frage(S.get(id)), n = (await frage(N.get('nr')) ?? 0) + 1; N.put(n, 'nr'); S.put({ ...s, nr: n }); P.put({ ...p, kopf: id, vorher: [p.kopf, ...p.vorher.filter(i => i !== id)] }); }); melde('geaendert', { platz });
}
export async function kopiere(id, nach, name) { const s = await lies(id); return schreibe(nach, s.text, { bild: await bildVon(id), name, zeit: s.zeit, von: s.geraet, nr: s.nr, lauf: s.lauf ?? kennung() }); } // gleich alt wie das Vorbild, sonst fuehrte «Weiterspielen» zur Kopie
export const freierPlatz = l => l.find(p => p.platz.startsWith('platz') && !p.kopf)?.platz ?? null;
export async function setzeCloud(platz, id) { await vorgang(['plaetze', 'staende'], 'readwrite', async tx => { const P = tx.objectStore('plaetze'), p = await frage(P.get(platz)); if (!p) return; if (p.cloud && p.cloud !== id && p.cloud !== p.kopf && !p.vorher.includes(p.cloud)) { const T = tx.objectStore('staende'); if ((await frage(T.get(p.cloud)))?.platz === platz) T.delete(p.cloud); } P.put({ ...p, cloud: id }); }); } // letzter gemeinsamer Stand mit dem Konto, siehe konto.js
export async function tauscheKennung(platz, alt, neu) { await vorgang(['plaetze', 'staende', 'bilder'], 'readwrite', async tx => { const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), B = tx.objectStore('bilder'), p = await frage(P.get(platz)); if (p?.kopf !== alt || alt === neu) return; const s = await frage(S.get(alt)), b = await frage(B.get(alt)); S.put({ ...s, id: neu }); if (b) { B.put({ ...b, id: neu }); B.delete(alt); } S.delete(alt); P.put({ ...p, kopf: neu, vorher: p.vorher.filter(i => i !== neu) }); }); } // gleicher Inhalt auf zwei Geraeten: eine Kennung

// ------------------------------------------------------------------ Dateien
const wort = s => String(s ?? '').toLowerCase().replace(/ä/g, 'ae').replace(/ö/g, 'oe').replace(/ü/g, 'ue').replace(/ß/g, 'ss').normalize('NFKD').replace(/[\u0300-\u036f]/g, '').replace(/[^a-z0-9]+/g, '-').slice(0, 40).replace(/^-+|-+$/g, '');
const tag = z => { const d = new Date(z || Date.now()), n = x => String(x).padStart(2, '0'); return `${d.getFullYear()}-${n(d.getMonth() + 1)}-${n(d.getDate())}`; };
export const dateiname = (karte, zeit) => ['aetheria', karte ? 'tag-' + karte.tag : 'stand', wort(karte?.ort), tag(zeit)].filter(Boolean).join('-') + '.txt';
/** Fassung zum Weitergeben, ohne Mitspielende. Ein beschaedigter Stand kommt so heraus, wie er da liegt. */
export async function ausfuhr(id) { const s = await hol(id); if (!s) throw new Speicherfehler('kaputt', SATZ.weg); const p = await pruefung(s); return p.gut ? { name: dateiname(p.karte, s.zeit), text: kern.weitergabe(s.text) || s.text } : { name: `aetheria-beschaedigt-${tag(s.zeit)}.txt`, text: s.text }; }
export function herunter(name, text) { const u = URL.createObjectURL(new Blob([text], { type: 'text/plain;charset=utf-8' })), a = document.createElement('a'); a.href = u; a.download = name; a.hidden = true; document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(u), 60e3); }
/** Liest eine fremde Datei und prueft sie ganz, ohne etwas zu schreiben: { text, karte } oder ein Speicherfehler, dessen Text man zeigen kann. */
export async function leseDatei(f) {
	if (!f?.size) throw new Speicherfehler('kaputt', 'Diese Datei ist leer.'); if (f.size > HOECHSTENS) throw new Speicherfehler('kaputt', 'Diese Datei ist viel zu gross für einen Spielstand.');
	let text; try { text = new TextDecoder('utf-8', { fatal: true }).decode(await f.arrayBuffer()); } catch { throw new Speicherfehler('kaputt', 'Das ist kein Spielstand von AETHERIA.'); }
	text = text.replace(/\r\n/g, '\n'); if (!text.endsWith('\n')) text += '\n'; const roh = kern.pruefe(text); if (!roh.grund) text = kern.eigen(text); const p = roh.grund ? roh : kern.pruefe(text); if (p.grund) throw new Speicherfehler('kaputt', p.grund, { text }); return { text, karte: p.karte ?? null, lauf: kennung() }; // eine Datei ist immer ein eigener Durchgang, auch die eigene von vorgestern. Mailprogramme und Editoren haengen gern Zeilenenden um
}

// ------------------------------------------------------------------ Vorschaubild, Speicherplatz, Reiter
/** Mitte des Spielbilds als JPEG, 640 x 360. Gleich nach dem Zeichnen rufen. Ein leeres Bild (die Grafikkarte hat schon aufgeraeumt) zaehlt als keines. */
export async function vorschau(bild, b = 640, h = 360) {
	try { const w = bild.videoWidth || bild.naturalWidth || bild.width, v = bild.videoHeight || bild.naturalHeight || bild.height; if (!w || !v) return null; const k = Math.min(w / b, v / h), c = document.createElement('canvas'); c.width = b; c.height = h; const x = c.getContext('2d', { alpha: false }); x.imageSmoothingQuality = 'high'; x.drawImage(bild, (w - b * k) / 2, (v - h * k) / 2, b * k, h * k, 0, 0, b, h); const j = await new Promise(ja => c.toBlob(ja, 'image/jpeg', .82)); return j && j.size > b * h / 50 ? j : null; } catch (e) { console.warn('Kein Vorschaubild.', e); return null; }
}
/** fest: der Browser raeumt nicht von sich aus auf. fluechtig: hier bleibt gar nichts liegen. */
export async function lage() { await vorgang(['spiel'], 'readonly', async () => {}).catch(() => {}); const s = globalThis.navigator?.storage, e = await s?.estimate?.().catch(() => null), fest = !merkblatt && (await s?.persisted?.().catch(() => false) ?? false); return { fest, darf: !merkblatt && !fest && !!s?.persist, belegt: e?.usage ?? 0, platz: e?.quota ?? 0, fluechtig: !!merkblatt }; }
export async function festigen() { return await globalThis.navigator?.storage?.persist?.().catch(() => false) ?? false; } // Firefox fragt nach, darum nur nach einem Klick
/** Nur ein Reiter soll spielen: true, solange dieser der einzige ist. Haelt den Vermerk, bis der Reiter schliesst. */
export const alleinig = async () => (await einzeln()).frei;

/** Huelle der ersten Fassung (ein einziger Stand): ohne Wert lesen, sonst schreiben. */
export async function slot(wert) { if (wert !== undefined) { await schreibe('schnell', wert); return 'schnell'; } const j = juengster(await liste()); return j ? (await lies(j.stand.id)).text : undefined; }

// ------------------------------------------------------------------ Anschluss an spiel.js
// Notiz im localStorage: wenn der Reiter verschwindet, kommt die Datenbank vielleicht nicht mehr dazu. Beim naechsten Start wandert sie in die Selbstsicherung
const NOTIZ = 'aetheria.notiz';
export function notiere(name, text) { try { localStorage.setItem(NOTIZ, JSON.stringify({ name, t: text, w: Date.now(), l: PLAETZE.includes(name) ? jetzt() : undefined })); return true; } catch { return false; } }
export function vergissNotiz() { try { localStorage.removeItem(NOTIZ); } catch { /* gesperrt */ } }
async function holeNotiz(l) { let n = null; try { n = JSON.parse(localStorage.getItem(NOTIZ) ?? 'null'); } catch { vergissNotiz(); } if (!n || typeof n.t !== 'string' || !PLAETZE.includes(n.name)) return false; const k = l.find(p => p.platz === n.name)?.kopf; if (!k || n.w > k.zeit + 1) try { await schreibe(n.name, n.t, { zeit: n.w, lauf: typeof n.l === 'string' ? n.l : k?.lauf ?? kennung() }); } catch (e) { if (e.art !== 'kaputt') return false; } vergissNotiz(); return true; }
/** Alles Gespeicherte am Stueck, danach nimmt sichere jede Aenderung entgegen: { dateien, bleibt, sichere(name, text), notiere, vergissNotiz, fertig }. Vorher verbinde(ausKern(core, bild)) rufen, sonst wird nur die Kopfzeile geprueft. */
export async function speicher({ beiFehler = () => {} } = {}) { bei('fehler', e => beiFehler(e.platz, e.fehler)); await holeNotiz(await liste()); return { dateien: await tabelle(), bleibt: !(await lage()).fluechtig, sichere: sichern, notiere, vergissNotiz, fertig }; }
/** Nur ein Reiter spielt. frei: dieser ist es. nimm(): dem andern das Spiel abnehmen, dort laeuft dann beiVerlust. */
export async function einzeln(beiVerlust = () => {}) { if (!globalThis.navigator?.locks) return { frei: true, nimm: async () => true }; const halte = wie => new Promise(ja => { navigator.locks.request('aetheria-spiel', wie, s => { ja(!!s); return s ? new Promise(() => {}) : undefined; }).catch(() => beiVerlust()); }); let frei = false; for (let i = 0; i < 16 && !(frei = await halte({ ifAvailable: true })); i++) await new Promise(r => setTimeout(r, 250)); /* nach dem Neuladen haelt die alte Seite die Sperre noch einen Augenblick: erst nach vier Sekunden gilt das Spiel als anderswo offen */ return { frei, nimm: () => halte({ steal: true }) }; }
