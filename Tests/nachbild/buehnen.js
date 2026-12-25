// Kleine Buehnen fuer die Pruefbank: feine Zweige und Seile gegen den Himmel, Leuchtendes auf hellem und dunklem Grund, Ecken und Kontakt, schnelle Klinge, Tiefe, Druckwelle.
// Ein Teil fuer kette.js (Platz «koerper»). quelle.buehne waehlt, quelle.stand ist der Zustand des Bildes
export const ELEMENTE = { Licht: [1, .85, .45], Glut: [1, .36, .05], Frost: [.42, .86, 1], Sturm: [.36, .22, 1], Dorn: [.35, .85, .18], Flut: [.05, .45, .85] };
const kreuz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], plus = (a, b, k = 1) => a.map((x, i) => x + b[i] * k), lang = a => Math.hypot(...a), norm = a => { const l = lang(a) || 1; return a.map(x => x / l); };
function zufall(s) { return () => { s = Math.imul(s ^ s >>> 15, 2246822519) + 0x9e3779b9 | 0; return (s ^ s >>> 13 >>> 0) / 4294967296 * .5 + .5; }; }

class Netz {
	constructor() { this.p = []; this.n = []; this.c = []; this.i = []; }
	ecke(p, n, c) { this.p.push(...p); this.n.push(...n); this.c.push(...c, c.length < 4 ? 0 : undefined); if (c.length > 3) this.c.pop(); return this.p.length / 3 - 1; }
	viereck(a, b, c, d, n, f) { const k = [a, b, c, d].map(p => this.ecke(p, n, f)); this.i.push(k[0], k[1], k[2], k[0], k[2], k[3]); }
	rohr(a, b, r0, r1, f, ecken = 3) { const d = norm(plus(b, a, -1)), u = norm(kreuz(d, Math.abs(d[2]) < .9 ? [0, 0, 1] : [1, 0, 0])), v = kreuz(d, u), k = []; for (let i = 0; i <= ecken; i++) { const w = i / ecken * 6.2831853, n = u.map((x, j) => x * Math.cos(w) + v[j] * Math.sin(w)); k.push(this.ecke(plus(a, n, r0), n, f), this.ecke(plus(b, n, r1), n, f)); } for (let i = 0; i < ecken; i++) { const j = i * 2; this.i.push(k[j], k[j + 1], k[j + 3], k[j], k[j + 3], k[j + 2]); } }
	kasten(m, h, f) { for (let a = 0; a < 3; a++) for (const s of [-1, 1]) { const n = [0, 0, 0], u = [0, 0, 0], v = [0, 0, 0]; n[a] = s; u[(a + 1) % 3] = 1; v[(a + 2) % 3] = s; const e = (x, y) => m.map((o, i) => o + (n[i] + u[i] * x + v[i] * y) * h[i]); this.viereck(e(-1, -1), e(1, -1), e(1, 1), e(-1, 1), n, f); } }
	kugel(m, r, f, nn = 40) { const b = this.p.length / 3, mm = nn >> 1; for (let j = 0; j <= mm; j++) for (let i = 0; i <= nn; i++) { const w = i / nn * 6.2831853, t = (j / mm - .5) * Math.PI, n = [Math.cos(w) * Math.cos(t), Math.sin(w) * Math.cos(t), Math.sin(t)]; this.ecke(plus(m, n, r), n, f); } for (let j = 0; j < mm; j++) for (let i = 0; i < nn; i++) { const a = b + j * (nn + 1) + i; this.i.push(a, a + 1, a + nn + 2, a, a + nn + 2, a + nn + 1); } }
	boden(g, z, f) { this.viereck([-g, -g, z], [g, -g, z], [g, g, z], [-g, g, z], [0, 0, 1], f); }
	fertig(T) { const g = new T.BufferGeometry(), a = (n, d, z) => g.setAttribute(n, new T.BufferAttribute(new Float32Array(d), z)); a('position', this.p, 3); a('nrm', this.n, 3); a('col', this.c, 4); g.setIndex(this.i); return g; }
}
// Kahler Baum: Zweige bis 4 mm. Steht vor dem Himmel, Seile und ein Zaun dazu
function baum(N, fuss, hoehe, saat) {
	const r = zufall(saat), rinde = [.10, .065, .045], ast = (a, d, l, dick, tiefe) => { const b = plus(a, d, l); N.rohr(a, b, dick, Math.max(.004, dick * .62), rinde, tiefe < 2 ? 6 : 3); if (tiefe > 5) return; const zahl = tiefe < 1 ? 2 : 3; for (let i = 0; i < zahl; i++) { const w = r() * 6.28, s = .35 + .45 * r(), u = norm(kreuz(d, [.3, .5, .8])), v = kreuz(d, u); ast(plus(a, d, l * (i ? .45 + .5 * r() : 1)), norm(d.map((x, j) => x * Math.cos(s) + (u[j] * Math.cos(w) + v[j] * Math.sin(w)) * Math.sin(s) + (j === 2 ? .12 : 0))), l * (.58 + .22 * r()), Math.max(.005, dick * .55), tiefe + 1); } };
	ast(fuss, [0, 0, 1], hoehe * .3, hoehe * .022, 0);
}
const BAUTEN = {
	aeste(N) { N.boden(60, 0, [.10, .17, .05]); baum(N, [9, -2.5, 0], 7, 5); baum(N, [16, 3.5, 0], 9, 11); baum(N, [30, -6, 0], 9, 23); for (let k = 0; k < 4; k++) N.rohr([7, -9, 2.4 + k * .45], [12, 9, 3.0 + k * .5], .006, .006, [.12, .10, .08]); for (let i = -14; i < 15; i++) { N.rohr([22, i, 0], [22, i, 1.3], .03, .03, [.16, .11, .07], 5); } for (const z of [.5, .85, 1.2]) N.rohr([22, -14, z], [22, 14, z], .008, .008, [.2, .17, .14]); },
	glut(N) { const h = [.62, .56, .47], d = [.030, .032, .045]; N.kasten([5, -15, -.5], [20, 15, .5], h); N.kasten([5, 15, -.5], [20, 15, .5], d); N.kasten([9, -10, 2], [.2, 10, 2], h); N.kasten([9, 10, 2], [.2, 10, 2], d); },
	felder(N) { N.boden(4, -1, [.2, .2, .2]); },
	ecke(N) { const w = [.55, .50, .43]; N.boden(30, 0, w); N.kasten([4.2, 0, 1.6], [.2, 5, 1.6], w); N.kasten([1, 3.4, 1.6], [3.4, .2, 1.6], w); N.kasten([2.6, -1.4, .45], [.45, .6, .45], [.42, .25, .13]); N.kugel([1.0, .9, .5], .5, w); N.kugel([1.7, -.1, .22], .22, [.35, .42, .5]); for (let i = 0; i < 5; i++) N.rohr([.2 + i * .28, 1.9, 0], [.2 + i * .28, 1.9, 1.2], .035, .035, [.3, .2, .12], 8); N.kasten([.8, 1.9, 1.22], [.75, .06, .04], [.3, .2, .12]); N.kasten([3.2, 2.2, .06], [.5, .5, .06], w); },
	klinge(N) { N.boden(30, 0, [.14, .20, .08]); N.kasten([7, 0, 1.4], [.3, 5, 1.4], [.42, .36, .29]); for (let i = -4; i < 5; i++) N.kasten([6.65, i, 1.4], [.08, .08, 1.4], [.14, .09, .055]); },
	tiefe(N) { N.boden(80, 0, [.13, .20, .07]); for (const [x, y, f] of [[1.6, -.75, [.45, .20, .12]], [4, .1, [.55, .5, .42]], [10, 1.9, [.20, .32, .42]], [28, -5, [.4, .32, .2]]]) { N.kasten([x, y, .7], [.18, .30, .7], f); for (let i = 0; i < 6; i++) N.kasten([x - .19, y - .25 + i * .1, .7], [.012, .016, .62], [.05, .04, .04]); N.kugel([x, y, 1.62], .2, f, 24); } for (let i = 0; i < 60; i++) { const a = i * 2.4, r = 20 + i * .8; N.rohr([12 + r, Math.sin(a) * 18, 0], [12 + r, Math.sin(a) * 18, 4 + 3 * Math.cos(a)], .16, .03, [.10, .08, .05], 5); } },
	muster(N) { N.boden(40, 0, [.3, .28, .24]); for (let j = 0; j < 14; j++) for (let i = -14; i < 14; i++) N.viereck([8, i * .5, j * .5], [8, i * .5 + .5, j * .5], [8, i * .5 + .5, j * .5 + .5], [8, i * .5, j * .5 + .5], [-1, 0, 0], (i + j) & 1 ? [.55, .5, .42] : [.13, .12, .16]); },
	leer() {},
};
const LICHT = `in vec3 vOrt, vN; in vec4 vC; void main() { vec3 n = normalize(vN); if (!VORN) n = -n; vec3 c = vC.rgb * (uSonneC * max(dot(n, uLicht), 0.0) + mix(vec3(0.17, 0.14, 0.11), vec3(0.34, 0.45, 0.66), n.z * 0.5 + 0.5) * mix(1.0, 0.16, uNacht)) + vC.rgb * vC.a; fest(c, n, 2.0, 0); }`;
export default function buehnen(B) {
	const { THREE: T, netze } = B, S = {}, W = value => ({ value }), U = { uLage: W(new T.Matrix4()), uVor: W(new T.Matrix4()) }, E = { uFarbe: W(new T.Vector4()), uOrt: W(new T.Vector4()), uZug: W(new T.Vector4()) }; let bau, klinge, stoff, stoffB, kugel, sichel, feld, welle, rauchS;
	const Q = B.quelle, quad = new T.BufferGeometry(); quad.setAttribute('position', new T.BufferAttribute(new Float32Array([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, -1, 0, 1, 1, 0, -1, 1, 0]), 3));
	const holz = n => { if (!S[n]) { const N = new Netz(); BAUTEN[n](N); S[n] = N.i.length ? netze.szene(netze.netz(N.fertig(T), stoff)) : null; } return S[n]; };
	const KARTE = `in vec3 position; uniform vec4 uOrt; out vec2 p; out vec3 vOrt; void main() { p = position.xy; vec3 r = normalize(uStrahlX), h = normalize(uStrahlY); vOrt = uOrt.xyz + (r * p.x + h * p.y) * uOrt.w; gl_Position = clip(vOrt); }`;
	return {
		name: 'koerper',
		async laden(melde) {
			const ECKEN = `in vec3 position, nrm; in vec4 col; out vec3 vOrt, vN; out vec4 vC; uniform mat4 uLage, uVor; void main() { vec4 e = vec4(position, 1.0); vec3 p = (uLage * e).xyz; vOrt = p; vN = mat3(uLage) * nrm; vC = col; weg(p, (uVor * e).xyz); gl_Position = clip(p); }`;
			stoff = B.stoff({ name: 'bau', ecken: ECKEN, farbe: LICHT, seite: 'beide', uniforms: { uLage: W(new T.Matrix4()), uVor: W(new T.Matrix4()) } }); stoffB = B.stoff({ name: 'klinge', ecken: ECKEN, farbe: LICHT, seite: 'beide', uniforms: U, defines: { BEWEGT: 1 } });
			kugel = B.stoff({ name: 'leuchtkugel', mischung: 'schein', seite: 'beide', uniforms: E, ecken: KARTE, farbe: `uniform vec4 uFarbe; in vec2 p; in vec3 vOrt; void main() { float d = length(p), k = smoothstep(1.0, 0.86, d); if (k < 0.002) discard; o = vec4(uFarbe.rgb * uFarbe.a * (0.55 + 0.45 * sqrt(max(1.0 - d * d, 0.0))), 0.85) * k; }` });
			sichel = B.stoff({ name: 'sichel', mischung: 'schein', seite: 'beide', uniforms: E, ecken: KARTE, farbe: `uniform vec4 uFarbe; in vec2 p; in vec3 vOrt; void main() { float d = length(p), w = atan(p.y, p.x), l = smoothstep(-2.4, 1.6, w) * smoothstep(1.9, 1.6, w), a = 0.70 + 0.22 * (1.0 - l), s = smoothstep(a, a + 0.05, d) * smoothstep(0.985, 0.955, d) * l; if (s < 0.004) discard; float kern = smoothstep(0.90, 0.955, d); o = vec4(uFarbe.rgb * uFarbe.a * mix(0.22, 1.0, kern), 0.55) * s; }` });
			feld = B.stoff({ name: 'feld', mischung: 'schein', seite: 'beide', tiefe: 'aus', uniforms: E, ecken: `in vec3 position; uniform vec4 uOrt; void main() { gl_Position = vec4(uOrt.xy + position.xy * uOrt.zw, 0.0, 1.0); }`, farbe: `uniform vec4 uFarbe; void main() { o = vec4(uFarbe.rgb * uFarbe.a / uBelichtung, 1.0); }` });
			welle = B.stoff({ name: 'druckwelle', mischung: 'verzerrung', seite: 'beide', uniforms: E, ecken: KARTE, farbe: `uniform vec4 uZug; in vec2 p; in vec3 vOrt; void main() { float d = length(p), k = smoothstep(uZug.y, 0.0, abs(d - uZug.x)); o = vec4(normalize(p + 1e-5) * k * uZug.z, 0.0, 0.0); }` });
			rauchS = B.stoff({ name: 'flimmern', mischung: 'verzerrung', seite: 'beide', uniforms: E, ecken: KARTE, farbe: `#include <rauschen>
uniform vec4 uZug; in vec2 p; in vec3 vOrt; void main() { float k = smoothstep(1.0, 0.3, length(p * vec2(1.0, 0.8))); vec2 e = p * vec2(5.0, 2.5) - vec2(0.0, uZeit * 2.2); o = vec4((vec2(AeNoise(e), AeNoise(e + 31.0)) - 0.5) * k * uZug.z, 0.0, 0.0); }` });
			const N = new Netz(); N.kasten([0, 0, 1.0], [.05, .012, .75], [.62, .66, .72]); N.kasten([0, 0, .22], [.16, .03, .03], [.5, .35, .12]); N.rohr([0, 0, -.1], [0, 0, .22], .028, .028, [.12, .07, .05], 8); klinge = netze.szene(netze.netz(N.fertig(T), stoffB));
			await B.uebersetze([stoff, stoffB, kugel, sichel, feld, welle, rauchS], melde);
		},
		fest(P) { const s = holz(Q.buehne ?? 'ecke'); if (s) B.zeichne(s, P.kamera); if (Q.stand?.klinge !== undefined) { const k = Q.stand, m = w => new T.Matrix4().makeTranslation(3.0, 0, 1.0).multiply(new T.Matrix4().makeRotationX(w)); U.uLage.value.copy(m(k.klinge)); U.uVor.value.copy(m(k.klingeVor ?? k.klinge)); B.zeichne(klinge, P.kamera); } },
		effekte(P) { const z = (m, ort, farbe) => { E.uOrt.value.set(...ort); E.uFarbe.value.set(...farbe); const n = netze.netz(quad, m); B.zeichne(netze.szene(n), P.kamera); }; for (const k of Q.stand?.kugeln ?? []) z(kugel, k.ort, k.farbe); for (const k of Q.stand?.sicheln ?? []) z(sichel, k.ort, k.farbe); for (const k of Q.stand?.felder ?? []) z(feld, k.ort, k.farbe); },
		verzerrungAn: () => !!Q.stand?.wellen, verzerrung(P) { for (const w of Q.stand.wellen) { E.uOrt.value.set(...w.ort); E.uZug.value.set(...w.zug); B.zeichne(netze.szene(netze.netz(quad, w.art === 'hitze' ? rauchS : welle)), P.kamera); } },
	};
}
