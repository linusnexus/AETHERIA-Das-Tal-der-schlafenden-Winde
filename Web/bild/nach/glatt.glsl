// Zeitliche Glaettung mit Aufloesungsgewinn. Liest das versetzte Bild in Innengroesse, schreibt den Verlauf in Ausgabegroesse.
// Duenne Linien (Tusche, Zweige, Seile) treffen nicht in jedem Bild einen Bildpunkt. Damit die Klemme sie nicht jedes Mal wegwischt, merkt sich uMerk die Spanne der letzten Bilder.
#include <tiefe>
#include <tonwert>
layout(location = 1) out vec4 oMerk;                  // x Schloss, y Wurzel des dunkelsten, z des hellsten Wertes, w angesammeltes Gewicht / 32
uniform sampler2D uFarbe, uTempo, uVerlauf, uMerk;    // uVerlauf: rgb linear, a Abstand des naechsten Punktes
uniform vec4 uAus; uniform vec2 uVersatz;             // Ausgabegroesse und Kehrwerte; Versatz dieses Bildes in Bildpunkten (dort liegt, was ruhig bei 0 laege)
uniform mat4 uRueck; uniform float uNeu, uMitTempo;   // ruhige Bildlage jetzt -> voriges Bild; 1: Kamera gesprungen
uniform vec4 uGlatt;                                  // x laengster Verlauf in Bildern, y dasselbe in Bewegung, z Weite der Klemme, w Staerke des Schlosses
#include <unterwasser>

vec2 wasser = vec2(0.0);
vec3 lade(ivec2 p, float d) { vec3 c = max(texelFetch(uFarbe, p, 0).rgb, 0.0); if (uUnter > 0.004) c = unterwasser(c, meter(d), wasser); return yco(stauche(min(c * uBelichtung, 60.0))); }
// Verlauf scharf abtasten (Catmull-Rom mit fuenf Zugriffen)
vec3 verlauf(vec2 uv) {
	vec2 p = uv * uAus.xy, m = floor(p - 0.5) + 0.5, f = p - m; vec2 a = f * (-0.5 + f * (1.0 - 0.5 * f)), b = 1.0 + f * f * (-2.5 + 1.5 * f), c = f * (0.5 + f * (2.0 - 1.5 * f)), d = f * f * (-0.5 + 0.5 * f), g = b + c;
	vec2 t0 = (m - 1.0) * uAus.zw, t1 = (m + c / g) * uAus.zw, t2 = (m + 2.0) * uAus.zw; float w0 = g.x * a.y, w1 = a.x * g.y, w2 = g.x * g.y, w3 = d.x * g.y, w4 = g.x * d.y;
	vec3 s = textureLod(uVerlauf, vec2(t1.x, t0.y), 0.0).rgb * w0 + textureLod(uVerlauf, vec2(t0.x, t1.y), 0.0).rgb * w1 + textureLod(uVerlauf, t1, 0.0).rgb * w2 + textureLod(uVerlauf, vec2(t2.x, t1.y), 0.0).rgb * w3 + textureLod(uVerlauf, vec2(t1.x, t2.y), 0.0).rgb * w4;
	return max(s / (w0 + w1 + w2 + w3 + w4), 0.0);
}
void main() {
	vec2 pe = q * uGroesse.xy + uVersatz; ivec2 m = ivec2(floor(pe)), rand = ivec2(uGroesse.xy) - 1, na = clamp(m, ivec2(0), rand); float mass = uAus.x * uGroesse.z, k = 2.29 * mass * mass; if (uUnter > 0.004) { vec3 sr = strahl(q); wasser = wasserMuster(uAuge + sr * szene(q), normalize(sr)); }
	vec3 s = vec3(0.0), breit = vec3(0.0), m1 = vec3(0.0), m2 = vec3(0.0), mn = vec3(1e9), mx = vec3(-1e9); float sw = 0.0, bw = 0.0, traf = 0.0, nah = 1.0, fern = 0.0;
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		ivec2 t = clamp(m + ivec2(x, y), ivec2(0), rand); float z = texelFetch(uTiefe, t, 0).r; vec3 c = lade(t, z); vec2 d = vec2(m + ivec2(x, y)) + 0.5 - pe; float r = dot(d, d), w = exp(-k * r), v = exp(-0.9 * r);
		s += c * w; sw += w; traf = max(traf, w); breit += c * v; bw += v; m1 += c; m2 += c * c; mn = min(mn, c); mx = max(mx, c); if (z < nah) { nah = z; na = t; } fern = max(fern, z);
	}
	m1 /= 9.0; breit /= bw; vec3 jetzt = mix(breit, s / max(sw, 1e-5), smoothstep(0.02, 0.2, traf)), sig = sqrt(max(m2 / 9.0 - m1 * m1, 0.0)); float zn = meter(nah), zf = meter(fern);

	// Woher kam dieser Punkt? Weg des naechsten Punktes der Nachbarschaft: so wandert die Kante mit dem Vorderen
	int merk = int(texelFetch(uGeo, na, 0).a * 255.0 + 0.5); vec2 uvn = (vec2(na) + 0.5 - uVersatz) * uGroesse.zw; vec4 vor = uRueck * vec4(uvn * 2.0 - 1.0, nah * 2.0 - 1.0, 1.0); vec2 weg = uvn - (vor.xy / vor.w * 0.5 + 0.5);
	bool bewegt = uMitTempo > 0.5 && (merk & MERK_BEWEGT) != 0; if (bewegt) weg = texelFetch(uTempo, na, 0).xy;
	vec2 v = q - weg; float eile = length(weg * uAus.xy);

	// Darf der Verlauf gelten?
	bool drin = all(greaterThan(v, vec2(0.0))) && all(lessThan(v, vec2(1.0))) && uNeu < 0.5; vec4 me = drin ? texelFetch(uMerk, ivec2(v * uAus.xy), 0) : vec4(0.0); float W = me.w * 32.0;
	if (drin && eile > 0.25) { float za = texelFetch(uVerlauf, ivec2(v * uAus.xy), 0).a, ze = bewegt ? zn : zn * vor.w; if (abs(za - ze) > 0.04 * ze + 0.03 + 1.2 * (zf - zn)) W = 0.0; }
	vec2 uk = pe * uGroesse.zw; vec3 fk = textureLod(uFarbe, uk, 0.0).rgb, kk = textureLod(uKopie, uk, 0.0).rgb; float regung = smoothstep(0.04, 0.45, spitze(abs(fk - kk)) / (spitze(max(fk, kk)) + 0.05 / uBelichtung)); // Wasser und Effekte haben keinen Weg: schneller erneuern

	// Klemme: Verlauf muss zur Nachbarschaft passen. Kanten duerfen die gemerkte Spanne ausnutzen
	float ruhe = 1.0 - smoothstep(0.5, 6.0, eile), g = uGlatt.z * mix(0.85, 1.25, ruhe); vec3 lo = max(mn, m1 - g * sig), hi = min(mx, m1 + g * sig);
	float ml = me.y * me.y, mh = me.z * me.z, schloss = W > 0.0 ? me.x : 0.0; if (m1.x < ml - 0.02 || m1.x > mh + 0.02) schloss = 0.0;   // Licht hat gewechselt
	float h = uGlatt.w * schloss * (1.0 - regung) * (bewegt ? 0.35 : 1.0), la = min(lo.x, mix(lo.x, ml, h)), ha = max(hi.x, mix(hi.x, mh, h)), auf = (lo.x - la) + (ha - hi.x); lo = vec3(la, lo.yz - auf * 0.6); hi = vec3(ha, hi.yz + auf * 0.6);
	vec3 aus = jetzt; float neu = traf;
	if (W > 0.0) {
		vec3 alt = yco(stauche(min(verlauf(v) * uBelichtung, 60.0))), mi = 0.5 * (lo + hi), e = 0.5 * (hi - lo) + 0.0015, a = abs((alt - mi) / e); float ue = max(a.x, max(a.y, a.z)); if (ue > 1.0) { alt = mi + (alt - mi) / ue; W *= mix(1.0, 0.72, smoothstep(1.0, 3.0, ue)); }
		float grenze = mix(mix(uGlatt.y, uGlatt.x, ruhe), 1.8, regung); W = min(W, grenze); aus = mix(alt, mix(breit, jetzt, clamp(W * 0.5, 0.0, 1.0)), neu / (W + neu)); neu += W;
	} else { aus = breit; neu = min(neu, 0.6); }
	// Spanne fortschreiben: sofort weiter, langsam enger
	float spann = mx.x - mn.x, kante = smoothstep(0.015, 0.07, spann); float ln = sqrt(clamp(mn.x, 0.0, 1.0)), hn = sqrt(clamp(mx.x, 0.0, 1.0)); if (W > 0.0 && schloss > 0.0) { ln = min(ln, me.y + max((ln - me.y) * 0.07, 0.006)); hn = max(hn, me.z - max((me.z - hn) * 0.07, 0.006)); }
	o = vec4(entstauche(max(ycoUm(aus), 0.0)) / uBelichtung, zn); oMerk = vec4(max(kante, schloss - 0.06), ln, hn, clamp(neu / 32.0, 0.0, 1.0));
}
