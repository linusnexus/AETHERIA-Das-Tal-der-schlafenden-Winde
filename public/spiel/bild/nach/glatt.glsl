// Zeitliche Glaettung mit Aufloesungsgewinn. Liest das versetzte Bild in Innengroesse, schreibt den Verlauf in Ausgabegroesse.
// Duenne Linien (Tusche, Zweige, Seile) treffen nicht in jedem Bild einen Bildpunkt. Damit die Klemme sie nicht jedes Mal wegwischt, merkt sich uMerk ihre Spanne und ihren Abstand.
#include <tiefe>
#include <tonwert>
layout(location = 1) out vec4 oMerk;                  // x Abstand der Linie, y dunkelster und z hellster Wert, w Gewicht (Viertel, 0..127) + 128 * Schloss (0..15)
uniform sampler2D uFarbe, uTempo, uVerlauf, uMerk;    // uVerlauf: rgb linear, a Abstand des fernsten Punktes der Nachbarschaft, negativ, wo Bewegtes war
uniform vec4 uAus; uniform vec2 uVersatz;             // Ausgabegroesse und Kehrwerte; Versatz dieses Bildes in Bildpunkten (dort liegt, was ruhig bei 0 laege)
uniform mat4 uRueck; uniform float uNeu, uMitTempo, uFahrt; // ruhige Bildlage jetzt -> voriges Bild; 1: Kamera gesprungen; Weg der Kamera in m
uniform vec4 uGlatt;                                  // x laengster Verlauf in Bildern, y dasselbe in Bewegung, z Weite der Klemme, w Staerke des Schlosses
#include <unterwasser>

vec2 wasser = vec2(0.0); float gipfel = 0.0;          // gipfel: hellster Kanal der Nachbarschaft, gestaucht. Darueber darf auch die geklemmte Mischung nicht, sonst funkelt es
vec3 lade(ivec2 p, float d) { vec3 c = max(texelFetch(uFarbe, p, 0).rgb, 0.0); if (uUnter > 0.004) c = unterwasser(c, meter(d), wasser); c = stauche(min(c * uBelichtung, 60.0)); gipfel = max(gipfel, spitze(c)); return yco(c); }
// Verlauf scharf abtasten (Catmull-Rom mit fuenf Zugriffen)
vec3 verlauf(vec2 uv) {
	vec2 p = uv * uAus.xy, m = floor(p - 0.5) + 0.5, f = p - m; vec2 a = f * (-0.5 + f * (1.0 - 0.5 * f)), b = 1.0 + f * f * (-2.5 + 1.5 * f), c = f * (0.5 + f * (2.0 - 1.5 * f)), d = f * f * (-0.5 + 0.5 * f), g = b + c;
	vec2 t0 = (m - 1.0) * uAus.zw, t1 = (m + c / g) * uAus.zw, t2 = (m + 2.0) * uAus.zw; float w0 = g.x * a.y, w1 = a.x * g.y, w2 = g.x * g.y, w3 = d.x * g.y, w4 = g.x * d.y;
	vec3 s = textureLod(uVerlauf, vec2(t1.x, t0.y), 0.0).rgb * w0 + textureLod(uVerlauf, vec2(t0.x, t1.y), 0.0).rgb * w1 + textureLod(uVerlauf, t1, 0.0).rgb * w2 + textureLod(uVerlauf, vec2(t2.x, t1.y), 0.0).rgb * w3 + textureLod(uVerlauf, vec2(t1.x, t2.y), 0.0).rgb * w4;
	return max(s / (w0 + w1 + w2 + w3 + w4), 0.0);
}
struct Merk { float nah, lo, hi, schloss, W; };
Merk merke(ivec2 p) { vec4 m = texelFetch(uMerk, p, 0); float k = floor(m.w / 128.0); return Merk(m.x, m.y, m.z, k / 15.0, (m.w - k * 128.0) * 0.25); }
float tiefenwert(float z) { return (uTiefeK.y - uTiefeK.x / z) / uTiefeK.z; }
void main() {
	vec2 pe = q * uGroesse.xy + uVersatz; ivec2 m = ivec2(floor(pe)), rand = ivec2(uGroesse.xy) - 1, na = clamp(m, ivec2(0), rand); float mass = uAus.x * uGroesse.z, k = 2.29 * mass * mass; if (uUnter > 0.004) { vec3 sr = strahl(q); wasser = wasserMuster(uAuge + sr * szene(q), normalize(sr)); }
	vec3 s = vec3(0.0), breit = vec3(0.0), m1 = vec3(0.0), m2 = vec3(0.0), mn = vec3(1e9), mx = vec3(-1e9); float sw = 0.0, bw = 0.0, traf = 0.0, nah = 1.0, fern = 0.0, l[9];
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		ivec2 t = clamp(m + ivec2(x, y), ivec2(0), rand); float z = texelFetch(uTiefe, t, 0).r; vec3 c = lade(t, z); vec2 d = vec2(m + ivec2(x, y)) + 0.5 - pe; float r = dot(d, d), w = exp(-k * r), v = exp(-0.9 * r);
		s += c * w; sw += w; traf = max(traf, w); breit += c * v; bw += v; m1 += c; m2 += c * c; mn = min(mn, c); mx = max(mx, c); l[y * 3 + x + 4] = c.x; if (z < nah) { nah = z; na = t; } fern = max(fern, z);
	}
	m1 /= 9.0; breit /= bw; vec3 jetzt = mix(breit, s / max(sw, 1e-5), smoothstep(0.02, 0.2, traf)), sig = sqrt(max(m2 / 9.0 - m1 * m1, 0.0)); float zn = meter(nah), zf = meter(fern);

	// Woher kam dieser Punkt? Weg des naechsten Punktes der Nachbarschaft: so wandert die Kante mit dem Vorderen
	int merk = int(texelFetch(uGeo, na, 0).a * 255.0 + 0.5); vec2 uvn = (vec2(na) + 0.5 - uVersatz) * uGroesse.zw; vec4 vor = uRueck * vec4(uvn * 2.0 - 1.0, nah * 2.0 - 1.0, 1.0); vec2 weg = uvn - (vor.xy / vor.w * 0.5 + 0.5);
	bool bewegt = uMitTempo > 0.5 && (merk & MERK_BEWEGT) != 0; float eigen = 0.0; if (bewegt) { vec2 w = texelFetch(uTempo, na, 0).xy; eigen = length((w - weg) * uAus.xy); weg = w; } // eigen: Tempo gegen die Welt in Bildpunkten
	vec2 v = q - weg; float eile = length(weg * uAus.xy);

	// Nichts Nahes getroffen, aber eine gemerkte Linie in der Naehe: Sie wandert anders als der Grund. Kommt sie hier vorbei, gilt ihr Weg; ist sie weitergezogen, bleibt hier nichts von ihr zurueck
	bool drin = all(greaterThan(v, vec2(0.0))) && all(lessThan(v, vec2(1.0))) && uNeu < 0.5; ivec2 aus1 = ivec2(uAus.xy) - 1, vp = clamp(ivec2(v * uAus.xy), ivec2(0), aus1); Merk me = Merk(zn, 0.0, 1.0, 0.0, 0.0); if (drin) me = merke(vp); float nahe = zn;
	if (drin && uFahrt > 0.0004 && !bewegt && me.nah < zn * 0.94 || drin && uFahrt > 0.0004 && !bewegt && zf - zn < 0.06 * zn) {
		float dn = 1e9; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { Merk k = merke(clamp(vp + ivec2(x, y) * 2, ivec2(0), aus1)); if (k.schloss > 0.1 && k.nah < zn * 0.94) dn = min(dn, k.nah); } if (me.schloss > 0.1 && me.nah < zn * 0.94) dn = min(dn, me.nah);
		if (dn < 1e8) { vec4 h = uRueck * vec4(q * 2.0 - 1.0, tiefenwert(dn) * 2.0 - 1.0, 1.0); vec2 vn = h.xy / h.w * 0.5 + 0.5; Merk k = merke(clamp(ivec2(vn * uAus.xy), ivec2(0), aus1)); if (k.schloss > 0.1 && abs(k.nah - dn) < 0.12 * dn) { me = k; v = vn; nahe = k.nah / h.w; } else if (me.nah < zn * 0.94) { me.schloss = 0.0; me.W = min(me.W, 1.5); } }
	}
	float W = me.W, schloss = me.schloss;
	// Aufgedeckt ist, wo vorher weitum etwas viel Naeheres stand oder etwas Bewegtes vorbeizog
	if (drin && !bewegt) { float za = texelFetch(uVerlauf, clamp(ivec2(v * uAus.xy), ivec2(0), aus1), 0).a, ze = zf * (uRueck * vec4(uvn * 2.0 - 1.0, fern * 2.0 - 1.0, 1.0)).w; if ((za < 0.0 || eile > 0.25) && abs(za) < ze * 0.92 - 0.05) { W = min(W, 1.0); schloss = 0.0; } }
	// Verdeckt: Etwas Naeheres ist vor eine gemerkte Linie getreten (Figur vor dem Gelaender). Weitum liegt hier nichts mehr in ihrem Abstand, also gilt sie nicht mehr, sonst scheint sie noch eine Viertelsekunde durch
	if (drin && zf < me.nah * 0.92 - 0.05) { W = min(W, 1.0); schloss = 0.0; }
	vec2 uk = pe * uGroesse.zw; vec3 fk = textureLod(uFarbe, uk, 0.0).rgb, kk = textureLod(uKopie, uk, 0.0).rgb; float regung = smoothstep(0.04, 0.45, spitze(abs(fk - kk)) / (spitze(max(fk, kk)) + 0.05 / uBelichtung)); // Wasser und Effekte haben keinen Weg: schneller erneuern

	// Klemme: Verlauf muss zur Nachbarschaft passen. Kanten duerfen die gemerkte Spanne ausnutzen
	float ruhe = 1.0 - smoothstep(0.5, 6.0, eile), g = uGlatt.z * mix(0.85, 1.25, ruhe); vec3 lo = max(mn, m1 - g * sig), hi = min(mx, m1 + g * sig);
	float ml = me.lo, mh = me.hi; if (W <= 0.0 || m1.x < ml - 0.02 || m1.x > mh + 0.02) schloss = 0.0;           // Licht hat gewechselt
	float still = 1.0 - smoothstep(0.4, 2.0, eigen), h = uGlatt.w * schloss * (1.0 - regung) * still, la = min(lo.x, mix(lo.x, ml, h)), ha = max(hi.x, mix(hi.x, mh, h)), auf = (lo.x - la) + (ha - hi.x); lo = vec3(la, lo.yz - auf * 0.6); hi = vec3(ha, hi.yz + auf * 0.6);
	vec3 aus = jetzt; float neu = traf;
	if (W > 0.0) {
		vec3 alt = stauche(min(verlauf(v) * uBelichtung, 60.0)); gipfel = max(gipfel, spitze(alt)); alt = yco(alt); vec3 mi = 0.5 * (lo + hi), e = 0.5 * (hi - lo) + 0.0015, a = abs((alt - mi) / e); float ue = max(a.x, max(a.y, a.z)); if (ue > 1.0) { alt = mi + (alt - mi) / ue; W *= mix(1.0, 0.72, smoothstep(1.0, 3.0, ue)); }
		float grenze = mix(mix(uGlatt.y, uGlatt.x, ruhe), 1.8, regung); W = min(W, grenze); aus = mix(alt, mix(breit, jetzt, clamp(W * 0.5, 0.0, 1.0)), neu / (W + neu)); neu += W;
	} else { aus = breit; neu = min(neu, 0.6); }
	// Feine Linie: Die Mitte liegt in einer Richtung ueber oder unter beiden Nachbarn. Dann gilt die Spanne rund vierzehn Bilder lang, auch wenn der Versatz die Linie verfehlt
	float r = 0.0; for (int i = 0; i < 4; i++) { float a = l[i] - l[4], b = l[8 - i] - l[4]; r = max(r, max(min(a, b), min(-a, -b))); } float fein = smoothstep(0.012, 0.05, r);
	float ln = mn.x, hn = mx.x; if (W > 0.0 && schloss > 0.0) { ln = min(ln, ml + max((ln - ml) * 0.10, 0.002)); hn = max(hn, mh - max((mh - hn) * 0.10, 0.002)); }
	float zu = max(fein, schloss - 0.0667) * still; vec3 r3 = max(ycoUm(aus), 0.0); r3 *= min(1.0, gipfel / max(spitze(r3), 1e-5)); o = vec4(entstauche(r3) / uBelichtung, bewegt ? -zf : zf); oMerk = vec4(fein > schloss ? zn : nahe, ln, hn, floor(clamp(neu, 0.0, 31.7) * 4.0 + 0.5) + 128.0 * floor(zu * 15.0 + 0.5));
}
