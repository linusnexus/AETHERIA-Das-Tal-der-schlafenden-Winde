// Koerper mit Knochen und starre Teile (Listen body, prop, ghost). Netze liegen einmal auf der Karte, je Bild gehen nur Knochen und Zustaende hinueber.
// Je Netzbereich und Stufe ein Zeichenaufruf fuer alle gleichen Koerper zusammen: gl_InstanceID -> uReihe -> Zeile der Zustandstafel -> Knochen. Programm: glsl/koerper.glsl, Oberflaechen: haut/<name>.glsl
import { rechne } from './rechner.js';
const REIHEN = 48, ZEILE = 256;                                   // Koerper je Aufruf; Knochen je Zeile der Knochentafel
const BEIDSEITIG = new Set([10, 13, 14, 16, 17, 20, 25, 29]);     // Tuch, Glas, Papier, Laub, Gras, Haar, Wolke, Fell
const GEISTER = 32;

// ------------------------------------------------------------------ Rauschtafeln des Stoffbuchs. In Scheiben gerechnet, damit das Laden nicht ruckt
const mische = (x, y, z) => { let h = (Math.imul(x, 0x9E3779B1) + Math.imul(y, 0x85EBCA77) + Math.imul(z, 0xC2B2AE3D) + 0x165667B1) >>> 0; h ^= h >>> 15; h = Math.imul(h, 0x2C1B3C6D); h ^= h >>> 12; h = Math.imul(h, 0x297A2D39); return (h ^ h >>> 15) >>> 0; };
const auf8 = x => (x <= 0 ? 0 : x >= 1 ? 255 : (x * 255 + .5) | 0);
export function* kornTafel(N = 64, Z = 8) { // rgb Steigung je Welle (0.5 + g / 4.8), a Wert: Rauschen mit Richtungen an den Gitterpunkten, stetige Kruemmung
	const d = new Uint8Array(N * N * N * 4), g = new Float32Array(Z * Z * Z * 3), K = .92;
	for (let k = 0; k < Z * Z * Z; k++) { const h = mische(k, 71, 5) / 4294967296 * 2 - 1, a = mische(k, 13, 9) / 4294967296 * Math.PI * 2, r = Math.sqrt(1 - h * h); g[k * 3] = r * Math.cos(a); g[k * 3 + 1] = r * Math.sin(a); g[k * 3 + 2] = h; }
	const w = new Float32Array(N), dw = new Float32Array(N), ci = new Int32Array(N), f = new Float32Array(N); for (let i = 0; i < N; i++) { const p = (i + .5) / N * Z, c = Math.floor(p), t = p - c; ci[i] = c; f[i] = t; w[i] = t * t * t * (t * (t * 6 - 15) + 10); dw[i] = 30 * t * t * (t * (t - 2) + 1); }
	for (let z = 0; z < N; z++) { for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) {
		let v = 0, gx = 0, gy = 0, gz = 0; for (let e = 0; e < 8; e++) { const ax = e & 1, ay = e >> 1 & 1, az = e >> 2, q = (((ci[z] + az) % Z) * Z * Z + ((ci[y] + ay) % Z) * Z + (ci[x] + ax) % Z) * 3, X = f[x] - ax, Y = f[y] - ay, S = f[z] - az, dot = g[q] * X + g[q + 1] * Y + g[q + 2] * S, wx = ax ? w[x] : 1 - w[x], wy = ay ? w[y] : 1 - w[y], wz = az ? w[z] : 1 - w[z], W = wx * wy * wz;
			v += dot * W; gx += g[q] * W + dot * (ax ? dw[x] : -dw[x]) * wy * wz; gy += g[q + 1] * W + dot * (ay ? dw[y] : -dw[y]) * wx * wz; gz += g[q + 2] * W + dot * (az ? dw[z] : -dw[z]) * wx * wy; }
		const o = (z * N * N + y * N + x) * 4; d[o] = auf8(.5 + gx * K / 4.8); d[o + 1] = auf8(.5 + gy * K / 4.8); d[o + 2] = auf8(.5 + gz * K / 4.8); d[o + 3] = auf8(.5 + v * K); }
		if (z % 8 === 7) yield (z + 1) / N; }
	return d;
}
export function* zellTafel(N = 128, Z = 8) { // r Abstand zur Mitte, g Abstand zur Grenze * 1.6, b Kennung, a feine Koerner
	const d = new Uint8Array(N * N * N * 4), P = new Float32Array(Z * Z * Z * 4), nx = new Float32Array(27), ny = new Float32Array(27), nz = new Float32Array(27), ni = new Uint8Array(27), T = N / Z;
	for (let k = 0; k < Z * Z * Z; k++) for (let e = 0; e < 4; e++) P[k * 4 + e] = e < 3 ? .5 + (mische(k, 31 + e, 17) / 4294967296 - .5) * .92 : mische(k, 5, 23) / 4294967296 * 255;
	for (let cz = 0; cz < Z; cz++) { for (let cy = 0; cy < Z; cy++) for (let cx = 0; cx < Z; cx++) {
		let n = 0; for (let e = -1; e < 2; e++) for (let b = -1; b < 2; b++) for (let a = -1; a < 2; a++) { const q = (((cz + e + Z) % Z) * Z * Z + ((cy + b + Z) % Z) * Z + (cx + a + Z) % Z) * 4; nx[n] = a + P[q]; ny[n] = b + P[q + 1]; nz[n] = e + P[q + 2]; ni[n++] = P[q + 3]; }
		for (let k = 0; k < T; k++) for (let j = 0; j < T; j++) for (let i = 0; i < T; i++) {
			const x = (i + .5) / T, y = (j + .5) / T, z = (k + .5) / T; let b1 = 9, m = 0; for (let q = 0; q < 27; q++) { const X = nx[q] - x, Y = ny[q] - y, S = nz[q] - z, l = X * X + Y * Y + S * S; if (l < b1) { b1 = l; m = q; } }
			let r = 9; const ax = nx[m], ay = ny[m], az = nz[m]; for (let q = 0; q < 27; q++) if (q !== m) { const X = nx[q] - ax, Y = ny[q] - ay, S = nz[q] - az, l = Math.sqrt(X * X + Y * Y + S * S), t = (((nx[q] + ax) * .5 - x) * X + ((ny[q] + ay) * .5 - y) * Y + ((nz[q] + az) * .5 - z) * S) / l; if (t < r) r = t; }
			const gx = cx * T + i, gy = cy * T + j, gz = cz * T + k, o = (gz * N * N + gy * N + gx) * 4; d[o] = auf8(Math.sqrt(b1)); d[o + 1] = auf8(r * 1.6); d[o + 2] = ni[m]; d[o + 3] = mische(gx >> 1, gy >> 1, gz >> 1) & 255; } }
		yield (cz + 1) / Z; }
	return d;
}

// Kruemmung je Punkt aus dem Netz: > 0 Kante, < 0 Fuge. Gleiche Orte zaehlen als ein Punkt, damit harte Kanten (doppelte Punkte) gefunden werden
export function kruemmung(p, i, nv) {
	const zu = new Int32Array(nv), kopf = new Int32Array(1 << Math.ceil(Math.log2(nv * 2 + 2))).fill(-1), M = kopf.length - 1, naechst = new Int32Array(nv); let n = 0; const ort = new Float32Array(nv * 3), u = new Int32Array(p.buffer, p.byteOffset, nv * 3);
	for (let k = 0; k < nv; k++) { const a = k * 3, h = mische(u[a], u[a + 1], u[a + 2]) & M; let q = kopf[h]; while (q >= 0 && (ort[q * 3] !== p[a] || ort[q * 3 + 1] !== p[a + 1] || ort[q * 3 + 2] !== p[a + 2])) q = naechst[q]; if (q < 0) { q = n++; ort[q * 3] = p[a]; ort[q * 3 + 1] = p[a + 1]; ort[q * 3 + 2] = p[a + 2]; naechst[q] = kopf[h]; kopf[h] = q; } zu[k] = q; }
	const N = new Float32Array(n * 3), L = new Float32Array(n * 3), len = new Float32Array(n), z = new Float32Array(n);
	for (let t = 0; t < i.length; t += 3) { const a = zu[i[t]], b = zu[i[t + 1]], c = zu[i[t + 2]], A = a * 3, B = b * 3, C = c * 3, ux = ort[B] - ort[A], uy = ort[B + 1] - ort[A + 1], uz = ort[B + 2] - ort[A + 2], vx = ort[C] - ort[A], vy = ort[C + 1] - ort[A + 1], vz = ort[C + 2] - ort[A + 2], x = uy * vz - uz * vy, y = uz * vx - ux * vz, w = ux * vy - uy * vx;
		for (const q of [A, B, C]) { N[q] += x; N[q + 1] += y; N[q + 2] += w; } for (const [f, g] of [[a, b], [b, c], [c, a]]) { const F = f * 3, G = g * 3, dx = ort[G] - ort[F], dy = ort[G + 1] - ort[F + 1], dz = ort[G + 2] - ort[F + 2], l = Math.hypot(dx, dy, dz); if (l < 1e-9) continue; L[F] += dx; L[F + 1] += dy; L[F + 2] += dz; L[G] -= dx; L[G + 1] -= dy; L[G + 2] -= dz; len[f] += l; len[g] += l; z[f]++; z[g]++; } }
	const k = new Float32Array(n), glatt = new Float32Array(n), gz = new Float32Array(n); for (let q = 0; q < n; q++) { const l = Math.hypot(N[q * 3], N[q * 3 + 1], N[q * 3 + 2]); if (l > 0 && len[q] > 0) k[q] = -(L[q * 3] * N[q * 3] + L[q * 3 + 1] * N[q * 3 + 1] + L[q * 3 + 2] * N[q * 3 + 2]) / (l * len[q]); }
	for (let t = 0; t < i.length; t += 3) { const a = zu[i[t]], b = zu[i[t + 1]], c = zu[i[t + 2]], s = k[a] + k[b] + k[c]; glatt[a] += s; glatt[b] += s; glatt[c] += s; gz[a] += 3; gz[b] += 3; gz[c] += 3; }
	const aus = new Float32Array(nv); for (let q = 0; q < nv; q++) { const m = zu[q]; aus[q] = Math.max(-1, Math.min(1, (k[m] * .65 + (gz[m] ? glatt[m] / gz[m] : 0) * .35) * 2.4)); } return aus;
}

export default function koerper(B) {
	const { THREE, renderer } = B, quelle = () => B.quelle, szene = new THREE.Scene(); szene.matrixWorldAutoUpdate = false;
	const netze = new Map(), haeute = new Map(), programme = new Map(), warten = new Set(), pool = []; let benutzt = 0, gruppen = [], geister = [], vorher = new Map(), jetzt = new Map(), zahl = { aufrufe: 0, dreiecke: 0, koerper: 0, knochen: 0, netze: 0, byte: 0 };
	const u = { uKorn: { value: null }, uZelle: { value: null }, uKnochen: { value: null }, uKnochenVor: { value: null }, uZustand: { value: null }, uKZeit: { value: 0 } };

	// ---------------------------------------------------------------- Tafeln: Knochen (dieses und voriges Bild), Zustaende
	const tafel = (breite, hoehe) => { const t = new THREE.DataTexture(new Float32Array(breite * hoehe * 4), breite, hoehe, THREE.RGBAFormat, THREE.FloatType); t.minFilter = t.magFilter = THREE.NearestFilter; t.generateMipmaps = false; t.needsUpdate = true; return t; };
	let kn = [tafel(ZEILE * 3, 2), tafel(ZEILE * 3, 2)], zt = tafel(8, 64);
	const gross = (t, breite, zeilen) => { let h = t.image.height; if (zeilen <= h) return t; while (h < zeilen) h *= 2; const n = tafel(breite, h); n.image.data.set(t.image.data); t.dispose(); return n; };

	// ---------------------------------------------------------------- Netze
	function stufe(n) {
		const nv = n.nv ?? n.v.byteLength / (n.stride ?? 36), s = n.stride ?? 36, D = new DataView(n.v.buffer, n.v.byteOffset, n.v.byteLength), p = new Float32Array(nv * 3), nr = new Int8Array(nv * 4), uv = new Float32Array(nv * 2), c = new Uint8Array(nv * 4), b = new Uint8Array(nv * 4), w = new Uint8Array(nv * 4);
		for (let k = 0, o = 0; k < nv; k++, o += s) { p[k * 3] = D.getFloat32(o, true); p[k * 3 + 1] = D.getFloat32(o + 4, true); p[k * 3 + 2] = D.getFloat32(o + 8, true); for (let e = 0; e < 3; e++) nr[k * 4 + e] = D.getInt8(o + 12 + e); uv[k * 2] = D.getFloat32(o + 16, true); uv[k * 2 + 1] = D.getFloat32(o + 20, true); for (let e = 0; e < 4; e++) { c[k * 4 + e] = D.getUint8(o + 24 + e); b[k * 4 + e] = D.getUint8(o + 28 + e); w[k * 4 + e] = D.getUint8(o + 32 + e); } }
		const kr = kruemmung(p, n.i, nv); let lo = 1e9, hi = -1e9; for (let k = 0; k < nv; k++) { nr[k * 4 + 3] = Math.round(kr[k] * 127); const z = p[k * 3 + 2]; if (z < lo) lo = z; if (z > hi) hi = z; }
		const A = (a, z, norm) => new THREE.BufferAttribute(a, z, norm), at = { position: A(p, 3, false), nrm: A(nr, 4, true), uv: A(uv, 2, false), col: A(c, 4, true), bein: A(b, 4, false), last: A(w, 4, true) }, index = A(nv < 65536 ? new Uint16Array(n.i) : n.i, 1, false);
		const teile = n.teile.map(([mat, first, count, look]) => { const g = new THREE.InstancedBufferGeometry(); for (const k in at) g.setAttribute(k, at[k]); g.setIndex(index); g.setDrawRange(first, count); g.instanceCount = 1; return { mat, look, count, g }; });
		return { upTo: n.upTo ?? 1e9, teile, lo, hi, byte: nv * 36 + index.array.byteLength };
	}
	function weg(m) { for (const s of m.stufen) for (const t of s.teile) t.g.dispose(); }
	function netz(art, platz) {
		const k = art + platz, rev = quelle().netzstand(art, platz); let m = netze.get(k); if (m && m.rev === rev) return m; if (m) { weg(m); netze.delete(k); } if (!rev) return null;
		m = { rev, id: '', skin: '', stufen: [], lo: 1e9, hi: -1e9, k }; for (let s = 0; s < 8; s++) { const n = quelle().netz(art, platz, s); if (!n) break; m.id = n.id; m.skin = n.skin || ''; const st = stufe(n); m.stufen.push(st); if (!s) { m.lo = st.lo; m.hi = st.hi; } } if (!m.stufen.length) return null; m.stufen.at(-1).upTo = 1e9; haut(m.skin); netze.set(k, m); return m;
	}

	// ---------------------------------------------------------------- Hautdateien und Programme
	function haut(name) { // { text, loch, lift, fell (Bitmaske der Fassungen mit Fell), doppelt } oder null, solange sie laedt
		const k = name || 'leer'; if (haeute.has(k)) return haeute.get(k).fertig; const h = { fertig: null }; haeute.set(k, h);
		const p = h.p = Promise.all(k.split('+').map(n => B.text(`bild/haut/${n}.glsl`))).then(teile => (teile.length > 1 ? '#define HAUT_FOLGT\n' : '') + teile.join('\n')).then(text => { /* «a+b»: b fuehrt, a bringt Stoffe dazu */ h.fertig = { name: k, text, loch: /^\s*#define SKIN_LOCH/m.test(text), lift: /^\s*#define SKIN_LIFT/m.test(text), fell: +(/^\s*#define SKIN_FELL (\d+)/m.exec(text)?.[1] ?? 0), doppelt: /^\s*#define SKIN_DOPPELT/m.test(text), dual: /^\s*#define SKIN_DUAL/m.test(text) }; }).catch(e => { console.warn(`Hautdatei ${k} fehlt: ${e.message}`); h.fertig = haeute.get('leer')?.fertig ?? null; }).finally(() => warten.delete(p)); warten.add(p); return null;
	}
	let zuletzt = null; // Programm der letzten Anfrage, damit man darauf warten kann
	function programm(h, art, mat) { // art: farbe, tiefe, loch (Tiefe mit Loechern), schale, geist
		const eigen = h.name !== 'leer', beide = h.doppelt || BEIDSEITIG.has(mat), k = `${h.name}|${eigen ? '' : mat}|${art}|${beide}`; let q = zuletzt = programme.get(k); if (q) return q.fertig ? q.m : null;
		const defs = { REIHEN, BEWEGT: 1, ...(eigen ? {} : { MAT_FEST: mat }), ...(beide ? { DOPPELT: 1 } : {}), ...(h.lift || h.fell ? { HAUT_ECKEN: 1 } : {}), ...(h.dual ? { DUAL: 1 } : {}), ...(art === 'loch' ? { LOCH: 1 } : {}), ...(art === 'schale' ? { SCHALEN: B.guete?.schalen ?? 14 } : {}), ...(art === 'geist' ? { GEIST: 1 } : {}) }, tief = art === 'tiefe' || art === 'loch';
		if (tief) { defs.BEWEGT = false; defs.TEMPO = false; }
		const m = B.stoff({ name: `haut ${k}`, ecken: '#include <koerper>', farbe: art === 'tiefe' ? undefined : '#include <koerper>', bausteine: { hautdatei: h.text }, defines: defs, mischung: tief ? 'tiefe' : art === 'geist' ? 'schein' : 'fest', seite: beide || art === 'geist' ? 'beide' : 'vorn', voll: false, uniforms: { ...u, uReihe: { value: new Int32Array(REIHEN) }, uMat: { value: 0 }, uLook: { value: 0 } } });
		q = zuletzt = { m, fertig: false, von: performance.now(), bis: 0 }; programme.set(k, q); const p = q.p = (B.uebersetze ? B.uebersetze([m]) : renderer.compileAsync(new THREE.Mesh(new THREE.BufferGeometry(), m), new THREE.Camera())).then(() => { q.fertig = true; q.bis = performance.now(); }).catch(e => { console.error(`Haut ${k}:`, e); }).finally(() => warten.delete(p)); warten.add(p); return null;
	}
	const ruhig = () => warten.size === 0; // Achtung: zwischen Hautdatei und Programm liegt ein Bild. Wer ein Bild ablegen will, zeichnet, wartet und zeichnet, bis es nach dem Zeichnen noch gilt
	const MENSCH = new Set(['figur', 'kleid', 'haar']); // zeigen auch beidseitige Teile: Tuch, Wimpern
	// Haut und Programme vor dem ersten Anblick bauen, sonst fehlt ein Koerper, bis die Karte fertig ist. Eines nach dem andern, spiel.js ruft es nach dem ersten Bild
	async function vorheizen(name) {
		const k = name || 'leer'; haut(k); await haeute.get(k).p; const h = haut(k); if (!h) return; const felle = h.fell && (B.guete?.schalen ?? 14) > 0;
		for (const art of ['farbe', h.loch ? 'loch' : 'tiefe', ...(felle ? ['schale'] : [])]) for (const mat of (h.fell || MENSCH.has(k)) && art !== 'schale' ? [0, 29] : [art === 'schale' ? 29 : 0]) if (!programm(h, art, mat)) await zuletzt.p;
	}

	// ---------------------------------------------------------------- Ein Bild vorbereiten
	let zeilen = 0, beine = 0; const gleich = (a, b) => a && b && a.netz === b.netz && a.n === b.n;
	function zeile(f, k0, vor, m, mass, saat, deck, tint, arg, rimC) { const z = zeilen++; zt = gross(zt, 8, zeilen); const d = zt.image.data, o = z * 32; d[o] = k0; d[o + 1] = vor; d[o + 2] = mass; d[o + 3] = saat; d.set(tint, o + 4); d[o + 8] = f.glow; d[o + 9] = f.flash; d[o + 10] = f.frost; d[o + 11] = f.burn; d[o + 12] = f.wet; d[o + 13] = f.dissolve; d[o + 14] = f.rim; d[o + 15] = deck; d.set(rimC, o + 16); d.set(arg, o + 20); d[o + 24] = m.lo; d[o + 25] = Math.max(1e-3, m.hi - m.lo); d[o + 26] = Math.max(.05, (m.hi - m.lo) * .5); d[o + 27] = 0; return z; }
	function beinplatz(q, ab, n) { const t = beine; beine += n; const z = Math.ceil(beine / ZEILE); if (z > kn[0].image.height) kn[0] = gross(kn[0], ZEILE * 3, z); kn[0].image.data.set(ab || n * 12 !== q.length ? q.subarray(ab, ab + n * 12) : q, t * 12); return t; }
	const lies = (L, n) => { const e = L.feld[n]; return e ? e[0] >> 2 : 0; };
	function zustand(L, o) { const F = L.f32, g = n => F[o + lies(L, n)], h = n => { const a = o + lies(L, n); return F.subarray(a, a + L.feld[n][2]); }; return { glow: g('glow'), flash: g('flash'), frost: g('frost'), burn: g('burn'), wet: g('wet'), dissolve: g('dissolve'), rim: g('rim'), tint: h('tint'), arg: h('arg'), rimC: h('rimC'), shadow: L.u8[(o + 0) * 4 + (L.feld.shadow?.[0] ?? 0)] !== 0 || !L.feld.shadow }; }
	const massAus = b => Math.cbrt(Math.abs(b[0] * (b[5] * b[10] - b[6] * b[9]) - b[1] * (b[4] * b[10] - b[6] * b[8]) + b[2] * (b[4] * b[9] - b[5] * b[8]))) || 1, saatAus = k => mische(k, 3, 7) / 4294967296;

	function auftritt(gr, m, f, k0, n, key, mid, r, mass, F, netzK) {
		const auge = F.kopf.eye, d0 = Math.hypot(mid[0] - auge[0], mid[1] - auge[1], mid[2] - auge[2]), d = d0 * F.weite * (B.guete?.stufen ?? 1), alt = vorher.get(key), vor = key && !F.sprung && gleich(alt, { netz: m.k, n }) ? alt.k0 : -1; if (key) jetzt.set(key, { netz: m.k, n, k0 }); const sieht = B.ohneVerdeckung ? null : B.quelle.sieht, sichtbar = F.sicht(mid, r) && (!sieht || d0 < 8 + r || !!sieht(mid[0] - r, mid[1] - r, mid[2] - r, mid[0] + r, mid[1] + r, mid[2] + r)), loch = f.dissolve > 0 || f.tint[3] < .995;
		let s = 0; while (s < m.stufen.length - 1 && d > m.stufen[s].upTo) s++; const nimm = (s, deck) => { const k = m.k + ':' + s; let g = gr.get(k); if (!g) gr.set(k, g = { m, s: m.stufen[s], h: haut(m.skin), a: [], loch: false }); g.a.push({ z: zeile(f, k0, vor, m, mass, saatAus(key), deck, f.tint, f.arg, f.rimC), mid: [mid[0], mid[1], mid[2]], r, sichtbar, schatten: f.shadow, nah: d0 * F.weite < 7 * Math.max(.4, r) }); g.loch ||= loch || deck !== 0; };
		const e = m.stufen[s].upTo, v = s ? m.stufen[s - 1].upTo : 0, band = .08; if (s && d < v * (1 + band)) { const t = (d - v) / (v * band); nimm(s, Math.max(.02, t)); nimm(s - 1, -Math.max(.02, 1 - t)); } else nimm(s, 0); void e; return { m, s };
	}
	function bild(F) {
		F.weite ??= Math.tan((F.kamera?.fov ?? 50) * Math.PI / 360) / Math.tan(Math.PI / 6); u.uKZeit.value = F.kopf.time?.[0] ?? F.zeit ?? 0; [kn[0], kn[1]] = [kn[1], kn[0]]; [vorher, jetzt] = [jetzt, vorher]; jetzt.clear(); zeilen = 0; beine = 0; const gr = new Map(), Q = quelle(), K = Q.liste('bone'), L = Q.liste('body'), S = Q.liste('prop'), G = Q.liste('ghost'), wer = [];
		const hole = (L, art) => { const l = []; for (let j = 0; j < L.n; j++) { const p = L.i32[(j * L.stride >> 2) + lies(L, 'mesh')]; l.push(p < 0 ? null : netz(art, p)); } return l; }, haeuteDa = hole(L, 'skin'), teileDa = hole(S, 'prop'); // zuerst alle Netze: dabei kann der Speicher des Kerns wachsen, und Teilstuecke seiner Listen waeren danach leer
		for (let j = 0; j < L.n; j++) { const o = j * L.stride >> 2, m = haeuteDa[j]; if (!m) { wer.push(null); continue; } const b0 = L.u32[o + lies(L, 'bone0')], n = L.u32[o + lies(L, 'bones')], q = K.f32.subarray(b0 * 12, (b0 + n) * 12), k0 = beinplatz(q, 0, n), a = o + lies(L, 'mid'), f = zustand(L, o), r = L.f32[o + lies(L, 'radius')]; wer.push({ ...auftritt(gr, m, f, k0, n, L.u32[o + lies(L, 'key')], L.f32.subarray(a, a + 3), r, massAus(q), F), q, r, mid: L.f32.slice(a, a + 3) }); }
		for (let j = 0; j < S.n; j++) { const o = j * S.stride >> 2, m = teileDa[j]; if (!m) continue; const a = o + lies(S, 'm'), q = S.f32.subarray(a, a + 12), k0 = beinplatz(q, 0, 1), mass = massAus(q), g = m.kugel ??= kugel(m), mid = [q[0] * g[0] + q[1] * g[1] + q[2] * g[2] + q[3], q[4] * g[0] + q[5] * g[1] + q[6] * g[2] + q[7], q[8] * g[0] + q[9] * g[1] + q[10] * g[2] + q[11]]; auftritt(gr, m, zustand(S, o), k0, 1, S.u32[o + lies(S, 'key')], mid, g[3] * mass * 1.05, mass, F); }
		// Nachbilder: eingefrorene Knochen, altern hier
		for (let j = 0; j < G.n; j++) { const o = j * G.stride >> 2, w = wer[G.u32[o + lies(G, 'body')]]; if (!w) continue; const c = G.u32[o + lies(G, 'c')], q = x => (x / 255) ** 2; geister.push({ m: w.m, s: Math.min(w.s + 0, w.m.stufen.length - 1), q: w.q.slice(), t: 0, life: Math.max(.02, G.f32[o + lies(G, 'life')]), glow: G.f32[o + lies(G, 'glow')], c: [q(c & 255), q(c >> 8 & 255), q(c >> 16 & 255), (c >>> 24) / 255], look: G.u32[o + lies(G, 'look')], mid: w.mid, r: w.r, neu: true }); }
		if (geister.length > GEISTER) geister.splice(0, geister.length - GEISTER); const dt = F.sprung ? 0 : F.dt ?? 0; geister = geister.filter(g => { if (!g.neu) g.t += dt; g.neu = false; return g.t < g.life && netze.get(g.m.k) === g.m; }); const nichts = { glow: 0, flash: 0, frost: 0, burn: 0, wet: 0, dissolve: 0, rim: 0 };
		const gg = []; for (const g of geister) if (F.sicht(g.mid, g.r)) { const n = g.q.length / 12, mass = massAus(g.q); gg.push({ m: g.m, s: g.m.stufen[g.s], h: haut(g.m.skin), a: [{ z: zeile(nichts, beinplatz(g.q, 0, n), -1, g.m, mass, 0, 0, g.c, [.004 * mass * (g.m.hi - g.m.lo), g.t / g.life, g.glow, g.look], [0, 0, 0]), sichtbar: true }] }); }
		gruppen = [...gr.values()]; gruppen.geister = gg; kn[0].needsUpdate = zt.needsUpdate = true; u.uKnochen.value = kn[0]; u.uKnochenVor.value = kn[1]; u.uZustand.value = zt;
		for (const [k, m] of netze) if (Q.netzstand(k.replace(/\d+$/, ''), +/\d+$/.exec(k)[0]) !== m.rev) { weg(m); netze.delete(k); }
		zahl = { aufrufe: 0, dreiecke: 0, koerper: L.n + S.n, knochen: beine, netze: netze.size, byte: beine * 48 + zeilen * 128 };
	}
	const kugel = m => { const p = m.stufen[0].teile[0]?.g.attributes.position.array ?? [0, 0, 0], lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; for (let k = 0; k < p.length; k++) { const e = k % 3; if (p[k] < lo[e]) lo[e] = p[k]; if (p[k] > hi[e]) hi[e] = p[k]; } return [(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2, Math.hypot(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) / 2]; };

	// ---------------------------------------------------------------- Zeichnen
	const vorZeichnen = function (r, s, k, g, m) { const w = m.uniforms; w.uReihe.value = this.reihe; w.uMat.value = this.teil.mat; w.uLook.value = this.teil.look; m.uniformsNeedUpdate = true; g.instanceCount = this.mal; };
	function stelle(t, m, reihe, n, mal) { let o = pool[benutzt]; if (!o) { o = new THREE.Mesh(t.g, m); o.frustumCulled = false; o.matrixAutoUpdate = false; o.onBeforeRender = vorZeichnen; o.reihe = new Int32Array(REIHEN); pool.push(o); } benutzt++; o.geometry = t.g; o.material = m; o.teil = t; o.mal = n * mal; o.reihe.set(reihe); o.renderOrder = benutzt; szene.children.push(o); zahl.aufrufe++; zahl.dreiecke += t.count / 3 * n * mal; }
	const farbhaut = (h, mat, ersatz) => programm(h, 'farbe', mat) ? h : ersatz && h !== ersatz && mat !== 29 && programm(ersatz, 'farbe', mat) ? ersatz : null; // mit welcher Haut der Teil jetzt Farbe bekommt
	function zeichne(P, liste, art, wahl, vorlauf = false) { // vorlauf: Tiefe fuer die Farbe danach. Nur was gleich auch Farbe bekommt, und mit derselben Haut: sonst steht ein schwarzer Umriss im Bild, bis das Programm uebersetzt ist
		benutzt = 0; szene.children.length = 0; const ersatz = haut('leer');
		for (const g of liste) { const z = []; for (const a of g.a) if (wahl(a)) z.push(a.z); if (!z.length) continue; const h = g.h ?? (g.h = haut(g.m.skin)) ?? ersatz; if (!h) continue;
			for (const t of g.s.teile) { const a = art === 'tiefe' && (g.loch || h.loch) ? 'loch' : art; let m, mal = 1; if (art === 'schale') { if (t.mat !== 29 || !(h.fell >> t.look & 1)) continue; mal = B.guete?.schalen ?? 14; } const e = art === 'farbe' || vorlauf ? farbhaut(h, t.mat, ersatz) : h; m = e && programm(e, a, t.mat); if (!m) continue; for (let k = 0; k < z.length; k += REIHEN) stelle(t, m, z.slice(k, k + REIHEN), Math.min(REIHEN, z.length - k), mal); } }
		if (benutzt) renderer.render(szene, P.kamera); szene.children.length = 0;
	}
	return {
		name: 'koerper', u, messwerte: () => zahl, ruhig, stand: () => ({ laedt: warten.size, haeute: [...haeute].map(([k, h]) => k + (h.fertig ? '' : ' (laedt)')), programme: [...programme].map(([k, q]) => [k, Math.round(q.von), Math.round(q.bis)]) }), async bereit() { while (warten.size) await Promise.allSettled([...warten]); },
		async laden(melde) {
			const mach = async (gen, N, von, bis, name) => { let r = { value: await rechne(name) }; if (!r.value) while (!(r = gen.next()).done) { melde?.(von + (bis - von) * r.value); await new Promise(f => setTimeout(f)); } const t = new THREE.Data3DTexture(r.value, N, N, N); t.format = THREE.RGBAFormat; t.type = THREE.UnsignedByteType; t.wrapS = t.wrapT = t.wrapR = THREE.RepeatWrapping; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter; t.generateMipmaps = true; t.unpackAlignment = 1; t.needsUpdate = true; return t; };
			if (!u.uKorn.value) { u.uKorn.value = await mach(kornTafel(64), 64, 0, .2, 'korn'); u.uZelle.value = await mach(zellTafel(128), 128, .2, .9, 'zelle'); } for (const n of ['stoffbuch', 'zustand', 'koerper']) await B.baustein?.(n); haut('leer'); await Promise.allSettled([...warten]); melde?.(1);
		},
		bild,
		vorheizen,
		schatten(P) { zeichne(P, gruppen, 'tiefe', a => a.schatten && P.sicht(a.mid, a.r)); },
		tiefe(P) { zeichne(P, gruppen, 'tiefe', a => a.sichtbar, true); },
		fest(P) { zeichne(P, gruppen, 'farbe', a => a.sichtbar); if ((B.guete?.schalen ?? 14) > 0) zeichne(P, gruppen, 'schale', a => a.sichtbar && a.nah); },
		effekte(P) { if (gruppen.geister?.length) zeichne(P, gruppen.geister, 'geist', () => true); },
		frei() { for (const m of netze.values()) weg(m); netze.clear(); for (const q of programme.values()) q.m.dispose(); programme.clear(); for (const t of [...kn, zt, u.uKorn.value, u.uZelle.value]) t?.dispose(); u.uKorn.value = u.uZelle.value = null; geister = []; },
	};
}
