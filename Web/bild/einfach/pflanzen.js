// Grundfassung Pflanzen: Instanznetze aus quelle.welt in Kacheln, geteilte Ecken, je Kachel ein Aufruf; Reichweiten wie bisher
export default function pflanzen(B) {
	const { THREE, gl, netze: N } = B, sorten = [], szenen = {}, sz = n => (szenen[n] ??= N.szene());
	function baue(m) {
		const weit = m.mat === 17 ? 75 : m.mat === 18 ? 240 : 460, K = m.mat === 17 ? 16 : 48, V = N.puffer(m.v), I = N.indexpuffer(m.i), f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7); let R = 0; for (let j = 0; j < f.length; j += 7) R = Math.max(R, Math.hypot(f[j], f[j + 1], f[j + 2]));
		const nach = new Map(); for (let i = 0; i < m.n; i++) { const k = `${Math.floor(m.inst[i * 12] / K)},${Math.floor(m.inst[i * 12 + 1] / K)},${Math.floor(m.inst[i * 12 + 2] / 200)}`; if (!nach.has(k)) nach.set(k, []); nach.get(k).push(i); }
		const D = new Float32Array(m.n * 12), S = { mat: m.mat, name: m.name, weit, welt: m.name.startsWith('himmel') ? 1 : m.name.startsWith('tiefe') ? 2 : 0, V, I, kacheln: [] }; let ab = 0; for (const z of nach.values()) for (const i of z) D.set(m.inst.subarray(i * 12, i * 12 + 12), ab++ * 12); const L = N.puffer(D); ab = 0; S.L = L;
		for (const z of nach.values()) { const n = z.length, g = new THREE.InstancedBufferGeometry(); N.ecken28(g, V, m.nv); N.index(g, I, m.ni); const l = N.sicht(L, gl.FLOAT, 48, n, 1); ['i0', 'i1', 'i2'].forEach((q, k) => g.setAttribute(q, N.feld(l, 4, ab * 48 + k * 16))); g.instanceCount = n; const lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; let s = 0; for (let i = ab; i < ab + n; i++) { for (let e = 0; e < 3; e++) { lo[e] = Math.min(lo[e], D[i * 12 + e]); hi[e] = Math.max(hi[e], D[i * 12 + e]); } s = Math.max(s, D[i * 12 + 3]); } ab += n; S.kacheln.push({ g, x: (lo[0] + hi[0]) / 2, y: (lo[1] + hi[1]) / 2, z: (lo[2] + hi[2]) / 2, r: Math.hypot(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) / 2 + R * s, o: {} }); }
		sorten.push(S);
	}
	function zeichne(zweck, P, opt, weit) {
		const s = sz(zweck), z = B.u.uAuge.value.z, a = B.u.uAuge.value; s.children.length = 0; for (const S of sorten) { if (S.welt === 1 ? z < -60 : S.welt === 2 ? z > 46 : z < -150) continue; const m = B.weltstoff(S.mat, { instanz: true, ...opt }); for (const k of S.kacheln) { if (Math.hypot(k.x - a.x, k.y - a.y, k.z - a.z) - k.r > Math.min(S.weit, weit) || !P.sicht.xyz(k.x, k.y, k.z, k.r)) continue; const o = k.o[zweck] ??= N.netz(k.g, m); o.material = m; s.children.push(o); } } if (s.children.length) B.zeichne(s, P.kamera);
	}
	return {
		name: 'pflanzen', sorten,
		async laden(melde) { for (const m of B.quelle.welt) if (m.inst) baue(m); const l = []; for (const m of new Set(sorten.map(s => s.mat))) l.push(B.weltstoff(m, { instanz: true }), B.weltstoff(m, { instanz: true, art: 'schatten' })); await B.uebersetze(l, melde); },
		schatten(P) { if (P.ruhend !== false) zeichne('s' + P.kaskade, P, { art: 'schatten' }, 1e9); }, fest(P) { zeichne('fest', P, {}, 1e9); },
		frei() { for (const S of sorten) { N.loesche(S.V); N.loesche(S.I); N.loesche(S.L); for (const k of S.kacheln) k.g.dispose(); } },
	};
}
