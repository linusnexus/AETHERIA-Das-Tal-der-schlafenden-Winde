// Grundfassung Pflanzen: Instanznetze aus quelle.welt, in Kacheln gesiebt, sichtbare Kacheln je Bild in einen Lagenpuffer gesammelt: ein Aufruf je Sorte und Durchgang. Reichweiten wie bisher
export default function pflanzen(B) {
	const { THREE, gl, netze: N } = B, sorten = [], szenen = {}, sz = n => (szenen[n] ??= N.szene()); let scratch = new Float32Array(12 * 4096);
	function baue(m) {
		const halm = m.mat === 17 || (m.mat === 22 && /gras|farn/.test(m.name)), weit = m.mat === 17 ? 75 : m.mat === 18 ? 240 : 460, K = halm ? 16 : 48, f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7); let R = 0; for (let j = 0; j < f.length; j += 7) R = Math.max(R, Math.hypot(f[j], f[j + 1], f[j + 2]));
		const nach = new Map(); for (let i = 0; i < m.n; i++) { const k = `${Math.floor(m.inst[i * 12] / K)},${Math.floor(m.inst[i * 12 + 1] / K)},${Math.floor(m.inst[i * 12 + 2] / 200)}`; if (!nach.has(k)) nach.set(k, []); nach.get(k).push(i); }
		const D = new Float32Array(m.n * 12), S = { mat: m.mat, name: m.name, halm, weit, welt: m.name.startsWith('himmel') ? 1 : m.name.startsWith('tiefe') ? 2 : 0, V: N.puffer(m.v), I: N.indexpuffer(m.i), nv: m.nv, ni: m.ni, D, kacheln: [], ziele: {} }; let ab = 0;
		for (const z of nach.values()) { const lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9], a = ab; let s = 0; for (const i of z) { D.set(m.inst.subarray(i * 12, i * 12 + 12), ab * 12); for (let e = 0; e < 3; e++) { const x = D[ab * 12 + e]; if (x < lo[e]) lo[e] = x; if (x > hi[e]) hi[e] = x; } s = Math.max(s, D[ab * 12 + 3]); ab++; } S.kacheln.push({ ab: a, n: z.length, x: (lo[0] + hi[0]) / 2, y: (lo[1] + hi[1]) / 2, z: (lo[2] + hi[2]) / 2, r: Math.hypot(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) / 2 + R * s }); }
		sorten.push(S);
	}
	function ziel(S, zweck, stoff, n) { // Lagenpuffer waechst bei Bedarf
		let Z = S.ziele[zweck]; if (Z && Z.platz >= n) return Z; if (Z) { N.loesche(Z.L); N.frei(Z.o.geometry); } const platz = Math.max(16, Math.ceil(n * 1.5)), L = N.puffer(platz * 48, true), g = N.index(N.ecken28(new THREE.InstancedBufferGeometry(), S.V, S.nv), S.I, S.ni), l = N.sicht(L, gl.FLOAT, 48, platz, 1); ['i0', 'i1', 'i2'].forEach((q, k) => g.setAttribute(q, N.feld(l, 4, k * 16)));
		return (S.ziele[zweck] = { platz, L, o: N.netz(g, stoff), marke: -1, n: 0 });
	}
	function zeichne(zweck, P, opt, weit, halme = true) {
		const s = sz(zweck), a = B.u.uAuge.value, z = a.z; s.children.length = 0;
		for (const S of sorten) {
			if ((S.halm && !halme) || (S.welt === 1 ? z < -60 : S.welt === 2 ? z > 46 : z < -150)) continue; let n = 0, marke = 7; const w = Math.min(S.weit, weit), da = [];
			for (let j = 0; j < S.kacheln.length; j++) { const k = S.kacheln[j]; if (Math.hypot(k.x - a.x, k.y - a.y, k.z - a.z) - k.r > w || !P.sicht.xyz(k.x, k.y, k.z, k.r)) continue; da.push(k); n += k.n; marke = (Math.imul(marke, 31) + j) | 0; } if (!n) continue;
			const m = B.weltstoff(S.mat, { instanz: true, ...opt }), Z = ziel(S, zweck, m, n); if (Z.marke !== marke || Z.n !== n) { if (scratch.length < n * 12) scratch = new Float32Array(n * 18); let ab = 0; for (const k of da) { scratch.set(S.D.subarray(k.ab * 12, (k.ab + k.n) * 12), ab); ab += k.n * 12; } gl.bindBuffer(gl.COPY_WRITE_BUFFER, Z.L); gl.bufferData(gl.COPY_WRITE_BUFFER, Z.platz * 48, gl.DYNAMIC_DRAW); gl.bufferSubData(gl.COPY_WRITE_BUFFER, 0, scratch, 0, ab); Z.marke = marke; Z.n = n; }
			Z.o.geometry.instanceCount = n; Z.o.material = m; s.children.push(Z.o);
		}
		if (s.children.length) B.zeichne(s, P.kamera);
	}
	return {
		name: 'pflanzen', sorten,
		async laden(melde) { for (const m of B.quelle.welt) if (m.inst) baue(m); const l = []; for (const m of new Set(sorten.map(s => s.mat))) l.push(B.weltstoff(m, { instanz: true }), B.weltstoff(m, { instanz: true, art: 'schatten' })); await B.uebersetze(l, melde); },
		schatten(P) { if (P.ruhend !== false) zeichne('s' + P.kaskade, P, { art: 'schatten' }, 1e9, P.kaskade < 1); }, fest(P) { zeichne('fest', P, {}, 1e9); },
		frei() { for (const S of sorten) { N.loesche(S.V); N.loesche(S.I); for (const Z of Object.values(S.ziele)) { N.loesche(Z.L); N.frei(Z.o.geometry); } } },
	};
}
