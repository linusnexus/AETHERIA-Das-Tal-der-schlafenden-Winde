// Grundfassung Nachbearbeitung: Lichthof in einem Viertel, Farbkurve, Korn, Randabdunklung wie bisher
export default function nach(B) {
	const { THREE } = B; let g0, g1, hell, weich, schluss;
	return {
		name: 'nach',
		async laden(melde) {
			hell = B.stoff({ name: 'hell', mischung: 'voll', uniforms: { tC: { value: null } }, farbe: 'uniform sampler2D tC; void main() { vec3 b = vec3(0.0); for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) b += min(max(textureLod(tC, q + (vec2(float(i), float(j)) - 1.5) * uGroesse.zw, 0.0).rgb - 1.15, 0.0), vec3(12.0)); o = vec4(b / 16.0, 1.0); }' });
			weich = B.stoff({ name: 'weich', mischung: 'voll', uniforms: { tC: { value: null }, uWeg: { value: new THREE.Vector2() } }, farbe: 'uniform sampler2D tC; uniform vec2 uWeg; void main() { vec3 b = vec3(0.0); float ws = 0.0; for (int i = -12; i <= 12; i++) { float k = exp(-float(i * i) * 0.0165); b += textureLod(tC, q + uWeg * float(i), 0.0).rgb * k; ws += k; } o = vec4(b / ws, 1.0); }' });
			schluss = B.stoff({ name: 'schluss', mischung: 'voll', uniforms: { tC: { value: null }, tB: { value: null }, uFade: { value: 0 } }, farbe: `#include <rauschen>
#include <tiefe>
#include <AeUnder>
#include <AeMood>
#include <AeGrade>
#include <AeFinal>
uniform sampler2D tC, tB; uniform float uFade; void main() { vec3 c = textureLod(tC, q, 0.0).rgb, b = min(textureLod(tB, q, 0.0).rgb, vec3(3.0)); c = AeUnder(c, szene(q), q, uZeit, uUnter); o = vec4(AeFinal(c, b * 0.75, uBelichtung, q, gl_FragCoord.xy) * (1.0 - uFade), 1.0); }` });
			await B.uebersetze([hell, weich, schluss], melde);
		},
		groesse(b, h) { g0?.dispose(); g1?.dispose(); g0 = B.bild(Math.max(1, b >> 2), Math.max(1, h >> 2)); g1 = B.bild(Math.max(1, b >> 2), Math.max(1, h >> 2)); },
		schluss(F) { const c = B.ziel.farbe, w = weich.uniforms; hell.uniforms.tC.value = c; B.quad(hell, g0); w.tC.value = g0.texture; w.uWeg.value.set(4 * B.u.uGroesse.value.z, 0); B.quad(weich, g1); w.tC.value = g1.texture; w.uWeg.value.set(0, 4 * B.u.uGroesse.value.w); B.quad(weich, g0); const s = schluss.uniforms; s.tC.value = c; s.tB.value = g0.texture; s.uFade.value = F.kopf.fade[0]; B.quad(schluss, null); },
		frei() { g0?.dispose(); g1?.dispose(); },
	};
}
