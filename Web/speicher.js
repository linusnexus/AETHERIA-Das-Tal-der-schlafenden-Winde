// Spielstaende und Einstellungen im Browser: IndexedDB «aetheria», Fassung 2.
// Ein Stand ist unveraenderlich. Sichern legt einen neuen an und haengt den Platz um, zwei Vorgaenger bleiben. Was ein Stand bedeutet, weiss nur der Kern (verbinde).
//   verbinde({ pruefe, weitergabe, eigen, stand, lade, bild, fassung })   aus einem geladenen Kern: verbinde(ausKern(core, bild)), Ausgaenge in Web/stand_aus.h
//     pruefe(text) -> { karte } oder { grund }, weitergabe(text) -> Text ohne Mitspielende, eigen(text) -> Stand eines anderen Rechners fuer diese Figur, stand() -> laufendes Spiel oder '', lade(text) -> wahr, bild() -> Blob des Spielbilds
//   tabelle()                   Name -> Text fuer die Dateien des Kerns (auto, schnell, platz1 …, optionen)
//   sichern(name, text)         vom Kern gerufen, wartet nicht. Was daraus wurde, sagt bei('gesichert' | 'fehler', …)
//   liste() lies(id) bildVon(id) schreibe(platz, text, …) loesche stelleHer nimmVorgaenger kopiere benenne datei ausfuhr leseDatei
// Laeden: spiel (freie Dateien nach Namen; «tal» ist der einzige Stand der ersten Fassung und bleibt liegen), staende, bilder, plaetze.

export const EIGENE = 8, VORGAENGER = 2, HOECHSTENS = 1 << 20;
export const PLAETZE = ['auto', 'schnell', ...Array.from({ length: EIGENE }, (_, i) => 'platz' + (i + 1))];
export const platztitel = p => p === 'auto' ? 'Selbstsicherung' : p === 'schnell' ? 'Schnellstand' : 'Platz ' + p.slice(5);
const NAME = 'aetheria', FASSUNG = 2, LAEDEN = ['spiel', 'staende', 'bilder', 'plaetze'], RUHE = 12 * 60e3; // so weit liegen die Vorgaenger der Selbstsicherung mindestens auseinander

// art: voll, zusammenstoss (ein anderer Reiter war schneller), kaputt, gesperrt, neuer (diese Seite ist aelter als die Datenbank), fehlt, sonst
export class Speicherfehler extends Error { constructor(art, text, mehr = {}) { super(text); this.name = 'Speicherfehler'; this.art = art; Object.assign(this, mehr); } }
const SATZ = { voll: 'Auf diesem Gerät ist kein Platz mehr für den Stand.', neuer: 'Eine neuere Fassung des Spiels hat hier schon gesichert. Lade die Seite neu.', fehlt: 'Dieser Browser bewahrt hier nichts auf.', sonst: 'Der Speicher des Browsers antwortet nicht.', kaputt: 'Dieser Stand ist beschädigt.', weg: 'Dieser Stand fehlt.', gesperrt: 'Das Spiel ist noch in einem anderen Reiter offen. Schliesse ihn, dann geht es weiter.', zusammenstoss: 'In einem anderen Reiter wurde inzwischen gesichert.' };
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
	if (von === 1) { const q = tx.objectStore('spiel').get('tal'); q.onsuccess = () => { if (typeof q.result !== 'string' || !q.result) return; const id = kennung(); // Karte und Pruefsumme kommen beim ersten Ansehen dazu: hier darf nur die Datenbank arbeiten
		tx.objectStore('staende').put({ id, nr: 1, platz: 'platz1', text: q.result, sha: null, karte: null, zeit: 0, geraet: null, kern: '', eltern: null }); tx.objectStore('plaetze').put({ platz: 'platz1', name: 'Dein bisheriges Tal', kopf: id, vorher: [], cloud: null }); tx.objectStore('spiel').put(1, 'nr'); }; }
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
/** bei('gesichert', e => …) gibt die Funktion zum Abmelden zurueck. Arten: sichert, gesichert, fehler, geaendert (fremd: in einem anderen Reiter), gesperrt, fluechtig, knapp */
export function bei(art, tun) { if (!hoerer.has(art)) hoerer.set(art, new Set()); hoerer.get(art).add(tun); return () => hoerer.get(art).delete(tun); }
function melde(art, e = {}) { for (const f of hoerer.get(art) ?? []) try { f({ art, ...e }); } catch (x) { console.error(x); } if (art === 'geaendert' && !e.fremd) kanal?.postMessage({ platz: e.platz }); }
if (kanal) kanal.onmessage = e => melde('geaendert', { platz: e.data?.platz, fremd: true });

// ------------------------------------------------------------------ Schreiben
async function alsDaten(bild) { try { const b = await (typeof bild === 'function' ? bild() : bild); return b?.size ? { art: b.type || 'image/jpeg', daten: await b.arrayBuffer() } : null; } catch (e) { console.warn('Das Vorschaubild fehlt.', e); return null; } } // haelt kein Sichern auf
async function haenge(tx, stand, foto, { erwartet, name, nr }) {
	const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), B = tx.objectStore('bilder'), N = tx.objectStore('spiel'), alt = await frage(P.get(stand.platz)) ?? { platz: stand.platz, name: '', kopf: null, vorher: [], cloud: null };
	if (erwartet !== undefined && alt.kopf !== erwartet) throw new Speicherfehler('zusammenstoss', SATZ.zusammenstoss, { kopf: alt.kopf, text: stand.text });
	const kopf = alt.kopf && await frage(S.get(alt.kopf)); if (kopf && stand.sha && kopf.sha === stand.sha) { if (foto) B.put({ id: kopf.id, ...foto }); if (name !== undefined) P.put({ ...alt, name }); return kopf; } // nichts Neues: die Vorgaenger behalten ihren Wert
	const hoch = Math.max(await frage(N.get('nr')) ?? 0, kopf?.nr ?? 0) + 1; N.put(hoch, 'nr'); let kette = [alt.kopf, ...alt.vorher].filter(Boolean);
	if (stand.platz === 'auto' && kopf && alt.vorher.length) { const v = await frage(S.get(alt.vorher[0])); if (v && kopf.zeit >= v.zeit && kopf.zeit - v.zeit < RUHE && stand.zeit - kopf.zeit < RUHE) kette = alt.vorher; } // sonst laegen alle drei Selbstsicherungen in derselben Viertelstunde. Der letzte Stand vor einer Pause bleibt
	const neu = { ...stand, nr: nr ?? hoch, eltern: alt.kopf }, bleibt = kette.slice(0, VORGAENGER); for (const i of [alt.kopf, ...alt.vorher]) if (i && !bleibt.includes(i)) { if (i !== alt.cloud) S.delete(i); B.delete(i); }
	S.put(neu); if (foto) B.put({ id: neu.id, ...foto }); P.put({ ...alt, name: name ?? alt.name, kopf: neu.id, vorher: bleibt }); return neu;
}
const altbilder = () => vorgang(LAEDEN, 'readwrite', async tx => { const k = new Set((await frage(tx.objectStore('plaetze').getAll())).map(p => p.kopf)), B = tx.objectStore('bilder'); for (const i of await frage(B.getAllKeys())) if (!k.has(i)) B.delete(i); });
/** erwartet: Kennung des Kopfs, den man zuletzt gesehen hat (null: leerer Platz). Fehlt es, gewinnt der letzte. Ein Ergebnis heisst: liegt auf der Platte. */
export async function schreibe(platz, text, { bild = null, erwartet, name, zeit = Date.now(), nr, id = kennung(), von } = {}) {
	if (!PLAETZE.includes(platz)) throw new Speicherfehler('sonst', 'Diesen Platz gibt es nicht.'); const p = kern.pruefe(text); if (p.grund) throw new Speicherfehler('kaputt', p.grund, { text });
	const [sha, foto, g] = await Promise.all([summe(text), alsDaten(bild), geraet()]), stand = { id, nr: 0, platz, text, sha, karte: p.karte ?? null, zeit, geraet: von ?? g.id, kern: kern.fassung, eltern: null }, wie = { erwartet, nr, name: name === undefined ? undefined : sauber(name, 40) };
	for (let mal = 0; ; ++mal) try { const s = await vorgang(LAEDEN, 'readwrite', tx => haenge(tx, stand, mal < 2 ? foto : null, wie)); melde('geaendert', { platz }); if (mal) melde('knapp', { platz, text: 'Der Speicher ist fast voll. Ältere Bilder mussten weichen, die Stände sind alle da.' }); return s; }
		catch (e) { if (e.art !== 'voll') throw e; if (mal > 1) throw new Speicherfehler('voll', SATZ.voll, { text, platz, ursache: e }); if (!mal) await altbilder().catch(() => {}); } // zuerst aeltere Bilder opfern, dann das neue, nie einen Text
}

/** Das laufende Spiel auf einen Platz legen. Ein Ergebnis heisst: liegt auf der Platte. */
export function lege(platz, wie = {}) { const text = kern.stand(); if (!text) return Promise.reject(new Speicherfehler('sonst', 'Gerade gibt es nichts zu sichern.')); return schreibe(platz, text, { bild: kern.bild, ...wie }); }
/** Einen Stand oeffnen, auch einen Vorgaenger. Der Kern blendet ab und laedt. vorher: das laufende Spiel zuerst in die Selbstsicherung legen (der gewaehlte Text ist dann schon gelesen und kann nicht mehr verdraengt werden). */
export async function oeffneStand(id, { vorher = false } = {}) { const s = await lies(id); if (vorher && kern.stand()) await lege('auto'); if (!kern.lade(kern.eigen(s.text))) throw new Speicherfehler('kaputt', 'Das Spiel konnte diesen Stand nicht öffnen.', { id, text: s.text }); return kurz(s); }

// Warteschlange fuer den Kern: er schreibt, ohne zu warten. Folgt schon der naechste Stand fuer denselben Platz, zaehlt nur der.
const wartet = new Map(); let laeuft = null;
export function sichern(name, text, bild = kern.bild) { let b = null; if (PLAETZE.includes(name)) try { b = typeof bild === 'function' ? bild() : bild; } catch { /* Bild fehlt */ } wartet.set(name, { text, bild: b }); melde('sichert', { platz: name }); return laeuft ??= arbeite().finally(() => { laeuft = null; }); }
async function arbeite() {
	await null; while (wartet.size) { const [name, a] = wartet.entries().next().value; wartet.delete(name);
		try { if (PLAETZE.includes(name)) melde('gesichert', { platz: name, stand: kurz(await schreibe(name, a.text, { bild: a.bild })) }); else { await datei(name, a.text); melde('gesichert', { platz: name }); } }
		catch (e) { const f = deute(e); console.warn('Sichern misslang:', name, f.art, f.ursache ?? ''); melde('fehler', { platz: name, fehler: f, text: a.text }); } }
}
export async function fertig() { while (laeuft) await laeuft; }

// ------------------------------------------------------------------ Lesen
const kurz = s => ({ id: s.id, nr: s.nr, platz: s.platz, zeit: s.zeit, karte: s.karte, geraet: s.geraet, kern: s.kern, sha: s.sha, eltern: s.eltern, gut: s.gut ?? true, grund: s.grund ?? '' });
async function pruefung(s) { if (typeof s?.text !== 'string') return { gut: false, grund: SATZ.weg }; const p = kern.pruefe(s.text); if (p.grund) return { gut: false, grund: p.grund }; if (s.sha && ![null, s.sha].includes(await summe(s.text))) return { gut: false, grund: SATZ.kaputt }; return { gut: true, grund: '', karte: p.karte ?? s.karte ?? null }; }
/** Alle zehn Plaetze in fester Reihenfolge, auch die leeren: { platz, titel, name, kopf, vorher, cloud }. Jeder Stand ist geprueft (gut, grund). */
export async function liste() {
	const [pl, st] = await vorgang(['plaetze', 'staende'], 'readonly', async tx => [await frage(tx.objectStore('plaetze').getAll()), await frage(tx.objectStore('staende').getAll())]), S = new Map(st.map(s => [s.id, s])), P = new Map(pl.map(p => [p.platz, p])), neu = [];
	const mach = async id => { const s = S.get(id), p = await pruefung(s), v = { nr: 0, zeit: 0, karte: null, ...s, id, ...p }; if (p.gut && (!s.sha || !s.karte)) { v.sha ??= await summe(s.text); if (v.sha !== s.sha || v.karte !== s.karte) neu.push({ ...s, sha: v.sha, karte: v.karte }); } return kurz(v); };
	const aus = await Promise.all(PLAETZE.map(async platz => { const p = P.get(platz); return { platz, titel: platztitel(platz), name: p?.name ?? '', kopf: p?.kopf ? await mach(p.kopf) : null, vorher: await Promise.all((p?.vorher ?? []).map(mach)), cloud: p?.cloud ?? null }; }));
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
/** Raeumt den Platz samt Vorgaengern weg und gibt alles zurueck. stelleHer(rest) macht es ungeschehen, solange der Platz leer ist. */
export async function loesche(platz) {
	const rest = await vorgang(LAEDEN, 'readwrite', async tx => { const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), B = tx.objectStore('bilder'), p = await frage(P.get(platz)); if (!p?.kopf) return null; const r = { platz: p, staende: [], bilder: [] }; for (const i of new Set([p.kopf, ...p.vorher, p.cloud])) if (i) { const s = await frage(S.get(i)), b = await frage(B.get(i)); if (s) r.staende.push(s); if (b) r.bilder.push(b); S.delete(i); B.delete(i); } if (p.cloud) P.put({ platz, name: '', kopf: null, vorher: [], cloud: p.cloud }); else P.delete(platz); return r; }); melde('geaendert', { platz }); return rest; // ein Rest mit cloud merkt sich, dass hier weggeraeumt wurde
}
export async function stelleHer(rest) { const ok = await vorgang(LAEDEN, 'readwrite', async tx => { const P = tx.objectStore('plaetze'); if ((await frage(P.get(rest.platz.platz)))?.kopf) return false; for (const s of rest.staende) tx.objectStore('staende').put(s); for (const b of rest.bilder) tx.objectStore('bilder').put(b); P.put(rest.platz); return true; }); if (ok) melde('geaendert', { platz: rest.platz.platz }); return ok; }
export async function nimmVorgaenger(platz, id) { // der gewaehlte Vorgaenger wird Kopf und gilt als juengster, der bisherige bleibt dahinter
	await vorgang(LAEDEN, 'readwrite', async tx => { const P = tx.objectStore('plaetze'), S = tx.objectStore('staende'), N = tx.objectStore('spiel'), p = await frage(P.get(platz)); if (!p?.vorher.includes(id)) throw new Speicherfehler('sonst', 'Diesen Vorgänger gibt es nicht mehr.'); const s = await frage(S.get(id)), n = (await frage(N.get('nr')) ?? 0) + 1; N.put(n, 'nr'); S.put({ ...s, nr: n }); P.put({ ...p, kopf: id, vorher: [p.kopf, ...p.vorher.filter(i => i !== id)] }); }); melde('geaendert', { platz });
}
export async function kopiere(id, nach, name) { const s = await lies(id); return schreibe(nach, s.text, { bild: await bildVon(id), name, zeit: s.zeit, von: s.geraet, nr: s.nr }); } // gleich alt wie das Vorbild, sonst fuehrte «Weiterspielen» zur Kopie
export const freierPlatz = l => l.find(p => p.platz.startsWith('platz') && !p.kopf)?.platz ?? null;
/** Vor einem neuen Spiel: liegt der juengste Stand nur in Selbstsicherung oder Schnellstand, kommt er auf einen freien eigenen Platz. null: nichts zu tun, false: keiner frei. */
export async function bewahre(l) { const j = juengster(l); if (!j || j.platz.startsWith('platz') || l.some(p => p.platz.startsWith('platz') && [p.kopf, ...p.vorher].some(s => s?.sha && s.sha === j.stand.sha))) return null; const frei = freierPlatz(l); if (!frei) return false; await kopiere(j.stand.id, frei, 'Vor dem neuen Spiel'); return frei; }
export async function setzeCloud(platz, id) { await vorgang(['plaetze', 'staende'], 'readwrite', async tx => { const P = tx.objectStore('plaetze'), p = await frage(P.get(platz)); if (!p) return; if (p.cloud && p.cloud !== id && p.cloud !== p.kopf && !p.vorher.includes(p.cloud)) tx.objectStore('staende').delete(p.cloud); P.put({ ...p, cloud: id }); }); } // letzter gemeinsamer Stand mit dem Konto, siehe konto.js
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
	text = text.replace(/\r\n/g, '\n'); if (!text.endsWith('\n')) text += '\n'; const roh = kern.pruefe(text); if (!roh.grund) text = kern.eigen(text); const p = roh.grund ? roh : kern.pruefe(text); if (p.grund) throw new Speicherfehler('kaputt', p.grund, { text }); return { text, karte: p.karte ?? null }; // Mailprogramme und Editoren haengen gern Zeilenenden um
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
export function notiere(name, text) { try { localStorage.setItem(NOTIZ, JSON.stringify({ name, t: text, w: Date.now() })); return true; } catch { return false; } }
export function vergissNotiz() { try { localStorage.removeItem(NOTIZ); } catch { /* gesperrt */ } }
async function holeNotiz(l) { let n = null; try { n = JSON.parse(localStorage.getItem(NOTIZ) ?? 'null'); } catch { vergissNotiz(); } if (!n || typeof n.t !== 'string' || !PLAETZE.includes(n.name)) return false; const k = l.find(p => p.platz === n.name)?.kopf; if (!k || n.w > k.zeit + 1) try { await schreibe(n.name, n.t, { zeit: n.w }); } catch (e) { if (e.art !== 'kaputt') return false; } vergissNotiz(); return true; }
/** Alles Gespeicherte am Stueck, danach nimmt sichere jede Aenderung entgegen: { dateien, bleibt, sichere(name, text), notiere, vergissNotiz, fertig }. Vorher verbinde(ausKern(core, bild)) rufen, sonst wird nur die Kopfzeile geprueft. */
export async function speicher({ beiFehler = () => {} } = {}) { bei('fehler', e => beiFehler(e.platz, e.fehler)); await holeNotiz(await liste()); return { dateien: await tabelle(), bleibt: !(await lage()).fluechtig, sichere: sichern, notiere, vergissNotiz, fertig }; }
/** Nur ein Reiter spielt. frei: dieser ist es. nimm(): dem andern das Spiel abnehmen, dort laeuft dann beiVerlust. */
export async function einzeln(beiVerlust = () => {}) { if (!globalThis.navigator?.locks) return { frei: true, nimm: async () => true }; const halte = wie => new Promise(ja => { navigator.locks.request('aetheria-spiel', wie, s => { ja(!!s); return s ? new Promise(() => {}) : undefined; }).catch(() => beiVerlust()); }); return { frei: await halte({ ifAvailable: true }), nimm: () => halte({ steal: true }) }; }
