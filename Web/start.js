// Laden mit echtem Fortschritt: Kern und Licht holen, Welt in Teilen bauen. Fehler kommen als Stoerung mit einem Satz, den man versteht.
import boot from './kern.mjs';

export class Stoerung extends Error { constructor(titel, rat, grund) { super(titel); this.rat = rat; this.cause = grund; } }
const ort = name => new URL(name, import.meta.url);

// Kann dieses Geraet das Spiel ueberhaupt zeigen? Vor dem Laden fragen, nicht nach 20 MB
export function pruefe() {
	const simd = Uint8Array.of(0, 97, 115, 109, 1, 0, 0, 0, 1, 5, 1, 96, 0, 1, 123, 3, 2, 1, 0, 10, 10, 1, 8, 0, 65, 0, 253, 15, 253, 98, 11);
	if (typeof WebAssembly !== 'object' || !WebAssembly.validate(simd)) throw new Stoerung('Dieser Browser ist zu alt für das Tal.', 'Aktualisiere ihn oder nimm einen neuen Chrome, Edge, Firefox oder Safari (ab 16.4).');
	const c = document.createElement('canvas'); c.width = c.height = 4; const gl = c.getContext('webgl2'); if (!gl) throw new Stoerung('Dein Browser zeigt hier keine 3D-Grafik.', 'Das Spiel braucht WebGL 2. Schalte in den Einstellungen des Browsers die «Hardwarebeschleunigung» ein und lade die Seite neu. Hilft das nicht, probiere einen anderen Browser.');
	const info = gl.getExtension('WEBGL_debug_renderer_info'), karte = String(gl.getParameter(info ? info.UNMASKED_RENDERER_WEBGL : gl.RENDERER)); gl.getExtension('WEBGL_lose_context')?.loseContext();
	return { karte, langsam: /swiftshader|llvmpipe|software|basic render/i.test(karte) };
}
// Aus irgendeinem Fehler wird einer, mit dem man etwas anfangen kann
export function alsStoerung(e) {
	if (e instanceof Stoerung) return e; const t = String(e?.message ?? e);
	if (e instanceof RangeError || /memory|OOM|allocation|enlarge/i.test(t)) return new Stoerung('Der Speicher reicht nicht.', 'Schliesse andere Reiter und Programme und lade die Seite neu. Auf dem Handy hilft oft ein Neustart des Browsers.', e);
	if (/fetch|network|load failed|NetworkError/i.test(t)) return new Stoerung('Die Verbindung ist abgebrochen.', 'Prüfe das Internet und lade die Seite neu. Gespeichertes bleibt erhalten.', e);
	return new Stoerung('Das Tal ist nicht erwacht.', 'Lade die Seite neu. Gespeichertes bleibt erhalten.', e);
}

async function hole(name, sag = () => {}, soll = 0) { // mit Fortschritt; soll: Groesse, wenn der Server gepackt sendet
	const r = await fetch(ort(name)); if (!r.ok) throw new Stoerung('Eine Datei des Spiels fehlt.', 'Lade die Seite neu. Bleibt es dabei, wird das Spiel gerade erneuert: Versuch es in ein paar Minuten noch einmal.', Error(name + ': ' + r.status));
	if (!r.body || !soll) { const b = await r.arrayBuffer(); sag(1); return new Uint8Array(b); }
	let aus = new Uint8Array(soll), n = 0; const lies = r.body.getReader(); for (;;) { const { done, value } = await lies.read(); if (done) break; if (n + value.length > aus.length) { const neu = new Uint8Array(Math.max(aus.length * 2, n + value.length)); neu.set(aus.subarray(0, n)); aus = neu; } aus.set(value, n); n += value.length; sag(Math.min(1, n / soll)); }
	return n === aus.length ? aus : aus.slice(0, n);
}
const digest = async bytes => Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', bytes)), b => b.toString(16).padStart(2, '0')).join('');

const auspacken = async b => new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer());
// Vorrat an Koerpern: beschriebene Speicherseiten an ihren Platz legen, gleich nach dem Start des Moduls (siehe Web/licht.mjs)
export function legeVorrat(core, b) {
	const k = new Uint32Array(b.buffer, b.byteOffset, 4); if (k[0] !== 0x31564541) return false; const [, n, ende, seite] = k, nr = new Uint32Array(b.buffer, b.byteOffset + 16, n); if (!core._wachse(ende)) throw RangeError('memory');
	const M = core.HEAPU8, ab = 16 + n * 4; for (let i = 0; i < n; i++) M.set(b.subarray(ab + i * seite, ab + (i + 1) * seite), nr[i] * seite); return true;
}
// prepare(sag): { core, light, vorrat }. sag(0..1). light: vorgerechnete Verdeckung, null wenn sie nicht zum Kern passt (dann rechnet der Kern selbst)
export async function prepare(sag = () => {}) {
	const plan = await hole('licht.json').then(b => JSON.parse(new TextDecoder().decode(b))).catch(() => null), anteil = [0, 0, 0], g = plan?.groesse ?? [12e6, 4e6, 0], ganz = g.reduce((a, b) => a + b, 0), melde = (k, x) => { anteil[k] = x * g[k]; sag(anteil.reduce((a, b) => a + b, 0) / ganz); };
	const extra = async (name, k) => { if (!plan) return null; const d = await hole(name, x => melde(k, x), g[k]).catch(() => null); if (!d?.length || crypto.subtle && plan[name.slice(0, -4)] !== await digest(d)) return null; return auspacken(d).catch(() => null); };
	const nebenher = [extra('licht.bin', 1), extra('vorrat.bin', 2)], wasmBinary = await hole('kern.wasm', x => melde(0, x), g[0]), passt = plan && (!crypto.subtle || plan.kern === await digest(wasmBinary)), core = await boot({ wasmBinary }), [light, v] = await Promise.all(nebenher);
	const vorrat = !!(passt && v && legeVorrat(core, v)); if (!passt || !light || !vorrat) console.warn('Vorgerechnetes passt nicht zum Spielkern, es wird hier berechnet.'); return { core, light: passt ? light : null, vorrat };
}
const atme = () => new Promise(r => { const k = new MessageChannel(); k.port1.onmessage = () => r(); requestAnimationFrame(() => k.port2.postMessage(0)); setTimeout(r, 120); }); // ein Bild lang Luft, auch bei verdecktem Reiter
// Welt in Teilen aufrichten, dazwischen zeichnet der Browser. sag(anteil, name)
const TEILE = [['Die Berge steigen auf', 1], ['Mühle, Weberei und Türme entstehen', 2], ['Geschichten ziehen ein', 1], ['Drei Dörfer bekommen Dächer', 2], ['Der Bach findet seinen Weg', 1], ['Lärchen und Gras wachsen', 2], ['Elysara steigt empor', 3], ['Umbrael öffnet sich', 3], ['Pfade legen sich ins Gelände', 2], ['Der Wind sucht seine Wege', 2]];
export async function baue(core, sag = () => {}) {
	const n = core._bauTeile(), ganz = TEILE.reduce((s, t) => s + t[1], 0); let bis = 0; const zeiten = [];
	for (let k = 0; k < n; k++) { sag(bis / ganz, TEILE[k]?.[0]); await atme(); const t = performance.now(); core._bauTeil(k); zeiten.push(performance.now() - t); bis += TEILE[k]?.[1] ?? 0; } sag(1); await atme(); return zeiten;
}
export function start(core, light) {
	const ptr = light ? core._malloc(light.length) : 0;
	try { if (ptr) core.HEAPU8.set(light, ptr); if (!core._start(ptr, light?.length ?? 0)) throw Error('Ungültige Lichtdaten'); } finally { if (ptr) core._free(ptr); }
}
