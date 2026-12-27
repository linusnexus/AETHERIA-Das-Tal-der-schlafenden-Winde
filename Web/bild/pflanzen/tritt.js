// Trittfeld: 64 x 64 m um die Kamera, je 25 cm eine gedaempfte Feder. Koerper druecken das Gras weg, niedergedrueckte Halme richten sich erst traege, dann federnd wieder auf.
// Bild: xy Auslenkung (1 = liegt flach), z Geschwindigkeit laengs der Auslenkung, w Hoehe des Koerpers, der hier zuletzt war. Die Reihe laeuft um (REPEAT), das Fenster wandert mit.
const KANTE = 64, ZELLEN = 256, KOERPER = 12;
const FELD = `
uniform sampler2D uAlt; uniform vec4 uFenster; uniform vec4 uLeib[${KOERPER}]; uniform vec4 uLauf[${KOERPER}]; uniform float uSchritt; // Fenster: neue Mitte, alte Mitte; Leib: Ort + Halbmesser; Lauf: Geschwindigkeit xy, Hoehe des Fusses
in vec2 dummy_;
void main() {
	vec2 p = uFenster.xy + (fract(q - uFenster.xy / ${KANTE}.0 + 0.5) - 0.5) * ${KANTE}.0; vec4 s = texelFetch(uAlt, ivec2(gl_FragCoord.xy), 0); vec2 e = abs(p - uFenster.zw); if (max(e.x, e.y) > ${KANTE / 2}.0) s = vec4(0.0, 0.0, 0.0, -9999.0);
	float a = length(s.xy); vec2 r = a > 1e-4 ? s.xy / a : vec2(1.0, 0.0); float v = s.z, zug = 26.0 * a * (1.0 - 0.975 * smoothstep(0.18, 0.62, a)); // stark geknickt: traege
	v += (-zug - 2.6 * v) * uSchritt; a += v * uSchritt; if (abs(a) < 0.004 && abs(v) < 0.02) { a = 0.0; v = 0.0; } vec2 o = r * a; if (a < 0.0) v = -v;
	for (int i = 0; i < ${KOERPER}; i++) { vec4 b = uLeib[i]; if (b.w <= 0.0) continue; vec2 d = p - b.xy; float R = b.w, l = length(d); if (l > R) continue; float druck = 1.0 - smoothstep(0.62 * R, R, l); vec2 w = d / max(l, 0.05) + uLauf[i].xy * 0.22; w /= max(length(w), 0.2); if (druck > dot(o, w) * 0.9) { o = mix(o, w * druck, 1.0 - exp(-uSchritt * 24.0)); v = 0.0; s.w = uLauf[i].z; } }
	oFeld = vec4(clamp(o, vec2(-1.1), vec2(1.1)), clamp(v, -20.0, 20.0), s.w);
}`;
export function trittfeld(B) {
	const { THREE, renderer, u } = B, bild = () => { const t = B.bild(ZELLEN, ZELLEN, { filter: THREE.LinearFilter }); t.texture.wrapS = t.texture.wrapT = THREE.RepeatWrapping; return t; }; let a = bild(), b = bild(), neu = true; const vor = new Map(), mitte = new THREE.Vector2();
	const eigen = { uAlt: { value: null }, uFenster: { value: new THREE.Vector4() }, uLeib: { value: Array.from({ length: KOERPER }, () => new THREE.Vector4()) }, uLauf: { value: Array.from({ length: KOERPER }, () => new THREE.Vector4()) }, uSchritt: { value: 0 } };
	const stoff = B.stoff({ name: 'trittfeld', mischung: 'voll', farbe: FELD.replace('in vec2 dummy_;', '').replace('oFeld', 'o_').replace(/\bo\b/g, 'aus').replace('o_', 'o'), uniforms: eigen });
	const wisch = () => { const c = new THREE.Color(); renderer.getClearColor(c); const al = renderer.getClearAlpha(); renderer.setClearColor(0, 0); for (const t of [a, b]) { renderer.setRenderTarget(t); renderer.clear(true, false, false); } renderer.setClearColor(c, al); };
	return {
		stoff,
		bild(F) {
			const A = F.kamera.position, x = Math.round(A.x / 4) * 4, y = Math.round(A.y / 4) * 4, l = F.liste('body'), dt = Math.min(.05, Math.max(0, F.dt)); if (F.sprung || neu) { wisch(); vor.clear(); neu = false; mitte.set(x, y); }
			const L = []; if (l.n && l.feld.mid) { const m = l.feld.mid[0] >> 2, r = l.feld.radius[0] >> 2, k = l.feld.key?.[0] >> 2; for (let i = 0; i < l.n; ++i) { const o = i * l.stride >> 2; L.push([l.u32[o + k] || i + 1, l.f32[o + m], l.f32[o + m + 1], l.f32[o + m + 2] - Math.min(l.f32[o + r], 1.1), Math.min(l.f32[o + r] * .85, 5)]); } } else if (F.kopf.body[2] > -900) L.push([0, ...F.kopf.body, .85]);
			L.sort((p, q) => Math.hypot(p[1] - A.x, p[2] - A.y) - Math.hypot(q[1] - A.x, q[2] - A.y)); const jetzt = new Map();
			for (let i = 0; i < KOERPER; ++i) { const e = L[i], v = eigen.uLeib.value[i], g = eigen.uLauf.value[i]; if (!e) { v.set(0, 0, 0, 0); continue; } const w = vor.get(e[0]), d = w && dt > 0 ? [(e[1] - w[0]) / dt, (e[2] - w[1]) / dt] : [0, 0], s = Math.min(1, 9 / Math.max(1e-3, Math.hypot(...d))); v.set(e[1], e[2], e[3], e[4]); g.set(d[0] * s, d[1] * s, e[3], 0); jetzt.set(e[0], [e[1], e[2]]); } vor.clear(); for (const [k, v] of jetzt) vor.set(k, v);
			if (dt > 0) { eigen.uFenster.value.set(x, y, mitte.x, mitte.y); mitte.set(x, y); eigen.uSchritt.value = dt; eigen.uAlt.value = a.texture; stoff.uniformsNeedUpdate = true; B.quad(stoff, b); [a, b] = [b, a]; }
			u.uTritt.value = a.texture; u.uTrittK.value.set(mitte.x, mitte.y, KANTE / 2, 1 / KANTE);
		},
		frei() { a.dispose(); b.dispose(); stoff.dispose(); },
	};
}
