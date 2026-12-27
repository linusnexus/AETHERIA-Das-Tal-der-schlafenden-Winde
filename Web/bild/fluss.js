// Teil «fluss»: alles, was der Kern selbst verformt oder verschiebt. geo: bleibende Netze (einmal hochgeladen, neu nur bei steigendem Stand), je Bild nur Lagen.
// flux: verformte Netze des Bildes, ohne Zwischenkopie in einen Ring aus drei Puffern. Aussehen kommt aus denselben Weltstoffen wie das feste Land.
import { saetze } from './saetze.js';
import { DURCHSICHTIG } from './stoffe.js';
const F_LAGE = 20; // Zahlen je Instanz: P, Q, vorP, vorQ, K
export default function fluss(B) {
	const { THREE, gl, netze: N } = B, szenen = {}, sz = n => (szenen[n] ??= N.szene());
	B.weltstoffe.has(23) || B.weltstoffe.set(23, opt => (opt.art && opt.art !== 'farbe' ? undefined : B.stoff({ name: 'effekte alt', mischung: 'schein', seite: 'beide', ecken: `#include <ecke>
out vec3 vOrt; out vec2 vUV; out vec4 vFarbe; void main() { vec3 p, n; vec2 t; vec4 c; ecke(p, n, t, c); vOrt = p; vUV = t; vFarbe = c; gl_Position = clip(p); }`, farbe: `#include <nebel>
#include <tiefe>
#include <AeSurf>
#include <AeVfx>
in vec3 vOrt; in vec2 vUV; in vec4 vFarbe; void main() { AeSurf s = AeVfx(vUV, vFarbe, uZeit); if (s.Opacity < 0.004) discard; o = vec4(nebelNur(s.Emis, vOrt) * s.Opacity, s.Opacity); }` })));

	// --- flux ---
	const ring = [null, null, null]; let stelle = 0, zuege = [], je = new Map();
	function platz(k, nv, ni) { let r = ring[k]; if (r && r.nv >= nv && r.ni >= ni) return r; if (r) { N.loesche(r.V); N.loesche(r.I); N.frei(r.geo); } nv = Math.max(4096, Math.ceil(nv * 1.4)); ni = Math.max(8192, Math.ceil(ni * 1.4)); r = ring[k] = { nv, ni, V: N.puffer(nv * 28, true), I: N.indexpuffer(ni * 4, true) }; r.geo = N.index(N.ecken28(new THREE.BufferGeometry(), r.V, nv), r.I, ni); return r; }
	function nimmFlux(F) {
		const v = F.liste('fluxV'), i = F.liste('fluxI'), d = F.liste('flux'); zuege = []; je = new Map(); if (!d.n) return; stelle = (stelle + 1) % 3; const r = platz(stelle, v.n, i.n); N.schreibe(r.V, 0, v.u8); N.schreibe(r.I, 0, i.u8); const [x, y, z] = F.kopf.eye;
		for (let k = 0; k < d.n; k++) { const o = k * d.stride >> 2, c = d.u32[o + 2]; if (!c) continue; const e = { mat: d.u32[o], ab: d.u32[o + 1], zahl: c, x: d.f32[o + 4], y: d.f32[o + 5], z: d.f32[o + 6], r: d.f32[o + 7] }; e.d = Math.hypot(e.x - x, e.y - y, e.z - z); zuege.push(e); if (!je.has(e.mat)) je.set(e.mat, []); je.get(e.mat).push(e); }
		for (const m of [13, 23, 15, 100]) je.get(m)?.sort((a, b) => b.d - a.d); // Durchsichtiges von hinten nach vorn
	}
	const reihen = new Map(); function fluxReihe(zweck, mat, stoff, sicht, klein, dazu = [mat]) { const k = zweck + '|' + mat; let r = reihen.get(k); if (!r) reihen.set(k, r = N.reihe(ring[stelle].geo, stoff, 16)); r.geometry = ring[stelle].geo; r.material = stoff; r.leer(); for (const x of dazu) for (const e of je.get(x)) if (e.r >= klein && sicht.xyz(e.x, e.y, e.z, e.r)) r.nimm(e.ab, e.zahl); return r.fertig() ? r : null; }

	// --- geo ---
	const platzNetz = new Map(); let lagen = new Float32Array(64 * F_LAGE), lageP = null, naechste = 0; const vorher = new Map();
	const flicken = () => { lageP = N.puffer(lagen.length * 4, true); for (const S of platzNetz.values()) { S.ab = -1; weg(S); } naechste = 0; };
	function hole(slot) {
		const rev = B.quelle.netzstand('geo', slot); let S = platzNetz.get(slot); if (S && S.rev === rev) return S; const q = rev ? B.quelle.netz('geo', slot, 0) : null; if (S) { N.loesche(S.V); N.loesche(S.I); weg(S); }
		if (!q || !q.nv) { platzNetz.set(slot, S = { rev, leer: true, netze: [], werfer: new Map(), n: 0, ab: S?.ab ?? -1, cap: S?.cap ?? 0 }); return S; }
		const f = new Float32Array(q.v.buffer, q.v.byteOffset, q.nv * 7); let ax = 1e9, ay = 1e9, az = 1e9, bx = -1e9, by = -1e9, bz = -1e9; for (let j = 0; j < f.length; j += 7) { const x = f[j], y = f[j + 1], z = f[j + 2]; if (x < ax) ax = x; if (x > bx) bx = x; if (y < ay) ay = y; if (y > by) by = y; if (z < az) az = z; if (z > bz) bz = z; }
		S = { rev, id: q.id, V: N.puffer(q.v), I: N.indexpuffer(q.i), nv: q.nv, ni: q.i.length, teile: q.teile, netze: [], werfer: new Map(), n: 0, ab: S?.ab ?? -1, cap: S?.cap ?? 0, mx: (ax + bx) / 2, my: (ay + by) / 2, mz: (az + bz) / 2, r: Math.hypot(bx - ax, by - ay, bz - az) / 2 }; platzNetz.set(slot, S); return S;
	}
	function netzVon(S, mat, ab, zahl) { const g = new THREE.InstancedBufferGeometry(); N.ecken28(g, S.V, S.nv); N.index(g, S.I, S.ni); g.setDrawRange(ab, zahl); const l = N.sicht(lageP, gl.FLOAT, F_LAGE * 4, lagen.length / F_LAGE, 1); /* Zahl begrenzt in three die Instanzen */ ['lageP', 'lageQ', 'vorP', 'vorQ', 'lageK'].forEach((n, k) => g.setAttribute(n, N.feld(l, 4, (S.ab * F_LAGE + k * 4) * 4))); const o = N.netz(g, null); o.mat = mat; return o; }
	const netzeVon = S => { S.netze = S.teile.map(([mat, ab, zahl]) => netzVon(S, mat, ab, zahl)); }, weg = S => { for (const o of S.netze ?? []) N.frei(o.geometry); for (const l of S.werfer?.values() ?? []) for (const o of l) N.frei(o.geometry); S.netze = []; S.werfer = new Map(); };
	function werfer(S, ohne) { // fuer den Schatten: benachbarte Stuecke aus schlichten Stoffen zusammen
		let l = S.werfer.get(ohne); if (l) return l; const z = []; for (const [mat, ab, zahl] of S.teile) { if (!FEST(mat) || ohne.has(mat)) continue; const m = B.schlicht(mat) ? B.SCHLICHT : mat, a = z.at(-1); if (a && a[0] === m && a[1] + a[2] === ab) a[2] += zahl; else z.push([m, ab, zahl]); } l = z.map(t => netzVon(S, ...t)); for (const o of l) o.geometry.instanceCount = S.n; S.werfer.set(ohne, l); return l;
	}
	let aktiv = [];
	function nimmGeo(F) {
		const d = F.liste('geo'); aktiv = []; if (!d.n) return; const nach = new Map(); for (let k = 0; k < d.n; k++) { const s = d.u32[k * d.stride >> 2]; if (!nach.has(s)) nach.set(s, []); nach.get(s).push(k); }
		if (!lageP) flicken(); for (const [slot, z] of nach) { const S = hole(slot); if (S.leer) continue; if (S.ab < 0 || S.cap < z.length) { S.cap = Math.max(S.cap, z.length); S.ab = -1; } aktiv.push(S); S.z = z; }
		for (;;) { let voll = false; for (const S of aktiv) if (S.ab < 0) { if ((naechste + S.cap) * F_LAGE > lagen.length) { voll = true; break; } S.ab = naechste; naechste += S.cap; weg(S); } if (!voll) break; let n = 64; const soll = aktiv.reduce((s, S) => s + S.cap, 0); while (n < soll * 1.5) n *= 2; lagen = new Float32Array(n * F_LAGE); const alt = lageP; flicken(); N.loesche(alt); }
		for (const S of aktiv) { if (!S.netze.length) netzeVon(S); S.n = S.z.length; S.blende = false; S.kugeln = []; S.z.forEach((k, j) => {
			const o = k * d.stride >> 2, f = d.f32, a = (S.ab + j) * F_LAGE, key = d.u32[o + 1], p = [f[o + 4], f[o + 5], f[o + 6], f[o + 3]], q = [f[o + 8], f[o + 9], f[o + 10], f[o + 11]], vk = d.u32[o] * 4294967 + key, v = vorher.get(vk); lagen.set(p, a); lagen.set(q, a + 4); lagen.set(v && v.nr === F.nr - 1 && !F.sprung ? v.d : [...p, ...q], a + 8); lagen[a + 16] = f[o + 2]; if (f[o + 2] < .999) S.blende = true; vorher.set(vk, { nr: F.nr, d: [...p, ...q] });
			const m = [S.mx * p[3], S.my * p[3], S.mz * p[3]], t = [2 * (q[1] * m[2] - q[2] * m[1]), 2 * (q[2] * m[0] - q[0] * m[2]), 2 * (q[0] * m[1] - q[1] * m[0])]; S.kugeln.push([p[0] + m[0] + q[3] * t[0] + q[1] * t[2] - q[2] * t[1], p[1] + m[1] + q[3] * t[1] + q[2] * t[0] - q[0] * t[2], p[2] + m[2] + q[3] * t[2] + q[0] * t[1] - q[1] * t[0], S.r * p[3]]); }); for (const o of S.netze) o.geometry.instanceCount = S.n; for (const l of S.werfer.values()) for (const o of l) o.geometry.instanceCount = S.n; }
		if (F.nr % 600 === 0) for (const [k, v] of vorher) if (v.nr < F.nr - 2) vorher.delete(k);
		gl.bindBuffer(gl.COPY_WRITE_BUFFER, lageP); gl.bufferData(gl.COPY_WRITE_BUFFER, lagen, gl.DYNAMIC_DRAW);
	}
	function sammle(zweck, P, wahl, stoffVon) {
		const s = sz(zweck), wurf = P.art === 'schatten', klein = wurf && P.kaskade > 0 ? 6 * (P.texel ?? 0) : 0; /* im fernen Schattenfeld bleibt weg, was kaum ein paar Punkte deckt */ s.children.length = 0;
		const einfach = []; for (const mat of je.keys()) if (wahl(mat)) { if (wurf && B.schlicht(mat)) { einfach.push(mat); continue; } const r = fluxReihe(zweck, mat, stoffVon(mat, {}), P.sicht, klein); if (r) s.children.push(r); }
		if (einfach.length) { const r = fluxReihe(zweck, 'schlicht', stoffVon(B.SCHLICHT, {}), P.sicht, klein, einfach); if (r) s.children.push(r); }
		for (const S of aktiv) if (wurf ? S.kugeln.reduce((a, k) => (k[3] >= klein && P.sicht.xyz(k[0], k[1], k[2], k[3])) || a, false) : S.kugeln.some(k => P.sicht.xyz(k[0], k[1], k[2], k[3]))) for (const o of wurf ? werfer(S, P.ohne ?? OHNE) : S.netze) if (wahl(o.mat)) { o.material = stoffVon(o.mat, { bewegt: true, ...(S.blende ? { blende: true } : {}) }); s.children.push(o); }
		if (s.children.length) B.zeichne(s, P.kamera);
	}
	const KLEID = { defines: { DICHT: 1 } }, OHNE = new Set([25]), FEST = m => !DURCHSICHTIG.has(m), farbe = (m, o) => B.weltstoff(m, o);
	const BEWEGT = [1, 2, 3, 7, 8, 9, 10, 12, 13, 16, 17, 22, 28]; // Stoffe der bewegten Teile im ersten Bild: was hier fehlt, uebersetzt erst beim Zeichnen und haelt solange alles an
	return {
		name: 'fluss',
		async laden(melde) { if (B.weltstoffe.has(23)) await saetze(B).laden(); const l = []; /* altfx.js braucht pinsel und Tafeln */ for (const m of [2, 3, 4, 5, 8, 9, 10, 12, 13, 14, 16, 18, 19, 20, 21, 22, 23, 24, 29]) { l.push(B.weltstoff(m)); if (FEST(m)) l.push(B.weltstoff(m, { art: 'schatten', ...(m === 10 ? KLEID : {}) })); }
			for (const m of BEWEGT) l.push(B.weltstoff(m, { bewegt: true })); for (const m of [B.SCHLICHT, 10, 16, 17, 18]) l.push(B.weltstoff(m, { bewegt: true, art: 'schatten', ...(m === 10 ? KLEID : {}) })); await B.uebersetze(l, melde); },
		bild(F) { nimmFlux(F); nimmGeo(F); },
		schatten(P) { if (P.ruhend !== true) sammle('s' + P.kaskade, P, m => FEST(m) && !(P.ohne ?? OHNE).has(m), (m, o) => B.weltstoff(m, { ...o, art: 'schatten', ...(m === 10 ? KLEID : {}) })); },
		fest(P) { sammle('fest', P, FEST, farbe); }, wasser(P) { sammle('wasser', P, m => m === 15 || m === 100, farbe); }, effekte(P) { sammle('glas', P, m => m === 13, farbe); sammle('effekte', P, m => m === 23, farbe); },
		frei() { for (const r of ring) if (r) { N.loesche(r.V); N.loesche(r.I); N.frei(r.geo); } for (const S of platzNetz.values()) { N.loesche(S.V); N.loesche(S.I); } N.loesche(lageP); },
	};
}
