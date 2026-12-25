// Schriftzug im Plattstich: jeder Buchstabe besteht aus gelegten Leinenfaeden, die einer nach dem andern entstehen und sich wieder auftrennen lassen.
//   const s = schriftzug('AETHERIA', hoehe, dichte);  s.breit s.hoch s.fuss (Punkt, an dem der letzte Faden herauskommt) s.stiche
//   s.weiter(n)  naeht n Stiche weiter und gibt die Stelle der Nadel zurueck;  s.trenne(n) zieht n Stiche von vorn heraus
import { wuerfel, leinwand } from './gewebe.js';

// Zuege je Buchstabe: Punkte in Versalhoehen (y nach unten), dazu die Breite an gleichmaessig verteilten Stellen
const Z = (punkte, breiten, glatt = true) => ({ punkte, breiten, glatt }), STAMM = [.215, .17, .16, .17, .215], A = [Z([[.40, -.02], [.02, 1]], [.07, .085, .10, .17]), Z([[.375, -.03], [.80, 1]], [.13, .185, .18, .235]), Z([[.15, .70], [.40, .655], [.66, .68]], [.075, .085, .075])];
const ZUEGE = {
	A: { breit: .82, zuege: A },
	E: { breit: .64, zuege: [Z([[.60, .15], [.47, .02], [.26, .03], [.09, .28], [.09, .72], [.27, .97], [.48, .98], [.63, .84]], [.12, .075, .12, .19, .195, .13, .08, .10]), Z([[.12, .50], [.34, .485], [.55, .455]], [.075, .085, .15])] },
	T: { breit: .74, zuege: [Z([[.0, .10], [.36, .035], [.74, .055]], [.17, .095, .085, .095, .17]), Z([[.37, .04], [.365, 1]], [.15, .17, .165, .17, .225])] },
	H: { breit: .74, zuege: [Z([[.10, 0], [.095, 1]], STAMM), Z([[.12, .56], [.36, .475], [.62, .50]], [.08, .09, .08]), Z([[.64, 0], [.65, 1]], STAMM)] },
	R: { breit: .74, zuege: [Z([[.10, 0], [.095, 1]], STAMM), Z([[.06, .055], [.34, .015], [.55, .14], [.54, .37], [.34, .52], [.13, .525]], [.09, .09, .15, .18, .14, .075]), Z([[.27, .53], [.47, .78], [.62, .955], [.80, .99]], [.10, .175, .175, .07])] },
	I: { breit: .22, zuege: [Z([[.11, 0], [.11, 1]], STAMM)] },
};
const LUECKE = { AE: .10, ET: .10, TH: .11, HE: .13, ER: .12, RI: .10, IA: .08 };

const kurve = (p, t) => { // Catmull-Rom durch alle Punkte, t 0..1
	const n = p.length - 1, f = Math.min(t * n, n - 1e-6), i = Math.floor(f), k = f - i, a = p[Math.max(0, i - 1)], b = p[i], c = p[i + 1], d = p[Math.min(n, i + 2)];
	return [0, 1].map(j => .5 * (2 * b[j] + (c[j] - a[j]) * k + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * k * k + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * k * k * k));
};
const breiteBei = (b, t) => { const f = t * (b.length - 1), i = Math.min(b.length - 2, Math.floor(f)), k = f - i, s = k * k * (3 - 2 * k); return b[i] + (b[i + 1] - b[i]) * s; };
const mische = (a, b, k) => a.map((v, i) => Math.round(v + (b[i] - v) * k)), farbe = c => `rgb(${c[0]},${c[1]},${c[2]})`;
const TIEF = [150, 116, 66], MITTE = [226, 205, 160], HELL = [255, 249, 231];

export function schriftzug(wort, S, dichte = 1) {
	const P = Math.min(2, dichte), h = S * P, faden = Math.max(1.5 * P, h * .0155), rand = h * .22, r = wuerfel(11), L = []; let x = 0;
	[...wort].forEach((b, i) => {
		if (i) x += LUECKE[wort[i - 1] + b] ?? .10; const G = ZUEGE[b];
		for (const z of G.zuege) {
			const N = 160, Q = Array.from({ length: N + 1 }, (_, k) => kurve(z.punkte, k / N)), weg = [0]; for (let k = 1; k <= N; ++k) weg.push(weg[k - 1] + Math.hypot(Q[k][0] - Q[k - 1][0], Q[k][1] - Q[k - 1][1]));
			const lang = weg[N], schritt = faden * .80 / h, n = Math.max(2, Math.round(lang / schritt)); let j = 0;
			for (let s = 0; s <= n; ++s) {
				const soll = s / n * lang; while (j < N - 1 && weg[j + 1] < soll) ++j; const k = (soll - weg[j]) / Math.max(1e-6, weg[j + 1] - weg[j]), p = [Q[j][0] + (Q[j + 1][0] - Q[j][0]) * k, Q[j][1] + (Q[j + 1][1] - Q[j][1]) * k], a = Q[Math.max(0, j - 2)], c = Q[Math.min(N, j + 3)], dl = Math.hypot(c[0] - a[0], c[1] - a[1]) || 1, dx = (c[0] - a[0]) / dl, dy = (c[1] - a[1]) / dl;
				let nx = -dy + dx * .34, ny = dx + dy * .34; const nl = Math.hypot(nx, ny); nx /= nl; ny /= nl; if (ny > 0 || (ny === 0 && nx > 0)) { nx = -nx; ny = -ny; } // Ende 0 liegt oben: dorther kommt das Licht
				const w = breiteBei(z.breiten, s / n) * .5, e0 = w * (1 + (r() - .5) * .10), e1 = w * (1 + (r() - .5) * .10), glanz = Math.abs(nx * -.45 + ny * -.89);
				L.push([(x + p[0] + nx * e0) * h + rand, (p[1] + ny * e0) * h + rand, (x + p[0] - nx * e1) * h + rand, (p[1] - ny * e1) * h + rand, Math.min(1, .30 + .62 * glanz + (r() - .5) * .16)]);
			}
		} x += G.breit;
	});
	const c = leinwand(Math.ceil(x * h + rand * 2), Math.ceil(h * 1.02 + rand * 2)), z = c.getContext('2d'); z.lineCap = 'round'; let an = 0, ab = 0;
	const strich = (q, k0, k1, d, f, ox = 0, oy = 0) => { z.strokeStyle = f; z.lineWidth = d; z.beginPath(); z.moveTo(q[0] + (q[2] - q[0]) * k0 + ox, q[1] + (q[3] - q[1]) * k0 + oy); z.lineTo(q[0] + (q[2] - q[0]) * k1 + ox, q[1] + (q[3] - q[1]) * k1 + oy); z.stroke(); };
	const naehe = q => { const f = mische(MITTE, HELL, q[4]); strich(q, 0, 1, faden * 1.35, farbe(TIEF), faden * .12, faden * .30); strich(q, 0, 1, faden * .92, farbe(mische(TIEF, f, .62))); strich(q, .02, .80, faden * .86, farbe(f)); strich(q, .14, .46, faden * .46, farbe(mische(f, HELL, .75)), -faden * .08, -faden * .10); };
	const punkt = i => { const q = L[Math.max(0, Math.min(L.length - 1, i))]; return i % 2 ? [q[0] / P, q[1] / P] : [q[2] / P, q[3] / P]; };
	return {
		bild: c, breit: c.width / P, hoch: c.height / P, rand: rand / P, stiche: L.length, fuss: [(x - .10) * S + rand / P, S + rand / P], links: rand / P,
		get fertig() { return an >= L.length; }, get leer() { return ab >= L.length; },
		weiter(n) { for (const e = Math.min(L.length, an + n); an < e; ++an) naehe(L[an]); return punkt(an - 1); },
		trenne(n) { z.globalCompositeOperation = 'destination-out'; for (const e = Math.min(L.length, ab + n); ab < e; ++ab) strich(L[ab], -.04, 1.04, faden * 2.1, '#000', 0, faden * .1); z.globalCompositeOperation = 'source-over'; return punkt(ab - 1); },
	};
}
