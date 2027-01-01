// Baumtafeln: Eine Baumgestalt wird aus 8 Himmelsrichtungen und 2 Hoehen aufgenommen (Farbe, Normale, Verdeckung, Tiefe). Ab rund 130 m steht statt des Netzes
// ein Rechteck da, das zwischen den naechsten Aufnahmen ueberblendet und wie das Netz beleuchtet wird. Alle Sorten liegen in einer Texturreihe: eine Gruppe von 256 m ist ein Aufruf.
// Die Reihe hat eine feste Zahl von Lagen (platz). Aufgenommen wird je Sorte mit backe(s, lage), wann immer der Rufer es will: Mipstufen und Deckungsmass entstehen nur fuer diese Lage.
// Wer welche Lage bekommt, entscheidet lagen.js; hier liegt nur das Bild.
import { deckungAus } from './karten.js';
const AZ = 8, HOCH = [.10, .82], STUFEN = 5; // Blickhoehen in rad; feinere Mipstufen bis 5, darunter wuerden sich Felder mischen
const RAHMEN = `
const float TA = ${AZ}.0; const float E0 = ${HOCH[0].toFixed(3)}, E1 = ${HOCH[1].toFixed(3)};
uniform sampler2D uTafelMass; // je Tafel: Zeile 0 (r, h, halbe Hoehe unten, halbe Hoehe oben), Zeilen 1.. Schwelle je Mipstufe
`;
const AUFNAHME = `
#include <rauschen>
in vec3 vOrt; in vec3 vNorm; in vec4 vFarbe; in vec4 vTeil; // Teil: Karte (uv, Nummer) oder 300 fuer Rinde
uniform vec3 uBlick; uniform float uWeite; uniform mediump sampler2DArray uKarten; uniform sampler2D uKartenMass; uniform vec2 uKartenK;
void main() { vec3 n = normalize(vNorm), c = vFarbe.rgb; float ao = vFarbe.a; vec2 dx = dFdx(vTeil.xy), dy = dFdy(vTeil.xy); vec3 px = dFdx(vOrt), py = dFdy(vOrt);
	if (vTeil.z < 200.0) { vec4 k = textureGrad(uKarten, vTeil.xyz, dx, dy); vec2 a = dx * uKartenK.x, b = dy * uKartenK.x; float l = clamp(0.5 * log2(max(max(dot(a, a), dot(b, b)), 1e-6)), 0.0, uKartenK.y - 1.0); if (k.a < texelFetch(uKartenMass, ivec2(int(l + 0.5), int(vTeil.z + 0.5)), 0).r) discard;
		vec3 r1 = cross(py, n), r2 = cross(n, px), T = r1 * dx.x + r2 * dy.x, W = r1 * dx.y + r2 * dy.y; float m = max(dot(T, T), dot(W, W)); vec2 e = (k.rg * 2.0 - 1.0) * 0.5; if (m > 1e-14) n = normalize(n + (T * e.x + W * e.y) * inversesqrt(m) * 0.75);
		c *= mix(vec3(0.42, 0.50, 0.60), vec3(1.26, 1.20, 1.02), k.b); ao *= 0.45 + 0.55 * k.b; }
	oFarbe = vec4(sqrt(clamp(c / 1.44, 0.0, 1.0)), 1.0); oGeo = vec4(okt(n) * 0.5 + 0.5, ao, clamp(dot(vOrt, uBlick) / uWeite * 0.5 + 0.5, 0.0, 1.0)); }`;
const NETZ = art => `
in vec3 aOrt; in vec4 aNorm, aFarbe; ${art === 'laub' ? 'in vec4 aKarteN;' : ''} uniform vec3 uMitte;
out vec3 vOrt; out vec3 vNorm; out vec4 vFarbe; out vec4 vTeil;
void main() { vec3 c = aFarbe.rgb / 0.8; vOrt = aOrt - uMitte; vNorm = aNorm.xyz; vFarbe = vec4(c * c, aNorm.w); vTeil = ${art === 'laub' ? 'vec4(aKarteN.xy, floor(aKarteN.z * 255.0 + 0.5), 0.0); vFarbe.rgb *= 0.90 + 0.20 * fract(aKarteN.w * 7.0)' : 'vec4(0.0, 0.0, 300.0, 0.0)'}; gl_Position = clip(aOrt); }`;

export const tafelEcken = `
#include <wind>
${RAHMEN}
in vec4 iOrt; in vec4 iDreh; in vec4 iTon; in float iTafel; /* Lage, dazu .25: fuer diesen Baum gibt es gerade kein Netz, die Tafel gilt auch nah */ uniform vec4 uReich, uFernK; // FernK: Uebergang ab, bis, Ende ab, bis (schon auf die Guete umgerechnet)
out vec3 vOrt; flat out vec4 vDreh; flat out vec4 vTon; flat out vec4 vGew; flat out vec4 vLage; out vec4 vUvA, vUvB; out float vBlende; flat out vec3 vZurSicht;
vec3 zurueck(vec4 q, vec3 v) { return drehe(vec4(-q.xyz, q.w), v); }
vec2 feld(vec3 p, vec3 blick, float nr, float el, float zeile, float r, float hh) { // Ort p (Baum, Mitte 0) auf die Aufnahme nr / el, durch den Sehstrahl blick
	float a = nr * (2.0 * PI / TA); vec3 d = vec3(cos(a) * cos(el), sin(a) * cos(el), sin(el)), re = vec3(sin(a), -cos(a), 0.0), ob = cross(re, d); ob *= sign(ob.z); vec3 q = p - blick * (dot(p, d) / max(dot(blick, d), 0.35));
	return vec2((mod(nr, TA) + clamp(dot(q, re) / r, -1.0, 1.0) * 0.5 + 0.5) / TA, (zeile + clamp(dot(q, ob) / hh, -1.0, 1.0) * 0.5 + 0.5) * 0.5); }
void main() {
	vec2 k = vec2(gl_VertexID == 1 || gl_VertexID == 2 ? 1.0 : -1.0, gl_VertexID >= 2 ? 1.0 : -1.0); vec4 m = texelFetch(uTafelMass, ivec2(int(iTafel + 0.5), 0), 0); float mass = iOrt.w; vec3 auf = drehe(iDreh, vec3(0.0, 0.0, 1.0)), mitte = iOrt.xyz + auf * (m.y * 0.5 * mass);
	float d = distance(vec3(iOrt.xy, iOrt.z + m.y * mass * 0.5), uAuge); vec3 v = normalize(uAuge - mitte); vBlende = 2.0; bool allein = fract(iTafel) > 0.1;
#ifdef SCHATTENWURF
	v = uLicht; if ((d < uFernK.y + 2.0 && !allein) || d > uFernK.w) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); return; }
#else
	if ((d < uFernK.x && !allein) || d > uFernK.w) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); return; } float b = allein ? 0.0 : 1.0 - clamp((d - uFernK.x) / (uFernK.y - uFernK.x), 0.0, 1.0), e = 1.0 - clamp((d - uFernK.z) / (uFernK.w - uFernK.z), 0.0, 1.0); vBlende = b > 0.0 ? b - 1.0 : e >= 1.0 ? 2.0 : e;
#endif
	vec3 l = zurueck(iDreh, v); float az = atan(l.y, l.x) / (2.0 * PI) * TA, el = asin(clamp(l.z, -1.0, 1.0)), a0 = floor(az), fa = smoothstep(0.18, 0.82, az - a0), fe = smoothstep(0.12, 0.88, clamp((el - E0) / (E1 - E0), 0.0, 1.0)); a0 = mod(a0 + TA, TA);
	float hh = mix(m.z, m.w, clamp((abs(el) - E0) / (E1 - E0), 0.0, 1.0)); vec3 re = normalize(vec3(l.y, -l.x, 0.0) + vec3(1e-5, 0.0, 0.0)), ob = cross(re, l); ob *= ob.z < 0.0 ? -1.0 : 1.0; vec3 p = re * (k.x * m.x) + ob * (k.y * hh);
	vUvA = vec4(feld(p, l, a0, E0, 0.0, m.x, m.z), feld(p, l, a0 + 1.0, E0, 0.0, m.x, m.z)); vUvB = vec4(feld(p, l, a0, E1, 1.0, m.x, m.w), feld(p, l, a0 + 1.0, E1, 1.0, m.x, m.w)); vGew = vec4((1.0 - fa) * (1.0 - fe), fa * (1.0 - fe), (1.0 - fa) * fe, fa * fe);
	vec3 ort = mitte + drehe(iDreh, p) * mass; float oben = clamp(dot(ort - iOrt.xyz, auf) / (m.y * mass), 0.0, 1.0); vec3 wind = baumwind(vec3(0.0, 0.0, m.y * mass), iOrt.xyz, m.y * mass, iTon.w, 0.0, 0.0) * oben * oben; ort += wind;
	vOrt = ort; vDreh = iDreh; vec3 t = iTon.rgb / 0.8; vTon = vec4(t * t, iTon.w); vLage = vec4(floor(iTafel), max(m.x, m.y * 0.5) * mass, a0, 0.0); vZurSicht = v;
#if defined(TEMPO) && defined(BEWEGT)
	weg(ort, ort - wind + baumwind(vec3(0.0, 0.0, m.y * mass), iOrt.xyz, m.y * mass, iTon.w, 0.0, uDt) * oben * oben);
#endif
	gl_Position = clip(ort); }`;
const LESEN = `
${RAHMEN}
uniform mediump sampler2DArray uTafelA, uTafelB; uniform vec2 uTafelK; // K: Breite, Hoehe
in vec3 vOrt; flat in vec4 vDreh; flat in vec4 vTon; flat in vec4 vGew; flat in vec4 vLage; in vec4 vUvA, vUvB; in float vBlende; flat in vec3 vZurSicht;
void wechsel(float f) { if (f >= 1.0) return; float r = raster(gl_FragCoord.xy); if (f >= 0.0 ? r >= f : r < 1.0 + f) discard; }
float tafelSchwelle(vec2 dx, vec2 dy) { vec2 a = dx * uTafelK, b = dy * uTafelK; float l = clamp(0.5 * log2(max(max(dot(a, a), dot(b, b)), 1e-6)), 0.0, ${STUFEN - 1}.0), i = floor(l); int n = int(vLage.x + 0.5); return mix(texelFetch(uTafelMass, ivec2(n, 1 + int(i)), 0).r, texelFetch(uTafelMass, ivec2(n, 1 + int(min(i + 1.0, ${STUFEN - 1}.0))), 0).r, l - i); }
`;
export const tafelFarbe = `
#include <licht>
#include <nebel>
${LESEN}
void main() {
	wechsel(vBlende); vec2 dx = dFdx(vUvA.xy), dy = dFdy(vUvA.xy); float n0 = vLage.x; vec4 a = vec4(0.0), b = vec4(0.0); vec2 U[4]; U[0] = vUvA.xy; U[1] = vUvA.zw; U[2] = vUvB.xy; U[3] = vUvB.zw;
	for (int i = 0; i < 4; i++) { float g = vGew[i]; if (g < 0.02) continue; vec4 t = textureGrad(uTafelA, vec3(U[i], n0), dx, dy); a += vec4(t.rgb * t.a, t.a) * g; if (t.a > 0.02) b += textureGrad(uTafelB, vec3(U[i], n0), dx, dy) * (g * t.a); }
	if (a.a < tafelSchwelle(dx, dy)) discard; vec3 c = a.rgb / a.a; b /= a.a; vec3 n = normalize(drehe(vDreh, oktUm(b.xy * 2.0 - 1.0))), V = normalize(uAuge - vOrt), ort = vOrt + vZurSicht * ((b.w * 2.0 - 1.0) * vLage.y);
	Surf s = surf(); s.c = c * c * 1.44 * vTon.rgb; s.n = n; s.ao = b.z; s.klar = 0.75 * (0.35 + 0.65 * b.z); s.durch = vec3(1.02, 1.05, 0.48); s.rau = mix(0.82, 0.55, uNass); s.glanz = 0.3; vec3 sonne = schattenlicht(ort, n) * mix(0.42, 1.0, smoothstep(0.10, 0.60, b.z));
	fest(nebel(beleuchteMit(s, ort, V, sonne), ort), n, 16.0, MERK_OHNE_TUSCHE); }`;
const tafelSchatten = `
#include <rauschen>
${LESEN}
void main() { vec2 dx = dFdx(vUvA.xy), dy = dFdy(vUvA.xy); float a = 0.0; vec2 U[4]; U[0] = vUvA.xy; U[1] = vUvA.zw; U[2] = vUvB.xy; U[3] = vUvB.zw; for (int i = 0; i < 4; i++) if (vGew[i] > 0.02) a += textureGrad(uTafelA, vec3(U[i], vLage.x), dx, dy).a * vGew[i]; if (a < tafelSchwelle(dx, dy)) discard; }`;

export const aufnahme = (B, uniforms = {}) => ['laub', 'rinde'].map(n => B.stoff({ name: 'tafel aufnehmen ' + n, ecken: NETZ(n), farbe: AUFNAHME, uniforms, defines: { TEMPO: false, PAAR: 1 }, seite: 'beide' }));
export async function tafeln(B, { eigen, reich, WALD, FERN, da, platz = 1 }) {
	const { THREE, renderer, gl, netze } = B, zelle = B.guete.stufe === 'voll' ? 128 : 96, bw = zelle * AZ, bh = zelle * 2 * 2, zahl = Math.max(1, platz), W = value => ({ value }); let gebacken = 0, blit = true;
	const reihe = () => { const t = new THREE.DataArrayTexture(null, bw, bh, zahl); t.format = THREE.RGBAFormat; t.type = THREE.UnsignedByteType; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter; t.generateMipmaps = true; t.source.dataReady = false; t.needsUpdate = true; return t; };
	const A = reihe(), N_ = reihe(); const roh = t => { renderer.initTexture(t); return renderer.properties.get(t).__webglTexture; };
	// Aufnahme: erst in ein flaches Bild mit Tiefe, dann in die Reihe kopieren. Ziel und Stoffe bleiben stehen, es wird waehrend des Spiels weiter aufgenommen
	const ziel = B.bild(bw, bh, { zahl: 2, art: THREE.UnsignedByteType, tiefe: true }), mass = new Float32Array(zahl * (1 + STUFEN) * 4), auf = { uMitte: W(new THREE.Vector3()), uBlick: W(new THREE.Vector3()), uWeite: W(1), uKarten: eigen.uKarten, uKartenMass: eigen.uKartenMass, uKartenK: eigen.uKartenK };
	const [mL, mR] = aufnahme(B, auf);
	const kam = new THREE.Camera(); kam.matrixAutoUpdate = kam.matrixWorldAutoUpdate = false; const ra = roh(A), rn = roh(N_), von = gl.createFramebuffer(), nach = gl.createFramebuffer();
	for (const t of [ra, rn]) { gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MAX_LEVEL, STUFEN - 1); gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); } renderer.resetState();
	const massBild = new THREE.DataTexture(mass, zahl, 1 + STUFEN, THREE.RGBAFormat, THREE.FloatType); massBild.needsUpdate = true;
	// Mipstufen einer einzigen Lage: jede Stufe aus der vorigen, je vier Bildpunkte gemittelt (die Kanten sind durch 16 teilbar, darum genau wie generateMipmap). Geht das auf einem Geraet nicht, die ganze Reihe
	function stufen(lage) {
		gl.disable(gl.SCISSOR_TEST); if (blit) for (const t of [ra, rn]) for (let s = 1; s < STUFEN; ++s) { gl.bindFramebuffer(gl.READ_FRAMEBUFFER, von); gl.framebufferTextureLayer(gl.READ_FRAMEBUFFER, gl.COLOR_ATTACHMENT0, t, s - 1, lage); gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, nach); gl.framebufferTextureLayer(gl.DRAW_FRAMEBUFFER, gl.COLOR_ATTACHMENT0, t, s, lage); gl.blitFramebuffer(0, 0, bw >> s - 1, bh >> s - 1, 0, 0, bw >> s, bh >> s, gl.COLOR_BUFFER_BIT, gl.LINEAR); }
		if (blit && !gebacken && gl.getError() !== gl.NO_ERROR) blit = false; gl.bindFramebuffer(gl.READ_FRAMEBUFFER, null); gl.bindFramebuffer(gl.DRAW_FRAMEBUFFER, null);
		if (!blit) for (const t of [ra, rn]) { gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.generateMipmap(gl.TEXTURE_2D_ARRAY); }
	}
	// Eine Sorte in eine Lage aufnehmen. s: { r, h, teile: [[{ name, felder, index, zahl, klein }]], mittelfarbe }, die Netze muessen auf der Grafikkarte liegen. Danach den Zustand von three zuruecksetzen (der Rufer: T.fertig())
	// Das Deckungsmass braucht die Bildpunkte im Hauptspeicher. Sie sofort zu lesen hielte das Bild an, bis die Grafikkarte alles davor gezeichnet hat; darum in einen Puffer und erst abholen, wenn er fertig ist
	// (ein, zwei Bilder spaeter, siehe lies). Bis dahin gelten uebliche Schwellen
	const UEBLICH = [.5, .5, .44, .38, .33], wartet = []; const setzeMass = (lage, M) => { for (let st = 0; st < STUFEN; ++st) mass[(lage + zahl * (1 + st)) * 4] = M[st]; massBild.needsUpdate = true; };
	function lies(alle = false) { // alle: auch warten
		for (let k = 0; k < wartet.length;) { const w = wartet[k]; if (!alle) { const r = gl.clientWaitSync(w.zaun, 0, 0); if (r === gl.TIMEOUT_EXPIRED) break; } const t = performance.now(); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, w.puffer); gl.getBufferSubData(gl.PIXEL_PACK_BUFFER, 0, gelesen); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); gl.deleteBuffer(w.puffer); gl.deleteSync(w.zaun); wartet.splice(k, 1); if (w.gilt) setzeMass(w.lage, deckungAus(gelesen, bw, bh, STUFEN)); zeit.mass += performance.now() - t; if (!alle) break; } // je Bild eines
	}
	const gelesen = new Uint8Array(bw * bh * 4), zeit = { aufnahme: 0, stufen: 0, mass: 0 }, uhr = was => { if (T.messen) gl.finish(); const t = performance.now(); zeit[was] += t - uhr.t; uhr.t = t; }; // T.messen: nach jedem Abschnitt auf die Grafikkarte warten, damit die Zeiten stimmen
	const backe = (s, lage) => (B.tor ? B.tor.immer(() => backeJetzt(s, lage)) : backeJetzt(s, lage)); // das Fernbild bleibt liegen: nichts darin auslassen
	function backeJetzt(s, lage) {
		uhr.t = performance.now(); const r = s.r * 1.03, h = s.h * 1.02, hh = HOCH.map(e => .5 * h * Math.cos(e) + s.r * Math.sin(e) + .02 * h); mass.set([r, h, hh[0], hh[1]], lage * 4); const teile = s.teile[0], sz = netze.szene(...teile.map(t => { const g = new THREE.BufferGeometry(); t.felder(g); netze.index(g, t.index, t.zahl, t.klein); return netze.netz(g, / laub/.test(t.name) ? mL : mR); }));
		const mc = s.mittelfarbe ?? [.2, .3, .15]; renderer.setRenderTarget(ziel); gl.clearBufferfv(gl.COLOR, 0, new Float32Array([...mc, 0])); gl.clearBufferfv(gl.COLOR, 1, new Float32Array([.5, .5, .7, .5])); gl.clearBufferfv(gl.DEPTH, 0, new Float32Array([1])); auf.uMitte.value.set(0, 0, h / 2); auf.uWeite.value = Math.max(r, h / 2);
		for (let z = 0; z < 2; ++z) for (let a = 0; a < AZ; ++a) { const w = a * 2 * Math.PI / AZ, el = HOCH[z], d = [Math.cos(w) * Math.cos(el), Math.sin(w) * Math.cos(el), Math.sin(el)], re = [Math.sin(w), -Math.cos(w), 0]; let ob = [re[1] * d[2] - re[2] * d[1], re[2] * d[0] - re[0] * d[2], re[0] * d[1] - re[1] * d[0]]; if (ob[2] < 0) ob = ob.map(x => -x); const D = 4 * h, o = [d[0] * D, d[1] * D, d[2] * D + h / 2];
			kam.matrixWorld.set(re[0], ob[0], d[0], o[0], re[1], ob[1], d[1], o[1], re[2], ob[2], d[2], o[2], 0, 0, 0, 1); kam.matrixWorldInverse.copy(kam.matrixWorld).invert(); kam.projectionMatrix.set(1 / r, 0, 0, 0, 0, 1 / hh[z], 0, 0, 0, 0, -1 / D, -1, 0, 0, 0, 1); kam.projectionMatrixInverse.copy(kam.projectionMatrix).invert(); auf.uBlick.value.set(...d); mL.uniformsNeedUpdate = mR.uniformsNeedUpdate = true;
			ziel.viewport.set(a * zelle, z * zelle * 2, zelle, zelle * 2); ziel.scissor.copy(ziel.viewport); ziel.scissorTest = true; renderer.setRenderTarget(ziel); B.zeichne(sz, kam); }
		ziel.viewport.set(0, 0, bw, bh); ziel.scissorTest = false; renderer.setRenderTarget(ziel); const fb = renderer.properties.get(ziel).__webglFramebuffer; gl.bindFramebuffer(gl.READ_FRAMEBUFFER, fb); for (const [k, t] of [[0, ra], [1, rn]]) { gl.readBuffer(gl.COLOR_ATTACHMENT0 + k); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D_ARRAY, t); gl.copyTexSubImage3D(gl.TEXTURE_2D_ARRAY, 0, 0, 0, lage, 0, 0, bw, bh); } gl.readBuffer(gl.COLOR_ATTACHMENT0); uhr('aufnahme');
		gl.pixelStorei(gl.PACK_ALIGNMENT, 1); const pb = gl.createBuffer(); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, pb); gl.bufferData(gl.PIXEL_PACK_BUFFER, gelesen.byteLength, gl.STREAM_READ); gl.readPixels(0, 0, bw, bh, gl.RGBA, gl.UNSIGNED_BYTE, 0); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); for (const w of wartet) if (w.lage === lage) w.gilt = false; wartet.push({ lage, puffer: pb, zaun: gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0), gilt: true }); setzeMass(lage, UEBLICH); uhr('mass'); stufen(lage); uhr('stufen'); ++gebacken; renderer.resetState(); for (const o of sz.children) netze.frei(o.geometry);
	}
	const fern = { uTafelA: W(A), uTafelB: W(N_), uTafelMass: W(massBild), uTafelK: W(new THREE.Vector2(bw, bh)), uFernK: W(new THREE.Vector4()), uReich: eigen.uReich };
	const farbe = B.stoff({ name: 'baumtafeln', ecken: tafelEcken, farbe: tafelFarbe, uniforms: fern, defines: { BEWEGT: 1 }, seite: 'beide' }), schatten = B.stoff({ name: 'baumtafeln schatten', ecken: tafelEcken, farbe: tafelSchatten, uniforms: fern, defines: { TEMPO: false, SCHATTENWURF: 1 }, seite: 'beide', mischung: 'tiefe' });
	const ecken = netze.indexpuffer(Uint16Array.of(0, 1, 2, 0, 2, 3)); let liste = [], sF = netze.szene(), sS = netze.szene();
	const T = { stoffe: [farbe, schatten, mL, mR], dreiecke: 0, messen: false, bilder: [A, N_], mass: massBild, breite: bw, hoehe: bh, platz: zahl, backe, lies,
		fertig() { renderer.resetState(); renderer.setRenderTarget(null); }, // nach dem Backen: three kennt den Zustand der Grafikkarte nicht mehr
		masse: lage => [mass[lage * 4], mass[lage * 4 + 1]], // Halbmesser und Hoehe der Aufnahme in einer Lage
		zahlen: () => ({ lagen: zahl, breite: bw, hoehe: bh, gebacken, wartet: wartet.length, gruppen: liste.length, bytes: Math.round(2 * zahl * bw * bh * 4 * 4 / 3), stufenweise: blit, ms: { ...zeit } }),
		dazu(g) { const n = g.L.length, d = new ArrayBuffer(n * 32), w = new Uint32Array(d), f = new Float32Array(d); g.L.forEach(([s, k], j) => { w.set(s.orte.w.subarray(k * 8, k * 8 + 7), j * 8); f[j * 8 + 7] = s.tafel + (s.allein ? .25 : 0); }); const p = netze.puffer(new Uint8Array(d)), geo = new THREE.InstancedBufferGeometry(), qf = netze.sicht(p, gl.FLOAT, 32, n, 1), qs = netze.sicht(p, gl.SHORT, 32, n, 1), qu = netze.sicht(p, gl.UNSIGNED_BYTE, 32, n, 1);
				geo.setAttribute('iOrt', netze.feld(qf, 4, 0)); geo.setAttribute('iDreh', netze.feld(qs, 4, 16, true)); geo.setAttribute('iTon', netze.feld(qu, 4, 24, true)); geo.setAttribute('iTafel', netze.feld(qf, 1, 28)); netze.index(geo, ecken, 6, true); geo.instanceCount = n; const o = netze.netz(geo, farbe), so = netze.netz(geo, schatten); sF.add(o); sS.add(so); const q = { g, o, so, p, n }; liste.push(q); return q; },
		weg(q) { if (!q) return; liste.splice(liste.indexOf(q), 1); sF.remove(q.o); sS.remove(q.so); netze.loesche(q.p); netze.frei(q.o.geometry); },
		gruppen(G) { for (const q of liste) { netze.loesche(q.p); netze.frei(q.o.geometry); } liste = []; sF = netze.szene(); sS = netze.szene(); for (const g of G.values()) T.dazu(g); },
		bild(F) { const ab = reich.her(FERN[0]); fern.uFernK.value.set(ab, reich.her(FERN[1]), WALD * .86, WALD); T.dreiecke = 0; const e = F.kamera.position, sieht = B.ohneVerdeckung ? null : B.quelle.sieht; for (const q of liste) { const d = Math.hypot(e.x - q.g.c[0], e.y - q.g.c[1], e.z - q.g.c[2]); q.o.visible = da(q.g) && d - q.g.r < WALD && (q.g.allein || d + q.g.r > ab) && F.sicht.xyz(...q.g.c, q.g.r) && (!sieht || sieht(...q.g.lo, ...q.g.hi)); if (q.o.visible) T.dreiecke += q.n * 2; } },
		fest(P) { B.zeichne(sF, P.kamera); }, schatten(P) { for (const q of liste) q.so.visible = da(q.g) && P.sicht.xyz(...q.g.c, q.g.r); B.zeichne(sS, P.kamera); },
		frei() { for (const q of liste) { netze.loesche(q.p); netze.frei(q.o.geometry); } netze.loesche(ecken); for (const w of wartet) { gl.deleteBuffer(w.puffer); gl.deleteSync(w.zaun); } gl.deleteFramebuffer(von); gl.deleteFramebuffer(nach); ziel.dispose(); mL.dispose(); mR.dispose(); A.dispose(); N_.dispose(); massBild.dispose(); farbe.dispose(); schatten.dispose(); } };
	return T;
}
