// Wetter um die Kamera: Regen mit Spritzern, Schnee, Asche mit Glut, Sandflug, Pollen. Alles aus der Nummer des Teilchens gerechnet, das Feld haengt an der Welt und laeuft mit der Kamera mit.
// Die Dach-Karte (Tiefe senkrecht von oben) haelt Daecher, Hoehlen und Baldachine trocken und sagt den Spritzern, wo der Regen aufschlaegt.
// Staerken 0..1 aus dem Kopf: rain, snow, ash, sand, pollen. Zum Probieren: B.teile.funken.wetter.setze({ snow: .8 })
const KARTE = 512, HALB = 32, OBEN = 110, UNTEN = 50;
// Schichten: Kasten (Breite, Hoehe) in m, groesste Zahl, Programm
export const SCHICHT = {
	regen: { von: 'rain', art: 0, felder: [[15, 11, 2600], [42, 22, 4200]] }, spritzer: { von: 'rain', art: 1, felder: [[17, 0, 1500]], flach: true }, schnee: { von: 'snow', art: 2, felder: [[14, 9, 3000], [44, 24, 7000]] },
	asche: { von: 'ash', art: 3, felder: [[15, 10, 1300], [44, 22, 2200]] }, sand: { von: 'sand', art: 4, felder: [[16, 6, 3400], [46, 11, 5200]] }, schleier: { von: 'sand', art: 5, felder: [[44, 9, 90]] }, pollen: { von: 'pollen', art: 6, felder: [[16, 8, 420], [44, 16, 700]] },
};
const ECKEN = `
in vec2 position; uniform sampler2D uDach; uniform vec4 uDachK, uFeld; uniform vec2 uStark; uniform vec3 uFxWind; // Karte: Mitte xy, Hoehe oben, Hoehe gesamt. Feld: Breite, Hoehe, Zahl, Saat. Staerke, Wind
#include <fxecke>
out vec2 vUv; out vec3 vWp; flat out vec4 vA; flat out vec3 vLi;
uint mische_(uint h) { h ^= h >> 15u; h *= 0x2C1B3C6Du; h ^= h >> 12u; h *= 0x297A2D39u; h ^= h >> 15u; return h; }
vec4 wurf_(uint n) { uint a = mische_(n * 0x9E3779B1u + 77u), b = mische_(a + 0x85EBCA77u); return vec4(a & 65535u, a >> 16, b & 65535u, b >> 16) / 65536.0; }
float dach(vec2 p) { vec2 q = (p - uDachK.xy) / ${(HALB * 2).toFixed(1)} + 0.5; if (any(lessThan(q, vec2(0.0))) || any(greaterThan(q, vec2(1.0)))) return -1e4; return uDachK.z - textureLod(uDach, q, 0.0).r * uDachK.w; }
void main() {
 vec4 h = wurf_(uint(gl_InstanceID) + uint(uFeld.w) * 65536u), j = wurf_(uint(gl_InstanceID) + uint(uFeld.w) * 65536u + 32768u); float t = uUhr, w = uFeld.x, hoch = uFeld.y, breit, lang, deck = 1.0; vec3 X = vec3(uSicht[0][0], uSicht[1][0], uSicht[2][0]), Y = vec3(uSicht[0][1], uSicht[1][1], uSicht[2][1]), v, p, a = X, b = Y; vec2 q = position; vA = vec4(h.w, 0.0, 0.0, j.w);
#if ART == 1 // Spritzer: Ort wechselt bei jedem Tropfen
 float T = 0.26 + 0.16 * h.z, z = t / T + h.w * 8.0, nr = floor(z); vec4 k = wurf_(uint(gl_InstanceID) * 7u + uint(int(nr)) * 977u + 5u); p.xy = uAuge.xy + uVorn.xy * w * 0.32 + (fract(k.xy + h.xy) - 0.5) * w; p.z = dach(p.xy); bool ring = (gl_InstanceID & 1) == 1; breit = ring ? 0.10 * (0.4 + 0.9 * fract(z)) : 0.045 * (0.6 + 0.8 * k.z); lang = ring ? breit : breit * 1.2; vA.y = fract(z); vA.z = ring ? 1.0 : 0.0; if (ring) { a = vec3(1.0, 0.0, 0.0); b = vec3(0.0, 1.0, 0.0); p.z += 0.02; } else p.z += lang * 0.9; if (p.z < uAuge.z - 14.0 || p.z > uAuge.z + 6.0) deck = 0.0;
#else
 float unter;
 #if ART == 0
 v = vec3(uFxWind.xy * (1.6 + 0.6 * h.w), -10.5 - 2.5 * h.w); breit = 0.0042 + 0.003 * j.x; lang = 0.24 + 0.22 * j.y;
 #elif ART == 2
 v = vec3(uFxWind.xy * (0.55 + 0.3 * h.w), -0.75 - 0.55 * h.w); breit = lang = mix(0.015, 0.040, j.x * j.x);
 #elif ART == 3
 v = vec3(uFxWind.xy * (0.45 + 0.3 * h.w), -0.32 - 0.30 * h.w); breit = lang = mix(0.014, 0.042, j.x * j.x);
 #elif ART == 4
 v = vec3(uFxWind.xy * (4.2 + 2.2 * h.w), -0.25); breit = 0.005 + 0.007 * j.x; lang = 0.14 + 0.30 * j.y;
 #elif ART == 5
 v = vec3(uFxWind.xy * (2.4 + 1.2 * h.w), 0.0); breit = 5.0 + 3.0 * j.x; lang = 2.0 + 1.3 * j.y;
 #else
 v = vec3(uFxWind.xy * 0.22, 0.05 * (h.w - 0.4)); breit = lang = mix(0.008, 0.017, j.x);
 #endif
 vec3 kasten = vec3(w, w, hoch), um = uAuge + vec3(uVorn.xy, 0.0) * w * 0.30 + vec3(0.0, 0.0, hoch * (ART == 4 || ART == 5 ? 0.05 : 0.18)); p = um + (fract(h.xyz + (v * t - um) / kasten) - 0.5) * kasten; vec3 e = (p - um) / kasten; deck = smoothstep(0.5, 0.36, max(abs(e.x), abs(e.y)));
 #if ART == 2 || ART == 3 || ART == 6 // was leicht ist, treibt in Wirbeln
 { vec3 z = p * 0.09 + vec3(0.0, 0.0, t * 0.03); vec3 u_ = textureLod(uRaum, z, 0.0).gba - 0.5; p += u_ * (ART == 6 ? 2.4 : 1.3); p.xy += vec2(sin(t * (1.0 + h.w) + h.x * 40.0), cos(t * (0.8 + h.w) + h.y * 40.0)) * (ART == 6 ? 0.16 : 0.09); }
 #endif
 #if ART == 4
 p.z += 0.25 * sin(p.x * 0.7 + t * 3.0 + h.x * 9.0);
 #endif
 #if ART == 0 || ART == 4
 a = normalize(cross(normalize(uAuge - p), v)); b = normalize(v);
 #elif ART == 3
 { float dr = t * (1.0 + 2.0 * h.w) + h.x * 30.0; vec3 g = normalize(vec3(sin(h.y * 90.0), cos(h.y * 57.0), h.z - 0.5)); a = normalize(cross(g, vec3(0.3, 0.1, 1.0))); vec3 c = cross(g, a); a = a * cos(dr) + g * sin(dr); b = c; }
 #endif
 unter = dach(p.xy); if (p.z < unter - (ART == 5 ? 1.5 : 0.05)) deck = 0.0;
#endif
 float tief = max(dot(p - uAuge, uVorn), 0.05), punkt = tief * length(uStrahlY) * 2.0 * uGroesse.w, fein = 1.0; if (breit < punkt * 0.6) { fein = breit / (punkt * 0.6); breit = punkt * 0.6; } if (lang < punkt * 0.6) lang = punkt * 0.6; if (float(gl_InstanceID) >= uFeld.z * uStark.x) deck = 0.0; deck *= fein * smoothstep(0.25, 1.1, tief);
 vA.y = ART == 1 ? vA.y : deck; vUv = q; vWp = p + a * q.x * breit + b * q.y * lang; float so = schatten(p, vec3(0.0)); fxSonne = so; vec3 l = SONNENLICHT, r = -normalize(uAuge - p); float gegen = pow(clamp(dot(r, uLicht), 0.0, 1.0), 6.0); vLi = HIMMELSLICHT * 0.75 + l * (0.22 + 1.6 * gegen); for (int i = 0; i < uFxLampen; ++i) { vec3 d = uFxLampe[i * 2].xyz - p; float R = uFxLampe[i * 2].w, qd = dot(d, d), k = klemm(1.0 - qd / (R * R)); vLi += uFxLampe[i * 2 + 1].rgb * k * k / (1.0 + qd * 0.35) * 0.6; }
 vA.w = ART == 1 ? deck : j.w; gl_Position = deck <= 0.002 ? vec4(2.0, 2.0, 2.0, 1.0) : clip(vWp); }`;
const FARBE = `
#include <nebel>
#include <tiefe>
in vec2 vUv; in vec3 vWp; flat in vec4 vA; flat in vec3 vLi; uniform vec2 uStark;
#include <fx>
void main() { float d = szeneHier() - abstand(vWp), so = clamp(d / (ART == 5 ? 2.2 : 0.06) + (ART == 1 ? 0.6 : 0.0), 0.0, 1.0), r = length(vUv); if (so <= 0.004) discard; vec4 e; float s = vA.x; vec3 L = vLi;
#if ART == 0
 float m = (1.0 - vUv.x * vUv.x) * smoothstep(1.0, 0.2, abs(vUv.y)); e = vec4(L * 0.55 * m, 0.16 * m) * vA.y; // der Tropfen buendelt das Himmelslicht
#elif ART == 1
 float t = vA.y, m; if (vA.z > 0.5) { m = strich(r - 0.80, 0.09) * (1.0 - t) * 0.55; } else { vec2 p = vUv * vec2(1.0, 0.5) + vec2(0.0, 0.5); float bogen = 0.0; for (int i = 0; i < 5; ++i) { float a = (float(i) - 2.0) * 0.42 + (zufall(float(i) + s * 90.0) - 0.5) * 0.3, g = 0.75 + 0.5 * zufall(float(i) * 3.0 + s * 50.0); vec2 q = vec2(sin(a) * t * 1.1, (g * t * 2.2 - 2.4 * t * t)); bogen = max(bogen, 1.0 - glatt(0.05, 0.13, length(p - q))); } m = max(bogen, (1.0 - glatt(0.0, 0.5, abs(vUv.x) + p.y * 1.4)) * (1.0 - t)) * (1.0 - t * t); } e = vec4(L * 0.85 * m, 0.35 * m) * vA.w;
#elif ART == 2
 float a = atan(vUv.y, vUv.x), m = 1.0 - glatt(0.55, 1.0, r * (1.0 + 0.16 * sin(a * 6.0 + s * 40.0))); vec3 c = mix(vec3(0.42, 0.55, 0.82), vec3(1.0), glatt(-0.9, 0.35, vUv.y + 0.5 * (1.0 - r))); e = vec4(c * L * (1.05 + 0.35 * (1.0 - r)), 1.0) * (m * 0.94 * vA.y); // unten im eigenen Schatten: so liest man die Flocke auch vor hellem Boden
#elif ART == 3
 float n = texture(uFaser, vUv * 0.10 + s * 7.0).r, m = 1.0 - glatt(0.52, 0.62, r * 0.75 + (n - 0.5) * 0.7), glut = step(0.90, s) * (0.5 + 0.5 * sin(uUhr * (6.0 + 9.0 * vA.w) + s * 90.0)); e = vec4(vec3(0.045, 0.040, 0.046) * (0.6 + L), 1.0) * (m * 0.85 * vA.y); e.rgb += vec3(2.6, 0.55, 0.06) * glut * exp(-r * r * 3.0) * vA.y * 1.6;
#elif ART == 4
 float m = (1.0 - vUv.x * vUv.x) * smoothstep(1.0, 0.0, abs(vUv.y)); e = vec4(mix(vec3(0.40, 0.24, 0.11), vec3(0.86, 0.62, 0.36), step(0.45, s)) * L, 1.0) * (m * 0.72 * vA.y);
#elif ART == 5
 vec3 p = vec3(vWp.xy * 0.10 - uWind.xy * uUhr * 0.14 * uWind.z, vWp.z * 0.32); float n = wolke(p * 1.4 + s), m = glatt(0.35, 0.85, n) * glatt(1.0, 0.25, r) * glatt(1.0, 0.55, abs(vUv.y)); e = vec4(mix(vec3(0.62, 0.42, 0.22), vec3(0.86, 0.66, 0.42), glatt(0.5, 0.8, n)) * (L * 0.85 + 0.02), 1.0) * (m * 0.62 * vA.y * uStark.y);
#else
 float m = exp(-r * r * 5.0), z = 0.6 + 0.4 * sin(uUhr * (1.4 + 2.0 * vA.w) + s * 80.0); e = vec4(vec3(1.0, 0.86, 0.46) * (L * 0.9 + 0.12) * z * 1.5, 0.35) * (m * vA.y);
#endif
 e *= so; if (e.r + e.g + e.b + e.a < 0.002) discard; vec4 ferne = dunst(vWp); e.rgb = mix(e.rgb, ferne.rgb * e.a, ferne.a); o = e; }`;

export function wetter(B, S, wind) {
	const { THREE, netze } = B, W = value => ({ value }), karte = { t: null, k: null, vp: new THREE.Matrix4(), x: 1e9, y: 1e9, z: 0, bild: -999 }, gemein = { uDach: W(null), uDachK: W(new THREE.Vector4(0, 0, 0, 1)), uFxWind: W(wind) }, zuege = [], stoffe = {}, stark = {}; let eigen = null, gross = 1; const szene = netze.szene();
	const ecken = new THREE.BufferAttribute(new Float32Array([-1, -1, 1, -1, 1, 1, -1, 1]), 2), index = new THREE.BufferAttribute(new Uint16Array([0, 1, 2, 0, 2, 3]), 1);
	for (const [n, l] of Object.entries(SCHICHT)) { S.art('wetter' + l.art, { ecken: ECKEN, farbe: FARBE, text: 'void wetter_(vec3 p) { wolke(p); klemm(0.); strich(0., 1.); zufall(0.); glatt(0., 1., 0.); }', wurzel: 'wetter_', eckwurzeln: ['klemm'], mischung: 'schein', tiefe: 'lesen', uniforms: { ...gemein, uFeld: W(new THREE.Vector4()), uStark: W(new THREE.Vector2()) }, defines: { ART: l.art } }); }
	function dachkarte(F) { // von oben, alle 5 m Weg und alle 2 s neu
		const e = F.kopf.eye; if (Math.hypot(e[0] - karte.x, e[1] - karte.y) < 5 && Math.abs(e[2] - karte.z) < 12 && F.nr - karte.bild < 120) return; if (!karte.t) { karte.t = B.tiefenbild(KARTE, KARTE, false); karte.k = new THREE.OrthographicCamera(); karte.k.matrixAutoUpdate = karte.k.matrixWorldAutoUpdate = false; gemein.uDach.value = karte.t.tiefe; }
		const r = 2 * HALB / KARTE, x = Math.round(e[0] / r) * r, y = Math.round(e[1] / r) * r, o = e[2] + OBEN, k = karte.k; Object.assign(karte, { x: e[0], y: e[1], z: e[2], bild: F.nr }); k.matrixWorld.set(1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, o, 0, 0, 0, 1); k.matrixWorldInverse.copy(k.matrixWorld).invert(); k.projectionMatrix.makeOrthographic(-HALB, HALB, HALB, -HALB, 0, OBEN + UNTEN); k.position.set(x, y, o); karte.vp.multiplyMatrices(k.projectionMatrix, k.matrixWorldInverse); gemein.uDachK.value.set(x, y, o, OBEN + UNTEN);
		B.renderer.setRenderTarget(karte.t.rt); B.renderer.clear(false, true, false); const P = { kamera: k, art: 'schatten', kaskade: 9, stufe: 1, gras: false, texel: r, halb: HALB, sicht: B.sichtAus(karte.vp), ruhend: undefined }; for (const n of ['welt', 'fluss', 'pflanzen']) B.teile[n]?.schatten?.(P);
	}
	const T = {
		stark, setze(o) { eigen = o; }, async laden() {},
		bild(F) {
			const k = F.kopf, w = n => Math.min(1, Math.max(0, eigen?.[n] ?? k[n]?.[0] ?? 0)); zuege.length = 0; let an = false; gross = B.guete.teilchen ?? 1; if (k.under[0] > .5) return; for (const [n, l] of Object.entries(SCHICHT)) { const s = stark[n] = w(l.von); if (s < .02) continue; an = true; const [st] = [stoffe[n]]; if (!st) { if (st === undefined) { stoffe[n] = null; const machen = async () => { await S.hol(0).ruht; const m = l.felder.map((f, i) => { const u = S.arten.get('wetter' + l.art); u.uniforms = { ...gemein, uFeld: W(new THREE.Vector4(f[0], f[1], 0, l.art * 4 + i)), uStark: W(new THREE.Vector2()) }; return S.bau(S.hol(0).text, 'wetter' + l.art, -1, 'wetter ' + n); }); await B.uebersetze(m); stoffe[n] = m.map((m, i) => { const g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', ecken); g.setIndex(index); return { m, f: l.felder[i], netz: netze.netz(g, m) }; }); }; const p = machen().catch(e => { S.fehler.push('wetter ' + n + ': ' + e.message); console.error(e); }); S.offen.add(p); p.finally(() => S.offen.delete(p)); } continue; }
				for (const z of st) { const zahl = Math.ceil(z.f[2] * gross * Math.min(1, .12 + .88 * s)); z.m.uniforms.uFeld.value.z = zahl; z.m.uniforms.uStark.value.set(1, s); z.netz.geometry.instanceCount = zahl; zuege.push(z.netz); } }
			if (an) dachkarte(F);
		},
		lage(P) { if (!zuege.length) return; szene.children.length = 0; szene.children.push(...zuege); B.zeichne(szene, P.kamera); }, frei() { karte.t?.frei(); },
	};
	return T;
}
