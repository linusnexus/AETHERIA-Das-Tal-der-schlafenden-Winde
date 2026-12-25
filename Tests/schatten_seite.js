// Pruefszene fuer Web/bild/schatten.js, laeuft im Browser (Tests/schatten.mjs startet sie). Gemessen wird nicht am fertigen Bild, sondern der Schatten selbst:
// eine Messflaeche liegt fest in der Welt und fragt schatten() und schattenlicht() an jedem ihrer Punkte ab. So zaehlt nur, was sich am Schatten aendert, nie Farbe, Tusche oder Bildschaerfe.
import * as THREE from 'three';
import { zeichner, GUETE } from '../Web/bild/kette.js';
import { leer, kopfAus } from '../Web/bild/quelle.js';

const Q = new URLSearchParams(location.search), aus = [], pruefe = (name, gut, wert) => { aus.push({ name, gut: !!gut, wert: String(wert) }); console.log(`${gut ? 'gut ' : 'NEIN'} ${name}: ${wert}`); };
const norm = v => { const l = Math.hypot(...v); return v.map(x => x / l); }, dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], rund = (x, n = 3) => +x.toFixed(n), mittel = a => a.reduce((s, x) => s + x, 0) / a.length;
const sonne = (hoehe, richtung) => { const h = hoehe * Math.PI / 180, r = richtung * Math.PI / 180; return [Math.cos(h) * Math.cos(r), Math.cos(h) * Math.sin(r), Math.sin(h)]; };

// Werfer der Pruefszene: Kaesten { m Mitte, h halbe Kanten, art 0 fest | 1 Laub | 2 Tuch }, unbewegt und bewegt
let ruht = [], geht = [], rufe = 0;
function werferteil(B) {
	const { THREE: T } = B, geo = new T.InstancedBufferGeometry(), M = 4096, iM = new T.InstancedBufferAttribute(new Float32Array(M * 3), 3), iH = new T.InstancedBufferAttribute(new Float32Array(M * 3), 3); for (const a of [iM, iH]) a.setUsage(T.DynamicDrawUsage);
	const k = new T.BoxGeometry(2, 2, 2); geo.setIndex(k.index); geo.setAttribute('position', k.getAttribute('position')); geo.setAttribute('iM', iM); geo.setAttribute('iH', iH); const ecken = 'in vec3 position; in vec3 iM, iH; out vec3 vOrt; void main() { vOrt = iM; gl_Position = clip(iM + position * iH); }';
	let stoffe; const netz = B.netze.netz(geo, null), szene = B.netze.szene(netz);
	return {
		name: 'welt', async laden() { stoffe = [B.stoff({ name: 'fest', mischung: 'tiefe', seite: 'beide', ecken }), ...['LOCH_LAUB', 'LOCH_TUCH'].map(l => B.stoff({ name: l, mischung: 'tiefe', seite: 'beide', ecken, farbe: `#include <werfer>\nin vec3 vOrt; void main() { if (schattenLoch(${l}, vOrt)) discard; }` }))]; await B.uebersetze(stoffe); },
		schatten(P) {
			rufe++; for (let art = 0; art < 3; art++) {
				let n = 0; for (const l of P.ruhend === undefined ? [ruht, geht] : [P.ruhend ? ruht : geht]) for (const q of l) if ((q.art ?? 0) === art && P.quader(q.m.map((x, i) => x - q.h[i]), q.m.map((x, i) => x + q.h[i]))) { iM.array.set(q.m, n * 3); iH.array.set(q.h, n * 3); n++; }
				if (!n) continue; for (const a of [iM, iH]) { a.clearUpdateRanges(); a.addUpdateRange(0, n * 3); a.needsUpdate = true; } geo.instanceCount = n; netz.material = stoffe[art]; B.zeichne(szene, P.kamera);
			}
		},
	};
}

async function lauf(stufe) {
	const quelle = leer(), leinwand = document.createElement('canvas'), nichts = name => () => ({ name }); ruht = []; geht = [];
	const Z = await zeichner({ leinwand, quelle, guete: { ...GUETE[stufe], tafeln: true }, teile: ['welt', 'schatten', 'himmel', 'lampen'], ersatz: { welt: werferteil, himmel: nichts('himmel'), lampen: (await import('../Web/bild/einfach/lampen.js')).default } }), B = Z.B, S = B.teile.schatten; Z.groesse(64, 64);
	const uO = { value: new THREE.Vector3() }, uX = { value: new THREE.Vector3() }, uY = { value: new THREE.Vector3() }, uN = { value: new THREE.Vector3(0, 0, 1) }, uL = { value: new THREE.Vector4() };
	const mess = B.stoff({ name: 'messflaeche', mischung: 'voll', tiefe: 'aus', uniforms: { uO, uX, uY, uN, uL }, farbe: '#include <schatten>\nuniform vec3 uO, uX, uY, uN; uniform vec4 uL; void main() { vec3 ort = uO + q.x * uX + q.y * uY; float s = schatten(ort, uN); o = vec4(uL.w > .5 ? vec3(lampenSchatten(uL.xyz, ort, uN)) : schattenlicht(ort, uN), s); }' }), ziele = new Map();
	// Schatten auf einer Flaeche ab Ecke `o` mit den Kanten x und y: { n, s: Licht je Punkt, f: Farbe }
	function miss({ o, x, y, n = 192, normale = [0, 0, 1], lampe }) {
		if (!ziele.has(n)) ziele.set(n, new THREE.WebGLRenderTarget(n, n, { type: THREE.FloatType, depthBuffer: false })); const z = ziele.get(n), d = new Float32Array(n * n * 4); uO.value.set(...o); uX.value.set(...x); uY.value.set(...y); uN.value.set(...normale); uL.value.set(...(lampe ?? [0, 0, 0]), lampe ? 1 : 0); B.quad(mess, z); B.renderer.readRenderTargetPixels(z, 0, 0, n, n, d); B.renderer.setRenderTarget(null);
		const s = new Float32Array(n * n), voll = lampe ? 1 : B.u.uSchS.value.w; for (let i = 0; i < n * n; i++) s[i] = lampe ? d[i * 4] : d[i * 4 + 3] / voll; return { n, s, f: d, o, x, y };
	}
	// mit ?bild=1 legt der Lauf seine Messflaechen als Bilder ab (BILD=ordner beim Aufruf)
	const merke = (name, f, faktor = 1) => { if (!Q.has('bild')) return f; const c = document.createElement('canvas'); c.width = c.height = f.n; const x = c.getContext('2d'), i = x.createImageData(f.n, f.n); for (let k = 0; k < f.n * f.n; k++) { const v = Math.max(0, Math.min(255, f.s[k] * faktor * 255)), j = ((f.n - 1 - Math.floor(k / f.n)) * f.n + k % f.n) * 4; i.data[j] = i.data[j + 1] = i.data[j + 2] = v; i.data[j + 3] = 255; } x.putImageData(i, 0, 0); (window.bilder ??= {})[`${stufe}_${name}`] = c.toDataURL(); return f; };
	const boden = (mx, my, a, n) => ({ o: [mx - a / 2, my - a / 2, 0], x: [a, 0, 0], y: [0, a, 0], n });
	const stand = { from: [0, 0, 1.7], to: [10, 0, 1.2], hour: 12, sunv: sonne(48, 35), fov: 70, t: 3 };
	function bild(o = {}, schnitt = false) { Object.assign(stand, o); kopfAus(quelle.kopf, stand); quelle.kopf.wind[0] = 0; quelle.kopf.dt[0] = 1 / 60; quelle.kopf.cut[0] = schnitt ? 1 : 0; rufe = 0; Z.bild(); if (Z.zahlen().fehler.length) throw Error(Z.zahlen().fehler.join('; ')); return { ...S.zahl, rufe }; }
	const neu = (o, r, g = []) => { ruht = r; geht = g; return bild(o, true); };
	const unterschied = (a, b) => { let m = 0, s = 0; for (let i = 0; i < a.s.length; i++) { const d = Math.abs(a.s[i] - b.s[i]); s += d; if (d > m) m = d; } return { mittel: s / a.s.length, hoechstens: m }; };
	const BODEN = { m: [0, 0, -5], h: [900, 900, 5] }, texel = S.felder.map(f => f.texel);

	// 1. Kein Werfer, kein Schatten: der Boden beschattet sich nicht selbst, auch nicht im Streiflicht und am Hang
	{ let schlecht = 1, wo = ''; for (const h of [6, 12, 25, 50, 85]) { neu({ sunv: sonne(h, 35), hour: 12 }, [BODEN]); for (const [d, a] of [[6, 10], [50, 40], [120, 100], [290, 200]]) { const m = Math.min(...miss(boden(d, 0, a, 96)).s); if (m < schlecht) { schlecht = m; wo = `Sonne ${h} Grad, ${d} m`; } } } pruefe(`${stufe}: freier Boden bleibt hell`, schlecht > .985, `${rund(schlecht)} ${wo}`); }
	{ let schlecht = 1, wo = ''; for (const h of [20, 45, 70]) for (const w of [0, 90, 200]) { const d = sonne(h, w); neu({ sunv: d }, [BODEN, { m: [8, 0, 2], h: [2, 2, 2] }]); for (const [n, o, x, y] of [[[0, 0, 1], [6.1, -1.9, 4], [3.8, 0, 0], [0, 3.8, 0]], [[1, 0, 0], [10, -1.9, .1], [0, 3.8, 0], [0, 0, 3.8]], [[-1, 0, 0], [6, -1.9, .1], [0, 3.8, 0], [0, 0, 3.8]], [[0, 1, 0], [6.1, 2, .1], [3.8, 0, 0], [0, 0, 3.8]]]) if (dot(n, d) > .12) { const m = Math.min(...miss({ o, x, y, n: 96, normale: n }).s); if (m < schlecht) { schlecht = m; wo = `Seite ${n}, Sonne ${h}/${w}`; } } } pruefe(`${stufe}: beschienene Wände bleiben hell`, schlecht > .97, `${rund(schlecht)} ${wo}`); }

	// 2. Im geschlossenen Raum dringt nirgends Licht ein, auch nicht in den Ecken
	{ const w = .12, raum = (x, r, h) => [{ m: [x, 0, h + w], h: [r + w, r + w, w] }, { m: [x - r - w, 0, h / 2], h: [w, r + w, h / 2 + .05] }, { m: [x + r + w, 0, h / 2], h: [w, r + w, h / 2 + .05] }, { m: [x, -r - w, h / 2], h: [r + w, w, h / 2 + .05] }, { m: [x, r + w, h / 2], h: [r + w, w, h / 2 + .05] }]; let schlecht = 0, wo = '';
		for (const h of [9, 30, 60, 85]) { neu({ sunv: sonne(h, 35) }, [BODEN, ...raum(8, 3, 2.6)]); const m = Math.max(...miss({ o: [5.02, -2.98, 0], x: [5.96, 0, 0], y: [0, 5.96, 0], n: 192 }).s); if (m > schlecht) { schlecht = m; wo = `Sonne ${h} Grad`; } } pruefe(`${stufe}: geschlossener Raum bleibt dunkel`, schlecht < .03, `${rund(schlecht)} ${wo}`); }

	// 3. Gegen die Rechnung: Strahl zur Sonne durch den Kasten. Ausserhalb eines Saums von Halbschatten und Texel muss jeder Punkt stimmen
	const trifft = (p, d, q) => { let a = 0, b = 1e9; for (let i = 0; i < 3; i++) { const l = (q.m[i] - q.h[i] - p[i]) / d[i], r = (q.m[i] + q.h[i] - p[i]) / d[i]; a = Math.max(a, Math.min(l, r)); b = Math.min(b, Math.max(l, r)); } return a < b; };
	for (const [k, d] of [[0, 9], [1, 58], [2, 140], [3, 330]]) {
		const g = [1, 2, 4, 9][k], q = { m: [d, 0, g * 1.5], h: [g * .5, g * .8, g * 1.5] }, l = sonne(40, 60); neu({ sunv: l }, [BODEN, q]); const a = g * 10, f = miss(boden(d - g * 1.5, -g * 2.5, a, 160)), saum = 2.6 * texel[k] + .013 * g * 3 / l[2] * 1.3; let falsch = 0, hell = 0, soll = 0;
		for (let j = 0; j < 160; j++) for (let i = 0; i < 160; i++) { const p = [f.o[0] + (i + .5) / 160 * a, f.o[1] + (j + .5) / 160 * a, 0], t = trifft(p, l, q); let sicher = true; for (let e = 0; e < 8 && sicher; e++) if (trifft([p[0] + Math.cos(e * .785) * saum, p[1] + Math.sin(e * .785) * saum, 0], l, q) !== t) sicher = false; const s = f.s[j * 160 + i]; hell += 1 - s; soll += t ? 1 : 0; if (sicher && Math.abs(s - (t ? 0 : 1)) > .04) falsch++; }
		pruefe(`${stufe}: Feld ${k} (${d} m) stimmt mit dem Strahl überein`, falsch === 0 && Math.abs(hell / soll - 1) < .08, `${falsch} falsche Punkte, Fläche ${rund(hell / soll)} vom Soll`);
	}

	// 4. Uebergaenge bei 34, 75 und 180 m: gleiche Pfosten bis in die Ferne, in jeder Zelle gleich viel Schatten
	{ const l = sonne(38, 100), Zelle = 8, pf = []; for (let i = 0; i < 46; i++) for (let j = -2; j <= 2; j++) pf.push({ m: [4 + i * Zelle, j * Zelle, 1.6], h: [.7, .7, 1.6] }); neu({ sunv: l }, [BODEN, ...pf]); const werte = []; for (let i = 0; i < 45; i++) werte.push(1 - mittel(miss({ o: [i * Zelle, -4, 0], x: [Zelle, 0, 0], y: [0, Zelle, 0], n: 64 }).s)); const nah = mittel(werte.slice(0, 3)), ab = werte.map(w => Math.abs(w / nah - 1)), stufeMax = Math.max(...werte.slice(1).map((w, i) => Math.abs(w - werte[i]) / nah));
		pruefe(`${stufe}: Pfosten werfen bis 360 m gleich viel Schatten`, Math.max(...ab) < .1 + .3 * texel[3] && stufeMax < .02 + .16 * texel[3], `Abweichung höchstens ${rund(Math.max(...ab))}, zwischen Nachbarn ${rund(stufeMax)}: ${werte.filter((_, i) => i % 4 === 0).map(w => rund(w / nah, 2)).join(' ')}`); }

	// Garten fuer die Laeufe: Zaun, Pfosten, Balken, Laubdach
	const garten = [BODEN]; for (let i = 0; i < 40; i++) garten.push({ m: [4 + i * .45, 3, .6], h: [.05, .04, .6] }); garten.push({ m: [13, 3, 1.05], h: [9, .03, .05] }); for (let i = 0; i < 60; i++) garten.push({ m: [6 + (i * 7.31) % 26, -9 + (i * 4.17) % 18, 1 + (i % 5) * .5], h: [.12 + (i % 3) * .1, .12, 1 + (i % 5) * .5] }); for (let i = 0; i < 90; i++) garten.push({ m: [9 + (i * 1.73) % 5, -5 + (i * 2.39) % 5, 3 + (i * .37) % 1.6], h: [.28, .22, .02], art: 1 });
	const flaechen = [boden(12, 0, 14, 224), boden(38, 0, 30, 160), boden(80, 0, 60, 128)];

	// Wahrheit fuer Flaechen: 24 Strahlen ueber die Sonnenscheibe gegen alle festen Kaesten
	const scheibe = Array.from({ length: 24 }, (_, i) => { const a = i * 2.3999632, r = Math.sqrt((i + .5) / 24) * .013; return [Math.cos(a) * r, Math.sin(a) * r]; });
	function wahr(f, l, kaesten) { const h = Math.hypot(l[0], l[1]), r = [l[1] / h, -l[0] / h, 0], u = [r[1] * l[2], -r[0] * l[2], r[0] * l[1] - r[1] * l[0]], n = f.n, s = new Float32Array(n * n), richt = scheibe.map(([a, b]) => l.map((x, i) => x + r[i] * a + u[i] * b)); for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const p = [0, 1, 2].map(e => f.o[e] + f.x[e] * (i + .5) / n + f.y[e] * (j + .5) / n), nah = kaesten.filter(q => { const t = (q.m[2] + q.h[2]) / l[2], x = p[0] - q.m[0], y = p[1] - q.m[1]; return Math.abs(x * r[0] + y * r[1]) < q.h[0] + q.h[1] + .2 && x * l[0] + y * l[1] < .5 + q.h[0] + q.h[1] && x * l[0] + y * l[1] > -t - q.h[0] - q.h[1] - .5; }); let c = 0; for (const d of richt) if (!nah.some(q => trifft(p, d, q))) c++; s[j * n + i] = c / richt.length; } return { ...f, s }; }

	// 5. Die Sonne wandert in 48 Schritten (je ein Sechstel Sekunde Spielzeit): stetig, kein Sprung beim Neuzeichnen
	{ const fest = garten.filter(q => !q.art); neu({ sunv: sonne(40, 60) }, fest); const f = merke('garten', miss(flaechen[0])), w = merke('garten_wahr', wahr(f, sonne(40, 60), fest.slice(1))), u = unterschied(f, w); pruefe(`${stufe}: Garten stimmt mit der Rechnung überein`, u.mittel < .012, `im Mittel ${rund(u.mittel, 4)}, ein Punkt höchstens ${rund(u.hoechstens)}`); }
	{ neu({ sunv: sonne(40, 60) }, garten); for (let i = 0; i < 12; i++) bild({ sunv: sonne(40, 60 + i * .034) }); const vor = flaechen.map(miss), weg = flaechen.map(() => []), hoch = flaechen.map(() => []); let neugezeichnet = 0;
		for (let i = 0; i < 48; i++) { const z = bild({ sunv: sonne(40, 60 + (12 + i) * .034) }); if (z.neu === 0) neugezeichnet++; flaechen.forEach((f, k) => { const m = miss(f), u = unterschied(m, vor[k]); weg[k].push(u.mittel); hoch[k].push(u.hoechstens); if (i < 12) merke(`sonne${k}_${String(i).padStart(2, '0')}${z.neu === 0 ? '_neu' : ''}`, m); vor[k] = m; }); }
		flaechen.forEach((_, k) => { const s = [...weg[k]].sort((a, b) => a - b), md = s[s.length >> 1], mx = s[s.length - 1]; pruefe(`${stufe}: Sonne wandert, Fläche ${k}`, mx < md * 1.8 + 2e-4 && Math.max(...hoch[k]) < .3, `Unterschied je Schritt üblich ${rund(md, 5)}, höchstens ${rund(mx, 5)}, ein Punkt höchstens ${rund(Math.max(...hoch[k]))}`); }); pruefe(`${stufe}: dabei wurde das nahe Feld neu gezeichnet`, neugezeichnet >= 1, `${neugezeichnet} mal in 48 Bildern`); }

	// 6. Die Kamera geht und dreht sich in 24 Schritten: der Schatten am Ort bleibt, wie er ist
	{ neu({ sunv: sonne(40, 60), from: [0, 0, 1.7], to: [10, 0, 1.2] }, garten); for (let i = 0; i < 8; i++) bild(); const vor = flaechen.map(miss), mx = [0, 0, 0], md = [0, 0, 0]; let gezeichnet = 0;
		for (let i = 1; i <= 24; i++) { const x = i * .35, w = Math.sin(i * .26) * .7; const z = bild({ from: [x, i * .05, 1.7 + .05 * Math.sin(i)], to: [x + 10 * Math.cos(w), 10 * Math.sin(w), 1.2] }); if (z.neu >= 0) gezeichnet++; flaechen.forEach((f, k) => { const m = miss(f), u = unterschied(m, vor[k]); mx[k] = Math.max(mx[k], u.hoechstens); if (k === 0 && [4, 5, 10, 11].includes(i)) { const j = 58 * 224 + 200, z = []; for (let e = -3; e <= 3; e++) z.push([0, 1, 2].map(c => rund(m.f[(j + e) * 4 + c], 4))); console.log('schritt', i, JSON.stringify(z)); } md[k] = Math.max(md[k], u.mittel); if (u.hoechstens > .3) merke(`kamera${k}_${i}`, m); vor[k] = m; }); }
		pruefe(`${stufe}: Kamera wandert, nahes Feld`, mx[0] < .05 && md[0] < 5e-4, `ein Punkt höchstens ${rund(mx[0])}, im Mittel ${rund(md[0], 5)}`); for (const k of [1, 2]) pruefe(`${stufe}: Kamera wandert, Übergang ${k}`, md[k] < .004 && mx[k] < .45, `ein Punkt höchstens ${rund(mx[k])}, im Mittel ${rund(md[k], 5)}`); pruefe(`${stufe}: dabei wurden Felder nachgezogen`, gezeichnet >= 1, `${gezeichnet} mal in 24 Bildern`); }

	// 7. Bewegtes wirft Schatten und hinterlaesst keine Spur; ruhende Bilder kosten nichts
	{ const f = boden(12, 0, 14, 224); neu({ sunv: sonne(50, 60), from: [0, 0, 1.7], to: [10, 0, 1.2] }, garten); for (let i = 0; i < 10; i++) bild(); const leerF = miss(f); let da = 0, kacheln = 0; for (let i = 0; i < 24; i++) { geht = [{ m: [6 + i * .5, 1 + Math.sin(i * .4), 1], h: [.3, .3, 1] }]; const z = bild(); kacheln = Math.max(kacheln, z.kacheln); if (i > 2 && i < 18) da = Math.max(da, unterschied(miss(f), leerF).mittel); } geht = []; for (let i = 0; i < 6; i++) bild(); const u = unterschied(miss(f), leerF);
		pruefe(`${stufe}: bewegter Werfer ist zu sehen`, da > .002, `Unterschied ${rund(da, 4)}`); pruefe(`${stufe}: und hinterlässt keine Spur`, u.hoechstens === 0, `höchstens ${rund(u.hoechstens, 5)}`); pruefe(`${stufe}: je Bild werden nur wenige Kacheln geholt`, kacheln <= 14, `höchstens ${kacheln} Rechtecke`);
		let auf = 0, wr = 0; for (let i = 0; i < 20; i++) { const z = bild(); auf = Math.max(auf, z.aufrufe); wr = Math.max(wr, z.rufe); } pruefe(`${stufe}: steht alles still, wird nichts gezeichnet`, auf === 0 && S.zahl.ruhend === 0, `${auf} eigene Aufrufe, die Teile werden ${wr} mal gefragt`); }

	// 8. Laub und Tuch lassen ein Viertel Licht durch, gefaerbt und ohne Muster
	for (const [art, name] of [[1, 'Laub'], [2, 'Tuch']]) { neu({ sunv: sonne(60, 60), from: [0, 0, 1.7], to: [10, 0, 1.2] }, [BODEN, { m: [9, 0, 3], h: [4, 4, .02], art }]); const f = merke(name, miss(boden(8, -1.5, 3, 96))), m = mittel([...f.s]), ab = Math.max(...f.s.map(x => Math.abs(x - m))), r = f.f[0] / f.s[0], b = f.f[2] / f.s[0]; pruefe(`${stufe}: ${name} lässt ein Viertel durch`, Math.abs(m - .25) < .02 && ab < .04, `${rund(m)}, Schwankung ${rund(ab)}`); pruefe(`${stufe}: Licht unter ${name} ist gefärbt`, art === 1 ? f.f[1] > f.f[2] * 1.8 : f.f[0] > f.f[2] * 1.4, `rot ${rund(r, 2)}, blau ${rund(b, 2)}`); }

	// 9. Sonne und Mond wechseln, ohne dass Schatten springen: am Umschlag traegt das Licht nichts mehr
	{ const richtung = h => { const tag = h > 5.4 && h < 20.2, a = tag ? (h - 5.4) / 14.8 * Math.PI : (h + 24 - 20.2) % 24 / 9.2 * Math.PI; return norm([Math.cos(a) * .95, -Math.sin(a) * .55 - .32, Math.max(.06, Math.sin(a) * (tag ? .92 : .75))]); }; // wie Game::sunDir
		let mx = 0; for (const h of [5.39, 5.41, 20.19, 20.21]) { bild({ hour: h, sunv: richtung(h) }, true); mx = Math.max(mx, B.u.uSchS.value.w); } pruefe(`${stufe}: Wechsel von Sonne und Mond ist unsichtbar`, mx < .01, `Anteil des Lichts ${rund(mx, 4)}`);
		neu({ hour: 23, sunv: sonne(45, 60) }, [BODEN, { m: [9, 0, 3], h: [4, 4, .05] }]); const f = miss(boden(8, -1.5, 2, 32)).f; pruefe(`${stufe}: Mondschatten ist aufgehellt und blau`, f[2] > .15 && f[2] < .4 && f[2] > f[0] * 1.8, `${rund(f[0], 2)} ${rund(f[1], 2)} ${rund(f[2], 2)}`); }

	// 10. Lampe mit eigenem Schatten
	if (S.plaetze.length) {
		const p = [9, 0, 2.4], lampe = [...p, 1, .6, .3, 9, 1, 0], q = { m: [10.2, .8, .5], h: [.25, .25, .5] }, f = { o: [6, -3, 0], x: [6, 0, 0], y: [0, 6, 0], n: 160, lampe: p }; quelle.lampenFest = [lampe]; neu({ hour: 23, sunv: sonne(45, 60), from: [0, 0, 1.7], to: [10, 0, 1.2] }, [BODEN, q]); const m = miss(f); let falsch = 0, dunkel = 0;
		for (let j = 0; j < 160; j++) for (let i = 0; i < 160; i++) { const o = [6 + (i + .5) / 160 * 6, -3 + (j + .5) / 160 * 6, 0], t = c => { const d = p.map((x, e) => x - c[e]), l = Math.hypot(...d); return trifft(c, d.map(x => x / l || 1e-9), q); }, a = t(o); if (a) dunkel++; let sicher = true; for (let e = 0; e < 8 && sicher; e++) if (t([o[0] + Math.cos(e * .785) * .16, o[1] + Math.sin(e * .785) * .16, 0]) !== a) sicher = false; if (sicher && Math.abs(m.s[j * 160 + i] - (a ? 0 : 1)) > .05) falsch++; }
		pruefe(`${stufe}: Lampenschatten stimmt mit dem Strahl überein`, falsch === 0 && dunkel > 200, `${falsch} falsche von ${dunkel} dunklen Punkten`);
		for (let i = 0; i < 24; i++) { geht = [{ m: [7 + i * .1, -1.2, .9], h: [.2, .2, .9] }]; bild({ from: [i * .1, 0, 1.7] }); } const mit = unterschied(miss(f), m).mittel; geht = []; for (let i = 0; i < 4; i++) bild(); const u = unterschied(miss(f), m); pruefe(`${stufe}: Figur an der Lampe wirft und hinterlässt keine Spur`, mit > .01 && u.hoechstens < 1e-4, `${rund(mit, 3)}, danach ${rund(u.hoechstens, 5)}`);
		quelle.lampenFest = Array.from({ length: 12 }, (_, i) => [6 + i * 3, i % 2 ? 4 : -4, 2.4, 1, .6, .3, 7, 1, 1]); bild({ from: [0, 0, 1.7] }, true); let sprung = 0, vorW = new Map(); for (let i = 0; i < 160; i++) { const x = i * .15; bild({ from: [x, 0, 1.7], to: [x + 10, 0, 1.2] }); const jetzt = new Map(S.plaetze.filter(q => q.an && B.u.uSchL.value[q.i].w > 0).map(q => [q.p.join(), q.w])); if (i) { for (const [k, w] of jetzt) sprung = Math.max(sprung, Math.abs(w - (vorW.get(k) ?? 0))); for (const [k, w] of vorW) if (!jetzt.has(k)) sprung = Math.max(sprung, w); } vorW = jetzt; } pruefe(`${stufe}: Lampen wechseln ihren Platz weich`, sprung < .12, `höchstens ${rund(sprung)} je Bild`); quelle.lampenFest = [];
	}
	Z.frei();
}
try { for (const s of (Q.get('guete') ?? 'voll,leicht').split(',')) await lauf(s); } catch (e) { pruefe('Lauf bis zum Ende', false, e.stack ?? e); } window.ergebnis = aus;
