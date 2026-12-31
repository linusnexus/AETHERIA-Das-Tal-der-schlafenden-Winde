// Programme: B.stoff (freie Stoffe der Teile), B.weltstoff (Oberflaechen aus Shaders/Aether*.ush, je Stoff ein eigenes Programm), Vorabuebersetzung.
const FEST = ['kopf', 'rauschen', 'himmel', 'nebel', 'tiefe', 'viererfeld', 'schatten', 'werfer', 'lampen', 'licht', 'ecke', 'stoffbuch', 'pinsel'];
const BEIDSEITIG = new Set([10, 13, 15, 16, 17, 20, 21, 22, 23, 29, 100]);     // Netze ohne Rueckseite
export const DURCHSICHTIG = new Set([13, 15, 23, 100]);                         // Glas, Wasser, Effekte, Wasserfall: nach dem Festen
const LOCH = { 10: 'LOCH_TUCH', 14: 'LOCH_TUCH', 16: 'LOCH_LAUB' };              // Tuch, Papier, Laub lassen im Schatten ein Viertel Licht durch (glsl/werfer.glsl); mit defines DICHT nicht
const MASKE = new Set([16, 21, 25, 29]);                                        // Stoffe mit Loechern: Tiefe und Schatten brauchen das Muster

// Alle Funktionen einer .ush-Datei nach Namen
function funktionen(text) {
	const aus = new Map(), re = /^(?:float[234]?|void|AeSurf|int) (Ae\w+)\s*\(/gm; let m;
	while ((m = re.exec(text))) { let j = text.indexOf('{', m.index), t = 0; do { const c = text[j++]; if (c === '{') t++; else if (c === '}') t--; else if (c === '/' && text[j] === '/') j = text.indexOf('\n', j); } while (t && j < text.length); aus.set(m[1], text.slice(m.index, j)); re.lastIndex = j; }
	return aus;
}
// Zweige ueber die Stoffnummer schon hier entscheiden: ein Programm enthaelt nur seinen Stoff. Gemischte Bedingungen bleiben stehen, dort hilft die Konstante uMat
const block = (text, i) => { let t = 0, j = i; do { const c = text[j++]; if (c === '{') t++; else if (c === '}') t--; else if (c === '/' && text[j] === '/') j = text.indexOf('\n', j); } while (t && j < text.length); return j; }; // Ende des Blocks, der bei i mit { beginnt
export function schneide(text, T) {
	const kopf = /if \((T == \d+(?: \|\| T == \d+)*)\) \{/g; let m, aus = '', ab = 0;
	while ((m = kopf.exec(text))) {
		const kette = []; let i = m.index, rein = true, ende = i;
		for (;;) { // ganze Kette if .. else if .. else einsammeln
			const w = /^if \(((?:T == \d+(?: \|\| )?)+)\) \{/.exec(text.slice(i, i + 200)); let an = null, auf;
			if (w) { an = w[1].split('||').some(x => +x.replace(/\D/g, '') === T); auf = i + w[0].length - 1; } else if (text[i] === '{') { an = true; auf = i; } else { rein = false; break; }
			const zu = block(text, auf); kette.push([an, text.slice(auf + 1, zu - 1)]); ende = zu; const s = /^\s*else\s+/.exec(text.slice(zu, zu + 40)) || /^\s*else(?=\{)/.exec(text.slice(zu, zu + 40)); if (!s || !w) break; i = zu + s[0].length;
		}
		if (!rein) continue; const treffer = kette.find(k => k[0]); aus += text.slice(ab, m.index) + (treffer ? '{' + schneide(treffer[1], T) + '}' : '{}'); ab = ende; kopf.lastIndex = ende;
	}
	return aus + text.slice(ab);
}

export async function stoffe(B) {
	const { THREE, renderer } = B, baustein = new Map(), fn = new Map(), datei = {};
	const holen = async n => { if (!baustein.has(n)) baustein.set(n, await B.text(`bild/glsl/${n}.glsl`)); return baustein.get(n); };
	await Promise.all([...FEST.map(holen), ...['Common', 'Surface', 'Post'].map(async n => { datei['Aether' + n] = await B.text(`../Shaders/Aether${n}.ush`); for (const [k, v] of funktionen(datei['Aether' + n])) fn.set(k, v); })]);
	fn.set('AeSurf', /struct AeSurf \{[^}]*\};/.exec(datei.AetherSurface)[0]);
	// Was ein Teil anbieten kann, aber nicht muss: fehlt es in seinem Baustein, gilt diese einfache Fassung (glsl/licht.glsl bindet <ersatz> ein)
	const KANN = [['schatten', 'vec3 schattenlicht(vec3 ort, vec3 n)', 'return vec3(schatten(ort, n) * wolkenSchatten(ort));'], ['schatten', 'float lampenSchatten(vec3 lampe, vec3 ort, vec3 n)', 'return 1.0;'], ['lampen', 'vec3 streulicht(vec3 ort, vec3 n, float ao)', 'return umgebung(n.z) * (0.12 + 0.88 * ao);'], ['lampen', 'vec3 spiegelwelt(vec3 ort, vec3 R, vec3 himmel)', 'return himmel;']];
	baustein.set('ersatz', KANN.filter(([b, f]) => !baustein.get(b).includes(f.slice(0, f.indexOf('(') + 1))).map(([, f, k]) => `${f} { ${k} }`).join('\n'));

	// #include <name>: Baustein aus glsl/, einzelne Funktion Ae... oder eigener Text (extra). Jeder Baustein hoechstens einmal je Programm
	function einbinden(text, extra, war, wo) {
		return text.replace(/^[ \t]*#include <([\w./-]+)>.*$/gm, (_, n) => { if (war.has(n)) return ''; war.add(n); const t = extra?.[n] ?? baustein.get(n) ?? fn.get(n); if (t === undefined) throw Error(`${wo}: Baustein <${n}> fehlt (vorher in laden() mit await B.baustein('${n}') holen)`); return einbinden(t, extra, war, wo); });
	}
	const MISCHUNG = { fest: 'FEST', schein: 'SCHEIN', zusatz: 'ZUSATZ', verzerrung: 'VERZERRUNG', aufkleber: 'AUFKLEBER', mal: 'MAL', voll: 'VOLL', tiefe: 'NURTIEFE' };
	const VOLLBILD = `in vec3 position; out vec2 q; void main() { q = position.xy * 0.5 + 0.5; gl_Position = vec4(position.xy, 1.0, 1.0); }`;
	const alle = new Set();

	B.baustein = (n, text) => (typeof text !== 'string' ? holen(n) : baustein.set(n, text)); // mit text: eigener Wortlaut statt der Datei, fuer Grundfassungen aus einfach/ (in der Fabrik rufen); nur Text gilt, sonst waere bei liste.map(B.baustein) die Nummer der Wortlaut
	B.stoff = function stoff({ name = 'stoff', ecken, farbe, uniforms = {}, defines = {}, mischung = 'fest', seite = 'vorn', tiefe, bausteine, voll = !ecken }) {
		const wo = `Stoff «${name}»`, def = { [MISCHUNG[mischung] ?? 'SCHEIN']: 1, ...(voll ? { VOLL: 1 } : {}), ...(B.guete.glaettung ? { TEMPO: 1 } : {}), RAUSCH_N: B.guete.rauschen, RAUSCH_M: B.guete.rauschen >> 2, ...(B.guete.tafeln === false ? { OHNE_TAFEL: 1 } : {}), ...defines };
		const zeilen = Object.entries(def).filter(([, v]) => v !== false).map(([k, v]) => `#define ${k} ${v === true ? 1 : v}`).join('\n');
		const satz = (art, text) => { const war = new Set(); return `${zeilen}\n#define ${art} 1\n` + einbinden('#include <kopf>\n' + text, bausteine, war, wo); };
		const m = new THREE.RawShaderMaterial({ glslVersion: THREE.GLSL3, vertexShader: satz('ECKEN', ecken ?? VOLLBILD), fragmentShader: satz('FARBE', farbe ?? 'void main() {}'), side: voll ? THREE.DoubleSide : { vorn: THREE.BackSide, hinten: THREE.FrontSide, beide: THREE.DoubleSide }[seite] }); // BackSide: die Ansicht spiegelt, siehe VORN
		m.name = name; m.uniforms = Object.setPrototypeOf({ ...uniforms }, B.u); // gemeinsame Uniforms ueber die Vorfahrenkette: spaeter angemeldete gelten auch
		const t = tiefe ?? (voll ? 'aus' : mischung === 'fest' || mischung === 'tiefe' ? 'schreiben' : 'lesen'); m.depthTest = t !== 'aus'; m.depthWrite = t === 'schreiben'; m.depthFunc = t === 'gleich' ? THREE.EqualDepth : THREE.LessEqualDepth;
		if (mischung === 'tiefe') m.colorWrite = false;
		const mische = { schein: [THREE.OneFactor, THREE.OneMinusSrcAlphaFactor], aufkleber: [THREE.OneFactor, THREE.OneMinusSrcAlphaFactor], zusatz: [THREE.OneFactor, THREE.OneFactor], verzerrung: [THREE.OneFactor, THREE.OneFactor], mal: [THREE.DstColorFactor, THREE.ZeroFactor] }[mischung];
		if (mische) { m.blending = THREE.CustomBlending; m.blendEquation = THREE.AddEquation; [m.blendSrc, m.blendDst] = mische; [m.blendSrcAlpha, m.blendDstAlpha] = mischung === 'mal' ? [THREE.ZeroFactor, THREE.OneFactor] : mische; } else m.blending = THREE.NoBlending;
		alle.add(m); m.addEventListener('dispose', () => alle.delete(m)); return m;
	};
	// Stoffe vor dem ersten Bild uebersetzen, ohne den Reiter anzuhalten (KHR_parallel_shader_compile); melde(0..1)
	const klein = new THREE.BufferGeometry(); klein.setAttribute('position', new THREE.BufferAttribute(new Float32Array(9), 3));
	// Unter Windows braucht ein grosses Programm Sekunden und mehrere hundert MB, darum sind nie mehr als GLEICH auf einmal unterwegs: Hundert zugleich nehmen der Grafikseite des Browsers den Speicher
	const GLEICH = Math.min(8, Math.max(3, (globalThis.navigator?.hardwareConcurrency ?? 6) >> 1)), wartend = []; let unterwegs = 0; const frei = () => { unterwegs--; wartend.shift()?.(); };
	B.uebersetze = async (liste, melde) => { let fertig = 0; const alle = [...new Set(liste)]; await Promise.all(alle.map(async m => { if (unterwegs >= GLEICH) await new Promise(r => wartend.push(r)); unterwegs++; try { await uebersetzt([m]); } finally { frei(); } melde?.(++fertig / alle.length); })); };
	const uebersetzt = async liste => {
		const s = new THREE.Scene(), kamera = new THREE.Camera(); for (const m of liste) { const o = new THREE.Mesh(klein, m); o.frustumCulled = false; s.add(o); }
		B.tor?.uebersetzung(liste.map(m => m.name), true); renderer.compile(s, kamera); renderer.getContext().flush(); const offen = new Set(liste);
		while (offen.size) { if (B.gl.isContextLost()) throw Error('Die Grafikkarte ist weg'); for (const m of offen) { const p = renderer.properties.get(m).currentProgram; if (!p || p.isReady()) { offen.delete(m); B.tor?.uebersetzung([m.name], false); if (p && !B.gl.getProgramParameter(p.program, B.gl.LINK_STATUS)) { const g = p.program, l = B.gl.getAttachedShaders(g).map(x => B.gl.getShaderInfoLog(x)).join(' ').trim() || B.gl.getProgramInfoLog(g); B.fehler.push(`Stoff «${m.name}» übersetzt nicht: ${l.slice(0, 400)}`); } } } if (offen.size) await new Promise(r => setTimeout(r, 8)); }
	};

	// Welt: je Stoffnummer ein Programm. opt: art 'farbe' | 'tiefe' | 'schatten', instanz, ecke (eigener Text fuer <ecke>), bewegt (Lage je Instanz aus lageP, lageQ, vorP, vorQ, lageK), blende (Punktraster nach lageK.x). Eigene Stoffe eines Teils: B.weltstoffe.set(nummer, opt => B.stoff(...))
	B.weltstoffe = new Map(); const fertig = new Map();
	const WIND = new Set([10, 16, 17]), BLENDE = '\n#ifdef BLENDE\nin float vBlende;\n#endif', BLENDE_AB = '\n#ifdef BLENDE\n if (raster(gl_FragCoord.xy) >= vBlende) discard;\n#endif\n ';
	// Schlichte Stoffe (ohne Loecher, Wind, Lochmuster) teilen sich im Schatten ein Programm: was im selben Puffer liegt, geht dort in einen Aufruf
	const SCHLICHT = 99, EIGENSINN = new Set([14, 18]); B.schlicht = m => !MASKE.has(m) && !WIND.has(m) && !EIGENSINN.has(m) && !DURCHSICHTIG.has(m) && !LOCH[m] && !B.weltstoffe.has(m); B.SCHLICHT = SCHLICHT;
	B.weltstoff = function weltstoff(mat, opt = {}) {
		if (opt.art === 'schatten' && mat !== SCHLICHT && B.schlicht(mat)) return weltstoff(SCHLICHT, opt);
		const { art = 'farbe', instanz = false, ecke, bewegt = false, blende = false, gebiet = 0, defines: mehr = {} } = opt, defines = blende ? { BLENDE: 1, ...mehr } : mehr, k = [mat, art === 'schatten' && !MASKE.has(mat) && !WIND.has(mat) && !LOCH[mat] ? 'tiefe' : art, instanz, bewegt, ecke ?? '', JSON.stringify(defines), gebiet].join('|');
		if (fertig.has(k)) return fertig.get(k);
		const eigen = B.weltstoffe.get(mat)?.(opt); const m = eigen ?? B.stoff(weltquelle(mat, art, instanz, bewegt, ecke, defines, gebiet)); fertig.set(k, m); return m;
	};
	const GEBIETSBODEN = { 1: ['AeRoots', 'AeNebelGround'], 2: ['AeKuesteGround'], 3: ['AeGrasGround'], 4: ['AeRoots', 'AeDornGround'], 5: ['AeGlasGround'], 6: ['AeFrostGround'], 7: ['AeAshField'], 8: ['AeUhrGround'], 9: ['AeFleischGround'], 10: ['AeEinschlag', 'AeMondGround'] };
	function bodenmuster(text, gebiet, land) { // aus der Bodenfunktion nur, was dieses Programm zeichnet: 0 Grund, 1 bis 10 ein Gebiet, land false: Fels und Steine, die nie zum Land gehoeren
		let n = 0; let aus = text.replace(/if \(gebiet == (\d+)\)/g, (a, g) => { n++; return +g === gebiet ? a : 'if (false)'; }).replace(/if \(kruste > 0\.001/g, a => { n++; return gebiet === 7 ? a : 'if (false'; }); if (n < 11 || !aus.includes('bool land = uv.x > 900.0;')) throw Error('Bodenmuster: Gebiete nicht gefunden');
		for (let i; (i = aus.indexOf('if (false')) >= 0;) { const a = aus.indexOf(') {', i) + 2, z = block(aus, a); aus = `${aus.slice(0, i)}if (1 < 0) {}${aus.slice(z)}`; } // ganz heraus: seine Funktionen sind nicht eingebunden
		return land ? aus : aus.replace('bool land = uv.x > 900.0;', 'const bool land = false;');
	}
	function weltquelle(mat, art, instanz, bewegt, ecke, defines, gebiet = 0) {
		const nurTiefe = art !== 'farbe', maske = MASKE.has(mat), loch = art === 'schatten' && !defines.DICHT && LOCH[mat], T = mat;
		const ecken = `
const float uMat = ${mat.toFixed(1)};
#include <rauschen>
${schneide(fn.get('AeWindOffset'), T)}
#include <ecke>
#ifdef BEWEGT
in vec4 lageP, lageQ, vorP, vorQ, lageK; // je Instanz: Ort + Mass, Drehung; dasselbe im vorigen Bild; K.x Deckung im Punktraster
 #ifdef BLENDE
out float vBlende;
 #endif
#endif
out vec3 vOrt; out vec3 vNorm; out vec2 vUV; out vec4 vFarbe;
void main() { vec3 p, n; vec2 t; vec4 c; ecke(p, n, t, c);
#ifdef BEWEGT
 vec3 vor = drehe(vorQ, p * vorP.w) + vorP.xyz; p = drehe(lageQ, p * lageP.w) + lageP.xyz; n = drehe(lageQ, n);
 #ifdef BLENDE
 vBlende = lageK.x;
 #endif
#else
 vec3 vor = p;
#endif
 ${WIND.has(mat) ? 'vec3 w = AeWindOffset(uMat, p, c.a, uWind.xy, uWind.z, uZeit, uDruck[0], uKoerper); p += w; vor += w;' : ''}
 vOrt = p; vNorm = n; vUV = t; vFarbe = c; weg(p, vor); gl_Position = clip(p); }`;
		const grund = mat < 2, flaeche = `
${grund ? `#define AE_GEBIET ${gebiet}` : ''}
const float uMat = ${mat.toFixed(1)}; const int uT = ${mat};
#include <AeSurf>
#include <AeTint>
#include <AeWood>
${gebiet || mat === 24 ? '#include <AeBasalt>' : ''}
${(GEBIETSBODEN[gebiet] ?? []).map(n => `#include <${n}>`).join('\n')}
${grund ? bodenmuster(schneide(fn.get('AeSurface'), T), gebiet, mat === 0) : schneide(fn.get('AeSurface'), T)}
in vec3 vOrt; in vec3 vNorm; in vec2 vUV; in vec4 vFarbe;`;
		if (nurTiefe) return { name: `welt ${mat} ${art}${instanz ? ' instanz' : ''}`, ecken, mischung: 'tiefe', seite: art === 'tiefe' && !BEIDSEITIG.has(mat) ? 'vorn' : 'beide', /* wie die Farbe: sonst blieben Rueckseiten, die durch eine Naht scheinen, schwarz */ defines: { ...(instanz ? { INSTANZ: 1 } : {}), ...(bewegt ? { BEWEGT: 1 } : {}), TEMPO: false, ...defines }, bausteine: ecke ? { ecke } : undefined,
			farbe: !maske && !(mat === 18) && !defines.BLENDE && !loch ? undefined : `#include <rauschen>\n${loch ? '#include <werfer>\n' : ''}${flaeche}${BLENDE}
void main() { ${BLENDE_AB}
 ${loch ? `if (schattenLoch(${loch}, vOrt)) discard;` : ''}
 ${mat === 29 ? 'vec2 f = floor((vUV + 2.0) * 0.25); if (f.x < 0.5 || (f.x > 4.5 && f.y > 1.5)) discard;' : ''}
 ${mat === 25 || !maske ? '' : 'if (AeSurface(uMat, vOrt, vec3(0.0, 0.0, 1.0), vUV, vFarbe, uZeit, 0.0, 0.0, vec3(0.0, 0.0, 1.0)).Opacity < 0.5) discard;'}
 ${art === 'tiefe' && (mat === 16 || mat === 18) ? `if (${mat === 18 ? 'vOrt.z > uSchneise.z + 1.6 && ' : ''}AeSight(vOrt, uAuge, uSchneise, gl_FragCoord.xy) < 0.5) discard;` : ''} }` };
		const wende = [10, 13, 20, 21].includes(mat) ? 'if (!VORN) n = -n;' : '', merk = mat === 16 || mat === 17 ? 'MERK_OHNE_TUSCHE' : mat === 22 ? 'MERK_LEUCHTET' : '0', glas = mat === 13;
		return { name: `welt ${mat}${gebiet ? ' gebiet ' + gebiet : ''}${instanz ? ' instanz' : ''}`, ecken, seite: BEIDSEITIG.has(mat) ? 'beide' : 'vorn', mischung: glas ? 'schein' : 'fest', defines: { ...(instanz ? { INSTANZ: 1 } : {}), ...(bewegt ? { BEWEGT: 1 } : {}), ...defines }, bausteine: ecke ? { ecke } : undefined, farbe: `
#include <licht>
#include <nebel>
${flaeche}
${mat === 25 ? schneide(fn.get('AeCloud'), T) : ''}
#include <AeSleep>${BLENDE}
Surf ausWelt(AeSurf a, vec3 n) { Surf s = surf(); s.c = a.Base; s.n = n; s.rau = a.Rough; s.metall = a.Metal; s.glut = a.Emis; s.ao = a.AO; s.klar = a.Trans; s.durch = a.Thru; s.glanz = a.Spec; s.a = a.Opacity; return s; }
void main() { ${BLENDE_AB}vec3 V = normalize(uAuge - vOrt), n = normalize(vNorm); ${wende} vec3 glatt = n; AeSurf a;
 ${mat === 16 || mat === 18 ? `if (${mat === 18 ? 'vOrt.z > uSchneise.z + 1.6 && ' : ''}AeSight(vOrt, uAuge, uSchneise, gl_FragCoord.xy) < 0.5) discard;` : ''}
 ${mat === 25 ? `if (vFarbe.r > 0.99) { a = AeCloud(vOrt, n, vFarbe, uZeit); if (a.Opacity < 0.5) discard; fest(nebel(beleuchteMit(ausWelt(a, n), vOrt, V, 1.0), vOrt), n, 25.0, MERK_OHNE_TUSCHE); return; }` : ''}
 a = AeSurface(uMat, vOrt, n, vUV, vFarbe, uZeit, uNass, uNacht, V); AeSleep(uMat, vOrt, uWelt, uZeit, a.Base, a.Emis);
#ifndef BEWEGT /* was jemand traegt, brennt weiter */
 if (uLichter.w < 1.0) { float hd = vOrt.z - uLichter.z, hw = (hd + 1.5) / 2.2; a.Emis *= mix(1.0, mix(pow(uLichter.w, 1.5), 1.0, 1.0 - smoothstep(-2.5, 1.5, hd)) + 0.9 * exp(-hw * hw), 1.0 - smoothstep(78.0, 92.0, distance(vOrt.xy, uLichter.xy))); }
#endif
 ${maske ? 'if (a.Opacity < 0.5) discard;' : ''}
 ${mat === 24 && instanz ? `if (vOrt.y > 550.0 && vOrt.z > -460.0 && vOrt.z < -380.0) { // Tintenarchiv: ab etwa 60 m fliessen die Buecher einer Reihe zu einem ruhigen Verlauf zusammen, sonst flimmern sie
  float weit = smoothstep(42.0, 82.0, length(vOrt - uAuge)), reihe = floor((vOrt.z + 440.35) * 0.889), laengs = vOrt.x * 0.23 + vOrt.y * 0.19 + reihe * 1.9; vec3 ruhe = mix(vec3(0.175, 0.062, 0.036), vec3(0.070, 0.098, 0.076), smoothstep(-0.7, 0.7, sin(laengs))) * (0.95 + 0.50 * sin(laengs * 0.61 + 2.0 * reihe)); a.Base = mix(a.Base, ruhe, 0.80 * weit); a.Spec *= 1.0 - weit; a.Rough = mix(a.Rough, 0.95, weit); a.AO = mix(a.AO, 0.9, weit); }` : ''}
 ${mat < 16 || mat === 24 ? `${mat === 24 ? 'if (vUV.x > 50.0) ' : ''}{ vec3 px = dFdx(vOrt), py = dFdy(vOrt); float hx = dFdx(a.Height), hy = dFdy(a.Height); vec3 r1 = cross(py, n), r2 = cross(n, px); float det = dot(px, r1); vec3 g = sign(det) * (hx * r1 + hy * r2); g *= min(1.0, 0.8 * abs(det) / max(length(g), 1e-9)); float fern = AeStep(60.0, 8.0, dot(vOrt - uAuge, uVorn)); vec3 b = abs(det) * n - g; if (dot(b, b) > 1e-20) n = normalize(mix(n, normalize(b), fern)); }` : ''}
 vec3 c = nebel(beleuchte(ausWelt(a, n), vOrt, V), vOrt); ${glas ? 'o = vec4(c * a.Opacity, a.Opacity);' : `fest(c, glatt, ${mat.toFixed(1)}, ${merk});`} }` };
	}
	B.stoffzahl = () => alle.size; B.alleStoffe = alle; B.ush = fn;
	B.BEIDSEITIG = BEIDSEITIG; B.DURCHSICHTIG = DURCHSICHTIG; B.MASKE = MASKE;

	// Rauschtafel: vier Eckwerte je Zelle, gleiche Zahlen wie AeHash fuer Zellen von -n/2 bis n/2
	{ const n = B.guete.rauschen, h = new Uint8Array(n * n), d = new Uint8Array(n * n * 4), um = i => (i < n / 2 ? i : i - n);
		for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { let x = (Math.imul(um(i), 0x9E3779B1) + Math.imul(um(j), 0x85EBCA77) + 0x27D4EB2F) >>> 0; x ^= x >>> 15; x = Math.imul(x, 0x2C1B3C6D); x ^= x >>> 12; x = Math.imul(x, 0x297A2D39); x ^= x >>> 15; h[j * n + i] = (x >>> 24); }
		for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const a = (i + 1) % n, b = ((j + 1) % n) * n, k = (j * n + i) * 4; d[k] = h[j * n + i]; d[k + 1] = h[j * n + a]; d[k + 2] = h[b + i]; d[k + 3] = h[b + a]; }
		const t = new THREE.DataTexture(d, n, n, THREE.RGBAFormat, THREE.UnsignedByteType); t.minFilter = t.magFilter = THREE.NearestFilter; t.generateMipmaps = false; t.needsUpdate = true; B.u.uRauschen = { value: t }; }
	// Raeumliche Rauschtafel, auf der Karte gerechnet: gleiche Zahlen wie AeHash3 fuer Zellen von -n/2 bis n/2
	{ const n = B.guete.rauschen >> 2, rt = new THREE.WebGL3DRenderTarget(n, n, n, { type: THREE.UnsignedShortType, format: THREE.RGBAIntegerFormat, internalFormat: 'RGBA16UI', minFilter: THREE.NearestFilter, magFilter: THREE.NearestFilter, depthBuffer: false, generateMipmaps: false }), lage = { value: 0 };
		const m = B.stoff({ name: 'rauschkoerper', mischung: 'voll', defines: { GANZZAHL: 1 }, uniforms: { uLage: lage }, farbe: `#include <AeMix>
#include <AeHash3>
#define float3 vec3
uniform int uLage; int um(int i) { i &= ${n - 1}; return i < ${n / 2} ? i : i - ${n}; }
uint h(ivec3 c) { return uint(AeHash3(vec3(float(um(c.x)), float(um(c.y)), float(um(c.z)))) * 256.0); }
void main() { ivec3 c = ivec3(ivec2(gl_FragCoord.xy), uLage); o = uvec4(h(c) | h(c + ivec3(0, 0, 1)) << 8u, h(c + ivec3(1, 0, 0)) | h(c + ivec3(1, 0, 1)) << 8u, h(c + ivec3(0, 1, 0)) | h(c + ivec3(0, 1, 1)) << 8u, h(c + ivec3(1, 1, 0)) | h(c + ivec3(1)) << 8u); }`.replace(/^#include <AeMix>/, '#define float3 vec3\n#include <AeMix>').replace('#define float3 vec3\nuniform', 'uniform') });
		for (let k = 0; k < n; k++) { lage.value = k; m.uniformsNeedUpdate = true; renderer.setRenderTarget(rt, k); B.quad(m); if (k % 16 === 15) await B.tor?.luft(); } renderer.setRenderTarget(null); m.dispose(); rt.texture.isRenderTargetTexture = true; B.u.uRauschen3 = { value: rt.texture }; B.rauschkoerper = rt; }
}
