// Schatten von Sonne und Mond in vier Feldern, dazu Wuerfelschatten fuer bis zu vier Lampen. Abfrage: glsl/schatten.glsl.
//
// Zwei Tiefenbilder. RUHEND traegt alles, was sich nicht bewegt, und entsteht nur neu, wenn die Sonne ein Stueck gewandert ist, die Kamera weiterzieht oder etwas gebaut wurde: hoechstens ein Feld je Bild,
// grosse Felder scheibenweise. ARBEIT ist die Kopie davon, auf die je Bild alles Bewegte kommt; nur sie wird gelesen. Zurueckgeholt werden bloss die Kacheln, auf denen im Bild davor etwas Bewegtes lag.
// Zwischen zwei ruhenden Bildern wandert der Schatten trotzdem stetig: die Abfrage rechnet den Weg der Sonne seit dem Zeichnen ein (uSchV).
//
// Wer Schatten wirft, liefert den Schritt schatten(P). P sagt alles Noetige:
//   P.ruhend   true: alles Unbewegte des Feldes, in Ruhelage ohne Wind | false: Koerper, Teile, Figuren, Gras (nur wenn P.gras), nahe Kronen im Wind
//   P.ohne     Stoffnummern, die in diesem Durchgang keinen Schatten werfen (Glas, Wasser, Rauch; bei Lampen auch alles, worin das Licht selbst steckt)
//   P.kaskade  0..3 Sonne (halbe Breite 34, 75, 180, 420 m), 4 Lampe      P.stufe  empfohlene Netzstufe: haengt am Feld und nie an der Kamera, damit das ruhende Bild gleich bleibt
//   P.kamera   Kamera des Feldes      P.texel  Meter je Bildpunkt
//   P.sicht(mitte, radius), P.sicht.xyz(x, y, z, radius)   liegt die Kugel im Lichtkasten? Auch Werfer hinter der Kamera zaehlen. Fuer JEDEN bewegten Werfer rufen: daraus weiss der Schatten, welche Kacheln er zurueckholen muss
//   P.quader(min, max)                                     dasselbe fuer Kaesten, bei Kacheln und Haeusern genauer
// Durchscheinendes nimmt schattenLoch() aus glsl/werfer.glsl. Farbe schreiben ist unnoetig, es gibt nur Tiefe.
// Aendert sich Unbewegtes (Kachel geladen, Anbau, gefaellter Baum): B.teile.schatten.neu(mitte, radius), ohne Angaben alles.

const HALB = [34, 75, 180, 420], VORAUS = [.36, .38, .36, .34]; // halbe Breite; Mitte so viel davon vor dem Auge
const SCHRITT = [.0026, .0035, .0052, .0087];                   // so weit (rad) darf sich die Sonne vom ruhenden Bild entfernen
const TAKT = [1, 1, 2, 5], SCHEIBEN = [1, 1, 2, 4];             // Bewegtes alle so viele Bilder; ruhendes Bild auf so viele Bilder verteilt
const STRECK = [.6, .6, .8, 1];                                 // so viel Hoehe fasst ein Feld mindestens (Anteil der halben Breite); steht die Sonne tief, reicht es dafuer der Sonne nach weiter
const OBEN = 1500, KACHEL = 256, MASCHE = 16;                   // Werfer bis so viele Meter zur Sonne hin; Kacheln und Uebersicht in Texeln
const OHNE = new Set([13, 15, 23, 25, 100]), OHNE_LAMPE = new Set([...OHNE, 14, 17, 22, 28]);         // Papier, Gras, Glut und Kristall lassen Lampenlicht durch
const LAMPEN = { voll: 4, hoch: 3, mittel: 2, leicht: 0 }, PROBEN = { voll: 16, hoch: 12, mittel: 8, leicht: 4 }; // Proben immer durch vier teilbar, siehe Lochmuster
const RICHTUNG = [[1, 0, 0], [-1, 0, 0], [0, 1, 0], [0, -1, 0], [0, 0, 1], [0, 0, -1]], QUER = [[0, 1, 0], [0, 1, 0], [1, 0, 0], [1, 0, 0], [1, 0, 0], [1, 0, 0]], HOCH = [[0, 0, 1], [0, 0, 1], [0, 0, 1], [0, 0, 1], [0, 1, 0], [0, 1, 0]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const glatt = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
const kreuz = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
// Lichtraum eines Feldes. Zeilen r und u: Welt -> Platz im Raster (Meter), d: Meter zur Sonne hin. Das Raster liegt fest auf dem Boden, nicht quer zur Sonne: wandert sie, bleibt dort jeder Texel an seinem Ort.
// Beim Neuzeichnen rueckt darum nur der Schatten selbst weiter; was tief steht und scharf wirft (Gras, Steine, Zaeune), springt nicht. Hohe Werfer treffen neue Texel, ihr Halbschatten ist breiter als das.
// j und w: der Sonne nach gestreckt um 2 hoch j/3 in Richtung w, beides nur in groben Stufen. Schraeg (eins zu zwei) zu den Himmelsrichtungen, gespiegelt wie die Kamera, weil der Kern linkshaendig rechnet
// R und U: Spalten der Umkehrung, also Welt je Rastermeter. K: macht aus einem Kreis quer zur Sonne die Ellipse im Raster (Wurzel aus r, u mal r, u), lang: ihre groesste Laenge
function raster(d, j, w) {
	const c = 2 / Math.sqrt(5), s = c / 2, e = 1 - 2 ** (-j / 3), x0 = Math.cos(w), y0 = Math.sin(w), hoch = Math.max(.05, d[2]), zeile = (x, y) => { const q = e * (x * x0 + y * y0); x -= q * x0; y -= q * y0; return [x, y, -(x * d[0] + y * d[1]) / hoch]; };
	const r = zeile(c, s), u = zeile(s, -c), n = dot(r, kreuz(u, d)), a = dot(r, r), b = dot(r, u), g = dot(u, u), q = Math.sqrt(a * g - b * b), t = Math.sqrt(a + g + 2 * q);
	return { d, r, u, R: kreuz(u, d).map(x => x / n), U: kreuz(d, r).map(x => x / n), lr: Math.sqrt(a), lu: Math.sqrt(g), K: [(a + q) / t, b / t, (g + q) / t], lang: Math.sqrt((a + g) / 2 + Math.hypot((a - g) / 2, b)) };
}

export default function schatten(B) {
	const { THREE, renderer } = B, gl = renderer.getContext(), st = renderer.state, E = Math.max(2, Math.min(gl.getParameter(gl.MAX_TEXTURE_SIZE) / 4, Math.round((B.guete?.schatten ?? 4096) / 2 / KACHEL) * KACHEL) / KACHEL | 0) * KACHEL, W = 4 * E, H = 2 * E, WB = W / MASCHE, HB = H / MASCHE; // E: Kante einer Seite, das nahe Feld nimmt zwei mal zwei
	const seite = [[0, 0], [2 * E, 0], [3 * E, 0], [2 * E, E], [3 * E, E]], breite = k => k ? E : 2 * E; // Ecken der Seiten: Feld 0 doppelt so gross, dann vier gleiche; im Arbeitsbild gehoert die letzte den Lampen, im ruhenden wechselt sie
	const LZ = LAMPEN[B.guete?.stufe] ?? 4, LF = Math.floor(E / (LZ > 2 ? 6 : 4) / 16) * 16, plaetze = Array.from({ length: LZ }, (_, i) => ({ i, x: 3 * E + (LZ > 2 ? i % 2 * 3 * LF : 0), y: E + (LZ > 2 ? i >> 1 : i) * 2 * LF, dx: i * 3 * LF, dy: H, an: false, p: [0, 0, 0], r: 1, w: 0, ziel: 0, ruht: false, wandert: 0, auf: 63 })); // Lampen: Kante eines Bildes; Platz im Arbeitsbild, Vorrat unter dem ruhenden Bild
	const U = {
		uSchatten: { value: null }, uSchBild: { value: null }, uSchFein: { value: null }, uSchQ: { value: new THREE.Vector3(2, 0, 0) }, uSchM: { value: HALB.map(() => new THREE.Matrix4()) }, uSchN: { value: HALB.map(() => new THREE.Matrix3()) }, uSchK: { value: HALB.map(() => new THREE.Vector4()) }, uSchF: { value: HALB.map(() => new THREE.Vector4()) }, uSchT: { value: HALB.map(() => new THREE.Vector4()) }, uSchV: { value: HALB.map(() => new THREE.Vector4()) },
		uSchS: { value: new THREE.Vector4(1, .014, PROBEN[B.guete?.stufe] ?? 12, 1) }, uSchU: { value: new THREE.Vector3() }, uSchLaub: { value: new THREE.Vector3(1.12, 1.18, .42) }, uSchTuch: { value: new THREE.Vector3(1.25, 1.02, .66) },
		uSchL: { value: [0, 1, 2, 3].map(() => new THREE.Vector4()) }, uSchLP: { value: [0, 1, 2, 3].map(() => new THREE.Vector4()) },
	};
	for (const n in U) if (B.u[n]) Object.assign(U, { [n]: Object.assign(B.u[n], U[n]) }); else B.u[n] = U[n];
	const nk = k => breite(k) / KACHEL, felder = HALB.map((halb, k) => ({ k, halb, texel: 2 * halb / breite(k), leer: true, faul: true, platz: k, d: [0, 0, 1], alt: new Uint8Array(nk(k) ** 2), neu: new Uint8Array(nk(k) ** 2), voll: false, warte: 0 }));
	let ruhend, arbeit, roh, uebersicht, zwischen, fein, frei = 4, arbeitstueck = null, bildNr = 0, fuss = 0, zahl = { aufrufe: 0, ruhend: 0, bewegt: 0, kacheln: 0, neu: -1 }, sonneAlt = null;
	const kamera = new THREE.OrthographicCamera(-1, 1, 1, -1, 0, 1), kamera90 = new THREE.PerspectiveCamera(90, 1, .03, 10); for (const c of [kamera, kamera90]) { c.matrixAutoUpdate = c.matrixWorldAutoUpdate = false; }

	// ---- Tiefenbilder
	function tiefenbild(w, h, vergleich) {
		const t = gl.createTexture(), f = gl.createFramebuffer(); st.bindTexture(gl.TEXTURE_2D, t); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.DEPTH_COMPONENT24, w, h); const fi = vergleich ? gl.LINEAR : gl.NEAREST;
		for (const [n, v] of [[gl.TEXTURE_MIN_FILTER, fi], [gl.TEXTURE_MAG_FILTER, fi], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, n, v);
		if (vergleich) { gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL); }
		st.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, t, 0); gl.drawBuffers([gl.NONE]); gl.readBuffer(gl.NONE);
		const ziel = new THREE.WebGLRenderTarget(w, h, { depthBuffer: false }); renderer.setRenderTargetFramebuffer(ziel, f); ziel.scissorTest = true; return { t, f, ziel, tex: new THREE.ExternalTexture(t) };
	}
	const binde = (bild, x, y, w, h, sx = x, sy = y, sw = w, sh = h) => { bild.ziel.viewport.set(x, y, w, h); bild.ziel.scissor.set(sx, sy, sw, sh); renderer.setRenderTarget(bild.ziel); };

	// ---- Rechtecke in einem Aufruf: je Rechteck Ziel (x, y, b, h) und vier freie Werte
	const MAX = 1024, rA = new THREE.InstancedBufferAttribute(new Float32Array(MAX * 4), 4).setUsage(THREE.DynamicDrawUsage), rB = new THREE.InstancedBufferAttribute(new Float32Array(MAX * 4), 4).setUsage(THREE.DynamicDrawUsage);
	const rGeo = new THREE.InstancedBufferGeometry(); rGeo.setAttribute('position', new THREE.BufferAttribute(new Float32Array([0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0]), 3)); rGeo.setIndex([0, 1, 2, 2, 1, 3]); rGeo.setAttribute('rA', rA); rGeo.setAttribute('rB', rB);
	const rNetz = new THREE.Mesh(rGeo), rSzene = new THREE.Scene(), rKamera = new THREE.Camera(); rNetz.frustumCulled = false; rSzene.add(rNetz); rSzene.matrixWorldAutoUpdate = false;
	const programm = (name, farbe, uniforms, mehr = {}) => new THREE.RawShaderMaterial({ name, glslVersion: THREE.GLSL3, side: THREE.DoubleSide, depthTest: false, depthWrite: false, ...mehr, uniforms: { uZiel: { value: new THREE.Vector2(1, 1) }, ...uniforms },
		vertexShader: 'in vec3 position; in vec4 rA, rB; uniform vec2 uZiel; flat out vec4 vA, vB; void main() { vA = rA; vB = rB; gl_Position = vec4((rA.xy + position.xy * rA.zw) / uZiel * 2. - 1., 0., 1.); }',
		fragmentShader: 'precision highp float; precision highp int; precision highp sampler2D; flat in vec4 vA, vB;\n' + farbe });
	const liste = []; // Zahlen zu acht: Ziel und freie Werte
	function flaechen(stoff, ziel, w, h) {
		const n = Math.min(MAX, liste.length); if (!n) return; for (let i = 0; i < n; i++) { const q = liste[i]; for (let j = 0; j < 4; j++) { rA.array[i * 4 + j] = q[j]; rB.array[i * 4 + j] = q[4 + j] ?? 0; } } liste.length = 0;
		for (const a of [rA, rB]) { a.clearUpdateRanges(); a.addUpdateRange(0, n * 4); a.needsUpdate = true; } rGeo.instanceCount = n; stoff.uniforms.uZiel.value.set(w, h); rNetz.material = stoff; ziel(); renderer.render(rSzene, rKamera); zahl.aufrufe++;
	}
	const mKopie = programm('schatten-kopie', 'uniform sampler2D tT; void main() { gl_FragDepth = texelFetch(tT, ivec2(gl_FragCoord.xy + vB.xy), 0).r; }', { tT: { value: null } }, { depthTest: true, depthWrite: true, depthFunc: THREE.AlwaysDepth, colorWrite: false });
	// 256 Tiefen zu vier Werten. Hoehe der getroffenen Flaeche ueber der Feldmitte aus Tiefe und beiden Achsen. Eine Masche mit genau einem offenen Punkt ist Laub oder Tuch
	const mKlein = programm('schatten-uebersicht', `uniform sampler2D tT; uniform vec4 uA[4], uB[4]; out vec4 o; // uA: obere Grenze, Spanne, Welthoehe je z, je y; uB: Ecke der Seite, Meter je Texel, halbe Breite; vB: Feld, Welthoehe je x
void main() { int k = int(vB.x + .5); vec4 A = uA[k], C = uB[k]; ivec2 b = ivec2(gl_FragCoord.xy) * 16; float hi = -1e4, lo = 1e4, laub = 0., m[16];
	for (int s = 0; s < 16; s++) { ivec2 S = b + ivec2(s & 3, s >> 2) * 4; float a = -1e4;
		for (int q = 0; q < 4; q++) { ivec2 Q = S + ivec2(q & 1, q >> 1) * 2; vec4 z = A.x - A.y * vec4(texelFetch(tT, Q, 0).r, texelFetch(tT, Q + ivec2(1, 0), 0).r, texelFetch(tT, Q + ivec2(0, 1), 0).r, texelFetch(tT, Q + ivec2(1, 1), 0).r);
			vec2 p = (vec2(Q) - C.xy + .5) * C.z - C.w; vec4 h = z * A.z + vec4(p.y, p.y, p.y + C.z, p.y + C.z) * A.w + vec4(p.x, p.x + C.z, p.x, p.x + C.z) * vB.y; vec2 x2 = max(h.xy, h.zw), n2 = min(h.xy, h.zw); a = max(a, max(x2.x, x2.y)); lo = min(lo, min(n2.x, n2.y));
			float M = max(max(z.x, z.y), max(z.z, z.w)); vec4 r = vec4(min(min(z.y, z.z), z.w), min(min(z.x, z.z), z.w), min(min(z.x, z.y), z.w), min(min(z.x, z.y), z.z)), off = step(z + .12, r) * step(M - r, vec4(.6)); laub += off.x + off.y - off.z - off.w; }
		m[s] = a; hi = max(hi, a); }
	float mitte = (hi + lo) * .5, sum = 0., n = 0.; for (int s = 0; s < 16; s++) if (m[s] >= mitte) { sum += m[s]; n += 1.; } o = vec4(max(hi, -900.), max(lo, -900.), max(sum / max(n, 1.), -900.), laub / 64.); }`, { tT: { value: null }, uA: { value: HALB.map(() => new THREE.Vector4()) }, uB: { value: HALB.map(() => new THREE.Vector4()) } });
	// Vier mal vier Tiefen zu einem Wert: Hoehe der oberen Lage mal ihr Anteil, Anteil. Darin sucht die Abfrage den Werfer, der wirklich ueber dem Punkt steht (nur voll und hoch)
	const mFein = programm('schatten-fein', `uniform sampler2D tT; uniform vec4 uA[4], uB[4]; out vec4 o; void main() { int k = int(vB.x + .5); vec4 A = uA[k], C = uB[k], h[4]; ivec2 b = ivec2(gl_FragCoord.xy) * 4; float hi = -1e4, lo = 1e4;
	for (int q = 0; q < 4; q++) { ivec2 Q = b + ivec2(q & 1, q >> 1) * 2; vec2 p = (vec2(Q) - C.xy + .5) * C.z - C.w; h[q] = (A.x - A.y * vec4(texelFetch(tT, Q, 0).r, texelFetch(tT, Q + ivec2(1, 0), 0).r, texelFetch(tT, Q + ivec2(0, 1), 0).r, texelFetch(tT, Q + ivec2(1, 1), 0).r)) * A.z + vec4(p.y, p.y, p.y + C.z, p.y + C.z) * A.w + vec4(p.x, p.x + C.z, p.x, p.x + C.z) * vB.y; vec2 x2 = max(h[q].xy, h[q].zw), n2 = min(h[q].xy, h[q].zw); hi = max(hi, max(x2.x, x2.y)); lo = min(lo, min(n2.x, n2.y)); }
	vec2 s = vec2(0.); for (int q = 0; q < 4; q++) { vec4 w = step(min((hi + lo) * .5, hi - .08), h[q]); s += vec2(dot(w, h[q]), dot(w, vec4(1.))); } o = s.x > -900. * s.y ? vec4(s / 16., 0., 1.) : vec4(0.); }`, { tT: { value: null }, uA: mKlein.uniforms.uA, uB: mKlein.uniforms.uB });
	// Nachbarschaft: hoechster und tiefster Wert ueber 5 x 5, Werfer im Mittel ueber 3 x 3 mit Gewicht nach Hoehe, damit die Weichheit ueber eine Schattenkante hinweg stetig bleibt
	const mWeit = programm('schatten-umkreis', `uniform sampler2D tT; out vec4 o; void main() { ivec2 c = ivec2(gl_FragCoord.xy), a = ivec2(vB.xy), e = ivec2(vB.zw) - 1; float hi = -1e4, lo = 1e4, l = 0.; vec4 q[9];
	for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { vec4 t = texelFetch(tT, clamp(c + ivec2(x, y), a, e), 0); hi = max(hi, t.x); lo = min(lo, t.y); if (abs(x) < 2 && abs(y) < 2) q[(y + 1) * 3 + x + 1] = t; }
	float s = 0., w = 0.; for (int i = 0; i < 9; i++) { float g = (i == 4 ? 4. : (i & 1) == 1 ? 2. : 1.), k = g * (.003 + max(q[i].z - lo, 0.) / max(hi - lo, .05)); s += q[i].z * k; w += k; l += q[i].w * g / 16.; } o = vec4(hi, lo, s / w, l); }`, { tT: { value: null } });

	// ---- Siebung im Lichtkasten
	const S = {}; // Kasten des laufenden Durchgangs
	const P = { art: 'schatten', ruhend: true, ohne: OHNE, kaskade: 0, stufe: 0, gras: false, kamera, texel: 1, halb: 1, zahl: 0, sicht, quader };
	function kasten(k, f, x0, x1, y0, y1, marke) { Object.assign(S, { sonne: true, m: f.mitte, r: f.r, u: f.u, d: f.d, lr: f.lr, lu: f.lu, halb: f.halb, x0: x0 * f.halb, x1: x1 * f.halb, y0: y0 * f.halb, y1: y1 * f.halb, unten: f.unten, klein: k ? f.texel * .45 : 0, marke, n: nk(k), k }); }
	const treffer = (x, y, z, rx, ry, rz) => {
		if (x + rx < S.x0 || x - rx > S.x1 || y + ry < S.y0 || y - ry > S.y1 || z + rz < S.unten) return false; P.zahl++; if (!S.marke) return true;
		const n = S.n, t = n / (2 * S.halb), a = Math.max(0, Math.floor((x - rx + S.halb) * t - .02)), b = Math.min(n - 1, Math.floor((x + rx + S.halb) * t + .02)), c = Math.max(0, Math.floor((y - ry + S.halb) * t - .02)), e = Math.min(n - 1, Math.floor((y + ry + S.halb) * t + .02));
		for (let j = c; j <= e; j++) for (let i = a; i <= b; i++) S.marke[j * n + i] = 1; return true;
	};
	const kegel = (i, x, y, z, r) => { const w = x * RICHTUNG[i][0] + y * RICHTUNG[i][1] + z * RICHTUNG[i][2], a = r * 1.4143; return w > -r && Math.abs(x * QUER[i][0] + y * QUER[i][1] + z * QUER[i][2]) <= w + a && Math.abs(x * HOCH[i][0] + y * HOCH[i][1] + z * HOCH[i][2]) <= w + a; };
	function sicht(m, r) { return sicht.xyz(m.x ?? m[0], m.y ?? m[1], m.z ?? m[2], r); }
	sicht.xyz = (x, y, z, r) => {
		if (r < S.klein) return false; x -= S.m[0]; y -= S.m[1]; z -= S.m[2]; if (S.sonne) return treffer(x * S.r[0] + y * S.r[1] + z * S.r[2], x * S.u[0] + y * S.u[1] + z * S.u[2], x * S.d[0] + y * S.d[1] + z * S.d[2], r * S.lr, r * S.lu, r);
		if (x * x + y * y + z * z > (S.weit + r) ** 2) return false; if (S.sammelt) { for (let i = 0; i < 6; i++) if (!(S.maske & 1 << i) && kegel(i, x, y, z, r)) S.maske |= 1 << i; return false; } // Trockenlauf: merkt nur, welche der sechs Seiten etwas zu zeichnen haben
		if (!kegel(S.seite, x, y, z, r)) return false; P.zahl++; return true;
	};
	function quader(a, b) {
		const ax = a.x ?? a[0], ay = a.y ?? a[1], az = a.z ?? a[2], bx = b.x ?? b[0], by = b.y ?? b[1], bz = b.z ?? b[2], ex = (bx - ax) / 2, ey = (by - ay) / 2, ez = (bz - az) / 2; if (!S.sonne) return sicht([ax + ex, ay + ey, az + ez], Math.hypot(ex, ey, ez)); if (Math.max(ex, ey, ez) < S.klein) return false;
		const x = ax + ex - S.m[0], y = ay + ey - S.m[1], z = az + ez - S.m[2], { r, u, d } = S, um = v => Math.abs(v[0]) * ex + Math.abs(v[1]) * ey + Math.abs(v[2]) * ez;
		return treffer(x * r[0] + y * r[1] + z * r[2], x * u[0] + y * u[1] + z * u[2], x * d[0] + y * d[1] + z * d[2], um(r), um(u), um(d));
	}
	let werfer = () => {}; // ruft den Schritt schatten(P) aller Teile, kommt von kette.js
	const ruhig = () => { const w = B.u.uWind?.value, z = w?.z; if (w) w.z = 0; werfer(P); if (w) w.z = z; }; // Unbewegtes in Ruhelage: gewiegt wird das Lochmuster erst bei der Abfrage

	// ---- Felder
	function lage(k, d, auge, vorn) { // Achsen, Mitte auf ganze Maschen gerastet: so treffen Texel, Lochmuster und Uebersicht nach jedem Nachziehen wieder dieselben Orte. Streckung und Grundhoehe z0 bleiben, solange sie taugen
		const alt = felder[k].leer ? null : felder[k], flach = Math.hypot(d[0], d[1]), soll = 3 * Math.log2(Math.max(1, STRECK[k] * flach / Math.max(.05, d[2]))), j = alt && alt.j >= soll - .15 && alt.j < soll + 1.4 ? alt.j : Math.ceil(soll - .1), richtung = Math.atan2(d[1], d[0]), w = alt && Math.abs(Math.sin(richtung - alt.w)) < .18 ? alt.w : Math.round(richtung / Math.PI * 12) * Math.PI / 12;
		const halb = HALB[k], z0 = alt && Math.abs(alt.z0 - fuss) < halb * .05 ? alt.z0 : fuss, a = raster(d, j, w), t = felder[k].texel, q = t * MASCHE, m = [auge[0] + vorn[0] * halb * VORAUS[k], auge[1] + vorn[1] * halb * VORAUS[k], auge[2] - z0], x = Math.round(dot(m, a.r) / q) * q, y = Math.round(dot(m, a.u) / q) * q, z = Math.round(dot(m, d));
		return { ...a, j, w, z0, halb, texel: t, mitte: [0, 1, 2].map(i => a.R[i] * x + a.U[i] * y + d[i] * z + (i > 1 ? z0 : 0)), unten: -Math.min(1800, halb * 1.3 * 2 ** (j / 3) * flach + 260 / Math.max(.25, d[2])) };
	}
	function blick(k, f) {
		const c = f.mitte, s = OBEN - f.unten; kamera.matrixWorldInverse.set(...f.r, -dot(f.r, c), ...f.u, -dot(f.u, c), ...f.d, -dot(f.d, c) - OBEN, 0, 0, 0, 1); kamera.matrixWorld.copy(kamera.matrixWorldInverse).invert(); kamera.position.setFromMatrixPosition(kamera.matrixWorld);
		kamera.projectionMatrix.set(1 / f.halb, 0, 0, 0, 0, 1 / f.halb, 0, 0, 0, 0, -2 / s, -1, 0, 0, 0, 1); kamera.projectionMatrixInverse.copy(kamera.projectionMatrix).invert(); kamera.left = kamera.bottom = -f.halb; kamera.right = kamera.top = f.halb; kamera.near = 0; kamera.far = s;
		Object.assign(P, { ohne: OHNE, kaskade: k, stufe: k, kamera, texel: f.texel, halb: f.halb, richtung: f.d, mitte: f.mitte });
	}
	function scheibe(j) { // ein Stueck des ruhenden Bildes
		const { k, f } = j, b = breite(k), [x, y] = seite[j.platz], n = SCHEIBEN[k], nx = n > 1 ? 2 : 1, ny = n > 2 ? 2 : 1, i = j.i % nx, l = Math.floor(j.i / nx), w = b / nx, h = b / ny; blick(k, f); P.ruhend = true; P.gras = false; P.zahl = 0;
		binde(ruhend, x, y, b, b, x + i * w, y + l * h, w, h); renderer.clear(false, true, false); kasten(k, f, i * 2 / nx - 1, (i + 1) * 2 / nx - 1, l * 2 / ny - 1, (l + 1) * 2 / ny - 1, null); ruhig(); zahl.ruhend += P.zahl; zahl.neu = k; if (++j.i < n) return false;
		const g = felder[k]; if (k) { frei = g.platz; g.platz = j.platz; } Object.assign(g, f, { leer: false, voll: true }); uniformsFeld(g); return true;
	}
	function uniformsFeld(g) {
		const { k, halb } = g, c = g.mitte, b = breite(k), [x, y] = seite[k], s = OBEN - g.unten; U.uSchM.value[k].set(g.r[0] / halb, g.r[1] / halb, g.r[2] / halb, -dot(g.r, c) / halb, g.u[0] / halb, g.u[1] / halb, g.u[2] / halb, -dot(g.u, c) / halb, ...g.d, -dot(g.d, c), 0, 0, 0, 1);
		U.uSchN.value[k].set(...g.R, ...g.U, ...g.d); g.weich = Math.min(k ? 5 : 22, 32 / g.lang); U.uSchK.value[k].set(...g.K, g.weich * g.lang * g.texel / halb);
		U.uSchF.value[k].set(b / W / 2, b / H / 2, (x + b / 2) / W, (y + b / 2) / H); U.uSchT.value[k].set(g.texel, 1 / halb, 1 / s, OBEN / s); mKlein.uniforms.uA.value[k].set(OBEN, s, g.d[2], g.U[2]); mKlein.uniforms.uB.value[k].set(x, y, g.texel, halb);
	}
	// zusammenhaengende Kacheln zu Rechtecken
	function rechtecke(bits, n, ruf) {
		const offen = []; for (let y = 0; y < n; y++) { let x = 0; const zeile = []; while (x < n) { if (!bits[y * n + x]) { x++; continue; } const a = x; while (x < n && bits[y * n + x]) x++; zeile.push([a, x - a]); }
			for (let i = offen.length - 1; i >= 0; i--) { const o = offen[i], q = zeile.findIndex(z => z[0] === o[0] && z[1] === o[2]); if (q < 0) { ruf(...o); offen.splice(i, 1); } else { o[3]++; zeile.splice(q, 1); } } for (const [a, w] of zeile) offen.push([a, y, w, 1]); }
		for (const o of offen) ruf(...o);
	}
	function sonne(F, d, auge, vorn, sprung) {
		// 1. Welches Feld braucht ein neues ruhendes Bild?
		const not = felder.map(g => { if (g.leer || sprung) return 99; const w = Math.hypot(d[0] - g.d[0], d[1] - g.d[1], d[2] - g.d[2]) / SCHRITT[g.k], z = lage(g.k, d, auge, vorn).mitte, e = [0, 1, 2].map(i => z[i] - g.mitte[i]), m = Math.max(Math.abs(dot(e, g.r)), Math.abs(dot(e, g.u))) / (g.halb * .17); return Math.max(w, m, Math.abs(dot(e, g.d)) / 300, g.faul ? 3 : 0); });
		const beginne = k => { felder[k].faul = false; return { k, i: 0, platz: k ? frei : 0, f: lage(k, voraus(d, k), auge, vorn) }; };
		if (not.some(x => x >= 99)) { arbeitstueck = null; for (let k = 0; k < 4; k++) if (not[k] >= 99) { const j = beginne(k); while (!scheibe(j)); } } // erster Aufruf oder Schnitt: alles auf einmal, lieber ein langes Bild als Loecher
		else if (not[0] >= 1 && (!arbeitstueck || not[0] > 1.5)) scheibe(beginne(0)); else if (arbeitstueck) { if (scheibe(arbeitstueck)) arbeitstueck = null; }
		else { let k = -1; for (let i = 1; i < 4; i++) if (not[i] >= 1 && (k < 0 || not[i] > not[k])) k = i; if (k > 0) { const j = beginne(k); if (!scheibe(j)) arbeitstueck = j; } }
		// 2. Arbeitsbild: Kacheln zurueckholen, Bewegtes darauf
		const dran = felder.filter(g => g.voll || --g.warte <= 0); mKopie.uniforms.tT.value = ruhend.tex;
		for (const g of dran) { g.warte = TAKT[g.k]; if (g.voll) g.alt.fill(1); const [x, y] = seite[g.k], [a, b] = seite[g.platz], q = KACHEL; rechtecke(g.alt, nk(g.k), (i, j, w, h) => liste.push([x + i * q, y + j * q, w * q, h * q, a - x, b - y])); }
		zahl.kacheln = liste.length; flaechen(mKopie, () => binde(arbeit, 0, 0, W, H), W, H);
		for (const g of dran) { const k = g.k, b = breite(k), [x, y] = seite[k]; blick(k, g); P.ruhend = false; P.gras = k === 0; P.zahl = 0; g.neu.fill(0); kasten(k, g, -1, 1, -1, 1, g.neu); binde(arbeit, x, y, b, b); werfer(P); zahl.bewegt += P.zahl; }
		// 3. Uebersicht fuer alles, was sich geaendert hat
		const q = KACHEL / MASCHE, zu = []; for (const g of dran) { for (let i = 0; i < g.alt.length; i++) g.alt[i] |= g.neu[i]; const [x, y] = seite[g.k]; rechtecke(g.alt, nk(g.k), (i, j, w, h) => zu.push([x / MASCHE + i * q, y / MASCHE + j * q, w * q, h * q, g])); [g.alt, g.neu] = [g.neu, g.alt]; g.voll = false; }
		for (const z of zu) liste.push([z[0], z[1], z[2], z[3], z[4].k, z[4].R[2]]); mKlein.uniforms.tT.value = mFein.uniforms.tT.value = arbeit.tex; gl.bindSampler(0, roh); flaechen(mKlein, () => renderer.setRenderTarget(zwischen), WB, HB); if (fein) { for (const z of zu) liste.push([z[0] * 4, z[1] * 4, z[2] * 4, z[3] * 4, z[4].k, z[4].R[2]]); flaechen(mFein, () => renderer.setRenderTarget(fein), WB * 4, HB * 4); } gl.bindSampler(0, null);
		for (const [a, b, w, h, g] of zu) { const [x, y] = seite[g.k].map(v => v / MASCHE), n = breite(g.k) / MASCHE, x0 = Math.max(x, a - 2), y0 = Math.max(y, b - 2); liste.push([x0, y0, Math.min(x + n, a + w + 2) - x0, Math.min(y + n, b + h + 2) - y0, x, y, x + n, y + n]); }
		mWeit.uniforms.tT.value = zwischen.texture; flaechen(mWeit, () => renderer.setRenderTarget(uebersicht), WB, HB);
		// 4. Weg der Sonne seit dem Zeichnen
		for (const g of felder) { const z = Math.max(.02, dot(d, g.d)); U.uSchV.value[g.k].set(dot(d, g.r) / z, dot(d, g.u) / z, g.mitte[2], g.weich); }
	}
	// Die Sonne ist beim naechsten Neuzeichnen schon weiter: das ruhende Bild gleich fuer die Mitte des Wegs machen
	let lauf = [0, 0, 0]; const voraus = (d, k) => { const v = Math.hypot(...lauf); if (v < 1e-7) return d; const w = Math.min(SCHRITT[k] * .8, v * 400) / v, q = d.map((x, i) => x + lauf[i] * w), l = Math.hypot(...q); return q.map(x => x / l); };

	// ---- Lampen: die wichtigsten im Blick bekommen sechs Bilder. Steht eine still, liegt alles Unbewegte im Vorrat, und nur Seiten mit Bewegtem werden erneuert; wandert sie, entsteht ihr Wuerfel jedes Bild ganz
	const kandidaten = [], nahL = r => .05 + .018 * r; // naehere Teile gehoeren zum Gehaeuse der Lampe (gemessen: Laternen .08 bis .15 m), gleich in schLampe
	function seiteL(q, i, bild, x, y, wie) { // eine Seite des Wuerfels zeichnen
		const d = RICHTUNG[i], r = QUER[i], u = HOCH[i], p = q.p, n = nahL(q.r), f = q.r; kamera90.matrixWorldInverse.set(...r, -dot(r, p), ...u, -dot(u, p), -d[0], -d[1], -d[2], dot(d, p), 0, 0, 0, 1); kamera90.matrixWorld.copy(kamera90.matrixWorldInverse).invert(); kamera90.position.set(...p);
		kamera90.projectionMatrix.set(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -(f + n) / (f - n), -2 * f * n / (f - n), 0, 0, -1, 0); kamera90.projectionMatrixInverse.copy(kamera90.projectionMatrix).invert(); kamera90.near = n; kamera90.far = f;
		S.sammelt = false; S.seite = i; P.richtung = d; P.zahl = 0; binde(bild, x + i % 3 * LF, y + (i > 2 ? LF : 0), LF, LF); if (wie) ruhig(); else werfer(P); zahl[wie ? 'ruhend' : 'bewegt'] += P.zahl;
	}
	function richte(q, ruhend) { Object.assign(P, { ruhend, ohne: OHNE_LAMPE, kaskade: 4, stufe: 0, gras: false, kamera: kamera90, texel: q.r * 2 / LF, halb: q.r, mitte: q.p, zahl: 0 }); Object.assign(S, { sonne: false, sammelt: true, maske: 0, m: q.p, weit: q.r, klein: .02, marke: null }); }
	const leere = (bild, x, y) => { binde(bild, x, y, 3 * LF, 2 * LF); renderer.clear(false, true, false); };
	function vorratL(q) { richte(q, true); werfer(P); const m = S.maske; leere(ruhend, q.dx, q.dy); for (let i = 0; i < 6; i++) if (m >> i & 1) seiteL(q, i, ruhend, q.dx, q.dy, true); q.ruht = true; q.faul = false; q.auf = 63; zahl.neu = 4; }
	function malL(q, F) {
		const im = i => F.sicht.xyz(q.p[0] + RICHTUNG[i][0] * q.r * .577, q.p[1] + RICHTUNG[i][1] * q.r * .577, q.p[2] + RICHTUNG[i][2] * q.r * .577, q.r * .8166); let blick = 0; for (let i = 0; i < 6; i++) if (im(i)) blick |= 1 << i;
		richte(q, q.ruht ? false : undefined); werfer(P); const m = S.maske; if (q.ruht) { const h = q.auf & (blick | ~m); for (let i = 0; i < 6; i++) if (h >> i & 1) liste.push([q.x + i % 3 * LF, q.y + (i > 2 ? LF : 0), LF, LF, q.dx - q.x, q.dy - q.y]); if (liste.length) { mKopie.uniforms.tT.value = ruhend.tex; flaechen(mKopie, () => binde(arbeit, 0, 0, W, H), W, H); } q.auf &= ~h; } else { leere(arbeit, q.x, q.y); q.auf = 63; }
		for (let i = 0; i < 6; i++) if (m & blick & 1 << i) { seiteL(q, i, arbeit, q.x, q.y, false); q.auf |= 1 << i; }
	}
	function lampen(F) {
		if (!LZ) return; const K = F.kopf, e = K.eye, nacht = K.night[0], dt = F.sprung ? 1 : Math.min(.1, Math.max(0, K.dt[0])), Q = B.quelle; kandidaten.length = 0;
		const nimm = (x, y, z, r, g, b, R, k, art = 0, prio = 1) => {
			if (R < 2.5 || art === 1 && nacht <= .25 && !Q.lampenAn) return; const d = (x - e[0]) ** 2 + (y - e[1]) ** 2 + (z - e[2]) ** 2; if (d > (R + 60) ** 2) return;
			const w = Math.max(r, g, b) * k * (art ? Math.max(.42, nacht) : 1) * prio * R * R / (R * R + d) * (F.sicht.xyz(x, y, z, R) ? 1 : .3); if (w > .2 - .1 * nacht) kandidaten.push({ p: [x, y, z], r: R, w, q: null }); };
		for (const l of Q.lampenFest ?? []) nimm(...l); for (const l of Q.lampenJetzt ?? []) nimm(...l); const L = F.liste('lamp'); for (let i = 0; i < L.n; i++) { const o = i * L.stride >> 2, f = L.f32; nimm(f[o], f[o + 1], f[o + 2], f[o + 4], f[o + 5], f[o + 6], f[o + 3], f[o + 7], f[o + 9], f[o + 8]); }
		for (const q of plaetze) { q.k = null; if (!q.an) continue; let b = F.sprung ? .01 : 1.5; for (const k of kandidaten) { const d = (k.p[0] - q.p[0]) ** 2 + (k.p[1] - q.p[1]) ** 2 + (k.p[2] - q.p[2]) ** 2; if (d < b && !k.q && Math.abs(k.r - q.r) < q.r * .3) { b = d; q.k = k; } } if (q.k) { q.k.q = q; q.k.w *= 1.35; } } // wer schon einen Platz hat, bleibt eher
		kandidaten.sort((a, b) => b.w - a.w); kandidaten.length = Math.min(kandidaten.length, LZ); for (const q of plaetze) { if (q.k && !kandidaten.includes(q.k)) q.k.q = q.k = null; q.ziel = q.k ? 1 : 0; if (q.an && !q.k && (F.sprung || q.w <= 0)) { q.an = false; q.w = 0; } }
		for (const k of kandidaten) if (!k.q) { const q = plaetze.find(q => !q.an); if (q) { Object.assign(q, { an: true, p: k.p, r: k.r, w: 0, ziel: 1, ruht: false, wandert: 0, auf: 63, k, neu: true }); k.q = q; } }
		let gebaut = 0; const da = plaetze.filter(q => q.an).sort((a, b) => (b.k?.w ?? 0) - (a.k?.w ?? 0));
		for (const q of da) { if (q.k && !q.neu) { const w = Math.hypot(q.k.p[0] - q.p[0], q.k.p[1] - q.p[1], q.k.p[2] - q.p[2]); if (w > .01 || Math.abs(q.k.r - q.r) > .02 * q.r) { q.p = q.k.p; q.r = q.k.r; q.ruht = false; q.wandert = 6; } else if (q.wandert) q.wandert--; } q.neu = false; if ((!q.ruht || q.faul) && !q.wandert && (F.sprung || !gebaut)) { vorratL(q); gebaut++; } }
		let frisch = 0; da.forEach((q, i) => { const steht = q.ruht || q.wandert; if (steht && (F.sprung || i === 0 || q.auf === 63 || (bildNr + i) % Math.max(1, da.length - 1) === 0 || q.wandert && frisch < 2)) { malL(q, F); frisch++; } if (steht) q.w += Math.max(-dt * 4, Math.min(dt * 4, q.ziel - q.w)); q.bereit = steht; });
		for (let i = 0; i < 4; i++) { const q = plaetze[i]; if (q?.an && q.bereit && q.w > 0) { U.uSchL.value[i].set(...q.p, q.r); U.uSchLP.value[i].set(q.x / W, q.y / H, LF / W, q.w); } else U.uSchL.value[i].w = 0; }
	}

	// Wie leitet diese Karte ab? Vier bekannte Werte in ein Viererfeld: die Art, bei der alle vier Punkte dasselbe Mittel sehen, gilt. Passt keine, nimmt jeder Punkt denselben Probensatz
	const viererfeld = () => { const m = B.stoff({ name: 'schatten-viererfeld', voll: true, mischung: 'mal', tiefe: 'aus', farbe: '#include <viererfeld>\nvoid main() { vec2 q = viererPlatz(); o = vec4(viererMittel(q.y < .5 ? (q.x < .5 ? .1 : .9) : (q.x < .5 ? .35 : .75), q), q, 1.); }' }); m.blending = THREE.NoBlending; return m; };
	function messeAbleitung(m) {
		const z = new THREE.WebGLRenderTarget(6, 5, { depthBuffer: false }), d = new Uint8Array(6 * 5 * 4), q = U.uSchQ.value;
		for (const art of [[0, 0, 0], [1, 0, 0], [1, 0, 1], [1, 1, 0], [1, 1, 1], [2, 0, 0]]) { q.set(...art); if (art[0] > 1) break; B.quad(m, z); renderer.readRenderTargetPixels(z, 0, 0, 6, 4, d); let gleich = true; for (let i = 4; i < 6 * 4 * 4; i += 4) if (Math.abs(d[i] - d[0]) > 2) gleich = false; if (gleich && d[0] > 40) break; }
		renderer.setRenderTarget(null); z.dispose(); return q;
	}

	const teil = {
		name: 'schatten', zahl, felder, plaetze,
		async laden(melde) {
			ruhend = tiefenbild(W, H + (LZ ? 2 * LF : 0), false); arbeit = tiefenbild(W, H, true); roh = gl.createSampler(); gl.samplerParameteri(roh, gl.TEXTURE_COMPARE_MODE, gl.NONE); for (const n of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.samplerParameteri(roh, n, gl.NEAREST);
			const ziel = (w, h, format = THREE.RGBAFormat, filter = THREE.LinearFilter) => { const t = new THREE.WebGLRenderTarget(w, h, { type: THREE.HalfFloatType, format, depthBuffer: false, minFilter: filter, magFilter: filter }); t.texture.generateMipmaps = false; return t; }; zwischen = ziel(WB, HB); uebersicht = ziel(WB, HB); if (U.uSchS.value.z > 10) fein = ziel(WB * 4, HB * 4, THREE.RGFormat, THREE.NearestFilter);
			U.uSchatten.value = arbeit.tex; U.uSchBild.value = uebersicht.texture; U.uSchFein.value = (fein ?? uebersicht).texture; for (const g of felder) g.leer = true; renderer.setRenderTarget(uebersicht); renderer.setClearColor(0, 0); renderer.clear(true, false, false); renderer.setRenderTarget(null);
			const mVier = viererfeld(); await B.uebersetze([mKopie, mKlein, ...(fein ? [mFein] : []), mWeit, mVier], melde); await B.nachWelt; messeAbleitung(mVier); // zurueckzulesen wartet auf alles, was die Grafikseite noch uebersetzt: erst nach der Welt
		},
		neu(m, r = 0) { for (const g of felder) { if (g.leer) continue; if (!m) { g.faul = true; continue; } kasten(g.k, g, -1, 1, -1, 1, null); if (sicht(m, Math.max(r, S.klein))) g.faul = true; } for (const q of plaetze) if (!m || Math.hypot((m.x ?? m[0]) - q.p[0], (m.y ?? m[1]) - q.p[1], (m.z ?? m[2]) - q.p[2]) < r + q.r) q.faul = true; },
		// Alle Schattenbilder dieses Bildes, von kette.js vor allem anderen gerufen. ruf(P) laesst jeden Teil seine Werfer zeichnen
		karten(F, ruf) {
			const K = F.kopf, L = B.u.uLicht.value, c = B.u.uSonneC.value, d = [L.x, L.y, L.z], a = B.u.uAuge.value, v = B.u.uVorn.value, n = Math.hypot(v.x, v.y) || 1; werfer = ruf; bildNr++; fuss = K.body[2] > -900 ? K.body[2] : a.z - 1.7; Object.assign(zahl, { aufrufe: 0, ruhend: 0, bewegt: 0, kacheln: 0, neu: -1 });
			if (sonneAlt) { const w = d.map((x, i) => x - sonneAlt[i]); if (Math.hypot(...w) < .02) lauf = lauf.map((x, i) => x * .9 + w[i] * .1); else lauf = [0, 0, 0]; } sonneAlt = d;
			const nacht = K.night[0], hell = Math.max(c.x, c.y, c.z), daemmer = glatt(.062, .125, Math.min(d[2], Math.abs(B.u.uSonne.value.z))); // um den Wechsel von Sonne und Mond steht das Licht waagrecht: dort blendet es aus, bevor die Richtung springt
			U.uSchS.value.x = 1 / Math.max(.06, d[2]); U.uSchS.value.y = .013 + .012 * nacht + .05 * K.over[0]; U.uSchS.value.w = daemmer; U.uSchU.value.set(.10, .15, .27).multiplyScalar(nacht);
			if (hell * daemmer > .004) sonne(F, d, [a.x, a.y, a.z], [v.x / n, v.y / n], F.sprung); lampen(F); renderer.setRenderTarget(null);
		},
		frei() { for (const b of [ruhend, arbeit]) if (b) { gl.deleteTexture(b.t); gl.deleteFramebuffer(b.f); } if (roh) gl.deleteSampler(roh); for (const z of [zwischen, uebersicht, fein]) z?.dispose(); for (const m of [mKopie, mKlein, mFein, mWeit]) m.dispose(); rGeo.dispose(); },
	};
	return teil;
}
