// Welcher Dienst die Konten fuehrt. Beides ist oeffentlich und darf hier stehen: Adresse des Projekts und der «publishable key» (sb_publishable_…). Nie einen geheimen Schluessel (sb_secret_…) eintragen.
// Leer hiesse: keine Anmeldung, und das Spiel zeigt auch keinen Knopf dafuer.
export const KONTO = { adresse: 'https://epyjilmxlkagqfekwkeo.supabase.co', schluessel: 'sb_publishable_O319DqPXqjQi28cV2YFXUw_I_Hfb_Ji', land: 'in Zürich' }; // land: wo die Daten liegen, fuer den Satz auf der Kontoseite («in Zürich»)

/** Einmal beim Start, wenn die Staende bereitliegen. laeuft(): wahr, solange ein Tal laeuft */
export async function verbindeKonto(laeuft, wo = KONTO) {
	if (!wo.adresse || !wo.schluessel) return false; const [K, { supabase }] = await Promise.all([import('./konto.js'), import('./supabase.js')]); K.laeuftSpiel(laeuft); K.richteEin(Object.assign(supabase(wo), { land: wo.land })).catch(e => console.warn('Konto', e)); return true; // das Spiel wartet nicht darauf
}
