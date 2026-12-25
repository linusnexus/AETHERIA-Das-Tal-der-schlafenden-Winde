// Grundfassung Schatten: nahe Karte jedes Bild, ferne Karte alle paar Bilder, beide auf Texel gerastet
export default function schatten(B) {
	const { THREE, u } = B, V = () => new THREE.Vector3(), feld = []; Object.assign(u, { uSchattenNah: { value: null }, uSchattenFern: { value: null }, uSchattenM0: { value: new THREE.Matrix4() }, uSchattenM1: { value: new THREE.Matrix4() }, uSchattenK: { value: new THREE.Vector4(0, 0, 0, 0) } });
	const halb = new THREE.Matrix4().set(.5, 0, 0, .5, 0, .5, 0, .5, 0, 0, .5, .5, 0, 0, 0, 1), x = V(), y = V(), z = V(), m = V(), p = V();
	const kam = () => { const k = new THREE.OrthographicCamera(); k.matrixAutoUpdate = k.matrixWorldAutoUpdate = false; return k; };
	function richte(f, mitte, h, n) { // Lichtkasten um die Mitte, im Lichtraum auf Texel gerastet
		z.copy(u.uLicht.value); x.set(-z.y, z.x, 0).normalize(); y.crossVectors(z, x); const t = 2 * h / n; m.fromArray(mitte); const a = Math.round(m.dot(x) / t) * t, b = Math.round(m.dot(y) / t) * t, c = m.dot(z), w = h * 2 + 220; p.set(0, 0, 0).addScaledVector(x, a).addScaledVector(y, b).addScaledVector(z, c + w); f.k.matrixWorld.set(x.x, y.x, z.x, p.x, x.y, y.y, z.y, p.y, x.z, y.z, z.z, p.z, 0, 0, 0, 1); f.k.matrixWorldInverse.copy(f.k.matrixWorld).invert(); f.k.projectionMatrix.makeOrthographic(-h, h, h, -h, 1, h * 4 + 500); f.k.position.copy(p); f.vp.multiplyMatrices(f.k.projectionMatrix, f.k.matrixWorldInverse); f.sicht = B.sichtAus(f.vp); f.m.value.multiplyMatrices(halb, f.vp);
	}
	return {
		name: 'schatten',
		async laden() { const n = B.guete.schatten; for (const [k, ziel, mat] of [[0, u.uSchattenNah, u.uSchattenM0], [1, u.uSchattenFern, u.uSchattenM1]]) { const t = B.tiefenbild(n, n); ziel.value = t.tiefe; feld.push({ nr: k, t, n, k: kam(), vp: new THREE.Matrix4(), m: mat }); } u.uSchattenK.value.set(1 / n, 1 / n, 1, 0); },
		karten(F, werfer) {
			const e = F.kopf.eye, v = u.uVorn.value, d = B.quelle.schattenNah ?? 26; const los = (f, mitte, h) => { richte(f, mitte, h, f.n); B.renderer.setRenderTarget(f.t.rt); B.renderer.clear(false, true, false); werfer({ kamera: f.k, art: 'schatten', kaskade: f.nr, sicht: f.sicht, texel: 2 * h / f.n, ruhend: undefined }); };
			los(feld[0], [e[0] + v.x * d, e[1] + v.y * d, e[2] + v.z * d], B.quelle.schattenHalb || 34); if (F.sprung || F.nr % 6 === 0) los(feld[1], [e[0] + v.x * 130, e[1] + v.y * 130, u.uWelt.value.x > .5 ? 290 : u.uWelt.value.y > .5 ? -380 : 40], 260);
		},
		frei() { for (const f of feld) f.t.frei(); },
	};
}
