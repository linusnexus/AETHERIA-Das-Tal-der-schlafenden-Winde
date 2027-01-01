// Teil «dorf»: Haeuser der Doerfer um das Tal. Die ferne Fassung liegt in der Welt (Kerngruppen «haus.<dorf>.<nr>.fern»), hier kommt das ganze Dorf in voller Gestalt dazu, sobald man sich naehert.
// Stuben («….stube») und Kleines («….fein») sind eigene Netze und werden nur von nahem gezeichnet. Je Bild wird hoechstens ein Dorf geholt.
import { DURCHSICHTIG } from './stoffe.js';
import bereiche from './bereiche.js';
import { fernHier } from './fern.js';
const HOLEN = 300, LASSEN = 380, STUBE = 55, FEIN = 24, VORAB_BIS = 160, SCHATTENLOS = new Set([13, 15, 23, 100, 25]); // m vom Auge zur Dorfmitte, zur Stube, zum Kleinen (kHamletFein)
export default function dorf(B) {
	const N = B.netze, q = () => B.quelle.land?.doerfer, da = new Map(), szenen = {}, sz = n => (szenen[n] ??= N.szene()); let liste = null;
	function hole(d) {
		const netze = q().netze(d.nr); if (!netze.length) return; const kasten = [], T = bereiche(B, { kasten, frei0: () => T.deckung?.an, sichtbar: b => b.d - b.r < (b.name.endsWith('.stube') ? STUBE : b.name.endsWith('.fein') ? FEIN : 1e9) }); T.baue(netze); T.deckung = B.quelle.verdeckung?.(new Float32Array(kasten)); T.folge = [...T.stoff.values()].filter(S => !DURCHSICHTIG.has(S.mat)); T.namen = new Set(netze.map(m => m.name.replace(/\.(stube|fein)$/, '') + '.fern'));
		for (const n of T.namen) B.quelle.verborgen.add(n); da.set(d.nr, T);
	}
	function lass(nr) { const T = da.get(nr); if (!T) return; for (const n of T.namen) B.quelle.verborgen.delete(n); T.deckung?.frei(); T.frei(); da.delete(nr); }
	function zeichne(szene, m, P, weit, ohne) { const s = sz(szene); s.children.length = 0; if (!fernHier(B.u.uAuge.value.x, B.u.uAuge.value.z, B.u.uAuge.value.y)) for (const T of da.values()) for (const S of T.folge) if (!ohne?.has(S.mat)) { const r = T.sammle(S, szene[0] === 's' ? 's' + P.kaskade : szene, m(S.mat), P.sicht, weit); if (r) s.children.push(r); } if (s.children.length) B.zeichne(s, P.kamera); }
	return {
		name: 'dorf', stand: () => ({ doerfer: da.size, bereiche: [...da.values()].reduce((n, T) => n + T.zahl(), 0) }),
		bild(F) {
			if (!q()) return; liste ??= q().orte(); const [x, y, z] = F.kopf.eye; let best = null; if (z < 230 && z > -60) for (const d of liste) { d.d = Math.hypot(d.x - x, d.y - y); if (da.has(d.nr) ? d.d > LASSEN : d.d < HOLEN && (!best || d.d < best.d)) { if (da.has(d.nr)) lass(d.nr); else best = d; } } if (best) hole(best);
			for (const T of da.values()) for (const S of T.stoff.values()) { for (const b of S.teile) b.d = Math.hypot(b.x - x, b.y - y, b.z - z); if (F.nr % 20 === 0 || F.sprung) S.teile.sort((a, c) => a.d - a.r - c.d + c.r); }
		},
		schatten(P) { if (P.ruhend !== false) zeichne('schatten' + P.kaskade, m => B.weltstoff(m, { art: 'schatten' }), P, 1e9, P.ohne ?? SCHATTENLOS); },
		tiefe(P) { zeichne('tiefe', m => B.weltstoff(m, { art: 'tiefe' }), P, VORAB_BIS, B.MASKE); },
		fest(P) { const s = sz('fest'); s.children.length = 0; if (!fernHier(B.u.uAuge.value.x, B.u.uAuge.value.z, B.u.uAuge.value.y)) for (const T of da.values()) for (const S of T.folge) for (const r of T.farbe(S, P.sicht)) if (r) s.children.push(r); if (s.children.length) B.zeichne(s, P.kamera); },
		effekte(P) { const s = sz('glas'); s.children.length = 0; if (!fernHier(B.u.uAuge.value.x, B.u.uAuge.value.z, B.u.uAuge.value.y)) for (const T of da.values()) { const S = T.stoff.get(13), r = S && T.sammle(S, 'fest', B.weltstoff(13), P.sicht); if (r) s.children.push(r); } if (s.children.length) B.zeichne(s, P.kamera); },
		frei() { for (const nr of [...da.keys()]) lass(nr); },
	};
}
