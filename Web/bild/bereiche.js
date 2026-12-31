// Feste Netze auf der Karte: je Stoff ein grosser Puffer, darin je Netz ein Bereich, sichtbare Bereiche mit einem Aufruf. Benutzt von «welt» (alles auf einmal) und «dorf» (Haeuser um den Betrachter).
import { gebieteVon } from './gebiete.js';
export default function bereiche(B, { art = () => 0, sichtbar = () => true, kasten = [], frei0 = () => null } = {}) {
	const { netze: N } = B, stoff = new Map(); let bereiche = 0;
	function baue(liste) {
		const je = new Map(); for (const m of liste) if (!m.inst && m.ni) { if (!je.has(m.mat)) je.set(m.mat, []); je.get(m.mat).push(m); }
		for (const [mat, teile] of je) {
			let nv = 0, ni = 0; for (const m of teile) { nv += m.nv; ni += m.ni; } const V = N.puffer(nv * 28), I = N.indexpuffer(ni * 4), S = { mat, V, I, teile: [], reihen: {} }; let v0 = 0, i0 = 0;
			for (const m of teile) {
				N.schreibe(V, v0 * 28, m.v); const ix = new Uint32Array(m.ni); for (let j = 0; j < m.ni; j++) ix[j] = m.i[j] + v0; N.schreibe(I, i0 * 4, ix);
				const f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7); let ax = 1e9, ay = 1e9, az = 1e9, bx = -1e9, by = -1e9, bz = -1e9; for (let j = 0; j < f.length; j += 7) { const x = f[j], y = f[j + 1], z = f[j + 2]; if (x < ax) ax = x; if (x > bx) bx = x; if (y < ay) ay = y; if (y > by) by = y; if (z < az) az = z; if (z > bz) bz = z; }
				S.teile.push({ name: m.name, welt: art(m.name), strom: m.name === 'himmel.strom', decke: m.name === 'himmel.decke', ab: i0, zahl: m.ni, x: (ax + bx) / 2, y: (ay + by) / 2, z: (az + bz) / 2, r: Math.hypot(bx - ax, by - ay, bz - az) / 2, d: 0, nr: bereiche, ...(mat === 0 ? gebieteVon(m.v, m.nv) : null) }); kasten.push(ax - .5, ay - .5, az - .5, bx + .5, by + .5, bz + .5); /* Luft fuer Tuch im Wind */ v0 += m.nv; i0 += m.ni; bereiche++;
			}
			S.geo = N.index(N.ecken28(new B.THREE.BufferGeometry(), V, nv), I, ni); stoff.set(mat, S);
		}
	}
	const reihe = (S, zweck, m) => { const r = S.reihen[zweck] ??= N.reihe(S.geo, m, S.teile.length + 1); r.material = m; return r; };
	function sammle(S, zweck, m, sicht, weit = 1e9, frei = zweck[0] !== 's' && !B.ohneVerdeckung && frei0(), nimmt = null) { // sichtbare Bereiche in die Reihe, vorn zuerst; Schatten werfen auch verdeckte
		const r = reihe(S, zweck, m), z = B.u.uAuge.value.z, auf = B.u.uWelt.value.w, hide = B.quelle.verborgen; r.leer(); for (const b of S.teile) if (b.d - b.r < weit && (!nimmt || nimmt(b)) && (!frei || frei[b.nr]) && sichtbar(b, z, auf, B.u.uAuge.value.x, B.u.uAuge.value.y) && !(hide?.size && hide.has(b.name)) && sicht.xyz(b.x, b.y, b.z, b.r)) r.nimm(b.ab, b.zahl); return r.fertig() ? r : null;
	}
	const farbe = (S, sicht) => (S.mat === 0 ? B.gebiete.zuege(S.teile).map(z => sammle(S, z.zweck, z.stoff, sicht, 1e9, undefined, z.nimmt)) : [sammle(S, 'fest', B.weltstoff(S.mat), sicht)]); // alles, was den Farbteil eines Stoffs ausmacht: beim Boden je Gebiet ein Zug
	function frei() { for (const S of stoff.values()) { N.loesche(S.V); N.loesche(S.I); N.frei(S.geo); } stoff.clear(); }
	return { stoff, baue, sammle, farbe, frei, zahl: () => bereiche };
}
