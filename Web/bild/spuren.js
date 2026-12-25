// Teil «spuren»: Klingenspuren, Schweife, Peitschen, Faeden. Der Kern schickt je Bild wenige Querschnitte (StripV, alt nach neu), dazwischen rundet eine Kurve (Catmull-Rom, zentripetal).
// Zeichnung: uv.x 0 am alten Ende bis 1 an der Klinge, uv.y -1 bei a bis 1 bei b. c0 Farbe der Klinge, c1 Farbe des alten Endes. StripDraw.arg[0] > 0: Band dieser Breite dreht sich zur Kamera, a Mittellinie, b.x Anteil der Breite.
import { saetze, Ring, LIES } from './saetze.js';
import { GRENZE } from './formen.js';
const PLATZ = 4096, BAENDER = 256;
const ECKEN = `
${LIES}
#include <fxecke>
uniform highp usampler2D uBaender; in vec2 position; in uvec2 aNr; in vec4 aX; // Nummer des Querschnitts und des Bandes; x am Anfang und Ende, wahre Laenge, Breite
flat out ivec3 vI; flat out vec4 vA, vB, vC0, vC1, vArg; flat out vec2 vMass; out vec2 vUv; out vec3 vWp, vNo, vTx, vTy; out float vDeck;
void punkte(int i, out vec3 a, out vec3 b) { a = uintBitsToFloat(satz_(i, 0).xyz); b = uintBitsToFloat(satz_(i, 1).xyz); }
vec3 kurve(vec3 p0, vec3 p1, vec3 p2, vec3 p3, float s, out vec3 v) { float a = max(sqrt(distance(p0, p1)), 1e-3), b = max(sqrt(distance(p1, p2)), 1e-3), c = max(sqrt(distance(p2, p3)), 1e-3); vec3 m1 = (p2 - p1) + b * ((p1 - p0) / a - (p2 - p0) / (a + b)), m2 = (p2 - p1) + b * ((p3 - p2) / c - (p3 - p1) / (b + c)); vec3 q = 2.0 * (p1 - p2) + m1 + m2, r = -3.0 * (p1 - p2) - 2.0 * m1 - m2; v = (3.0 * q * s + 2.0 * r) * s + m1; return ((q * s + r) * s + m1) * s + p1; }
void main() { uvec4 d0 = texelFetch(uBaender, ivec2(int(aNr.y) * 2, 0), 0); vec4 d1 = uintBitsToFloat(texelFetch(uBaender, ivec2(int(aNr.y) * 2 + 1, 0), 0)); int i = int(aNr.x), erst = int(d0.x), letzt = erst + int(d0.y) - 1; float s = position.x; vec3 a0, a1, a2, a3, b0, b1, b2, b3, va, vb; punkte(max(i - 1, erst), a0, b0); punkte(i, a1, b1); punkte(i + 1, a2, b2); punkte(min(i + 2, letzt), a3, b3); if (i == erst) { a0 = a1 * 2.0 - a2; b0 = b1 * 2.0 - b2; } if (i + 1 == letzt) { a3 = a2 * 2.0 - a1; b3 = b2 * 2.0 - b1; }
 vec3 a = kurve(a0, a1, a2, a3, s, va), b; vec2 uv = vec2(mix(aX.x, aX.y, s), position.y * 2.0 - 1.0); bool blick = d1.z > 0.0; if (blick) { float w = mix(b1.x, b2.x, s) * d1.z; vec3 Z = normalize(uAuge - a), y = cross(Z, normalize(va + 1e-5)); y /= max(length(y), 0.05); b = a + y * w; a -= y * w; vb = va; } else b = kurve(b0, b1, b2, b3, s, vb);
 vec3 p = mix(a, b, position.y), tx = normalize(mix(va, vb, position.y) + 1e-5), ty = normalize(b - a + 1e-5); vec4 ca = farbe32(satz_(i, 1).w), cb = farbe32(satz_(i + 1, 1).w); vUv = uv; vWp = p; vTx = tx; vTy = ty; vNo = normalize(cross(tx, ty) + 1e-5); vMass = aX.zw; vDeck = mix(ca.a, cb.a, s); vI = ivec3(100, int((d0.z >> 8) & 255u), int(d0.w)); float saat = float(d0.z >> 24) / 255.0; vA = vec4(d1.y, uUhr, 0.0, saat); vB = vec4(d1.x, 0.12, 1.0, 0.05); vC0 = vec4(farbe32(satz_(letzt, 1).w).rgb, 1.0); vC1 = vec4(farbe32(satz_(erst, 1).w).rgb, 1.0); vArg = vec4(d1.zw, 0.0, 0.0); gl_Position = clip(p); }`;
const FARBE = `
#include <nebel>
#include <tiefe>
flat in ivec3 vI; flat in vec4 vA, vB, vC0, vC1, vArg; flat in vec2 vMass; in vec2 vUv; in vec3 vWp, vNo, vTx, vTy; in float vDeck;
${GRENZE}
#include <fx>
void main() { float ab = abstand(vWp), d = szeneHier() - ab + vB.w, so = clamp(d / vB.y, 0.0, 1.0); if ((vI.z & 2) != 0) so = max(so, smoothstep(-3.0, -0.1, d) * 0.6); so *= smoothstep(0.12, 0.6, ab) * vDeck; if (so <= 0.003) discard; vec3 v = normalize(uAuge - vWp), n = normalize(vNo);
 FxIn f; f.uv = vUv; f.t = vA.x; f.age = vA.y; f.life = vA.z; f.seed = vA.w; f.glow = vB.x; f.now = uUhr; f.c0 = vC0; f.c1 = vC1; f.arg = vArg; f.wp = vWp; f.n = n; f.v = v; f.weich = so; f.mass = vMass; f.form = F_STRIP; f.tx = vTx; f.ty = vTy; f.tag = vec3(1.0); fxSonne = schatten(vWp, vec3(0.0, 0.0, 1.0));
 vec4 e = look(FX_BILD < 0 ? vI.y : FX_BILD, f) * so; if (e.r + e.g + e.b + e.a < 0.003) discard; o = grenze(e, vWp); }`;

export default function spuren(B) {
	const { THREE, netze } = B, S = saetze(B), W = value => ({ value }), eigen = { uSaetze: W(null), uSatzTexel: W(2), uSatzZeile: W(256), uBaender: W(null) }; let V, D, liste = []; const szene = netze.szene(), zuege = [];
	S.art('band', { ecken: ECKEN, farbe: FARBE, wurzel: 'look', mischung: 'schein', uniforms: eigen });
	const n = 8, m = 4, e = [], x = []; for (let j = 0; j <= m; j++) for (let i = 0; i <= n; i++) e.push(i / n, j / m); for (let j = 0; j < m; j++) for (let i = 0; i < n; i++) { const a = j * (n + 1) + i; x.push(a, a + 1, a + n + 2, a, a + n + 2, a + n + 1); } const ecken = new THREE.BufferAttribute(new Float32Array(e), 2), index = new THREE.BufferAttribute(new Uint16Array(x), 1);
	const neu = z => { z.geo?.dispose(); const g = z.geo = new THREE.InstancedBufferGeometry(); g.setAttribute('position', ecken); g.setIndex(index); z.nr = new THREE.InstancedBufferAttribute(new Uint32Array(z.platz * 2), 2); z.x = new THREE.InstancedBufferAttribute(new Float32Array(z.platz * 4), 4); for (const a of [z.nr, z.x]) a.setUsage(THREE.DynamicDrawUsage); g.setAttribute('aNr', z.nr); g.setAttribute('aX', z.x); z.netz ??= netze.netz(g, null); z.netz.geometry = g; };
	const T = {
		name: 'spuren', async laden() { V = new Ring(B, PLATZ, 2, 256); D = new Ring(B, BAENDER, 2, 256); eigen.uSaetze.value = V.bild; eigen.uBaender.value = D.bild; await S.laden(); S.programm(0, 'band', 6); },
		bild(F) {
			liste = []; const d = F.liste('strip'), v = F.liste('stripV'), zahl = Math.min(d.n, BAENDER), q = Math.min(v.n, PLATZ); if (!zahl || q < 2) return; V.u32.set(v.u32.subarray(0, q * 8)); V.hoch(0, q); D.u32.set(d.u32.subarray(0, zahl * 8)); D.hoch(0, zahl); const f = v.f32;
			for (let k = 0; k < zahl; k++) { const o = k * 8, ab = d.u32[o], c = d.u32[o + 1]; if (c < 2 || ab + c > q) continue; const blick = d.f32[o + 6] > 0, s = [0]; let L = 0, W = 0, mx = 0, my = 0, mz = 0, r = 0; const p = (i, j) => { const e = (ab + i) * 8 + j; return blick ? f[e] : (f[e] + f[e + 4]) / 2; }; for (let i = 0; i < c; i++) { const e = (ab + i) * 8; W += blick ? d.f32[o + 6] * 2 * f[e + 4] : Math.hypot(f[e] - f[e + 4], f[e + 1] - f[e + 5], f[e + 2] - f[e + 6]); if (i) s.push(L += Math.hypot(p(i, 0) - p(i - 1, 0), p(i, 1) - p(i - 1, 1), p(i, 2) - p(i - 1, 2))); mx += p(i, 0) / c; my += p(i, 1) / c; mz += p(i, 2) / c; } W /= c; for (let i = 0; i < c; i++) r = Math.max(r, Math.hypot(p(i, 0) - mx, p(i, 1) - my, p(i, 2) - mz)); if (!F.sicht.xyz(mx, my, mz, r + W)) continue;
				const u0 = f[ab * 8 + 3], u1 = f[(ab + c - 1) * 8 + 3], eigenU = Math.abs(u1 - u0) > 1e-4, kind = d.u32[o + 2]; liste.push({ k, ab, c, L, W, x: s.map((l, i) => (eigenU ? (f[(ab + i) * 8 + 3] - u0) / (u1 - u0) : L > 1e-5 ? l / L : i / (c - 1))), satz: kind >>> 16 & 255, bild: kind >>> 8 & 255 }); }
		},
		lage(P) {
			if (!liste.length) return; szene.children.length = 0; let b = 0; for (let i = 0; i < liste.length;) { const a = liste[i]; let j = i, zahl = 0; while (j < liste.length && liste[j].satz === a.satz && liste[j].bild === a.bild) zahl += liste[j++].c - 1; const st = S.programm(a.satz, 'band', a.bild); if (st) { let z = zuege[b++]; if (!z) zuege.push(z = { platz: 0 }); if (z.platz < zahl) { z.platz = Math.max(32, zahl * 2); neu(z); } let w = 0; for (let t = i; t < j; t++) { const l = liste[t]; for (let s = 0; s < l.c - 1; s++, w++) { z.nr.array[w * 2] = l.ab + s; z.nr.array[w * 2 + 1] = l.k; z.x.array.set([l.x[s], l.x[s + 1], l.L, l.W], w * 4); } } z.nr.clearUpdateRanges(); z.nr.addUpdateRange(0, w * 2); z.nr.needsUpdate = true; z.x.clearUpdateRanges(); z.x.addUpdateRange(0, w * 4); z.x.needsUpdate = true; z.geo.instanceCount = w; z.netz.material = st; szene.children.push(z.netz); } i = j; }
			if (szene.children.length) B.zeichne(szene, P.kamera);
		},
		effekte(P) { if (!B.teile.formen?.dirigiert) T.lage(P); }, frei() { V?.frei(); D?.frei(); for (const z of zuege) z.geo.dispose(); },
	};
	return T;
}
