// Teil «zeichen»: Bodenzeichen (SignDraw), fuer alle Gegner gleich und ueber allen Effekten. Der Rand liegt genau auf der Trefferflaeche, die Fuellung erreicht ihn im Augenblick des Treffers.
// Jede Bedeutung hat eine eigene Gestalt, damit sie ohne Farbe lesbar bleibt: Disc Pfeile hinaus, Ring Sprossen zum Ueberspringen, Sector Pfeile nach hinten herum, Strip Pfeile zur Seite, Safe Pfeile hinein, Wave laufende Welle.
// Hueter aus dem Baukasten haben eigene Farben und ein eigenes Muster (muster_). Blass: laesst sich abwehren, satt mit Zacken: nur ausweichen.
// Schwere Schlaege: doppelter Rand mit Zacken. p Mitte (Strip: Anfang), yaw Richtung, Safe: r0 sicherer Kreis, r1 Ende der Gefahr (r0 = 0: r1 ist der sichere Kreis), Wave: laeuft von r0 nach r1, half Breite.
import { Ring } from './saetze.js';
const PLATZ = 128;
const ECKEN = `
uniform highp usampler2D uZeichen; in vec3 position; in uint aNr; flat out vec4 vP, vR, vC; flat out vec3 vF; flat out ivec3 vI;
void main() { int n = int(aNr); uvec4 a = texelFetch(uZeichen, ivec2(n * 3, 0), 0), b = texelFetch(uZeichen, ivec2(n * 3 + 1, 0), 0), c = texelFetch(uZeichen, ivec2(n * 3 + 2, 0), 0); vP = uintBitsToFloat(a); vR = uintBitsToFloat(b); vF = vec3(uintBitsToFloat(c.xy), 0.0); vC = farbe32(c.z); vI = ivec3(int(c.w & 255u), int((c.w >> 8) & 255u), int((c.w >> 16) & 255u)); float r = max(vR.x, vR.y) + 0.6, k = cos(vP.w), s = sin(vP.w); vec2 q = position.xy * r; if (vI.x == 3) q = vec2(vR.w * 0.5 + position.x * (vR.w * 0.5 + 0.6), position.y * (vR.z + 0.6)); if (vI.x == 5) q = position.xy * (r + vR.z); vF.z = max(r * 0.12, 1.6); gl_Position = vF.y <= 0.0 ? vec4(2.0, 2.0, 2.0, 1.0) : clip(vP.xyz + vec3(q.x * k - q.y * s, q.x * s + q.y * k, position.z * vF.z)); }`;
const FARBE = `
#include <tiefe>
flat in vec4 vP, vR, vC; flat in vec3 vF; flat in ivec3 vI;
#include <fx>
vec3 gluehend(vec3 c) { float m = max(max(c.r, c.g), max(c.b, 1e-3)); return m * 1.1 * pow(c / m, vec3(0.42)); } // heller im eigenen Ton: Orange wird gelb, nie rosa
float linie(float d, float w, float px) { return 1.0 - smoothstep(w - px * 0.5, w + px * 0.8, abs(d)); }
float innen_(float d, float px) { return 1.0 - smoothstep(-px * 0.5, px * 0.7, d); }
float pfeil(vec2 p, float w, float px) { float d = abs(p.x + abs(p.y) * 0.75) - w; return innen_(d * 0.8, px) * innen_(abs(p.y) - 0.30, px); } // Winkel, Spitze nach +x, Feld -.5 .. .5
// Handschrift des Hueters in der Flaeche (SignDraw.muster). q in Metern, r Abstand, a Winkel. Nur Linien, damit Rand und Fuellung das Wort behalten
float netz_(float x, float w, float px) { return linie(abs(fract(x) - 0.5) - 0.5, w, px); }
float muster_(int m, vec2 q, float r, float a, float px) {
 if (m == 1) { float d = sprung(q * 0.75 + vP.xy); return 1.0 - smoothstep(0.05, 0.10 + px, d); } // Kruste
 if (m == 2) { vec2 z = q * 1.15; z.x += 0.5 * mod(floor(z.y), 2.0); vec2 f = fract(z) - 0.5; return linie(max(abs(f.x), abs(f.y)) - 0.36, 0.05, px * 1.15); } // Hammerschlag
 if (m == 3) { float n = max(8.0, floor(r * 1.6 + 0.5) * 6.0), y = r * 1.1, f = fract(y), b = abs(fract(a / 6.2831853 * n + 0.5 * mod(floor(y), 2.0)) - 0.5) * 2.0; return max(linie(f - 0.35 - 0.55 * sqrt(max(1.0 - b * b, 0.0)), 0.06, px), linie(length(vec2(b * 0.8, f - 0.45)) - 0.12, 0.04, px)); } // Spitze
 if (m == 4) { vec2 z = q * 0.8; float l = 0.0; for (int i = 0; i < 3; ++i) { float w = float(i) * 1.0471976, x = dot(z, vec2(cos(w), sin(w))), y = dot(z, vec2(-sin(w), cos(w))); l = max(l, linie(fract(x) - 0.5, 0.035, px) * step(0.45, fract(y * 0.5 + floor(x) * 0.37))); } return l; } // Eisnadeln
 if (m == 5) { float d = sprung(q * 0.42 + vP.xy), k = 1.0 - smoothstep(0.03, 0.06 + px, d); return max(k, linie(fract((q.x + q.y * 0.4) * 1.4) - 0.5, 0.03, px * 1.4) * step(0.22, d) * 0.6); } // Schollen
 if (m == 6) { float n = 60.0, z = fract(a / 6.2831853 * n) - 0.5, d = abs(z) * 6.2831853 * r / n, f = fract(r / 2.2), lang = mod(floor(a / 6.2831853 * n + 0.5), 5.0) == 0.0 ? 0.45 : 0.2; return max(linie(d, 0.045, px) * step(f, lang), linie((f - 0.0) * 2.2, 0.03, px)); } // Zifferblatt
 if (m == 7) { float y = q.y * 1.5 + 0.45 * sin(q.x * 0.9 + sin(q.y * 0.5) * 1.5); return linie(fract(y) - 0.5, 0.06, px * 1.5) * smoothstep(-0.7, 0.2, sin(q.x * 0.7 + floor(y) * 2.1)); } // Duenen
 if (m == 8) { vec2 z = q * vec2(0.85, 1.7); float i = floor(z.y), l = 0.0; for (int k = 0; k < 2; ++k) { float j = i - float(k); vec2 f = vec2(fract(z.x + 0.5 * mod(j, 2.0)) - 0.5, (z.y - j) * 0.5); float e = length(f); l = max(l, linie(e - 0.5, 0.045, px) * (k == 0 ? 1.0 : step(0.5, length(vec2(fract(z.x + 0.5 * mod(i, 2.0)) - 0.5, (z.y - i) * 0.5))))); } return l; } // Schuppen
 if (m == 9) { vec2 z = q * 0.95, i = floor(z), f = fract(z) - 0.5; float h = zufall(i + 3.0); return linie(length(f - (zufall2(i) - 0.5) * 0.35) - 0.14 - 0.18 * h, 0.045, px) * step(0.25, h); } // Blasen
 if (m == 10) { float y = q.y * 0.9 + 0.30 * sin(q.x * 1.3), i = floor(y), f = fract(y) - 0.5, x = fract(q.x * 1.4 + i * 0.37) - 0.5; return max(linie(f, 0.05, px), (1.0 - smoothstep(0.0, px + 0.02, abs(x + f * 0.5) - 0.13 * (1.0 - abs(f) * 2.6))) * step(abs(f), 0.38) * step(0.0, f * (mod(floor(q.x * 1.4 + i * 0.37), 2.0) * 2.0 - 1.0))); } // Dornen
 if (m == 11) { vec2 z = vec2(q.x + q.y, q.x - q.y) * 0.75; return max(linie(fract(z.x) - 0.5, 0.06, px), linie(fract(z.y) - 0.5, 0.06, px)); } // Spalier
 if (m == 12) { vec2 z = vec2(q.y * 2.4, q.x * 0.55); float i = floor(z.x), h = zufall(i + 11.0); z.y += h * 3.0; return linie(fract(z.x) - 0.5 + (fract(z.y) - 0.5) * 0.35, 0.10, px * 2.4) * smoothstep(0.95, 0.75, fract(z.y)) * smoothstep(0.05, 0.12, fract(z.y)); } // Halme
 if (m == 13) { float y = q.y * 0.8 + abs(fract(q.x * 0.55) - 0.5) * 1.1; return linie(fract(y) - 0.5, 0.055, px); } // Zickzack
 if (m == 14) { float x = q.x * 0.7 + q.y * 0.35, y = q.y * 0.8; return max(linie(fract(x) - 0.5, 0.035, px), linie(length(vec2(fract(x) - 0.5, fract(y * 0.6 + floor(x) * 0.4) - 0.5) * vec2(1.0, 1.4)) - 0.11, 0.05, px)); } // Schnuere mit Knoten
 if (m == 16) { float w = a + 0.22 * sin(uUhr * 0.9), z = abs(fract(w / 6.2831853 * 8.0) - 0.5) * 6.2831853 * r / 8.0, l = log2(max(r, 0.2)) * 1.25; return (1.0 - linie(z, 0.05 + 0.055 * r, px)) * (1.0 - linie(fract(l) - 0.5, 0.07, px * 1.8 / max(r, 0.3))) * smoothstep(0.15, 0.5, r); } // Laterne: Licht zwischen den Schatten der Staebe
 { vec2 z = vec2(q.x + q.y * 0.577, q.y * 1.155) * 0.62, f = fract(z); return max(max(linie(f.x, 0.035, px), linie(f.y, 0.035, px)), linie(f.x + f.y - 1.0, 0.035, px)); } // Scherben
}
void main() { ivec2 px_ = ivec2(gl_FragCoord.xy); float roh = texelFetch(uTiefe, px_, 0).r; if (roh >= 1.0) discard; float mt = meter(roh); vec3 P = uAuge + strahl(gl_FragCoord.xy * uGroesse.zw) * mt, r3 = P - vP.xyz; vec4 ge = texelFetch(uGeo, px_, 0); int merk = int(ge.w * 255.0 + 0.5), st = int(ge.z * 255.0 + 0.5); bool kraut = st == 16 || st == 17; if ((merk & MERK_KOERPER) != 0) discard;
 vec3 N = kraut ? vec3(0.0, 0.0, 1.0) : oktUm(ge.xy * 2.0 - 1.0), V = normalize(uAuge - P); float da = smoothstep(0.30, 0.55, N.z) * (1.0 - smoothstep(0.75, 1.0, abs(r3.z) / (kraut ? min(vF.z, st == 16 ? 0.6 : 1.0) : vF.z))) * vF.y; if (da <= 0.003) discard;
 float px = mt * length(uStrahlY) * 2.0 * uGroesse.w / max(sqrt(abs(dot(N, V))), 0.25), k = cos(vP.w), s = sin(vP.w); vec2 q = vec2(r3.x * k + r3.y * s, r3.y * k - r3.x * s); float r = length(q), a = atan(q.y, q.x), fuell = clamp(vF.x, 0.0, 1.0), r0 = vR.x, r1 = vR.y, hb = vR.z, lang = vR.w, d, fortschritt, weg; // d < 0 in der Trefferflaeche; fortschritt 0..1 vom Anfang bis zum Rand
 vec2 f = vec2(0.0); float muster = 0.0, sicher = 0.0; bool schwer = vI.y != 0;
 if (vI.x == 0) { d = r - r1; fortschritt = r / r1; float n = max(6.0, floor(r1 * 2.4)), z = a / 6.2831853 * n; f = vec2((r - r1 * 0.72) / 0.55, (fract(z) - 0.5) * 6.2831853 * r / n / 0.55); muster = pfeil(f, 0.13, px / 0.55); }
 else if (vI.x == 1) { d = max(r - r1, r0 - r); fortschritt = (r - r0) / max(r1 - r0, 0.01); float n = max(10.0, floor((r0 + r1) * 3.0)), z = fract(a / 6.2831853 * n) - 0.5, m = (r0 + r1) * 0.5; muster = linie(z * 6.2831853 * m / n, 0.055, px) * innen_(abs(r - m) - (r1 - r0) * 0.27, px); }
 else if (vI.x == 2) { float w = abs(a) - hb; vec2 e = vec2(cos(hb), sin(hb)); float rand_ = hb < 3.1 ? (dot(vec2(q.x, abs(q.y)), vec2(-e.y, e.x))) : -1.0; d = max(max(r - r1, r0 - r), rand_); fortschritt = (r - r0) / max(r1 - r0, 0.01); float t = r / 0.9, z = (abs(a) - hb * 0.62) * r; f = vec2(z / 0.5, (fract(t) - 0.5) * 0.9 / 0.5); muster = r > r0 + 0.8 ? pfeil(f, 0.13, px / 0.5) : 0.0; }
 else if (vI.x == 3) { d = max(max(-q.x, q.x - lang), abs(q.y) - hb); fortschritt = q.x / lang; float g = min(hb * 0.9, 0.7); f = vec2((abs(q.y) - hb * 0.55) / g, fract(q.x / (g * 1.7)) * 1.7 - 0.85); muster = pfeil(f, 0.13, px / g); }
 else if (vI.x == 4) { float i = r0 > 0.0 ? r0 : r1, au = r0 > 0.0 ? r1 : r1 + 0.5; d = max(i - r, r - au); fortschritt = (au - r) / max(au - i, 0.01); sicher = innen_(r - i, px); float n = max(6.0, floor(i * 3.2)), z = a / 6.2831853 * n; f = vec2((i * 0.74 - r) / 0.5, (fract(z) - 0.5) * 6.2831853 * r / n / 0.5); muster = pfeil(f, 0.13, px / 0.5); }
 else { float w = max(hb, 0.2), front = mix(r0, r1, fuell); d = abs(r - front) - w * 0.5; fortschritt = 0.0; muster = 0.0; }
 float drin = innen_(d, px), breit = max(0.055, px * 1.6), kern = linie(d + breit, breit, px), dunkel = linie(d + breit, breit + max(0.05, px * 1.3), px), gleich = max(max(vC.r, vC.g), max(vC.b, 1e-3)); vec3 c = vC.rgb / gleich; float hell = dot(texelFetch(uKopie, px_, 0).rgb, vec3(0.25, 0.6, 0.15)), tags = smoothstep(0.03, 0.5, hell), borste = faser(vec2(r * 0.21, a * 0.7) + vP.xy * 0.13), korn = 0.72 + 0.56 * borste;
 float bald = smoothstep(0.80, 1.0, fuell), schlag = bald * (0.55 + 0.45 * cos((fuell - 0.8) * 5.0 * 9.42)), puls_ = 0.88 + 0.12 * sin(uUhr * 6.0); vec4 e = vec4(0.0);
 if (vI.x == 5) { // Welle: Spur bis zum Ende, vorn der helle Kamm, dahinter verebbt sie
  float front = mix(r0, r1, fuell), h = front - r, w = max(hb, 0.2); float spur = linie(r - r1, breit * 0.6, px) * 0.5, n = floor(max(12.0, front * 4.0)), z = fract(a / 6.2831853 * n + front * 0.12) - 0.5, zunge = innen_(h - w * (1.2 + 1.6 * abs(z)), px) * step(0.0, h); e = deckung(tusche(c), (0.62 * zunge + 0.5 * linie(r - r1, breit * 1.6, px)) * mix(0.6, 1.0, tags)); e = ueber(deckung(c * 0.9, zunge * 0.45), e); e = ueber(licht(c, (kern * 1.7 + spur) * (1.0 + schlag)), ueber(deckung(tusche(c), dunkel * 0.85), e)); }
 else { float gefuellt = innen_(fortschritt - fuell, px / max(r1, 0.5)) * drin, kante = linie((fortschritt - fuell) * (vI.x == 3 ? lang : vI.x == 4 ? max(r1 - r0, 0.5) : max(r1 - (vI.x == 0 ? 0.0 : r0), 0.1)), breit * 0.8, px) * drin;
  e = deckung(tusche(c), drin * mix(0.26, 0.46, tags) * korn * mix(1.0, 0.34, smoothstep(5.0, 14.0, r1))); e = ueber(deckung(c * mix(0.55, 0.85, tags), gefuellt * (0.30 + 0.22 * bald) * korn * mix(1.0, 0.24, smoothstep(5.0, 14.0, r1))), e); // Grund und Fuellung
  if (vI.z != 0) { float mu = muster_(vI.z, q, r, a, px) * drin * (1.0 - sicher) * smoothstep(0.45, 0.10, px); e = ueber(deckung(tusche(c), mu * 0.34), e); e = ueber(deckung(c * 0.95, mu * gefuellt * 0.62), e); e += licht(c, mu * gefuellt * (0.45 + 0.9 * schlag)); if (vI.z == 16) { e = ueber(deckung(tusche(c), (drin - mu) * smoothstep(0.1, 0.5, r) * 0.62), e); e += licht(mix(c, gluehend(c), 0.5), mu * exp(-r * 0.16) * (0.30 + 0.25 * fuell)); } }
  float da_ = sicher > 0.0 ? sicher : drin; vec3 pc = sicher > 0.0 ? vec3(0.55, 0.95, 1.0) : c; e = ueber(deckung(tusche(pc), sicher * 0.22), e); e = ueber(deckung(tusche(pc), muster * da_ * 0.65), e); e = ueber(licht(mix(pc, gluehend(pc), 0.45), muster * da_ * (0.55 + 0.5 * puls_ + bald * 0.8)), e);
  e = ueber(licht(mix(c, gluehend(c), 0.8), kante * 1.5), e); float zwei = 0.0; if (schwer) { float ab = 0.26, z = abs(fract((vI.x == 3 ? q.x + abs(q.y) : a * max(r1, 1.0)) / 0.34) - 0.5) * 0.34; zwei = linie(d + ab, breit * 0.8, px); float zack = innen_(-(d + breit * 2.0) - (0.17 - z * 0.95), px) * step(d, 0.0); e = ueber(deckung(tusche(c), linie(d + ab, breit * 2.0, px) * 0.8), e); e = ueber(deckung(c, zack * 0.85), e); e = ueber(licht(c, zack * 0.8), e); }
  e = ueber(deckung(tusche(c), dunkel * 0.88), e); e = ueber(licht(mix(c, gluehend(c), 0.55 + 0.45 * schlag), (kern * 1.75 + zwei * 1.2) * (0.92 + 0.08 * puls_) * (1.0 + 0.9 * schlag)), e); e += licht(c, drin * schlag * 0.35) + licht(c, exp(-max(d, 0.0) * 9.0) * (1.0 - drin) * 0.14); }
 o = e * da; o.a = min(o.a, 0.94); }`;

export default function zeichen(B) {
	const { THREE, netze } = B, eigen = { uZeichen: { value: null } }; let R, stoff, zahl = 0, netz, szene, nr;
	return {
		name: 'zeichen',
		async laden() {
			R = new Ring(B, PLATZ, 3, PLATZ); eigen.uZeichen.value = R.bild; const g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, -1, -1, 1, -1, -1, 1, 1, -1, -1, 1, -1, -1, -1, 1, 1, -1, 1, 1, 1, 1, -1, 1, 1]), 3)); g.setIndex([0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 2, 3, 7, 2, 7, 6, 1, 2, 6, 1, 6, 5, 3, 0, 4, 3, 4, 7]); nr = new THREE.InstancedBufferAttribute(Uint32Array.from({ length: PLATZ }, (_, i) => i), 1); g.setAttribute('aNr', nr); netz = netze.netz(g, null); szene = netze.szene(netz);
			const { saetze, schlank } = await import('./saetze.js'); await saetze(B).laden(); const fx = schlank(await B.baustein('pinsel'), ['tusche', 'licht', 'deckung', 'ueber', 'faser', 'klemm', 'sprung', 'zufall', 'zufall2', 'fxMix']); stoff = netz.material = B.stoff({ name: 'bodenzeichen', ecken: ECKEN, farbe: FARBE, uniforms: eigen, mischung: 'schein', tiefe: 'aus', seite: 'hinten', bausteine: { fx, schattenecke: '' } }); await B.uebersetze([stoff]);
		},
		bild(F) { const l = F.liste('sign'); zahl = Math.min(l.n, PLATZ); if (!zahl) return; R.u32.set(l.u32.subarray(0, zahl * 12)); R.hoch(0, zahl); netz.geometry.instanceCount = zahl; },
		zeichen(P) { if (zahl) B.zeichne(szene, P.kamera); }, frei() { R?.frei(); },
	};
}
