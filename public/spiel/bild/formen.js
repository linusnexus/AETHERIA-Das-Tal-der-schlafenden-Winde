// Teil «formen»: Karten, Strahlen, Roehren, Kuppeln, Ringe, Waende, Sicheln (Shape, 112 Byte), Aufkleber auf dem Boden, Verzerrung und feste Koerper (Splitter, Schollen, Dornen).
// Geborene Formen (born) liegen in einem Ring auf der Grafikkarte, gehaltene (live) werden je Bild neu geschrieben. Der Eckenshader baut jede Form aus einem Gitter u, v.
// «formen» ordnet alles Durchsichtige: Boden-Teilchen, Rauch, Formen von hinten nach vorn, Baender, Licht-Teilchen.
import { saetze, Ring, FORM, FERNE } from './saetze.js';
import { koerperteil } from './brocken.js';
import altfx from './altfx.js';
const N = 2048, LIVE = 512, LANG = 28, GEHALTEN = 0x80000000, K = { Card: 0, Plane: 1, Beam: 2, Tube: 3, Dome: 4, Ball: 5, Cone: 6, Ring: 7, Wall: 8, Arc: 9, Decal: 10, Shard: 11, Slab: 12 }, GITTER = [0, 0, 1, 2, 2, 2, 2, 3, 3, 3], WARP = 1, LICHT = 4, BLEIBT = 16;

const ECKEN = `${FORM}
#include <fxecke>
in vec2 position; in uint aNr;
flat out ivec3 vI; flat out vec4 vA, vB, vC0, vC1, vArg; flat out vec2 vMass; out vec2 vUv; out vec3 vWp, vNo, vTx, vTy, vTag; out vec4 vClip; out float vSonne;
void main() {
 Gestalt g = form_(aNr); vec2 q = position; float s = g.gross, tau = 6.2831853, zu = 0.0, schutz = 1.0, dr = g.dreh * (g.halt ? uUhr : g.alt), sm = max(max(g.s0, g.s1), 0.02); vec3 D, U, W, p, n, tx, ty; vec2 uv = q, m;
 if (g.form == 0) { // Karte: y folgt der Richtung d im Bild, arg[0] streckt sie in der Hoehe
  vec3 Z = normalize(uAuge - g.p), o = vec3(uSicht[0][1], uSicht[1][1], uSicht[2][1]); o = normalize(o - Z * dot(o, Z)); vec3 h = g.d - Z * dot(g.d, Z); float l = length(h) / max(length(g.d), 1e-5); vec3 Y = normalize(mix(o, h / max(length(h), 1e-5), smoothstep(0.12, 0.35, l)) + 1e-5 * o), X = cross(Z, Y); float c = cos(dr), i = sin(dr); tx = X * c + Y * i; ty = Y * c - X * i; uv = q * 2.0 - 1.0; float hoch = g.arg.x > 0.0 ? g.arg.x : 1.0; p = g.p + tx * uv.x * s + ty * uv.y * s * hoch; n = Z; m = vec2(sm, sm * hoch) * 2.0; zu = min(s * 0.5, 0.5);
  float tief = max(dot(g.p - uAuge, uVorn), 0.2); schutz = clamp(0.42 * tief * length(uStrahlY) * 2.0 / max(s, 1e-3), 0.18, 1.0); }
 else if (g.form == 1) { achsen(g.d, g.u, dr, D, U, W); uv = q * 2.0 - 1.0; p = g.p + (U * uv.x + W * uv.y) * s; n = D; tx = U; ty = W; m = vec2(sm * 2.0); }
 else if (g.form == 2) { // Strahl: arg[0] Anteil des Lebens, bis die Spitze d erreicht
  vec3 L = g.d - g.p; float l0 = length(L); L /= max(l0, 1e-4); float l = l0 * (g.arg.x > 0.0 ? clamp(g.k / g.arg.x, 0.0, 1.0) : 1.0), x = q.x * l + (g.bild == 16 ? (q.x - 0.5) * sm * 2.0 : 0.0); p = g.p + L * x; vec3 Z = normalize(uAuge - p), y = cross(Z, L); float sy = length(y); y = sy > 0.04 ? y / sy : normalize(y + vec3(uSicht[0][0], uSicht[1][0], uSicht[2][0]) * 0.02); uv = vec2(q.x, q.y * 2.0 - 1.0); p += y * uv.y * s; n = normalize(cross(L, y)); tx = L; ty = y; m = vec2(max(l0, 0.01), sm * 2.0); zu = min(s * 0.4, 0.3); }
 else if (g.form == 3 || g.form == 6) { // Roehre und Kegel (Spitze p, Oeffnung d)
  vec3 L = g.d - g.p; float l0 = length(L), l = l0 * (g.arg.x > 0.0 ? clamp(g.k / g.arg.x, 0.0, 1.0) : 1.0); achsen(L, g.u, dr, D, U, W); float a = q.x * tau, r = g.form == 3 ? s : s * q.y * (g.arg.x > 0.0 ? l / max(l0, 1e-3) : 1.0); vec3 e = U * cos(a) + W * sin(a); p = g.p + D * q.y * l + e * r; n = g.form == 3 ? e : normalize(e * l0 - D * s); tx = W * cos(a) - U * sin(a); ty = D; m = vec2(tau * sm * (g.form == 3 ? 1.0 : 0.6), max(l0, 0.01)); }
 else if (g.form == 4 || g.form == 5) { achsen(g.d, g.u, dr, D, U, W); float a = q.x * tau, b = g.form == 4 ? q.y * tau * 0.25 : (q.y - 0.5) * tau * 0.5; vec3 e = U * cos(a) + W * sin(a); n = e * cos(b) + D * sin(b); p = g.p + n * s; tx = W * cos(a) - U * sin(a); ty = D * cos(b) - e * sin(b); m = vec2(tau * sm, sm * tau * (g.form == 4 ? 0.25 : 0.5)); }
 else if (g.form == 7) { achsen(g.d, g.u, dr, D, U, W); float a = q.x * tau; vec3 e = U * cos(a) + W * sin(a); uv.y = q.y * 2.0 - 1.0; p = g.p + e * max(s + uv.y * g.w * 0.5, 0.0); n = D; tx = W * cos(a) - U * sin(a); ty = e; m = vec2(tau * sm, g.w); }
 else if (g.form == 8) { achsen(g.d, g.u, dr, D, U, W); float a = q.x * tau, k = g.arg.x > 0.0 ? mix(1.0, g.arg.x, q.y * q.y) : 1.0; vec3 e = U * cos(a) + W * sin(a); p = g.p + e * s * k + D * q.y * g.w; n = e; /* Wand: arg[0] Weite am oberen Rand, 1.4 oeffnet sich wie ein Trichter */ tx = W * cos(a) - U * sin(a); ty = D; m = vec2(tau * sm, g.w); }
 else { vec3 zu_ = normalize(uAuge - g.p), D0 = normalize(g.d); float offen_ = dot(zu_, D0); achsen(D0 + zu_ * (smoothstep(-0.24, -0.06, offen_) * 2.0 - 1.0) * min(0.46, 0.85 / max(s, 0.1)), g.u, dr, D, U, W); float a = (q.x * 2.0 - 1.0) * (g.arg.x > 0.0 ? g.arg.x : 1.0); vec3 e = U * cos(a) + W * sin(a); uv.y = q.y * 2.0 - 1.0; float tiefe_ = 1.0 - q.y, schmal_ = min(0.58, 0.46 * (g.arg.x > 0.0 ? g.arg.x : 1.0)), breit_ = min(g.w, s * schmal_), ein = breit_ * tiefe_; /* nie bis zur Mitte und nie breiter als ein Viertel der Laenge, sonst wird aus der Sichel ein Tortenstueck */ vec3 rand_ = g.p + e * s, V = normalize(uAuge - rand_); float c = dot(V, D), dreh_ = (g.arg.y > 0.0 ? g.arg.y : 0.35) * tiefe_; float hin = smoothstep(-0.24, -0.06, offen_) * 2.0 - 1.0; /* eine Seite fuer die ganze Sichel, sonst faltet sie sich */ vec3 K = normalize(D * dot(V, e) * hin - e * max(c * hin, 0.22)); p = rand_ + normalize(mix(-e, K, dreh_)) * ein; n = normalize(mix(D * (c < 0.0 ? -1.0 : 1.0), V, 0.5)); tx = W * cos(a) - U * sin(a); ty = e; m = vec2(2.0 * max(g.arg.x, 0.1) * sm, min(g.w, sm * schmal_)); zu = 0.1; } // Sichel: die Ebene neigt sich hoechstens 25 Grad (aussen nie mehr als .85 m) zum Auge, die Flaeche dahinter noch etwas mehr wie eine Schale. So bleibt sie auch auf Augenhoehe eine Sichel (arg[1] Schale, .35)
#ifdef FX_HEBT
 { FxIn f; f.uv = uv; f.t = g.k; f.age = g.alt; f.life = g.halt ? 0.0 : g.leben; f.seed = g.saat; f.glow = g.glow; f.now = uUhr; f.c0 = g.c0; f.c1 = g.c1; f.arg = g.arg; f.wp = p; f.n = n; f.v = normalize(uAuge - p); f.weich = 1.0; f.mass = m; f.form = g.form; f.tx = tx; f.ty = ty; f.tag = vec3(1.0); p = lift(g.bild, p, f); }
#endif
 vUv = uv; vWp = p; vNo = n; vTx = tx; vTy = ty; vMass = m; vI = ivec3(g.form, g.bild, g.merk); vA = vec4(g.k, g.halt ? uUhr : g.alt, g.halt ? 0.0 : g.leben, g.saat); vB = vec4(g.glow * schutz, max(g.weich, 0.02), g.schwund, zu); vC0 = g.c0; vC1 = g.c1; vArg = g.arg; vSonne = 1.0; vTag = vec3(1.0);
 if ((g.merk & 4) != 0) { vSonne = schatten(p, vec3(0.0)); fxSonne = vSonne; vTag = beschienen(p, n, vec3(1.0)); }
 gl_Position = clip(p); if (g.schwund <= 0.0 || s <= 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0); vClip = gl_Position; }`;
const EINGANG = 'flat in ivec3 vI; flat in vec4 vA, vB, vC0, vC1, vArg; flat in vec2 vMass; in vec2 vUv; in vec3 vWp, vNo, vTx, vTy, vTag; in vec4 vClip; in float vSonne;';
const FXIN = 'FxIn f; f.uv = vUv; f.t = vA.x; f.age = vA.y; f.life = vA.z; f.seed = vA.w; f.glow = vB.x; f.now = uUhr; f.c0 = vC0; f.c1 = vC1; f.arg = vArg; f.wp = vWp; f.n = n; f.v = v; f.weich = so; f.mass = vMass; f.form = vI.x; f.tx = vTx; f.ty = vTy; f.tag = vTag; fxSonne = vSonne;';
// Weiche Schnitte. Flache Ringe duerfen ueber kleine Buckel des Bodens laufen, aber nie ueber Beine
const SCHNITT = `vec3 n = normalize(vNo), v = normalize(uAuge - vWp); float ab = abstand(vWp), d = sz - ab + vB.w, so; if ((vI.z & 8) != 0) so = step(0.0, d); else so = clamp(d / vB.y, 0.0, 1.0);
 if (vI.x == 7 || vI.x == 1) { vec4 ge = textureLod(uGeo, sv, 0.0); float tol = 0.15 / max(abs(dot(n, v)), 0.12); if ((int(ge.w * 255.0 + 0.5) & MERK_KOERPER) == 0 && dot(oktUm(ge.xy * 2.0 - 1.0), n) > 0.5) so = max(so, smoothstep(-tol, -tol * 0.35, d)); }
 if ((vI.z & 2) != 0) so = max(so, smoothstep(-3.0, -0.1, d) * 0.6); so *= smoothstep(0.10, vI.x == 0 ? 0.35 + min(vMass.x * 0.4, 0.9) : 0.45, ab) * vB.z;
 if ((vI.z & 32) != 0) so *= step(dot(n, v), 0.0) * smoothstep(0.6, 3.0, ab); /* Rand des Kampfplatzes: die Seite zwischen Kamera und Figur bleibt frei */`;
export const GRENZE = `${FERNE} vec4 grenze(vec4 e, vec3 ort) { e = inDunst(e, ort); float m = max(max(e.r, e.g), e.b); return m > 4.5 ? vec4(e.rgb * ((4.5 + 4.5 * (1.0 - exp((4.5 - m) / 4.5))) / m), e.a) : e; }`; // Dunst und Obergrenze 9: der Farbton bleibt, der Lichthof frisst nicht das Bild
const FARBE = `
#include <nebel>
#include <tiefe>
${EINGANG}
${GRENZE}
#include <fx>
void main() { vec2 sv = gl_FragCoord.xy * uGroesse.zw; float sz = szeneHier(); ${SCHNITT} if (so <= 0.003) discard; ${FXIN}
 vec4 e = look(FX_BILD < 0 ? vI.y : FX_BILD, f) * so; if (e.r + e.g + e.b + e.a < 0.003) discard; o = grenze(e, vWp); }`;
const WARPFARBE = `
#include <tiefe>
${EINGANG}
#include <fx>
void main() { vec2 sv = vClip.xy / vClip.w * 0.5 + 0.5; float sz = szene(sv); ${SCHNITT} if (so <= 0.003) discard; ${FXIN}
 vec2 e = bend(FX_BILD < 0 ? vI.y : FX_BILD, f) * so; // eine kleine Welle darf das Bild nur so weit schieben, wie sie selbst gross ist, sonst faltet sie es und Koerper dahinter zerfliessen
 if (vI.x <= 1) { float gross = max(length(dFdx(sv)), length(dFdy(sv))) / max(max(length(dFdx(vUv)), length(dFdy(vUv))), 1e-6); e *= min(1.0, 0.030 * gross / max(length(e), 1e-6)); } o = vec4(e, 0.0, 0.0); }`;

// Aufkleber: Kasten um die Stelle, die Zeichnung liegt auf dem, was die Tiefe zeigt. Laub nur knapp ueber dem Boden, sonst zieht sie sich an Baeumen zu Saeulen hoch
const BODENECKEN = `${FORM}
in vec3 position; in uint aNr; flat out ivec3 vI; flat out vec4 vA, vB, vC0, vC1, vArg; flat out vec3 vP, vD, vU, vW; flat out vec2 vHoch;
void main() { Gestalt g = form_(aNr); vec3 D, U, W; achsen(g.d, g.u, g.dreh * (g.halt ? uUhr : g.alt), D, U, W); float h = clamp(g.gross * 0.35, 0.5, 2.5); vP = g.p; vD = D; vU = U; vW = W; vHoch = vec2(g.gross, h); vI = ivec3(g.form, g.bild, g.merk); vA = vec4(g.k, g.halt ? uUhr : g.alt, g.halt ? 0.0 : g.leben, g.saat); vB = vec4(g.glow, 0.0, g.schwund, 0.0); vC0 = g.c0; vC1 = g.c1; vArg = g.arg; gl_Position = clip(g.p + (U * position.x + W * position.y) * g.gross + D * position.z * h); if (g.schwund <= 0.0 || g.gross <= 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0); }`;
const BODENFARBE = `
#include <nebel>
#include <tiefe>
flat in ivec3 vI; flat in vec4 vA, vB, vC0, vC1, vArg; flat in vec3 vP, vD, vU, vW; flat in vec2 vHoch;
${GRENZE}
#include <fx>
void main() { ivec2 px = ivec2(gl_FragCoord.xy); float roh = texelFetch(uTiefe, px, 0).r; vec3 P = uAuge + strahl(gl_FragCoord.xy * uGroesse.zw) * meter(roh), r = P - vP; vec4 ge = texelFetch(uGeo, px, 0); int merk = int(ge.w * 255.0 + 0.5), st = int(ge.z * 255.0 + 0.5); bool kraut = st == 16 || st == 17; vec3 N = oktUm(ge.xy * 2.0 - 1.0); float h = dot(r, vD), licht_ = schatten(P, N);
 vec2 q = vec2(dot(r, vU), dot(r, vW)) / vHoch.x; float so = (kraut ? (st == 16 ? 1.0 - smoothstep(0.25, 0.7, abs(h)) : 1.0) : smoothstep(0.28, 0.60, dot(N, vD))) * (1.0 - smoothstep(0.55, 1.0, abs(h) / vHoch.y)) * smoothstep(0.12, 0.5, abstand(P)) * vB.z; if (roh >= 1.0 || max(abs(q.x), abs(q.y)) > 1.0 || so <= 0.003 || (merk & MERK_KOERPER) != 0) discard;
 FxIn f; f.uv = q; f.t = vA.x; f.age = vA.y; f.life = vA.z; f.seed = vA.w; f.glow = vB.x; f.now = uUhr; f.c0 = vC0; f.c1 = vC1; f.arg = vArg; f.wp = P; f.n = N; f.v = normalize(uAuge - P); f.weich = so; f.mass = vec2(vHoch.x * 2.0); f.form = F_DECAL; f.tx = vU; f.ty = vW; f.tag = vec3(1.0); fxSonne = licht_;
 vec4 e = look(FX_BILD < 0 ? vI.y : FX_BILD, f) * so; if (e.r + e.g + e.b + e.a < 0.003) discard; o = grenze(e, P); }`;

export default function formen(B) {
	const { THREE, netze } = B, S = saetze(B), eigen = { uSaetze: { value: null }, uSatzTexel: { value: 7 }, uSatzZeile: { value: 64 } }; let ring, jetzt = 0; const leben = new Uint32Array(N); let zahl = 0; const koerper = koerperteil(B, S, eigen), alt = altfx(B);
	const grund = { uniforms: eigen, eckwurzeln: ['beschienen', 'klemm', 'glatt'], lift: true }; S.art('form', { ...grund, ecken: ECKEN, farbe: FARBE, wurzel: 'look', mischung: 'schein' }); S.art('warp', { ...grund, ecken: ECKEN, farbe: WARPFARBE, wurzel: 'bend', mischung: 'verzerrung' }); S.art('boden', { uniforms: eigen, ecken: BODENECKEN, farbe: BODENFARBE, wurzel: 'look', mischung: 'aufkleber', seite: 'hinten' });
	const gitter = (n, m) => { const e = [], x = []; for (let j = 0; j <= m; j++) for (let i = 0; i <= n; i++) e.push(i / n, j / m); for (let j = 0; j < m; j++) for (let i = 0; i < n; i++) { const a = j * (n + 1) + i; x.push(a, a + 1, a + n + 2, a, a + n + 2, a + n + 1); } return { ecken: new THREE.BufferAttribute(new Float32Array(e), 2), index: new THREE.BufferAttribute(new Uint16Array(x), 1) }; };
	const kasten = { ecken: new THREE.BufferAttribute(new Float32Array([-1, -1, -1, 1, -1, -1, 1, 1, -1, -1, 1, -1, -1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1, 1]), 3), index: new THREE.BufferAttribute(new Uint16Array([0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 2, 3, 7, 2, 7, 6, 1, 2, 6, 1, 6, 5, 3, 0, 4, 3, 4, 7]), 1) };
	const netzformen = [gitter(12, 12), gitter(20, 2), gitter(56, 14), gitter(96, 6)], einfach = gitter(1, 1);
	// Jeder Zug hat ein eigenes kleines Feld mit den Nummern seiner Datensaetze und je Gitter eine Geometrie dazu
	const zuege = []; let belegt = 0; const zug = n => { let z = zuege[belegt++]; if (!z) zuege.push(z = { nr: null, geo: new Map(), netz: netze.netz(new THREE.BufferGeometry(), null) }); if (!z.nr || z.nr.array.length < n) { for (const g of z.geo.values()) g.dispose(); z.geo.clear(); z.nr = new THREE.InstancedBufferAttribute(new Uint32Array(Math.max(16, n * 2)), 1); z.nr.setUsage(THREE.DynamicDrawUsage); } return z; };
	const geometrie = (z, form, n) => { let g = z.geo.get(form); if (!g) { g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', form.ecken); g.setIndex(form.index); g.setAttribute('aNr', z.nr); z.geo.set(form, g); } g.instanceCount = n; return g; };
	const liste = { form: [], boden: [], warp: [] }, szene = netze.szene();
	const mitte = (f, o, form) => { const p = [f[o], f[o + 1], f[o + 2]], s = Math.max(f[o + 12], f[o + 13]); if (form === K.Beam || form === K.Tube || form === K.Cone) { const l = Math.hypot(f[o + 4] - p[0], f[o + 5] - p[1], f[o + 6] - p[2]); return [(p[0] + f[o + 4]) / 2, (p[1] + f[o + 5]) / 2, (p[2] + f[o + 6]) / 2, l / 2 + s]; } return [...p, form === K.Wall ? s + f[o + 14] : form === K.Card || form === K.Plane || form === K.Decal ? s * 1.45 * Math.max(1, form ? 1 : f[o + 22]) : s + f[o + 14] * .5]; };
	function nimm(F, nr, halt) {
		const f = ring.f32, u = ring.u32, o = nr * LANG, kind = u[o + 19], form = kind & 255, bild = kind >>> 8 & 255, satz = kind >>> 16 & 255, merk = u[o + 20], [x, y, z, r] = mitte(f, o, form), e = F.kopf.eye, V = B.u.uVorn.value, id = halt ? (nr | GEHALTEN) >>> 0 : nr;
		if (form === K.Shard || form === K.Slab || form === K.Cone && merk & LICHT) { koerper.nimm(id, form, [x, y, z, form === K.Cone ? r : r + Math.abs(f[o + 14]) * 1.2 + 1]); return; } if (!F.sicht.xyz(x, y, z, r)) return;
		const dx = x - e[0], dy = y - e[1], dz = z - e[2], weit = Math.hypot(dx, dy, dz), innen = weit < r && form >= K.Tube && form <= K.Cone || form === K.Wall && weit < r; const t = { id, satz, bild, form, art: merk & WARP ? 'warp' : form === K.Decal ? 'boden' : 'form', tief: dx * V.x + dy * V.y + dz * V.z + (innen ? r * 2 : 0), nr: halt ? 1e9 + nr : (nr - ring.kopf + N) % N }; liste[t.art].push(t);
	}
	// Von hinten nach vorn in Scheiben bis 3 m Tiefe; innerhalb einer Scheibe gilt die Reihenfolge, in der der Effekt seine Lagen gezeigt hat
	function ordne(l) { l.sort((a, b) => b.tief - a.tief); for (let i = 0; i < l.length;) { let j = i + 1; while (j < l.length && l[j - 1].tief - l[j].tief < .6 && l[i].tief - l[j].tief < 3) j++; if (j - i > 1) { const t = l.slice(i, j).sort((a, b) => a.nr - b.nr); for (let k = 0; k < t.length; k++) l[i + k] = t[k]; } i = j; } }
	function zeige(P, l, kastenform) {
		if (!l.length) return; szene.children.length = 0; for (let i = 0; i < l.length;) { const a = l[i], hebt = S.hol(a.satz).text?.includes('FX_LIFT'), gi = kastenform ?? (a.form < 2 && !hebt ? einfach : netzformen[GITTER[a.form]]); let j = i + 1; while (j < l.length && l[j].satz === a.satz && l[j].bild === a.bild && GITTER[l[j].form] === GITTER[a.form]) j++; const m = S.programm(a.satz, a.art, a.bild); if (m) { const z = zug(j - i), f = z.nr; for (let k = i; k < j; k++) f.array[k - i] = l[k].id; f.clearUpdateRanges(); f.addUpdateRange(0, j - i); f.needsUpdate = true; z.netz.geometry = geometrie(z, gi, j - i); z.netz.material = m; szene.children.push(z.netz); } i = j; }
		if (szene.children.length) B.zeichne(szene, P.kamera);
	}
	const T = {
		name: 'formen', dirigiert: true, koerper, liste,
		async laden(melde) { ring = new Ring(B, N + LIVE, 7, 64); eigen.uSaetze.value = ring.bild; await S.laden(w => melde?.(w * .7)); await koerper.laden(); for (const b of [0, 1, 4]) S.programm(0, 'form', b); S.programm(0, 'boden', 11); S.programm(0, 'warp', 30); },
		bild(F) { alt.bild(F.kopf);
			S.licht(F); jetzt = F.kopf.clock[0]; belegt = 0; liste.form.length = liste.boden.length = liste.warp.length = 0; koerper.leer(); if (T.leeren) { zahl = 0; T.leeren = false; }
			const g = F.liste('born'), f = ring.f32, u = ring.u32; let n = Math.min(g.n, N >> 1); if (n) { let ab = ring.kopf; if (ab + n > N) ab = 0; const bis = ab + n; let z = 0; for (let i = 0; i < zahl; i++) { const e = leben[i]; if (e < ab || e >= bis) leben[z++] = e; } zahl = z; u.set(g.u32.subarray((g.n - n) * LANG, g.n * LANG), ab * LANG); ring.hoch(ab, n); for (let i = ab; i < bis; i++) leben[zahl++] = i; ring.kopf = bis === N ? 0 : bis; }
			const h = F.liste('live'), m = Math.min(h.n, LIVE); if (m) { u.set(h.u32.subarray(0, m * LANG), N * LANG); ring.hoch(N, m); }
			let z = 0; for (let i = 0; i < zahl; i++) { const e = leben[i], o = e * LANG; let t = jetzt - f[o + 3]; if (t < -2048) t += 4096; else if (t > 2048) t -= 4096; const l = f[o + 7]; if (t >= l + (u[o + 20] & BLEIBT ? Math.min(l * .5, 8) : 0) || t < -.25) continue; leben[z++] = e; nimm(F, e, false); } zahl = z; for (let i = 0; i < m; i++) nimm(F, N + i, true); ordne(liste.form); liste.boden.sort((a, b) => a.nr - b.nr); koerper.fertig();
		},
		schatten(P) { koerper.schatten(P); }, fest(P) { koerper.fest(P); },
		aufkleber(P) { zeige(P, liste.boden, kasten); },
		effekte(P) { const f = B.teile.funken, b = B.teile.spuren; f?.lage?.(P, 0); f?.lage?.(P, 1); zeige(P, liste.form); b?.lage?.(P); f?.lage?.(P, 2); },
		verzerrungAn: () => liste.warp.length > 0, verzerrung(P) { zeige(P, liste.warp); },
		zahl: () => zahl, frei() { ring?.frei(); for (const z of zuege) for (const g of z.geo.values()) g.dispose(); koerper.frei(); },
	};
	return T;
}
