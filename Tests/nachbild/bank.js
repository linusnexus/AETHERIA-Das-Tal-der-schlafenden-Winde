// Pruefbank der Nachbearbeitung: kleine Buehnen (buehnen.js) ueber die echte Kette, gemessen am fertigen Bild. Gerufen von Tests/nachbild.mjs
import { zeichner, GUETE } from '../../Web/bild/kette.js';
import { leer, kopfAus } from '../../Web/bild/quelle.js';
import buehnen, { ELEMENTE } from './buehnen.js';
import nachNeu from '../../Web/bild/nach.js';
const einfach = async n => (await import(`../../Web/bild/einfach/${n}.js`)).default, baenke = new Map(), roh = window.roh = {};
let Z, B, Q;

// Wahrheit: n versetzte Bilder derselben Lage mit demselben Filter gemittelt, danach derselbe Lichthof und dieselbe Kurve. Daran misst sich die Glaettung
const wahrheit = n => B => {
	const T = nachNeu(B), W = value => ({ value }), U = { uEin: W(null), uDort: W(new B.THREE.Vector2()) }; let summe = null, mische, um; const laden = T.laden, groesse = T.groesse;
	T.laden = async m => { await laden(m); mische = B.stoff({ name: 'summe', mischung: 'zusatz', voll: true, tiefe: 'aus', uniforms: U, farbe: '#include <tonwert>\nuniform sampler2D uEin; uniform vec2 uDort; void main() { ivec2 p = ivec2(gl_FragCoord.xy), g = ivec2(uGroesse.xy) - 1; o = vec4(0.0); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 d = vec2(x, y) - uDort; float w = exp(-2.29 * dot(d, d)); o += vec4(stauche(min(max(texelFetch(uEin, clamp(p + ivec2(x, y), ivec2(0), g), 0).rgb, 0.0) * uBelichtung, 60.0)), 1.0) * w; } }' }); um = B.stoff({ name: 'mittel', mischung: 'voll', uniforms: U, farbe: '#include <tonwert>\nuniform sampler2D uEin; void main() { vec4 s = texelFetch(uEin, ivec2(gl_FragCoord.xy), 0); o = vec4(entstauche(s.rgb / s.a) / uBelichtung, 1.0); }' }); await B.uebersetze([mische, um]); };
	T.groesse = (...a) => { groesse(...a); summe?.a.dispose(); summe?.b.dispose(); const o = { art: B.THREE.FloatType, filter: B.THREE.NearestFilter }; summe = { a: B.bild(a[0], a[1], o), b: B.bild(a[0], a[1]) }; };
	T.glaetten = () => summe.b.texture; T.viele = n;
	T.sammle = (i) => { U.uEin.value = B.ziel.farbe; U.uDort.value.set(B.versatz.x, B.versatz.y); if (!i) { B.renderer.setRenderTarget(summe.a); B.renderer.setClearColor(0, 0); B.renderer.clear(true, false, false); } B.quad(mische, summe.a); U.uEin.value = summe.a.texture; B.quad(um, summe.b); };
	return T;
};
const ARTEN = { neu: {}, alt: { nach: 'einfach' }, treppe: { glatt: false, smaa: false }, smaa: { glatt: false }, wahr: { nach: wahrheit(16) } };
window.waehle = async (art = 'neu', felder = {}) => {
	const name = art + JSON.stringify(felder); if (!baenke.has(name)) {
		const a = ARTEN[art], c = document.createElement('canvas'); document.body.append(c); const quelle = leer(), ersatz = { koerper: buehnen }; for (const n of ['schatten', 'himmel']) ersatz[n] = await einfach(n); if (a.nach) ersatz.nach = a.nach === 'einfach' ? await einfach('nach') : a.nach;
		const guete = { ...GUETE.voll, glaettung: a.glatt !== false && a.nach !== 'einfach', schatten: 1024, ...felder }; if (a.smaa === false) guete.smaa = false; baenke.set(name, { Z: await zeichner({ leinwand: c, quelle, guete, teile: ['koerper', 'schatten', 'himmel', 'nach'], ersatz }), quelle, c });
	}
	const b = baenke.get(name); Z = window.Z = b.Z; B = window.B = Z.B; Q = window.quelle = b.quelle; b.nr = name; return name;
};
const lies = () => { const { gl } = B, b = gl.drawingBufferWidth, h = gl.drawingBufferHeight, d = new Uint8Array(b * h * 4); B.renderer.setRenderTarget(null); gl.readPixels(0, 0, b, h, gl.RGBA, gl.UNSIGNED_BYTE, d); return { b, h, d }; };
window.lies = lies;
const png = async r => { const c = new OffscreenCanvas(r.b, r.h), x = c.getContext('2d'), i = x.createImageData(r.b, r.h), z = r.b * 4; for (let y = 0; y < r.h; y++) i.data.set(r.d.subarray((r.h - 1 - y) * z, (r.h - y) * z), y * z); for (let k = 3; k < i.data.length; k += 4) i.data[k] = 255; x.putImageData(i, 0, 0); const b = new Uint8Array(await (await c.convertToBlob({ type: 'image/png' })).arrayBuffer()); let s = ''; for (let k = 0; k < b.length; k += 32768) s += String.fromCharCode(...b.subarray(k, k + 32768)); return btoa(s); };
window.png = name => png(roh[name]);
// Eine Folge zeichnen. o: { buehne, b, h, bilder: [{ from, to, fov, hour, t, cut, kopf: {feld: [..]}, stand, wunsch }], behalte: 'name' } -> Bilder unter name_0 ..
window.folge = async o => {
	Q.buehne = o.buehne; Z.groesse(o.b ?? 640, o.h ?? 360); const nach = B.teile.nach; let k = 0, t0 = performance.now();
	for (const f of o.bilder) {
		kopfAus(Q.kopf, { fov: 50, hour: 15.5, w: o.b ?? 640, h: o.h ?? 360, world: [0, 0, 0, 3], t: 3 + k / 60, ...o.alle, ...f }); Q.schattenNah = 12; Q.kopf.cut[0] = f.cut ?? (k ? 0 : 1); Q.kopf.dt[0] = f.dt ?? 1 / 60; for (const [n, v] of Object.entries({ ...o.alle?.kopf, ...f.kopf })) Q.kopf[n] ? Q.kopf[n].set(v) : (Q.kopf[n] = new Float32Array(v)); Q.stand = { ...o.stand, ...f.stand };
		if (nach.wunsch) Object.assign(nach.wunsch, o.alle?.wunsch, f.wunsch);
		if (nach.sammle) { const n = nach.viele, w = Math.sqrt(n); for (let i = 0; i < n; i++) { nach.wunsch.versatz = [(i % w + .5) / w - .5, (Math.floor(i / w) + .5) / w - .5]; Q.kopf.cut[0] = 1; const s = nach.schluss; nach.schluss = i < n - 1 ? () => nach.sammle(i) : F => { nach.sammle(i); s(F); }; Z.bild(); nach.schluss = s; } } else Z.bild();
		if (o.behalte && (!o.ab || k >= o.ab)) roh[`${o.behalte}_${k - (o.ab ?? 0)}`] = lies(); k++;
	}
	if (B.fehler.length) throw Error(B.fehler.join('; ')); return Math.round((performance.now() - t0) / k);
};
// Messungen am fertigen Bild. feld: [x0, y0, x1, y1] in Bildanteilen, y von oben
const bereich = (r, f = [0, 0, 1, 1]) => [Math.round(f[0] * r.b), Math.round((1 - f[3]) * r.h), Math.round(f[2] * r.b), Math.round((1 - f[1]) * r.h)], hell = (d, i) => .2126 * d[i] + .7152 * d[i + 1] + .0722 * d[i + 2];
window.mittel = (name, f) => { const r = roh[name], [x0, y0, x1, y1] = bereich(r, f), s = [0, 0, 0]; let n = 0, mx = 0, weiss = 0; for (let y = y0; y < y1; y++) for (let x = x0; x < x1; x++) { const i = (y * r.b + x) * 4; for (let k = 0; k < 3; k++) { s[k] += r.d[i + k]; mx = Math.max(mx, r.d[i + k]); } if (Math.min(r.d[i], r.d[i + 1], r.d[i + 2]) > 251) weiss++; n++; } const c = s.map(v => v / n / 255); return { c, hell: .2126 * c[0] + .7152 * c[1] + .0722 * c[2], bunt: Math.max(...c) - Math.min(...c), max: mx / 255, weiss: weiss / n }; };
// Mittlerer Unterschied zweier Bilder, 0..1
window.anders = (a, b, f) => { const p = roh[a], q = roh[b], [x0, y0, x1, y1] = bereich(p, f); let s = 0, n = 0, mx = 0; for (let y = y0; y < y1; y++) for (let x = x0; x < x1; x++) { const i = (y * p.b + x) * 4, d = Math.abs(hell(p.d, i) - hell(q.d, i)) / 255; s += d; mx = Math.max(mx, d); n++; } return { mittel: s / n, max: mx }; };
// Flimmern: Fehler gegen die Wahrheit, dessen Aenderung von Bild zu Bild, nur wo die Wahrheit fein gezeichnet ist. Dazu die Kraft feiner Linien im Verhaeltnis zur Wahrheit
window.flimmern = (name, wahr, n, f, grenze = 14) => {
	const W = Array.from({ length: n }, (_, k) => roh[`${wahr}_${k}`]), A = Array.from({ length: n }, (_, k) => roh[`${name}_${k}`]), { b } = W[0], [x0, y0, x1, y1] = bereich(W[0], f); let zeit = 0, fehler = 0, m = 0, spitze = 0; const kraftA = [], kraftW = [];
	for (let k = 0; k < n; k++) { let ka = 0, kw = 0; for (let y = y0 + 2; y < y1 - 2; y++) for (let x = x0 + 2; x < x1 - 2; x++) { const i = (y * b + x) * 4; let lo = 1e9, hi = -1e9; for (const j of [-8, 0, 8, -8 * b, 8 * b]) { const v = hell(W[k].d, i + j); if (v < lo) lo = v; if (v > hi) hi = v; } if (hi - lo < grenze) continue;
		const e = hell(A[k].d, i) - hell(W[k].d, i); fehler += Math.abs(e); m++; if (k) { const v = hell(A[k - 1].d, i) - hell(W[k - 1].d, i), z = Math.abs(e - v); zeit += z; if (z > 40) spitze++; } const um = d => Math.max(0, (hell(d, i + 8) + hell(d, i - 8)) / 2 - hell(d, i)); ka += um(A[k].d); kw += um(W[k].d); } kraftA.push(ka); kraftW.push(kw); }
	const v = kraftA.map((a, k) => a / kraftW[k]); return { zeit: zeit / m * n / (n - 1), fehler: fehler / m, spitzen: spitze / m, kraft: [Math.min(...v), Math.max(...v)], punkte: Math.round(m / n) };
};
window.ELEMENTE = ELEMENTE; window.bereit = true;
