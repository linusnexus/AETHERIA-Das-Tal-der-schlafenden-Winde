// Lichthof. ART 0: Schwelle und erste halbe Stufe, 1: halbieren, 2: vergroessern und dazuzaehlen, 3: Kerne fuer den Schweif, 4: Schweif ziehen
#include <tonwert>
uniform sampler2D uAus1, uAus2; uniform vec4 uTexel;  // zw: ein Bildpunkt der Quelle (uAus1)
uniform vec4 uHof;                                    // x Schwelle, y Breite des Uebergangs, z hoechste Leuchtstaerke, w Anteil der kleineren Stufe beim Vergroessern
uniform vec4 uZieh;                                   // Schweif: xy Richtung in Bildanteilen der Quelle, z Daempfung, w Schrittweite
uniform vec2 uGewicht;                                // vergroessern: Anteil der eigenen Stufe, Saettigung
vec3 hol(vec2 d) { return textureLod(uAus1, q + d * uTexel.zw, 0.0).rgb; }
#if ART == 0
// Die Schwelle kuerzt die ganze Farbe gleich: Der Hof traegt den Ton der Quelle
vec3 rein(vec2 d) { vec3 c = max(hol(d), 0.0) * uBelichtung; float h = spitze(c) + 1e-5; c *= min(1.0, uHof.z / h); h = min(h, uHof.z); float w = clamp(h - uHof.x + uHof.y, 0.0, 2.0 * uHof.y); return c * (max(w * w / (4.0 * uHof.y), h - uHof.x) / h); }
#else
vec3 rein(vec2 d) { return hol(d); }
#endif
void main() {
#if ART <= 1
	vec3 a = rein(vec2(-2, -2)), b = rein(vec2(0, -2)), c = rein(vec2(2, -2)), d = rein(vec2(-1, -1)), e = rein(vec2(1, -1)), f = rein(vec2(-2, 0)), g = rein(vec2(0)), h = rein(vec2(2, 0)), i = rein(vec2(-1, 1)), j = rein(vec2(1, 1)), k = rein(vec2(-2, 2)), l = rein(vec2(0, 2)), m = rein(vec2(2, 2));
	vec3 k0 = (d + e + i + j) * 0.25, k1 = (a + b + f + g) * 0.25, k2 = (b + c + g + h) * 0.25, k3 = (f + g + k + l) * 0.25, k4 = (g + h + l + m) * 0.25;
 #if ART == 0
	vec4 w = 0.125 / (1.0 + vec4(spitze(k1), spitze(k2), spitze(k3), spitze(k4)) * 0.5); float w0 = 0.5 / (1.0 + spitze(k0) * 0.5); o = vec4((k0 * w0 + k1 * w.x + k2 * w.y + k3 * w.z + k4 * w.w) / (w0 + w.x + w.y + w.z + w.w), 1.0); // einzelne Glutpunkte funkeln nicht im ganzen Hof
 #else
	o = vec4(k0 * 0.5 + (k1 + k2 + k3 + k4) * 0.125, 1.0);
 #endif
#elif ART == 2
	vec3 s = hol(vec2(0)) * 4.0 + (hol(vec2(1, 0)) + hol(vec2(-1, 0)) + hol(vec2(0, 1)) + hol(vec2(0, -1))) * 2.0 + hol(vec2(1, 1)) + hol(vec2(-1, 1)) + hol(vec2(1, -1)) + hol(vec2(-1, -1)); s /= 16.0;
	vec3 e = textureLod(uAus2, q, 0.0).rgb * uGewicht.x; float l = hell(s); o = vec4(e + max(mix(vec3(l), s, uGewicht.y), 0.0) * uHof.w, 1.0);
#elif ART == 3
	vec3 c = (hol(vec2(-0.5, -0.5)) + hol(vec2(0.5, -0.5)) + hol(vec2(-0.5, 0.5)) + hol(vec2(0.5, 0.5))) * 0.25; float h = spitze(c) + 1e-5, weit = spitze(textureLod(uAus2, q, 0.0).rgb); o = vec4(c * (max(h - uHof.x - 2.6 * weit, 0.0) / h), 1.0); // grosse Flaechen haben auch weit herum viel Licht: kein Schweif
#else
	vec3 s = hol(vec2(0)); float n = 1.0; for (int i = 1; i <= 3; i++) { float w = pow(uZieh.z, uZieh.w * float(i)); vec2 d = uZieh.xy * (uZieh.w * float(i)); s += (textureLod(uAus1, q + d, 0.0).rgb + textureLod(uAus1, q - d, 0.0).rgb) * w; n += 2.0 * w; } o = vec4(s / n * uGewicht.x, 1.0);
#endif
}
