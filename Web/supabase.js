// Kontodienst bei Supabase, ohne deren Bibliothek: fuenf Rufe an die Anmeldung, einer an die eigene Function (Web/konto/neu.js), fuenf an die Datenbank (Web/konto/tabellen.sql). Was konto.js erwartet, steht dort im Kopf.
//   richteEin(supabase({ adresse: 'https://….supabase.co', schluessel: 'sb_publishable_…' }))
// Der Schluessel ist der oeffentliche: Er sagt nur, welches Projekt gemeint ist. Rechte gibt erst die Anmeldung, und die Datenbank prueft sie je Zeile.
const MERK = 'aetheria.konto', FRIST = 20000;
// Kennungen der Anmeldung -> Arten in konto.js. Nach dem Satz des Dienstes wird nie geschaut
const ART = { invalid_credentials: 'falsch', user_already_exists: 'vergeben', email_exists: 'vergeben', weak_password: 'schwach', email_address_invalid: 'adresse', validation_failed: 'adresse', email_not_confirmed: 'unbestaetigt', signup_disabled: 'zu', email_provider_disabled: 'zu', over_request_rate_limit: 'langsam', over_email_send_rate_limit: 'langsam', user_banned: 'verboten' };
const wirf = (art, mehr) => { throw Object.assign(new Error('Konto: ' + art), { art }, mehr); };

export function supabase({ adresse, schluessel, merk = globalThis.localStorage, hole = (...a) => fetch(...a), jetzt = () => Date.now() }) {
	const basis = adresse.replace(/\/+$/, ''); let ich = null; // laeuft auch, wenn der Browser sich nichts merken darf: dann bis zum Schliessen
	const lies = () => { try { const t = merk?.getItem(MERK); return t ? JSON.parse(t) : merk ? null : ich; } catch { return ich; } };
	const behalte = s => { ich = s; try { if (s) merk?.setItem(MERK, JSON.stringify(s)); else merk?.removeItem(MERK); } catch { /* Fenster ohne Gedaechtnis */ } };
	async function ruf(weg, { zugang, koerper, art = 'POST' } = {}) {
		let a; try { a = await hole(basis + weg, { method: art, headers: { apikey: schluessel, ...(koerper !== undefined && { 'Content-Type': 'application/json' }), ...(zugang && { Authorization: 'Bearer ' + zugang }) }, body: koerper === undefined ? undefined : JSON.stringify(koerper), signal: AbortSignal.timeout(FRIST), cache: 'no-store', credentials: 'omit' }); } catch { wirf('offline'); }
		let d = null; try { const t = await a.text(); d = t ? JSON.parse(t) : null; } catch { if (a.ok) wirf('offline'); /* mitten in der Antwort abgerissen, oder ein Hotelnetz antwortet statt des Dienstes */ } if (a.ok) return d;
		if (a.status >= 500) wirf('offline'); wirf(ART[d?.error_code] ?? (a.status === 429 ? 'langsam' : a.status === 401 ? 'abgelaufen' : a.status === 403 ? 'verboten' : 'sonst'), { status: a.status });
	}
	const nimm = d => { if (!d?.access_token || !d.user?.id) wirf(d?.id ? 'unbestaetigt' : 'sonst'); behalte({ zugang: d.access_token, erneuern: d.refresh_token, bis: jetzt() + (d.expires_in ?? 3600) * 1000, id: d.user.id, anzeige: d.user.email || 'Konto' }); };
	// Der Schein zum Erneuern gilt nur einmal. Zwei Fenster duerfen ihn nie zugleich einloesen
	const allein = f => globalThis.navigator?.locks ? navigator.locks.request(MERK, f) : f(); let laeuft = null;
	const erneuere = alt => laeuft ??= allein(async () => { const s = lies(); if (!s) wirf('abgelaufen'); if (s.zugang !== alt) return s.zugang; /* ein anderes Fenster war schneller */ try { nimm(await ruf('/auth/v1/token?grant_type=refresh_token', { koerper: { refresh_token: s.erneuern } })); } catch (e) { if (['offline', 'langsam'].includes(e.art)) throw e; behalte(null); wirf('abgelaufen'); } return lies().zugang; }).finally(() => { laeuft = null; });
	const schein = async () => { const s = lies(); if (!s) wirf('abgelaufen'); return s.bis - jetzt() > 60000 ? s.zugang : erneuere(s.zugang); };
	async function tu(name, koerper = {}) { const weg = '/rest/v1/rpc/aetheria_' + name, z = await schein(); try { return await ruf(weg, { zugang: z, koerper }); } catch (e) { if (e.art !== 'abgelaufen') throw e; return ruf(weg, { zugang: await erneuere(z), koerper }); } } // die Uhr des Geraets kann falsch gehen: dann zeigt es sich erst hier
	const gut = r => { if (r?.gut !== true) wirf(['zusammenstoss', 'voll', 'kaputt'].includes(r?.art) ? r.art : 'sonst'); }, werte = w => ({ email: String(w.adresse ?? '').trim().toLowerCase(), password: String(w.wort ?? '') });
	return {
		name: 'Supabase', felder: [{ id: 'adresse', name: 'E-Mail' }, { id: 'wort', name: 'Passwort', geheim: true }],
		wer: async () => { const s = lies(); return s ? { id: s.id, anzeige: s.anzeige } : null; }, // ohne Netz: auch im Zug bleibt man angemeldet
		anmelden: async w => nimm(await ruf('/auth/v1/token?grant_type=password', { koerper: werte(w) })), registrieren: async w => { await ruf('/functions/v1/konto-neu', { koerper: werte(w) }); nimm(await ruf('/auth/v1/token?grant_type=password', { koerper: werte(w) })); }, // Web/konto/neu.js: ohne Bestaetigungsmail
		vergessen: async () => wirf('sonst'), // braucht einen eigenen Versand fuer Mails; die Seite bietet es noch nicht an
		abmelden: async () => { const s = lies(); behalte(null); if (s) try { await ruf('/auth/v1/logout?scope=local', { zugang: s.zugang }); } catch { /* hier ist man abgemeldet, der Schein laeuft von selbst ab */ } },
		kontoLoeschen: async () => { gut(await tu('konto_loeschen')); behalte(null); },
		liste: async () => { const l = await tu('liste'); if (!Array.isArray(l)) wirf('kaputt'); return l; }, verlauf: platz => tu('verlauf', { platz }),
		hochladen: async (stand, erwartet) => gut(await tu('hochladen', { stand, erwartet: erwartet ?? null })),
		herunterladen: async id => { const s = await tu('herunterladen', { kennung: id }); if (!s) wirf('kaputt'); return { stand: s }; },
	};
}
