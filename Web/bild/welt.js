// Teil «welt»: feste Netze der laufenden Welt aus quelle.welt, je Stoff ein grosser Puffer, sichtbare Bereiche mit einem Aufruf. w/weltdateien ersetzt das durch gebackene Kacheln.
// Schnittstelle fuer andere Teile: B.teile.welt.wasser und .effekte zeichnen Wasser (15), Wasserfall (100) und Glas (13) mit den Stoffen aus B.weltstoffe.
import { DURCHSICHTIG } from './stoffe.js';
import bereiche from './bereiche.js';
import { saetze } from './saetze.js';
import { fernVon, fernHier } from './fern.js';
const VORAUS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 21, 22, 24, 25, 26, 27, 28, 29, 100]; // Stoffe der festen Welt, geprueft in Tests/ladezeit_tests.cpp. Fehlt einer, kommt er erst mit der Welt; einer zu viel kostet nur ein Programm
const BAHN = { defines: { BAHN: 1 } }, VORAB_BIS = 160, SCHATTENLOS = new Set([13, 15, 23, 100, 25]);
export default function welt(B) {
	const N = B.netze, kasten = []; let deckung = null;
	const art = n => (fernVon(n) ? 2 + fernVon(n) : n.startsWith('himmel') ? 1 : n.startsWith('tiefe') ? 2 : 0);
	const sichtbar = (b, z, auf, x, y) => ((b.fein ??= b.name.endsWith('.fein')) && b.d - b.r > 24 ? false : b.welt > 2 || fernHier(x, z, y) ? b.welt === 2 + fernHier(x, z, y) && b.welt > 2 : b.welt === 1 ? auf > (b.strom ? 1 : 0) && z > -60 && (!b.decke || z > 150) : b.welt === 2 ? z < 46 : z > -150); // «….fein»: was in den Stuben herumliegt, nur aus der Naehe (kHamletFein)
	const haupt = bereiche(B, { art, sichtbar, kasten, frei0: () => deckung?.an }), { stoff, baue, frei, zahl } = haupt;
	let ort = null; // der Ort hinter dem Portal, eigene Puffer: kommt und geht mit dem Betrachter
	const alle = m => [stoff.get(m), ort?.b.stoff.get(m)].filter(Boolean), sammle = (S, ...r) => (S.ort ?? haupt).sammle(S, ...r);
	const reiheNeu = () => { folge = [...stoff.values(), ...(ort?.b.stoff.values() ?? [])].filter(S => !DURCHSICHTIG.has(S.mat)); };
	const szenen = {}, sz = n => (szenen[n] ??= N.szene());
	function zeichne(szene, reihen, kamera) { const s = sz(szene); s.children.length = 0; for (const r of reihen) if (r) s.children.push(r); if (s.children.length) B.zeichne(s, kamera); }
	let folge = [];
	async function programme(stoffe, melde) { const l = []; if (stoffe.includes(23) && B.weltstoffe.has(23)) await saetze(B).laden(); /* Lichtbahnen brauchen Pinsel und Tafeln */ for (const m of stoffe) { l.push(m === 23 ? B.weltstoff(23, BAHN) : B.weltstoff(m)); if (!DURCHSICHTIG.has(m)) l.push(B.weltstoff(m, { art: 'tiefe' }), B.weltstoff(m, { art: 'schatten' })); } await B.uebersetze(l, melde); }
	return {
		name: 'welt', stoff, bereiche: zahl,
		async laden(melde) { baue(B.quelle.welt); deckung = B.quelle.verdeckung?.(new Float32Array(kasten)); reiheNeu(); await programme([...stoff.keys()], melde); },
		frueh: () => programme(VORAUS),
		fern(netze) { // [] beim Verlassen
			if (ort) { ort.deckung?.frei(); ort.b.frei(); ort = null; } if (netze.some(m => !m.inst)) { const k = [], o = ort = {}; o.b = bereiche(B, { art, sichtbar, kasten: k, frei0: () => o.deckung?.an }); o.b.baue(netze); for (const S of o.b.stoff.values()) S.ort = o.b; o.deckung = B.quelle.verdeckung?.(new Float32Array(k)); } reiheNeu();
		},
		bild(F) { const [x, y, z] = F.kopf.eye; let i = 0; for (const S of folge) { S.nah = 1e9; for (const b of S.teile) { b.d = Math.hypot(b.x - x, b.y - y, b.z - z); if (b.d - b.r < S.nah) S.nah = b.d - b.r; if (b.geb?.length) B.gebiete.naeher(b.geb, b.d - b.r); } if (F.nr % folge.length === i++ || F.sprung) S.teile.sort((a, c) => a.d - a.r - c.d + c.r); } },
		schatten(P) { if (P.ruhend === false) return; zeichne('schatten' + P.kaskade, folge.map(S => ((P.ohne ?? SCHATTENLOS).has(S.mat) ? null : sammle(S, 's' + P.kaskade, B.weltstoff(S.mat, { art: 'schatten' }), P.sicht))), P.kamera); },
		tiefe(P) { zeichne('tiefe', folge.map(S => (B.MASKE.has(S.mat) ? null : sammle(S, 'tiefe', B.weltstoff(S.mat, { art: 'tiefe' }), P.sicht, VORAB_BIS))), P.kamera); },
		fest(P) { zeichne('fest', folge.flatMap(S => (S.ort ?? haupt).farbe(S, P.sicht)), P.kamera); },
		wasser(P) { zeichne('wasser', [15, 100].flatMap(m => alle(m).map(S => sammle(S, 'fest', B.weltstoff(m), P.sicht))), P.kamera); },
		effekte(P) { const L = [13, 23].flatMap(alle); if (L.length) zeichne('glas', L.map(S => sammle(S, 'fest', S.mat === 23 ? B.weltstoff(23, BAHN) : B.weltstoff(S.mat), P.sicht)), P.kamera); },
		frei() { ort?.deckung?.frei(); ort?.b.frei(); deckung?.frei(); frei(); },
	};
}
