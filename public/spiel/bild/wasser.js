// Wasser: Baeche, Seen, Meer (15), Wasserfaelle (100), Wolkenmeer und Wolkendecke (25), Ringe um Figuren, Bild unter Wasser. Gezeichnet werden die Netze von welt und fluss, hier entstehen die Stoffe dafuer.
// Verwandte ueber die Farbe der Ecke: b > 1 waehlt Glut, Eis oder Salz (ART), siehe glsl/wasser.glsl
const FELD = 24, RINGE = { voll: 384, hoch: 256, mittel: 192, leicht: 0 }, SUCHE = { voll: 22, hoch: 18, mittel: 14, leicht: 0 };
export const ART = { glut: 1.25, eis: 1.4, salz: 1.55 };
const ECKEN = `#include <ecke>
out vec3 vOrt; out vec3 vNorm; out vec2 vUV; out vec4 vFarbe; void main() { vec3 p, n; vec2 t; vec4 c; ecke(p, n, t, c); vOrt = p; vNorm = n; vUV = t; vFarbe = c; gl_Position = clip(p); }`;

export default function wasser(B) {
	const { THREE, renderer } = B, u = B.u, wert = v => ({ value: v }), stufe = B.guete.stufe ?? 'voll', N = RINGE[stufe] ?? 256, n = SUCHE[stufe] ?? 18;
	Object.assign(u, { uRinge: wert(null), uRingK: wert(new THREE.Vector4(0, 0, 1 / FELD, 0)), uMeer: wert(new THREE.Vector4(9, .8, .8, .6)) });
	const farbe = opt => opt.art && opt.art !== 'farbe', eigen = opt => ({ ecken: ECKEN, seite: 'beide', bausteine: opt.ecke ? { ecke: opt.ecke } : undefined, defines: { SUCHE: n, ...opt.defines } });
	B.weltstoffe.set(15, opt => (farbe(opt) ? undefined : B.stoff({ name: 'wasser', mischung: 'schein', tiefe: 'schreiben', ...eigen(opt), farbe: '#include <wasserbild>' })));
	B.weltstoffe.set(100, opt => (farbe(opt) ? undefined : B.stoff({ name: 'wasserfall', mischung: 'schein', ...eigen(opt), farbe: '#include <fallbild>' })));

	B.weltstoffe.set(25, opt => (farbe(opt) ? undefined : B.stoff({ name: 'wolkenmeer', mischung: 'fest', ...eigen(opt), defines: { GANG: { voll: 14, hoch: 12, mittel: 9, leicht: 6 }[stufe] ?? 12, ...opt.defines }, uniforms: B.teile.himmel?.toene ?? {}, farbe: '#include <wolkenmeer>' })));

	let a, b, mRing, mUnter, mitte = [0, 0], rest = 0, wo = new Map(), taucht = 0; const quell = Array.from({ length: 8 }, () => new THREE.Vector4(0, 0, 0, 1)), quellK = Array.from({ length: 8 }, () => new THREE.Vector4());
	function schritt(sx, sy) { const x = mRing.uniforms; x.uAlt.value = a.texture; x.uSchub.value.set(sx, sy, .988, 1 / N); B.quad(mRing, b); [a, b] = [b, a]; u.uRinge.value = a.texture; }
	function koerper(F) { // wer im Wasser stehen koennte: Koerper des Bildes, sonst die Figur aus dem Kopf
		const l = F.liste('body'), o = []; if (l.n && l.feld.mid) for (let i = 0; i < l.n; i++) { const m = (i * l.stride + l.feld.mid[0]) >> 2, k = (i * l.stride + l.feld.key[0]) >> 2, r = l.f32[(i * l.stride + l.feld.radius[0]) >> 2]; o.push({ key: l.u32[k], x: l.f32[m], y: l.f32[m + 1], z: l.f32[m + 2] - r * .45, r }); }
		const k = F.kopf.body; if (!o.length && k && k[2] > -900) o.push({ key: -1, x: k[0], y: k[1], z: k[2], r: 1 }); return o;
	}
	function ringe(F) {
		const l = koerper(F), e = F.kopf.eye, m = l.length ? l.reduce((p, c) => (Math.hypot(c.x - e[0], c.y - e[1]) < Math.hypot(p.x - e[0], p.y - e[1]) ? c : p)) : null; u.uRingK.value.w = m ? 1 : 0; if (!m) return;
		const px = FELD / N, mx = Math.round(m.x / px) * px, my = Math.round(m.y / px) * px, weit = Math.hypot(mx - mitte[0], my - mitte[1]) > FELD * .4 || F.sprung; let sx = (mx - mitte[0]) / FELD, sy = (my - mitte[1]) / FELD; if (weit) { sx = sy = 0; for (const t of [a, b]) { renderer.setRenderTarget(t); renderer.setClearColor(0, 0); renderer.clear(true, false, false); } wo.clear(); } mitte = [mx, my];
		const nah = l.filter(c => Math.hypot(c.x - mx, c.y - my) < FELD * .46).sort((p, q) => Math.hypot(p.x - mx, p.y - my) - Math.hypot(q.x - mx, q.y - my)).slice(0, 8), neu = new Map(), dt = Math.max(1e-3, F.dt || 1 / 60);
		for (let i = 0; i < 8; i++) { const c = nah[i]; quellK[i].set(0, 0, 0, 0); if (!c) continue; const v = wo.get(c.key), tempo = v ? Math.min(6, Math.hypot(c.x - v[0], c.y - v[1]) / dt) : 0; neu.set(c.key, [c.x, c.y]); quell[i].set((c.x - mx) / FELD + .5, (c.y - my) / FELD + .5, c.z, Math.min(1.6, .24 + c.r * .10) / FELD); quellK[i].set(-(.0016 * Math.sin(F.zeit * 3.1 + i) + .0065 * tempo), Math.min(1, tempo * .16), 0, 0); } wo = neu;
		rest += weit ? .9 : Math.min(.05, F.dt || 0); let z = 0; while (rest >= 1 / 60 && z < (weit ? 54 : 3)) { schritt(z ? 0 : sx, z ? 0 : sy); if (weit) for (let i = 0; i < 8; i++) quellK[i].x = nah[i] ? -.010 * Math.sin(z * .23 + i) : 0; rest -= 1 / 60; z++; } if (!z && (sx || sy)) schritt(sx, sy); if (rest > .1) rest = 0; u.uRingK.value.set(mx, my, 1 / FELD, 1);
	}
	// Gischt: Fuss jedes Wasserfalls aus den Netzen lesen (Stoff 100), dort steigen Ballen auf. Kacheln aus Dateien melden ihre Faelle mit gischt([[x, y, z, breite], ...])
	let vorarbeit = null, mGischt, gischtNetz, gischtSzene, fuesse = [];
	function fussVon(m) { const f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7), aus = []; let tief = 1e9; for (let i = 2; i < f.length; i += 7) tief = Math.min(tief, f[i]); const unten = []; for (let i = 0; i < f.length; i += 7) if (f[i + 2] < tief + .6) unten.push([f[i], f[i + 1]]);
		while (unten.length) { const [x, y] = unten[0], nah = [], fern = []; for (const p of unten) (Math.hypot(p[0] - x, p[1] - y) < 9 ? nah : fern).push(p); const a = nah.reduce((s, p) => [s[0] + p[0] / nah.length, s[1] + p[1] / nah.length], [0, 0]), b = Math.max(...nah.map(p => Math.hypot(p[0] - a[0], p[1] - a[1]))) * 2; if (b > .8) aus.push([a[0], a[1], tief, Math.min(9, Math.max(2, b))]); unten.length = 0; unten.push(...fern); } return aus; }
	let sofort = 0, jeFuss = 0;                                                    // spaet: Fuesse des Himmelsstroms, den es erst gibt, wenn der Himmel offen ist
	function gischt(liste, spaet = []) {
		sofort = liste.length; liste = [...liste, ...spaet]; fuesse = liste; const je = { voll: 14, hoch: 11, mittel: 8, leicht: 5 }[stufe] ?? 10, n = liste.length * je; jeFuss = je; gischtNetz?.geometry.dispose(); gischtNetz = null; if (!n) return; const g = new THREE.InstancedBufferGeometry(), o = new Float32Array(n * 4), a = new Float32Array(n * 4);
		for (let i = 0; i < n; i++) { const f = liste[Math.floor(i / je)], s = Math.sin((i + 1) * 12.9898) * 43758.5453; o.set(f, i * 4); a.set([(i % je) / je, s - Math.floor(s), 0, 0], i * 4); }
		g.setAttribute('ecke', new THREE.BufferAttribute(new Float32Array([-1, -1, 1, -1, 1, 1, -1, 1]), 2)); g.setIndex([0, 1, 2, 0, 2, 3]); g.setAttribute('iOrt', new THREE.InstancedBufferAttribute(o, 4)); g.setAttribute('iArt', new THREE.InstancedBufferAttribute(a, 4)); g.instanceCount = n; gischtNetz = B.netze.netz(g, mGischt); gischtSzene = B.netze.szene(gischtNetz);
	}
	return {
		name: 'wasser', gischt, get fuesse() { return fuesse; }, bausteine: ['wasser', 'wasserbild', 'fallbild', 'wolkenmeer', 'wellenringe', 'tauchen', 'gischt'], get ringbild() { return a?.texture; },
		frueh: () => vorarbeit ??= (async () => { // was die Welt nicht braucht
			mUnter = B.stoff({ name: 'unter wasser', mischung: 'zusatz', voll: true, uniforms: { uTauch: wert(new THREE.Vector4()) }, farbe: '#include <tauchen>' });
			if (N) { const z = () => B.bild(N, N); a = z(); b = z(); mRing = B.stoff({ name: 'wellenringe', mischung: 'voll', uniforms: { uAlt: wert(null), uSchub: wert(new THREE.Vector4()), uQuell: wert(quell), uQuellK: wert(quellK) }, farbe: '#include <wellenringe>' }); }
			mGischt = B.stoff({ name: 'gischt', mischung: 'schein', seite: 'beide', ecken: '#include <gischt>', farbe: '#include <gischt>' }); await B.uebersetze([mGischt, mUnter, ...(mRing ? [mRing] : [])]);
		})(),
		async laden(melde) {
			await this.frueh(); const f = (B.quelle.welt ?? []).filter(m => m.mat === 100 && !m.inst); gischt(f.filter(m => !m.name?.startsWith('himmel.')).flatMap(fussVon), f.filter(m => m.name === 'himmel.strom').flatMap(fussVon));   // die Faelle der Inseln verwehen in der Luft
			melde?.(1);
		},
		vorab(F) { const k = F.kopf, w = k.wind[0] * (k.toneWind?.[0] ?? 1); u.uMeer.value.y = .55 + .5 * w + .8 * (k.over?.[0] ?? 0); taucht = k.under[0]; },
		bild(F) { if (N) ringe(F); },
		effekte(P) { if (gischtNetz && P.kopf.abyss[0] < .5) { const k = (u.uWelt.value.w > 1 ? fuesse.length : sofort) * jeFuss; gischtNetz.geometry.instanceCount = k; if (k) B.zeichne(gischtSzene, P.kamera); } if (taucht > .02) { mUnter.uniforms.uTauch.value.set(u.uAuge.value.z + 1.2, taucht, 0, 0); B.quad(mUnter); } },
		frei() { for (const t of [a, b]) t?.dispose(); gischtNetz?.geometry.dispose(); for (const m of [mRing, mUnter, mGischt]) m?.dispose(); },
	};
}
