// Feste Koerper der Effekte: Splitter (Shard), Schollen (Slab) und Dornen (Cone mit kLitShape). Beleuchtet wie die Welt, mit Schatten, Flugbahn, Aufschlag und Nachhuepfen, alles aus dem Alter gerechnet.
// Die Nummer der Zeichnung waehlt den Stoff: 0 Stein, 1 Eis, 2 Holz, 3 Metall, 4 Kristall, 5 Knochen, 6 Glutstein, 7 Wurzel.
import { FORM } from './saetze.js';
const FLUG = `
in vec3 position, nrm, kante; in float aArt; in uint aNr;
vec3 um_(vec3 v, vec3 a, float w) { float c = cos(w), s = sin(w); return v * c + cross(a, v) * s + a * dot(a, v) * (1.0 - c); }
float zufall_(float n) { return fract(sin(n * 91.3458) * 47453.5453); }
void lage_(Gestalt g, float t, out vec3 p, out vec3 n, out float gross) {
 float k = clamp(t / g.leben, 0.0, 1.0), s = g.saat; if (g.halt) k = g.k;
 if (g.form == 6) { // Dorn: schiesst aus dem Boden, federt nach, zieht sich zurueck
  vec3 D, U, W; vec3 L = g.p - g.d; float l = length(L); achsen(L, g.u, s * 6.28, D, U, W); float x = g.halt ? (k > 0.0 ? k : 1.0) : 0.0; if (!g.halt) { float a = t / 0.13; x = a < 1.0 ? a * a * (2.2 - 1.2 * a) : 1.0 + 0.10 * exp(-(a - 1.0) * 1.6) * sin((a - 1.0) * 4.2); x *= 1.0 - smoothstep(0.80, 1.0, k); }
  float bieg = (s - 0.5) * 0.5; vec3 q = position; q.x += bieg * q.z * q.z * l / max(g.s0, 0.05) * 0.35; p = g.d + (U * q.x + W * q.y) * g.s0 * mix(0.6, 1.0, clamp(x, 0.0, 1.0)) + D * (q.z - 1.0 + x) * l; n = normalize(U * nrm.x + W * nrm.y + D * nrm.z * g.s0 / max(l, 0.05)); gross = g.s0; return; }
 gross = mix(g.s0, g.s1, smoothstep(0.74, 1.0, k)); bool platte = g.form == 12; vec3 v = normalize(g.d + vec3(0.0, 0.0, 1e-4)) * g.w; float fall = 11.0, h = platte ? 0.0 : g.arg.x > 0.0 ? g.arg.x : 60.0, tl = (v.z + sqrt(max(v.z * v.z + 2.0 * fall * h, 0.0))) / fall; // Zeit bis zum Aufschlag
 float t1 = min(t, tl), r = max(t - tl, 0.0); vec3 o = g.p + v * t1 - vec3(0.0, 0.0, 0.5 * fall * t1 * t1); float vz = min((fall * tl - v.z) * 0.30, 2.6), th = 2.0 * vz / fall, r1 = min(r, th), r2 = clamp(r - th, 0.0, th * 0.45); o.xy += v.xy * (0.42 * r1 + 0.10 * (1.0 - exp(-6.0 * max(r - th, 0.0)))); o.z += vz * r1 - 0.5 * fall * r1 * r1 + 0.45 * vz * r2 - 0.5 * fall * r2 * r2;
 vec3 a = normalize(vec3(-v.y, v.x, 0.0) + vec3(zufall_(s + 1.0) - 0.5, zufall_(s + 2.0) - 0.5, zufall_(s + 3.0) - 0.5) * (platte ? 0.25 : 1.6) * max(length(v.xy), 0.2) + 1e-4); float w = g.dreh * t1; if (r > 0.0) { float z = platte ? round((w + g.dreh * th * 0.6) / PI) * PI : w + g.dreh * th * 0.7; w = mix(w, z, smoothstep(0.0, th + 0.06, r)); }
 vec3 q = position, m = nrm; float gier = platte ? atan(g.u.y, g.u.x) + s * 9.0 : s * 40.0; q = um_(q, vec3(0.0, 0.0, 1.0), gier); m = um_(m, vec3(0.0, 0.0, 1.0), gier); if (!platte) { vec3 b = normalize(g.u + 1e-3); q = um_(q, b, s * 17.0); m = um_(m, b, s * 17.0); } q = um_(q, a, w); m = um_(m, a, w); p = o + q * gross + vec3(0.0, 0.0, gross * (platte ? 0.12 : 0.30) * (g.arg.x > 0.0 || platte ? 1.0 : 0.0)); n = m; }
bool falsch_(Gestalt g) { return int(aArt + 0.5) != int(g.saat * 255.0 + 0.5) % ZAHL || g.schwund <= 0.0 && g.form == 6; }
`;
const ECKEN = `${FORM}${FLUG}
flat out ivec2 vI; flat out vec4 vC0, vC1, vA; out vec3 vOrt, vNorm, vRuhe, vKante; flat out float vGr;
void main() { Gestalt g = form_(aNr); if (falsch_(g)) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); weg(vec3(0.0), vec3(0.0)); return; } vec3 p, n, a, b; float s, z; lage_(g, g.alt, p, n, s); lage_(g, max(g.alt - uDt, 0.0), a, b, z); vOrt = p; vNorm = n; vRuhe = g.form == 6 ? vec3(position.xy * g.s0, position.z * length(g.p - g.d)) : position * g.s0; vKante = kante; vGr = g.s0; vI = ivec2(g.bild, g.form); vC0 = g.c0; vC1 = g.c1; vA = vec4(g.k, g.glow, g.saat, g.alt); weg(p, a); gl_Position = clip(p); }`;
const SCHATTEN = `${FORM}${FLUG}
void main() { Gestalt g = form_(aNr); vec3 p, n; float s; lage_(g, g.alt, p, n, s); gl_Position = falsch_(g) ? vec4(2.0, 2.0, 2.0, 1.0) : clip(p); }`;
const TEXT = `
struct Stoffart { vec3 c, glut; float rau, metall, klar, hoch; };
Stoffart stoffart(int art, vec3 q, vec3 k, vec4 c0, vec4 c1, float t, float glow, float s, float z) { // q Ort im Koerper in Metern, k Abstand zu den Kanten, z 0..1 laengs (Dorn)
  vec3 u = q + s * 13.7; float w = wolke(u * 2.6), fein = texture(uRaum, u * 3.1).g, kant = min(k.x, min(k.y, k.z)), ab = 1. - glatt(.0, .075, kant + (fein - .5) * .05); Stoffart o; o.glut = vec3(0.); o.metall = 0.; o.klar = 0.; o.rau = .9; o.c = c0.rgb; float n1 = texture(uRaum, u * .9).g;
  if (art == 1) { float r = adern(u.xy * 3. + u.z * 2., .10) , bl = glatt(.62, .9, texture(uRaum, u * 1.7).r); o.c = mix(c0.rgb * .55, vec3(.80, .90, .97), .30 + .45 * ab + .35 * r + .25 * bl); o.rau = .10 + .5 * bl; o.klar = .8; o.glut = c1.rgb * (.10 + .30 * r + .22 * ab) * (.4 + glow); o.hoch = w * .02; }
  else if (art == 2) { float f = faser(vec2(q.z * .9 + s, atan(q.y, q.x) * .35 + n1 * .1)), r = fract(length(q.xy) * 16. + n1 * 2.); o.c = c0.rgb * (.55 + .7 * f) * (.85 + .25 * glatt(.1, .5, r)); o.c = mix(o.c, c0.rgb * 1.8 + .05, ab * .7); o.hoch = f * .015; }
  else if (art == 3) { float f = faser(q.xy * 1.6 + s); o.c = mix(c0.rgb * (.7 + .5 * f), min(c0.rgb * 1.6 + .12, vec3(1.)), ab); o.metall = .9; o.rau = .26 + .3 * (1. - f); o.hoch = f * .003; }
  else if (art == 4) { float r = adern(u.yz * 2.4, .12), p = .75 + .25 * sin(uUhr * 2.6 + s * 40.); o.c = c0.rgb * (.35 + .3 * w); o.rau = .08; o.klar = .6; o.glut = hitze(c1.rgb, .35 + .4 * ab + .3 * r) * glow * (.16 + .75 * ab * ab + .5 * r) * p; o.hoch = 0.; }
  else if (art == 5) { float nah = 1. - glatt(.004, .016, fwidth(q.x) + fwidth(q.y) + fwidth(q.z)), p = glatt(.66, .84, texture(uRaum, u * 1.6).r) * nah * (1. - glatt(.05, .45, z)), f = faser(vec2(q.z * .55 + s, atan(q.y, q.x) * .30 + s + n1 * .06)), r = glatt(.30, .12, f) * glatt(.35, .6, n1); o.c = mix(vec3(.50, .41, .28), vec3(.88, .83, .70), glatt(.0, .75, z + .35 * w - .12)) * mix(vec3(1.), c0.rgb * 1.2, .35) * (.86 + .20 * f); o.c *= (1. - .30 * p) * (1. - .45 * r); o.c = mix(o.c, vec3(.94, .91, .82), ab * .4); o.rau = .42 + .25 * p; o.hoch = -p * .008 - r * .012 + w * .01; } /* Elfenbein: laengs gefasert, feine Risse, dunkler Fuss; Poren nur am Fuss und nur von nah, sonst flimmern sie */
  else if (art == 6) { float d = texture(uFaser, (q.xy + q.z * .7) * .33 + s).b, r = 1. - glatt(.04, .30, d), warm = glow * exp(-t * 2.6); o.c = c0.rgb * (.35 + .5 * w); o.glut = hitze(c1.rgb, r * (1. - t * .7) + .10) * warm * (r * r * 1.5 + .10 * w); o.hoch = -r * .02 + w * .02; }
  else if (art == 7) { float f = faser(vec2(q.z * .35 + s, atan(q.y, q.x) * .55 + s)); o.c = c0.rgb * (.35 + .9 * f) * (.6 + .5 * z); o.c = mix(o.c, c1.rgb * .7, glatt(.72, 1., z) * .8); o.rau = .72; o.hoch = f * .03; }
  else { float r = glatt(.10, .0, texture(uFaser, (q.xy + q.z * .6) * .30 + s).a) * glatt(.4, .6, n1), sp = glatt(.80, .92, texture(uRaum, u * 7.).g); o.c = c0.rgb * (.55 + .75 * w) * (1. - .55 * r) + .08 * sp * c0.rgb; o.c = mix(o.c, c0.rgb * 1.75 + .03, ab * .75); o.hoch = w * .05 - r * .03; if (glow > 0.) o.glut = c1.rgb * glow * (.05 + .3 * ab) * exp(-t * 4.); }
  return o; }`;
const FARBE = `
#include <licht>
#include <nebel>
flat in ivec2 vI; flat in vec4 vC0, vC1, vA; in vec3 vOrt, vNorm, vRuhe, vKante; flat in float vGr;
#include <fx>
void main() { vec3 n = normalize(vNorm), V = normalize(uAuge - vOrt); Stoffart a = stoffart(vI.x, vRuhe, vKante, vC0, vC1, vA.x, vA.y, vA.z, vI.y == 6 ? clamp(vRuhe.z / max(vGr * 3.0, 0.01), 0.0, 1.0) : 0.5);
 { vec3 px = dFdx(vOrt), py = dFdy(vOrt), r1 = cross(py, n), r2 = cross(n, px); float det = dot(px, r1), hx = dFdx(a.hoch), hy = dFdy(a.hoch); vec3 g = sign(det) * (hx * r1 + hy * r2); g *= min(1.0, 0.7 * abs(det) / max(length(g), 1e-9)); vec3 b = abs(det) * n - g; if (dot(b, b) > 1e-20) n = normalize(b); }
 Surf s = surf(); s.c = a.c; s.n = n; s.rau = a.rau; s.metall = a.metall; s.glut = min(a.glut, vec3(9.0)); s.klar = a.klar; s.durch = vC0.rgb * 1.5; fest(nebel(beleuchte(s, vOrt, V), vOrt), n, 5.0, 0); }`;

export function koerperteil(B, S, eigen) {
	const { THREE, netze } = B, arten = [[], [], []] /* Splitter, Schollen, Dornen */, geos = []; let stoffe = [], schattenstoffe = []; const szene = netze.szene(), sicht = [[], [], []];
	let same = 5; const w = () => { same = Math.imul(same ^ same >>> 15, 0x2C1B3C6D) + 0x9E3779B1 | 0; return ((same ^ same >>> 13) >>> 0) / 4294967296; }, um = (a, b) => a + (b - a) * w(), kreuz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], minus = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], punkt = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], norm = a => { const l = Math.hypot(...a) || 1; return a.map(x => x / l); };
	// Konvexe Huelle weniger Punkte; Kanten zwischen fast ebenen Flaechen zaehlen nicht als Bruchkante
	function huelle(P) { const F = [], n = P.length; for (let i = 0; i < n; i++) for (let j = i + 1; j < n; j++) for (let k = j + 1; k < n; k++) { let q = kreuz(minus(P[j], P[i]), minus(P[k], P[i])); if (Math.hypot(...q) < 1e-7) continue; q = norm(q); let auf = 0, ab = 0; for (let m = 0; m < n; m++) if (m !== i && m !== j && m !== k) { const d = punkt(minus(P[m], P[i]), q); if (d > 1e-6) auf++; else if (d < -1e-6) ab++; } if (auf && ab) continue; F.push(auf ? { e: [i, k, j], n: q.map(x => -x) } : { e: [i, j, k], n: q }); } return F; }
	const aus = (P, art, ziel) => { const F = huelle(P), kante = new Map(); for (const f of F) for (let i = 0; i < 3; i++) { const a = f.e[i], b = f.e[(i + 1) % 3], k = Math.min(a, b) * 64 + Math.max(a, b); if (!kante.has(k)) kante.set(k, []); kante.get(k).push(f.n); } for (const f of F) { const echt = [0, 1, 2].map(i => { const a = f.e[(i + 1) % 3], b = f.e[(i + 2) % 3], z = kante.get(Math.min(a, b) * 64 + Math.max(a, b)); return z.length < 2 || punkt(z[0], z[1]) < .96; }); f.e.forEach((e, i) => ziel.push(...P[e], ...f.n, ...[0, 1, 2].map(m => (echt[m] ? (m === i ? 1 : 0) : 1)), art)); } };
	const geometrie = daten => { const g = new THREE.InstancedBufferGeometry(), d = new THREE.InterleavedBuffer(new Float32Array(daten), 10); for (const [n, z, a] of [['position', 3, 0], ['nrm', 3, 3], ['kante', 3, 6], ['aArt', 1, 9]]) g.setAttribute(n, new THREE.InterleavedBufferAttribute(d, z, a)); g.feld = null; return g; };
	function baue() {
		const a = [], b = [], c = []; for (let k = 0; k < 6; k++) { const f = [um(.45, .9), um(.35, .7), um(.9, 1.5)], P = []; for (let i = 0; i < 11; i++) { const z = um(-1, 1), v = um(0, 6.283), r = Math.sqrt(1 - z * z) * um(.75, 1.05); P.push([r * Math.cos(v) * f[0], r * Math.sin(v) * f[1], z * f[2]]); } aus(P, k, a); }
		for (let k = 0; k < 6; k++) { const m = 6 + (k % 3), P = [], h = um(.16, .30); for (let i = 0; i < m; i++) { const v = (i + um(-.28, .28)) / m * 6.283, r = um(.72, 1.12); P.push([r * Math.cos(v), r * Math.sin(v), h * .5 + um(-.012, .012)]); const s = r * um(.68, .98); P.push([s * Math.cos(v + .1), s * Math.sin(v + .1), -h * um(.5, 1.1)]); } P.push([um(-.2, .2), um(-.2, .2), -h * 1.5]); aus(P, k, b); }
		for (let k = 0; k < 5; k++) { const m = 5 + (k % 2), P = [[um(-.05, .05), um(-.05, .05), 1]]; for (const [z, r] of [[-.12, 1.04], [um(.22, .34), .80], [um(.55, .68), .44]]) for (let i = 0; i < m; i++) { const v = (i + um(-.2, .2) + z) / m * 6.283, q = r * um(.86, 1.06); P.push([q * Math.cos(v), q * Math.sin(v), z + um(-.05, .05) * (z > 0 ? 1 : 0)]); } aus(P, k, c); }
		return [geometrie(a), geometrie(b), geometrie(c)];
	}
	const feld = (g, n) => { if (g.feld && g.feld.array.length >= n) return; g.dispose(); g.feld = new THREE.InstancedBufferAttribute(new Uint32Array(Math.max(64, n * 2)), 1); g.feld.setUsage(THREE.DynamicDrawUsage); g.setAttribute('aNr', g.feld); };
	const K = {
		async laden() { geos.push(...baue()); for (const g of geos) feld(g, 1); S.art('koerper', { ecken: ECKEN, farbe: FARBE, wurzel: 'stoffart', text: TEXT, uniforms: eigen, mischung: 'fest', seite: 'vorn', tiefe: 'schreiben', defines: { BEWEGT: 1, ZAHL: 6 } }); S.art('dorn', { ecken: ECKEN, farbe: FARBE, wurzel: 'stoffart', text: TEXT, uniforms: eigen, mischung: 'fest', seite: 'vorn', tiefe: 'schreiben', defines: { BEWEGT: 1, ZAHL: 5 } });
			const text = await B.text('bild/fx/allgemein.glsl'), m = S.bau(text, 'koerper', -1, 'koerper'), d = S.bau(text, 'dorn', -1, 'dorn'), s = z => B.stoff({ name: 'koerper schatten', ecken: SCHATTEN, mischung: 'tiefe', seite: 'beide', uniforms: eigen, defines: { ZAHL: z, TEMPO: false } }); stoffe = [m, m, d]; const a = s(6); schattenstoffe = [a, a, s(5)]; await B.uebersetze([m, d, a, schattenstoffe[2]]); for (const g of geos) g.netz = netze.netz(g, null); },
		leer() { for (const a of arten) a.length = 0; }, nimm(id, form, kugel) { arten[form === 11 ? 0 : form === 12 ? 1 : 2].push(id, ...kugel); },
		fertig() { arten.forEach((a, i) => { const n = a.length / 5, g = geos[i]; if (!n) return; feld(g, n); for (let k = 0; k < n; k++) g.feld.array[k] = a[k * 5]; g.feld.clearUpdateRanges(); g.feld.addUpdateRange(0, n); g.feld.needsUpdate = true; g.instanceCount = n; }); },
		zeichne(P, st) { szene.children.length = 0; arten.forEach((a, i) => { let da = false; for (let k = 0; k < a.length && !da; k += 5) da = P.sicht.xyz(a[k + 1], a[k + 2], a[k + 3], a[k + 4]); if (da) { geos[i].netz.material = st[i]; szene.children.push(geos[i].netz); } }); if (szene.children.length) B.zeichne(szene, P.kamera); },
		fest(P) { K.zeichne(P, stoffe); }, schatten(P) { if (P.ruhend !== true) K.zeichne(P, schattenstoffe); }, zahl: () => arten.reduce((s, a) => s + a.length / 5, 0), frei() { for (const g of geos) g.dispose(); },
	};
	return K;
}
