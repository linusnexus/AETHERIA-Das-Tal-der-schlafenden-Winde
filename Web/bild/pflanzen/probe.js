// Kleiner Garten fuer Pruefungen, im Eckformat des Kerns: Wiese, Blumen, Baeume in jeder Entfernung, Felsen und Baeume der Himmelswelt. Ohne Daten aus dem Kern.
// Benutzt von probe.html?garten=1 und von Tests/pflanzennetz.mjs. Halme: Reihen aus linker und rechter Ecke, uv.x 0/1, uv.y Hoehenanteil. Blattkarten: vier Ecken mit uv 10..11
import { zufall } from './netz.js';
const w = x => Math.round(Math.min(1, Math.sqrt(Math.max(0, x)) * .8) * 255);
export function netz(name, mat, ecken, index, inst) { // ecken: [[x,y,z, u,v, nx,ny,nz, r,g,b,a], ...] linear
	const b = new ArrayBuffer(ecken.length * 28), d = new DataView(b); ecken.forEach((e, k) => { const o = k * 28; for (let q = 0; q < 5; ++q) d.setFloat32(o + q * 4, e[q], true); for (let q = 0; q < 3; ++q) { d.setInt8(o + 20 + q, Math.round(e[5 + q] * 127)); d.setUint8(o + 24 + q, w(e[8 + q])); } d.setUint8(o + 27, Math.round(e[11] * 255)); });
	const i = Uint32Array.from(index); return { name, mat, v: new Uint8Array(b), nv: ecken.length, i, ni: i.length, inst, n: inst.length / 12 };
}
export function busch(halme = 14) { // ein Grasbueschel
	const E = [], I = []; for (let k = 0; k < halme; ++k) { const z = q => zufall(k * 41 + q * 7 + 3), a = k * 2.39996, r = .26 * Math.sqrt(z(1)), h = .22 + .26 * z(2), c = Math.cos(a), s = Math.sin(a), b = .006 + .004 * z(3), o = E.length, R = 4; for (let j = 0; j < R; ++j) { const t = j / (R - 1), n = r + .16 * t * t * h / .3, br = b * (1 - t * .96); for (const q of [-1, 1]) E.push([c * n - s * br * q, s * n + c * br * q, h * t, (q + 1) / 2, t, c * .4, s * .4, .8, .20 + .16 * t, .34 + .20 * t, .10 + .05 * t, 1]); } for (let j = 0; j < R - 1; ++j) { const q = o + j * 2; I.push(q, q + 1, q + 3, q, q + 3, q + 2); } }
	return [E, I];
}
export function rohr(E, I, von, bis, r0, r1, n, farbe) { const o = E.length, a = bis.map((x, j) => x - von[j]), l = Math.hypot(...a), A = a.map(x => x / l), u = Math.abs(A[2]) < .9 ? [-A[1], A[0], 0] : [1, 0, 0], ul = Math.hypot(...u), U = u.map(x => x / ul), V = [A[1] * U[2] - A[2] * U[1], A[2] * U[0] - A[0] * U[2], A[0] * U[1] - A[1] * U[0]]; for (let k = 0; k <= n; ++k) { const w = k / n * Math.PI * 2, d = [0, 1, 2].map(j => U[j] * Math.cos(w) + V[j] * Math.sin(w)); E.push([...von.map((x, j) => x + d[j] * r0), 0, k / n, ...d, ...farbe, 1], [...bis.map((x, j) => x + d[j] * r1), l, k / n, ...d, ...farbe, 1]); } for (let k = 0; k < n; ++k) { const q = o + k * 2; I.push(q, q + 2, q + 3, q, q + 3, q + 1); } }
export function baum(hoehe = 14, karten = 420) { // Nadelbaum: [Laub, Rinde] je [Ecken, Index]
	const E = [], I = [], R = [], J = []; rohr(R, J, [0, 0, -.3], [0, 0, hoehe], .34, .03, 9, [.17, .09, .05]);
	for (let k = 0; k < 40; ++k) { const t = .16 + .8 * k / 40, a = k * 2.39996, l = (1 - t) * hoehe * .27; rohr(R, J, [0, 0, t * hoehe], [Math.cos(a) * l, Math.sin(a) * l, t * hoehe - l * .15], .05 * (1 - t) + .012, .008, 5, [.17, .09, .05]); }
	for (let k = 0; k < karten; ++k) { const z = q => zufall(k * 61 + q * 11 + 5), t = .15 + .85 * (1 - Math.sqrt(1 - z(1) * .98)), a = z(2) * 6.283, l = (1 - t) * hoehe * .28 * Math.sqrt(.15 + .85 * z(3)), o = [Math.cos(a) * l, Math.sin(a) * l, t * hoehe], g = .55 + .35 * z(4), n = [Math.cos(a) * .7, Math.sin(a) * .7, .71], u = [-Math.sin(a), Math.cos(a), 0], v = [-Math.cos(a) * .71, -Math.sin(a) * .71, .70], b = E.length; for (const [x, y] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) E.push([...o.map((p, j) => p + (u[j] * x + v[j] * y) * g), 10.5 + x / 2, 10.5 + y / 2, ...n, .13, .27, .08, .7]); I.push(b, b + 1, b + 2, b, b + 2, b + 3); }
	return [[E, I], [R, J]];
}
export function orte(L, hoehe = () => 0) { const f = new Float32Array(L.length * 12); L.forEach(([x, y, s, z], k) => { const a = zufall(k * 5 + 1) * 3.14159; f.set([x, y, z ?? hoehe(x, y), s, 0, 0, Math.sin(a), Math.cos(a), 1, 1, 1, 1], k * 12); }); return f; }
export function garten(hoehe) {
	const G = []; for (let k = 0; k < 9000; ++k) { const x = (zufall(k * 3 + 1) - .5) * 60, y = (zufall(k * 3 + 2) - .5) * 60; if (Math.hypot(x, y) > 4) G.push([x, y, .8 + .5 * zufall(k * 3)]); }
	const B = [[-9, 9, 1], [12, 10, .8], [40, 26, 1.1], [44, -20, 1], [-30, 40, .9]]; for (let k = 0; k < 220; ++k) { const x = (zufall(k * 2 + 900) - .2) * 420 + 60, y = (zufall(k * 2 + 901) - .5) * 420; if (Math.hypot(x, y) > 75) B.push([x, y, .8 + .5 * zufall(k), 12]); }
	const [laub, rinde] = baum(), g = orte(G, hoehe), b = orte(B, hoehe), h = orte([[0, 8, 1, 300], [9, -6, 1, 300]]), stein = [[], []]; rohr(...stein, [0, 0, -.2], [0, 0, .3], .5, .3, 7, [.3, .3, .3]);
	return [netz('laerche1', 16, ...laub, b), netz('laerche1', 18, ...rinde, b), netz('gras', 17, ...busch(), g), netz('fels1', 4, ...stein, orte([[-4, 5, 1], [6, 4, .7], [9, -3, 1.2]], hoehe)), netz('himmel.baum1', 16, ...laub, h), netz('himmel.baum1', 18, ...rinde, h)];
}
// Erfundenes Land fuer Pruefungen ohne Kern (probe.html?land=1), Schnittstelle wie quelle.land: Arten «wald.tanne<n>» mit drei verschieden hohen Gestalten, «wald.busch» (klein, nur nah),
// «wald.gras», «wald.fels» (weit sichtbar), «wald.pilz» (nur nah). zahl.sorte zaehlt, wie oft ein Netz geholt wurde
export function land(hoehe = () => 0) {
	const roh = (id, mat, [E, I]) => { const m = netz(id, mat, E, I, new Float32Array(0)); return { name: id, mat, v: m.v, nv: m.nv, i: m.i, ni: m.ni }; }, zahl = { sorte: 0 }, stein = (r, h) => { const s = [[], []]; rohr(...s, [0, 0, -.2], [0, 0, h], r, r * .6, 7, [.3, .3, .3]); return s; };
	const flur = (x, y) => 40 + 4 * Math.sin(x / 50) * Math.cos(y / 60), streu = (x0, y0, k, n, s) => orte(Array.from({ length: n }, (_, j) => [x0 + k * zufall(j * 7 + s * 131 + x0), y0 + k * zufall(j * 11 + s * 71 + y0), .8 + .4 * zufall(j + s)]), flur); // Boden und Bewuchs fuer den Teil «land»
	return { zahl, hoehe, flur, orte: L => orte(L, hoehe),
		kachel(ix, iy, stufe) { const n = [32, 16, 8][stufe], E = [], I = []; for (let j = 0; j <= n; ++j) for (let i = 0; i <= n; ++i) { const x = ix * 160 - 1280 + i / n * 160, y = iy * 160 - 1280 + j / n * 160; E.push([x, y, flur(x, y), x, y, 0, 0, 1, 0, 0, 0, 1]); } for (let j = 0; j < n; ++j) for (let i = 0; i < n; ++i) { const a = j * (n + 1) + i; I.push(a, a + 1, a + n + 2, a, a + n + 2, a + n + 1); } const m = netz(`land.${ix}.${iy}`, 0, E, I, new Float32Array(0)); return [m]; },
		pflanzen(ix, iy) { const x = ix * 160 - 1280, y = iy * 160 - 1280, a = (ix + iy) % 4; return new Map([[`wald.tanne${a}#0`, streu(x, y, 160, 14, 1)], [`wald.tanne${a}#1`, streu(x, y, 160, 14, 2)], ['wald.busch#0', streu(x, y, 160, 30, 3)], ['wald.fels#0', streu(x, y, 160, 8, 4)], ['wald.pilz#0', streu(x, y, 160, 12, 5)]]); },
		rasen: (cx, cy) => new Map([['wald.gras#0', streu(cx * 40 - 1280, cy * 40 - 1280, 40, 220, 6)]]),
		mass: art => (/tanne/.test(art) ? { r: 4, h: 14, schicht: 0, weit: 600, gestalten: 3 } : /busch/.test(art) ? { r: 1, h: 1.2, schicht: 1, weit: 140, gestalten: 1 } : /fels/.test(art) ? { r: .8, h: .9, schicht: 2, weit: 400, gestalten: 1 } : /pilz/.test(art) ? { r: .1, h: .2, schicht: 4, weit: 60, gestalten: 1 } : { r: .3, h: .5, schicht: 5, weit: 80, gestalten: 1 }),
		sorte(id) { ++zahl.sorte; const [art, g] = id.split('#'); if (/tanne/.test(art)) { const [laub, rinde] = baum(9 + 4 * +g + +(art.match(/\d+/)?.[0] ?? 0) % 5, 160); return [roh(id, 16, laub), roh(id, 18, rinde)]; } if (/busch/.test(art)) { const [laub, rinde] = baum(.6, 24); return [roh(id, 16, laub), roh(id, 18, rinde)]; }
			return /fels/.test(art) ? [roh(id, 4, stein(.8, .9))] : /pilz/.test(art) ? [roh(id, 4, stein(.1, .2))] : [roh(id, 17, busch())]; } };
}
