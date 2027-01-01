// Farben und Dichten der Luft aus dem Kopf eines Bildes: Tageszeit, Wetter, Welt, Finsternis, Stimmung des Gebiets. Reine Rechnung ohne three, damit man Spruenge messen kann.
const { sin, cos, exp, min, max, abs, PI } = Math;
export const klemm = (x, a = 0, b = 1) => min(b, max(a, x));
export const stufe = (a, b, x) => { const t = klemm((x - a) / (b - a)); return t * t * (3 - 2 * t); };
export const misch = (a, b, t) => a.map((v, i) => v + (b[i] - v) * t);
const mal = (a, b) => a.map((v, i) => v * (typeof b === 'number' ? b : b[i])), eins = v => { const l = Math.hypot(...v) || 1; return v.map(x => x / l); };
const helle = c => c[0] * .2126 + c[1] * .7152 + c[2] * .0722;

// Weg von Sonne und Mond. Tags wie Game::sunDir, aber ohne die untere Grenze: hier geht sie wirklich unter, nachts laeuft sie unter dem Horizont zurueck, der Mond steigt herauf
export function sonnenweg(h) {
	const tag = h > 5.4 && h < 20.2, a = (tag ? (h - 5.4) / 14.8 : ((h + 24 - 20.2) % 24) / 9.2) * PI, c = cos(a) * .95, s = sin(a), oben = -s * .55 - .32, unten = -.32 + s * .5;
	return tag ? { sonne: eins([c, oben, s * .92]), mond: eins([-c, unten, -s * .75]) } : { sonne: eins([-c, unten, -s * .75]), mond: eins([c, oben, s * .75]) };
}

// Stationen nach Hoehe der Sonne (z der Richtung): Zenit, Saum, Glut zur Sonne hin, Band darueber, Gegenseite, Hof, Wolken im Licht, Halbton, Schatten, erste Ferne, Berge im Schatten und im Licht, Abendroete, Sterne
const F = ['zenit', 'saum', 'glut', 'band', 'gegen', 'hof', 'hell', 'mitte', 'dunkel', 'blau', 'berg', 'berglicht'];
const reihe = (z, rot, sterne, ...f) => ({ z, rot, sterne, ...Object.fromEntries(F.map((n, i) => [n, f[i]])) });
const TAL = [
	reihe(-.60, 0, 1, [.0090, .0165, .054], [.030, .055, .120], [.034, .056, .120], [.020, .035, .085], [.030, .050, .110], [0, 0, 0], [.150, .190, .320], [.060, .082, .155], [.021, .031, .070], [.016, .028, .070], [.010, .016, .038], [.050, .070, .130]),
	reihe(-.22, .30, 1, [.0115, .021, .070], [.042, .070, .150], [.150, .095, .160], [.050, .055, .130], [.034, .054, .118], [.02, .008, .008], [.140, .165, .290], [.062, .078, .155], [.026, .034, .080], [.020, .033, .085], [.013, .020, .048], [.055, .070, .135]),
	reihe(-.085, 1, .55, [.026, .047, .150], [.105, .140, .285], [.98, .33, .125], [.40, .185, .25], [.095, .105, .24], [.26, .08, .03], [.66, .26, .23], [.200, .140, .245], [.055, .058, .135], [.058, .076, .18], [.032, .036, .088], [.30, .16, .19]),
	reihe(0, 1, .06, [.080, .125, .330], [.40, .41, .56], [1.85, .66, .19], [1.05, .47, .39], [.50, .35, .52], [.95, .36, .12], [1.75, .74, .33], [.74, .40, .45], [.215, .190, .36], [.23, .25, .46], [.105, .095, .205], [1.05, .46, .27]),
	reihe(.10, .92, 0, [.112, .205, .475], [.64, .63, .70], [1.62, .82, .36], [1.04, .63, .49], [.66, .54, .68], [.90, .47, .20], [1.55, .95, .57], [.88, .63, .61], [.340, .325, .52], [.33, .38, .60], [.165, .165, .305], [1.10, .66, .41]),
	reihe(.28, .34, 0, [.095, .240, .555], [.63, .755, .84], [1.05, .86, .64], [.82, .78, .75], [.58, .67, .82], [.66, .48, .28], [1.26, 1.11, .90], [.85, .84, .89], [.445, .505, .69], [.315, .455, .71], [.160, .215, .355], [.80, .70, .56]),
	reihe(.60, 0, 0, [.068, .208, .545], [.555, .740, .87], [.80, .82, .82], [.70, .76, .82], [.555, .740, .87], [.52, .43, .30], [1.17, 1.13, 1.04], [.82, .88, .97], [.455, .550, .75], [.290, .455, .73], [.150, .220, .375], [.66, .65, .62]),
	reihe(.95, 0, 0, [.056, .190, .525], [.535, .730, .88], [.76, .80, .83], [.66, .74, .82], [.535, .730, .88], [.48, .42, .31], [1.18, 1.15, 1.07], [.83, .90, 1.0], [.465, .565, .77], [.280, .450, .74], [.145, .220, .385], [.66, .66, .64])];
const OBEN = [ // Elysara: tieferes Blau, rosiger Rand
	reihe(-.60, 0, 1, [.0075, .0095, .045], [.070, .075, .190], [.072, .072, .180], [.040, .038, .115], [.070, .070, .180], [0, 0, 0], [.200, .220, .400], [.090, .095, .215], [.036, .038, .105], [.040, .046, .125], [.022, .024, .066], [.085, .095, .20]),
	reihe(-.22, .35, 1, [.0100, .0125, .058], [.082, .080, .210], [.260, .130, .240], [.100, .066, .190], [.074, .070, .190], [.03, .010, .012], [.215, .200, .400], [.105, .098, .230], [.040, .040, .115], [.050, .052, .145], [.026, .027, .076], [.110, .100, .22]),
	reihe(-.085, 1, .8, [.022, .028, .125], [.170, .150, .360], [1.15, .44, .28], [.52, .25, .40], [.190, .140, .340], [.30, .10, .06], [.90, .40, .38], [.310, .200, .360], [.092, .078, .200], [.110, .098, .250], [.052, .046, .125], [.44, .24, .30]),
	reihe(0, 1, .42, [.052, .070, .285], [.46, .40, .64], [1.95, .80, .36], [1.12, .55, .56], [.58, .40, .64], [1.0, .42, .18], [1.85, .90, .52], [.84, .50, .62], [.260, .225, .46], [.30, .27, .54], [.130, .110, .260], [1.10, .56, .42]),
	reihe(.12, .85, .32, [.045, .100, .360], [.52, .54, .76], [1.60, .90, .50], [1.02, .68, .64], [.68, .54, .74], [.95, .52, .26], [1.60, 1.06, .74], [.92, .72, .78], [.360, .350, .63], [.36, .40, .70], [.180, .180, .370], [1.08, .72, .54]),
	reihe(.35, .22, .30, [.021, .080, .325], [.36, .53, .83], [1.02, .88, .74], [.72, .74, .84], [.60, .62, .82], [.70, .52, .32], [1.34, 1.22, 1.05], [.88, .88, 1.0], [.430, .490, .78], [.27, .39, .73], [.150, .195, .39], [.86, .77, .69]),
	reihe(.95, 0, .30, [.016, .068, .305], [.33, .51, .84], [.74, .76, .84], [.56, .66, .84], [.42, .55, .84], [.60, .49, .34], [1.30, 1.25, 1.16], [.88, .93, 1.05], [.450, .540, .83], [.24, .37, .73], [.140, .195, .40], [.78, .76, .74])];
function station(tafel, z) { let i = 0; while (i < tafel.length - 2 && z > tafel[i + 1].z) i++; const a = tafel[i], b = tafel[i + 1], t = stufe(0, 1, klemm((z - a.z) / (b.z - a.z))) * .5 + klemm((z - a.z) / (b.z - a.z)) * .5, o = { rot: a.rot + (b.rot - a.rot) * t, sterne: a.sterne + (b.sterne - a.sterne) * t }; for (const n of F) o[n] = misch(a[n], b[n], t); return o; }

// K: Zahlen aus dem Kopf (hour, night, over, heaven, abyss, veil, dusk, dark, rain, wet, wind, under, eye[3], tone..., haze, mist, mistTop, mistC, stars). Ergebnis sind die Uniforms der Bausteine himmel und nebel
// Streulicht von oben und unten, Dunst tief und nah, Schwaden: Umbrael und die Orte hinter den Portalen (dieselben Kaesten wie in Region.cpp). Oben und unten auch in LightRig.cpp
const TIEF = [[[.048, .056, .132], [.066, .026, .058], [.016, .017, .050], [.036, .050, .118], [.130, .020, .050]], [[.046, .098, .134], [.026, .054, .064], [.008, .030, .050], [.022, .070, .094], [.020, .100, .120]], [[.112, .092, .068], [.058, .044, .030], [.026, .021, .016], [.070, .054, .036], [.110, .070, .032]], [[.092, .092, .104], [.050, .047, .045], [.007, .007, .010], [.015, .015, .019], [.020, .019, .018]],
	[[.108, .098, .086], [.062, .050, .036], [.026, .023, .021], [.046, .038, .029], [.105, .074, .040]]]; // letzte Zeile: Tintenarchiv, staubiges Papierlicht
const tiefVon = e => TIEF[!e ? 0 : e[2] < -900 ? 3 : e[2] > -60 ? 0 : e[1] > 450 && e[1] < 1100 ? 4 : e[0] > 425 ? 1 : e[0] < -128 ? 2 : 0];
export function luft(K) {
	const tief = tiefVon(K.eye);
	const { sonne, mond } = sonnenweg(K.hour), oben = klemm(K.heaven), sturm = stufe(640, 700, K.eye?.[2] ?? 30), unten = klemm(K.abyss), over = klemm(K.over), F0 = klemm(max(K.dusk, K.dark)), ton = n => K[n] ?? [1, 1, 1];
	const t = station(TAL, sonne[2]), o = station(OBEN, sonne[2]), p = { rot: t.rot + (o.rot - t.rot) * oben, sterne: t.sterne + (o.sterne - t.sterne) * oben }; for (const n of F) p[n] = misch(t[n], o[n], oben);
	if (over > 0) { // Bedeckt: alles wird grau und ruhig, das Licht kommt von ueberall
		const g = helle(p.saum) * .92 + helle(p.zenit) * .15, zu = (n, c, k) => { p[n] = misch(p[n], mal(c, g), over * k); };
		zu('zenit', [.60, .70, .82], .92); zu('saum', [.86, .93, 1.0], .88); zu('glut', [.98, .94, .94], .92); zu('band', [.84, .88, .95], .92); zu('gegen', [.80, .87, .95], .92); zu('hell', [.98, 1.02, 1.07], .82); zu('mitte', [.66, .73, .82], .85); zu('dunkel', [.36, .42, .51], .85); zu('blau', [.62, .72, .85], .8); zu('berg', [.26, .32, .41], .8); zu('berglicht', [.60, .66, .74], .85);
		p.hof = mal(p.hof, 1 - over * .96); p.rot *= 1 - over * .82; p.sterne *= 1 - over * .97; }
	if (F0 > 0) { // Finsternis: Nacht am Mittag, rundum glimmt ein Abendrot ohne Seite
		const k = stufe(.12, 1, F0), zu = (n, c) => { p[n] = misch(p[n], c, k); };
		zu('zenit', [.0095, .0130, .043]); zu('saum', [.60, .275, .165]); zu('glut', [.60, .275, .165]); zu('band', [.175, .098, .165]); zu('gegen', [.40, .19, .16]); zu('hof', [0, 0, 0]); zu('hell', [.165, .150, .240]); zu('mitte', [.082, .078, .145]); zu('dunkel', [.030, .031, .068]); zu('blau', [.045, .046, .105]); zu('berg', [.020, .020, .045]); zu('berglicht', [.10, .075, .105]);
		p.sterne = max(p.sterne, stufe(.55, 1, F0) * .75); p.rot *= 1 - k * .65; }
	const tz = ton('toneZenith'), th = ton('toneHorizon'), ts = ton('toneSun'), tb = ton('toneGround'), sm = mal(misch(th, ts, .5), 1);
	// tz ist ein Verhaeltnis zum klaren Blau. Was schon grau ist (Wolkenschatten, Bergschatten, bedeckter Zenit), wuerde damit rosa: dort gilt der Farbstich des Horizonts, nur die Helligkeit kommt von tz
	const grau = q => { const f = misch(th, [1, 1, 1].map(() => helle(th)), .55 * p.rot); return mal(f, helle(q) / max(helle(f), 1e-3)); }, schatten = grau(misch(tz, th, .5));
	// Abends ist der Himmel selbst schon warm: ein warmer Farbstich darauf ergaebe eine einzige satte Farbe. Er wirkt dann nur noch schwach auf die Buntheit, die Helligkeit bleibt; zur Sonne hin mehr, gegenueber weniger, so trennen sich Glut und Gegenseite
	const warm = max(klemm(p.rot * (1 - over * .35) * 1.15), .75 * stufe(-.10, -.30, sonne[2])), zahm = t => { const h = helle(t), z = h > 1.3 ? (1.3 + (h - 1.3) * .22) / h : 1; return z < 1 ? mal(t, z) : t; }; // nachts sind die Verhaeltnisse gross: gedaempft, sonst strahlt der Himmel ueber der Glut heller als am Abend
	const zart = (t, k) => { const h = max(helle(t), 1e-4), e = 1 - k * warm * stufe(.02, .22, t[0] / h - t[2] / h); return t.map(v => max(v, 1e-4)).map(v => h * (v / h) ** e); };
	const thG = zart(zahm(th), .72), thS = zart(zahm(th), .52), smZ = zart(zahm(sm), .66), tzZ = zart(zahm(tz), .55);
	p.zenit = mal(p.zenit, misch(tzZ, grau(tzZ), over * .92)); p.band = mal(p.band, zart(zahm(sm), .60)); p.saum = mal(p.saum, thS); for (const n of ['gegen', 'blau']) p[n] = mal(p[n], thG); for (const n of ['hell', 'berglicht']) p[n] = mal(p[n], smZ); p.glut = mal(p.glut, zart(zahm(sm), .40)); p.hof = mal(p.hof, zart(ts, .4)); p.mitte = mal(p.mitte, zart(zahm(misch(th, ts, .35)), .72)); const tief2 = zart(zahm(schatten), .62); p.dunkel = mal(p.dunkel, tief2); p.berg = mal(p.berg, tief2);
	const wolkenmeer = misch(mal(p.mitte, .92), p.saum, .35), boden = mal(misch(misch(p.saum, [.30, .34, .33].map(x => x * helle(p.saum) * 1.6), .45), wolkenmeer, oben), tb);
	// Licht im Land: Sonne bis sie weg ist, dann der Mond. Beide sind dunkel, wenn die Richtung wechselt, nichts springt
	const sz = sonne[2], tagda = stufe(-.012, .085, sz), nachtda = stufe(.0, .20, mond[2]), tags = sz > 0 && tagda > 0, tiefstand = stufe(.46, .07, sz), glueh = stufe(.20, .0, sz);
	const mittag = misch([2.25, 1.86, 1.36], [1.92, 1.62, 1.24], oben), abend = misch([2.55, 1.42, .66], [2.35, 1.34, .74], oben), rest = misch([2.15, .74, .30], [2.05, .76, .40], oben), mondC = misch([.150, .235, .430], [.23, .30, .55], oben), frei = (1 - over * .86) * (1 - unten);
	let lichtC = tags ? mal(misch(misch(mittag, abend, tiefstand), rest, glueh), tagda) : mal(mondC, nachtda * (.55 + .45 * stufe(.05, .5, mond[2]))); lichtC = mal(mal(misch(lichtC, [.105, .110, .205], F0 * stufe(.3, 1, F0)), ts), frei);
	const roh = tags ? sonne : mond, licht = eins([roh[0], roh[1], max(roh[2], .085)]), nachtW = max(1 - stufe(0, .17, sz), .8 * F0), nachts = stufe(.02, -.24, sz);
	// Streulicht aus demselben Himmel: oben Zenit und Saum, unten was der Boden zurueckwirft
	const saumM = misch(misch(p.saum, p.glut, .13 * p.rot), p.gegen, .30 * p.rot), umOben = misch(mal(p.zenit, .60 + .12 * oben), [0, 0, 0], 0).map((v, i) => ((v + saumM[i] * .32) * (1 - .30 * over) + [.019, .028, .054][i] * nachts) * (1 - unten) + tief[0][i] * unten);
	const wurf = lichtC.map((v, i) => v * max(licht[2], 0) * .28 + umOben[i] * .45), umUnten = wurf.map((v, i) => max(v * misch([.25, .245, .23], [.46, .45, .47], oben)[i] * tb[i], umOben[i] * .55 * nachts) * (1 - unten) + tief[1][i] * unten);
	const mondda = stufe(-.02, .10, mond[2]) * (1 - over * .9), nacht = klemm(K.night), haze = K.haze ?? 1;
	const tiefe = max(0, 1 - unten), decke = klemm(K.veil), dichte = (.00086 + .00190 * over) * (1 - oben) + .00030 * oben;
	// Das alte Tal bekommt vom Kern keinen Bodennebel: morgens und nach dem Regen steht er dort von selbst in den Mulden. Ausserhalb rechnet das Gebiet
	const nah = (1 - stufe(230, 330, Math.hypot(K.eye?.[0] ?? 0, K.eye?.[1] ?? 0))) * stufe(-40, 0, K.eye?.[2] ?? 30) * (1 - stufe(150, 230, K.eye?.[2] ?? 30)), h = K.hour, frueh = stufe(3.2, 5.6, h) * (1 - stufe(7.2, 9.4, h)), spaet = stufe(21.2, 23, h) + (1 - stufe(3.2, 5.6, h)), talnebel = nah * klemm(.62 * frueh + .24 * spaet + .30 * stufe(.2, .8, K.wet ?? 0) * (1 - stufe(.1, .5, K.rain ?? 0))), geb = klemm(K.mist ?? 0, 0, 2);
	const mist = max(geb, talnebel), mistTop = geb >= talnebel ? K.mistTop ?? 8 : 21.5 + ((K.mistTop ?? 21.5) - 21.5) * klemm(geb / max(talnebel, .001));
	// Nebel nimmt die Farbe des Himmels an: im Schatten kuehl, die Sonne darin kommt erst mit den Lichtstrahlen (strahlen.glsl) dazu
	const mr = K.mistC && K.mistC[0] + K.mistC[1] + K.mistC[2] > .01 ? K.mistC : [.8, .84, .88], hs = max(helle(p.saum), .011), kuehl = mal(umOben, hs / max(helle(umOben), 1e-4)), mistC = mr.map((v, i) => max(v * hs * .52 + (p.saum[i] * .22 + kuehl[i] * .34) * v / [.8, .84, .88][i], .008) * 1.06);
	return {
		...p, tief, sonne, mond, licht, lichtC, umOben, umUnten, nachtW, oben, unten, over, finster: F0, boden, nacht,
		art: [p.rot, .44 + .03 * p.rot - .02 * oben + .12 * over - .15 * stufe(.3, 1, F0), F0, 1],
		schein: [(1 - over * .985) * stufe(-.06, -.005, sonne[2]) * tiefe, .0195 + (.0428 - .0195) * stufe(0, .22, F0), (1 - oben * .15) * tiefe, K.eye?.[2] ?? 30],
		mondschein: [...mond, mondda * tiefe * (1 - F0)],
		sterne: p.sterne * (K.stars ?? 1) * tiefe, polar: klemm(K.aurora ?? oben) * stufe(.05, -.16, sonne[2]) * (1 - over) * tiefe,
		dunst: [dichte * haze, .0068 * (1 - oben) + .021 * oben, 26 * (1 - oben) + 252 * oben + 566 * sturm, (.00018 + .00028 * over) * haze],
		nebelkreis: geb >= talnebel ? 0 : 300, bodennebel: [mist * tiefe, mistTop, 0, 5 + .10 * abs(mistTop - 26)], mistC, blau: p.blau,
		nwelt: [decke, oben, unten, (K.under ?? 0) > .5 ? 1 : 0], deckenC: misch([1.02, .98, .95], [.09, .11, .19], nacht).map((v, i) => v * (.6 + .4 * th[i])),
		strahlen: [(tags ? (.42 + .58 * stufe(.58, .14, sz)) * tagda : .40 * nachtda) * (1 - .92 * over) * tiefe * (1 - F0), 190, .0032 * min(haze, 3) + .0035 * stufe(.2, .9, K.wet ?? 0), .017],
		federn: klemm(.48 + .10 * oben - over * .55) * tiefe,
		wolkenschatten: .62 * (1 - over) * (1 - oben) * tiefe * stufe(.04, .22, sonne[2]) * (1 - F0),
		bogen: klemm(stufe(.12, .6, K.wet ?? 0) * (1 - stufe(.25, .75, K.rain ?? 0)) * stufe(.02, .12, sonne[2]) * stufe(.72, .50, sonne[2]) * (1 - stufe(.55, .95, over)) * (1 - oben) * tiefe * (K.bow ?? 1)),
		regenfern: klemm((K.rain ?? 0) * .8 + stufe(.35, .8, over) * .35) * max(1 - oben, sturm) * tiefe,
		wolkenform: { basis: 1080 - 420 * over + (-760 - 1080 + 420 * over) * oben * (1 - sturm) + 720 * sturm, /* im Sturmreich haengt die Decke wieder ueber einem */ nah: 4300 * oben, turm: klemm(.92 - .55 * over + .1 * oben), dichte: .95 + .55 * over, deckNah: .34 + .64 * stufe(0, .8, over), deckFern: .60 + .36 * stufe(0, .8, over) - .06 * oben, ab: 4600, voll: 10500 },
		wolkenmeer: [-8 + 250 * stufe(.45, .55, oben) + 566 * sturm, tiefe * (1 - .9 * stufe(0, .5, .5 - abs(oben - .5)))],
		helle: helle(p.saum),
	};
}
