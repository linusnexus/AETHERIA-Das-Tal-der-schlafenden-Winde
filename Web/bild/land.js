// Teil «land»: Boden und Pflanzen des Landes um das Tal, kachelweise um den Betrachter. Die grobe Fassung (Zelle 10 m) liegt schon in der Welt (Kerngruppen «land.<x>.<y>»),
// hier kommen nahe Kacheln in 2.5 und 5 m dazu; die grobe Kachel ist dann verborgen. Pflanzen gehen an den Teil «pflanzen»: nahe als Netze, ferne als Tafeln.
// Je Bild wird eine Kachel geholt, die dringendste zuerst. Vor dem ersten Bild und nach einem Sprung (Laden, Portal) alles im Umkreis SOFORT auf einmal, noch bevor gezeichnet wird;
// der Rest folgt danach mit EILE ms je Bild, bis alles steht.
const talmitte = (i, j) => Math.hypot(Math.max(Math.abs(i - 32), Math.abs(i - 31)), Math.max(Math.abs(j - 32), Math.abs(j - 31))) * 40 < 318; // dort liegt das alte Tal mit eigener Wiese
const K = 160, HALB = 1280, ZAHL = 16, RADIUS = 1250, FEIN = [70, 330], RAND = 24, WUCHS = 900, NAH = 165, HALM = 40, TEPPICH = 125, SOFORT = 260, EILE = 8; // Entfernungen vom Auge zum Rand der Kachel in m
import { fernHier } from './fern.js';
import { gebieteVon } from './gebiete.js';
export default function land(B) {
	let fern = false; // hinter einem Portal: vom Land ist nichts zu sehen
	const N = B.netze, da = new Map(), liste = []; let wald = 0, dreiecke = 0; const szenen = {}, sz = n => (szenen[n] ??= N.szene());
	for (let y = 0; y < ZAHL; y++) for (let x = 0; x < ZAHL; x++) { const x0 = x * K - HALB, y0 = y * K - HALB, mx = x0 + K / 2, my = y0 + K / 2; if (Math.max(Math.abs(mx), Math.abs(my)) < 320) continue; if (Math.hypot(Math.max(0, Math.abs(mx) - K / 2), Math.max(0, Math.abs(my) - K / 2)) > RADIUS) continue; liste.push({ x, y, x0, y0, name: `land.${x}.${y}`, d: 1e9, stufe: 2, wuchs: false }); }
	const teppich = new Map(); let mitte = ''; // Rasen: Kacheln zu 40 m, nur nahe um den Betrachter; Kennung -> { name, x, y, da }
	function rasen([x, y]) { // eine Kachel je Bild, die naechste zuerst; -> true, wenn noch etwas fehlt
		const cx = Math.floor((x + HALB) / HALM), cy = Math.floor((y + HALB) / HALM), n = Math.ceil(TEPPICH / HALM), d = t => Math.hypot(Math.max(0, t.x * HALM - HALB - x, x - (t.x + 1) * HALM + HALB), Math.max(0, t.y * HALM - HALB - y, y - (t.y + 1) * HALM + HALB));
		if (mitte !== cx + ',' + cy) { mitte = cx + ',' + cy; for (const t of [...teppich.values()]) if (d(t) > TEPPICH + HALM) { if (t.da) B.teile.pflanzen?.kachel?.(t.name, null); teppich.delete(t.name); } for (let j = cy - n; j <= cy + n; j++) for (let i = cx - n; i <= cx + n; i++) { const name = `rasen.${i}.${j}`; if (i >= 0 && j >= 0 && i < 64 && j < 64 && !talmitte(i, j) && !teppich.has(name)) teppich.set(name, { name, x: i, y: j, da: false }); } }
		let best = null, w = TEPPICH; for (const t of teppich.values()) if (!t.da && d(t) < w) { best = t; w = d(t); } if (!best) return false; best.da = true; const m = q().rasen(best.x, best.y); if (m.size) { B.teile.pflanzen?.kachel?.(best.name, m); B.teile.pflanzen?.nah?.(best.name, true); } return true;
	}
	const q = () => B.quelle.land, stufeFuer = k => { const a = k.stufe === 0 ? FEIN[0] + RAND : FEIN[0], b = k.stufe <= 1 ? FEIN[1] + RAND : FEIN[1]; return k.d < a ? 0 : k.d < b ? 1 : 2; };
	function weg(k) { const t = da.get(k.name); if (!t) return; N.loesche(t.V); N.loesche(t.I); N.frei(t.geo); da.delete(k.name); }
	function boden(k, stufe) {
		if (stufe === 2) { weg(k); k.stufe = 2; B.quelle.verborgen.delete(k.name); return; }
		const m = q().kachel(k.x, k.y, stufe).find(e => e.mat === 0); weg(k); k.stufe = stufe; if (!m) return; const V = N.puffer(m.v), I = N.indexpuffer(m.i), geo = N.index(N.ecken28(new B.THREE.BufferGeometry(), V, m.nv), I, m.ni), f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7); let lo = 1e9, hi = -1e9; for (let j = 2; j < f.length; j += 7) { if (f[j] < lo) lo = f[j]; if (f[j] > hi) hi = f[j]; }
		da.set(k.name, { V, I, geo, ni: m.ni, ...gebieteVon(m.v, m.nv), x: k.x0 + K / 2, y: k.y0 + K / 2, z: (lo + hi) / 2, h: (hi - lo) / 2 + .5, r: Math.hypot(K * .7072, (hi - lo) / 2), netze: {} }); B.quelle.verborgen.add(k.name);
	}
	function eins(bis = 1e9) { // dringendste Arbeit bis zu dieser Entfernung: { k, was }, null wenn alles steht
		let best = null, wert = 1e9; for (const k of liste) { if (k.d > bis) continue; const s = stufeFuer(k); if (s !== k.stufe && k.d - (s < k.stufe ? 200 : 0) < wert) { best = { k, s }; wert = k.d - (s < k.stufe ? 200 : 0); } const w = k.d < (k.wuchs ? WUCHS + 80 : WUCHS); if (w !== k.wuchs && k.d < wert) { best = { k, w }; wert = k.d; } } return best;
	}
	function tu(a) { if (a.s !== undefined) boden(a.k, a.s); else { a.k.wuchs = a.w; wald += a.w ? 1 : -1; B.teile.pflanzen?.kachel?.(a.k.name, a.w ? q().pflanzen(a.k.x, a.k.y) : null); B.teile.pflanzen?.nah?.(a.k.name, a.k.d < NAH); } }
	function miss([x, y]) { for (const k of liste) { const war = k.d; k.d = Math.hypot(Math.max(0, k.x0 - x, x - k.x0 - K), Math.max(0, k.y0 - y, y - k.y0 - K)); if (k.wuchs && (war < NAH) !== (k.d < NAH)) B.teile.pflanzen?.nah?.(k.name, k.d < NAH); } }
	function zeichne(zweck, stoff, sicht, kamera, weit = 1e9, nimmt = null) { const sieht = zweck[0] === 's' || B.ohneVerdeckung ? null : B.quelle.sieht, s = sz(zweck), [x, y, z] = [B.u.uAuge.value.x, B.u.uAuge.value.y, B.u.uAuge.value.z]; s.children.length = 0; for (const t of da.values()) if ((!nimmt || nimmt(t)) && Math.hypot(t.x - x, t.y - y, t.z - z) - t.r < weit && sicht.xyz(t.x, t.y, t.z, t.r) && (!sieht || sieht(t.x - K / 2, t.y - K / 2, t.z - t.h, t.x + K / 2, t.y + K / 2, t.z + t.h))) { const o = t.netze[zweck] ??= N.netz(t.geo, stoff); o.material = stoff; s.children.push(o); dreiecke += t.ni / 3; } if (s.children.length) B.zeichne(s, kamera); }
	let erst = true, eile = false;
	return {
		name: 'land', stand: () => ({ boden: da.size, wald, dreiecke }),
		bild(F) {
			fern = fernHier(F.kopf.eye[0], F.kopf.eye[2], F.kopf.eye[1]) > 0; if (!q()) return; dreiecke = 0; miss(F.kopf.eye); if (F.kopf.eye[2] > 230 || F.kopf.eye[2] < -60) return; // Himmel und Tiefe: hier unten bleibt alles, wie es ist
			const P = B.teile.pflanzen;
			if (erst || F.sprung) { erst = false; for (let a = eins(SOFORT); a; a = eins(SOFORT)) tu(a); while (rasen(F.kopf.eye)); P?.fuelle?.(F); eile = true; return; }
			const t0 = performance.now(); do { const a = eins(); if (a) tu(a); else if (!rasen(F.kopf.eye)) { eile = false; break; } } while (eile && performance.now() - t0 < EILE); if (P) P.eile = eile;
		},
		schatten(P) { if (q() && !fern && P.ruhend !== false) zeichne('schatten' + P.kaskade, B.weltstoff(0, { art: 'schatten' }), P.sicht, P.kamera); },
		tiefe(P) { if (q() && !fern) zeichne('tiefe', B.weltstoff(0, { art: 'tiefe' }), P.sicht, P.kamera, 160); },
		fest(P) { if (q() && !fern) for (const z of B.gebiete.zuege(da.values())) zeichne(z.zweck, z.stoff, P.sicht, P.kamera, 1e9, z.nimmt); },
		frei() { for (const k of liste) weg(k); },
	};
}
