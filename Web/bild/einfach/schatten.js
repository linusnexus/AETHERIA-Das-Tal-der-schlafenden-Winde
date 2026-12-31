// Grundfassung Schatten: nahe Karte jedes Bild, ferne Karte alle paar Bilder, beide auf Texel gerastet
const GLSL = `
uniform sampler2DShadow uSchattenNah, uSchattenFern; uniform mat4 uSchattenM0, uSchattenM1; uniform vec4 uSchattenK; // K: Texel nah, Texel fern, an, frei
float schattenProben(sampler2DShadow t, vec3 q, float r) { float s = 0.0, a = raster(gl_FragCoord.xy) * 6.2831853; for (int i = 0; i < 6; i++) { float k = sqrt((float(i) + 0.5) / 6.0) * r, b = a + float(i) * 2.4; s += textureGrad(t, q + vec3(cos(b) * k, sin(b) * k, 0.0), vec2(0.0), vec2(0.0)); } return s / 6.0; }
float schatten(vec3 ort, vec3 n) {
	if (uSchattenK.z < 0.5) return 1.0;
	vec4 a = uSchattenM0 * vec4(ort + n * 0.035, 1.0); if (all(greaterThan(a.xy, vec2(0.02))) && all(lessThan(a.xy, vec2(0.98)))) return schattenProben(uSchattenNah, vec3(a.xy, a.z - 0.0006), 2.2 * uSchattenK.x);
	a = uSchattenM1 * vec4(ort + n * 0.3, 1.0); if (any(lessThan(a.xy, vec2(0.0))) || any(greaterThan(a.xy, vec2(1.0)))) return 1.0; return schattenProben(uSchattenFern, vec3(a.xy, a.z - 0.0012), 1.8 * uSchattenK.y);
}
vec3 schattenlicht(vec3 ort, vec3 n) { return vec3(schatten(ort, n)); }
float schattenNah(vec3 ort) { return 1.; }
float lampenSchatten(vec3 lampe, vec3 ort, vec3 n) { return 1.; }
`; // glsl/schatten.glsl gehoert zu schatten.js, darum bringt die Grundfassung ihre Abfrage selbst mit
export default function schatten(B) {
	B.baustein('schatten', GLSL);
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
