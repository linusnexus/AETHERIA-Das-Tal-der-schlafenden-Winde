// Teil «pflanzen»: Gras, Blumen, Farn, Straeucher, Baeume, Fernwald und verstreute Felsen. Vertrag: Docs/Web-Aufbau.md
// Zufuhr: aus quelle.welt (laufender Kern, alte Vorschau) von selbst; gebackene Dateien (Bake.h: BakeShape, BakeSpot, BakeTree) sind noch nicht angeschlossen, N.standorte liefert schon dieselbe Aufteilung.
// Aufwand je Bild: Quadrate und Baeume sieben, sichtbare Standorte in wenige Puffer kopieren. Zahl der Aufrufe haengt nur an den Sorten, nicht an der Menge.
// Speicher: Die Sorten des Tals stehen ab dem Laden. Die Sorten des Landes darum (quelle.land) kommen erst, wenn eine Kachel sie braucht: Netze nur fuer nahe Kacheln, Fernbilder
// in eine Reihe mit fester Zahl von Lagen (pflanzen/lagen.js), je Bild nur wenig Arbeit. Was keine Kachel mehr haelt, wird nach einer Frist weggeraeumt.
import * as N from './pflanzen/netz.js';
import { karten, KARTEN } from './pflanzen/karten.js';
import * as S from './pflanzen/programme.js';
import { zug } from './pflanzen/zug.js';
import { aufnahme, tafeln } from './pflanzen/tafeln.js';
import { trittfeld } from './pflanzen/tritt.js';
import { lagen } from './pflanzen/lagen.js';
import { fernVon, fernHier } from './fern.js';
import { LAST, rang, da as anteil } from './pflanzen/last.js';

const QUADRAT = 16, GRUPPE = 256;                                      // Kante der Graskacheln, Kante der Baumgruppen in m
const NAH = [41, 49], FERN = [124, 137], WALD = 1250;                  // Uebergaenge Baum voll -> mittel -> Tafel, Ende des Fernwalds
const LAGEN = { voll: 72, hoch: 72, mittel: 64, leicht: 64 }, JE_BILD = 2, ZEIT = 4, FRIST = 12; // Fernbilder: Lagen der Reihe je Guete (mindestens die Baeume des Tals und 32 dazu); im laufenden Spiel je Bild hoechstens so viele aufnehmen, Sorten holen bis ZEIT ms um sind (nach einer Ankunft das Doppelte, bis alles steht); nach FRIST s wird Unbenutztes weggeraeumt
const GENAU = [1, 4];                                                  // Baeume, deren rohe Hoehe hier liegt, werden einmal ganz gebaut: erst die gekippten Blattkarten entscheiden, ob sie als «klein» gelten
const BLATT = [[/weide$|eisbirke/, 'weide'], [/eiche|ulme/, 'eiche'], [/wacholder|gratlaerche/, 'nadel'], [/himmel\.baum3|sturm\.ahorn2/, 'laub'], [/laerche/, 'nadel'], [/tanne|fichte|kiefer|arve|zeder/, 'tanne'], [/palm|farn|wedel|zeiger/, 'wedel'], [/ahorn/, 'ahorn'], [/busch|strauch|hecke|mangrove/, 'rund'], [/himmel\.baum|bluet|rose|kirsch/, 'bluete']];

export default function pflanzen(B) {
	const { THREE, gl, u, quelle, netze } = B, G = B.guete, Q = LAST[G.stufe] ?? LAST.hoch, regel = schicht => (schicht === 4 ? Q.kraut : schicht === 1 ? Q.busch : null), W = value => ({ value });
	Object.assign(u, { uTritt: W(null), uTrittK: W(new THREE.Vector4(0, 0, 0, 1)) });
	const eigen = { uKarten: W(null), uKartenMass: W(null), uKartenK: W(new THREE.Vector2(1, 1)), uReich: W(new THREE.Vector4(1, .001, 0, 1)) };
	const kraut = [], baum = [], fest = [], gruppen = new Map(); let vorarbeit = null, K = null, T = null, tritt = null, stoffe = {}, zeit = 0, stand = { gras: 0, baum: 0, tafel: 0, verdeckt: 0 };
	// Reihenfolge im Bild: Rinde, Festes, Laub, Kraut von nah nach fern. Sorten kommen und gehen waehrend des Spiels, darum je Schicht eine Gruppe
	const schicht = () => { const g = new THREE.Group(); g.matrixAutoUpdate = g.matrixWorldAutoUpdate = false; return g; }, lage = { rinde: schicht(), fest: schicht(), laub: schicht(), kraut: [schicht(), schicht(), schicht()], baumS: schicht(), festS: schicht(), krautS: schicht() };
	const farbe = netze.szene(lage.rinde, lage.fest, lage.laub, ...lage.kraut), schatten = netze.szene(lage.baumS, lage.festS, lage.krautS), rein = (g, l) => { for (const o of l) g.add(o); }, raus = z => { for (const o of z.netze) o.removeFromParent(); z.frei(); };
	const halb = (p, n, byte) => ({ f: netze.sicht(p, gl.FLOAT, byte, n), b: netze.sicht(p, gl.BYTE, byte, n), u: netze.sicht(p, gl.UNSIGNED_BYTE, byte, n), s: netze.sicht(p, gl.SHORT, byte, n) });
	const jeInstanz = (p, n, byte) => ({ f: netze.sicht(p, gl.FLOAT, byte, n, 1), b: netze.sicht(p, gl.BYTE, byte, n, 1), u: netze.sicht(p, gl.UNSIGNED_BYTE, byte, n, 1), s: netze.sicht(p, gl.SHORT, byte, n, 1), us: netze.sicht(p, gl.UNSIGNED_SHORT, byte, n, 1) }), F_ = netze.feld;

	// ---------------------------------------------------------------- Stoffe
	const e = x => x.toFixed(4), H = { HALM_1: e(N.RANG[1]), HALM_2: e(N.RANG[2]), HALM1_A: e(S.WEITEN.halm1[0]), HALM1_B: e(S.WEITEN.halm1[1]), HALM2_A: e(S.WEITEN.halm2[0]), HALM2_B: e(S.WEITEN.halm2[1]), DUENN_A: e(S.WEITEN.duenn[0]), DUENN_B: e(S.WEITEN.duenn[1]), DUENN_C: e(S.WEITEN.duenn[2]), ENDE_A: e(S.WEITEN.ende[0]), ENDE_B: e(S.WEITEN.ende[1]), NAH_VOLL: e(G.nah ?? 50), NAH_DANN: e(1 / G.weite) };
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
		s.schatten = zug(B, N.STAND.byte, [{ name: `${id} schatten`, felder: krautFelder(ep, k.n), index: ip, klein: k.index.BYTES_PER_ELEMENT === 2, ab: k.stufen[1].first, zahl: k.stufen[1].count, stoff: stoffe.krautS }], krautOrte); kraut.push(s);
		for (let f = 0; f < 3; ++f) rein(lage.kraut[f], s.zuege[f].netze); rein(lage.krautS, s.schatten.netze); return s;
	}
	function krautWeg(s) { for (const z of [...s.zuege, s.schatten]) raus(z); netze.loesche(s.ep); netze.loesche(s.ip); kraut.splice(kraut.indexOf(s), 1); }
	const laubFelder = (p, n) => g => { const q = halb(p, n, N.LAUB.byte); g.setAttribute('aOrt', F_(q.f, 3, 0)); g.setAttribute('aNorm', F_(q.b, 4, 12, true)); g.setAttribute('aFarbe', F_(q.u, 4, 16, true)); g.setAttribute('aKarteN', F_(q.u, 4, 20, true)); };
	const rindeFelder = (p, n) => g => { const q = halb(p, n, N.RINDE.byte); g.setAttribute('aOrt', F_(q.f, 3, 0)); g.setAttribute('aNorm', F_(q.b, 4, 12, true)); g.setAttribute('aFarbe', F_(q.u, 4, 16, true)); g.setAttribute('aUv', F_(q.f, 2, 20)); };
	const baumOrte = (g, p, n) => { const q = jeInstanz(p, n, 32); g.setAttribute('iOrt', F_(q.f, 4, 0)); g.setAttribute('iDreh', F_(q.s, 4, 16, true)); g.setAttribute('iTon', F_(q.u, 4, 24, true)); g.setAttribute('iBlende', F_(q.f, 1, 28)); };
	function baumSorte(id, laub, rinde, opt = {}) { // laub, rinde: Netze des Kerns oder null; opt.mittel: { laub, rinde } fertige Feinheit 1
		const art = opt.blatt ?? BLATT.find(([r]) => r.test(id.split('#')[0]))?.[1] ?? 'laub', [erste, zahl] = KARTEN[art]; const L = laub && N.laub(laub, { blatt: erste, arten: zahl, kipp: ['nadel', 'tanne', 'wedel', 'weide'].includes(art) ? 0 : 1.15 }), R = rinde && N.rinde(rinde, L?.krone); let r = .1, h = .1; for (const m of [laub, rinde]) if (m) for (let k = 0; k < m.n; ++k) { r = Math.max(r, Math.hypot(m.p[k * 3], m.p[k * 3 + 1])); h = Math.max(h, m.p[k * 3 + 2]); }
		const M = stoffe.baum(h), s = { id, name: id.split('#')[0], welt: weltVon(id), r, h, laub: L && { ecken: L.voll.n, karten: L.karten }, rinde: R && { ecken: R.voll.n }, orte: null, klein: h < 2.2, regel: h < 2.2 ? regel(opt.schicht) : null, tafel: -1, stoff: M }; /* die aufbereiteten Netze selbst liegen nur noch auf der Grafikkarte */ const satz = (k, felder, stoff, name) => { const p = netze.puffer(k.ecken), i = netze.indexpuffer(k.index); return { name, felder: felder(p, k.n), index: i, klein: k.index.BYTES_PER_ELEMENT === 2, ab: 0, zahl: k.index.length, stoff, p, i }; };
		const m1 = opt.mittel, ML = m1?.laub ? N.laub(m1.laub, { blatt: erste, arten: zahl, kipp: ['nadel', 'tanne', 'wedel', 'weide'].includes(art) ? 0 : 1.15 }).voll : m1 ? null : L?.mittel, MR = m1?.rinde ? N.rinde(m1.rinde, L?.krone).voll : m1 ? null : R?.mittel; // mittlere Fassung: die des Kerns, wenn es sie gibt (weit weniger Dreiecke, dafuer groessere Zweige), sonst selbst ausgeduennt
		const T0 = [R && satz(R.voll, rindeFelder, M.rinde, id + ' rinde'), L && satz(L.voll, laubFelder, M.laub, id + ' laub')].filter(Boolean), T1 = [MR && satz(MR, rindeFelder, M.rinde, id + ' rinde mittel'), ML && satz(ML, laubFelder, M.laub, id + ' laub mittel')].filter(Boolean);
		s.teile = [T0, T1]; s.zuege = [zug(B, 32, T0, baumOrte), zug(B, 32, T1, baumOrte)]; s.schatten = zug(B, 32, T1.map(t => ({ ...t, stoff: t.stoff === M.laub ? M.laubS : M.rindeS })), baumOrte); baum.push(s);
		if (L ?? R) { const { ecken: d, n: zahlE } = (L ?? R).voll, c = [0, 0, 0]; let n = 0; for (let k = 0; k < zahlE; k += 5) { for (let q = 0; q < 3; ++q) c[q] += (d[k * 28 + 16 + q] / 204) ** 2; ++n; } s.mittelfarbe = c.map(x => Math.sqrt(x / n * .72 / 1.44)); } // Grund der Fernaufnahme: mittlere Farbe des Laubs, bei kahlen Baeumen die der Rinde (sonst gruener Saum). Farbe liegt in beiden Netzen bei Byte 16 von 28
		rein(lage.rinde, s.zuege.flatMap(z => z.netze.filter(o => /rinde/.test(o.name)))); rein(lage.laub, s.zuege.flatMap(z => z.netze.filter(o => !/rinde/.test(o.name)))); rein(lage.baumS, s.schatten.netze); return s;
	}
	function baumWeg(s) { for (const z of [...s.zuege, s.schatten]) raus(z); for (const t of s.teile.flat()) { netze.loesche(t.p); netze.loesche(t.i); } for (const m of Object.values(s.stoff)) m.dispose(); baum.splice(baum.indexOf(s), 1); }
	const fernbild = s => (s.land ? s.land.zeigt : s.tafel) >= 0; // steht die Sorte in der Ferne als Tafel da?
	const FEST_NAH = 22; // so viele Halbmesser weit steht ein Fels in voller Feinheit da (rund ein Zehntel der Bildhoehe), dahinter in der mittleren
	// Feste Kleinteile mit den Stoffen der Welt: Felsen, Pilze, Leuchtendes am Farn
	const festOrte = (g, p, n) => { const q = netze.sicht(p, gl.FLOAT, 48, n, 1); for (let k = 0; k < 3; ++k) g.setAttribute('i' + k, F_(q, 4, k * 16)); };
	const festMass = lagen => { let r = 0; for (const l of lagen) { const d = new Float32Array(l.v.buffer.slice(l.v.byteOffset, l.v.byteOffset + l.nv * 28)); for (let k = 0; k < l.nv; ++k) r = Math.max(r, Math.hypot(d[k * 7], d[k * 7 + 1], d[k * 7 + 2])); } return r; };
	function festSorte(id, lagen, weit, schicht, mittel) { // lagen: [{ mat, v, i, nv }] mit denselben Standorten; mittel: dasselbe in der groeberen Fassung des Kerns, fuer die Ferne und die Schatten. Leer: in der Ferne faellt die Lage weg, fehlt: ueberall die volle
		const r = festMass(lagen), T = (opt, L = lagen) => L.map(l => { const p = l.p ??= netze.puffer(l.v), i = l.ip ??= netze.indexpuffer(l.i); return { name: id, felder: g => netze.ecken28(g, p, l.nv), index: i, klein: false, ab: 0, zahl: l.i.length, stoff: B.weltstoff(l.mat, { instanz: true, ...opt }) }; });
		const s = { id, name: id.split('#')[0], welt: weltVon(id), r, regel: regel(schicht === 4 ? 4 : -1), weit: weit ?? Math.max(60, r * 260), orte: null, zug: zug(B, 48, T({}), festOrte), fern: mittel?.length ? zug(B, 48, T({}, mittel), festOrte) : null, grenze: mittel ? r * FEST_NAH : 1e9, schatten: zug(B, 48, T({ art: 'schatten' }, mittel?.length ? mittel : lagen), festOrte), lagen: mittel ? [...lagen, ...mittel] : lagen }; fest.push(s); rein(lage.fest, [...s.zug.netze, ...(s.fern?.netze ?? [])]); rein(lage.festS, s.schatten.netze); for (const l of s.lagen) l.v = l.i = null; return s;
	}
	function festWeg(s) { raus(s.zug); if (s.fern) raus(s.fern); raus(s.schatten); for (const l of s.lagen) { netze.loesche(l.p); netze.loesche(l.ip); } fest.splice(fest.indexOf(s), 1); }

	// ---------------------------------------------------------------- Standorte
	function packe(inst) { // 12 x f32 je Standort -> 32 Byte gepackt, nach Gruppen geordnet
		const n = inst.length / 12 | 0, b = new ArrayBuffer(n * 32), f = new Float32Array(b), i16 = new Int16Array(b), u8 = new Uint8Array(b), nr = [...Array(n).keys()].sort((a, c) => (Math.floor(inst[a * 12] / GRUPPE) - Math.floor(inst[c * 12] / GRUPPE)) || (Math.floor(inst[a * 12 + 1] / GRUPPE) - Math.floor(inst[c * 12 + 1] / GRUPPE)));
		nr.forEach((k, j) => { const e = k * 12, o = j * 8; for (let q = 0; q < 4; ++q) { f[o + q] = inst[e + q]; i16[o * 2 + 8 + q] = Math.round(Math.max(-1, Math.min(1, inst[e + 4 + q])) * 32767); } for (let q = 0; q < 3; ++q) u8[o * 4 + 24 + q] = Math.min(255, Math.round(Math.sqrt(Math.max(0, inst[e + 8 + q])) * 204)); u8[o * 4 + 27] = Math.floor(N.zufall(k * 7 + n) * 256); f[o + 7] = 1; });
		return { n, f, w: new Uint32Array(b), u8 };
	}
	const baumStandorte = (s, inst) => (s.orte = packe(inst));
	function gruppiere() { // alle Baeume aller Sorten in Quadrate zu 256 m: eine Gruppe ist ein Aufruf des Fernwalds
		gruppen.clear(); for (const s of baum) if (s.orte && s.tafel >= 0) for (let k = 0; k < s.orte.n; ++k) { const f = s.orte.f, x = f[k * 8], y = f[k * 8 + 1], z = f[k * 8 + 2], key = Math.floor(x / GRUPPE) + ',' + Math.floor(y / GRUPPE) + ',' + s.welt; let q = gruppen.get(key); /* alle Arten eines Quadrats zusammen: jede Tafel weiss ihre Lage selbst, eine weitere Baumart kostet so keinen Aufruf */ if (!q) gruppen.set(key, q = { name: 'wald', welt: s.welt, L: [], lo: [1e9, 1e9, 1e9], hi: [-1e9, -1e9, -1e9] }); q.L.push([s, k]); const m = f[k * 8 + 3]; q.lo = [Math.min(q.lo[0], x - s.r * m), Math.min(q.lo[1], y - s.r * m), Math.min(q.lo[2], z)]; q.hi = [Math.max(q.hi[0], x + s.r * m), Math.max(q.hi[1], y + s.r * m), Math.max(q.hi[2], z + s.h * m)]; }
		for (const q of gruppen.values()) { q.c = q.lo.map((v, j) => (v + q.hi[j]) / 2); q.r = Math.hypot(...q.hi.map((v, j) => (v - q.lo[j]) / 2)); }
	}
	function ausWelt(netze = quelle.welt) { // Gestalten und Standorte, wie der Kern sie heute uebergibt: gleiche Sorte = gleicher Name und gleiche Standorte in Folge
		const L = netze.filter(m => m.inst); for (let i = 0; i < L.length;) { let j = i + 1; while (j < L.length && L[j].name === L[i].name && L[j].n === L[i].n && L[j].inst[0] === L[i].inst[0] && L[j].inst[1] === L[i].inst[1]) ++j; const teil = L.slice(i, j), von = t => N.lies(t.v, t.i), hat = m => teil.find(t => t.mat === m), id = `${L[i].name}#${i}`, inst = L[i].inst; i = j; if (id.includes('~mittel')) continue;
			let m1 = null; for (let k = j; k < L.length && L[k].name === teil[0].name + '~mittel'; ++k) (m1 ??= {})[L[k].mat] = N.lies(L[k].v, L[k].i); const opt = { schicht: quelle.schicht?.[teil[0].name] ?? (/^neu\./.test(teil[0].name) ? 4 : undefined) /* neue Stauden des Tals: so weit zu sehen wie die des Landes */, mittel: m1 && (m1[16] || m1[18]) ? { laub: m1[16], rinde: m1[18] } : undefined };
			const rest = teil.filter(t => ![16, 17, 18].includes(t.mat)); if (hat(16) || hat(18)) baumStandorte(baumSorte(id, hat(16) && von(hat(16)), hat(18) && von(hat(18)), opt), inst); if (hat(17)) krautSorte(id, von(hat(17))).orte.push(...N.standorte(inst, QUADRAT)); if (rest.length) { const s = festSorte(id, rest.map(t => ({ mat: t.mat, v: t.v, nv: t.nv, i: t.i })), hat(17) ? 70 : undefined, opt.schicht); s.orte = { n: inst.length / 12 | 0, f: inst }; } }
	}

	const fernDa = []; // Sorten des Orts hinter dem Portal: [weg, Sorte]
	function fern(netze) { // [] beim Verlassen
		for (const [weg, s] of fernDa.splice(0)) { if (weg === baumWeg) plan.gib(s.id); weg(s); } const war = new Set([...baum, ...kraut, ...fest]); ausWelt(netze); let neu = 0;
		for (const [liste, weg] of [[baum, baumWeg], [kraut, krautWeg], [fest, festWeg]]) for (const s of liste) if (!war.has(s)) { fernDa.push([weg, s]); if (weg === baumWeg && !s.klein && (s.tafel = plan.halte(s.id)) >= 0) { T.backe(s, s.tafel); ++neu; } }
		if (neu) { T.lies(true); T.fertig(); } gruppiere(); T.gruppen(gruppen);
	}

	// ---------------------------------------------------------------- Land um das Tal: Standorte kachelweise (Web/bild/land.js), Sorten und Fernbilder erst bei Bedarf
	// Sorte S: { id, art, weit, hat, baum, kraut, fest, halter, nahe, zeigt, von, frist }. hat: was die Sorte ist (bleibt bekannt, sobald sie einmal geholt war); baum, kraut, fest: Netze auf der
	// Grafikkarte, nur solange eine nahe Kachel sie zeichnet (weit sichtbare Felsen: solange irgendeine sie haelt); zeigt: Lage des Fernbilds, das jetzt fuer sie steht, -1 keines; von: wessen Bild das ist (das eigene oder das einer Schwester)
	const landSorten = new Map(), kacheln = new Map(), schmutz = new Set(), offen = new Set(), neuTafel = new Set(), zaehler = { geholt: 0, geraeumt: 0, gebacken: 0, ms: { kern: 0, bau: 0, backen: 0 } }; let plan = null, planAlt = false, wunsch = [], planOrt = [1e9, 1e9], backen = false;
	const sorteVon = id => { let S = landSorten.get(id); if (!S) { const art = id.split('#')[0], m = quelle.land.mass?.(art); S = { id, art, schicht: m?.schicht, weit: !m || m.schicht < 4 || m.h >= 1.6 || m.r >= .45, hat: null, baum: null, kraut: null, fest: null, halter: 0, nahe: 0, zeigt: -1, von: null, frist: 0 }; landSorten.set(id, S); } return S; }; // weit: kann aus der Ferne zu sehen sein (Baum, Strauch, Fels, Wahrzeichen oder gross); alles andere wird erst geholt, wenn eine nahe Kachel es braucht
	const festDa = S => !!S.hat.fest && (S.hat.fest.weit > 150 ? S.halter > 0 : S.nahe > 0);
	const fehlt = S => { const h = S.hat; if (!h) return S.nahe > 0 || (S.halter > 0 && S.weit); return (S.nahe > 0 && ((h.baum && !S.baum) || (h.kraut && !S.kraut))) || (festDa(S) && !S.fest); };
	const zuviel = S => !!S.hat && ((S.baum && !S.nahe) || (S.kraut && !S.nahe) || (S.fest && !festDa(S)));
	function hole(S, aufnahme = false) { // Netze vom Kern holen und bauen, was jetzt gezeichnet wird. aufnahme: auch den Baum, damit sein Fernbild entstehen kann
		const t0 = performance.now(), teil = quelle.land.sorte(S.id), t1 = performance.now(), hat = m => teil.find(t => t.mat === m), von = t => N.lies(t.v, t.i), festes = L => L.filter(t => ![16, 17, 18].includes(t.mat)), rest = festes(teil), festTeile = (L = rest) => L.map(t => ({ mat: t.mat, v: t.v, nv: t.nv, i: t.i })); ++zaehler.geholt;
		if (!S.hat) { const h = S.hat = { baum: null, kraut: !!hat(17), fest: rest.length ? { weit: hat(17) ? 70 : Math.max(60, festMass(festTeile()) * 260) } : null };
			if (hat(16) || hat(18)) { let r = .1, z = .1; for (const m of [hat(16), hat(18)]) if (m) { const f = new Float32Array(m.v.buffer.slice(m.v.byteOffset, m.v.byteOffset + m.nv * 28)); for (let k = 0; k < m.nv; ++k) { r = Math.max(r, Math.hypot(f[k * 7], f[k * 7 + 1])); z = Math.max(z, f[k * 7 + 2]); } } h.baum = { r, h: z, klein: z < 2.2, genau: z <= GENAU[0] || z >= GENAU[1] }; planAlt = true; } }
		const b = S.hat.baum; if (b && !S.baum && (S.nahe > 0 || aufnahme || !b.genau)) { const f1 = aufnahme && !S.nahe ? [] : quelle.land.sorte(S.id, 1), v1 = m => { const t = f1.find(t => t.mat === m); return t && von(t); }, m1 = { laub: v1(16), rinde: v1(18) }, s = S.baum = baumSorte(S.id, hat(16) && von(hat(16)), hat(18) && von(hat(18)), { schicht: S.schicht, mittel: m1.laub || m1.rinde ? m1 : undefined }); s.land = S; if (b.r !== s.r || b.h !== s.h) planAlt = true; Object.assign(b, { r: s.r, h: s.h, klein: s.klein, genau: true }); if (!S.nahe && !aufnahme) { if (s.klein) { baumWeg(s); S.baum = null; } else { S.frist = performance.now() / 1000 + FRIST; offen.add(S); } } } // wer gleich aufgenommen wird, bleibt bis dahin stehen
		if (S.nahe > 0 && S.baum && !S.baum.klein) for (const k of kacheln.values()) if (k.nah && k.m.has(S.id)) neuTafel.add(k); // das Netz uebernimmt von der Tafel
		if (S.nahe > 0 && S.hat.kraut && !S.kraut) S.kraut = krautSorte(S.id, von(hat(17)));
		if (festDa(S) && !S.fest) S.fest = festSorte(S.id, festTeile(), hat(17) ? 70 : undefined, S.schicht, festTeile(festes(quelle.land.sorte(S.id, 1))));
		schmutz.add(S.id); zaehler.ms.kern += t1 - t0; zaehler.ms.bau += performance.now() - t1;
	}
	function raeume(S) { if (S.baum && !S.nahe) { baumWeg(S.baum); S.baum = null; } if (S.kraut && !S.nahe) { krautWeg(S.kraut); S.kraut = null; } if (S.fest && !festDa(S)) { festWeg(S.fest); S.fest = null; } ++zaehler.geraeumt; }
	function kachel(name, orte) { // orte: Map Sorte -> Float32Array, null nimmt die Kachel weg
		const alt = kacheln.get(name), jetzt = performance.now() / 1000; if (alt) { T.weg(alt.tafeln); neuTafel.delete(alt); for (const id of alt.m.keys()) { const S = landSorten.get(id); --S.halter; if (alt.nah) --S.nahe; S.frist = jetzt + FRIST; offen.add(S); schmutz.add(id); } kacheln.delete(name); planAlt = true; } if (!orte) return;
		const k = { name, m: new Map(), nah: false, tafeln: null, lo: [1e9, 1e9], hi: [-1e9, -1e9] }; kacheln.set(name, k);
		for (const [id, inst] of orte) { const S = sorteVon(id); ++S.halter; offen.add(S); k.m.set(id, { inst, baum: null, ersatz: null, kraut: null }); schmutz.add(id); for (let i = 0; i < inst.length; i += 12) for (let q = 0; q < 2; ++q) { const v = inst[i + q]; if (v < k.lo[q]) k.lo[q] = v; if (v > k.hi[q]) k.hi[q] = v; } }
		neuTafel.add(k); planAlt = true;
	}
	function nah(name, an) { const k = kacheln.get(name); if (!k || k.nah === an) return; k.nah = an; const jetzt = performance.now() / 1000; for (const id of k.m.keys()) { const S = landSorten.get(id); S.nahe += an ? 1 : -1; if (!an) S.frist = jetzt + FRIST; offen.add(S); schmutz.add(id); } neuTafel.add(k); } // nur nahe Kacheln stehen als Netze da, fernere Baeume als Tafeln
	const kette = l => { const o = new Float32Array(l.reduce((s, x) => s + x.length, 0)); let ab = 0; for (const x of l) { o.set(x, ab); ab += x.length; } return o; };
	function frisch() {
		for (const id of schmutz) { const S = landSorten.get(id), alle = [...kacheln.values()].filter(k => k.m.has(id)), hier = alle.filter(k => k.nah).map(k => k.m.get(id));
			if (S.baum) { const f = kette(hier.map(e => (e.baum ??= packe(e.inst)).f)); S.baum.orte = f.length ? { n: f.length / 8, f, w: new Uint32Array(f.buffer), u8: new Uint8Array(f.buffer) } : null; }
			if (S.kraut) S.kraut.orte = hier.flatMap(e => (e.kraut ??= N.standorte(e.inst, QUADRAT)));
			if (S.fest) { const f = kette((S.fest.weit > 150 ? alle.map(k => k.m.get(id)) : hier).map(e => e.inst)); S.fest.orte = f.length ? { n: f.length / 12, f } : null; } }
		schmutz.clear();
	}
	// Fernbilder des Landes: welche Sorte welche Lage hat, bestimmt der Plan (pflanzen/lagen.js). Eine Kachel baut ihre Tafeln neu, sobald sich fuer eine ihrer Sorten die Lage aendert
	function tafelFuer(k) {
		T.weg(k.tafeln); k.tafeln = null; let einer = false; const L = [], lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9];
		for (const [id, e] of k.m) { const S = landSorten.get(id), b = S.hat?.baum; if (!b || b.klein || S.zeigt < 0) continue; let o = e.baum ??= packe(e.inst); const [r, h] = T.masse(S.zeigt);
			if (S.von !== id) { const g = b.h * 1.02 / h; if (e.ersatz?.g !== g) { const f = o.f.slice(); for (let i = 0; i < o.n; ++i) f[i * 8 + 3] *= g; e.ersatz = { g, n: o.n, f, w: new Uint32Array(f.buffer) }; } o = e.ersatz; } // Bild einer Schwester: auf die eigene Hoehe gebracht
			const p = { orte: o, tafel: S.zeigt, allein: !(k.nah && S.baum) }, f = o.f; if (p.allein) einer = true; // allein: kein Netz da (ferne Kachel, oder es wird erst geholt), dann steht das Fernbild auch naeher als sonst. Zaehlt mit dem Fernrohr und wenn jemand schnell fliegt
			 for (let i = 0; i < o.n; ++i) { L.push([p, i]); const m = f[i * 8 + 3]; for (let q = 0; q < 3; ++q) { const v = f[i * 8 + q]; lo[q] = Math.min(lo[q], v - (q < 2 ? r * m : 1)); hi[q] = Math.max(hi[q], v + (q < 2 ? r * m : h * m)); } } }
		if (L.length) k.tafeln = T.dazu({ L, allein: einer, name: 'land', welt: 0, lo, hi, c: lo.map((v, q) => (v + hi[q]) / 2), r: Math.hypot(...hi.map((v, q) => (v - lo[q]) / 2)) });
	}
	function zeige() { for (const S of landSorten.values()) { const b = S.hat?.baum; if (!b || b.klein) continue; const von = plan.wer(S.id), l = von === null ? -1 : plan.eigen.get(von); if (l === S.zeigt && von === S.von) continue; S.zeigt = l; S.von = von; for (const k of kacheln.values()) if (k.m.has(S.id)) neuTafel.add(k); } }
	function wuensche(A) { const W = new Map(); for (const k of kacheln.values()) { let d = -1; for (const id of k.m.keys()) { const b = landSorten.get(id).hat?.baum; if (!b || b.klein) continue; if (d < 0) d = Math.hypot(Math.max(0, k.lo[0] - A.x, A.x - k.hi[0]), Math.max(0, k.lo[1] - A.y, A.y - k.hi[1])); const w = W.get(id); if (!w) W.set(id, { id, d }); else if (d < w.d) w.d = d; } } return [...W.values()]; }
	// Je Bild: holen, was fehlt (nahe Kacheln zuerst), wegraeumen, was seit FRIST niemand mehr braucht, Fernbilder aufnehmen. alles 1: nach einem Sprung und vor dem ersten Bild, alle Netze und je Art ein Fernbild (die Schwestern stehen so lange mit diesem da), 2: wirklich alles, fuer Pruefungen
	function arbeite(A, alles) {
		if (!plan) return; T.lies(alles === 2); const t0 = performance.now(), mal = teil.eile ? 2 : 1, zeit = () => alles || performance.now() - t0 < ZEIT * mal; let n = 0;
		if (offen.size) for (const S of [...offen].filter(fehlt).sort((a, b) => (b.nahe > 0) - (a.nahe > 0))) { if (n && !zeit()) break; hole(S); ++n; }
		if (planAlt || Math.hypot(A.x - planOrt[0], A.y - planOrt[1]) > 24) { wunsch = wuensche(A); planOrt = [A.x, A.y]; planAlt = false; backen = true; }
		if (backen) { let m = 0; for (; m < (alles ? 1e9 : JE_BILD * mal) && (!m || zeit()); ++m) { const [a] = plan.plane(wunsch, 1, alles === 1); if (!a) { backen = alles === 1; break; } const S = landSorten.get(a.id); if (!S.baum) hole(S, true); const t = performance.now(); T.backe(S.baum, a.lage); zaehler.ms.backen += performance.now() - t; ++zaehler.gebacken; if (!S.nahe) { baumWeg(S.baum); S.baum = null; } } if (m) T.fertig(); zeige(); if (alles === 2) T.lies(true); }
		for (const S of offen) { if (fehlt(S)) continue; if (!zuviel(S)) offen.delete(S); else if (alles || t0 / 1000 > S.frist) { raeume(S); offen.delete(S); } }
		for (const k of neuTafel) if (kacheln.get(k.name) === k) tafelFuer(k); neuTafel.clear();
	}

	// ---------------------------------------------------------------- Sieben
	// Entfernungen: bis G.nah zaehlt jeder Meter voll, dahinter kuerzt die Guete. hin: Meter -> gerechnet, her: zurueck. Gleich gerechnet wie in programme.js
	const NV = G.nah ?? 50, reich = { x: 1, hin: d => (d < NV ? d : NV + (d - NV) / G.weite) * reich.x, her: e => { const q = e / reich.x; return q < NV ? q : NV + (q - NV) * G.weite; } };
	const wiese = d => { const t = Math.max(0, Math.min(1, (d - NV) / (NV * .4))); return 1 + (G.gras - 1) * t * t * (3 - 2 * t); };
	const weltVon = id => (fernVon(id) ? 2 + fernVon(id) : /^(neu\.)?himmel/.test(id) ? 1 : /^(neu\.)?tiefe/.test(id) ? 2 : 0), da = s => { const z = u.uAuge.value.z, h = quelle.verborgen, f = fernHier(u.uAuge.value.x, z, u.uAuge.value.y); return (s.welt > 2 || f ? f > 0 && s.welt === 2 + f : s.welt === 1 ? u.uWelt.value.w > 0 && z > -60 : s.welt === 2 ? z < 46 : z > -150) && !(h?.size && h.has(s.name)); }; // wie Show::geoVisible im Kern: der Himmel erst, wenn er offen ist
	// Verdecktes faellt weg, bevor es kopiert wird (hinter Bergen, Fels, Haeusern, von der Hoehle aus die Wiese draussen). Nur fuer die Kamera: Schatten werfen auch Verdeckte. Ganz nahe wird nicht gefragt
	const blick = sch => (sch || B.ohneVerdeckung ? null : quelle.sieht), zellen = new Map(); let nrBild = 0; // Gras aller Sorten teilt sich die Antwort je Quadrat
	const zelle = q => { const k = `${q.ix},${q.iy},${Math.floor(q.c[2] / 120)}`; let z = zellen.get(k); if (!z) zellen.set(k, z = { z0: 1e9, z1: -1e9, nr: -1, an: 1 }); z.z0 = Math.min(z.z0, q.z0); z.z1 = Math.max(z.z1, q.z1); return z; };
	const offenliegt = (frei, q) => { const z = q.zelle ??= zelle(q); if (z.nr !== nrBild) { z.nr = nrBild; const h = q.m / 2 + 1; z.an = frei(q.c[0] - h, q.c[1] - h, z.z0 - .5, q.c[0] + h, q.c[1] + h, z.z1 + 3); if (!z.an) ++stand.verdeckt; } return z.an; };
	function siebeKraut(F, sicht, A, zuege, bis) { // A: Auge, bis: Entfernung, ab der nichts mehr waechst (Schatten: kleiner)
		const g0 = reich.her(S.WEITEN.halm1[1]), g1 = reich.her(S.WEITEN.halm2[1]), frei = blick(F.kaskade !== undefined); stand.gras = 0;
		for (const s of kraut) { const [z0, z1, z2] = zuege(s); z0.leer(); z1.leer(); z2.leer();
			for (const q of da(s) ? s.orte : []) { const dx = Math.max(0, Math.abs(A.x - q.c[0]) - q.m / 2), dy = Math.max(0, Math.abs(A.y - q.c[1]) - q.m / 2), dz = Math.max(0, q.z0 - A.z, A.z - q.z1), d0 = Math.hypot(dx, dy, dz) - .8; if (d0 > bis) continue; if (!sicht.xyz(q.c[0], q.c[1], q.c[2], q.r + s.netz.r) || (frei && d0 > 6 && !offenliegt(frei, q))) continue;
				const d1 = Math.hypot(Math.abs(A.x - q.c[0]) + q.m / 2, Math.abs(A.y - q.c[1]) + q.m / 2, Math.max(Math.abs(q.z0 - A.z), Math.abs(q.z1 - A.z))) + .8, n = Math.min(q.n, Math.ceil(q.n * Math.min(1, S.bueschel(reich.hin(Math.max(0, d0))) * wiese(d0)))), stufe = d => (d < g0 ? 0 : d < g1 ? 1 : 2), a = stufe(d0), b = stufe(d1);
				if (a === b || z0 === z1) { (a === 0 ? z0 : a === 1 ? z1 : z2).nimm(q.daten, 0, n); continue; }
				const f = q.orte ??= new Float32Array(q.daten.buffer); let ab = 0, war = -1; for (let j = 0; j <= n; ++j) { const o = j * 7, w = j === n ? -2 : stufe(Math.hypot(f[o] - A.x, f[o + 1] - A.y, f[o + 2] - A.z)); if (w !== war) { if (war >= 0) (war === 0 ? z0 : war === 1 ? z1 : z2).nimm(q.daten, ab, j - ab); ab = j; war = w; } } }
			for (const z of new Set([z0, z1, z2])) { z.fertig(); stand.gras += z.dreiecke; } }
	}
	const STAUDE = G.stufe === 'mittel' || G.stufe === 'leicht' ? [9, 11] : [14, 17]; // jede Staude ist ein Aufruf: ein Netz fuer alle Standorte, das volle erst, wenn die naechste so nah steht. Schatten wirft sie keinen
	const glatt = (a, b, x) => { const t = Math.max(0, Math.min(1, (x - a) / (b - a))); return t; };
	function siebeBaum(F, sicht, A, sch) { // sch: Schattenpass, dort nur die mittlere Fassung
		const frei = blick(sch), fern = FERN.map(reich.her); stand.baum = sch ? stand.baum : 0;
		for (const s of baum) { const o = s.orte, [z0, z1] = sch ? [s.schatten, s.schatten] : s.zuege; z0.leer(); z1.leer(); if (o && da(s)) { const f = o.f, w = o.w, tf = fernbild(s), staude = !!s.regel && s.regel === Q.kraut, nah = staude ? ((s.voll = reich.hin(s.naechste ?? 1e9) < STAUDE[s.voll ? 1 : 0]) ? [1e8, 1e9] : [-2, -1]) : NAH.map(reich.her), ende = staude ? Math.min(Q.klein[1], 34 + s.h * 70) : 0, k0 = staude ? [ende * .8, ende] : s.regel ? Q.klein : [120, 150], weit = tf ? fern[1] : s.klein ? reich.her(k0[1]) : 1e9, /* eine Staude verblasst, wenn sie wenige Bildpunkte hoch ist */ kraut_ = sch && staude ? -1 : 1e9; if (!sch) s.naechste = 1e9;
			for (let i = 0; i < o.n; ++i) { const p = i * 8, x = f[p], y = f[p + 1], z = f[p + 2], m = f[p + 3], d = Math.hypot(x - A.x, y - A.y, z + s.h * m * .5 - A.z); if (d > weit + (sch ? 6 : 0) || d > kraut_) continue; const c = s.regel ? anteil(s.regel, reich.hin(d), rang(x, y)) : 1; if (c <= 0) continue; if (!sicht.xyz(x, y, z + s.h * m * .5, m * Math.hypot(s.r, s.h * .5) + 1)) continue; if (frei && d > 18 + s.r * m) { const h = s.r * m + .6; if (!frei(x - h, y - h, z - .6, x + h, y + h, z + s.h * m + .8)) { ++stand.verdeckt; continue; } }
				const setze = (q, blende) => { const e = q.eins(), W_ = q.worte; for (let j = 0; j < 7; ++j) W_[e + j] = w[p + j]; ablage[0] = blende; W_[e + 7] = ablageW[0]; };
				if (sch) { setze(z1, 2); continue; } s.naechste = Math.min(s.naechste, d); const a = 1 - glatt(nah[0], nah[1], d), b = tf ? 1 - glatt(fern[0], fern[1], d) : s.klein ? Math.min(c, 1 - glatt(reich.her(k0[0]), reich.her(k0[1]), d)) : 1; const g = staude ? Math.min(a, b) : Math.min(a, c); if (a > 0 && g > 0) setze(z0, g >= 1 ? 2 : g); if (a < 1 && b > 0) setze(z1, a > 0 ? a - 1 : b >= 1 ? 2 : b); } }
			if (sch) z1.fertig(); else { z0.fertig(); z1.fertig(); stand.baum += z0.dreiecke + z1.dreiecke; } }
	}
	const ablage = new Float32Array(1), ablageW = new Uint32Array(ablage.buffer);
	function siebeFest(F, sicht, A, sch) {
		const frei = blick(sch);
		for (const s of fest) { const kurz = sch && s.regel && s.regel === Q.kraut ? -1 : 1e9, z0 = sch ? s.schatten : s.zug, z1 = sch ? z0 : s.fern, grenze = sch ? 1e9 : reich.her(s.grenze); z0.leer(); z1?.leer(); const o = s.orte; if (o && da(s)) for (let i = 0; i < o.n; ++i) { const p = i * 12, f = o.f, m = f[p + 3], d = Math.hypot(f[p] - A.x, f[p + 1] - A.y, f[p + 2] - A.z), weit = reich.her(s.weit * Math.max(.5, m)); if (d > weit || d > kurz || !sicht.xyz(f[p], f[p + 1], f[p + 2], s.r * m + .2)) continue; if (frei && d > 10 + s.r * m) { const h = s.r * m + .3; if (!frei(f[p] - h, f[p + 1] - h, f[p + 2] - h, f[p] + h, f[p + 1] + h, f[p + 2] + h)) { ++stand.verdeckt; continue; } } const c = s.regel ? anteil(s.regel, reich.hin(d), rang(f[p], f[p + 1])) : 1; if (c <= 0) continue; const z = d < grenze * m ? z0 : z1; if (!z) continue; const e = z.eins(), D = new Float32Array(z.worte.buffer, e * 4, 12); for (let j = 0; j < 12; ++j) D[j] = f[p + j]; D[3] = m * c * (1 - glatt(weit * .86, weit, d)); } z0.fertig(); if (z1 !== z0) z1?.fertig(); }
	}

	const siebe = F => { const A = F.kamera.position; ++nrBild; stand.verdeckt = 0; siebeKraut(F, F.sicht, A, s => s.zuege, reich.her(S.WEITEN.ende[1])); siebeBaum(F, F.sicht, A, false); siebeFest(F, F.sicht, A, false); T.bild(F); stand.tafel = T.dreiecke; };

	const teil = {
		eile: false, // setzt land.js, solange nach einer Ankunft noch Kacheln fehlen
		name: 'pflanzen', bausteine: ['wind', 'wiese'], stand, kachel, nah, sorten: { kraut, baum, fest }, gruppen, get karten() { return K; }, get tafeln() { return T; },
		// Alles Anstehende sofort: Sorten holen, Unbenutztes wegraeumen, Fernbilder aufnehmen. land.js ruft das nach einem Sprung, Pruefungen vor einer Messung
		// Ohne F wird wirklich alles fertig, mit F genug fuer das erste Bild
		fuelle(F) { if (!T) return; arbeite(u.uAuge.value, F ? 1 : 2); if (schmutz.size) frisch(); if (F) siebe(F); }, // F: gleich noch einmal sieben, damit das Neue schon in diesem Bild steht
		// Zahlen fuer Pruefungen und Messungen: was vom Land gerade geladen ist und wie die Fernbilder vergeben sind
		lager() { let bekannt = 0, netze = 0, ersatz = 0, ohne = 0, gewollt = 0; for (const S of landSorten.values()) { if (S.hat) ++bekannt; if (S.baum || S.kraut || S.fest) ++netze; const b = S.hat?.baum; if (S.halter > 0 && b && !b.klein) { ++gewollt; if (S.zeigt < 0) ++ohne; else if (S.von !== S.id) ++ersatz; } }
			return { sorten: landSorten.size, bekannt, netze, kacheln: kacheln.size, offen: offen.size, fernbilder: { lagen: T?.platz ?? 0, belegt: plan?.eigen.size ?? 0, tal: plan?.feste ?? 0, gewollt, ersatz, ohne }, ...zaehler, ms: Object.fromEntries(Object.entries(zaehler.ms).map(([n, v]) => [n, Math.round(v)])) }; },
		frueh: () => vorarbeit ??= (async () => { // was die Welt nicht braucht: Laubkarten und die Programme aller Sorten (gleicher Text, gleiches Programm)
			await mache(); tritt = trittfeld(B); await B.uebersetze([tritt.stoff, ...aufnahme(B), stoffe.kraut, stoffe.krautS, ...Object.values(stoffe.baum(1)), B.weltstoff(1, { instanz: true }), B.weltstoff(1, { instanz: true, art: 'schatten' })]); K = await karten(B, G.stufe === 'voll' ? 512 : 256); eigen.uKarten.value = K.bild; eigen.uKartenMass.value = K.mass; eigen.uKartenK.value.set(K.kante, K.stufen);
		})(),
		async laden(melde) {
			await this.frueh(); melde?.(.2);
			ausWelt(); melde?.(.4); const tal = baum.filter(s => !s.klein); plan = lagen(quelle.land ? Math.max(LAGEN[G.stufe] ?? 96, tal.length + 32) : Math.max(1, tal.length)); T = await tafeln(B, { eigen, reich, WALD, FERN, da, platz: plan.platz });
			for (const [k, s] of tal.entries()) { s.tafel = plan.halte(s.id); T.backe(s, s.tafel); melde?.(.4 + .4 * (k + 1) / tal.length); await 0; } T.lies(true); T.fertig(); gruppiere(); T.gruppen(gruppen); melde?.(.8);
			await B.uebersetze([stoffe.kraut, stoffe.krautS, ...baum.flatMap(s => Object.values(s.stoff)), ...T.stoffe]); melde?.(1);
		},
		bild(F) {
			const t0 = performance.now(), A = F.kamera.position; arbeite(A, F.sprung ? 1 : 0); if (schmutz.size) frisch(); stand.lager = performance.now() - t0; const fov = Math.tan(F.kopf.fov[0] * Math.PI / 360) / .93; reich.x = Math.max(.35, Math.min(1.25, fov)); eigen.uReich.value.set(reich.x, 2 * Math.tan(F.kopf.fov[0] * Math.PI / 360) / B.groesse.b, 0, G.gras);
			tritt.bild(F); siebe(F); zeit = performance.now() - t0; stand.ms = zeit;
		},
		fern,
		fest(P) { B.zeichne(farbe, P.kamera); T.fest(P); },
		schatten(P) { const A = B.u.uAuge.value, k = P.kaskade ?? 0; if (P.ruhend !== false) { siebeBaum(P, P.sicht, A, true); siebeFest(P, P.sicht, A, true); } for (const s of baum) for (const o of s.schatten.netze) o.visible = P.ruhend !== false && s.schatten.n > 0; for (const s of fest) for (const o of s.schatten.netze) o.visible = P.ruhend !== false && s.schatten.n > 0;
			const gras = P.ruhend !== true && (P.gras ?? k < 1); if (gras) siebeKraut(P, P.sicht, A, s => [s.schatten, s.schatten, s.schatten], 38); for (const s of kraut) for (const o of s.schatten.netze) o.visible = gras && s.schatten.n > 0; B.zeichne(schatten, P.kamera); if (P.ruhend !== false) T.schatten(P); },
		frei() { for (const s of [...baum]) baumWeg(s); for (const s of [...kraut]) krautWeg(s); for (const s of [...fest]) festWeg(s); T?.frei(); tritt?.frei(); K?.ziel.dispose(); },
	};
	return teil;
}
