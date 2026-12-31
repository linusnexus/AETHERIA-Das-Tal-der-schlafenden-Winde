// Himmel, Wolken, Luft. Rechnet einmal beim Laden die Rauschstoffe, fuehrt dann scheibchenweise die Wolkenkarte und die Himmelstafel nach und malt den Hintergrund hinter alles Feste.
// Fuer andere Teile: glsl/himmel.glsl (himmelWeich, verlauf, wolkenSchatten), glsl/nebel.glsl (nebel, nebelNur, nebelSchein). Farben: luft.js
import { luft, klemm, stufe } from './luft.js';
import dunst from './dunst.js';
const KARTE = { voll: 1536, hoch: 1152, mittel: 768, leicht: 512 }, SCHEIBEN = { voll: 32, hoch: 24, mittel: 16, leicht: 16 };
const EINZELN = ['hour', 'night', 'over', 'heaven', 'abyss', 'veil', 'dusk', 'dark', 'rain', 'wet', 'wind', 'under', 'haze', 'mist', 'mistTop', 'stars', 'toneWind', 'aurora', 'bow', 'time', 'thunder', 'tear', 'seam', 'line'], DREI = ['eye', 'mistC', 'toneSun', 'toneZenith', 'toneHorizon', 'toneGround'];
// Der Kopf als einfache Zahlen: Felder, die eine Quelle nicht kennt, bleiben weg
export function kopfwerte(kopf) { const K = {}; for (const n of EINZELN) if (kopf[n] !== undefined) K[n] = +(kopf[n].length ? kopf[n][0] : kopf[n]); for (const n of DREI) if (kopf[n] !== undefined) K[n] = [kopf[n][0], kopf[n][1], kopf[n][2]]; if (kopf.bolt !== undefined) K.bolt = Array.from(kopf.bolt); return K; }

export default function himmel(B) {
	const { THREE, renderer } = B, u = B.u, wert = v => ({ value: v }), v3 = () => wert(new THREE.Vector3()), v4 = (...a) => wert(new THREE.Vector4(...a));
	for (const n of ['uHZenit', 'uHSaum', 'uHBand', 'uHGlut', 'uHGegen', 'uHBoden', 'uHHof', 'uHSonne', 'uHLicht', 'uNBodenC', 'uNBlau', 'uNGlut', 'uNTief', 'uNTiefNah', 'uHOben', 'uHUnten']) u[n] = v3(); for (const n of ['uHArt', 'uWZug', 'uNLuft', 'uNBoden', 'uNWelt', 'uNWasser', 'uNBogen']) u[n] = v4();
	u.uMuster = wert(null); u.uKuppe = wert(null); u.uHimmelTafel = wert(null); u.uNGlut.value.set(.130, .020, .050); u.uNWasser.value.set(.018, .115, .175, 0);
	const eigen = { uWolkeA: wert(null), uWolkeB: wert(null), uWHell: v3(), uWMitte: v3(), uWDunkel: v3(), uWSaum: v3(), uHMond: v4(), uHNacht: v4(), uHFeder: v4(), uHBlitz: v4(1, 0, 0, 0), uHBlitz2: v4(), uHSchein: v4(), uHMeer: v4(), uHBerg: v3(), uHBergLicht: v3(), uHRiss: v4(), uWForm: v4(), uWRand: v4() };
	const bau = { uWStoff: wert(null), uWForm: v4(), uWRand: v4(), uWZug: v4(), uHLicht: v3() };          // Zahlen der Karte, die gerade entsteht: bleiben fest, bis sie fertig ist
	let raum, eben, karten = [], tafel, mKarte, mBild, mTafel, mRaum, mEben, mKuppe, kuppe, zeile = 0, alt = 0, neu = 0, reif = 0, takt = 0, erste = true, zug = [0, 0], letzte = null, linie = null, L = null, probe = null, stand = null;
	const N = () => KARTE[B.guete.stufe] ?? KARTE[B.guete.name] ?? 1024, S = () => SCHEIBEN[B.guete.stufe] ?? SCHEIBEN[B.guete.name] ?? 24;
	const ziel = (w, h, o = {}) => new THREE.WebGLRenderTarget(w, h, { type: THREE.UnsignedByteType, format: THREE.RGBAFormat, depthBuffer: false, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter, generateMipmaps: false, ...o });
	function karteAnfangen() { // Zahlen festhalten
		const f = L.wolkenform; bau.uWForm.value.set(f.basis, f.nah, f.turm, f.dichte); bau.uWRand.value.set(f.deckNah, f.deckFern, f.ab, f.voll); bau.uWZug.value.set(zug[0], zug[1], u.uWZug.value.z, u.uWZug.value.w); bau.uHLicht.value.copy(u.uHLicht.value); zeile = 0;
	}
	function scheibe(t, y0, y1) { t.scissorTest = true; t.scissor.set(0, y0, t.width, y1 - y0); B.quad(mKarte, t); t.scissorTest = false; }
	function karteGanz() { karteAnfangen(); for (const i of [0]) scheibe(karten[i], 0, karten[i].height); alt = neu = 0; reif = 1; karteAnfangen(); erste = false; }
	const bauplatz = () => [0, 1, 2].find(i => i !== alt && i !== neu);
	function karteWeiter() {
		const n = S(), t = karten[bauplatz()], hoch = Math.ceil(t.height / n), y = zeile * hoch; if (y < t.height) scheibe(t, y, Math.min(t.height, y + hoch)); zeile++; reif = Math.min(1, reif + 1 / n);
		if (zeile >= n) { const fertig = bauplatz(); alt = neu; neu = fertig; reif = 0; karteAnfangen(); }
	}
	const setze = (o, a) => o.value.set(...a), D = dunst(B);
	return {
		name: 'himmel', bausteine: ['himmelsrauschen', 'wolken', 'himmelsbild', 'quellen', ...D.bausteine], dunst: D, get luft() { return L; }, toene: { uWHell: eigen.uWHell, uWMitte: eigen.uWMitte, uWDunkel: eigen.uWDunkel, uWSaum: eigen.uWSaum }, get stoffe() { return { muster: u.uMuster.value, raum: raum?.texture }; },
		async laden(melde) {
			mRaum = B.stoff({ name: 'himmel raumstoff', mischung: 'voll', uniforms: { uLage: wert(0) }, farbe: '#include <himmelsrauschen>\nuniform float uLage; void main() { o = raumstoff(vec3(q, uLage)); }' });
			mEben = B.stoff({ name: 'himmel muster', mischung: 'voll', farbe: '#include <himmelsrauschen>\nvoid main() { o = muster(q); }' });
			mKuppe = B.stoff({ name: 'himmel kuppen', mischung: 'voll', farbe: '#include <himmelsrauschen>\nvoid main() { o = kuppen(q); }' });
			mKarte = B.stoff({ name: 'himmel wolkenkarte', mischung: 'voll', uniforms: bau, farbe: '#include <himmel>\n#include <wolken>\nvoid main() { o = karte(kartenRichtung(q), gl_FragCoord.xy); }' });
			mTafel = B.stoff({ name: 'himmel tafel', mischung: 'voll', uniforms: eigen, defines: { H_WEICH: 1, GANG: 4 }, farbe: '#include <himmelsbild>\nvoid main() { o = vec4(clamp(himmelsbild(tafelRichtung(q), gl_FragCoord.xy), 0., 24.), 1.); }' });
			mBild = B.stoff({ name: 'himmel', mischung: 'fest', voll: true, tiefe: 'lesen', uniforms: eigen, defines: { GANG: { voll: 14, hoch: 12, mittel: 9, leicht: 6 }[B.guete.stufe] ?? 12 }, farbe: '#include <himmelsbild>\nvoid main() { vec3 d = normalize(strahl(q)); fest(himmelsbild(d, gl_FragCoord.xy), vec3(0., 0., 1.), 255., MERK_OHNE_TUSCHE); }' });
			const mehr = await D.laden(); await B.uebersetze?.([mRaum, mEben, mKuppe, mKarte, mTafel, mBild, ...mehr], x => melde?.(x * .7));
			const n = 64; raum = new THREE.WebGL3DRenderTarget(n, n, n, { type: THREE.UnsignedByteType, format: THREE.RGBAFormat, depthBuffer: false }); Object.assign(raum.texture, { minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter, wrapS: THREE.RepeatWrapping, wrapT: THREE.RepeatWrapping, wrapR: THREE.RepeatWrapping, generateMipmaps: false });
			for (let z = 0; z < n; z++) { mRaum.uniforms.uLage.value = (z + .5) / n; renderer.setRenderTarget(raum, z); B.quad(mRaum); if (z % 8 === 7) { melde?.(.7 + .25 * z / n); await B.tor?.luft(); } } bau.uWStoff.value = raum.texture;
			eben = ziel(512, 512, { wrapS: THREE.RepeatWrapping, wrapT: THREE.RepeatWrapping, generateMipmaps: true, minFilter: THREE.LinearMipmapLinearFilter, anisotropy: 4 }); B.quad(mEben, eben); await B.tor?.luft(); u.uMuster.value = eben.texture;
			kuppe = ziel(1024, 1024, { type: THREE.HalfFloatType, format: THREE.RGBAFormat, wrapS: THREE.RepeatWrapping, wrapT: THREE.RepeatWrapping, generateMipmaps: true, minFilter: THREE.LinearMipmapLinearFilter }); B.quad(mKuppe, kuppe); await B.tor?.luft(); u.uKuppe.value = kuppe.texture;
			tafel = ziel(256, 256, { type: THREE.HalfFloatType, generateMipmaps: true, minFilter: THREE.LinearMipmapLinearFilter }); u.uHimmelTafel.value = tafel.texture; melde?.(1);
		},
		groesse(b, h) { if (b) D.groesse(b, h); const n = N(); if (karten[0]?.width !== n) { karten.forEach(k => k.dispose()); karten = [0, 1, 2].map(() => ziel(n, n)); erste = true; } },
		bild(F) {
			const K = kopfwerte(F.kopf); L = luft(K); const p = L, dt = F.sprung ? 0 : Math.min(F.dt ?? 0, .25), wind = (K.wind ?? 1) * (K.toneWind ?? 1), t = K.time ?? F.zeit ?? 0;
			if (letzte === null || F.sprung && Math.abs(t - letzte) > 5) zug = [t * 6.6 % 1e5, t * 4.7 % 1e5]; else { zug[0] += dt * wind * 6.6; zug[1] += dt * wind * 4.7; } letzte = t;
			for (const [n, f] of [['uHZenit', 'zenit'], ['uHSaum', 'saum'], ['uHBand', 'band'], ['uHGlut', 'glut'], ['uHGegen', 'gegen'], ['uHBoden', 'boden'], ['uHHof', 'hof'], ['uHSonne', 'sonne'], ['uHArt', 'art'], ['uNBlau', 'blau'], ['uNLuft', 'dunst'], ['uNWelt', 'nwelt']]) setze(u[n], p[f]);
			setze(u.uNBodenC, p.nwelt[0] > .001 ? p.mistC.map((v, i) => v + (p.deckenC[i] - v) * p.nwelt[0]) : p.mistC); u.uNBoden.value.set(p.bodennebel[0], p.bodennebel[1], (t * .013) % 64, p.bodennebel[3]);
			// Loch in der Sonne (Halbmesser gegen den der Sonne), Naht, Knopf: waechst und schliesst sich langsam, springt nur mit der Kamera
			{ const r = eigen.uHRiss.value, w = F.sprung ? 1 : 1 - Math.exp(-dt * .5), h = K.tear ?? 0, s = Math.round(K.seam ?? 0); r.x += (.92 * h ** .45 - r.x) * w; r.y += ((s === 1 ? 1 : 0) - r.y) * w; r.z += ((s === 2 ? 1 : 0) - r.z) * w;
				const z = K.line ?? 0; r.w = z <= 0 ? 0 : z < 1 ? z : linie === null ? 1 : linie <= 0 ? 0 : Math.min(1, r.w + Math.min(F.dt ?? 0, .25) / 5); linie = z; } // Kreidelinie im Mondgarten: laeuft in fuenf Sekunden durch, auch ueber einen Schnitt hinweg; ein Bruchteil haelt sie an
			// Licht und Streulicht im Land kommen aus demselben Himmel, stetig ueber den ganzen Tag
			setze(u.uHLicht, p.licht); setze(u.uLicht, p.licht); setze(u.uSonneC, p.lichtC); setze(u.uHOben, p.umOben); setze(u.uHUnten, p.umUnten); setze(u.uNTief, p.tief[2]); setze(u.uNTiefNah, p.tief[3]); setze(u.uNGlut, p.tief[4]); u.uNacht.value = p.nachtW;
			u.uWZug.value.set(zug[0], zug[1], p.over, p.wolkenschatten); u.uNBogen.value.set(p.bogen * p.helle * .55, K.rain ?? 0, 0, p.nebelkreis);
			setze(eigen.uWHell, p.hell); setze(eigen.uWMitte, p.mitte); setze(eigen.uWDunkel, p.dunkel); setze(eigen.uWSaum, p.hof.map((v, i) => v * 1.4 + p.hell[i] * .12)); setze(eigen.uHMond, p.mondschein); setze(eigen.uHBerg, p.berg); setze(eigen.uHBergLicht, p.berglicht); setze(eigen.uHSchein, p.schein); if (!p.art[2]) eigen.uHSchein.value.y += .0045 * Math.min(1, eigen.uHRiss.value.x * 4) + .009 * eigen.uHRiss.value.x; // das Loch zerrt an der Sonne, sie steht groesser da
			const px = 2 * Math.tan((F.kamera.fov ?? 60) * Math.PI / 360) / Math.max(1, u.uGroesse?.value.y ?? 720); eigen.uHNacht.value.set(p.sterne, p.polar, t, px); eigen.uHBlitz2.value.w = p.regenfern; eigen.uHMeer.value.set(...p.wolkenmeer, 0, 0); this.blitze(K, t);
			eigen.uHFeder.value.set(p.federn, t * .0021 * wind, t * .0009 * wind, reif); stand = K; D.bild(F, p, zug);
		},
		tafel(F) { // Karte: nach einem Sprung ganz, sonst eine Scheibe je Bild. Tafel: jedes zweite Bild
			const K = stand, p = L; if (!karten.length) this.groesse(0, 0); const sonst = probe && (Math.abs(probe[0] - p.over) > .25 || Math.abs(probe[1] - p.oben) > .25 || Math.abs(probe[2] - K.hour) > .7 && Math.abs(probe[2] - K.hour) < 23.3); if (p.unten < .999) { if (erste || F.sprung || sonst) { karteGanz(); probe = [p.over, p.oben, K.hour]; } else { karteWeiter(); probe = [p.over, p.oben, K.hour]; } }
			eigen.uWolkeA.value = karten[alt].texture; eigen.uWolkeB.value = karten[neu].texture; eigen.uHFeder.value.w = reif;
			if (F.sprung || takt++ % 2 === 0) B.quad(mTafel, tafel);
		},
		// Gewitter: naher Blitz aus dem Kern (bolt: Ort und Alter), fernes Wetterleuchten aus der Zeit
		blitze(K, t) {
			let hell = 0, saat = 0, fern = .6, richtung = null, leucht = 0; const b = K.bolt; if (b && b[3] >= 0 && b[3] < 1.2) { const x = b[0] - K.eye[0], y = b[1] - K.eye[1], w = Math.hypot(x, y) || 1; richtung = [x / w, y / w, .16]; fern = klemm(w / 1500); hell = this.zucken(b[3]); saat = Math.abs(b[0] * .37 + b[1] * .11) % 1; }
			const g = klemm(K.thunder ?? 0); if (g > .02) { const i = Math.floor(t / 5.3), h = n => { const s = Math.sin((i + 1) * 12.9898 + n * 78.233) * 43758.5453; return s - Math.floor(s); }, a = t - i * 5.3 - h(1) * 3.6; if (a > 0 && a < 1.2 && h(2) < .35 + .6 * g) { leucht = this.zucken(a) * g * (.5 + .5 * h(3)); if (hell < .02 && h(4) < .45) { const w = h(5) * 6.283; richtung = [Math.cos(w), Math.sin(w), .14]; hell = this.zucken(a) * g * .8; saat = h(6); fern = .55 + .45 * h(7); } } saat ||= h(6); }
			if (richtung) { eigen.uHBlitz.value.set(...richtung, 0); const l = Math.hypot(...richtung); eigen.uHBlitz.value.multiplyScalar(1 / l); } eigen.uHBlitz.value.w = hell; Object.assign(eigen.uHBlitz2.value, { x: saat, y: fern, z: leucht }); u.uNBogen.value.z = Math.max(hell, leucht);
		},
		zucken: a => a < 0 ? 0 : (Math.exp(-a * 9) + .75 * Math.exp(-Math.abs(a - .17) * 26) + .45 * Math.exp(-Math.abs(a - .36) * 18)) * (a < .02 ? a / .02 : 1),
		hintergrund() { B.quad(mBild); }, // hinter alles Feste, das Ziel steht schon
		aufkleber(P) { D.aufkleber(P); }, effekte(P) { D.effekte(P); },
		frei() { D.frei(); for (const t of [raum, eben, kuppe, tafel, ...karten]) t?.dispose(); for (const m of [mKarte, mBild, mTafel, mRaum, mEben, mKuppe]) m?.dispose(); },
	};
}
