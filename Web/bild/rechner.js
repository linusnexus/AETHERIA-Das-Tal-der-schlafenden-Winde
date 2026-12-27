// Grosse Tafeln aus reinen Zahlen (tafeln.js, koerper.js) entstehen in einem eigenen Faden, waehrend der Kern im Hauptfaden die Welt baut.
// rechne(name): Versprechen auf das Ergebnis. null, wenn dieser Browser keinen Arbeiter hergibt: dann rechnet der Aufrufer selbst wie frueher. Ergebnisse bleiben liegen, eine andere Guete rechnet sie nicht noch einmal
export const NAMEN = ['effekte', 'korn', 'zelle'];
const da = new Map(), offen = new Map(); let arbeiter = null;
const zu = () => { arbeiter?.terminate(); arbeiter = null; }, aus = () => { for (const f of offen.values()) f(null); offen.clear(); zu(); };
export function rechne(name) {
	if (!da.has(name)) da.set(name, new Promise(ja => {
		if (typeof Worker === 'undefined' || typeof document === 'undefined') return ja(null); offen.set(name, ja);
		try { if (!arbeiter) { arbeiter = new Worker(new URL('./rechenarbeiter.js', import.meta.url), { type: 'module' }); arbeiter.onmessage = ({ data: [n, wert] }) => { offen.get(n)?.(wert); offen.delete(n); if (!offen.size) zu(); }; arbeiter.onerror = e => { console.warn('Rechenfaden fehlt, es wird hier gerechnet.', e.message ?? ''); aus(); }; } arbeiter.postMessage(name); } catch { aus(); }
	})); return da.get(name);
}
