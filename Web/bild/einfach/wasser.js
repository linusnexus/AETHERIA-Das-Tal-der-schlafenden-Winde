// Grundfassung Wasser: Stoffe 15 (Bach, See) und 100 (Wasserfall) wie bisher; Ecken kommen von welt und fluss
export default function wasser(B) {
	const ecken = `#include <ecke>
out vec3 vOrt; out vec3 vNorm; out vec2 vUV; out vec4 vFarbe; void main() { vec3 p, n; vec2 t; vec4 c; ecke(p, n, t, c); vOrt = p; vNorm = n; vUV = t; vFarbe = c; gl_Position = clip(p); }`;
	const kopf = `#include <licht>
#include <nebel>
#include <tiefe>
#include <AeSurf>
#include <AeWater>
#include <AeFall>
#include <AeGrow>
in vec3 vOrt; in vec3 vNorm; in vec2 vUV; in vec4 vFarbe;
Surf ausWelt(AeSurf a, vec3 n) { Surf s = surf(); s.c = a.Base; s.n = n; s.rau = a.Rough; s.metall = a.Metal; s.glut = a.Emis; s.ao = a.AO; s.klar = a.Thru; s.durch = a.Trans; s.glanz = a.Spec; s.a = a.Opacity; return s; }`;
	const eigen = opt => ({ ecken, seite: 'beide', mischung: 'schein', bausteine: opt.ecke ? { ecke: opt.ecke } : undefined, defines: opt.defines });
	B.weltstoffe.set(15, opt => (opt.art && opt.art !== 'farbe' ? undefined : B.stoff({ name: 'wasser', ...eigen(opt), tiefe: 'schreiben', farbe: kopf + `
void main() { vec3 V = normalize(uAuge - vOrt), wn; float dz = szeneHier(); AeSurf a = AeWater(vOrt, V, vUV, vFarbe, uZeit, max(0.0, dz - abstand(vOrt)) * abs(V.z) * 1.6, wn); vec3 n = normalize(wn);
 vec3 unter = textureLod(uKopie, gl_FragCoord.xy * uGroesse.zw + n.xy * 0.03, 0.0).rgb; vec3 c = beleuchteMit(ausWelt(a, n), vOrt, V, schatten(vOrt, vec3(0.0, 0.0, 1.0))); c = mix(unter * vec3(0.72, 0.93, 0.95), c, a.Opacity);
 vec3 R = reflect(-V, n); R.z = abs(R.z); float fr = 0.03 + 0.75 * pow(1.0 - saturate(dot(n, V)), 4.0); c = mix(c, himmelWeich(R, a.Rough), fr * 0.8 * (1.0 - a.Rough)); float d = vFarbe.b; o = vec4(nebel(c, vOrt) * d, d); }` })));
	B.weltstoffe.set(100, opt => (opt.art && opt.art !== 'farbe' ? undefined : B.stoff({ name: 'wasserfall', ...eigen(opt), farbe: kopf + `
void main() { vec3 V = normalize(uAuge - vOrt); AeSurf a = AeFall(vUV, vFarbe, uZeit); vec3 n = normalize(vec3(-1.0, 0.0, 0.5)); vec3 c = beleuchteMit(ausWelt(a, n), vOrt, V, mix(0.55, 1.0, schatten(vOrt, vec3(-1.0, 0.0, 0.0)))); float d = a.Opacity * AeGrow(vOrt, uWelt) * (1.0 - AeHidden(vOrt, uAuge, uWelt).x); o = vec4(nebel(c, vOrt) * d, d); }` })));
	return { name: 'wasser' }; // gezeichnet wird in welt.wasser und fluss.wasser
}
