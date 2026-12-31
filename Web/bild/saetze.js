// Effektsaetze: laedt Web/bild/fx/<name>.glsl bei Bedarf und baut je Zeichnung ein kleines eigenes Programm (nur die Funktionen, die sie wirklich ruft).
// So uebersetzt keine Karte einen Riesen mit 31 Zweigen, und 47 Saetze kosten nur, was gerade gebraucht wird.
import { tafeln } from './tafeln.js';

// Funktionen auf oberster Ebene, jede beginnt am Zeilenanfang. Ueberladene Namen gehoeren zusammen
function teile(text) {
	const aus = [], re = /^(?:highp |lowp |mediump )?(?:void|bool|int|uint|float|[biu]?vec[234]|mat[234]|[A-Z]\w*) (\w+)\s*\(([^;{}]*)\)\s*\{/gm; let m;
	while ((m = re.exec(text))) { let j = re.lastIndex, t = 1; while (t && j < text.length) { const c = text[j++]; if (c === '/' && text[j] === '/') { j = text.indexOf('\n', j); if (j < 0) j = text.length; } else if (c === '{') t++; else if (c === '}') t--; } aus.push({ name: m[1], a: m.index, b: j, koerper: text.slice(m.index, j) }); re.lastIndex = j; }
	return aus;
}
// Entfernt alles, was von den Wurzeln aus nicht gerufen wird. Reihenfolge und Praeprozessor bleiben
// Schattenabfrage im Eckenshader: dort gibt es weder Bildpunkt noch Ableitungen
export const fuerEcken = t => t.replace(/^[ \t]*#include <viererfeld>.*$/m, 'vec2 viererPlatz() { return vec2(0.0); } float viererMittel(float v, vec2 q) { return v; }').replace(/\buSchQ\b/g, 'vec3(2.0)').replace(/gl_FragCoord/g, 'vec4(0.5)').replace(/\braster\([^()]*(?:\([^()]*\)[^()]*)*\)/g, '0.5').replace(/\b(?:dFd[xy]|fwidth)\(/g, '0.0 * (');
export function schlank(text, wurzeln) {
	const fn = teile(text), nach = new Map(); for (const f of fn) { if (!nach.has(f.name)) nach.set(f.name, []); nach.get(f.name).push(f); }
	const noetig = new Set(), offen = [...wurzeln]; while (offen.length) { const n = offen.pop(); if (noetig.has(n) || !nach.has(n)) continue; noetig.add(n); for (const f of nach.get(n)) for (const w of f.koerper.matchAll(/\b[A-Za-z_]\w*(?=\s*\()/g)) if (!noetig.has(w[0])) offen.push(w[0]); }
	let o = '', ab = 0; for (const f of fn) { if (noetig.has(f.name)) continue; o += text.slice(ab, f.a); ab = f.b; } return o + text.slice(ab);
}
// Aus «switch (id) { case 3: … }» in look, mote, bend oder lift nur den einen Fall behalten
export function fall(text, name, id) {
	const f = teile(text).find(x => x.name === name); if (!f) return text; const s = /switch\s*\(\s*id\s*\)\s*\{/.exec(f.koerper); if (!s) return text; const k = f.koerper; let j = s.index + s[0].length, t = 1; const marken = [];
	while (t && j < k.length) { const c = k[j]; if (c === '/' && k[j + 1] === '/') { j = k.indexOf('\n', j); continue; } if (c === '{') t++; else if (c === '}') t--; else if (t === 1) { const m = /^(?:case\s+(\d+)|default)\s*:/.exec(k.slice(j, j + 24)); if (m && !/\w/.test(k[j - 1])) { marken.push({ id: m[1] === undefined ? -1 : +m[1], a: j, b: j + m[0].length }); j += m[0].length; continue; } } j++; }
	const ende = j - 1; let i = marken.findIndex(m => m.id === id); if (i < 0) i = marken.findIndex(m => m.id < 0); if (i < 0) return text; let e = i; while (e + 1 < marken.length && !k.slice(marken[e].b, marken[e + 1].a).trim()) e++; const block = k.slice(marken[e].b, marken[e + 1]?.a ?? ende).replace(/\bbreak\s*;\s*$/, '');
	return text.slice(0, f.a) + k.slice(0, s.index) + '{' + block + '}' + k.slice(ende + 1) + text.slice(f.b);
}

export function saetze(B) {
	if (B.fx) return B.fx; const { THREE } = B, arten = new Map(), saetze_ = new Map(), offen = new Set(), gewarnt = new Set(); let gemeinsam = '', schattenecke = '', geladen;
	const S = B.fx = { arten, saetze: saetze_, offen, fehler: [] };
	const lampen = Array.from({ length: 24 }, () => new THREE.Vector4()); B.u.uFxLampe = { value: lampen }; B.u.uFxLampen = { value: 0 };
	// Arten von Programmen: funken, formen, spuren melden sie an. { ecken, farbe, wurzel: 'look' | 'mote' | 'bend' | Funktion aus text, eckwurzeln, text, mischung, seite, tiefe, defines, lift }
	S.art = (name, d) => { arten.set(name, d); };
	S.laden = melde => geladen ??= (async () => { const t = await Promise.all(['pinsel', 'bilder', 'teilchen'].map(n => B.baustein(n))); gemeinsam = t.join('\n'); schattenecke = fuerEcken(await B.baustein('schatten')); B.baustein('schattenecke', schattenecke); Object.assign(B.u, await tafeln(B, w => melde?.(w * .6))); await S.hol(0).ruht; melde?.(1); })();
	const wart = p => { offen.add(p); p.finally(() => offen.delete(p)); return p; };
	S.warte = async () => { while (offen.size) await Promise.all([...offen]); };
	// Satz nach Nummer. Fehlt die Datei noch, springt «allgemein» ein, damit nie ein Loch im Bild ist
	S.hol = nr => { let s = saetze_.get(nr); if (s) return s; const name = B.quelle.saetze?.[nr] ?? (nr ? null : 'allgemein'); s = { nr, name, text: null, programme: new Map(), ersatz: false }; saetze_.set(nr, s);
		s.ruht = wart((name ? B.text(`bild/fx/${name}.glsl`) : Promise.reject(Error(`Satz ${nr} unbekannt`))).then(t => { s.text = t; }, async e => { if (!gewarnt.has(nr)) { gewarnt.add(nr); console.info(`Effektsatz «${name ?? nr}» fehlt, «allgemein» springt ein (${e.message})`); } s.ersatz = true; s.text = await B.text('bild/fx/allgemein.glsl'); })); return s; };
	S.vorladen = namen => { for (const n of namen) { const nr = typeof n === 'number' ? n : B.quelle.saetze?.indexOf(n) ?? -1; if (nr >= 0) S.hol(nr); } };
	// Programm fuer (Satz, Art, Bild); null, solange es noch uebersetzt. Bild -1: alle Faelle in einem Programm
	S.programm = (nr, art, bild) => { const s = S.hol(nr), k = art + '|' + bild; let p = s.programme.get(k); if (p) return p.fertig ? p.stoff : null; if (s.text === null) return null; p = { fertig: false, stoff: null }; s.programme.set(k, p); const d = arten.get(art); if (!d) return null;
		try { const m = S.bau(s.text, art, bild, `${s.name ?? nr}.${art}${bild < 0 ? '' : '.' + bild}`); p.stoff = m; if (m) wart(B.uebersetze([m]).then(() => { const g = B.renderer.properties.get(m).currentProgram, x = g?.diagnostics; if (x && !x.runnable) { S.fehler.push(m.name); p.kaputt = true; } p.fertig = !p.kaputt; }, e => { S.fehler.push(`${m.name}: ${e.message}`); p.kaputt = true; })); else p.fertig = true; } catch (e) { S.fehler.push(`${s.name}: ${e.message}`); console.error('Effektsatz', s.name, e); p.kaputt = true; } return null; };
	S.bau = (text, art, bild, name) => { const d = arten.get(art), hebt = /#define\s+FX_LIFT\b/.test(text) && d.lift; let t = text; if (d.wurzel === 'bend' && !/#define\s+FX_BEND\b/.test(t)) return S.bau(S.hol(0).text, art, 0, name + ' (allgemein)'); if (bild >= 0) for (const w of ['look', 'mote', 'bend', 'lift']) t = fall(t, w, bild);
		const alles = gemeinsam + '\n' + t + '\n' + (d.text ?? ''), kern = schlank(alles, [d.wurzel, ...(d.wurzeln ?? [])]), ecke = d.eckwurzeln || hebt ? schlank(alles, [...(d.eckwurzeln ?? []), ...(hebt ? ['lift'] : [])]) : '';
		return B.stoff({ name, ecken: d.ecken, farbe: d.farbe, mischung: d.mischung ?? 'schein', seite: d.seite ?? 'beide', tiefe: d.tiefe ?? 'aus', uniforms: d.uniforms ?? {}, defines: { FX_BILD: bild, ...(d.defines ?? {}), ...(hebt ? { FX_HEBT: 1 } : {}) }, bausteine: { fx: kern, fxecke: ecke, schattenecke } }); };
	// Je Bild: die staerksten Lichter fuer Rauch, Staub und Eis
	const wahl = []; S.licht = F => { if (S.bild === F.nr) return; S.bild = F.nr; const l = F.liste('lamp'), [x, y, z] = F.kopf.eye, s = l.stride >> 2; wahl.length = 0; for (let i = 0; i < l.n; i++) { const o = i * s, r = l.f32[o + 3], p = l.f32[o + 7] * Math.max(l.f32[o + 4], l.f32[o + 5], l.f32[o + 6]); if (p < .02) continue; const d = Math.hypot(l.f32[o] - x, l.f32[o + 1] - y, l.f32[o + 2] - z); wahl.push([p * r * (1 + (l.f32[o + 8] || 0) * .3) / (6 + Math.max(0, d - r)), o]); } wahl.sort((a, b) => b[0] - a[0]); const n = Math.min(12, wahl.length); for (let i = 0; i < n; i++) { const o = wahl[i][1], f = l.f32, k = f[o + 7]; lampen[i * 2].set(f[o], f[o + 1], f[o + 2], f[o + 3]); lampen[i * 2 + 1].set(f[o + 4] * k, f[o + 5] * k, f[o + 6] * k, 0); } B.u.uFxLampen.value = n; };
	return S;
}

// Ring auf der Grafikkarte: Datensaetze liegen unveraendert aus dem Kern in einer Textur aus ganzen Zahlen (kein Umrechnen, keine NaN-Falle bei Farben)
export class Ring {
	constructor(B, platz, texel, jeZeile = 256) { const { THREE } = B; this.B = B; this.t = texel; this.z = jeZeile; this.n = Math.ceil(platz / jeZeile) * jeZeile; this.w = texel * 4; this.u32 = new Uint32Array(this.n * this.w); this.f32 = new Float32Array(this.u32.buffer); const h = this.n / jeZeile; this.b = jeZeile * texel; this.bild = new THREE.DataTexture(this.u32, this.b, h, THREE.RGBAIntegerFormat, THREE.UnsignedIntType); this.bild.minFilter = this.bild.magFilter = THREE.NearestFilter; this.bild.generateMipmaps = false; this.bild.unpackAlignment = 4; this.bild.needsUpdate = true; B.renderer.initTexture(this.bild); this.kopf = 0; }
	// schreibt n Saetze ab Platz k, zeilenweise auf die Karte
	hoch(k, n) { const { gl, renderer } = this.B, st = renderer.state; st.activeTexture(gl.TEXTURE0); st.bindTexture(gl.TEXTURE_2D, renderer.properties.get(this.bild).__webglTexture); st.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); st.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false); st.pixelStorei(gl.UNPACK_ALIGNMENT, 4); st.pixelStorei(gl.UNPACK_ROW_LENGTH, 0); st.pixelStorei(gl.UNPACK_SKIP_PIXELS, 0); st.pixelStorei(gl.UNPACK_SKIP_ROWS, 0); while (n > 0) { const z = k / this.z | 0, s = k - z * this.z, ganz = s === 0 && n >= this.z, m = ganz ? n - n % this.z : Math.min(n, this.z - s), h = ganz ? m / this.z : 1; gl.texSubImage2D(gl.TEXTURE_2D, 0, s * this.t, z, (ganz ? this.z : m) * this.t, h, gl.RGBA_INTEGER, gl.UNSIGNED_INT, this.u32, k * this.w); k += m; n -= m; } }
	frei() { this.bild.dispose(); }
}
// Vorspann der Eckenshader: liest Datensaetze aus einem Ring
// Dunst fuer vormultiplizierte Farben, nur ueber den Vertrag (nebelNur). a gegen 0 heisst reines Licht: es wird schwaecher, bekommt aber keinen Dunst dazu
export const FERNE = `vec4 inDunst(vec4 e, vec3 ort) { float a = max(e.a, 1e-4); return vec4(nebelNur(e.rgb / a, ort) * a, e.a); }`;
export const LIES = `uniform highp usampler2D uSaetze; uniform int uSatzTexel, uSatzZeile;
uvec4 satz_(int nr, int k) { return texelFetch(uSaetze, ivec2((nr % uSatzZeile) * uSatzTexel + k, nr / uSatzZeile), 0); }
float alter(float t0) { float a = uUhr - t0; return a < -2048.0 ? a + 4096.0 : a > 2048.0 ? a - 4096.0 : a; }`;
// Datensatz lesen und Zeit: k 0..1 im Leben, gross Groesse jetzt, schwund Deckung am Ende
export const FORM = `
${LIES}
struct Gestalt { vec3 p, d, u; float t0, leben, dreh, s0, s1, w, weich, glow, kurve; vec4 c0, c1, arg; int form, bild, merk; float saat; bool halt; float alt, k, gross, schwund; };
float kurve_(float k, float e) { return e > 0.0 ? 1.0 - pow(1.0 - k, 1.0 + 2.0 * e) : e < 0.0 ? pow(k, 1.0 - 2.0 * e) : k; } // 0 gerade, 1 schnell hinaus, -1 langsam los
Gestalt form_(uint welche) { int nr = int(welche & 0x3FFFFFFFu); uvec4 a = satz_(nr, 0), b = satz_(nr, 1), c = satz_(nr, 2), e = satz_(nr, 4), f = satz_(nr, 5); vec4 g = uintBitsToFloat(satz_(nr, 3)); Gestalt o; o.p = uintBitsToFloat(a.xyz); o.t0 = uintBitsToFloat(a.w); o.d = uintBitsToFloat(b.xyz); o.leben = max(uintBitsToFloat(b.w), 1e-3); o.u = uintBitsToFloat(c.xyz); o.dreh = uintBitsToFloat(c.w); o.s0 = g.x; o.s1 = g.y; o.w = g.z; o.weich = g.w;
 o.c0 = farbe32(e.x); o.c1 = farbe32(e.y); o.glow = uintBitsToFloat(e.z); o.form = int(e.w & 255u); o.bild = int((e.w >> 8) & 255u); o.saat = float(e.w >> 24) / 255.0; o.merk = int(f.x); o.kurve = uintBitsToFloat(f.y); o.arg = vec4(uintBitsToFloat(f.zw), uintBitsToFloat(satz_(nr, 6).xy)); o.halt = (welche >> 31) != 0u;
 if (o.halt) { o.alt = 0.0; o.k = clamp(o.t0, 0.0, 1.0); o.schwund = 1.0; } else { o.alt = alter(o.t0); o.k = clamp(o.alt / o.leben, 0.0, 1.0); float nach = (o.merk & 16) != 0 ? min(o.leben * 0.5, 8.0) : 0.0; o.schwund = nach > 0.0 ? 1.0 - smoothstep(0.0, nach, o.alt - o.leben) : 1.0 - smoothstep(o.form == 10 ? 0.80 : 0.93, 1.0, o.k); if (o.alt < 0.0) o.schwund = 0.0; }
 o.gross = mix(o.s0, o.s1, kurve_(o.k, o.kurve)); return o; }
void achsen(vec3 d, vec3 u, float w, out vec3 D, out vec3 U, out vec3 W) { float l = length(d); D = l > 1e-5 ? d / l : vec3(0.0, 0.0, 1.0); U = u - D * dot(u, D); if (dot(U, U) < 1e-5) U = abs(D.x) < 0.8 ? vec3(1.0, 0.0, 0.0) - D * D.x : vec3(0.0, 1.0, 0.0) - D * D.y; U = normalize(U); W = cross(D, U); float c = cos(w), s = sin(w); vec3 a = U * c + W * s; W = W * c - U * s; U = a; }
`;
