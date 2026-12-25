// Teil «pflanzen»: Gras, Blumen, Farn, Straeucher, Baeume, Fernwald und verstreute Felsen. Vertrag: Docs/Web-Aufbau.md
// Zufuhr: aus quelle.welt (laufender Kern, alte Vorschau) von selbst; gebackene Dateien (Bake.h: BakeShape, BakeSpot, BakeTree) sind noch nicht angeschlossen, N.standorte liefert schon dieselbe Aufteilung.
// Aufwand je Bild: Quadrate und Baeume sieben, sichtbare Standorte in wenige Puffer kopieren. Zahl der Aufrufe haengt nur an den Sorten, nicht an der Menge.
import * as N from './pflanzen/netz.js';
import { karten, KARTEN } from './pflanzen/karten.js';
import * as S from './pflanzen/programme.js';
import { zug } from './pflanzen/zug.js';
import { tafeln } from './pflanzen/tafeln.js';
import { trittfeld } from './pflanzen/tritt.js';

const QUADRAT = 16, GRUPPE = 256;                                      // Kante der Graskacheln, Kante der Baumgruppen in m
const NAH = [41, 49], FERN = [124, 137], WALD = 1250;                  // Uebergaenge Baum voll -> mittel -> Tafel, Ende des Fernwalds
const BLATT = [[/laerche/, 'nadel'], [/tanne|fichte|kiefer|arve|zeder/, 'tanne'], [/palm|farn|wedel|zeiger/, 'wedel'], [/ahorn/, 'ahorn'], [/busch|strauch|hecke|mangrove/, 'rund'], [/himmel\.baum|bluet|rose|kirsch/, 'bluete']];

export default function pflanzen(B) {
	const { THREE, gl, u, quelle, netze } = B, G = B.guete, W = value => ({ value });
	Object.assign(u, { uTritt: W(null), uTrittK: W(new THREE.Vector4(0, 0, 0, 1)) });
	const eigen = { uKarten: W(null), uKartenMass: W(null), uKartenK: W(new THREE.Vector2(1, 1)), uReich: W(new THREE.Vector4(1, .001, 0, 1)) };
	const kraut = [], baum = [], fest = [], gruppen = new Map(); const farbe = netze.szene(), schatten = netze.szene(); let K = null, T = null, tritt = null, stoffe = {}, zeit = 0, stand = { gras: 0, baum: 0, tafel: 0 };
	const halb = (p, n, byte) => ({ f: netze.sicht(p, gl.FLOAT, byte, n), b: netze.sicht(p, gl.BYTE, byte, n), u: netze.sicht(p, gl.UNSIGNED_BYTE, byte, n), s: netze.sicht(p, gl.SHORT, byte, n) });
	const jeInstanz = (p, n, byte) => ({ f: netze.sicht(p, gl.FLOAT, byte, n, 1), b: netze.sicht(p, gl.BYTE, byte, n, 1), u: netze.sicht(p, gl.UNSIGNED_BYTE, byte, n, 1), s: netze.sicht(p, gl.SHORT, byte, n, 1), us: netze.sicht(p, gl.UNSIGNED_SHORT, byte, n, 1) }), F_ = netze.feld;

	// ---------------------------------------------------------------- Stoffe
	const e = x => x.toFixed(4), H = { HALM_1: e(N.RANG[1]), HALM_2: e(N.RANG[2]), HALM1_A: e(S.WEITEN.halm1[0]), HALM1_B: e(S.WEITEN.halm1[1]), HALM2_A: e(S.WEITEN.halm2[0]), HALM2_B: e(S.WEITEN.halm2[1]), DUENN_A: e(S.WEITEN.duenn[0]), DUENN_B: e(S.WEITEN.duenn[1]), DUENN_C: e(S.WEITEN.duenn[2]), ENDE_A: e(S.WEITEN.ende[0]), ENDE_B: e(S.WEITEN.ende[1]) };
	async function mache() {
		const loch = (await B.baustein('schatten')).includes('vec3 schattenlicht('); await Promise.all(['wind', 'wiese', ...(loch ? ['werfer'] : [])].map(n => B.baustein(n))); // farbig gedaempfter Schatten unter Laub, wenn schatten.js ihn kann
		const bw = { BEWEGT: 1 }, tief = { TEMPO: false };
		stoffe = {
			kraut: B.stoff({ name: 'kraut', ecken: S.krautEcken, farbe: S.krautFarbe, uniforms: { uReich: eigen.uReich }, defines: { ...H, ...bw }, seite: 'beide' }),
			krautS: B.stoff({ name: 'kraut schatten', ecken: S.krautEcken, uniforms: { uReich: eigen.uReich }, defines: { ...H, ...tief }, seite: 'beide', mischung: 'tiefe' }),
		};
		stoffe.baum = h => { // je Gestalt eigene Hoehe, gleicher Text: three teilt sich das Programm
			const uniforms = { uHoehe: W(h), uKarten: eigen.uKarten, uKartenMass: eigen.uKartenMass, uKartenK: eigen.uKartenK };
			return { laub: B.stoff({ name: 'laub', ecken: S.laubEcken, farbe: S.laubFarbe, uniforms, defines: bw, seite: 'beide' }), laubS: B.stoff({ name: 'laub schatten', ecken: S.laubEcken, farbe: S.laubSchatten(loch), uniforms, defines: tief, seite: 'beide', mischung: 'tiefe' }),
				rinde: B.stoff({ name: 'rinde', ecken: S.rindeEcken, farbe: S.rindeFarbe, uniforms, defines: bw }), rindeS: B.stoff({ name: 'rinde schatten', ecken: S.rindeEcken, farbe: S.rindeSchatten, uniforms, defines: tief, seite: 'beide', mischung: 'tiefe' }) }; };
	}

	// ---------------------------------------------------------------- Sorten
	const krautFelder = (p, n) => g => { const q = halb(p, n, N.KRAUT.byte); g.setAttribute('aMitte', F_(q.f, 3, 0)); g.setAttribute('aSeite', F_(q.s, 3, 12)); g.setAttribute('aArt', F_(q.u, 2, 18)); g.setAttribute('aFuss', F_(q.f, 2, 20)); g.setAttribute('aNorm', F_(q.b, 4, 28, true)); g.setAttribute('aFarbe', F_(q.u, 4, 32, true)); };
	const krautOrte = (g, p, n) => { const q = jeInstanz(p, n, N.STAND.byte); g.setAttribute('iOrt', F_(q.f, 3, 0)); g.setAttribute('iMass', F_(q.us, 1, 12)); g.setAttribute('iRang', F_(q.u, 2, 14, true)); g.setAttribute('iDreh', F_(q.b, 4, 16, true)); g.setAttribute('iTon', F_(q.u, 4, 20, true)); g.setAttribute('iHang', F_(q.b, 4, 24, true)); };
	function krautSorte(id, m) {
		const k = N.kraut(m), ep = netze.puffer(k.ecken), ip = netze.indexpuffer(k.index), s = { id, name: id.split('#')[0], welt: weltVon(id), netz: k, orte: [], ep, ip, zuege: [] };
		for (let f = 0; f < 3; ++f) s.zuege.push(zug(B, N.STAND.byte, [{ name: `${id} ${f}`, felder: krautFelder(ep, k.n), index: ip, klein: k.index.BYTES_PER_ELEMENT === 2, ab: k.stufen[f].first, zahl: k.stufen[f].count, stoff: stoffe.kraut }], krautOrte));
		s.schatten = zug(B, N.STAND.byte, [{ name: `${id} schatten`, felder: krautFelder(ep, k.n), index: ip, klein: k.index.BYTES_PER_ELEMENT === 2, ab: k.stufen[1].first, zahl: k.stufen[1].count, stoff: stoffe.krautS }], krautOrte); kraut.push(s); return s;
	}
	const laubFelder = (p, n) => g => { const q = halb(p, n, N.LAUB.byte); g.setAttribute('aOrt', F_(q.f, 3, 0)); g.setAttribute('aNorm', F_(q.b, 4, 12, true)); g.setAttribute('aFarbe', F_(q.u, 4, 16, true)); g.setAttribute('aKarteN', F_(q.u, 4, 20, true)); };
	const rindeFelder = (p, n) => g => { const q = halb(p, n, N.RINDE.byte); g.setAttribute('aOrt', F_(q.f, 3, 0)); g.setAttribute('aNorm', F_(q.b, 4, 12, true)); g.setAttribute('aFarbe', F_(q.u, 4, 16, true)); g.setAttribute('aUv', F_(q.f, 2, 20)); };
	const baumOrte = (g, p, n) => { const q = jeInstanz(p, n, 32); g.setAttribute('iOrt', F_(q.f, 4, 0)); g.setAttribute('iDreh', F_(q.s, 4, 16, true)); g.setAttribute('iTon', F_(q.u, 4, 24, true)); g.setAttribute('iBlende', F_(q.f, 1, 28)); };
	function baumSorte(id, laub, rinde, opt = {}) { // laub, rinde: Netze des Kerns oder null; opt.mittel: { laub, rinde } fertige Feinheit 1
		const art = opt.blatt ?? BLATT.find(([r]) => r.test(id))?.[1] ?? 'laub', [erste, zahl] = KARTEN[art]; const L = laub && N.laub(laub, { blatt: erste, arten: zahl, kipp: ['nadel', 'tanne', 'wedel'].includes(art) ? 0 : 1.15 }), R = rinde && N.rinde(rinde, L?.krone); let r = .1, h = .1; for (const m of [laub, rinde]) if (m) for (let k = 0; k < m.n; ++k) { r = Math.max(r, Math.hypot(m.p[k * 3], m.p[k * 3 + 1])); h = Math.max(h, m.p[k * 3 + 2]); }
		const M = stoffe.baum(h), s = { id, name: id.split('#')[0], welt: weltVon(id), r, h, laub: L, rinde: R, orte: null, klein: h < 2.2, tafel: -1, stoff: M }; const satz = (k, felder, stoff, name) => { const p = netze.puffer(k.ecken), i = netze.indexpuffer(k.index); return { name, felder: felder(p, k.n), index: i, klein: k.index.BYTES_PER_ELEMENT === 2, ab: 0, zahl: k.index.length, stoff, p, i }; };
		const T0 = [R && satz(R.voll, rindeFelder, M.rinde, id + ' rinde'), L && satz(L.voll, laubFelder, M.laub, id + ' laub')].filter(Boolean), T1 = [R && satz(R.mittel, rindeFelder, M.rinde, id + ' rinde mittel'), L && satz(L.mittel, laubFelder, M.laub, id + ' laub mittel')].filter(Boolean);
		s.teile = [T0, T1]; s.zuege = [zug(B, 32, T0, baumOrte), zug(B, 32, T1, baumOrte)]; s.schatten = zug(B, 32, T1.map(t => ({ ...t, stoff: t.stoff === M.laub ? M.laubS : M.rindeS })), baumOrte); baum.push(s); s.nr = baum.length - 1; return s;
	}
	// Feste Kleinteile mit den Stoffen der Welt: Felsen, Pilze, Leuchtendes am Farn
	const festOrte = (g, p, n) => { const q = netze.sicht(p, gl.FLOAT, 48, n, 1); for (let k = 0; k < 3; ++k) g.setAttribute('i' + k, F_(q, 4, k * 16)); };
	function festSorte(id, lagen, weit) { // lagen: [{ mat, v, i, nv }] mit denselben Standorten
		let r = 0; for (const l of lagen) { const d = new Float32Array(l.v.buffer.slice(l.v.byteOffset, l.v.byteOffset + l.nv * 28)); for (let k = 0; k < l.nv; ++k) r = Math.max(r, Math.hypot(d[k * 7], d[k * 7 + 1], d[k * 7 + 2])); }
		const T = opt => lagen.map(l => { const p = l.p ??= netze.puffer(l.v), i = l.ip ??= netze.indexpuffer(l.i); return { name: id, felder: g => netze.ecken28(g, p, l.nv), index: i, klein: false, ab: 0, zahl: l.i.length, stoff: B.weltstoff(l.mat, { instanz: true, ...opt }) }; });
		const s = { id, name: id.split('#')[0], welt: weltVon(id), r, weit: weit ?? Math.max(60, r * 260), orte: null, zug: zug(B, 48, T({}), festOrte), schatten: zug(B, 48, T({ art: 'schatten' }), festOrte) }; fest.push(s); return s;
	}

	// ---------------------------------------------------------------- Standorte
	function packe(inst) { // 12 x f32 je Standort -> 32 Byte gepackt, nach Gruppen geordnet
		const n = inst.length / 12 | 0, b = new ArrayBuffer(n * 32), f = new Float32Array(b), i16 = new Int16Array(b), u8 = new Uint8Array(b), nr = [...Array(n).keys()].sort((a, c) => (Math.floor(inst[a * 12] / GRUPPE) - Math.floor(inst[c * 12] / GRUPPE)) || (Math.floor(inst[a * 12 + 1] / GRUPPE) - Math.floor(inst[c * 12 + 1] / GRUPPE)));
		nr.forEach((k, j) => { const e = k * 12, o = j * 8; for (let q = 0; q < 4; ++q) { f[o + q] = inst[e + q]; i16[o * 2 + 8 + q] = Math.round(Math.max(-1, Math.min(1, inst[e + 4 + q])) * 32767); } for (let q = 0; q < 3; ++q) u8[o * 4 + 24 + q] = Math.min(255, Math.round(Math.sqrt(Math.max(0, inst[e + 8 + q])) * 204)); u8[o * 4 + 27] = Math.floor(N.zufall(k * 7 + n) * 256); f[o + 7] = 1; });
		return { n, f, w: new Uint32Array(b), u8 };
	}
	const baumStandorte = (s, inst) => (s.orte = packe(inst));
	function gruppiere() { // alle Baeume aller Sorten in Quadrate zu 256 m: eine Gruppe ist ein Aufruf des Fernwalds
		gruppen.clear(); for (const s of baum) if (s.orte && s.tafel >= 0) for (let k = 0; k < s.orte.n; ++k) { const f = s.orte.f, x = f[k * 8], y = f[k * 8 + 1], z = f[k * 8 + 2], key = Math.floor(x / GRUPPE) + ',' + Math.floor(y / GRUPPE) + ',' + s.name; let q = gruppen.get(key); if (!q) gruppen.set(key, q = { name: s.name, welt: s.welt, L: [], lo: [1e9, 1e9, 1e9], hi: [-1e9, -1e9, -1e9] }); q.L.push([s, k]); const m = f[k * 8 + 3]; q.lo = [Math.min(q.lo[0], x - s.r * m), Math.min(q.lo[1], y - s.r * m), Math.min(q.lo[2], z)]; q.hi = [Math.max(q.hi[0], x + s.r * m), Math.max(q.hi[1], y + s.r * m), Math.max(q.hi[2], z + s.h * m)]; }
		for (const q of gruppen.values()) { q.c = q.lo.map((v, j) => (v + q.hi[j]) / 2); q.r = Math.hypot(...q.hi.map((v, j) => (v - q.lo[j]) / 2)); }
	}
	function ausWelt() { // Gestalten und Standorte, wie der Kern sie heute uebergibt: gleiche Sorte = gleicher Name und gleiche Standorte in Folge
		const L = quelle.welt.filter(m => m.inst); for (let i = 0; i < L.length;) { let j = i + 1; while (j < L.length && L[j].name === L[i].name && L[j].n === L[i].n && L[j].inst[0] === L[i].inst[0] && L[j].inst[1] === L[i].inst[1]) ++j; const teil = L.slice(i, j), von = t => N.lies(t.v, t.i), hat = m => teil.find(t => t.mat === m), id = `${L[i].name}#${i}`, inst = L[i].inst; i = j;
			const rest = teil.filter(t => ![16, 17, 18].includes(t.mat)); if (hat(16) || hat(18)) baumStandorte(baumSorte(id, hat(16) && von(hat(16)), hat(18) && von(hat(18))), inst); if (hat(17)) krautSorte(id, von(hat(17))).orte.push(...N.standorte(inst, QUADRAT)); if (rest.length) { const s = festSorte(id, rest.map(t => ({ mat: t.mat, v: t.v, nv: t.nv, i: t.i })), hat(17) ? 70 : undefined); s.orte = { n: inst.length / 12 | 0, f: inst }; } }
	}

	// ---------------------------------------------------------------- Land um das Tal: Sorten beim Laden, Standorte kachelweise (Web/bild/land.js)
	const landSorten = new Map(), kacheln = new Map(), schmutz = new Set(); // Sorte -> { baum, kraut, fest }; Kachel -> { m: Sorte -> { inst, baum, kraut }, nah, tafeln }
	function ausLand() {
		const je = new Map(); for (const t of quelle.land?.sorten() ?? []) { if (!je.has(t.name)) je.set(t.name, []); je.get(t.name).push(t); }
		for (const [id, teil] of je) { const hat = m => teil.find(t => t.mat === m), von = t => N.lies(t.v, t.i), rest = teil.filter(t => ![16, 17, 18].includes(t.mat)), S = {}; landSorten.set(id, S);
			if (hat(16) || hat(18)) S.baum = baumSorte(id, hat(16) && von(hat(16)), hat(18) && von(hat(18))); if (hat(17)) S.kraut = krautSorte(id, von(hat(17))); if (rest.length) S.fest = festSorte(id, rest.map(t => ({ mat: t.mat, v: t.v, nv: t.nv, i: t.i })), hat(17) ? 70 : undefined); }
	}
	function kachel(name, orte) { // orte: Map Sorte -> Float32Array, null nimmt die Kachel weg
		const alt = kacheln.get(name); if (alt) { T.weg(alt.tafeln); for (const id of alt.m.keys()) schmutz.add(id); kacheln.delete(name); } if (!orte) return;
		const k = { m: new Map(), nah: false, tafeln: null }, L = [], lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; kacheln.set(name, k);
		for (const [id, inst] of orte) { const S = landSorten.get(id); if (!S) continue; const e = { inst, baum: S.baum && packe(inst) }; k.m.set(id, e); schmutz.add(id); if (!(S.baum?.tafel >= 0)) continue; const p = { orte: e.baum, tafel: S.baum.tafel }, f = e.baum.f;
			for (let i = 0; i < e.baum.n; ++i) { L.push([p, i]); const m = f[i * 8 + 3]; for (let q = 0; q < 3; ++q) { const v = f[i * 8 + q]; lo[q] = Math.min(lo[q], v - (q < 2 ? S.baum.r * m : 1)); hi[q] = Math.max(hi[q], v + (q < 2 ? S.baum.r * m : S.baum.h * m)); } } }
		if (L.length) k.tafeln = T.dazu({ L, name: 'land', welt: 0, lo, hi, c: lo.map((v, q) => (v + hi[q]) / 2), r: Math.hypot(...hi.map((v, q) => (v - lo[q]) / 2)) });
	}
	function nah(name, an) { const k = kacheln.get(name); if (k && k.nah !== an) { k.nah = an; for (const id of k.m.keys()) schmutz.add(id); } } // nur nahe Kacheln stehen als Netze da, fernere Baeume als Tafeln
	const kette = l => { const o = new Float32Array(l.reduce((s, x) => s + x.length, 0)); let ab = 0; for (const x of l) { o.set(x, ab); ab += x.length; } return o; };
	function frisch() {
		for (const id of schmutz) { const S = landSorten.get(id), alle = [...kacheln.values()].filter(k => k.m.has(id)), hier = alle.filter(k => k.nah).map(k => k.m.get(id));
			if (S.baum) { const f = kette(hier.map(e => e.baum.f)); S.baum.orte = f.length ? { n: f.length / 8, f, w: new Uint32Array(f.buffer), u8: new Uint8Array(f.buffer) } : null; }
			if (S.kraut) S.kraut.orte = hier.flatMap(e => (e.kraut ??= N.standorte(e.inst, QUADRAT)));
			if (S.fest) { const f = kette((S.fest.weit > 150 ? alle.map(k => k.m.get(id)) : hier).map(e => e.inst)); S.fest.orte = f.length ? { n: f.length / 12, f } : null; } }
		schmutz.clear();
	}

	// ---------------------------------------------------------------- Sieben
	const reich = { x: 1 };
	const weltVon = id => (id.startsWith('himmel') ? 1 : id.startsWith('tiefe') ? 2 : 0), da = s => { const z = u.uAuge.value.z, h = quelle.verborgen; return (s.welt === 1 ? u.uWelt.value.w > 0 && z > -60 : s.welt === 2 ? z < 46 : z > -150) && !(h?.size && h.has(s.name)); }; // wie Show::geoVisible im Kern: der Himmel erst, wenn er offen ist
	function siebeKraut(F, sicht, A, zuege, bis) { // A: Auge, bis: Entfernung, ab der nichts mehr waechst (Schatten: kleiner)
		const k = reich.x, g0 = S.WEITEN.halm1[1] / k, g1 = S.WEITEN.halm2[1] / k; stand.gras = 0;
		for (const s of kraut) { const [z0, z1, z2] = zuege(s); z0.leer(); z1.leer(); z2.leer();
			for (const q of da(s) ? s.orte : []) { const dx = Math.max(0, Math.abs(A.x - q.c[0]) - q.m / 2), dy = Math.max(0, Math.abs(A.y - q.c[1]) - q.m / 2), dz = Math.max(0, q.z0 - A.z, A.z - q.z1), d0 = Math.hypot(dx, dy, dz) - .8; if (d0 > bis) continue; if (!sicht.xyz(q.c[0], q.c[1], q.c[2], q.r + s.netz.r)) continue;
				const d1 = Math.hypot(Math.abs(A.x - q.c[0]) + q.m / 2, Math.abs(A.y - q.c[1]) + q.m / 2, Math.max(Math.abs(q.z0 - A.z), Math.abs(q.z1 - A.z))) + .8, n = Math.min(q.n, Math.ceil(q.n * Math.min(1, S.bueschel(Math.max(0, d0), k) * G.gras))), stufe = d => (d < g0 ? 0 : d < g1 ? 1 : 2), a = stufe(d0), b = stufe(d1);
				if (a === b || z0 === z1) { (a === 0 ? z0 : a === 1 ? z1 : z2).nimm(q.daten, 0, n); continue; }
				const f = q.orte ??= new Float32Array(q.daten.buffer); let ab = 0, war = -1; for (let j = 0; j <= n; ++j) { const o = j * 7, w = j === n ? -2 : stufe(Math.hypot(f[o] - A.x, f[o + 1] - A.y, f[o + 2] - A.z)); if (w !== war) { if (war >= 0) (war === 0 ? z0 : war === 1 ? z1 : z2).nimm(q.daten, ab, j - ab); ab = j; war = w; } } }
			for (const z of new Set([z0, z1, z2])) { z.fertig(); stand.gras += z.dreiecke; } }
	}
	const glatt = (a, b, x) => { const t = Math.max(0, Math.min(1, (x - a) / (b - a))); return t; };
	function siebeBaum(F, sicht, A, sch) { // sch: Schattenpass, dort nur die mittlere Fassung
		const k = reich.x, nah = NAH.map(x => x / k), fern = FERN.map(x => x / k); stand.baum = sch ? stand.baum : 0;
		for (const s of baum) { const o = s.orte, [z0, z1] = sch ? [s.schatten, s.schatten] : s.zuege; z0.leer(); z1.leer(); if (o && da(s)) { const f = o.f, w = o.w, weit = s.tafel >= 0 ? fern[1] : s.klein ? 150 / k : 1e9;
			for (let i = 0; i < o.n; ++i) { const p = i * 8, x = f[p], y = f[p + 1], z = f[p + 2], m = f[p + 3], d = Math.hypot(x - A.x, y - A.y, z + s.h * m * .5 - A.z); if (d > weit + (sch ? 6 : 0)) continue; if (!sicht.xyz(x, y, z + s.h * m * .5, m * Math.hypot(s.r, s.h * .5) + 1)) continue;
				const setze = (q, blende) => { const e = q.eins(), W_ = q.worte; for (let j = 0; j < 7; ++j) W_[e + j] = w[p + j]; ablage[0] = blende; W_[e + 7] = ablageW[0]; };
				if (sch) { setze(z1, 2); continue; } const a = 1 - glatt(nah[0], nah[1], d), b = s.tafel >= 0 ? 1 - glatt(fern[0], fern[1], d) : s.klein ? 1 - glatt(120 / k, 150 / k, d) : 1; if (a > 0) setze(z0, a >= 1 ? 2 : a); if (a < 1 && b > 0) setze(z1, a > 0 ? a - 1 : b >= 1 ? 2 : b); } }
			if (sch) z1.fertig(); else { z0.fertig(); z1.fertig(); stand.baum += z0.dreiecke + z1.dreiecke; } }
	}
	const ablage = new Float32Array(1), ablageW = new Uint32Array(ablage.buffer);
	function siebeFest(F, sicht, A, sch) {
		const k = reich.x; for (const s of fest) { const z = sch ? s.schatten : s.zug; z.leer(); const o = s.orte; if (o && da(s)) for (let i = 0; i < o.n; ++i) { const p = i * 12, f = o.f, m = f[p + 3], d = Math.hypot(f[p] - A.x, f[p + 1] - A.y, f[p + 2] - A.z), weit = s.weit * Math.max(.5, m) / k; if (d > weit || !sicht.xyz(f[p], f[p + 1], f[p + 2], s.r * m + .2)) continue; const e = z.eins(), D = new Float32Array(z.worte.buffer, e * 4, 12); for (let j = 0; j < 12; ++j) D[j] = f[p + j]; D[3] = m * (1 - glatt(weit * .86, weit, d)); } z.fertig(); }
	}

	const teil = {
		name: 'pflanzen', bausteine: ['wind', 'wiese'], stand, kachel, nah, sorten: { kraut, baum, fest }, gruppen, get karten() { return K; }, get tafeln() { return T; },
		async laden(melde) {
			await mache(); K = await karten(B, G.stufe === 'voll' ? 512 : 256); eigen.uKarten.value = K.bild; eigen.uKartenMass.value = K.mass; eigen.uKartenK.value.set(K.kante, K.stufen); melde?.(.2);
			ausWelt(); ausLand(); melde?.(.55); T = await tafeln(B, { baum, eigen, S, reich, WALD, FERN, da }); gruppiere(); T.gruppen(gruppen); melde?.(.8); tritt = trittfeld(B);
			const rein = (szene, l) => { for (const o of l) szene.add(o); }; for (const s of baum) { rein(farbe, s.zuege.flatMap(z => z.netze.filter(o => /rinde/.test(o.name)))); rein(schatten, s.schatten.netze); } for (const s of fest) { rein(farbe, s.zug.netze); rein(schatten, s.schatten.netze); } for (const s of baum) rein(farbe, s.zuege.flatMap(z => z.netze.filter(o => !/rinde/.test(o.name)))); for (let f = 0; f < 3; ++f) for (const s of kraut) rein(farbe, s.zuege[f].netze); for (const s of kraut) rein(schatten, s.schatten.netze);
			await B.uebersetze([stoffe.kraut, stoffe.krautS, ...baum.flatMap(s => Object.values(s.stoff)), ...T.stoffe]); melde?.(1);
		},
		bild(F) {
			if (schmutz.size) frisch(); const t0 = performance.now(), A = F.kamera.position, fov = Math.tan(F.kopf.fov[0] * Math.PI / 360) / .93; reich.x = Math.max(.35, Math.min(1.25, fov)) / G.weite; eigen.uReich.value.set(reich.x, 2 * Math.tan(F.kopf.fov[0] * Math.PI / 360) / B.groesse.b, 0, G.gras);
			tritt.bild(F); siebeKraut(F, F.sicht, A, s => s.zuege, S.WEITEN.ende[1] / reich.x); siebeBaum(F, F.sicht, A, false); siebeFest(F, F.sicht, A, false); T.bild(F); stand.tafel = T.dreiecke; zeit = performance.now() - t0; stand.ms = zeit;
		},
		fest(P) { B.zeichne(farbe, P.kamera); T.fest(P); },
		schatten(P) { const A = B.u.uAuge.value, k = P.kaskade ?? 0; if (P.ruhend !== false) { siebeBaum(P, P.sicht, A, true); siebeFest(P, P.sicht, A, true); } for (const s of baum) for (const o of s.schatten.netze) o.visible = P.ruhend !== false && s.schatten.n > 0; for (const s of fest) for (const o of s.schatten.netze) o.visible = P.ruhend !== false && s.schatten.n > 0;
			const gras = P.ruhend !== true && (P.gras ?? k < 1); if (gras) siebeKraut(P, P.sicht, A, s => [s.schatten, s.schatten, s.schatten], 38); for (const s of kraut) for (const o of s.schatten.netze) o.visible = gras && s.schatten.n > 0; B.zeichne(schatten, P.kamera); if (P.ruhend !== false) T.schatten(P); },
		frei() { for (const s of [...kraut, ...baum]) for (const z of [...s.zuege, s.schatten]) z.frei(); for (const s of fest) { s.zug.frei(); s.schatten.frei(); } T?.frei(); tritt?.frei(); K?.ziel.dispose(); },
	};
	return teil;
}
