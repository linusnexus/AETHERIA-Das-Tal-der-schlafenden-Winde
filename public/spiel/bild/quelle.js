// Daten eines Bildes. Vier Quellen, eine Schnittstelle: laufender Kern (WASM), Datei des Studios (AEF1), alte Vorschaudateien (Vergleich mit viewer.js), erfunden (Probe).
// quelle.kopf.<feld>            Float32Array, auch Einzelwerte: quelle.kopf.exposure[0]
// quelle.liste('spark')         { n, stride, u8, f32, u32, i32, feld: { p: [Byte, Art, Zahl], ... } }, gilt bis zum naechsten Bild
// quelle.netz(art, platz, stufe) { id, skin, upTo, v: Uint8Array, i: Uint32Array, teile: [[mat, first, count, look]], bones } oder null; Arten: skin, prop, geo
// quelle.netzstand(art, platz)  steigt, wenn neu geladen werden muss; 0: gibt es nicht
// quelle.verdeckung?.(kaesten)  feste Kaesten anmelden, sechs Zahlen je Kasten (kleinste, groesste Ecke) → { n, an: Uint8Array, frei() }. an[k] ist je Bild neu: 0 ausser Sicht oder sicher verdeckt. Nur fuer die Kamera, Schatten werfen auch Verdeckte
// quelle.sieht?.(x0, y0, z0, x1, y1, z1)  dieselbe Frage fuer einen Kasten, der sich bewegt oder kommt und geht (Pflanzen, Figuren), rund ein Zehntel Mikrosekunde; 0: sicher verdeckt oder ausser Sicht
// quelle.vergiss?.()            nach dem Hochladen: Kopien der festen Welt freigeben
// quelle.welt                   feste Netze der laufenden Welt [{ name, mat, v, nv, i, ni, inst, n }], quelle.lampenFest: [x,y,z,r,g,b,radius,staerke,art]
const ARTEN = ['skin', 'prop', 'geo'];
export const KOPF = [['clock', 1], ['dt', 1], ['time', 1], ['hour', 1], ['eye', 3], ['turn', 4], ['fov', 1], ['size', 2], ['cut', 1], ['sun', 3], ['sunC', 3], ['fog', 3], ['fogK', 1], ['night', 1], ['over', 1], ['heaven', 1], ['abyss', 1], ['veil', 1], ['wind', 1], ['dusk', 1], ['rain', 1], ['wet', 1], ['exposure', 1], ['under', 1], ['daylight', 1], ['shelter', 1], ['body', 3], ['sight', 4], ['push', 4], ['toneSun', 3], ['toneZenith', 3], ['toneHorizon', 3], ['toneGround', 3], ['haze', 1], ['dark', 1], ['sat', 1], ['contrast', 1], ['toneWind', 1], ['mist', 1], ['mistTop', 1], ['stars', 1], ['mistC', 3], ['grade', 4], ['trauma', 1], ['punch', 1], ['stop', 1], ['slow', 1], ['flash', 1], ['flashC', 4], ['kick', 3], ['fade', 1], ['reduced', 1], ['title', 1], ['open', 1], ['snow', 1], ['ash', 1], ['sand', 1], ['pollen', 1], ['tear', 1], ['seam', 1], ['focus', 2], ['line', 1], ['lights', 4]];
const LEER = { n: 0, stride: 4, u8: new Uint8Array(0), f32: new Float32Array(0), u32: new Uint32Array(0), i32: new Int32Array(0), feld: {} };
const sicht = (puffer, ab, n, stride, feld) => ({ n, stride, u8: new Uint8Array(puffer, ab, n * stride), f32: new Float32Array(puffer, ab, n * stride >> 2), u32: new Uint32Array(puffer, ab, n * stride >> 2), i32: new Int32Array(puffer, ab, n * stride >> 2), feld });

// Dasselbe ueber dem Speicher des laufenden Kerns: waechst er mitten im Bild (ein neues Netz genuegt), loest der Browser alle alten Sichten ab. Diese hier holen sich dann neu; an derselben Stelle liegt weiter dasselbe.
// Teilstuecke (subarray) ueberleben ein Wachsen nicht: erst alle Netze holen, dann lesen
function kernsicht(core, ab, n, stride, feld) {
	let puffer = null, s; const l = () => { const b = core.HEAPU8.buffer; if (b !== puffer) { puffer = b; s = sicht(b, ab, n, stride, feld); } return s; };
	return { n, stride, feld, get u8() { return l().u8; }, get f32() { return l().f32; }, get u32() { return l().u32; }, get i32() { return l().i32; } };
}

function grund() { // Kopf mit brauchbaren Vorgaben: klarer Nachmittag im Tal
	const kopf = {}; for (const [n, z] of KOPF) kopf[n] = new Float32Array(z);
	const s = (n, ...v) => kopf[n].set(v); s('dt', 1 / 60); s('time', 3); s('hour', 16.2); s('eye', -6, 0, 2.4); s('turn', 0, 0, 0, 1); s('fov', 86); s('size', 1280, 720); s('sun', -.76, -.46, .46); s('sunC', 2.25, 1.86, 1.36); s('fogK', .00095); s('wind', 1); s('exposure', 1); s('daylight', 1); s('body', 0, 0, -999); s('push', 0, 0, 0, 9);
	s('toneSun', 1, 1, 1); s('toneZenith', 1, 1, 1); s('toneHorizon', 1, 1, 1); s('toneGround', 1, 1, 1); s('sat', 1); s('contrast', 1); s('toneWind', 1); s('mistC', 1, 1, 1); s('stars', 1); s('open', 3); return kopf;
}

// Erfundene Quelle fuer Probeseiten: Kopf frei setzbar, Listen koennen eingesetzt werden: quelle.setze('spark', { n, stride, puffer, feld })
export function leer() {
	const listen = new Map(), kopf = grund();
	return { art: 'probe', kopf, welt: [], lampenFest: [], saetze: ['allgemein'], stoffe: [], naechstes() {}, liste: n => listen.get(n) ?? LEER, setze(n, l) { listen.set(n, l.puffer ? sicht(l.puffer, l.ab ?? 0, l.n, l.stride, l.feld ?? {}) : l); }, netz: () => null, netzstand: () => 0, plaetze: () => 0 };
}

function aufbau(L) { return { kopf: L.head.fields, listen: new Map(L.lists.map((l, k) => [l.name, { nr: k, ...l }])), flach: L.flat }; }

// Laufender Kern. Ausgaenge siehe Web/bild_aus.h. Der Speicher kann wachsen: Sichten holen sich danach neu (kernsicht)
export function ausKern(core) {
	const L = JSON.parse(core.UTF8ToString(core._bildAufbau())), A = aufbau(L), kopf = grund(); let listen = new Map();
	const text = p => (p ? core.UTF8ToString(p) : '');
	// Feste Welt: der Kern gibt sie auf Abruf aus (Module.mesh, Module.lights). Nach dem Hochladen vergiss(), sonst laege sie doppelt im Speicher
	let welt = null, zug = 0, fest = [], stand = 0; const verborgen = new Set(), proben = new Set(), sammle = tun => { const alt = [core.mesh, core.lights]; welt = []; core.lights = []; core.mesh = (name, mat, v, i, inst) => welt.push({ name, mat, v, nv: v.length / 28, i, ni: i.length, ...(inst ? { inst, n: inst.length / 12 } : {}) }); try { tun(); q.lampenFest = fest = core.lights; } finally { [core.mesh, core.lights] = alt; } };
	// quelle.land (nur im Spiel): sorte(id) Netze einer Pflanzensorte «<art>#<gestalt>» (erst holen, wenn eine Kachel sie braucht), mass(art) ihre Masse ohne Netz, sorten() Netze aller Pflanzen (teuer, nur fuer Pruefungen),
	// kachel(ix, iy, stufe) Netze des Bodens, pflanzen(ix, iy) Map Sorte -> Standorte (12 x f32)
	const hole = tun => { const alt = core.mesh, l = []; core.mesh = (name, mat, v, i, inst) => l.push({ name, mat, v, nv: v.length / 28, i, ni: i.length, ...(inst ? { inst, n: inst.length / 12 } : {}) }); try { tun(); } finally { core.mesh = alt; } return l; };
	const land = core._landKachel && { sorte: (id, stufe = 0) => hole(() => core.ccall('landSorteVon', 'number', ['string', 'number'], [id, stufe])), mass(art) { const m = f => core.ccall('landArtMass', 'number', ['string', 'number'], [art, f]); return { r: m(0), h: m(1), schicht: m(2), weit: m(3), gestalten: m(4) }; }, sorten: () => hole(() => { for (let k = 0, n = core._landArten(); k < n; k++) for (let v = 0, m = core._landGestalten(k); v < m; v++) core._landSorte(k, v); }), kachel: (x, y, s) => hole(() => core._landKachel(x, y, s)), pflanzen(x, y) { const m = new Map(); core.standorte = (id, f) => m.set(id, f); core._landPflanzen(x, y); return m; }, rasen(x, y) { const m = new Map(); core.standorte = (id, f) => m.set(id, f); core._landRasen(x, y); return m; }, doerfer: core._landDorf && { orte: () => Array.from({ length: core._landDoerfer() }, (_, nr) => ({ nr, x: core._landDorfOrt(nr, 0), y: core._landDorfOrt(nr, 1), d: 1e9 })), netze: nr => hole(() => core._landDorf(nr)) } };
	const q = { art: 'kern', core, kopf, get welt() { if (!welt) sammle(() => core._bildWelt()); return welt; }, get land() { return land; }, sammle, vergiss() { welt = null; },
		// Ort hinter einem Portal: seine Netze kommen erst, wenn der Betrachter hinuebergeht, und gehen mit ihm. fernNeu: nur in dem Bild gesetzt, in dem er wechselt ([]: fort)
		fernNeu: null, fernJetzt() { stand = core._fernStand?.() ?? 0; const alt = core.lights; core.lights = []; try { return stand ? hole(() => core._fernNetze()) : []; } finally { q.lampenFest = [...fest, ...core.lights]; core.lights = alt; } }, verdeckung(k) { const n = k.length / 6, ab = core._malloc(n * 25), o = { n, ab, an: new Uint8Array(n).fill(1), frei() { if (proben.delete(o)) core._free(ab); } }; core.HEAPF32.set(k, ab >> 2); proben.add(o); return o; }, sieht: core._bildSieht, lampenFest: [], verborgen, saetze: L.packs, stoffe: L.mats, aufbau: L,
		naechstes() {
			q.fernNeu = core._fernStand && core._fernStand() !== stand ? q.fernJetzt() : null;
			for (const o of proben) { core._bildSichtbar(o.ab, o.n, o.ab + o.n * 24); o.an.set(core.HEAPU8.subarray(o.ab + o.n * 24, o.ab + o.n * 25)); } // vor den Listen: dabei kann der Speicher wachsen
			if (zug++ % 60 === 0) verborgen[core.ccall('visible', 'number', ['string'], ['kinderdrachen']) ? 'delete' : 'add']('kinderdrachen');
			const k = core._bildKopf() >>> 2, F = core.HEAPF32; for (const [n, [byte, , zahl]] of Object.entries(A.kopf)) { const z = kopf[n] ??= new Float32Array(zahl); for (let i = 0; i < zahl; i++) z[i] = F[k + (byte >> 2) + i]; }
			const t = core._bildListen() >>> 2, U = core.HEAPU32; listen = new Map(); for (const [n, l] of A.listen) { const p = U[t + l.nr * 3], z = U[t + l.nr * 3 + 1], s = U[t + l.nr * 3 + 2] || l.stride; listen.set(n, z ? kernsicht(core, p, z, s, l.fields) : { ...LEER, stride: l.stride, feld: l.fields }); }
		},
		liste: n => listen.get(n) ?? LEER, plaetze: a => core._bildPlaetze(ARTEN.indexOf(a)), netzstand: (a, p) => core._bildNetzstand(ARTEN.indexOf(a), p),
		netz(a, platz, stufe = 0) { // Kopien: der Kern rechnet das flache Netz in einen gemeinsamen Puffer
			const z = core._bildNetz(ARTEN.indexOf(a), platz, stufe); if (!z) return null; const U = core.HEAPU32, k = z >>> 2, [v, nv, i, ni, teil, nt, , bones, id, skin, schritt] = U.subarray(k, k + 11), upTo = core.HEAPF32[k + 6], teile = []; for (let j = 0; j < nt; j++) teile.push([...U.subarray((teil >>> 2) + j * 4, (teil >>> 2) + j * 4 + 4)]);
			return { id: text(id), skin: text(skin), upTo, v: core.HEAPU8.slice(v, v + nv * schritt), nv, stride: schritt, i: U.slice(i >>> 2, (i >>> 2) + ni), teile, bones };
		} };
	return q;
}

// Datei aus writeFrame (Studio)
export async function ausDatei(ort) {
	const puffer = ort instanceof ArrayBuffer ? ort : await (await fetch(ort)).arrayBuffer(), D = new DataView(puffer), lies = (ab, n) => new TextDecoder().decode(new Uint8Array(puffer, ab, n));
	if (lies(0, 4) !== 'AEF1') throw Error('Keine Bilddatei: ' + ort); const roh = [], netze = { skin: new Map(), prop: new Map(), geo: new Map() }; let L, info = {}, kopfAb = 0;
	const abschnitte = function* (ab, ende) { while (ab + 16 <= ende) { const n = D.getUint32(ab + 12, true); yield { tag: lies(ab, 4), a: D.getUint32(ab + 4, true), b: D.getUint32(ab + 8, true), n, ab: ab + 16 }; ab += 16 + (n + 3 & ~3); } };
	for (const s of abschnitte(8, puffer.byteLength)) {
		if (s.tag === 'LAYO') L = JSON.parse(lies(s.ab, s.n)); else if (s.tag === 'INFO') { try { info = JSON.parse(lies(s.ab, s.n) || '{}'); } catch { info = { text: lies(s.ab, s.n) }; } } else if (s.tag === 'HEAD') kopfAb = s.ab; else if (s.tag === 'LIST') roh.push(s);
		else { const art = { SKIN: 'skin', PROP: 'prop', GEOM: 'geo' }[s.tag]; if (!art) continue; const m = {}; for (const t of abschnitte(s.ab, s.ab + s.n)) { if (t.tag === 'NAME') Object.assign(m, JSON.parse(lies(t.ab, t.n))); else if (t.tag === 'VERT') { m.v = new Uint8Array(puffer, t.ab, t.n); m.stride = t.b; } else if (t.tag === 'INDX') m.i = new Uint32Array(puffer, t.ab, t.n >> 2); } m.teile = m.parts; m.nv = m.v.byteLength / m.stride; m.upTo ??= 1e6; const M = netze[art]; if (!M.has(s.a)) M.set(s.a, []); M.get(s.a)[s.b] = m; }
	}
	const A = aufbau(L), kopf = grund(); for (const [n, [byte, , zahl]] of Object.entries(A.kopf)) kopf[n] = new Float32Array(puffer.slice(kopfAb + byte, kopfAb + byte + zahl * 4)); const listen = new Map(); for (const s of roh) { const l = L.lists[s.a]; if (l) listen.set(l.name, sicht(puffer, s.ab, s.b ? s.n / s.b : 0, s.b || l.stride, l.fields)); }
	return { art: 'datei', kopf, info, welt: [], lampenFest: [], saetze: L.packs, stoffe: L.mats, aufbau: L, naechstes() {}, liste: n => listen.get(n) ?? LEER, plaetze: a => Math.max(0, ...netze[a].keys()) + 1, netzstand: (a, p) => (netze[a].has(p) ? 1 : 0), netz: (a, p, s = 0) => netze[a].get(p)?.[s] ?? null };
}

// Auftrag wie window.shot in Tools/Preview/viewer.js ({ w, h, from, to, fov senkrecht, hour, t, rain, wet, over, exp, under, world, sunv, dusk, sight, push, body }) in den Kopf schreiben
export function kopfAus(k, o) {
	const set = (n, ...v) => k[n].set(v); const hr = o.hour ?? 16.2, a = (hr - 6) / 12 * Math.PI; let sun = [Math.cos(a) * .86, -.42 - .1 * Math.sin(a), Math.sin(a) * .9]; { const l = Math.hypot(...sun); sun = sun.map(x => x / l); }
	const stufe = (x, a, b) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); }; let nacht = 1 - stufe(sun[2], -.16, .08); const mond = hr < 5.4 || hr > 20.2; if (o.sunv) { sun = o.sunv; nacht = mond ? 1 : 1 - stufe(o.sunv[2], .03, .17); } else if (mond) sun = sun.map(x => -x); // im Kopf steht wie im Kern das Hauptlicht, nachts der Mond
	 nacht = Math.max(nacht, .8 * (o.dusk || 0));
	set('sun', ...sun); set('night', nacht); set('over', o.over ?? o.rain ?? 0); set('rain', o.rain ?? 0); set('wet', o.wet ?? o.rain ?? 0); set('time', o.t ?? 3); set('exposure', o.exp ?? 1); set('wind', 1 + (o.rain || 0)); set('under', o.under || 0); const w = o.world || [0, 0, 0, 0]; set('heaven', w[0]); set('abyss', w[1]); set('veil', w[2]); set('open', w[3]); set('sight', ...(o.sight || [0, 0, 0, 0])); set('push', ...(o.push || [0, 0, 0, 9])); set('body', ...(o.body || [0, 0, -999])); set('hour', hr); set('dusk', o.dusk || 0); for (const n of ['snow', 'ash', 'sand', 'pollen', 'tear', 'seam']) set(n, o[n] || 0);
	const d = [0, 1, 2].map(i => o.to[i] - o.from[i]), dl = Math.hypot(...d), gier = Math.atan2(d[1], d[0]) / 2, nick = -Math.asin(d[2] / dl) / 2, [sg, cg, sn, cn] = [Math.sin(gier), Math.cos(gier), Math.sin(nick), Math.cos(nick)]; set('eye', ...o.from); set('turn', -sg * sn, cg * sn, sg * cn, cg * cn); const W = o.w || 1280, H = o.h || 720; set('size', W, H); set('fov', Math.atan(Math.tan((o.fov || 60) * Math.PI / 360) * W / H) * 360 / Math.PI); set('cut', 1);
}

// Alte Vorschaudateien (out/preview: world.json/.bin, sz_*.json/.bin) und das Auftragsobjekt von window.shot, damit alt und neu dieselbe Szene zeigen
// Nur was naeher als r bei (x, y) liegt, damit Bilder ohne Grafikkarte in Sekunden statt Minuten entstehen
function ausschnitt(netze, x, y, r) {
	const o = []; for (const m of netze) {
		if (m.inst) { const w = []; for (let k = 0; k < m.n; k++) if (Math.hypot(m.inst[k * 12 + 0] - x, m.inst[k * 12 + 1] - y) < r) w.push(...m.inst.subarray(k * 12, k * 12 + 12)); if (w.length) o.push({ ...m, inst: new Float32Array(w), n: w.length / 12 }); continue; }
		const f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7), neu = new Map(), i = []; for (let k = 0; k < m.ni; k += 3) { const a = m.i[k]; if (Math.hypot(f[a * 7] - x, f[a * 7 + 1] - y) < r) for (let e = 0; e < 3; e++) { const q = m.i[k + e]; if (!neu.has(q)) neu.set(q, neu.size); i.push(neu.get(q)); } }
		if (!i.length) continue; const v = new Uint8Array(neu.size * 28); for (const [alt, n] of neu) v.set(m.v.subarray(alt * 28, alt * 28 + 28), n * 28); o.push({ ...m, v, nv: neu.size, i: new Uint32Array(i), ni: i.length });
	} return o;
}
export async function ausVorschau(ordner, welt = 'world', um) {
	const holen = async n => { const [js, buf] = await Promise.all([fetch(`${ordner}/${n}.json`).then(r => r.json()), fetch(`${ordner}/${n}.bin`).then(r => r.arrayBuffer())]); return { js, buf }; };
	const netz = (m, buf) => ({ name: m.name, mat: m.mat, v: new Uint8Array(buf, m.v, m.nv * 28), nv: m.nv, i: new Uint32Array(buf, m.i, m.ni), ni: m.ni, ...(m.inst !== undefined ? { inst: new Float32Array(buf, m.inst, m.n * 12), n: m.n } : {}) });
	const q = leer(), bewegt = new Map(); q.art = 'vorschau'; if (welt) { const { js, buf } = await holen(welt); q.welt = js.meshes.map(m => netz(m, buf)); if (um) q.welt = ausschnitt(q.welt, ...um); q.lampenFest = js.lights; q.schicht = js.schicht; /* Pflanzenbilder: Schicht je Art */ }
	q.auftrag = async o => {
		kopfAus(q.kopf, o); for (const n in o.luft ?? {}) q.kopf[n]?.set(o.luft[n]); /* Luft des Gebiets, vom Kern gerechnet */ const dl = Math.hypot(...[0, 1, 2].map(i => o.to[i] - o.from[i]));
		q.lampenJetzt = o.lights || []; q.lampenAn = !!o.lamps; { const h = o.hide || ['kinderdrachen'], ganz = new Set(h), vorn = h.filter(x => x.endsWith(':')); q.verborgen = new Set(q.welt.map(m => m.name).filter(n => ganz.has(n) || vorn.some(x => n.startsWith(x)) || ganz.has('gelaende') && n.startsWith('gelaende.'))); } q.schattenNah = o.near || Math.min(26, dl); q.schattenHalb = o.shR;
		if (o.licht) { const d = await ausDatei(`${ordner}/${o.licht}`); for (const n of ['light', 'lamprow', 'roomrow', 'cell', 'cellitem', 'ambient']) q.setze(n, d.liste(n)); } // Lichtlisten des Kerns zur Szene (aether_licht)
		const teile = []; for (const n of o.actors || []) { if (!bewegt.has(n)) { const { js, buf } = await holen(n); bewegt.set(n, js.meshes.map(m => netz(m, buf))); } teile.push(...bewegt.get(n)); }
		const nv = teile.reduce((s, m) => s + m.nv, 0), ni = teile.reduce((s, m) => s + m.ni, 0), V = new Uint8Array(nv * 28), I = new Uint32Array(ni), Z = new ArrayBuffer(teile.length * 32), zu = new Uint32Array(Z), zf = new Float32Array(Z); let v0 = 0, i0 = 0;
		teile.forEach((m, k) => { V.set(m.v, v0 * 28); for (let j = 0; j < m.ni; j++) I[i0 + j] = m.i[j] + v0; const f = new Float32Array(m.v.buffer, m.v.byteOffset, m.nv * 7), lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; for (let j = 0; j < m.nv; j++) for (let e = 0; e < 3; e++) { const x = f[j * 7 + e]; if (x < lo[e]) lo[e] = x; if (x > hi[e]) hi[e] = x; } zu.set([m.mat, i0, m.ni, k], k * 8); zf.set([(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2, Math.hypot(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) / 2], k * 8 + 4); v0 += m.nv; i0 += m.ni; });
		q.setze('fluxV', { n: nv, stride: 28, puffer: V.buffer, feld: { p: [0, 'f32', 3], u: [12, 'f32', 2], n: [20, 'i8', 4], c: [24, 'u8', 4] } }); q.setze('fluxI', { n: ni, stride: 4, puffer: I.buffer, feld: {} }); q.setze('flux', { n: teile.length, stride: 32, puffer: Z, feld: { mat: [0, 'u32', 1], first: [4, 'u32', 1], count: [8, 'u32', 1], key: [12, 'u32', 1], mid: [16, 'f32', 3], radius: [28, 'f32', 1] } });
	};
	return q;
}
