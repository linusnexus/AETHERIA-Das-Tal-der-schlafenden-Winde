// Teil «funken»: Teilchen auf der Grafikkarte. Der Kern meldet jede Geburt einmal (Spark, 96 Byte), danach rechnet der Eckenshader die Bahn geschlossen aus dem Alter.
// Je Bild gehen nur neue Geburten und die Liste der Lebenden hinueber. Rauch und Staub werden nach Tiefe geordnet, Licht braucht keine Ordnung.
import { saetze, Ring, LIES, FERNE } from './saetze.js';
import { wetter } from './wetter.js';
const BALLEN = new Set([1, 3, 23]), LANG = 24; // Bilder aus dem Rauchbogen; Zahlen je Datensatz

// Bahn und Lage der Karte. Dieselbe Rechnung steht in lage() weiter unten fuer die Ordnung nach Tiefe
export const ECKEN = `
${LIES}
#include <fxecke>
in vec2 position; in uint aNr; uniform vec3 uFxWind;
flat out ivec2 vI; flat out vec4 vA, vB, vC0, vC1; flat out vec3 vTag, vNo, vTx, vTy; out vec2 vUv; out vec3 vWp;
flat out vec3 vL0; flat out vec3 vL1; flat out vec3 vL2; flat out vec3 vL3; flat out vec3 vL4; flat out vec3 vL5;
struct Funke { vec3 p, v; float t0, leben, glow, mass, wuchs, zug, fall, kreisel, laenge, wind, wirbel, umlauf, boden; vec4 c0, c1; int bild, saat, merk; };
Funke lies(int nr) { uvec4 a = satz_(nr, 0), b = satz_(nr, 1), c = satz_(nr, 2), d = satz_(nr, 3), e = satz_(nr, 4), g = satz_(nr, 5); Funke f; f.p = uintBitsToFloat(a.xyz); f.t0 = uintBitsToFloat(a.w); f.v = uintBitsToFloat(b.xyz); f.leben = max(uintBitsToFloat(b.w), 1e-3); f.c0 = farbe32(c.x); f.c1 = farbe32(c.y); f.glow = uintBitsToFloat(c.z); f.mass = uintBitsToFloat(c.w); f.wuchs = uintBitsToFloat(d.x); f.zug = uintBitsToFloat(d.y); f.fall = uintBitsToFloat(d.z); f.kreisel = uintBitsToFloat(d.w); f.bild = int(e.x & 255u); f.saat = int((e.x >> 16) & 255u); f.merk = int(e.x >> 24); f.laenge = uintBitsToFloat(e.y); f.wind = uintBitsToFloat(e.z); f.wirbel = uintBitsToFloat(e.w); f.umlauf = uintBitsToFloat(g.x); f.boden = uintBitsToFloat(g.y); return f; }
vec3 um(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x * c - v.y * s, v.x * s + v.y * c, v.z); }
float weg_(float zug, float t) { return zug > 0.01 ? (1.0 - exp(-zug * t)) / zug : t; }
vec3 bahn(Funke f, float t, float s) { // s Zufall 0..1
 if ((f.merk & 1) != 0) { float k = clamp(t / f.leben, 0.0, 1.0), e = k * k * (1.6 - 0.6 * k); vec3 d = f.p - f.v; return f.v + um(d * (1.0 - e), f.umlauf * t * (1.0 + e)); } // zieht zum Ziel
 vec3 d = f.v * weg_(f.zug, t) - vec3(0.0, 0.0, 0.5 * f.fall * t * t); if (f.umlauf != 0.0) d = um(d, f.umlauf * t); d += uFxWind * f.wind * (t - weg_(max(f.zug, 0.6), t));
 if (f.wirbel > 0.0) { vec3 q = f.p * 0.16 + d * 0.10 + vec3(0.0, 0.0, uUhr * 0.02) + s * 0.21; vec3 w = textureLod(uRaum, q, 0.0).gba - 0.5, w2 = textureLod(uRaum, q * 2.3 + 0.4, 0.0).gba - 0.5; d += (w * 2.2 + w2) * f.wirbel * (1.0 - exp(-t * 1.6)); }
 int b = f.bild; if (b >= 7 && b <= 11 || b == 17 || b == 18 || b == 19) { float a = s * 40.0, g = b == 18 ? 1.0 : 0.22; d += vec3(sin(t * 2.1 + a), cos(t * 1.7 + a * 1.3), 0.35 * sin(t * 3.1 + a)) * g * min(t, 1.0); } // was leicht ist, taumelt
 return f.p + d; }
vec3 lande(Funke f, float t, float s, out float liegt) { liegt = 0.0; vec3 p = bahn(f, t, s); if (f.boden < -1e8 || p.z >= f.boden) return p; float a = 0.0, b = t; for (int i = 0; i < 7; ++i) { float m = (a + b) * 0.5; if (bahn(f, m, s).z < f.boden) b = m; else a = m; } // Aufschlag suchen, dann ein flacher Hopser und liegen bleiben
 vec3 q = bahn(f, a, s), v = (q - bahn(f, max(a - 0.02, 0.0), s)) / 0.02; float r = t - a, vz = min(-v.z * 0.32, 3.0), tz = 2.0 * vz / 9.0, k = min(r, tz); q.xy += v.xy * 0.35 * weg_(4.0, r); q.z = f.boden + max(0.0, vz * k - 4.5 * k * k); liegt = glatt(0.0, 0.1, r); return q; }
vec3 lichtVon(vec3 e, float sonne, vec3 ort) { float s = max(dot(e, uLicht), 0.0); vec3 l = uSonneC * (s * s * 1.25 * sonne) + AeAmbient(e.z, uWolken, uNacht, uWelt) * 0.85, z = vec3(0.0); for (int i = 0; i < uFxLampen; ++i) { vec3 d = uFxLampe[i * 2].xyz - ort; float r = uFxLampe[i * 2].w, q = dot(d, d), k = klemm(1.0 - q / (r * r)), w = max(dot(e, d / sqrt(q + 0.01)), 0.0); z += uFxLampe[i * 2 + 1].rgb * (k * k / (1.0 + q * 0.35) * w * w * 1.4); } float m = max(max(z.r, z.g), z.b); /* mehrere Blitze in derselben Wolke: hell, aber keine weisse Wand */ return l + z * (m > 1.2 ? (2.2 - exp(1.2 - m)) / m : 1.0); }
void main() {
 Funke f = lies(int(aNr)); float t = alter(f.t0), s = float(f.saat) / 255.0, k = clamp(t / f.leben, 0.0, 1.0), liegt; vec3 p = lande(f, t, s, liegt), X = vec3(uSicht[0][0], uSicht[1][0], uSicht[2][0]), Y = vec3(uSicht[0][1], uSicht[1][1], uSicht[2][1]), Z = -uVorn; vec2 q = position; vC0 = f.c0; vC1 = f.c1;
 float g = f.mass * mix(1.0, f.wuchs, BALLENBILD ? 1.0 - (1.0 - k) * (1.0 - k) : k), tief = max(dot(p - uAuge, uVorn), 0.05), punkt = tief * length(uStrahlY) * 2.0 * uGroesse.w, fein = 1.0; vec3 a = X, b = Y; int bild = f.bild; float dr = s * 6.2832 + f.kreisel * t; bool taumelt = !BALLENBILD && (bild >= 7 && bild <= 9 || bild == 11 || bild == 17) && FX_ALLGEMEIN;
 if ((f.merk & 8) != 0) { a = vec3(cos(dr), sin(dr), 0.0); b = vec3(-a.y, a.x, 0.0); Z = vec3(0.0, 0.0, 1.0); }
 else if (f.laenge > 0.0) { vec3 v = p - lande(f, max(t - 0.012, 0.0), s, liegt); vec3 e = v / 0.012; e -= Z * dot(e, Z); float l = length(e); a = l > 0.05 ? e / l : X; b = cross(Z, a); q.x = q.x * (1.0 + min(l * f.laenge / max(g, 1e-3), 40.0) * 0.5) ; }
 else if (taumelt) { float w = t * mix(1.3, 3.2, s) * (1.0 - 0.7 * liegt) + s * 50.0; vec3 e = normalize(vec3(sin(s * 91.0), cos(s * 57.0), 0.6 * sin(s * 33.0) + 0.2)); a = normalize(cross(e, vec3(0.3, 0.2, 1.0))); b = cross(e, a); float c = cos(w), d = sin(w); vec3 a2 = a * c + e * d; Z = normalize(cross(a2, b)); a = a2; if (dot(Z, uAuge - p) < 0.0) Z = -Z; if (liegt > 0.0) { vec3 n = vec3(0.0, 0.0, 1.0); a = normalize(mix(a, normalize(vec3(a.xy + 1e-3, 0.0)), liegt)); b = normalize(cross(n, a)); Z = n; } }
 else { float c = cos(dr), d = sin(dr); if (bild == 16 || bild == 12 || bild == 15 || bild == 23) { c = 1.0; d = 0.0; } a = X * c + Y * d; b = Y * c - X * d; }
 if (g < punkt * 0.75) { fein = g / (punkt * 0.75); g = punkt * 0.75; fein *= fein; } // Funken unter einem Bildpunkt werden dunkler statt zu flimmern
 if (!BALLENBILD && f.mass < 0.3) fein *= glatt(2.0, 5.0, tief / g); // was dicht vor dem Auge fliegt, waere sonst eine Platte im Bild
 vec3 w = p + (a * q.x + b * q.y) * g; vWp = w; vUv = position; vTx = a; vTy = b; vNo = Z; vA = vec4(k, t, f.leben, s); vB = vec4(f.glow, fein, clamp(f.mass * 1.2, 0.04, 1.6), 0.0); vI = ivec2(bild, f.merk);
 if (t < 0.0 || t >= f.leben || g <= 0.0) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); return; }
 vTag = vec3(1.0); vL0 = vL1 = vL2 = vL3 = vL4 = vL5 = vec3(-1.0); if ((f.merk & 2) != 0) { float so = schatten(p + vec3(0.0, 0.0, min(g, 1.5) * 0.8) + uLicht * (min(g, 1.5) * 0.4), vec3(0.0)); /* am besonnten Rand gemessen: die Mitte liegt oft zwischen Halmen oder im Boden */ if (BALLENBILD) { vec3 z = -uVorn; vL0 = lichtVon(a, so, p); vL1 = lichtVon(-a, so, p); vL2 = lichtVon(b, so, p); vL3 = lichtVon(-b, so, p); vL4 = lichtVon(-z, so, p); vL5 = lichtVon(z, so, p); } else { vec3 n = Z; fxSonne = so; vTag = beschienen(p, n, vec3(0.75)) + beschienen(p, -n, vec3(0.35)); } }
 gl_Position = clip(w); }`;
export const FARBE = `
#include <nebel>
${FERNE}
#include <tiefe>
flat in ivec2 vI; flat in vec4 vA, vB, vC0, vC1; flat in vec3 vTag, vNo, vTx, vTy; in vec2 vUv; in vec3 vWp;
#include <fx>
void main() { float d = szeneHier() - abstand(vWp), so = (vI.y & 8) != 0 ? glatt(-0.45, -0.05, d) * step(abs(d), 0.9) : clamp(d / vB.z, 0.0, 1.0); float nah = glatt(0.12, 0.55 + vB.z * 0.6, abstand(vWp)); if (so * nah <= 0.004) discard;
 FxIn f; f.uv = vUv; f.t = vA.x; f.age = vA.y; f.life = vA.z; f.seed = vA.w; f.glow = vB.x; f.now = uUhr; f.c0 = vC0; f.c1 = vC1; f.arg = vec4(0.0); f.wp = vWp; f.n = vNo; f.v = normalize(uAuge - vWp); f.weich = so; f.mass = vec2(vB.z); f.form = F_MOTE; f.tx = vTx; f.ty = vTy; f.tag = vTag;
 vec4 e = mote(FX_BILD < 0 ? vI.x : FX_BILD, f) * (so * nah * vB.y); if (e.a + e.r + e.g + e.b < 0.002) discard; if ((vI.y & 4) == 0) e = inDunst(e, vWp); float m = max(max(e.r, e.g), e.b); e.rgb *= m > 8.0 ? (8.0 + 4.0 * (1.0 - exp((8.0 - m) / 4.0))) / m : 1.0; o = e; }`;

export default function funken(B) {
	const { THREE } = B, S = saetze(B), wind = new THREE.Vector3(), eigen = { uSaetze: { value: null }, uSatzTexel: { value: 6 }, uSatzZeile: { value: 256 }, uFxWind: { value: wind } }; let ring, leben, zahl = 0; const luft = wetter(B, S, wind);
	const art = (name, ballen, allgemein) => S.art(name, { ecken: ECKEN, farbe: FARBE, wurzel: 'mote', wurzeln: [], eckwurzeln: ['klemm', 'glatt', 'beschienen'], mischung: 'schein', tiefe: 'lesen', uniforms: eigen, defines: { FX_TEILCHEN: 1, BALLENBILD: ballen, FX_ALLGEMEIN: allgemein } }); art('ballen', 'true', 'true'); art('teil', 'false', 'true'); art('teileigen', 'false', 'false');
	// Eine Zuggruppe je Satz und Art: Liste der Nummern als Merkmal je Instanz
	const ecken = new Float32Array([-1, -1, 1, -1, 1, 1, -1, 1]), index = [0, 1, 2, 0, 2, 3], gruppen = new Map();
	function feld() { const a = new THREE.InstancedBufferAttribute(this.nr, 1); a.setUsage(THREE.DynamicDrawUsage); this.geo.setAttribute('aNr', a); }
	const proto = { feld }, holGruppe = (satz, artname, bild, lage) => { const k = satz + '|' + artname + '|' + bild + '|' + lage; let g = gruppen.get(k); if (g) return g; const geo = new THREE.InstancedBufferGeometry(); geo.setAttribute('position', new THREE.BufferAttribute(ecken, 2)); geo.setIndex(index); g = Object.assign(Object.create(proto), { satz, artname, bild, lage, n: 0, nr: new Uint32Array(256), geo, netz: B.netze.netz(geo, null) }); g.feld(); gruppen.set(k, g); return g; };
	const platz = g => { const a = new Uint32Array(g.nr.length * 2); a.set(g.nr); g.nr = a; g.geo.dispose(); g.feld(); };
	let tief = new Float32Array(1024), ordnung = new Uint32Array(1024), eimer = new Uint32Array(1025);
	// Tiefe eines Rauchballens fuer die Ordnung: gleiche Bahn wie im Shader, ohne Wirbel und Taumeln
	const abstand = (o, t, f, k) => { const m = f[o + 16 + 0] , drag = f[o + 13], w = drag > .01 ? (1 - Math.exp(-drag * t)) / drag : t; return (f[o] + f[o + 4] * w - k[0]) * k[3] + (f[o + 1] + f[o + 5] * w - k[1]) * k[4] + (f[o + 2] + f[o + 6] * w - .5 * f[o + 14] * t * t - k[2]) * k[5]; };
	const T = {
		name: 'funken', gruppen, wetter: luft,
		async laden(melde) { ring = new Ring(B, Math.max(8192, Math.round(61440 * B.guete.teilchen)), 6); leben = new Uint32Array(ring.n); eigen.uSaetze.value = ring.bild; await S.laden(melde); S.programm(0, 'ballen', -1); S.programm(0, 'teil', 2); S.programm(0, 'teil', -1); },
		zahl: () => zahl,
		bild(F) {
			S.licht(F); luft.bild(F); const k = F.kopf, jetzt = k.clock[0], l = F.liste('spark'), w = k.wind[0] * k.toneWind[0]; wind.set(.8 * w * 1.6, .6 * w * 1.6, 0); const f = ring.f32, u = ring.u32; if (T.leeren) { zahl = 0; T.leeren = false; }
			let n = Math.min(l.n, ring.n >> 1), ab = ring.kopf; if (n) { const von = l.n - n; if (ab + n > ring.n) ab = 0; const bis = ab + n; let z = 0; for (let i = 0; i < zahl; i++) { const e = leben[i]; if (e < ab || e >= bis) leben[z++] = e; } zahl = z; u.set(l.u32.subarray(von * LANG, (von + n) * LANG), ab * LANG); ring.hoch(ab, n); for (let i = ab; i < bis; i++) leben[zahl++] = i; ring.kopf = bis === ring.n ? 0 : bis; }
			for (const g of gruppen.values()) g.n = 0; const blick = [k.eye[0], k.eye[1], k.eye[2], B.u.uVorn.value.x, B.u.uVorn.value.y, B.u.uVorn.value.z]; let z = 0, r = 0;
			for (let i = 0; i < zahl; i++) { const e = leben[i], o = e * LANG; let t = jetzt - f[o + 3]; if (t < -2048) t += 4096; else if (t > 2048) t -= 4096; if (t >= f[o + 7] || t < -.25) continue; leben[z++] = e; const kind = u[o + 16], bild = kind & 255, satz = kind >>> 8 & 255, merk = kind >>> 24; const ballen = satz === 0 && BALLEN.has(bild), lage = merk & 8 ? 0 : ballen || f[o + 10] < .5 ? 1 : 2; const g = holGruppe(satz, ballen ? 'ballen' : satz ? 'teileigen' : 'teil', satz ? -1 : ballen ? -1 : bild === 2 ? 2 : -1, lage); if (g.n === g.nr.length) platz(g); g.nr[g.n++] = e; }
			zahl = z; for (const g of gruppen.values()) { if (!g.n) continue; if (g.lage === 1 && g.n > 1) ordne(g, blick, jetzt); const a = g.geo.attributes.aNr; a.clearUpdateRanges(); a.addUpdateRange(0, g.n); a.needsUpdate = true; g.geo.instanceCount = g.n; }
		},
		// formen.js ruft die Lagen in der richtigen Reihenfolge: 0 am Boden, 1 Rauch und Koerper, 2 Licht
		lage(P, nr) { if (nr === 2) luft.lage(P); const s = szene; s.children.length = 0; for (const g of gruppen.values()) if (g.n && g.lage === nr) { const m = S.programm(g.satz, g.artname, g.bild); if (!m) continue; g.netz.material = m; s.children.push(g.netz); } if (s.children.length) B.zeichne(s, P.kamera); },
		effekte(P) { if (B.teile.formen?.dirigiert) return; T.lage(P, 0); T.lage(P, 1); T.lage(P, 2); },
		frei() { ring?.frei(); luft.frei(); for (const g of gruppen.values()) g.geo.dispose(); },
	}; const szene = B.netze.szene();
	function ordne(g, blick, jetzt) { const n = g.n, f = ring.f32; if (tief.length < n) { tief = new Float32Array(n * 2); ordnung = new Uint32Array(n * 2); } let lo = 1e9, hi = -1e9; for (let i = 0; i < n; i++) { const o = g.nr[i] * LANG; let t = jetzt - f[o + 3]; if (t < 0) t = 0; const d = abstand(o, t, f, blick); tief[i] = d; if (d < lo) lo = d; if (d > hi) hi = d; } const q = 1023 / Math.max(1e-3, hi - lo); eimer.fill(0); for (let i = 0; i < n; i++) eimer[1023 - ((tief[i] - lo) * q | 0) + 1]++; for (let i = 1; i < 1025; i++) eimer[i] += eimer[i - 1]; for (let i = 0; i < n; i++) ordnung[eimer[1023 - ((tief[i] - lo) * q | 0)]++] = g.nr[i]; g.nr.set(ordnung.subarray(0, n)); }
	return T;
}
