// Teil «nach»: Verdeckung und Kontaktschatten, zeitliche Glaettung, Bewegungs- und Tiefenunschaerfe, Lichthof, Schlussbild. Die Zeichnungen liegen in nach/*.glsl, Farbwissen in glsl/tonwert.glsl.
// Schritte in kette.js: vorab (Versatz der Kamera), aufkleber (Verdeckung, vor der Tusche), schluss (alles andere bis auf die Leinwand)
export function halton(i, b) { let f = 1, r = 0; for (; i > 0; i = Math.floor(i / b)) { f /= b; r += f * (i % b); } return r; }
const STUFEN = { voll: { feld: true, zug: true, scheiben: 2, schritte: 5 }, hoch: { feld: true, zug: true, scheiben: 1, schritte: 5 }, mittel: { feld: true, zug: false, scheiben: 1, schritte: 4 }, leicht: { feld: false, zug: false, scheiben: 1, schritte: 4 } };
// Wofuer es unscharf wird: blende (Hintergrund in Unendlich: 1 = groesster Kreis), kreis (Halbmesser in Zeilen von 1080), nah: auch Naeheres als die Schaerfe
const FELD = { gespraech: { blende: 1.15, kreis: 11 }, held: { blende: 1.0, kreis: 9 }, aussicht: { blende: .9, kreis: 8, abstand: 160 }, fahrt: { blende: 1.3, kreis: 14 } };

// Gewicht je Stufe des Lichthofs (1/2 .. 1/64 bei 1080 Zeilen): dichter Saum, weiter leiser Schein. Andere Hoehen verschieben die Reihe, der Hof bleibt gleich gross im Bild
const HOF = [.06, .12, .20, .28, .32, .28, .16], hofGewicht = i => { const a = Math.max(0, Math.min(HOF.length - 1, i + 1)), k = Math.min(HOF.length - 2, Math.floor(a)); return i > HOF.length - 1 ? 0 : HOF[k] + (HOF[k + 1] - HOF[k]) * (a - k); };

export default function nach(B) {
	const { THREE, renderer } = B, G = B.guete, S = { ...STUFEN[G.stufe] ?? STUFEN.voll }, W = value => ({ value }), V2 = () => new THREE.Vector2(), V4 = (...a) => new THREE.Vector4(...a), quer = Math.max;
	for (const k of Object.keys(S)) if (G[k] !== undefined) S[k] = G[k];
	const U = { // gemeinsam fuer alle Durchgaenge dieses Teils
		uAus: W(V4(1, 1, 1, 1)), uVersatz: W(V2()), uRueck: W(new THREE.Matrix4()), uNeu: W(1), uMitTempo: W(0), uFahrt: W(0), uGlatt: W(V4(14, 8, 1, 1)), uFarbe: W(null), uTempo: W(null), uVerlauf: W(null), uMerk: W(null),
		uHalb: W(V4(1, 1, 1, 1)), uAo: W(V4(1.5, 1, .4, .8)), uAoT: W(null), uRichtung: W(V2()), uTakt: W(0), uAus1: W(null), uAus2: W(null), uTexel: W(V4()), uHof: W(V4()), uZieh: W(V4()), uGewicht: W(V2()),
		uQuell: W(null), uMessT: W(null), uFeldK: W(V4()), uFeldH: W(V4()), uZug: W(V4()), uWegT: W(null), uKachelT: W(null), uBildT: W(null), uHofT: W(null), uSchweifT: W(null), uWarpT: W(null), uFeldT: W(null),
		uMass: W(V4()), uStich: W(V4(1, 1, 1, 0)), uLage: W(V4(1, 1, 0, 0)), uBlitzC: W(V4()), uGefuehl: W(V4()), uKant: W(null), uFlaeche: W(null),
	};
	const M = {}, T = {}; let hof = [], auf = [], ib = 1, ih = 1, ob = 1, oh = 1, alt = null, neu = null, frisch = true, takt = 0, schwarz;
	// Wuensche der Seiten und der Einstellungen. Werte gleiten von selbst dorthin
	const wunsch = { feld: null /* { art: 'gespraech' | 'held' | 'aussicht' | 'fahrt', abstand (m, 0: Bildmitte messen), staerke 0..1 } */, wunde: 0, traum: 0, zug: 1 /* Bewegungsunschaerfe: 0 aus, 1 Vorgabe, 2 doppelt so lang */, felder: true, schweif: 1, lichthof: 1, schaerfe: 1, versatz: null };
	const ist = { feld: 0, wunde: 0, traum: 0, finster: 0, puls: 0, art: FELD.gespraech, abstand: 0 }, sanft = (a, b, dt, s) => a + (b - a) * (1 - Math.exp(-dt / s));
	const ziel = (n, b, h, o) => { T[n]?.dispose(); T[n] = B.bild(quer(1, b), quer(1, h), o); return T[n]; };
	const BYTE = { art: THREE.UnsignedByteType, filter: THREE.NearestFilter };

	const teil = {
		name: 'nach', wunsch, ist, T, U, S,
		async laden(melde) {
			await Promise.all(['rauschen', 'tiefe', 'tonwert', 'unterwasser'].map(n => B.baustein(n)));
			const text = Object.fromEntries(await Promise.all(['glatt', 'hof', 'ao', 'feld', 'zug', 'schluss', 'smaa'].map(async n => [n, await B.text(`bild/nach/${n}.glsl`)])));
			const m = (n, datei, defines, o = {}) => { M[n] = B.stoff({ name: 'nach ' + n, mischung: 'voll', farbe: text[datei], uniforms: U, defines, ...o }); };
			m('hof0', 'hof', { ART: 0 }); m('hof1', 'hof', { ART: 1 }); m('hof2', 'hof', { ART: 2 }); m('kern', 'hof', { ART: 3 }); m('schweif', 'hof', { ART: 4 });
			m('schluss', 'schluss', G.glaettung ? {} : { WASSER_HIER: 1 });
			if (G.glaettung) m('glatt', 'glatt'); else if (G.smaa !== false) for (let i = 0; i < 3; i++) m('smaa' + i, 'smaa', { ART: i });
			if (G.ao) { m('ao0', 'ao', { ART: 0, SCHEIBEN: S.scheiben, SCHRITTE: S.schritte }); m('ao1', 'ao', { ART: 1 }); m('ao2', 'ao', { ART: 2 }, { mischung: 'mal', voll: true, tiefe: 'aus' }); }
			if (S.feld) for (let i = 0; i < 4; i++) m('feld' + i, 'feld', { ART: i });
			if (S.zug && G.glaettung) for (let i = 0; i < 4; i++) m('zug' + i, 'zug', { ART: i });
			schwarz = new THREE.DataTexture(new Uint8Array(4), 1, 1); schwarz.needsUpdate = true; await B.uebersetze(Object.values(M), melde);
		},
		groesse(b, h, bg = b, hg = h) {
			ib = b; ih = h; [ob, oh] = G.glaettung ? [bg, hg] : [b, h]; U.uAus.value.set(ob, oh, 1 / ob, 1 / oh); frisch = true; for (const n of Object.keys(T)) { T[n].dispose(); delete T[n]; }
			if (G.glaettung) for (const n of ['a', 'b']) { const t = ziel(n, ob, oh, { zahl: 2 }), k = t.textures[1]; k.minFilter = k.magFilter = THREE.NearestFilter; } else { ziel('roh', bg, hg, BYTE); ziel('kant', bg, hg, BYTE); ziel('flaeche', bg, hg, BYTE); } alt = T.a; neu = T.b;
			hof = []; auf = []; let x = ob, y = oh; for (let i = 0, n = Math.min(7, Math.max(3, G.licht + Math.round(Math.log2(oh / 1080)))); i < n && Math.min(x, y) > 3; i++) { x = quer(2, x >> 1); y = quer(2, y >> 1); hof.push(ziel('ab' + i, x, y)); auf.push(ziel('auf' + i, x, y)); }
			const v = hof[1] ?? hof[0]; for (const n of ['z0', 'z1', 'z2', 'z3']) ziel(n, v.width, v.height);
			if (G.ao) { const hb = (ib + 1) >> 1, hh = (ih + 1) >> 1; U.uHalb.value.set(hb, hh, 1 / hb, 1 / hh); ziel('ao', hb, hh, BYTE); ziel('ao2', hb, hh, BYTE); }
		},
		// Versatz der Kamera vor dem Bild, Richtung in kette.js: was ruhig bei x laege, liegt bei x + Versatz
		vorab(F) {
			const v = B.versatz; if (!G.glaettung) { v.x = v.y = 0; return; } const n = G.massstab < .99 ? Math.ceil(8 / (G.massstab * G.massstab)) : 8; takt = F.sprung ? 0 : (takt + 1) % (n * 64); /* nach einem Sprung von vorn: gleiche Fahrt, gleiches Bild */ const i = takt % n + 1;
			if (wunsch.versatz) [v.x, v.y] = wunsch.versatz; else { v.x = halton(i, 2) - .5; v.y = halton(i, 3) - .5; }
		},
		bild(F) {
			const k = F.kopf, dt = Math.min(.1, quer(0, F.dt)), wert = (n, sonst) => k[n]?.[0] ?? sonst, sprung = F.sprung, ruhig = wert('reduced', 0) > .5; U.uVersatz.value.set(B.versatz.x, B.versatz.y); U.uTakt.value = G.glaettung ? takt % 64 : 0;
			U.uRueck.value.copy(B.u.uSichtProjRuhig.value).invert().premultiply(B.u.uVorSichtProj.value); U.uNeu.value = sprung || frisch ? 1 : 0; U.uFahrt.value = teil.weg(F); U.uMitTempo.value = B.ziel.tempo ? 1 : 0;
			const film = k.focus?.[1] > 0 ? { art: 'gespraech', abstand: k.focus[0], staerke: k.focus[1] } : null, soll = film ?? wunsch.feld, f = soll && wunsch.felder && S.feld ? soll : null; if (f) { ist.art = FELD[f.art] ?? FELD.gespraech; ist.abstand = f.abstand ?? ist.art.abstand ?? 0; } ist.feld = sprung ? f ? f.staerke ?? 1 : 0 /* nach einem Schnitt gilt das neue Bild sofort */ : sanft(ist.feld, f ? f.staerke ?? 1 : 0, dt, .22); if (ist.feld < .004) ist.feld = 0;
			ist.wunde = sprung ? wert('wound', wunsch.wunde) : sanft(ist.wunde, wert('wound', wunsch.wunde), dt, .25); ist.traum = sprung ? wert('dream', wunsch.traum) : sanft(ist.traum, wert('dream', wunsch.traum), dt, .5); ist.finster = quer(wert('dark', 0), .55 * wert('dusk', 0));
			ist.puls = ruhig || ist.wunde < .3 ? 0 : (() => { const p = (F.zeit * (1.05 + .55 * ist.wunde)) % 1; return Math.exp(-p * 9) + .6 * Math.exp(-Math.abs(p - .28) * 16); })();
			const g = k.grade ?? [1, 1, 1, 0], gl = quer(.05, .2126 * g[0] + .7152 * g[1] + .0722 * g[2]); U.uStich.value.set(g[0] / gl, g[1] / gl, g[2] / gl, g[3]); U.uLage.value.set(wert('sat', 1), wert('contrast', 1), ist.finster, wert('fade', 0));
			const c = k.flashC ?? [1, 1, 1, 1], cl = quer(.2, c[0], c[1], c[2]); U.uBlitzC.value.set(c[0] / cl, c[1] / cl, c[2] / cl, wert('flash', 0) * (c[3] ?? 1) * (ruhig ? .25 : 1)); U.uGefuehl.value.set(ist.wunde * (1 + .10 * ist.puls), ist.traum, ist.puls, B.warpAn ? 1 : 0);
		},
		// Verdeckung und Kontaktschatten auf das Feste rechnen, bevor die Tusche darueber geht
		aufkleber() {
			if (!G.ao || !M.ao0) return; const h = U.uHalb.value, wohin = B.ziel.schein; U.uAo.value.set(1.5, 1, .42, B.u.uNacht.value > .5 ? .55 : .85); B.quad(M.ao0, T.ao); U.uAoT.value = T.ao.texture; U.uRichtung.value.set(1, 0); B.quad(M.ao1, T.ao2); U.uAoT.value = T.ao2.texture; U.uRichtung.value.set(0, 1); B.quad(M.ao1, T.ao); U.uAoT.value = T.ao.texture; B.quad(M.ao2, wohin);
		},
		glaetten() { const Z = B.ziel; U.uFarbe.value = Z.farbe; U.uTempo.value = Z.tempo; U.uVerlauf.value = alt.textures[0]; U.uMerk.value = alt.textures[1]; B.quad(M.glatt, neu); [alt, neu] = [neu, alt]; frisch = false; return alt.textures[0]; },
		schluss(F) {
			const Z = B.ziel; let bild = G.glaettung ? teil.glaetten() : Z.farbe;
			if (M.zug0 && wunsch.zug > 0) bild = teil.verwischen(F, bild);
			U.uBildT.value = bild; const feld = ist.feld > 0 && M.feld0; if (feld) teil.unschaerfe(bild); U.uFeldT.value = feld ? T.fe1.texture : schwarz;
			teil.lichthof(bild); U.uWarpT.value = Z.warp?.texture ?? schwarz; U.uMass.value.set(.90 * wunsch.lichthof * (1 + .6 * ist.traum), .30 * wunsch.schweif * wunsch.lichthof, (G.glaettung ? .85 : .35) * wunsch.schaerfe * (1 - .8 * ist.traum), feld ? 1 : 0);
			if (!M.smaa0) { B.quad(M.schluss, null); return; }
			const g = renderer.domElement; U.uAus.value.set(g.width, g.height, 1 / g.width, 1 / g.height); B.quad(M.schluss, T.roh); U.uQuell.value = T.roh.texture; renderer.setRenderTarget(T.kant); renderer.setClearColor(0, 0); renderer.clear(true, false, false); B.quad(M.smaa0, T.kant); U.uKant.value = T.kant.texture; renderer.setRenderTarget(T.flaeche); renderer.clear(true, false, false); B.quad(M.smaa1, T.flaeche); U.uFlaeche.value = T.flaeche.texture; B.quad(M.smaa2, null); U.uAus.value.set(ob, oh, 1 / ob, 1 / oh);
		},
		schwelle() { const u = B.u, dunkel = quer(u.uNacht.value, u.uWelt.value.y, ist.finster); return 1.55 - .45 * dunkel - .75 * ist.traum; }, // im Dunkeln glueht schon, was am Tag nur hell ist
		lichthof(bild) {
			const t = U.uTexel.value, n = hof.length, traum = ist.traum, lage = Math.log2(oh / 1080), gw = hof.map((_, i) => hofGewicht(i - lage) * (1 + traum * i * .5)); U.uHof.value.set(teil.schwelle(), .55, 14, 1); U.uAus1.value = bild; t.set(ob, oh, 1 / ob, 1 / oh); B.quad(M.hof0, hof[0]);
			for (let i = 1; i < n; i++) { const q = hof[i - 1]; U.uAus1.value = q.texture; t.set(q.width, q.height, 1 / q.width, 1 / q.height); B.quad(M.hof1, hof[i]); }
			let q = hof[n - 1]; for (let i = n - 2; i >= 0; i--) { U.uAus1.value = q.texture; U.uAus2.value = hof[i].texture; t.set(q.width, q.height, 1 / q.width, 1 / q.height); U.uGewicht.value.set(gw[i], 1.06); U.uHof.value.w = i === n - 2 ? gw[n - 1] : 1; B.quad(M.hof2, auf[i]); q = auf[i]; } U.uHofT.value = q.texture;
			if (wunsch.schweif <= 0 || !T.z0) { U.uSchweifT.value = schwarz; return; } // Schweif: nur kleine, starke Kerne. Ein langer, fast waagrechter Strich und ein kurzer quer dazu
			const v = hof[1] ?? hof[0], h0 = hof[0], b = v.width, h = v.height, k = h / 270, zug = (von, nachT, wx, wy, w, g) => { U.uAus1.value = von.texture; U.uZieh.value.set(wx * k / b, wy * k / h, .965, w); U.uGewicht.value.set(g, 1); B.quad(M.schweif, nachT); }; U.uAus1.value = h0.texture; U.uAus2.value = hof[Math.min(n - 1, 3)].texture; t.set(h0.width, h0.height, 1 / h0.width, 1 / h0.height); U.uHof.value.x = 1.8; B.quad(M.kern, T.z0);
			zug(T.z0, T.z1, .985, .17, 1, 1); zug(T.z1, T.z2, .985, .17, 5, 1.5); zug(T.z2, T.z3, .985, .17, 14, 1.2); zug(T.z0, T.z1, -.17, .985, 1, .8); zug(T.z1, T.z2, -.17, .985, 5, 1); U.uAus1.value = T.z3.texture; U.uAus2.value = T.z2.texture; U.uGewicht.value.set(1, 1); U.uHof.value.w = 1; t.set(b, h, 1 / b, 1 / h); B.quad(M.hof2, T.z1); U.uSchweifT.value = T.z1.texture;
		},
		unschaerfe(bild) {
			const b = quer(1, ob >> 1), h = quer(1, oh >> 1); if (!T.fe0) { ziel('fe0', b, h); ziel('fe1', b, h); ziel('fe2', b, h); for (const n of ['me0', 'me1']) ziel(n, 1, 1, { filter: THREE.NearestFilter }); teil.messNeu = true; }
			const a = ist.art, hv = U.uHalb.value.clone(); U.uFeldK.value.set(ist.abstand, a.kreis * oh / 2160 * ist.feld, a.blende * ist.feld, teil.messNeu || U.uNeu.value ? 1 : 1 - Math.exp(-B.u.uDt.value / .16)); U.uHalb.value.set(b, h, 1 / b, 1 / h);
			U.uMessT.value = T.me0.texture; B.quad(M.feld0, T.me1); [T.me0, T.me1] = [T.me1, T.me0]; U.uMessT.value = T.me0.texture; teil.messNeu = false;
			U.uQuell.value = bild; B.quad(M.feld1, T.fe0); U.uQuell.value = T.fe0.texture; B.quad(M.feld2, T.fe2); U.uQuell.value = T.fe2.texture; B.quad(M.feld3, T.fe1); U.uHalb.value.copy(hv);
		},
		verwischen(F, bild) {
			const k = F.kopf, eile = B.u.uDt.value > 0 ? U.uFahrt.value / B.u.uDt.value : 0, stoss = Math.max(0, Math.min(1, (eile - 15) / 10)); // m/s: Laufen und Gleiten bleiben scharf, erst der Windsprung zieht
			if (!T.zu0) { const o = { format: THREE.RGFormat, filter: THREE.NearestFilter }, b = Math.ceil(ib / 4), h = Math.ceil(ih / 4); ziel('zu0', b, h, o); ziel('zu1', Math.ceil(b / 4), Math.ceil(h / 4), o); ziel('zu2', Math.ceil(b / 4), Math.ceil(h / 4), o); ziel('zug', ob, oh); }
			if (U.uNeu.value) return bild; U.uTempo.value = B.ziel.tempo; U.uZug.value.set(.55 * wunsch.zug, .012, (k.reduced?.[0] > .5 ? 0 : .8) * stoss, .055 * Math.max(1, wunsch.zug)); B.quad(M.zug0, T.zu0); U.uWegT.value = T.zu0.texture; B.quad(M.zug1, T.zu1); U.uWegT.value = T.zu1.texture; B.quad(M.zug2, T.zu2); U.uKachelT.value = T.zu2.texture; U.uQuell.value = bild; B.quad(M.zug3, T.zug); return T.zug.texture;
		},
		weg(F) { const p = F.kamera.position, v = teil.vor ??= p.clone(), d = F.sprung ? 0 : v.distanceTo(p); v.copy(p); return d; },
		frei() { for (const t of Object.values(T)) t.dispose(); for (const m of Object.values(M)) m.dispose(); schwarz?.dispose(); },
	};
	return teil;
}
