// Zeiten, Zahlen und kleine Saetze der Menueseiten.
const zwei = n => String(n).padStart(2, '0');
export const uhr = h => `${zwei(Math.floor(h) % 24)}:${zwei(Math.floor(h * 60) % 60)}`;
export function dauer(s) { const m = Math.floor(s / 60), h = Math.floor(m / 60); return h >= 10 ? `${h} Stunden` : h ? `${h} Std. ${m % 60} Min.` : m > 1 ? `${m} Minuten` : m ? '1 Minute' : 'noch keine Minute'; }
const TAGE = ['Sonntag', 'Montag', 'Dienstag', 'Mittwoch', 'Donnerstag', 'Freitag', 'Samstag'], MONATE = ['Januar', 'Februar', 'März', 'April', 'Mai', 'Juni', 'Juli', 'August', 'September', 'Oktober', 'November', 'Dezember'];
/** «vor 3 Minuten», «heute um 14:20», «gestern um 19:05», «am 12. März» */
export function wann(z, jetzt = Date.now()) {
	if (!z) return 'aus einer früheren Fassung'; const d = new Date(z), n = new Date(jetzt), s = (jetzt - z) / 1000, t = new Date(n.getFullYear(), n.getMonth(), n.getDate()), alt = Math.ceil((t - d) / 864e5), um = `um ${zwei(d.getHours())}:${zwei(d.getMinutes())}`;
	if (s < 50) return 'gerade eben'; if (s < 90) return 'vor einer Minute'; if (s < 3300) return `vor ${Math.round(s / 60)} Minuten`; if (alt <= 0) return 'heute ' + um; if (alt === 1) return 'gestern ' + um; if (alt < 7) return `am ${TAGE[d.getDay()]} ${um}`;
	return `am ${d.getDate()}. ${MONATE[d.getMonth()]}${d.getFullYear() === n.getFullYear() ? '' : ' ' + d.getFullYear()}`;
}
export const gross = b => b > 1e9 ? `${(b / 1e9).toFixed(1).replace('.', ',')} GB` : b > 1e6 ? `${(b / 1e6).toFixed(1).replace('.', ',')} MB` : `${Math.max(1, Math.round(b / 1e3))} kB`;
/** Ort, Stufe, Spielzeit in einer Zeile */
export const steckbrief = (k, zwischen = ' · ') => k ? [k.ort, `Tag ${k.tag}`, k.stufe ? `Stufe ${k.stufe}` : '', dauer(k.gespielt)].filter(Boolean).join(zwischen) : 'Dieser Stand wartet noch auf seine Prüfung.';
