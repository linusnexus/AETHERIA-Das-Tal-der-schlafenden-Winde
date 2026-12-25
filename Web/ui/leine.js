// Schnuere, Drachen und Klammern: alles, was im Menue im Wind haengt. Gezeichnet auf eine Leinwand ueber dem Spielbild, Masse in CSS-Punkten.
//   const t = tuch(eltern);  t.neu(dt) je Bild, danach Schnuere zeichnen: seil(...).zeichne(t.z)
import { el } from './bausteine.js';
import { wuerfel } from './gewebe.js';

export const ROT = { tief: '#6f1a10', mitte: '#d8452c', hell: '#ff9d7c' }, HANF = { tief: '#5a4528', mitte: '#c2a273', hell: '#efdcb2' };
const klemm = (x, a = 0, b = 1) => Math.min(b, Math.max(a, x));

/** Ruhiger Wind aus drei Wellen, dazu Boeen: -1..1 */
export const wind = (t, ort = 0) => .55 * Math.sin(t * .83 + ort * .011) + .30 * Math.sin(t * 1.71 + ort * .023 + 1.3) + .15 * Math.sin(t * 3.9 + ort * .05 + .4);

export function tuch(eltern, klasse = 'leinwand') {
	const c = el('canvas.' + klasse, { 'aria-hidden': 'true' }), z = c.getContext('2d'), t = { c, z, b: 0, h: 0, neu() {
		const P = Math.min(2, devicePixelRatio || 1) * (innerWidth * innerHeight > 3e6 ? .75 : 1), b = c.clientWidth, h = c.clientHeight, B = Math.round(b * P), H = Math.round(h * P); t.b = b; t.h = h; if (c.width !== B || c.height !== H) { c.width = B; c.height = H; } z.setTransform(P, 0, 0, P, 0, 0); z.clearRect(0, 0, b, h); z.lineCap = z.lineJoin = 'round'; return t;
	}, /* Lage eines Elements auf dem Tuch; bleibt richtig, waehrend die Seite noch hereingleitet */ ort(e) { const q = e.getBoundingClientRect(), o = c.getBoundingClientRect(); return new DOMRect(q.x - o.x, q.y - o.y, q.width, q.height); } }; eltern.prepend(c); return t;
}

/** Schnur zwischen zwei Punkten, mit Traegheit (Verlet). lang: wie viel laenger als die Luftlinie, damit sie durchhaengt */
export function seil(n = 28, { lang = 1.06, schwere = 900, zug = 1 } = {}) {
	const p = Array.from({ length: n }, () => [0, 0, 0, 0]); let da = false; const S = {
		p, lang, setze(a, b, durch = .08) { const d = Math.hypot(b[0] - a[0], b[1] - a[1]); p.forEach((q, i) => { const k = i / (n - 1); q[0] = q[2] = a[0] + (b[0] - a[0]) * k; q[1] = q[3] = a[1] + (b[1] - a[1]) * k + Math.sin(k * Math.PI) * d * durch; }); da = true; },
		schritt(dt, a, b, t, staerke = 60) {
			if (!da) S.setze(a, b); const D = Math.hypot(b[0] - a[0], b[1] - a[1]), l = D * S.lang / (n - 1), f = Math.min(dt, 1 / 30); for (let i = 1; i < n - 1; ++i) { const q = p[i], vx = (q[0] - q[2]) * .985, vy = (q[1] - q[3]) * .985; q[2] = q[0]; q[3] = q[1]; q[0] += vx + wind(t * 1.4, q[0] + q[1]) * staerke * f * f * 18; q[1] += vy + (schwere + wind(t * 2.1, q[0] * 2) * staerke * 3) * f * f * zug; }
			for (let r = 0; r < 14; ++r) { p[0][0] = a[0]; p[0][1] = a[1]; p[n - 1][0] = b[0]; p[n - 1][1] = b[1]; for (let i = 0; i + 1 < n; ++i) { const u = p[i], v = p[i + 1], dx = v[0] - u[0], dy = v[1] - u[1], d = Math.hypot(dx, dy) || 1, k = (d - l) / d * .5; if (d < l && r > 8) continue; const ui = i ? 1 : 0, vi = i + 1 < n - 1 ? 1 : 0, s = ui + vi || 1; u[0] += dx * k * 2 * ui / s; u[1] += dy * k * 2 * ui / s; v[0] -= dx * k * 2 * vi / s; v[1] -= dy * k * 2 * vi / s; } }
		},
		bei(k) { const f = klemm(k) * (n - 1), i = Math.min(n - 2, Math.floor(f)), t = f - i; return [p[i][0] + (p[i + 1][0] - p[i][0]) * t, p[i][1] + (p[i + 1][1] - p[i][1]) * t]; },
		zeichne(z, d, farben = ROT, bis = 1) { schnur(z, p.slice(0, Math.max(2, Math.ceil(n * bis))), d, farben); },
	}; return S;
}

function bahn(z, p) { z.beginPath(); z.moveTo(p[0][0], p[0][1]); for (let i = 1; i < p.length - 1; ++i) z.quadraticCurveTo(p[i][0], p[i][1], (p[i][0] + p[i + 1][0]) / 2, (p[i][1] + p[i + 1][1]) / 2); const e = p[p.length - 1]; z.lineTo(e[0], e[1]); }
/** Gezwirnte Schnur durch die Punkte: Schatten, Koerper, helle Windungen */
export function schnur(z, p, d, f = ROT) {
	z.save(); bahn(z, p); z.strokeStyle = 'rgba(12,18,26,.34)'; z.lineWidth = d * 1.5; z.translate(d * .25, d * .75); z.stroke(); z.translate(-d * .25, -d * .75); z.strokeStyle = f.tief; z.lineWidth = d * 1.22; z.stroke(); z.strokeStyle = f.mitte; z.lineWidth = d * .84; z.stroke();
	z.lineCap = 'butt'; z.strokeStyle = f.hell; z.globalAlpha = .72; z.lineWidth = d * .40; z.translate(-d * .10, -d * .14); z.setLineDash([d * .85, d * .75]); z.stroke(); z.restore();
}
/** Vorstich: die Schnur taucht ins Bild und wieder heraus. an: 0..1, wie weit genaeht ist */
export function vorstich(z, p, d, an = 1, f = ROT, stich = d * 5.2, luecke = d * 2.6) {
	const w = [0]; for (let i = 1; i < p.length; ++i) w.push(w[i - 1] + Math.hypot(p[i][0] - p[i - 1][0], p[i][1] - p[i - 1][1])); const L = w[w.length - 1], bei = s => { let i = 0; while (i < p.length - 2 && w[i + 1] < s) ++i; const k = (s - w[i]) / Math.max(1e-6, w[i + 1] - w[i]); return [p[i][0] + (p[i + 1][0] - p[i][0]) * k, p[i][1] + (p[i + 1][1] - p[i][1]) * k]; };
	for (let s = 0; s < L * an - d; s += stich + luecke) { const e = Math.min(s + stich, L * an), a = bei(s), b = bei(e), m = bei((s + e) / 2); schnur(z, [a, [m[0], m[1] - d * .35], b], d, f); }
}
/** Knoten mit zwei Enden, die im Wind spielen */
export function knoten(z, x, y, d, t, f = ROT) {
	const w = wind(t, x) * .5; for (const [s, l] of [[-1, 4.6], [1, 3.8]]) { const ex = x + d * (s * 1.5 + w * 2.2), ey = y + d * l; schnur(z, [[x, y], [x + s * d * 1.1, y + d * 1.7], [ex, ey]], d * .86, f); z.strokeStyle = f.hell; z.lineWidth = d * .18; for (const k of [-.34, 0, .34]) { z.beginPath(); z.moveTo(ex, ey); z.lineTo(ex + d * (k * 1.6 + w * .5), ey + d * .95); z.stroke(); } }
	for (const [r, c, ox] of [[1.38, f.tief, .10], [1.12, f.mitte, 0]]) { z.fillStyle = c; z.beginPath(); z.ellipse(x + d * ox, y + d * ox, d * r, d * r * .88, .4, 0, 7); z.fill(); } z.strokeStyle = f.hell; z.lineWidth = d * .30; z.globalAlpha = .85; z.beginPath(); z.arc(x - d * .1, y - d * .05, d * .66, 3.5, 5.6); z.stroke(); z.strokeStyle = f.tief; z.beginPath(); z.moveTo(x - d * .85, y + d * .45); z.quadraticCurveTo(x, y + d * .05, x + d * .9, y - d * .5); z.stroke(); z.globalAlpha = 1;
}
/** Waescheklammer aus Laerchenholz, Mitte oben bei x, y */
export function klammer(z, x, y, g, w = 0) {
	z.save(); z.translate(x, y); z.rotate(w); for (const s of [1, -1]) { z.beginPath(); z.moveTo(s * g * .03, -g * .42); z.lineTo(s * g * .20, -g * .48); z.lineTo(s * g * .17, g * .10); z.lineTo(s * g * .15, g * .55); z.lineTo(s * g * .02, g * .52); z.closePath(); const v = z.createLinearGradient(-g * .2, 0, g * .2, 0); v.addColorStop(0, '#e9c48a'); v.addColorStop(1, '#a87642'); z.fillStyle = v; z.strokeStyle = '#4b2f22'; z.lineWidth = g * .045; z.fill(); z.stroke(); }
	z.strokeStyle = '#8b8f92'; z.lineWidth = g * .07; z.beginPath(); z.moveTo(-g * .2, -g * .06); z.lineTo(g * .2, -g * .02); z.stroke(); z.strokeStyle = '#e8eef0'; z.lineWidth = g * .025; z.stroke(); z.restore();
}

/** Der rote Drachen: Raute aus vier Tuchfeldern auf zwei Staeben, dahinter ein Schweif mit Schleifen. Folgt weich seinem Platz und zieht an der Schnur */
export function drachen() {
	const o = { x: 0, y: 0, vx: 0, vy: 0, w: -.42, g: 60, weg: 0 }, N = 15, schweif = Array.from({ length: N }, () => [0, 0, 0, 0]), r = wuerfel(4), dreh = Array.from({ length: N }, () => r() * 3); let da = false;
	const lokal = (a, b) => { const c = Math.cos(o.w), s = Math.sin(o.w); return [o.x + (a * c - b * s) * o.g, o.y + (a * s + b * c) * o.g]; };
	return {
		o, get halt() { return lokal(.03, .02); },
		schritt(dt, zx, zy, g, t, reisst = 0) {
			o.g = g; if (!da) { o.x = zx; o.y = zy; } const f = Math.min(dt, 1 / 30), wx = zx + g * (1.25 * Math.sin(t * .31) + .35 * wind(t, 9)) + reisst * g * 6, wy = zy + g * (.55 * Math.sin(t * .47 + .7) + .22 * wind(t * 1.3, 77)) - reisst * g * 9; o.vx += ((wx - o.x) * 2.4 - o.vx * 2.2) * f; o.vy += ((wy - o.y) * 2.4 - o.vy * 2.2) * f; o.x += o.vx * f; o.y += o.vy * f; const soll = .46 + klemm(o.vx / g * .22, -.35, .35) + .10 * wind(t * 1.6, 31); o.w += (soll - o.w) * Math.min(1, 3 * f);
			const a = lokal(0, 1.06), l = g * .235; if (!da) { schweif.forEach((q, i) => { q[0] = q[2] = a[0] - i * l * .5; q[1] = q[3] = a[1] + i * l * .8; }); da = true; } schweif.forEach((q, i) => { if (!i) return; const vx = (q[0] - q[2]) * .97, vy = (q[1] - q[3]) * .97; q[2] = q[0]; q[3] = q[1]; q[0] += vx + (-190 + 330 * wind(t * 2.2 - i * .28, 5)) * f * f * g / 60 * 2; q[1] += vy + (330 + 260 * wind(t * 1.9 - i * .33, 50)) * f * f * g / 60 * 2; }); for (let k = 0; k < 8; ++k) { schweif[0][0] = a[0]; schweif[0][1] = a[1]; for (let i = 0; i + 1 < N; ++i) { const u = schweif[i], v = schweif[i + 1], dx = v[0] - u[0], dy = v[1] - u[1], d = Math.hypot(dx, dy) || 1, m = (d - l) / d; if (i) { u[0] += dx * m * .5; u[1] += dy * m * .5; v[0] -= dx * m * .5; v[1] -= dy * m * .5; } else { v[0] -= dx * m; v[1] -= dy * m; } } }
		},
		zeichne(z, t) {
			const g = o.g, d = Math.max(1.4, g * .045); schnur(z, schweif, d * .8); for (let i = 2; i < N; i += 2) { const q = schweif[i], p = schweif[i - 1], w = Math.atan2(q[1] - p[1], q[0] - p[0]) + Math.PI / 2, b = g * (.20 - i * .006), k = .72 + .28 * Math.sin(t * 5 + dreh[i]); z.save(); z.translate(q[0], q[1]); z.rotate(w); for (const s of [-1, 1]) { z.beginPath(); z.moveTo(0, 0); z.lineTo(s * b, -b * .52 * k); z.lineTo(s * b * .92, b * .50 * k); z.closePath(); z.fillStyle = i % 4 ? (s < 0 ? '#f6ead0' : '#d9c39a') : (s < 0 ? '#e2553a' : '#b5331f'); z.fill(); z.strokeStyle = 'rgba(58,28,34,.75)'; z.lineWidth = Math.max(.7, g * .014); z.stroke(); } z.restore(); }
			const K = [[0, -1], [.70, -.18], [0, 1.06], [-.70, -.18]].map(q => lokal(...q)), M = lokal(0, -.18), bauch = (a, b, k) => { const mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2; return [mx + (M[0] - mx) * k, my + (M[1] - my) * k]; }, blaeh = .07 + .03 * wind(t * 3, 3), T = ['#ec6a4a', '#d8452c', '#a92c1a', '#c93a23'];
			z.save(); z.shadowColor = 'rgba(12,18,30,.35)'; z.shadowBlur = g * .22; z.shadowOffsetY = g * .12; z.beginPath(); K.forEach((q, i) => { i ? z.lineTo(q[0], q[1]) : z.moveTo(q[0], q[1]); }); z.closePath(); z.fillStyle = T[1]; z.fill(); z.restore();
			for (let i = 0; i < 4; ++i) { const a = K[i], b = K[(i + 1) % 4], q = bauch(a, b, blaeh); z.beginPath(); z.moveTo(a[0], a[1]); z.quadraticCurveTo(q[0], q[1], b[0], b[1]); z.lineTo(M[0], M[1]); z.closePath(); const v = z.createLinearGradient(M[0], M[1], (a[0] + b[0]) / 2, (a[1] + b[1]) / 2); v.addColorStop(0, T[i]); v.addColorStop(1, i === 0 || i === 3 ? '#ff8f6c' : T[i]); z.fillStyle = v; z.fill(); }
			for (let i = 0; i < 4; ++i) { const a = K[i], b = K[(i + 1) % 4], q = bauch(a, b, blaeh); z.beginPath(); z.moveTo(a[0], a[1]); z.quadraticCurveTo(q[0], q[1], b[0], b[1]); z.strokeStyle = '#3b1a20'; z.lineWidth = Math.max(1, g * .030); z.stroke(); const E = (p, k) => [p[0] + (M[0] - p[0]) * k, p[1] + (M[1] - p[1]) * k], a2 = E(a, .16), b2 = E(b, .16), q2 = E(q, .16); z.beginPath(); z.moveTo(a2[0], a2[1]); z.quadraticCurveTo(q2[0], q2[1], b2[0], b2[1]); z.strokeStyle = '#f8ecd2'; z.lineWidth = Math.max(1, g * .030); z.setLineDash([g * .085, g * .06]); z.stroke(); z.setLineDash([]); }
			for (const [a, b] of [[0, 2], [1, 3]]) { const m = a ? lokal(0, -.24) : M; z.beginPath(); z.moveTo(K[a][0], K[a][1]); z.quadraticCurveTo(m[0], m[1], K[b][0], K[b][1]); z.strokeStyle = '#4d3222'; z.lineWidth = Math.max(1.4, g * .050); z.stroke(); z.strokeStyle = '#e6c48c'; z.lineWidth = Math.max(.8, g * .024); z.stroke(); }
		},
	};
}
/** Naehnadel aus Messing, Spitze bei x, y */
export function nadel(z, x, y, g, w) { z.save(); z.translate(x, y); z.rotate(w); const v = z.createLinearGradient(0, -g * .05, 0, g * .05); v.addColorStop(0, '#fff6d8'); v.addColorStop(.5, '#d8a650'); v.addColorStop(1, '#6b4a1c'); z.fillStyle = v; z.beginPath(); z.moveTo(0, 0); z.quadraticCurveTo(-g * .5, -g * .045, -g, -g * .05); z.quadraticCurveTo(-g * 1.05, 0, -g, g * .05); z.quadraticCurveTo(-g * .5, g * .045, 0, 0); z.fill(); z.fillStyle = '#2a1a10'; z.beginPath(); z.ellipse(-g * .92, 0, g * .055, g * .016, 0, 0, 7); z.fill(); z.restore(); }
