// Teil «welt»: feste Netze der laufenden Welt aus quelle.welt, je Stoff ein grosser Puffer, sichtbare Bereiche mit einem Aufruf. w/weltdateien ersetzt das durch gebackene Kacheln.
// Schnittstelle fuer andere Teile: B.teile.welt.wasser und .effekte zeichnen Wasser (15), Wasserfall (100) und Glas (13) mit den Stoffen aus B.weltstoffe.
import { DURCHSICHTIG } from './stoffe.js';
const VORAB_BIS = 160, SCHATTENLOS = new Set([13, 15, 23, 100, 25]);
export default function welt(B) {
	const { gl, netze: N } = B, stoff = new Map(), kasten = []; let bereiche = 0, deckung = null;
	const art = n => (n.startsWith('himmel') ? 1 : n.startsWith('tiefe') ? 2 : 0);
	const sichtbar = (b, z, auf) => (b.welt === 1 ? auf > (b.strom ? 1 : 0) && z > -60 && (!b.decke || z > 150) : b.welt === 2 ? z < 46 : z > -150);
	function baue(liste) {
		const je = new Map(); for (const m of liste) if (!m.inst && m.ni) { if (!je.has(m.mat)) je.set(m.mat, []); je.get(m.mat).push(m); }
		for (const [mat, teile] of je) {
			let nv = 0, ni = 0; for (const m of teile) { nv += m.nv; ni += m.ni; } const V = N.puffer(nv * 28), I = N.indexpuffer(ni * 4), S = { mat, V, I, teile: [], reihen: {} }; let v0 = 0, i0 = 0;
			for (const m of teile) {
				N.schreibe(V, v0 * 28, m.v); const ix = new Uint32Array(m.ni); for (let j = 0; j < m.ni; j++) ix[j] = m.i[j] + v0; N.schreibe(I, i0 * 4, ix);
				const f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7); let ax = 1e9, ay = 1e9, az = 1e9, bx = -1e9, by = -1e9, bz = -1e9; for (let j = 0; j < f.length; j += 7) { const x = f[j], y = f[j + 1], z = f[j + 2]; if (x < ax) ax = x; if (x > bx) bx = x; if (y < ay) ay = y; if (y > by) by = y; if (z < az) az = z; if (z > bz) bz = z; }
				S.teile.push({ name: m.name, welt: art(m.name), strom: m.name === 'himmel.strom', decke: m.name === 'himmel.decke', ab: i0, zahl: m.ni, x: (ax + bx) / 2, y: (ay + by) / 2, z: (az + bz) / 2, r: Math.hypot(bx - ax, by - ay, bz - az) / 2, d: 0, nr: bereiche }); kasten.push(ax - .5, ay - .5, az - .5, bx + .5, by + .5, bz + .5); /* Luft fuer Tuch im Wind */ v0 += m.nv; i0 += m.ni; bereiche++;
			}
			S.geo = N.index(N.ecken28(new B.THREE.BufferGeometry(), V, nv), I, ni); stoff.set(mat, S);
		}
	}
	const reihe = (S, zweck, m) => { const r = S.reihen[zweck] ??= N.reihe(S.geo, m, S.teile.length + 1); r.material = m; return r; };
	const szenen = {}, sz = n => (szenen[n] ??= N.szene());
	function sammle(S, zweck, m, sicht, weit = 1e9, frei = zweck[0] !== 's' && !B.ohneVerdeckung && deckung?.an) { // sichtbare Bereiche in die Reihe, vorn zuerst; Schatten werfen auch verdeckte
		const r = reihe(S, zweck, m), z = B.u.uAuge.value.z, auf = B.u.uWelt.value.w, hide = B.quelle.verborgen; r.leer(); for (const b of S.teile) if (b.d - b.r < weit && (!frei || frei[b.nr]) && sichtbar(b, z, auf) && !(hide?.size && hide.has(b.name)) && sicht.xyz(b.x, b.y, b.z, b.r)) r.nimm(b.ab, b.zahl); return r.fertig() ? r : null;
	}
	function zeichne(szene, reihen, kamera) { const s = sz(szene); s.children.length = 0; for (const r of reihen) if (r) s.children.push(r); if (s.children.length) B.zeichne(s, kamera); }
	let folge = [];
	return {
		name: 'welt', stoff, bereiche: () => bereiche,
		async laden(melde) { baue(B.quelle.welt); deckung = B.quelle.verdeckung?.(new Float32Array(kasten)); folge = [...stoff.values()].filter(S => !DURCHSICHTIG.has(S.mat)); const l = []; for (const S of stoff.values()) { l.push(B.weltstoff(S.mat)); if (!DURCHSICHTIG.has(S.mat)) l.push(B.weltstoff(S.mat, { art: 'tiefe' }), B.weltstoff(S.mat, { art: 'schatten' })); } await B.uebersetze(l, melde); },
		bild(F) { const [x, y, z] = F.kopf.eye; let i = 0; for (const S of folge) { S.nah = 1e9; for (const b of S.teile) { b.d = Math.hypot(b.x - x, b.y - y, b.z - z); if (b.d - b.r < S.nah) S.nah = b.d - b.r; } if (F.nr % folge.length === i++ || F.sprung) S.teile.sort((a, c) => a.d - a.r - c.d + c.r); } },
		schatten(P) { if (P.ruhend === false) return; zeichne('schatten' + P.kaskade, folge.map(S => ((P.ohne ?? SCHATTENLOS).has(S.mat) ? null : sammle(S, 's' + P.kaskade, B.weltstoff(S.mat, { art: 'schatten' }), P.sicht))), P.kamera); },
		tiefe(P) { zeichne('tiefe', folge.map(S => (B.MASKE.has(S.mat) ? null : sammle(S, 'tiefe', B.weltstoff(S.mat, { art: 'tiefe' }), P.sicht, VORAB_BIS))), P.kamera); },
		fest(P) { zeichne('fest', folge.map(S => sammle(S, 'fest', B.weltstoff(S.mat), P.sicht)), P.kamera); },
		wasser(P) { zeichne('wasser', [15, 100].map(m => stoff.get(m) && sammle(stoff.get(m), 'fest', B.weltstoff(m), P.sicht)), P.kamera); },
		effekte(P) { const S = stoff.get(13); if (S) zeichne('glas', [sammle(S, 'fest', B.weltstoff(13), P.sicht)], P.kamera); },
		frei() { deckung?.frei(); for (const S of stoff.values()) { N.loesche(S.V); N.loesche(S.I); N.frei(S.geo); } stoff.clear(); },
	};
}
