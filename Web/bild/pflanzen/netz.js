// Kernnetze fuer den Pflanzenzeichner aufbereiten. Reine Rechnung ohne three und ohne WebGL, laeuft auch in Node (Tests/pflanzennetz.mjs).
//   kraut   Halme, Blumen, Farn: Teile nach Rang geordnet. Ein Anfangsstueck der Dreiecke ist dieselbe Pflanze mit weniger, dafuer breiteren Halmen
//   laub    Blattkarten mit Verdeckung und weichen Normalen aus der Dichte der Krone, dazu die ausgeduennte Fassung mit gleicher Deckung
//   rinde   Rohre und Balken, dazu die Fassung mit weniger Kanten ohne duenne Zweige
// Eingang ist immer die Ecke des Kerns: 28 Byte, Ort 3 x f32, uv 2 x f32, Normale 4 x i8, Farbe 4 x u8 (Wurzel mal .8).

export const zufall = n => { n = Math.imul(n ^ (n >>> 15), 0x2C1B3C6D); n = Math.imul(n ^ (n >>> 12), 0x297A2D39); return ((n ^ (n >>> 15)) >>> 8) / 16777216; };
export function lies(ecken, index) { // -> { n, p, uv, nrm, c, i }
	const u8 = ecken instanceof Uint8Array ? ecken : new Uint8Array(ecken.buffer, ecken.byteOffset, ecken.byteLength), n = u8.byteLength / 28 | 0, d = new DataView(u8.buffer, u8.byteOffset, u8.byteLength);
	const p = new Float32Array(n * 3), uv = new Float32Array(n * 2), nrm = new Float32Array(n * 3), c = new Uint8Array(n * 4);
	for (let k = 0, o = 0; k < n; ++k, o += 28) { for (let q = 0; q < 3; ++q) { p[k * 3 + q] = d.getFloat32(o + q * 4, true); nrm[k * 3 + q] = d.getInt8(o + 20 + q) / 127; } uv[k * 2] = d.getFloat32(o + 12, true); uv[k * 2 + 1] = d.getFloat32(o + 16, true); for (let q = 0; q < 4; ++q) c[k * 4 + q] = u8[o + 24 + q]; }
	return { n, p, uv, nrm, c, i: index instanceof Uint32Array ? index : Uint32Array.from(index) };
}
// Zusammenhaengende Teile. fein: Ecken naeher als das gelten als eine (Bluetenblaetter haengen nur ueber den Ort an ihrem Stiel)
export function teile(m, fein = 0) {
	const v = new Int32Array(m.n).map((_, k) => k), f = a => { while (v[a] !== a) { v[a] = v[v[a]]; a = v[a]; } return a; }, z = (a, b) => { a = f(a); b = f(b); if (a !== b) v[Math.max(a, b)] = Math.min(a, b); };
	for (let k = 0; k < m.i.length; k += 3) { z(m.i[k], m.i[k + 1]); z(m.i[k], m.i[k + 2]); }
	if (fein > 0) { const g = new Map(); for (let k = 0; k < m.n; ++k) { const s = Math.round(m.p[k * 3] / fein) + ',' + Math.round(m.p[k * 3 + 1] / fein) + ',' + Math.round(m.p[k * 3 + 2] / fein), o = g.get(s); if (o === undefined) g.set(s, k); else z(o, k); } }
	const nr = new Map(), out = []; for (let k = 0; k < m.n; ++k) { const r = f(k); let t = nr.get(r); if (t === undefined) { nr.set(r, t = out.length); out.push({ v: [], i: [] }); } out[t].v.push(k); }
	for (let k = 0; k < m.i.length; k += 3) out[nr.get(f(m.i[k]))].i.push(m.i[k], m.i[k + 1], m.i[k + 2]);
	return out.filter(t => t.i.length);
}
const linear = b => (b / 204) ** 2, gepackt = x => Math.max(0, Math.min(255, Math.round(Math.sqrt(Math.max(0, x)) * 204)));

// ---------------------------------------------------------------- Kraut
// Ecke 36 Byte: Mitte 3 x f32, Seite 3 x i16 (0.1 mm) + Art u8 + Rang u8n, Fuss 2 x f32, Normale 3 x i8 + Hoehenanteil i8, Farbe 4 x u8
export const KRAUT = { byte: 36, mitte: 0, seite: 12, art: 18, rang: 19, fuss: 20, nrm: 28, farbe: 32 };
export const RANG = [1, .36, .2]; // Anteil der Halme je Feinheit; dieselben Zahlen stehen als defines im Eckenprogramm
function schreibeKraut(E, I) {
	const b = new ArrayBuffer(E.length * KRAUT.byte), d = new DataView(b);
	E.forEach((e, k) => { const o = k * KRAUT.byte; for (let q = 0; q < 3; ++q) { d.setFloat32(o + q * 4, e.m[q], true); d.setInt16(o + 12 + q * 2, Math.max(-32767, Math.min(32767, Math.round(e.s[q] * 1e4))), true); d.setInt8(o + 28 + q, Math.round(e.n[q] * 127)); }
		d.setUint8(o + 18, e.art); d.setUint8(o + 19, Math.round(e.r * 255)); d.setFloat32(o + 20, e.f[0], true); d.setFloat32(o + 24, e.f[1], true); d.setInt8(o + 31, Math.round(e.t * 127)); for (let q = 0; q < 4; ++q) d.setUint8(o + 32 + q, e.c[q]); });
	return { ecken: new Uint8Array(b), n: E.length, index: E.length < 65536 ? Uint16Array.from(I) : Uint32Array.from(I) };
}
export function kraut(m, fein) { // m: Netz im Stoff Grass, fein: fertige Netze der Feinheit 1 (Flora.h) oder nichts. -> { ecken, index, stufen: [{first,count}] x 3, r, h, gross }
	const T = teile(m, 1e-3), P = k => [m.p[k * 3], m.p[k * 3 + 1], m.p[k * 3 + 2]], C = k => [m.c[k * 4], m.c[k * 4 + 1], m.c[k * 4 + 2], m.c[k * 4 + 3]], N = k => [m.nrm[k * 3], m.nrm[k * 3 + 1], m.nrm[k * 3 + 2]];
	let r = 0, h = 0; for (let k = 0; k < m.n; ++k) { r = Math.max(r, Math.hypot(m.p[k * 3], m.p[k * 3 + 1])); h = Math.max(h, m.p[k * 3 + 2]); }
	T.forEach((t, k) => { let lo = 0, hi = 0; t.v.forEach((q, j) => { if (m.p[q * 3 + 2] < m.p[t.v[lo] * 3 + 2]) lo = j; if (m.p[q * 3 + 2] > m.p[t.v[hi] * 3 + 2]) hi = j; }); t.fuss = P(t.v[lo]); t.spitze = P(t.v[hi]); t.h = t.spitze[2] - t.fuss[2];
		t.halm = t.v.length >= 4 && t.i.length / 3 === t.v.length - 2 && t.v.every((q, j) => Math.abs(m.uv[q * 2] - (t.v.length % 2 && j === t.v.length - 1 ? .5 : j & 1)) < .01); /* ungerade: blade in Grow.cpp, oben eine einzelne Spitze mit uv .5 */ // Reihen aus linker und rechter Ecke
		t.w = t.h * (.75 + .5 * zufall(k * 7919 + m.n)); });
	// Rang: hohe Halme zuerst, aber rundum verteilt. Blumen bilden eine eigene Reihe, damit sie in der Ferne nicht als erste verschwinden
	const reihe = L => { const w = [0, 0, 0, 0]; L.sort((a, b) => b.w - a.w); const out = []; while (L.length) { let b = 0, bw = -1e9; L.forEach((t, k) => { const q = (t.spitze[0] > 0 ? 1 : 0) + (t.spitze[1] > 0 ? 2 : 0), v = t.w - h * .5 * w[q]; if (v > bw) { bw = v; b = k; } }); const t = L.splice(b, 1)[0]; ++w[(t.spitze[0] > 0 ? 1 : 0) + (t.spitze[1] > 0 ? 2 : 0)]; out.push(t); } out.forEach((t, k) => t.r = k / out.length); return out; };
	const halme = reihe(T.filter(t => t.halm)), rest = reihe(T.filter(t => !t.halm)); const E = [], S = [[], [], []];
	const ecke = (t, m_, s, n, hoch, c, art) => { E.push({ m: m_, s, n, t: Math.max(0, Math.min(1, hoch)), c, f: t.fuss, r: Math.min(.999, t.r), art }); return E.length - 1; };
	const erste = new Map(), I0 = t => erste.get(t);
	for (const t of halme) {
		const R = Math.ceil(t.v.length / 2), id = []; for (let j = 0; j < R; ++j) { const a = P(t.v[j * 2]), b = P(t.v[Math.min(j * 2 + 1, t.v.length - 1)]), mi = [0, 1, 2].map(q => (a[q] + b[q]) / 2), se = [0, 1, 2].map(q => (b[q] - a[q]) / 2), hoch = m.uv[t.v[j * 2] * 2 + 1], c = C(t.v[j * 2]), n = N(t.v[j * 2]);
			if (j < R - 1) id.push([ecke(t, mi, se.map(q => -q), n, hoch, c, 0), ecke(t, mi, se, n, hoch, c, 1)]); else id.push([ecke(t, mi, [0, 0, 0], n, hoch, c, 2)]); }
		const zug = (reihen, S_) => { for (let j = 0; j + 1 < reihen.length; ++j) { const a = id[reihen[j]], b = id[reihen[j + 1]]; if (b.length === 2) S_.push(a[0], a[1], b[1], a[0], b[1], b[0]); else S_.push(a[0], a[1], b[0]); } };
		erste.set(t, id[0][0]); zug([...Array(R).keys()], S[0]); if (t.r < RANG[1]) zug(R > 3 ? [0, Math.round((R - 1) * .55), R - 1] : [...Array(R).keys()], S[1]); if (t.r < RANG[2]) zug([0, R - 1], S[2]);
	}
	if (halme.length >= 24 || (halme.length >= 6 && halme.some(t => t.v.length % 2 === 0))) { // Unterwuchs: kurze Halme aus je einem Dreieck fuellen die Luecken zwischen den Bueschen. Ihr Fuss folgt im Eckenprogramm dem Hang
		const n = 34, w0 = halme.reduce((s, t) => s + Math.hypot(...E[I0(t)].s) / 1, 0) / halme.length; for (let k = 0; k < n; ++k) { const z = q => zufall(k * 97 + q * 13 + m.n), a = k * 2.39996 + z(1), R = .52 * Math.sqrt((k + .5) / n) * (.8 + .4 * z(2)), H = h * (.30 + .38 * z(3)), d = z(4) * 6.283, b = Math.max(.0035, w0 * (.50 + .35 * z(5))), v = halme[Math.floor(z(6) * halme.length)], f = [Math.cos(a) * R, Math.sin(a) * R, 0], le = z(7) * 6.283, ne = H * (.15 + .4 * z(8)), s = [Math.cos(d) * b, Math.sin(d) * b, 0], nr = [-Math.sin(d), Math.cos(d), .25], t = { fuss: f, r: .2 + .799 * ((k * 7 % n) + .5) / n }, cu = C(v.v[0]), co = C(v.v[v.v.length - 1]).map((x, j) => (j < 3 ? Math.round(x * .28 + cu[j] * .72) : x));
			const e = [ecke(t, f, s.map(x => -x), nr, 0, cu, 0), ecke(t, f, s, nr, 0, cu, 1), ecke(t, [f[0] + Math.cos(le) * ne, f[1] + Math.sin(le) * ne, H], [0, 0, 0], nr, .62, co, 2)]; S[0].push(...e); if (t.r < RANG[1]) S[1].push(...e); r = Math.max(r, R + ne); } }
	for (const t of rest) {
		const nah = new Map(), l = Math.max(1e-3, Math.hypot(...[0, 1, 2].map(q => t.spitze[q] - t.fuss[q]))), ax = [0, 1, 2].map(q => (t.spitze[q] - t.fuss[q]) / l); const blume = t.v.length >= 12 && !t.v.some(q => Math.abs(m.uv[q * 2] - .5) < .01) && t.v.some(q => Math.abs(P(q)[2] - t.spitze[2]) < .03 && Math.hypot(P(q)[0] - t.spitze[0], P(q)[1] - t.spitze[1]) > .01) && t.v.filter(q => P(q)[2] < t.fuss[2] + .5 * l).length <= 4;
		const rispe = !blume && t.v.length >= 12 && t.v.filter(q => Math.abs(m.uv[q * 2] - .5) < .01).length > t.v.length * .7, kopf = blume ? (() => { const o = [0, 0, 0]; let n = 0; for (const q of t.v) if (P(q)[2] > t.fuss[2] + .6 * l) { P(q).forEach((x, j) => o[j] += x); ++n; } return o.map(x => x / n); })() : null;
		for (const q of t.v) { const p = P(q), s = (p[0] - t.fuss[0]) * ax[0] + (p[1] - t.fuss[1]) * ax[1] + (p[2] - t.fuss[2]) * ax[2]; const oben = blume && p[2] > t.fuss[2] + .6 * l; const mi = oben ? kopf : [0, 1, 2].map(j => t.fuss[j] + ax[j] * s); nah.set(q, ecke(t, mi, p.map((x, j) => x - mi[j]), N(q), blume ? (oben ? 1 : 0) : Math.max(m.c[q * 4 + 3] / 255, 0), C(q), oben ? 4 : rispe ? 7 : 3)); }
		if (blume) { // der Stiel ist ein eigener Halm mit Mindestbreite im Bild, sonst schwebt die Bluete. Kopf und Rang teilt er mit ihr
			const oben = q => P(q)[2] > t.fuss[2] + .6 * l; for (let k = 0; k < t.i.length; k += 3) { const d = [t.i[k], t.i[k + 1], t.i[k + 2]]; if (d.every(oben)) S[0].push(...d.map(q => nah.get(q))); }
			const w = zufall(E.length + 7) * 6.283, s = [Math.cos(w) * .0034, Math.sin(w) * .0034, 0], n = [-Math.sin(w), Math.cos(w), .3], cu = C(t.v.find(q => !oben(q)) ?? t.v[0]), co = halme.length ? C(halme[Math.floor(zufall(E.length) * halme.length)].v.at(-1)) : cu, bauch = [(kopf[0] - t.fuss[0]) * .30, (kopf[1] - t.fuss[1]) * .30], z = [t.fuss, [t.fuss[0] + bauch[0], t.fuss[1] + bauch[1], t.fuss[2] + (kopf[2] - t.fuss[2]) * .55], kopf];
			const e = z.map((m_, j) => { const c = cu.map((x, q) => Math.round(x + (co[q] - x) * j * .4)), h_ = [0, .55, 1][j], g = 1 - .2 * j; return [ecke(t, m_, s.map(x => -x * g), n, h_, c, 5), ecke(t, m_, s.map(x => x * g), n, h_, c, 6)]; }), zug = (a, b) => [a[0], a[1], b[1], a[0], b[1], b[0]];
			S[0].push(...zug(e[0], e[1]), ...zug(e[1], e[2])); if (t.r < .8) S[1].push(...zug(e[0], e[2]));
		} else S[0].push(...t.i.map(q => nah.get(q)));
		if (blume) { // Bluete in der Ferne: Raute in der mittleren Farbe der Blaetter, dazu der Stiel
			const col = [0, 0, 0]; let n = 0, R = 0; for (const q of t.v) { const p = P(q); if (p[2] <= t.fuss[2] + .6 * l) continue; const a = Math.hypot(p[0] - kopf[0], p[1] - kopf[1]); R = Math.max(R, a); if (a > .012) { for (let j = 0; j < 3; ++j) col[j] += linear(m.c[q * 4 + j]); ++n; } } const c = [...col.map(x => gepackt(x / Math.max(1, n))), 255];
			const w = zufall(E.length) * 6.283, e = [0, 1, 2, 3].map(j => { const a = w + j * Math.PI / 2, k = j & 1 ? .62 : .95; return ecke(t, kopf, [Math.cos(a) * R * k, Math.sin(a) * R * k, j & 1 ? .006 : -.004], [0, 0, 1], 1, c, 4); });
			for (const s of [1, 2]) if (t.r < (s === 1 ? .8 : .5)) S[s].push(e[0], e[1], e[2], e[0], e[2], e[3]);
		} else if (rispe) { /* nur nah: in der Ferne bleibt die Wiese ruhig gruen */ } else { if (t.r < Math.max(RANG[1], 1.01 / rest.length)) S[1].push(...t.i.map(q => nah.get(q))); if (t.r < Math.max(RANG[2], 1.01 / rest.length)) S[2].push(...t.i.map(q => nah.get(q))); }
	}
	const I = [], stufen = S.map(s => { const o = { first: I.length, count: s.length }; I.push(...s); return o; });
	return { ...schreibeKraut(E, I), stufen, r, h, gross: rest.length > 0 && halme.length === 0 };
}

// ---------------------------------------------------------------- Krone: Dichte, Verdeckung, weiche Normalen
export function krone(m) { // m: Netz mit Laub. Liefert Funktionen ueber der Dichte der Karten
	const lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; for (let k = 0; k < m.n; ++k) for (let q = 0; q < 3; ++q) { lo[q] = Math.min(lo[q], m.p[k * 3 + q]); hi[q] = Math.max(hi[q], m.p[k * 3 + q]); }
	const z = Math.max(.12, Math.max(...hi.map((v, q) => v - lo[q])) / 34), N = hi.map((v, q) => Math.max(1, Math.ceil((v - lo[q]) / z) + 5)), at = (x, y, u) => x + N[0] * (y + N[1] * u); const o = lo.map(v => v - 2 * z); let D = new Float32Array(N[0] * N[1] * N[2]);
	for (let k = 0; k < m.i.length; k += 3) { const a = m.i[k] * 3, b = m.i[k + 1] * 3, c = m.i[k + 2] * 3, u = [0, 1, 2].map(q => m.p[b + q] - m.p[a + q]), v = [0, 1, 2].map(q => m.p[c + q] - m.p[a + q]); const F = .5 * Math.hypot(u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]), n = Math.max(1, Math.ceil(F / (z * z) * 3)); for (let s = 0; s < n; ++s) { let g = zufall(k * 31 + s * 2), h = zufall(k * 31 + s * 2 + 1); if (g + h > 1) { g = 1 - g; h = 1 - h; } const q = [0, 1, 2].map(j => Math.floor((m.p[a + j] + u[j] * g + v[j] * h - o[j]) / z)); D[at(...q)] += F / n / (z * z); } }
	for (let g = 0; g < 2; ++g) for (const st of [1, N[0], N[0] * N[1]]) { const E = new Float32Array(D.length); for (let k = st; k < D.length - st; ++k) E[k] = D[k] * .5 + (D[k - st] + D[k + st]) * .25; D = E; }
	// Verdeckung und Gefaelle je Zelle, erst gerechnet, wenn jemand danach fragt; dazwischen wird gemittelt
	const NX = N[0], NY = N[1], NZ = N[2], NXY = NX * NY, R = 14, W = 8, rx = new Float32Array(R * W), ry = new Float32Array(R * W), rz = new Float32Array(R * W); for (let k = 0; k < R; ++k) { const u = .05 + .95 * (k + .5) / R, w = Math.sqrt(1 - u * u), a = k * 2.39996; for (let q = 0; q < W; ++q) { rx[k * W + q] = Math.cos(a) * w * (q + .8); ry[k * W + q] = Math.sin(a) * w * (q + .8); rz[k * W + q] = u * (q + .8); } }
	const A = new Float32Array(D.length).fill(-1); const zelle = (i, x, y, u) => { let s = 0; for (let k = 0; k < R; ++k) { let t = 0; for (let q = k * W; q < k * W + W; ++q) { const X = x + rx[q] + .5 | 0, Y = y + ry[q] + .5 | 0, Z = u + rz[q] + .5 | 0; if (X < 0 || Y < 0 || Z >= NZ || X >= NX || Y >= NY) break; t += D[X + NX * Y + NXY * Z]; } s += Math.exp(-t * .30); } return A[i] = s / R; };
	const tri = (p, f) => { const qx = Math.max(0, Math.min(NX - 1.001, (p[0] - o[0]) / z - .5)), qy = Math.max(0, Math.min(NY - 1.001, (p[1] - o[1]) / z - .5)), qz = Math.max(0, Math.min(NZ - 1.001, (p[2] - o[2]) / z - .5)), ix = qx | 0, iy = qy | 0, iz = qz | 0, fx = qx - ix, fy = qy - iy, fz = qz - iz; let s = 0; for (let c = 0; c < 8; ++c) { const x = c & 1, y = c >> 1 & 1, u = c >> 2, i = ix + x + NX * (iy + y) + NXY * (iz + u); s += f(i, ix + x, iy + y, iz + u) * (x ? fx : 1 - fx) * (y ? fy : 1 - fy) * (u ? fz : 1 - fz); } return s; };
	const dichte = p => tri(p, i => D[i]), roh = p => tri(p, (i, x, y, u) => A[i] >= 0 ? A[i] : zelle(i, x, y, u)); let a0 = 0, a1 = 1;
	const eiche = L => { const s = L.map(roh).sort((a, b) => a - b); a0 = s[s.length * .04 | 0]; a1 = Math.max(a0 + .05, s[s.length * .93 | 0]); }; // dunkelste und hellste Karten geben die Spanne vor: tief innen .16, aussen 1
	const frei = p => .24 + .76 * Math.max(0, Math.min(1, (roh(p) - a0) / (a1 - a0))) ** .8;
	const nach = p => { const e = z * 1.6, g = [0, 1, 2].map(j => { const a = p.slice(), b = p.slice(); a[j] -= e; b[j] += e; return dichte(a) - dichte(b); }), l = Math.hypot(...g); return l > 1e-4 ? g.map(x => x / l) : [0, 0, 1]; };
	return { dichte, frei, nach, eiche, lo, hi, z };
}

// ---------------------------------------------------------------- Laub
// Ecke 28 Byte: Ort 3 x f32, Normale 3 x i8 + Verdeckung i8, Farbe 4 x u8 (a Beweglichkeit), uv 2 x u8n, Karte u8 (ab KERN ohne), Zufall u8n, Kartenmitte als Versatz 3 x i8 (/127 * 2 m) + frei
export const KERN = 220; // Karte ab hier: dunkler Ballen im Innern der Krone, dazu die erste Karte seiner Sorte. Ab 200 ist es keine Karte
export const BLATTNETZ = 200; // eigene Form: Blatt, Bluetenblatt, Stiel. Behaelt sein uv (x quer 0..1, y laengs), daraus kommen Adern und Schatten
export const LAUB = { byte: 28, ort: 0, nrm: 12, farbe: 16, uv: 20, karte: 22, saat: 23, mitte: 24 };
export function laub(m, sorte = {}) { // sorte: { blatt: Nummer der ersten Karte, arten: Zahl der Karten, weit: Aufschlag }
	const K = krone(m), T = teile(m); let karten = 0; K.eiche(T.map(t => [0, 1, 2].map(j => t.v.reduce((s, q) => s + m.p[q * 3 + j], 0) / t.v.length)));
	const teil = T.map((t, nr) => { const k = t.v.length >= 4 && t.v.length % 2 === 0 && t.v.every(q => m.uv[q * 2] > 9) ? 1 : 0; /* sechs und mehr Ecken: laengs geteilte Karte, die haengt */ karten += k; const o = [0, 0, 0]; for (const q of t.v) for (let j = 0; j < 3; ++j) o[j] += m.p[q * 3 + j] / t.v.length; let F = 0; for (let q = 0; q < t.i.length; q += 3) { const [a, b, c] = [0, 1, 2].map(j => t.i[q + j] * 3), u = [0, 1, 2].map(j => m.p[b + j] - m.p[a + j]), v = [0, 1, 2].map(j => m.p[c + j] - m.p[a + j]); F += .5 * Math.hypot(u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]); } return { ...t, karte: k, kern: !k && t.v.every(q => Math.abs(m.uv[q * 2]) < 1e-4 && Math.abs(m.uv[q * 2 + 1]) < 1e-4), o, F, saat: zufall(nr * 131 + m.n), frei: K.frei(o) }; });
	if (sorte.kipp) for (const [nr, t] of teil.entries()) if (t.karte) { // Karten liegen im Kern auf der Kronenflaeche und werden am Umriss zu Splittern: jede um eine eigene Achse kippen
		const q = z => zufall(nr * 53 + z * 17 + m.n), u = Math.acos(2 * q(1) - 1), a = q(2) * 6.283, x = [Math.sin(u) * Math.cos(a), Math.sin(u) * Math.sin(a), Math.cos(u)], w = (q(3) < .5 ? -1 : 1) * sorte.kipp * (.45 + .55 * q(4)), c = Math.cos(w), s = Math.sin(w); for (const k of t.v) { const p = [0, 1, 2].map(j => m.p[k * 3 + j] - t.o[j]), d = p[0] * x[0] + p[1] * x[1] + p[2] * x[2], kr = [x[1] * p[2] - x[2] * p[1], x[2] * p[0] - x[0] * p[2], x[0] * p[1] - x[1] * p[0]]; for (let j = 0; j < 3; ++j) m.p[k * 3 + j] = t.o[j] + p[j] * c + kr[j] * s + x[j] * d * (1 - c); } }
	const bau = (L, gross, hell) => { const E = [], I = []; for (const t of L) { const id = new Map(), art = t.karte ? (sorte.blatt || 0) + Math.floor(t.saat * (sorte.arten || 1)) : t.kern ? KERN + (sorte.blatt || 0) : BLATTNETZ, eigen = !t.karte && !t.kern, g = t.karte ? (typeof gross === 'function' ? gross(t) : gross) : 1; for (const q of t.v) { const p = [0, 1, 2].map(j => t.o[j] + (m.p[q * 3 + j] - t.o[j]) * g), rund = K.nach(p), n = [0, 1, 2].map(j => m.nrm[q * 3 + j] * (eigen ? 1 : .45) + rund[j] * (eigen ? .30 : .75) + (j === 2 ? .12 : 0)), l = Math.hypot(...n) || 1; const fr = Math.min(1, .5 * K.frei(p) + .5 * t.frei); id.set(q, E.length);
			E.push({ p, n: n.map(x => x / l), ao: Math.min(1, fr * hell), c: [0, 1, 2, 3].map(j => m.c[q * 4 + j]), u: t.karte ? m.uv[q * 2] - 10 : eigen ? m.uv[q * 2] : 0, v: t.karte ? m.uv[q * 2 + 1] - 10 : eigen ? m.uv[q * 2 + 1] : 0, art, s: t.saat, o: t.o.map((x, j) => x - p[j]) }); } for (const q of t.i) I.push(id.get(q)); }
		const b = new ArrayBuffer(E.length * LAUB.byte), d = new DataView(b); E.forEach((e, k) => { const o = k * LAUB.byte; for (let q = 0; q < 3; ++q) { d.setFloat32(o + q * 4, e.p[q], true); d.setInt8(o + 12 + q, Math.round(e.n[q] * 127)); d.setInt8(o + 24 + q, Math.max(-127, Math.min(127, Math.round(e.o[q] / 2 * 127)))); } d.setInt8(o + 15, Math.round(e.ao * 127)); for (let q = 0; q < 4; ++q) d.setUint8(o + 16 + q, e.c[q]); d.setUint8(o + 20, Math.round(Math.max(0, Math.min(1, e.u)) * 255)); d.setUint8(o + 21, Math.round(Math.max(0, Math.min(1, e.v)) * 255)); d.setUint8(o + 22, e.art); d.setUint8(o + 23, Math.round(e.s * 255)); });
		return { ecken: new Uint8Array(b), n: E.length, index: E.length < 65536 ? Uint16Array.from(I) : Uint32Array.from(I) }; };
	// Mittlere Fassung: gut ein Drittel der Karten, dafuer groesser. Aussen liegende und grosse Karten bleiben zuerst, sie tragen den Umriss
	const voll = bau(teil, 1.06, 1.0); let mittel = null;
	if (karten > 40) { // je Hoehenschicht und Himmelsrichtung getrennt gewaehlt: sonst fielen die kleinen Karten am Wipfel zuerst weg und der Stamm laege frei
		const lo = Math.min(...teil.map(t => t.o[2])), hi = Math.max(...teil.map(t => t.o[2])) + 1e-3, G = new Map(); for (const t of teil) { const k = Math.floor((t.o[2] - lo) / (hi - lo) * 9) * 4 + Math.floor((Math.atan2(t.o[1], t.o[0]) / 6.2832 + .5) * 3.999); if (!G.has(k)) G.set(k, []); G.get(k).push(t); }
		const seite = t => { if (t.seite) return t.seite; let f = 0; for (let q = 0; q < t.i.length; q += 3) { const [a, b, c] = [0, 1, 2].map(j => t.i[q + j] * 3), u = [0, 1, 2].map(j => m.p[b + j] - m.p[a + j]), v = [0, 1, 2].map(j => m.p[c + j] - m.p[a + j]); f += .5 * (Math.hypot(u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2]) + .12 * Math.abs(u[0] * v[1] - u[1] * v[0])); } return t.seite = f + 1e-6; }; // Flaeche, die man von der Seite sieht: aus der Ferne zaehlt nur sie
		const wahl = [], mass = new Map(); let rest = 0; for (const L of G.values()) { const wert = t => seite(t) * (.35 + t.frei) * (.55 + .9 * t.saat); L.sort((a, b) => wert(b) - wert(a)); const soll = L.length * .45 + rest, n = Math.max(1, Math.round(soll)), W = L.slice(0, n); rest = Math.max(-1, Math.min(1, soll - n)); const f = Math.min(1.8, Math.sqrt(L.reduce((s, t) => s + seite(t), 0) * 1.02 / W.reduce((s, t) => s + seite(t), 0))); for (const t of W) { mass.set(t, f); wahl.push(t); } }
		mittel = bau(wahl, t => mass.get(t), 1.0); }
	return { voll, mittel: mittel || voll, krone: K, karten };
}

// ---------------------------------------------------------------- Rinde und alles andere Feste
// Ecke 28 Byte: Ort 3 x f32, Normale 3 x i8 + Verdeckung i8, Farbe 4 x u8, uv 2 x f32
export const RINDE = { byte: 28, ort: 0, nrm: 12, farbe: 16, uv: 20 };
export function rinde(m, K, fuss = true) {
	const T = teile(m), E = [], I = [], dE = [], dI = []; let H = .01; for (let k = 0; k < m.n; ++k) H = Math.max(H, m.p[k * 3 + 2]);
	const P = k => [m.p[k * 3], m.p[k * 3 + 1], m.p[k * 3 + 2]], ab = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
	const ao = p => Math.min(1, (K ? .30 + .70 * K.frei(p) : 1) * (fuss ? .55 + .45 * Math.min(1, Math.max(0, (p[2] + .05) / .9)) : 1)); // am Boden und tief in der Krone dunkler
	const ecke = (L, p, n, c, u, v) => { L.push({ p, n, ao: ao(p), c, u, v }); return L.length - 1; };
	for (const t of T) {
		const n = t.v.length / 2 - 1, rohr = Number.isInteger(n) && n >= 3 && t.i.length === n * 6 && ab(P(t.v[0]), P(t.v[2 * n])) < 2e-3 && ab(P(t.v[1]), P(t.v[2 * n + 1])) < 2e-3; const id = new Map(); for (const q of t.v) id.set(q, ecke(E, P(q), [m.nrm[q * 3], m.nrm[q * 3 + 1], m.nrm[q * 3 + 2]], [0, 1, 2, 3].map(j => m.c[q * 4 + j]), m.uv[q * 2], m.uv[q * 2 + 1])); for (const q of t.i) I.push(id.get(q));
		if (rohr) { // Rohr aus zwei Ringen: Ecke 2k unten, 2k + 1 oben
			let r = 0; const a = [0, 0, 0], b = [0, 0, 0]; for (let k = 0; k < n; ++k) { P(t.v[2 * k]).forEach((x, j) => a[j] += x / n); P(t.v[2 * k + 1]).forEach((x, j) => b[j] += x / n); } r = ab(P(t.v[0]), a); if (r < H * .0021 || (n < 7 && r < .021)) continue; // unter einem Bildpunkt
			const N = r > .12 ? 5 : 3, w = 1 / Math.cos(Math.PI / N) * .5 + .5, ring = []; for (let k = 0; k <= N; ++k) { const s = Math.round(k * n / N) % n + (k === N ? n : 0), q0 = t.v[2 * Math.min(s, n)], q1 = t.v[2 * Math.min(s, n) + 1]; const auf = (q, o) => P(q).map((x, j) => o[j] + (x - o[j]) * w), nn = q => [m.nrm[q * 3], m.nrm[q * 3 + 1], m.nrm[q * 3 + 2]], c = q => [0, 1, 2, 3].map(j => m.c[q * 4 + j]); ring.push([ecke(dE, auf(q0, a), nn(q0), c(q0), m.uv[q0 * 2], m.uv[q0 * 2 + 1]), ecke(dE, auf(q1, b), nn(q1), c(q1), m.uv[q1 * 2], m.uv[q1 * 2 + 1])]); }
			for (let k = 0; k < N; ++k) dI.push(ring[k][0], ring[k + 1][0], ring[k + 1][1], ring[k][0], ring[k + 1][1], ring[k][1]);
		} else { let g = 0; const o = P(t.v[0]); for (const q of t.v) g = Math.max(g, ab(P(q), o)); if (g < H * .02 && t.i.length < 12) continue; const jd = new Map(); for (const q of t.v) jd.set(q, ecke(dE, P(q), [m.nrm[q * 3], m.nrm[q * 3 + 1], m.nrm[q * 3 + 2]], [0, 1, 2, 3].map(j => m.c[q * 4 + j]), m.uv[q * 2], m.uv[q * 2 + 1])); for (const q of t.i) dI.push(jd.get(q)); }
	}
	const pack = (L, J) => { const b = new ArrayBuffer(L.length * RINDE.byte), d = new DataView(b); L.forEach((e, k) => { const o = k * RINDE.byte; for (let q = 0; q < 3; ++q) { d.setFloat32(o + q * 4, e.p[q], true); d.setInt8(o + 12 + q, Math.max(-127, Math.min(127, Math.round(e.n[q] * 127)))); } d.setInt8(o + 15, Math.round(e.ao * 127)); for (let q = 0; q < 4; ++q) d.setUint8(o + 16 + q, e.c[q]); d.setFloat32(o + 20, e.u, true); d.setFloat32(o + 24, e.v, true); }); return { ecken: new Uint8Array(b), n: L.length, index: L.length < 65536 ? Uint16Array.from(J) : Uint32Array.from(J) }; };
	// Drehsinn der Rohre wie im Kern: das erste Dreieck gibt ihn vor
	if (dI.length && I.length) { const aussen = (L, J) => { let s = 0; for (let k = 0; k < Math.min(J.length, 600); k += 3) { const [a, b, c] = [L[J[k]], L[J[k + 1]], L[J[k + 2]]], u = b.p.map((x, j) => x - a.p[j]), v = c.p.map((x, j) => x - a.p[j]); s += Math.sign((u[1] * v[2] - u[2] * v[1]) * a.n[0] + (u[2] * v[0] - u[0] * v[2]) * a.n[1] + (u[0] * v[1] - u[1] * v[0]) * a.n[2]); } return s; }; if (aussen(E, I) * aussen(dE, dI) < 0) for (let k = 0; k < dI.length; k += 3) { const q = dI[k + 1]; dI[k + 1] = dI[k + 2]; dI[k + 2] = q; } }
	return { voll: pack(E, I), mittel: dI.length ? pack(dE, dI) : pack(E, I), h: H };
}

// ---------------------------------------------------------------- Standorte
// Kraut 28 Byte: Ort 3 x f32, Groesse u16 (/ 8192), Rang u8n, Zufall u8n, Drehung 4 x i8n, Toenung 4 x u8n (Wurzel mal .8, a frei), Hang 2 x i8n (Normale des Bodens x, y) + 2 frei
export const STAND = { byte: 28, ort: 0, mass: 12, rang: 14, zufall: 15, dreh: 16, farbe: 20, hang: 24 };
// Aus den alten Standorten des Kerns (12 x f32: Ort, Groesse, Drehung, Toenung, 1) Quadrate zu m Metern, jedes in sich gemischt: ein Anfangsstueck ist dieselbe Wiese, nur duenner
export function standorte(inst, m = 16, boden = true) { // -> [{ ix, iy, n, daten: Uint8Array, c: [x, y, z], r, z0, z1 }]
	const n = inst.length / 12 | 0, Q = new Map(); for (let k = 0; k < n; ++k) { const s = Math.floor(inst[k * 12] / m) + ',' + Math.floor(inst[k * 12 + 1] / m); let q = Q.get(s); if (!q) Q.set(s, q = []); q.push(k); }
	const hang = boden ? neigung(inst, n) : null, out = [];
	for (const [s, L] of Q) { const [ix, iy] = s.split(',').map(Number); L.sort((a, b) => zufall(a * 2 + 1) - zufall(b * 2 + 1)); const b = new ArrayBuffer(L.length * STAND.byte), d = new DataView(b); let z0 = 1e9, z1 = -1e9;
		L.forEach((k, j) => { const o = j * STAND.byte, e = k * 12; for (let q = 0; q < 3; ++q) d.setFloat32(o + q * 4, inst[e + q], true); z0 = Math.min(z0, inst[e + 2]); z1 = Math.max(z1, inst[e + 2]); d.setUint16(o + 12, Math.min(65535, Math.round(inst[e + 3] * 8192)), true); d.setUint8(o + 14, Math.floor((j + .5) / L.length * 255)); d.setUint8(o + 15, Math.floor(zufall(k * 3 + 7) * 256)); for (let q = 0; q < 4; ++q) d.setInt8(o + 16 + q, Math.round(inst[e + 4 + q] * 127)); for (let q = 0; q < 3; ++q) d.setUint8(o + 20 + q, gepackt(inst[e + 8 + q])); d.setUint8(o + 23, 255); if (hang) { const h = hang(inst[e], inst[e + 1]); d.setInt8(o + 24, Math.round(h[0] * 127)); d.setInt8(o + 25, Math.round(h[1] * 127)); } });
		out.push({ ix, iy, m, n: L.length, daten: new Uint8Array(b), c: [(ix + .5) * m, (iy + .5) * m, (z0 + z1) / 2], r: Math.hypot(m * .7072, (z1 - z0) / 2 + .6), z0, z1 }); }
	return out;
}
// Normale des Bodens aus den Fusspunkten selbst: Ausgleichsebene ueber 3 x 3 Felder zu 2 m
export function neigung(inst, n, schritt = 12) {
	const F = 2, S = new Map(), key = (x, y) => (Math.floor(x / F) + 32768) * 65536 + Math.floor(y / F) + 32768; for (let k = 0; k < n; ++k) { const x = inst[k * schritt], y = inst[k * schritt + 1], z = inst[k * schritt + 2], q = key(x, y); let s = S.get(q); if (!s) S.set(q, s = new Float64Array(9)); const X = x - Math.floor(x / F) * F, Y = y - Math.floor(y / F) * F; s[0]++; s[1] += X; s[2] += Y; s[3] += z; s[4] += X * X; s[5] += X * Y; s[6] += Y * Y; s[7] += X * z; s[8] += Y * z; }
	const merk = new Map(); return (x, y) => { const q = key(x, y); let r = merk.get(q); if (r) return r; const A = new Float64Array(9); for (let j = -1; j <= 1; ++j) for (let i = -1; i <= 1; ++i) { const s = S.get(q + i * 65536 + j); if (!s) continue; const dx = i * F, dy = j * F; A[0] += s[0]; A[1] += s[1] + dx * s[0]; A[2] += s[2] + dy * s[0]; A[3] += s[3]; A[4] += s[4] + 2 * dx * s[1] + dx * dx * s[0]; A[5] += s[5] + dx * s[2] + dy * s[1] + dx * dy * s[0]; A[6] += s[6] + 2 * dy * s[2] + dy * dy * s[0]; A[7] += s[7] + dx * s[3]; A[8] += s[8] + dy * s[3]; }
		const N = A[0]; r = [0, 0]; if (N >= 5) { const a = A[4] - A[1] * A[1] / N, b = A[5] - A[1] * A[2] / N, c = A[6] - A[2] * A[2] / N, u = A[7] - A[1] * A[3] / N, v = A[8] - A[2] * A[3] / N, D = a * c - b * b; if (D > 1e-3 * a * c && D > 1e-6) { const gx = Math.max(-1.6, Math.min(1.6, (u * c - v * b) / D)), gy = Math.max(-1.6, Math.min(1.6, (v * a - u * b) / D)), l = Math.hypot(gx, gy, 1); r = [-gx / l, -gy / l]; } } merk.set(q, r); return r; };
}
