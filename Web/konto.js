// Konto: dieselben Staende auf mehreren Geraeten. Diese Datei kennt keinen Dienst. Wer einen anschliesst, ruft einmal richteEin(dienst), erst dann zeigt die Oberflaeche den Knopf.
//
// Ein Dienst ist ein Objekt mit genau diesen Aufrufen. Er wirft bei Fehlern { art, text } mit art: offline, abgelaufen, verboten, zusammenstoss, voll, kaputt; beim Anmelden auch falsch, vergeben, schwach, adresse, unbestaetigt, zu, langsam.
// Der erste Dienst ist Web/supabase.js, eingetragen wird er in Web/dienst.js.
//   name                             wie der Dienst heisst                    felder   [{ id, name, geheim }] fuer das Anmeldeformular
//   wer()                            { id, anzeige } oder null                anmelden(werte)  registrieren(werte)  vergessen(werte)  abmelden()  kontoLoeschen()
//   liste()                          [{ platz, id, eltern, zeit, geraet, sha, karte, name }]   ein Kopf je Platz
//   hochladen(stand, erwartet)       tauscht den Kopf in einem Schritt, wenn er noch erwartet ist, sonst zusammenstoss. Dieselbe id ein zweites Mal ist kein Fehler
//   herunterladen(id)                { stand }                                verlauf(platz)   aeltere Staende bleiben erhalten
// Der Server prueft den Zugriff je Zeile, nicht diese Seite. Hierher gehoert nur, was jeder lesen darf.
import * as speicher from './speicher.js';

/** Was mit einem Platz geschieht. hier, dort: Kennungen der Koepfe oder null, basis: letzter gemeinsamer Stand. Nie nach Uhrzeit, denn Geraeteuhren gehen falsch. */
export function abgleich(hier, dort, basis) {
	if (hier === dort) return 'gleich'; if (!dort) return basis ? 'fragen' : 'hochladen'; // dort weggeraeumt: nicht still neu anlegen
	if (!hier) return basis ? 'fragen' : 'herunterladen'; if (dort === basis) return 'hochladen'; return hier === basis ? 'herunterladen' : 'fragen';
}

let dienst = null, wer = null, gestoert = null, letzter = 0, laeuft = null, warte = 0, uhr = 0; const fragen = new Map(), hoerer = new Set();
export const eingerichtet = () => !!dienst;
export const bei = f => { hoerer.add(f); return () => hoerer.delete(f); };
const sag = () => { const s = stand(); for (const f of hoerer) try { f(s); } catch (e) { console.error(e); } };
/** Fuer die Anzeige: { da, name, felder, wer, laeuft, letzter, fehler, fragen: [{ platz, hier, dort, grund }] } */
export const stand = () => ({ da: !!dienst, name: dienst?.name ?? '', land: dienst?.land ?? '', felder: dienst?.felder ?? [], wer, laeuft: !!laeuft, letzter, fehler: gestoert, fragen: [...fragen.values()] });
const SATZ = { offline: 'Keine Verbindung. Deine Stände liegen hier und werden später nachgereicht.', abgelaufen: 'Die Anmeldung ist abgelaufen. Melde dich noch einmal an.', verboten: 'Das Konto lässt das nicht zu.', voll: 'Im Konto ist kein Platz mehr.', kaputt: 'Der Dienst hat etwas geschickt, das kein Spielstand ist.', zusammenstoss: 'Auf einem anderen Gerät wurde eben gesichert.', sonst: 'Der Dienst antwortet nicht wie erwartet. Deine Stände liegen weiter hier.',
	falsch: 'E-Mail oder Passwort stimmt nicht.', vergeben: 'Zu dieser E-Mail gibt es schon ein Konto. Melde dich damit an.', schwach: 'Das Passwort ist zu kurz oder zu einfach. Nimm mindestens acht Zeichen.', adresse: 'Das ist keine gültige E-Mail-Adresse.', unbestaetigt: 'Das Konto ist noch nicht bestätigt. Öffne den Link in der E-Mail, dann melde dich an.', zu: 'Neue Konten sind im Moment nicht möglich.', langsam: 'Zu viele Versuche. Warte ein paar Minuten und versuch es dann noch einmal.' };
const deute = e => { const art = SATZ[e?.art] ? e.art : e instanceof TypeError && /fetch|network|load/i.test(e.message) ? 'offline' : 'sonst'; return { art, text: SATZ[art] }; };

export async function richteEin(d) { dienst = d; wer = null; gestoert = null; fragen.clear(); clearTimeout(uhr); if (d) try { wer = await d.wer(); if (wer) await kontowechsel(); } catch (e) { gestoert = deute(e); } sag(); if (wer) gleicheAb(); }
async function kontowechsel() { // Gemeinsame Vorfahren gelten je Konto. Sonst landete der Stand der einen Person im Konto der anderen
	const alt = await speicher.datei('konto'); if (alt !== wer.id) { for (const p of await speicher.liste()) if (p.cloud) await speicher.setzeCloud(p.platz, null); await speicher.datei('konto', wer.id); return true; } return false;
}
async function tu(name, ...a) { try { const r = await dienst[name](...a); gestoert = null; return r; } catch (e) { gestoert = deute(e); throw Object.assign(new Error(gestoert.text), gestoert); } finally { sag(); } }
export async function anmelden(werte, neu = false) { await tu(neu ? 'registrieren' : 'anmelden', werte); wer = await tu('wer'); if (wer) { await kontowechsel(); await gleicheAb(); } sag(); return wer; }
export const vergessen = werte => tu('vergessen', werte);
/** behalten: die Staende bleiben auf diesem Geraet liegen. Sonst raeumt es nur weg, was sicher im Konto liegt. */
export async function abmelden({ behalten = true } = {}) { if (!behalten) { await gleicheAb(); if (!gestoert) for (const p of await speicher.liste()) if (p.kopf && p.kopf.id === p.cloud) await speicher.loesche(p.platz, { ohneKorb: true }); } await tu('abmelden'); wer = null; fragen.clear(); clearTimeout(uhr); sag(); }
export async function kontoLoeschen() { await tu('kontoLoeschen'); wer = null; fragen.clear(); await speicher.datei('konto', ''); for (const p of await speicher.liste()) if (p.cloud) await speicher.setzeCloud(p.platz, null); sag(); }

/** Die Selbstsicherung wandert mit, denn wer nie von Hand sichert, hat nur sie. Abschalten geht. */
const wandert = async p => p !== 'auto' || (await speicher.datei('konto.auto')) !== false;
export const mitSelbstsicherung = an => speicher.datei('konto.auto', !!an); export const selbstsicherungWandert = () => wandert('auto');
/** f() ist wahr, solange ein Tal laeuft. Dann holt der Abgleich keine Selbstsicherung herunter: das laufende Spiel schriebe sie gleich wieder zu. Er fragt, und geklaert wird es am Titelbild. */
let imSpiel = () => false; export const laeuftSpiel = f => { imSpiel = f; }; export const nurAmTitel = platz => speicher.FLUECHTIG.includes(platz) && imSpiel();

/** Alle Plaetze angleichen. Laeuft nie zweimal zugleich; was eine Entscheidung braucht, steht danach in stand().fragen. */
export function gleicheAb() { if (!dienst || !wer) return Promise.resolve(); return laeuft ??= runde().finally(() => { laeuft = null; sag(); }); }
async function runde() {
	sag(); await speicher.fertig(); fragen.clear();
	try {
		const dort = new Map((await dienst.liste()).map(s => [s.platz, s])), hier = await speicher.liste();
		for (const p of hier) { const d = dort.get(p.platz) ?? null; if (!p.kopf && !d) { if (p.cloud) await speicher.setzeCloud(p.platz, null); continue; } if (!await wandert(p.platz)) continue; if (!p.kopf && p.cloud && speicher.FLUECHTIG.includes(p.platz)) continue; /* leer, weil der Stand auf einen eigenen Platz zog: der naechste kommt von selbst */ if (p.kopf && !p.kopf.gut) continue; // ein beschaedigter Stand geht nirgends hin
			if (p.kopf && d && p.kopf.id !== d.id && p.kopf.sha && p.kopf.sha === d.sha) { await speicher.tauscheKennung(p.platz, p.kopf.id, d.id); await speicher.setzeCloud(p.platz, d.id); continue; } // gleicher Inhalt
			const was = abgleich(p.kopf?.id ?? null, d?.id ?? null, p.cloud); if (was === 'gleich') { if (p.cloud !== d.id) await speicher.setzeCloud(p.platz, d.id); } else if (was === 'hochladen') await hinauf(p, d?.id ?? null); else if (was === 'herunterladen' && !nurAmTitel(p.platz)) await herab(p, d); else frage(p, d); }
		gestoert = null; letzter = Date.now(); warte = 0;
	} catch (e) { gestoert = deute(e); if (gestoert.art === 'abgelaufen') wer = null; if (gestoert.art === 'offline') { warte = Math.min(600, warte ? warte * 2 : 15); clearTimeout(uhr); uhr = setTimeout(gleicheAb, warte * 1e3); uhr?.unref?.(); } }
}
const frage = (p, d) => fragen.set(p.platz, { platz: p.platz, titel: p.titel, name: p.name, hier: p.kopf, dort: d, grund: !p.kopf ? 'Hier weggeräumt, im Konto noch da.' : !d ? 'Im Konto weggeräumt, hier noch da.' : 'Auf zwei Geräten weitergespielt.' });
async function hinauf(p, erwartet) { const s = await speicher.lies(p.kopf.id); try { await dienst.hochladen({ id: s.id, platz: p.platz, eltern: erwartet, zeit: s.zeit, geraet: s.geraet, sha: s.sha, karte: s.karte, name: p.name, kern: s.kern, lauf: s.lauf, text: s.text }, erwartet); } catch (e) { if (e?.art !== 'zusammenstoss') throw e; frage(p, (await dienst.liste()).find(x => x.platz === p.platz) ?? null); return; } await speicher.setzeCloud(p.platz, s.id); }
async function herab(p, d, nach = p.platz) { const { stand: s } = await dienst.herunterladen(d.id); if (typeof s?.text !== 'string') throw { art: 'kaputt' }; let neu; try { neu = await speicher.schreibe(nach, s.text, { id: nach === p.platz ? d.id : undefined, zeit: s.zeit, von: s.geraet, lauf: s.lauf ?? null, name: s.name || undefined, erwartet: nach === p.platz ? p.kopf?.id ?? null : undefined }); } catch (e) { if (e.art === 'kaputt') throw { art: 'kaputt' }; throw e; } if (d.sha && neu.sha && d.sha !== neu.sha) throw { art: 'kaputt' }; if (nach === p.platz) await speicher.setzeCloud(p.platz, d.id); return neu; } // ersetzt nur den Platz, nie das laufende Spiel

/** Antwort auf eine Frage. wahl: hier (dieser Stand gilt), dort (der aus dem Konto gilt), beide (der aus dem Konto kommt auf einen freien Platz). Die andere Fassung bleibt als Vorgaenger. */
export async function loese(platz, wahl) {
	const f = fragen.get(platz); if (!f) return; if (nurAmTitel(platz)) throw Object.assign(new Error('Kläre das am Titelbild. Solange dein Tal läuft, sichert es selbst darüber.'), { art: 'sonst' }); const p = (await speicher.liste()).find(q => q.platz === platz);
	try {
		if (wahl === 'dort') { if (f.dort) await herab(p, f.dort); else { await speicher.loesche(platz); } }
		else { if (wahl === 'beide' && f.dort && f.hier) { const frei = speicher.freierPlatz(await speicher.liste()); if (!frei) throw Object.assign(new Error('Dafür ist kein Platz mehr frei.'), { art: 'sonst' }); await herab(p, f.dort, frei); } if (p.kopf) await hinauf(p, f.dort?.id ?? null); else if (f.dort) { await dienst.hochladen({ platz, id: null, eltern: f.dort.id }, f.dort.id); await speicher.setzeCloud(platz, null); } }
		fragen.delete(platz);
	} finally { sag(); }
}

let bald = 0; speicher.bei('geaendert', e => { if (!dienst || !wer || e.fremd || laeuft) return; clearTimeout(bald); bald = setTimeout(gleicheAb, 4000); bald?.unref?.(); }); // erst hier sichern, dann in Ruhe hinauf
globalThis.addEventListener?.('online', () => { if (gestoert?.art === 'offline') { warte = 0; gleicheAb(); } });
