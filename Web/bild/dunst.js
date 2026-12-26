// Duenste: Nebelbaenke als weiche Schichten und Lichtstrahlen durch Staemme, Fenster und Wolkenluecken. Gehoert zu himmel.js, der ruft die Schritte.
import { klemm, stufe } from './luft.js';
const MASCHE = 92, WEIT = 640, MEHR = { voll: 1, hoch: 1, mittel: .75, leicht: .5 }, GANG = { voll: 24, hoch: 20, mittel: 14, leicht: 0 }, TEIL = { voll: 3, hoch: 4, mittel: 4, leicht: 6 };
const wurf = (x, y, n) => { let h = Math.imul(x, 0x9E3779B1) ^ Math.imul(y, 0x85EBCA77) ^ Math.imul(n + 1, 0xC2B2AE3D); h = Math.imul(h ^ h >>> 15, 0x2C1B3C6D); h = Math.imul(h ^ h >>> 12, 0x297A2D39); return ((h ^ h >>> 15) >>> 0) / 4294967296; };
// Schatten fuer viele Proben: mit den vier Feldern aus schatten.glsl eine einzige je Ort, sonst die gewoehnliche Abfrage
const SCHNELL = `float strahlSchatten(vec3 p) { for (int k = 0; k < 4; k++) { vec3 l = (uSchM[k] * vec4(p, 1.)).xyz; if (max(abs(l.x), abs(l.y)) > .95) continue; vec4 F = uSchF[k], T = uSchT[k]; vec2 b = l.xy * F.xy + F.zw; if (textureLod(uSchBild, b, 0.).x < p.z - uSchV[k].z) return 1.; return textureLod(uSchatten, vec3(b, T.w - (l.z + T.x * 2.) * T.z), 0.); } return 1.; }`;
const EINFACH = 'float strahlSchatten(vec3 p) { return schatten(p, vec3(0.)); }';

export default function dunst(B) {
	const { THREE, renderer } = B, stufeB = B.guete.stufe ?? 'voll', gang = GANG[stufeB] ?? 20, teil = TEIL[stufeB] ?? 4, viele = Math.ceil(2 * WEIT / MASCHE + 1) ** 2, ort = new Float32Array(viele * 4), art = new Float32Array(viele * 4), K = { value: new THREE.Vector4() }, klein = { value: null };
	let mBank, mStrahl, mStrahlBild, netz, szene, ziel, zahl = 0, aO, aA;
	return {
		bausteine: ['strahlen', 'strahlenbild', 'baenke'], get zahl() { return zahl; },
		async laden() {
			mBank = B.stoff({ name: 'nebelbaenke', mischung: 'schein', seite: 'beide', ecken: '#include <baenke>', farbe: '#include <baenke>' }); const stoffe = [mBank];
			if (gang) { const schnell = (await B.baustein('schatten')).includes('uniform mat4 uSchM[4]'); mStrahl = B.stoff({ name: 'lichtstrahlen', mischung: 'voll', uniforms: { uStrahl: K }, defines: { GANG: gang }, bausteine: { strahlschatten: schnell ? SCHNELL : EINFACH }, farbe: '#include <strahlen>' }); mStrahlBild = B.stoff({ name: 'lichtstrahlen bild', mischung: 'zusatz', voll: true, uniforms: { uStrahl: K, uStrahlen: klein }, farbe: '#include <strahlenbild>' }); stoffe.push(mStrahl, mStrahlBild); }
			const g = new THREE.InstancedBufferGeometry(); g.setAttribute('ecke', new THREE.BufferAttribute(new Float32Array([-1, -1, 1, -1, 1, 1, -1, 1]), 2)); g.setIndex([0, 1, 2, 0, 2, 3]); aO = new THREE.InstancedBufferAttribute(ort, 4).setUsage(THREE.DynamicDrawUsage); aA = new THREE.InstancedBufferAttribute(art, 4).setUsage(THREE.DynamicDrawUsage); g.setAttribute('iOrt', aO); g.setAttribute('iArt', aA); netz = B.netze.netz(g, mBank); szene = B.netze.szene(netz); return stoffe;
		},
		groesse(b, h) { ziel?.dispose(); ziel = gang ? B.bild(Math.max(1, Math.ceil(b / teil)), Math.max(1, Math.ceil(h / teil)), { filter: THREE.NearestFilter }) : null; klein.value = ziel?.texture ?? null; },
		bild(F, L, zug) {
			const e = F.kopf.eye, [staerke, oben] = L.bodennebel, kreis = L.nebelkreis; zahl = 0; K.value.set(L.strahlen[0], L.strahlen[1], L.strahlen[2], L.strahlen[3]);
			if (staerke > .02) { // Maschen, die mit dem Wind wandern; in jeder steht vielleicht eine Bank
				const zx = zug[0] * .16, zy = zug[1] * .16, n = Math.ceil(WEIT / MASCHE), cx = Math.floor((e[0] + zx) / MASCHE), cy = Math.floor((e[1] + zy) / MASCHE), l = [], voll = (MEHR[stufeB] ?? 1) * (.42 + .45 * klemm(staerke));
				for (let i = -n; i <= n; i++) for (let j = -n; j <= n; j++) { const a = cx + i, b = cy + j; if (wurf(a, b, 0) > voll) continue; const x = (a + .15 + .7 * wurf(a, b, 1)) * MASCHE - zx, y = (b + .15 + .7 * wurf(a, b, 2)) * MASCHE - zy, w = Math.hypot(x - e[0], y - e[1]); if (w > WEIT || w < 12 || kreis && Math.hypot(x, y) > kreis * 1.1) continue;
					const breit = 34 + 58 * wurf(a, b, 3), hoch = 4 + 6 * wurf(a, b, 4), z = oben + (wurf(a, b, 5) - .45) * 7, deck = Math.min(1, staerke * 1.35) * (.42 + .40 * wurf(a, b, 6)) * stufe(WEIT, WEIT * .62, w) * stufe(12, 50, w); if (F.sicht.xyz(x, y, z, breit)) l.push([w, x, y, z, breit, hoch, wurf(a, b, 7), deck, (wurf(a, b, 8) - .5) * .5]); }
				l.sort((a, b) => b[0] - a[0]); for (const p of l) { ort.set(p.slice(1, 5), zahl * 4); art.set(p.slice(5), zahl * 4); zahl++; } aO.needsUpdate = aA.needsUpdate = true;
			}
			netz.geometry.instanceCount = zahl;
		},
		aufkleber() { if (!ziel || K.value.x < .004) return; B.quad(mStrahl, ziel); renderer.setRenderTarget(B.ziel.schein); },
		effekte(P) { if (zahl) B.zeichne(szene, P.kamera); if (ziel && K.value.x >= .004) B.quad(mStrahlBild); },
		frei() { ziel?.dispose(); netz?.geometry.dispose(); for (const m of [mBank, mStrahl, mStrahlBild]) m?.dispose(); },
	};
}
