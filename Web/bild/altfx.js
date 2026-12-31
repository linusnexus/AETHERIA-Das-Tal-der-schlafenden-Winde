// Bisherige Effekte (Stoff 23, kommen als verformtes Netz ueber «flux»): dieselben Zeichnungen wie frueher, aber mit den Regeln der neuen.
// Licht deckt seinen Grund mit ab und behaelt die Farbe, Staub, Wasser, Laub und Stein werden beschienen statt selbst zu leuchten. So brennt nichts mehr weiss aus.
import { FERNE } from './saetze.js';
export default function altfx(B) {
	const regen = { value: 0 };
	B.weltstoffe.set(23, opt => (opt.art && opt.art !== 'farbe' ? undefined : B.stoff({ name: 'bisherige Effekte' + (opt.defines?.BAHN ? ' bahn' : ''), mischung: 'schein', seite: 'beide', defines: opt.defines ?? {}, uniforms: { uAltRegen: regen }, ecken: `#include <ecke>
out vec3 vOrt; out vec2 vUV; out vec4 vFarbe; void main() { vec3 p, n; vec2 t; vec4 c; ecke(p, n, t, c); vOrt = p; vUV = t; vFarbe = c; gl_Position = clip(p); }`, farbe: `#include <nebel>
#include <tiefe>
#include <AeSurf>
#include <AeVfx>
#include <pinsel>
${FERNE}
uniform float uAltRegen; in vec3 vOrt; in vec2 vUV; in vec4 vFarbe;
void main() {
	int K = int(floor((vUV.x + 2.0) * 0.25) + 0.5); if (K == 5 && uAltRegen > 0.04) discard; // diesen Regen zeichnet wetter.js
	AeSurf s = AeVfx(vUV, vFarbe, uZeit); bool boden = K == 3 || K == 11 || K == 16 || K == 20, stofflich = K == 0 || K == 2 || K == 4 || K == 5 || K == 7 || K == 8 || K == 9 || K == 11 || K == 12, gewebe = K == 14 || K == 15 || K == 16 || K == 23 || K == 24;
	float a = clamp(s.Opacity, 0.0, 1.0) * (boden || gewebe ? 1.0 : weich(vOrt, K == 0 ? 0.6 : K == 10 || K == 18 ? 0.25 : 0.05)); 
#ifdef BAHN
	{ vec3 w = uAuge - vOrt; float fern = length(w); vec3 f = cross(dFdx(vOrt), dFdy(vOrt)); a *= glatt(2.0, 9.0, fern) * glatt(0.06, 0.40, abs(dot(f, w)) / max(length(f) * fern, 1e-9)) * weich(vOrt, 2.5) * (K == 24 ? 1.0 : glatt(0.20, 0.06, 1.0 / max(length(vec2(dFdx(vUV.x), dFdy(vUV.x))) * uGroesse.y, 1e-4))); } // Lichtbahnen der Welt: vor dem Auge, von der Kante gesehen, breit im Bild und wo sie auf Stein treffen, vergehen sie, statt als Platte im Bild zu stehen
#endif
	if (a < 0.004) discard;
	vec3 c = s.Emis / 1.8, v = normalize(uAuge - vOrt); float L = max(max(c.r, c.g), max(c.b, 1e-3)); vec4 e;
	if (stofflich) { fxSonne = schatten(vOrt, vec3(0.0, 0.0, 1.0)); e = deckung(beschienen(vOrt, normalize(v * 0.6 + vec3(0.0, 0.0, 0.8)), c), a); }
	else if (gewebe) e = vec4(c * (1.45 * a / max(1.0, L * 0.8)), a);
	else e = glut(c / L, 0.34 + 0.40 * L, a, min(L * 1.5, 2.6));
	o = inDunst(e, vOrt);
}` })));
	return { bild(kopf) { regen.value = kopf.rain ? kopf.rain[0] : 0; } };
}
