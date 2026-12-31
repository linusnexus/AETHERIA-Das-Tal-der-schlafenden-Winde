// Zeichner: gemeinsame Mittel (B), Ziele, Kamera, Reihenfolge eines Bildes. Vertrag: Docs/Web-Aufbau.md. Die Teile liegen je in einer Datei und kennen sich nur ueber B.
import { schonend } from './schonend.js';
import * as THREE from 'three';
import { stoffe } from './stoffe.js';
import { gebiete } from './gebiete.js';
import { netzwerk } from './netz.js';
import { messer, bildspeicher } from './messer.js';

// Reihenfolge, in der die Teile innerhalb eines Schrittes zeichnen
export const TEILE = ['welt', 'fluss', 'koerper', 'pflanzen', 'land', 'dorf', 'wasser', 'formen', 'spuren', 'funken', 'zeichen', 'lampen', 'schatten', 'himmel', 'nach'];
// Guete: Teile lesen ihre Felder aus B.guete und duerfen eigene ergaenzen (hier eintragen). massstab: innere Aufloesung, schatten: Kantenlaenge des nahen Feldes, gras: Anteil der Halme und Blumen, haare: Lagen im Fell (1 sind 14, 0 glatte Haut)
// nah: so viele Meter um das Auge stehen Wiese, Stauden, Steine und Baeume auf jeder Stufe voll da. Gespart wird erst dahinter (gras, weite)
export const GUETE = {
	voll: { stufe: 'voll', massstab: 1, rauschen: 512, tafeln: true, glaettung: true, vorab: true, schatten: 4096, licht: 6, ao: true, gras: 1, weite: 1, nah: 50, haare: 1, teilchen: 1 },
	hoch: { stufe: 'hoch', massstab: 1, rauschen: 512, tafeln: true, glaettung: true, vorab: true, schatten: 3072, licht: 6, ao: true, gras: .75, weite: .85, nah: 50, haare: .7, teilchen: .8 },
	mittel: { stufe: 'mittel', massstab: .8, rauschen: 256, tafeln: true, glaettung: true, vorab: true, schatten: 2048, licht: 5, ao: false, gras: .5, weite: .7, nah: 50, haare: .4, teilchen: .6 },
	leicht: { stufe: 'leicht', massstab: .66, rauschen: 256, tafeln: true, glaettung: false, vorab: false, schatten: 1536, licht: 4, ao: false, gras: .3, weite: .5, nah: 30, haare: 0, teilchen: .4 },
};
// Noch unter «leicht», steht in keinem Menue: fuer Geraete, denen der Browser die Grafikkarte auch bei «leicht» entzogen hat (Web/spiel.js, rette)
export const SPARSAM = { ...GUETE.leicht, massstab: .5, schatten: 1024, licht: 3, gras: .15, weite: .35, nah: 15, teilchen: .25 };
const NAH = .1, FERN = 2600, NACH_WELT = new Set(['welt', 'pflanzen', 'wasser']);
// Die Dateien aller Teile schon holen, nebenher zum Kern
export const holeTeile = (teile = TEILE) => Promise.all(teile.map(n => import(`./${n}.js`)));

// Damit die Karte schon uebersetzt, waehrend der Kern im Hauptfaden noch die Welt baut, darf der Zeichner vor der Welt beginnen: spaeter ist das Versprechen, dass quelle.welt und die Schalter der Guete stehen; angestossen()
// meldet, dass alles unterwegs ist, was ohne Welt geht (erst dann den Hauptfaden belegen); heize nennt Haeute, deren Programme gleich mit entstehen. Ein Teil, das zum Laden die Welt braucht, steht in NACH_WELT und kann in frueh() vorarbeiten
// zeichner(o): { B, bild(), groesse(b, h), frei(), zahlen(), stand }. bild() liefert false, solange nichts gezeichnet werden kann.
// Verliert der Browser die Grafikkarte (zu viel Last, Treiber, Ruhezustand), auch mitten im Aufbau, ist stand 'verloren' und beiVerlust(grund) kommt einmal. Danach baut sich alles aus der Quelle neu auf, sobald der Browser sie zurueckgibt: beiRueckkehr().
// Mit selbst: true kuemmert sich der Rufer darum (neue Leinwand, neuer Zeichner): Oft gibt der Browser die alte Leinwand nie zurueck. vorschlag(stufe) wird hoechstens einmal gerufen, wenn das Bild ueber Sekunden zu langsam ist; still gesenkt wird nie.
export async function zeichner(o) {
	let innen = null, gross = null, weg = false, bau = null, vor = 0, langsam = 0, gefragt = false; const L = o.leinwand;
	let verloren = false, grund = '', tor = null; const neu = async () => { verloren = false; let z; try { z = await baue({ ...o, lebt: t => { tor = t; } }); } catch (e) { if (verloren) return; throw e; } /* ohne Grafikkarte scheitert der Aufbau irgendwo, das ist dann kein eigener Fehler */ if (weg) { z.frei(); return; } if (verloren) { z.vergessen(); return; } innen = z; if (gross) z.groesse(...gross); };
	L.addEventListener('webglcontextlost', e => { e.preventDefault(); if (weg) return; verloren = true; grund = [e.statusMessage, tor?.lage()].filter(Boolean).join('; '); innen?.vergessen(); innen = null; o.beiVerlust?.(grund); });
	if (!o.selbst) L.addEventListener('webglcontextrestored', () => { if (weg) return; bau = (bau ?? Promise.resolve()).catch(() => {}).then(neu).then(() => { if (innen) o.beiRueckkehr?.(); }).catch(e => { console.error('Zeichner kam nicht zurück:', e); o.beiFehler?.(e); }); });
	await neu();
	const stufen = Object.keys(GUETE), stufe = () => (typeof (o.guete ?? 'voll') === 'string' ? o.guete ?? 'voll' : o.guete.stufe ?? 'voll');
	const tempo = () => { const t = performance.now(), d = t - vor; vor = t; if (gefragt || !o.vorschlag || d > 400) return; langsam = Math.max(0, langsam + (d > 24 ? d : -2 * d)); if (langsam > 6000) { gefragt = true; const n = stufen[stufen.indexOf(stufe()) + 1]; if (n) o.vorschlag(n); } };
	return { get B() { return innen?.B; }, get stand() { return weg ? 'frei' : innen ? 'bereit' : 'verloren'; }, bild() { if (!innen) return false; tempo(); return innen.bild(); }, get tor() { return tor; }, async anlauf(melde) { await innen?.anlauf(melde); }, groesse(b, h) { gross = [b, h]; innen?.groesse(b, h); }, frei() { weg = true; innen?.frei(); innen = null; }, zahlen: () => innen?.zahlen() ?? { aufrufe: 0, dreiecke: 0, programme: 0, texturen: 0, puffer: 0, stoffe: 0, fehler: [] } };
}

async function baue({ leinwand, quelle, guete = 'voll', adresse, teile = TEILE, ersatz = {}, melde, messen = false, spaeter, angestossen, heize = [], lebt } = {}) {
	const G = typeof guete === 'string' ? { ...GUETE[guete] } : { ...GUETE.voll, ...guete }; G.schalen ??= Math.round(14 * G.haare);
	const wurzel = new URL('../', import.meta.url), pfad = adresse ?? (p => new URL(p, wurzel).href);
	const renderer = new THREE.WebGLRenderer({ canvas: leinwand, antialias: false, alpha: false, depth: false, stencil: false, powerPreference: 'high-performance', preserveDrawingBuffer: false });
	renderer.setPixelRatio(1); renderer.autoClear = false; renderer.sortObjects = false; renderer.shadowMap.enabled = false; renderer.info.autoReset = false; renderer.outputColorSpace = THREE.LinearSRGBColorSpace;
	const gl = renderer.getContext(), V2 = () => new THREE.Vector2(), V3 = (...a) => new THREE.Vector3(...a), V4 = (...a) => new THREE.Vector4(...a), M4 = () => new THREE.Matrix4(), W = value => ({ value });
	if (!gl.getExtension('EXT_color_buffer_float') && !gl.getExtension('EXT_color_buffer_half_float')) throw Error('Diese Grafikkarte kann keine Bilder mit hohem Umfang zeichnen (EXT_color_buffer_float fehlt).');
	gl.getExtension('OES_texture_float_linear'); gl.getExtension('EXT_float_blend');

	const u = { // gemeinsame Uniforms, dieselben Objekte in jedem Programm (glsl/kopf.glsl). Eigene meldet ein Teil in seiner Fabrik an: B.u.uName = { value }
		uSicht: W(M4()), uProj: W(M4()), uSichtProj: W(M4()), uProjSichtUm: W(M4()), uSichtProjRuhig: W(M4()), uVorSichtProj: W(M4()), uAuge: W(V3()), uVorn: W(V3(1, 0, 0)), uStrahlV: W(V3(1, 0, 0)), uStrahlX: W(V3()), uStrahlY: W(V3()), uGroesse: W(V4(1, 1, 1, 1)), uUhr: W(0), uViel: W(99), uGebiete: W(0), uZeit: W(0), uDt: W(0), uBild: W(0),
		uSonne: W(V3(0, 0, 1)), uLicht: W(V3(0, 0, 1)), uSonneC: W(V3(1, 1, 1)), uNebelC: W(V3()), uNebelK: W(0), uNacht: W(0), uRegen: W(0), uNass: W(0), uWolken: W(0), uUnter: W(0), uBelichtung: W(1), uWelt: W(V4(0, 0, 0, 3)), uWind: W(V4(.8, .6, 1, 1)), uDruck: W(Array.from({ length: 8 }, () => V4(0, 0, 0, 9))), uDruckK: W(Array.from({ length: 8 }, () => V4())), uKoerper: W(V3(0, 0, -999)), uSchneise: W(V4()), uLichter: W(V4(0, 0, 1e4, 1)),
		uTonSonne: W(V3(1, 1, 1)), uTonZenit: W(V3(1, 1, 1)), uTonHorizont: W(V3(1, 1, 1)), uTonBoden: W(V3(1, 1, 1)), uTonNebel: W(V3(1, 1, 1)), uTonA: W(V4(0, 0, 1, 1)), uTonB: W(V4(1, 0, 0, 1)), uTonGrad: W(V4()), uTiefe: W(null), uTiefeK: W(V4()), uGeo: W(null), uKopie: W(null),
	};
	const tor = schonend(gl, renderer); lebt?.(tor);
	const B = { tor, THREE, renderer, gl, quelle, adresse: pfad, guete: G, u, ziel: {}, teile: {}, groesse: { b: 0, h: 0 }, versatz: { x: 0, y: 0 }, fehler: [], bereit: false };
	B.mess = messer(gl, renderer, messen); if (messen) B.bildbytes = bildspeicher(gl); Object.assign(B, { netze: netzwerk(B) });
	const texte = new Map(); let unterwegs = 0; B.text = async p => { if (!texte.has(p)) { ++unterwegs; texte.set(p, fetch(pfad(p)).then(r => { if (!r.ok) throw Error(`${p}: ${r.status}`); return r.text(); }).finally(() => { --unterwegs; })); } return texte.get(p); };

	// Vollbild und Kopien
	const dreieck = new THREE.BufferGeometry(); dreieck.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, -1, 0, 3, -1, 0, -1, 3, 0]), 3)); const quadNetz = B.netze.netz(dreieck), quadSzene = B.netze.szene(quadNetz), flach = new THREE.Camera(); flach.matrixAutoUpdate = flach.matrixWorldAutoUpdate = false;
	B.zeichne = (szene, kamera) => renderer.render(szene, kamera);
	B.quad = (stoff, ziel) => { if (ziel !== undefined) renderer.setRenderTarget(ziel); quadNetz.material = stoff; renderer.render(quadSzene, flach); };
	B.bild = (b, h, o = {}) => { const { art = THREE.HalfFloatType, format = THREE.RGBAFormat, filter = THREE.LinearFilter, tiefe = false, zahl = 1, ...rest } = o; const t = new THREE.WebGLRenderTarget(b, h, { type: art, format, minFilter: filter, magFilter: filter, depthBuffer: !!tiefe, stencilBuffer: false, generateMipmaps: false, count: zahl, ...rest }); if (tiefe?.isTexture) t.depthTexture = tiefe; return t; };
	const huelle = rt => { let f = renderer.properties.get(rt).__webglFramebuffer; if (!f) { renderer.initRenderTarget(rt); f = renderer.properties.get(rt).__webglFramebuffer; } return f; };
	B.kopiere = (von, nach, was = gl.COLOR_BUFFER_BIT) => { const a = huelle(von), b = huelle(nach); renderer.state.bindFramebuffer(gl.READ_FRAMEBUFFER, a); renderer.state.bindFramebuffer(gl.DRAW_FRAMEBUFFER, b); if (was === gl.COLOR_BUFFER_BIT) gl.readBuffer(gl.COLOR_ATTACHMENT0); gl.blitFramebuffer(0, 0, von.width, von.height, 0, 0, nach.width, nach.height, was, gl.NEAREST); renderer.state.bindFramebuffer(gl.READ_FRAMEBUFFER, null); renderer.setRenderTarget(null); };

	// Nur Tiefe, ohne Farbbild: { rt, tiefe }. vergleich: als sampler2DShadow mit 2x2-Filter lesbar (Schatten). rt.viewport fuer Atlasfelder setzen
	B.tiefenbild = (b, h, vergleich = true, art = THREE.UnsignedIntType) => {
		const rt = B.bild(1, 1, { art: THREE.UnsignedByteType }), tiefe = new THREE.DepthTexture(b, h, art); tiefe.format = THREE.DepthFormat; tiefe.minFilter = tiefe.magFilter = vergleich ? THREE.LinearFilter : THREE.NearestFilter; if (vergleich) tiefe.compareFunction = THREE.LessEqualCompare; tiefe.needsUpdate = true;
		renderer.initRenderTarget(rt); renderer.initTexture(tiefe); renderer.state.bindFramebuffer(gl.FRAMEBUFFER, renderer.properties.get(rt).__webglFramebuffer); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, null, 0); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, renderer.properties.get(tiefe).__webglTexture, 0);
		const st = gl.checkFramebufferStatus(gl.FRAMEBUFFER); if (st !== gl.FRAMEBUFFER_COMPLETE) throw Error('Tiefenbild unvollständig: ' + st); renderer.setRenderTarget(null); rt.viewport.set(0, 0, b, h); rt.scissor.set(0, 0, b, h); return { rt, tiefe, frei() { rt.dispose(); tiefe.dispose(); } };
	};

	await stoffe(B); B.gebiete = gebiete(B);
	const tusche = B.stoff({ name: 'tusche', mischung: 'mal', voll: true, tiefe: 'aus', farbe: `
#include <rauschen>
#include <tiefe>
#include <nebel>
// Tusche. Gemessen wird 1/Tiefe: das verlaeuft auf jeder Ebene genau gerade, darum gibt ein flach gesehener Boden nie eine Linie. Umriss kraeftig und weit, Knicke nur nah.
// Laub, Gras und Fell ziehen keine Linie, weder in sich noch auf dem, was dahinter liegt. Strichbreite waechst mit der Bildhoehe.
int r; ivec2 gr;
ivec2 an(ivec2 p) { return clamp(p, ivec2(0), gr); }
float w(float d) { return (uTiefeK.y - d * uTiefeK.z) / uTiefeK.x; }
vec2 paar(ivec2 p, ivec2 s, float wC, vec3 nC) { // Sprung und Knick laengs einer Richtung
 ivec2 a = an(p + s * r), b = an(p - s * r); float wa = w(texelFetch(uTiefe, a, 0).r), wb = w(texelFetch(uTiefe, b, 0).r); vec4 ga = texelFetch(uGeo, a, 0), gb = texelFetch(uGeo, b, 0);
 bool la = wa > wC && (int(ga.w * 255.0 + 0.5) & 2) != 0, lb = wb > wC && (int(gb.w * 255.0 + 0.5) & 2) != 0; if (la && lb) return vec2(0.0); if (la) wa = 2.0 * wC - wb; if (lb) wb = 2.0 * wC - wa;
 float k = 0.0; if (!la) k += 1.0 - dot(nC, oktUm(ga.xy * 2.0 - 1.0)); if (!lb) k += 1.0 - dot(nC, oktUm(gb.xy * 2.0 - 1.0)); return vec2(abs(wa + wb - 2.0 * wC), k);
}
void main() { // mal: Farbe des Ziels wird nur abgedunkelt, darum braucht der Schritt keine Kopie
 ivec2 p = ivec2(gl_FragCoord.xy); float z = texelFetch(uTiefe, p, 0).r; if (z >= 1.0) discard; vec4 m = texelFetch(uGeo, p, 0); if ((int(m.w * 255.0 + 0.5) & 2) != 0) discard;
 gr = ivec2(uGroesse.xy) - 1; r = max(1, int(uGroesse.y / 900.0 + 0.45)); float wC = w(z), fern = 1.0 / wC; if (fern > 170.0) discard; vec3 n = oktUm(m.xy * 2.0 - 1.0);
 vec2 e = paar(p, ivec2(1, 0), wC, n) + paar(p, ivec2(0, 1), wC, n);
 float umriss = AeStep(0.020, 0.075, e.x / max(wC, 1e-5)) * AeStep(170.0, 18.0, fern), knick = AeStep(0.55, 1.6, e.y) * 0.62 * AeStep(60.0, 12.0, fern);
 float t = max(umriss, knick) * 0.72; if (t < 0.004) discard; t *= luft(uAuge + strahl(q) * fern).a; if (t < 0.004) discard; // Linien verblassen im Dunst
  o = vec4(mix(vec3(1.0), vec3(0.17, 0.15, 0.20), t), 1.0); }` });

	// Das Gepackte aus fest() auf die drei Bilder verteilen, die alle anderen lesen
	const teiler = B.stoff({ name: 'teiler', mischung: 'voll', tiefe: 'aus', uniforms: { uGepackt: W(null) }, farbe: `
uniform highp usampler2D uGepackt; layout(location = 1) out vec4 oGeo;
#ifdef TEMPO
layout(location = 2) out vec2 oTempo;
#endif
void main() { uvec4 p = texelFetch(uGepackt, ivec2(gl_FragCoord.xy), 0); o = vec4(unpackHalf2x16(p.x), unpackHalf2x16(p.y & 65535u).x, float(p.w >> 16 & 1u)); oGeo = vec4(p.y >> 16 & 255u, p.y >> 24, p.w & 255u, p.w >> 8 & 255u) / 255.0;
#ifdef TEMPO
 oTempo = unpackHalf2x16(p.z);
#endif
}` });

	// Teile laden: eigene Datei, sonst Grundfassung aus einfach/
	const liste = [];
	for (const [n, fabrik] of await Promise.all(TEILE.filter(n => teile.includes(n)).map(async n => [n, ersatz[n] ?? (await import(pfad(`bild/${n}.js`))).default]))) { if (!fabrik) continue; const t = fabrik(B); t.name ??= n; B.teile[n] = t; liste.push(t); }
	await Promise.all(liste.flatMap(t => (t.bausteine ?? []).map(n => B.baustein(n)))); // GLSL-Stuecke, die ein Teil anmeldet, gelten schon fuer laden() aller Teile
	{ const stand = new Map(liste.map(t => [t, 0])); let vor = 0; const sag = () => { let s = 0; for (const x of stand.values()) s += x; const w = s / Math.max(1, liste.length); if (w > vor) { vor = w; melde?.(w); } };
		B.nachWelt = spaeter ?? Promise.resolve(); const lade = async t => { await t.laden?.(x => { stand.set(t, Math.min(1, x)); sag(); }); stand.set(t, 1); sag(); }, wartet = t => spaeter && NACH_WELT.has(t.name);
		const alles = Promise.all([B.uebersetze([tusche, teiler]), ...liste.map(async t => { if (wartet(t)) { await Promise.all([t.frueh?.(), spaeter]); } await lade(t); }), ...(B.teile.koerper?.vorheizen ? heize.map(async n => { await Promise.all(['stoffbuch', 'zustand', 'koerper'].map(b => B.baustein(b))); await B.teile.koerper.vorheizen(n); }) : [])]);
		if (angestossen) { let fertig = false; alles.catch(() => {}).then(() => { fertig = true; }); for (let ruhig = 0; ruhig < 4 && !fertig;) { await new Promise(r => setTimeout(r)); ruhig = unterwegs ? 0 : ruhig + 1; } gl.flush(); angestossen(); }
		await Promise.all([alles, spaeter]); for (const p of [...renderer.info.programs]) p.getUniforms(); /* three fragt sonst mitten im ersten Bild nach und wartet jedes Mal auf die Grafikseite */ const ort = quelle.fernJetzt?.(); if (ort?.length) for (const t of liste) t.fern?.(ort); }

	// Ziele (innere Groesse)
	const Z = B.ziel; let tiefeTex, tiefeKopie;
	function groesse(b, h) {
		b = Math.max(16, Math.round(b)); h = Math.max(16, Math.round(h)); const ib = Math.max(16, Math.round(b * G.massstab)), ih = Math.max(16, Math.round(h * G.massstab)); if (B.aussen?.b === b && B.aussen?.h === h && B.groesse.b === ib) return;
		for (const k of Object.keys(Z)) Z[k]?.dispose?.(); tiefeTex?.dispose(); tiefeKopie?.dispose(); B.aussen = { b, h }; B.groesse.b = ib; B.groesse.h = ih; renderer.setSize(b, h, false); u.uGroesse.value.set(ib, ih, 1 / ib, 1 / ih);
		const neueTiefe = () => { const t = new THREE.DepthTexture(ib, ih, THREE.UnsignedIntType); t.format = THREE.DepthFormat; t.minFilter = t.magFilter = THREE.NearestFilter; return t; }; tiefeTex = neueTiefe(); tiefeKopie = neueTiefe();
		Z.gepackt = B.bild(ib, ih, { art: THREE.UnsignedIntType, format: THREE.RGBAIntegerFormat, filter: THREE.NearestFilter, tiefe: tiefeTex }); renderer.initRenderTarget(Z.gepackt); teiler.uniforms.uGepackt.value = Z.gepackt.texture; /* alles Feste, gepackt (glsl/kopf.glsl, fest) */
		const f = Z.fest = B.bild(ib, ih, { zahl: G.glaettung ? 3 : 2 }); f.textures[1].type = THREE.UnsignedByteType; f.textures[1].minFilter = f.textures[1].magFilter = THREE.NearestFilter; if (G.glaettung) { f.textures[2].format = THREE.RGFormat; f.textures[2].minFilter = f.textures[2].magFilter = THREE.NearestFilter; }
		renderer.initRenderTarget(f); Z.farbe = f.textures[0]; Z.geo = f.textures[1]; Z.tempo = f.textures[2] ?? null; Z.tiefe = tiefeTex;
		Z.schein = geteilt(ib, ih, f.textures[0], tiefeTex); // dieselbe Farbe und Tiefe ohne geo: Wasser, Effekte
		Z.nurTiefe = B.bild(ib, ih, { art: THREE.UnsignedByteType, tiefe: tiefeKopie }); renderer.initRenderTarget(Z.nurTiefe); Z.kopieZiel = B.bild(ib, ih); renderer.initRenderTarget(Z.kopieZiel); Z.kopie = Z.kopieZiel.texture; Z.warp = B.bild(Math.max(1, ib >> 2), Math.max(1, ih >> 2), { format: THREE.RGFormat }); Z.halb = B.bild(Math.max(1, ib >> 1), Math.max(1, ih >> 1));
		u.uTiefe.value = tiefeKopie; u.uGeo.value = Z.geo; u.uKopie.value = Z.kopie; for (const t of liste) t.groesse?.(ib, ih, b, h); neu = true;
	}
	// Zweiter Rahmen auf dieselben Texturen: three kennt das nicht, darum GL von Hand
	function geteilt(b, h, farbe, tiefe) { const rt = B.bild(b, h, { tiefe: false }); renderer.initRenderTarget(rt); const p = renderer.properties.get(rt), handle = t => renderer.properties.get(t).__webglTexture; renderer.state.bindFramebuffer(gl.FRAMEBUFFER, p.__webglFramebuffer); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, handle(farbe), 0); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, handle(tiefe), 0); const st = gl.checkFramebufferStatus(gl.FRAMEBUFFER); if (st !== gl.FRAMEBUFFER_COMPLETE) throw Error('Rahmen unvollständig: ' + st); renderer.setRenderTarget(null); return rt; } // depthBuffer bleibt false, sonst haengt three einen eigenen Tiefenpuffer ein

	// Kamera aus dem Kopf: Drehung +X nach vorn, +Z oben, Blickwinkel waagrecht
	const kamera = new THREE.PerspectiveCamera(60, 1, NAH, FERN); kamera.matrixAutoUpdate = kamera.matrixWorldAutoUpdate = false; const ebenen = new Float32Array(24), vorn = V3(), rechts = V3(), oben = V3(); let neu = true, nr = 0;
	const dreh = (q, x, y, z, r) => { const [a, b, c, w] = q, tx = 2 * (b * z - c * y), ty = 2 * (c * x - a * z), tz = 2 * (a * y - b * x); return r.set(x + w * tx + b * tz - c * ty, y + w * ty + c * tx - a * tz, z + w * tz + a * ty - b * tx); };
	const proj = (m, tx, ty, vx, vy, nah, fern) => m.set(1 / tx, 0, vx, 0, 0, 1 / ty, vy, 0, 0, 0, -(fern + nah) / (fern - nah), -2 * fern * nah / (fern - nah), 0, 0, -1, 0); // vx, vy: Versatz in Bildanteilen von -1..1
	function setzeKamera(k) {
		const [ex, ey, ez] = k.eye, b = B.groesse.b, h = B.groesse.h, tx = Math.tan(k.fov[0] * Math.PI / 360), ty = tx * h / b; dreh(k.turn, 1, 0, 0, vorn); dreh(k.turn, 0, 1, 0, rechts); dreh(k.turn, 0, 0, 1, oben);
		kamera.position.set(ex, ey, ez); kamera.fov = Math.atan(ty) * 360 / Math.PI; kamera.aspect = b / h; const m = kamera.matrixWorld.set(rechts.x, oben.x, -vorn.x, ex, rechts.y, oben.y, -vorn.y, ey, rechts.z, oben.z, -vorn.z, ez, 0, 0, 0, 1); kamera.matrix.copy(m); kamera.matrixWorldInverse.copy(m).invert();
		const vx = B.versatz.x * 2 / b, vy = B.versatz.y * 2 / h; u.uVorSichtProj.value.copy(u.uSichtProjRuhig.value); proj(kamera.projectionMatrix, tx, ty, 0, 0, NAH, FERN); u.uSichtProjRuhig.value.multiplyMatrices(kamera.projectionMatrix, kamera.matrixWorldInverse); if (neu) u.uVorSichtProj.value.copy(u.uSichtProjRuhig.value);
		proj(kamera.projectionMatrix, tx, ty, -vx, -vy, NAH, FERN); kamera.projectionMatrixInverse.copy(kamera.projectionMatrix).invert(); u.uSicht.value.copy(kamera.matrixWorldInverse); u.uProj.value.copy(kamera.projectionMatrix); u.uSichtProj.value.multiplyMatrices(kamera.projectionMatrix, kamera.matrixWorldInverse); u.uProjSichtUm.value.copy(u.uSichtProj.value).invert();
		u.uAuge.value.copy(kamera.position); u.uVorn.value.copy(vorn); u.uStrahlX.value.copy(rechts).multiplyScalar(tx); u.uStrahlY.value.copy(oben).multiplyScalar(ty); u.uStrahlV.value.copy(vorn).addScaledVector(u.uStrahlX.value, -vx).addScaledVector(u.uStrahlY.value, -vy); u.uTiefeK.value.set(NAH * FERN, FERN, FERN - NAH, 0);
		kegel(ebenen, u.uSichtProjRuhig.value);
	}
	function kegel(e, M) { const m = M.elements; for (let i = 0; i < 6; i++) { const a = i >> 1, s = i & 1 ? -1 : 1; let x = m[3] + s * m[a], y = m[7] + s * m[4 + a], z = m[11] + s * m[8 + a], w = m[15] + s * m[12 + a]; const l = 1 / Math.hypot(x, y, z); e[i * 4] = x * l; e[i * 4 + 1] = y * l; e[i * 4 + 2] = z * l; e[i * 4 + 3] = w * l; } }
	const pruefer = e => { const f = (m, r) => f.xyz(m[0], m[1], m[2], r); f.xyz = (x, y, z, r) => { for (let i = 0; i < 24; i += 4) if (e[i] * x + e[i + 1] * y + e[i + 2] * z + e[i + 3] < -r) return false; return true; }; return f; };
	B.sichtAus = matrix => { const e = new Float32Array(24); kegel(e, matrix); return pruefer(e); }; // Siebung fuer eine eigene Kamera (Schatten): Matrix = Projektion * Sicht
	const sicht = pruefer(ebenen);

	// Kopf -> Uniforms. Sonnenfarbe wie AeSunColor
	const mische3 = (a, b, t) => a.map((x, i) => x + (b[i] - x) * t);
	function setzeLuft(k) {
		const v = (n, f) => u[n].value.set(...k[f]), e = (n, f) => { u[n].value = k[f][0]; }; e('uUhr', 'clock'); e('uZeit', 'time'); e('uDt', 'dt'); u.uBild.value = nr % 1024; v('uSonne', 'sun'); v('uNebelC', 'fog'); e('uNebelK', 'fogK'); e('uNacht', 'night'); e('uRegen', 'rain'); e('uNass', 'wet'); e('uWolken', 'over'); e('uUnter', 'under'); e('uBelichtung', 'exposure');
		u.uWelt.value.set(k.heaven[0], k.abyss[0], k.veil[0], k.open ? k.open[0] : 3); u.uWind.value.set(.8, .6, k.wind[0], k.toneWind[0]); v('uKoerper', 'body'); v('uSchneise', 'sight'); if (k.lights && k.lights[3] > 0) v('uLichter', 'lights');
		const s = u.uSonne.value; if (k.hour[0] < 5.4 || k.hour[0] > 20.2) s.negate(); const L = u.uLicht.value.copy(s); if (!(s.z > -.02 && k.night[0] < .6)) L.negate(); if (L.z < .05) L.set(L.x, L.y, .08).normalize();
		const n = k.night[0], tief = Math.min(1, Math.max(0, 1 - Math.abs(s.z) * 2.6)), tal = mische3(mische3([2.25, 1.86, 1.36], [2.5, 1.25, .60], tief), [.16, .24, .42], n), hoch = mische3(mische3([1.92, 1.62, 1.24], [2.3, 1.20, .68], tief), [.24, .30, .54], n), c = mische3(tal, hoch, k.heaven[0]), f = (1 - k.over[0] * .86) * (1 - k.abyss[0]); u.uSonneC.value.set(c[0] * f, c[1] * f, c[2] * f);
		const st = quelle.liste('push'), D = u.uDruck.value, K = u.uDruckK.value; for (let i = 0; i < 8; i++) { D[i].set(0, 0, 0, 9); K[i].set(0, 0, 0, 0); } if (k.push[3] < 8) { D[0].fromArray(k.push); K[0].set(18, 1, 0, 0); } for (let i = 0, j = 1; i < st.n && j < 8; i++, j++) { const o = i * st.stride >> 2; D[j].set(st.f32[o], st.f32[o + 1], st.f32[o + 2], (k.clock[0] - st.f32[o + 3] + 4096) % 4096); K[j].set(st.f32[o + 4], st.f32[o + 5], 0, 0); }
		v('uTonSonne', 'toneSun'); v('uTonZenit', 'toneZenith'); v('uTonHorizont', 'toneHorizon'); v('uTonBoden', 'toneGround'); v('uTonNebel', 'mistC'); u.uTonA.value.set(k.haze[0], k.dark[0], k.sat[0], k.contrast[0]); u.uTonB.value.set(k.toneWind[0], k.mist[0], k.mistTop[0], k.stars[0]); v('uTonGrad', 'grade');
	}

	const F = { kopf: quelle.kopf, liste: n => quelle.liste(n), dt: 0, zeit: 0, nr: 0, kamera, sicht, sprung: true }, P = { kamera, art: 'farbe', sicht, ruhend: undefined, kaskade: -1 };
	const pannen = new Map(); // ein einzelner Aussetzer kostet ein Bild, erst ein Teil, der immer wieder faellt, bleibt weg
	const ruf = (schritt, p) => { for (const t of liste) if (t[schritt]) { try { t[schritt](p); } catch (e) { B.fehler.push(`${t.name}.${schritt}: ${e.message}`); console.error(`Teil ${t.name}, Schritt ${schritt}:`, e); const k = `${t.name}.${schritt}`, n = (pannen.get(k) ?? 0) + 1; pannen.set(k, n); if (n >= 5) t[schritt] = null; } } };
	let auge = [0, 0, 0];
	let laeuftAn = false, holeNach = false; // im Spiel wird nie etwas ausgelassen: fehlt ein Zug, der in ein bleibendes Bild zeichnet, ist die Welt danach schwarz. Nur anlauf() teilt auf, und das nur auf Wunsch
	function bild(wieviele = Infinity, nur = false) {
		tor.beginne(wieviele, nur); try { return male(); } finally { const fehlt = tor.fertig(); if (fehlt) holeNach = true; else if (holeNach) { holeNach = false; B.teile.schatten?.neu?.(); } B.fehlt = fehlt; }
	}
	// Erstes Bild in Haeppchen: Immer wieder dasselbe Bild, jedes Mal mit wenigen neuen Programmen und erst, wenn die Grafikseite das vorige erledigt hat. Danach zeichnet sich alles Bleibende (Schatten, Wolken) noch einmal ganz
	async function anlauf(melde) {
		for (let i = 0, nur = true; i < 900 && !gl.isContextLost(); i++) { await tor.luft(); neu = true; if (bild(null, nur) === false) return; if (!B.fehlt) { if (!nur) break; nur = false; } melde?.(1 - 1 / (1 + i * .08)); await new Promise(r => setTimeout(r)); } neu = true; holeNach = false; await tor.luft();
	}
	function male() {
		const M = B.mess, k = quelle.kopf; M.bild(); renderer.info.reset(); const t0 = performance.now(); quelle.naechstes(); if (quelle.fernNeu) for (const t of liste) t.fern?.(quelle.fernNeu); nr++; const lim = gl.isContextLost(); if (lim) return false;
		F.kopf = P.kopf = k; F.dt = k.dt[0]; F.zeit = k.time[0]; F.nr = nr; const e = k.eye, weg = Math.hypot(e[0] - auge[0], e[1] - auge[1], e[2] - auge[2]); F.sprung = neu || k.cut[0] > .5 || weg > 5 + 90 * F.dt; /* der Kern meldet einen Sprung nur in dem Schritt, in dem er geschieht; wurde der nicht gezeichnet, zaehlt der Weg seit dem letzten gezeichneten Bild */ auge = [e[0], e[1], e[2]]; if (F.sprung) neu = true; ruf('vorab', F); setzeKamera(k); setzeLuft(k); neu = false;
		M.an('daten'); ruf('bild', F); B.gebiete.weiter(); M.aus();
		if (B.teile.schatten?.karten) { M.an('schatten'); B.teile.schatten.karten(F, p => ruf('schatten', p)); M.aus(); }
		if (B.teile.himmel?.tafel) { M.an('himmelstafel'); B.teile.himmel.tafel(F); M.aus(); }
		renderer.setRenderTarget(Z.gepackt); renderer.setClearColor(0x000000, 0); renderer.clear(true, true, false);
		if (G.vorab) { M.an('tiefe'); P.art = 'tiefe'; ruf('tiefe', P); M.aus(); } P.art = 'farbe';
		M.an('fest'); ruf('fest', P); M.aus(); M.an('himmel'); B.teile.himmel?.hintergrund?.(P); B.quad(teiler, Z.fest); M.aus();
		M.an('tusche'); B.kopiere(Z.gepackt, Z.nurTiefe, gl.DEPTH_BUFFER_BIT); renderer.setRenderTarget(Z.schein); ruf('aufkleber', P); B.quad(tusche); B.kopiere(Z.schein, Z.kopieZiel); M.aus();
		renderer.setRenderTarget(Z.schein); M.an('wasser'); ruf('wasser', P); M.aus(); M.an('effekte'); ruf('effekte', P); M.aus(); M.an('zeichen'); ruf('zeichen', P); M.aus();
		B.warpAn = liste.some(t => t.verzerrung && t.verzerrungAn?.() !== false); if (B.warpAn) { M.an('verzerrung'); renderer.setRenderTarget(Z.warp); renderer.clear(true, false, false); ruf('verzerrung', P); M.aus(); }
		M.an('nach'); if (B.teile.nach?.schluss) B.teile.nach.schluss(F); M.aus(); renderer.setRenderTarget(null); M.rechenzeit(performance.now() - t0); return true;
	}
	const Zr = { B, bild: () => !laeuftAn && bild(), async anlauf(melde) { laeuftAn = true; try { await anlauf(melde); } finally { laeuftAn = false; } }, groesse, vergessen() { renderer.dispose(); }, frei() { B.gebiete.frei(); for (const t of liste) t.frei?.(); renderer.dispose(); }, zahlen: () => ({ aufrufe: renderer.info.render.calls, dreiecke: renderer.info.render.triangles, programme: renderer.info.programs?.length ?? 0, texturen: renderer.info.memory.textures, puffer: B.netze.belegt(), stoffe: B.stoffzahl(), fehler: B.fehler }) };
	quelle.vergiss?.(); B.bereit = true; return Zr;
}
