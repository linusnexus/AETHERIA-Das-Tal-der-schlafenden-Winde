// Kartenfeld fuer Laub: Zweige mit einzelnen Blaettern und Nadeln, beim Laden auf der Grafikkarte gemalt. Eine Karte ist ein Feld einer Texturreihe.
//   rg Neigung des Blatts (-1..1), b Ton (0 dunkel im Innern .. 1 hell an der Spitze), a weicher Abstand zum Rand: .5 liegt auf dem Rand
// masse: Schwelle je Karte und Mipstufe, mit der die gedeckte Flaeche gleich bleibt. Ohne sie wird Laub in der Ferne duenn oder zu Klumpen.
export const KARTEN = { nadel: [0, 3], ahorn: [3, 3], rund: [6, 2], bluete: [8, 2], laub: [10, 2], tanne: [12, 2], wedel: [14, 2], weide: [16, 2], eiche: [18, 2] }; // erste Karte, Zahl
export const KARTENZAHL = 20;

const MALEN = `
#include <rauschen>
uniform float uKarte;
float hz(float a, float b) { return AeHash(vec2(a + uKarte * 131.0, b)); }
vec2 dr(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(c * p.x - s * p.y, s * p.x + c * p.y); }
float strecke(vec2 p, vec2 a, vec2 b, out float t) { vec2 d = b - a; t = saturate(dot(p - a, d) / dot(d, d)); return length(p - a - d * t); }
vec4 oben; float tief; // oberstes Blatt: Neigung, Ton; tief: groesster Abstand zum Rand nach innen
void leg(float d, vec2 neig, float ton) { oben.z *= 1.0 - 0.42 * smoothstep(-0.022, 0.0, d); if (d > 0.0) oben = vec4(neig, ton, 1.0); tief = max(tief, d); } // d > 0 innen; ein Blatt wirft Schatten auf das, was darunter liegt
void zweig(vec2 p, vec2 a, vec2 b, float w0, float w1) { float t, d = strecke(p, a, b, t); leg(mix(w0, w1, t) - d, vec2(0.0), 0.20); }
void blatt(vec2 p, vec2 c, float w, float L, float breit, float ton, float n) { // spitzes Oval, Stiel bei c
	vec2 l = dr(p - c, -w); if (abs(l.x) > L * 0.7 + 0.03 || l.y < -0.03 || l.y > L + 0.03) return; float y = l.y / L; float h = breit * L * pow(max(sin(3.1416 * pow(saturate(y), 0.82)), 0.0), 0.85) * (1.0 - 0.25 * y); float zahn = 0.012 * L * sin(y * 46.0);
	float d = min((h + zahn - abs(l.x)) * 0.85, min(l.y, L - l.y) + 0.004); vec2 g = dr(vec2(sign(l.x) * 0.55, 0.18), w); float ader = smoothstep(0.0045, 0.0, abs(l.x)) * 0.20 + smoothstep(0.11, 0.0, abs(fract(y * 7.0 - abs(l.x) / L * 4.5) - 0.5)) * 0.085 - 0.10 * smoothstep(0.35 * h, h, abs(l.x)) * step(0.0, l.x);
	leg(d, g + vec2(hz(n, 71.0), hz(n, 72.0)) * 0.9 - 0.45, ton * (0.80 + 0.28 * y) + ader); }
void buchten(vec2 p, vec2 c, float w, float L, float ton, float n) { // Eiche: verkehrt eifoermig, runde Buchten zu beiden Seiten, kurzer Stiel
	vec2 l = dr(p - c, -w); l.x += 0.10 * L * sin(l.y / L * 3.0 + n) * (hz(n, 34.0) - 0.5); if (abs(l.x) > L * 0.45 + 0.03 || l.y < -0.03 || l.y > L + 0.03) return; float y = saturate(l.y / L), pr = pow(max(sin(3.1416 * pow(y, 1.35)), 0.0), 0.75), sg = l.x > 0.0 ? 0.35 : 0.0, u = fract(y * 4.4 - abs(l.x) / L * 0.9 + sg) - 0.5, h = 0.36 * L * (pr * (0.58 + 0.42 * sqrt(max(0.0, 1.0 - 4.0 * u * u))) + 0.03);
	float ader = smoothstep(0.0045, 0.0, abs(l.x)) * 0.20 + smoothstep(0.09, 0.0, abs(u)) * smoothstep(h, 0.0, abs(l.x)) * 0.13; leg(min((h - abs(l.x)) * 0.7, min(l.y, L - l.y) + 0.004), dr(vec2(sign(l.x) * 0.50 - u * 0.5, 0.15), w) + vec2(hz(n, 71.0), hz(n, 72.0)) * 0.9 - 0.45, ton * (0.82 + 0.26 * y) + ader); }
void lappen(vec2 p, vec2 c, float w, float R, float ton, float n) { // Ahorn: fuenf spitze Lappen mit Zaehnen, breiter Grund, Stiel nach unten
	vec2 l = dr(p - c, -w); l.x /= mix(0.62, 1.0, hz(n, 33.0)); float r = length(l); if (r > R * 1.2 + 0.03) return; float a = abs(atan(l.x, l.y)), k = a < 0.50 ? 0.0 : a < 1.52 ? 0.98 : 2.05, m = k == 0.0 ? 1.0 : k < 1.5 ? 0.90 : 0.56, u = abs(a - k) / 0.52; float spitz = pow(max(1.0 - u, 0.0), 1.35), zahn = (1.0 - abs(fract(u * 2.6 + 0.35) - 0.5) * 2.0) * 0.13 * (1.0 - spitz);
	float e = R * m * (0.47 + 0.53 * spitz + zahn) * (a > 2.75 ? 0.45 : 1.0); float d = (e - r) * 0.55; float ader = smoothstep(0.07, 0.0, u) * 0.18 * smoothstep(R, 0.0, r); leg(d, dr(vec2((a - k) * sign(l.x) * 0.9, 0.2), w) + vec2(hz(n, 71.0), hz(n, 72.0)) - 0.5, ton * (0.84 + 0.24 * r / R) + ader); float t; float st = strecke(p, c, c - dr(vec2(0.0, R * 0.75), w), t); leg(0.0035 - st, vec2(0.0), 0.35); }
void stern(vec2 p, vec2 c, float R, float n, float ton) { // Kurztrieb der Laerche: ein Dutzend Nadeln strahlt aus, jedes Bueschel anders gekippt und jede Nadel anders lang
	vec2 l = p - c; if (length(l) > R + 0.03) return; l = dr(l, hz(n, 31.0) * 6.283); float flach = mix(0.38, 1.0, hz(n, 32.0)); l.y /= flach; float r = length(l), N = 14.0, a = atan(l.y, l.x) / 6.2831853 * N, k = floor(a + 0.5), u = (a - k) * 6.2831853 / N, len = R * (0.45 + 0.55 * hz(n, 40.0 + mod(k, N)));
	float d = min((0.0040 * (1.0 - 0.5 * r / R) - abs(sin(u)) * r * step(abs(u), 1.2) * mix(0.7, 1.0, flach)), (len - r) * 0.5); d = max(d, 0.004 - r); leg(d, vec2(cos(k), sin(k)) * 0.30 + vec2(hz(n, 71.0), hz(n, 72.0)) * 0.8 - 0.4, ton * (0.70 + 0.42 * r / R)); }
void kamm(vec2 p, vec2 a, vec2 b, float L, float dichte, float ton, float n, float breit) { // Nadeln oder Fiedern zu beiden Seiten einer Rippe
	vec2 e = b - a; float len = length(e); e /= len; vec2 l = vec2(dot(p - a, vec2(-e.y, e.x)), dot(p - a, e)); float y = l.y / len; if (abs(l.x) > L + 0.03 || y < -0.1 || y > 1.15) return; float zu = L * (y < 0.12 ? y / 0.12 * 0.5 + 0.5 : 1.0 - 0.72 * smoothstep(0.35, 1.0, y)); float s = (l.y - abs(l.x) * 0.55) * dichte + (l.x > 0.0 ? 0.5 : 0.0), k = floor(s + 0.5), u = (s - k) / dichte, r = abs(l.x) / max(zu, 1e-3); float gilt = step(0.0, k) * step(k, len * dichte);
	float d = min((breit * (1.0 - 0.7 * r) - abs(u)) * 0.85, (zu * (0.82 + 0.18 * hz(n, k)) - abs(l.x)) * 0.6); if (gilt > 0.5) leg(d, vec2(sign(l.x) * 0.35, 0.1) + vec2(hz(n + k, 71.0), hz(n + k, 72.0)) * 0.5 - 0.25, ton * (0.78 + 0.30 * r)); }
void main() {
	vec2 p = q; oben = vec4(0.0, 0.0, 0.45, 0.0); tief = -1.0; float K = uKarte; p.x = 0.5 + (p.x - 0.5) * 1.0;
	if (K < 3.0) { // Laerche: Zweig mit Seitentrieben, an jedem Kurztrieb ein Nadelbueschel
		float neig = (hz(1.0, 1.0) - 0.5) * 0.10; vec2 a = vec2(0.5, -0.02), b = vec2(0.5 + neig, 0.93);
		for (int lage = 0; lage < 2; lage++) { float ho = float(lage); zweig(p, a, b, 0.009, 0.003); // Nadeln einzeln und mit Luft dazwischen: dichte Bueschel laufen aus ein paar Metern zu runden Lappen zusammen und sehen aus wie Laub
			for (int j = 0; j < 14; j++) { float f = float(j), y = min(0.02 + f * 0.066 + 0.03 * ho + 0.02 * hz(f, 5.0 + ho), 1.0), s = mod(f + ho, 2.0) < 0.5 ? -1.0 : 1.0, L = (0.44 * (1.0 - 0.80 * y) + 0.05) * (0.70 + 0.40 * hz(f, 6.0 + ho)); vec2 c = mix(a, b, y), r = normalize(vec2(s, 0.55 + 0.60 * hz(f, 7.0 + ho))), e = c + r * L; if (distance(p, c + r * dot(p - c, r)) > 0.09) continue; zweig(p, c, e, 0.0048, 0.0020);
				kamm(p, c, e, 0.041, 50.0, mix(0.42, 0.82, ho) + 0.14 * (hz(f, 12.0 + ho) - 0.5), f + ho * 40.0, 0.0047);
				for (int i = 0; i < 6; i++) { float t = (float(i) + 0.5 + 0.5 * ho) * 0.082; if (t > L) break; float n = f * 17.0 + float(i) + ho * 400.0; stern(p, c + r * t + (vec2(hz(n, 8.0), hz(n, 9.0)) - 0.5) * 0.020, 0.044 + 0.022 * hz(n, 10.0), n, mix(0.50, 0.92, ho) + 0.22 * (hz(n, 11.0) - 0.5)); }
				stern(p, e, 0.036, f * 17.0 + 13.0 + ho * 400.0, mix(0.56, 0.98, ho)); }
			kamm(p, a, b, 0.044, 48.0, mix(0.50, 0.90, ho), 90.0 + ho, 0.0048); }
	} else if (K < 6.0) { // Ahorn: Stiele aus der Mitte, Blaetter ueberlappen wie Schindeln
		for (int i = 0; i < 6; i++) { float f = float(i), w = f * 1.05 + hz(f, 1.0); zweig(p, vec2(0.5), 0.5 + vec2(cos(w), sin(w)) * 0.36, 0.008, 0.003); }
		for (int i = 0; i < 34; i++) { float f = float(i), w = f * 2.39996 + hz(1.0, 2.0) * 6.0, r = 0.37 * sqrt(1.0 - f / 36.0) * (0.86 + 0.2 * hz(f, 3.0)), R = 0.105 + 0.040 * hz(f, 4.0); vec2 c = 0.5 + vec2(cos(w), sin(w)) * r; lappen(p, c, -w + 1.5708 + (hz(f, 5.0) - 0.5) * 1.3, R, 0.46 + 0.50 * f / 34.0 + 0.16 * (hz(f, 6.0) - 0.5), f); }
	} else if (K < 8.0) { // Strauch: kleine runde Blaetter an kurzen Ruten
		for (int j = 0; j < 9; j++) { float f = float(j), w = f * 0.698 + hz(f, 1.0) * 0.5, L = 0.40 + 0.07 * hz(f, 2.0); vec2 d = vec2(cos(w), sin(w)), e = 0.5 + d * L; zweig(p, vec2(0.5), e, 0.007, 0.0025);
			for (int i = 0; i < 9; i++) { float t = (float(i) + 1.0) / 9.5, n = f * 13.0 + float(i), s = mod(float(i), 2.0) < 0.5 ? -1.0 : 1.0; blatt(p, 0.5 + d * (L * t), w - 1.5708 + s * (0.95 - 0.4 * t) + (hz(n, 3.0) - 0.5) * 0.5, 0.070 + 0.030 * hz(n, 4.0), 0.36, 0.44 + 0.50 * t + 0.18 * (hz(n, 5.0) - 0.5), n); } }
	} else if (K < 10.0) { // Bluetenzweig: Rute mit spitzen Blaettern, darauf Buescheln aus fuenfblaettrigen Blueten, dazwischen Luft und Knospen
		for (int j = 0; j < 7; j++) { float f = float(j), w = f * 0.898 + hz(f, 1.0) * 0.6, L = 0.40 + 0.06 * hz(f, 2.0); vec2 d = vec2(cos(w), sin(w)); zweig(p, vec2(0.5), 0.5 + d * L, 0.009, 0.003);
			for (int i = 0; i < 6; i++) { float n = f * 7.0 + float(i), s = mod(float(i), 2.0) < 0.5 ? -1.0 : 1.0; blatt(p, 0.5 + d * L * (0.22 + 0.155 * float(i)), w - 1.57 + s * (0.95 - 0.09 * float(i)) + (hz(n, 2.0) - 0.5) * 0.6, 0.105 + 0.03 * hz(n, 4.0), 0.30, 0.34 + 0.20 * hz(n, 5.0), n); } }
		for (int j = 0; j < 13; j++) { float fj = float(j), w = fj * 2.39996 + hz(2.0, 1.0) * 6.0, r = 0.385 * sqrt((fj + 0.6) / 13.0); vec2 m = 0.5 + vec2(cos(w), sin(w)) * r; if (distance(p, m) > 0.15) continue;
			for (int i = 0; i < 7; i++) { float n = 30.0 + fj * 9.0 + float(i), wi = float(i) * 1.047 + hz(n, 8.0), ri = i == 6 ? 0.0 : 0.055 + 0.018 * hz(n, 9.0); vec2 c = m + vec2(cos(wi), sin(wi)) * ri, l = p - c; float R = 0.030 + 0.014 * hz(n, 4.0); if (hz(n, 7.0) < 0.16) R *= 0.45; vec2 g = vec2(hz(n, 71.0), hz(n, 72.0)) - 0.5; l += g * dot(l, g) * 1.6; float rr = length(l); if (rr > R + 0.03) continue;
				float a = atan(l.y, l.x) + n, pe = abs(fract(a / 1.2566) - 0.5) * 2.0, e = R * (0.30 + 0.70 * pow(max(0.0, 1.0 - pe * pe), 0.55)) * (1.0 - 0.13 * smoothstep(0.22, 0.0, pe)); float x = rr / R; leg((e - rr) * 0.8, l / R * 0.55 + g * 1.1, mix(0.40, 0.60 + 0.38 * smoothstep(0.15, 1.0, x), smoothstep(0.10, 0.26, x)) * (0.92 + 0.16 * hz(n, 5.0)) - 0.10 * smoothstep(0.10, 0.0, pe) * x); } }
	} else if (K < 12.0) { // Laub: Zweig mit spitzen Blaettern, wechselstaendig
		vec2 a = vec2(0.5, 0.0), b = vec2(0.5 + 0.06 * (hz(1.0, 1.0) - 0.5), 0.80); zweig(p, a, b, 0.010, 0.004);
		for (int j = 0; j < 7; j++) { float f = float(j), y = 0.02 + f * 0.115, s = mod(f, 2.0) < 0.5 ? -1.0 : 1.0, L = 0.40 * (1.0 - 0.55 * y); vec2 c = mix(a, b, y), d = normalize(vec2(s, 0.75)), e = c + d * L; zweig(p, c, e, 0.006, 0.0025); for (int i = 0; i < 7; i++) { float t = (float(i) + 0.6) / 6.6, n = f * 11.0 + float(i), s2 = mod(float(i), 2.0) < 0.5 ? -1.0 : 1.0; blatt(p, c + d * L * t, atan(-d.x, d.y) + s2 * (0.85 - 0.5 * t) + (hz(n, 3.0) - 0.5) * 0.4, 0.125 + 0.03 * hz(n, 4.0), 0.27, 0.42 + 0.50 * t + 0.18 * (hz(n, 5.0) - 0.5), n); } }
		for (int i = 0; i < 9; i++) { float n = 200.0 + float(i), t = float(i) / 8.0, s2 = mod(float(i), 2.0) < 0.5 ? -1.0 : 1.0; blatt(p, mix(a, b, 0.25 + 0.72 * t), s2 * (0.9 - 0.8 * t) , 0.14, 0.27, 0.72 + 0.24 * t, n); }
	} else if (K < 14.0) { // Tanne: haengende Zweige, Nadeln wie ein Kamm
		vec2 a = vec2(0.5, 0.0), b = vec2(0.5, 0.92); for (int lage = 0; lage < 2; lage++) { float ho = float(lage); for (int j = 0; j < 10; j++) { float f = float(j), y = 0.02 + f * 0.088 + 0.03 * ho, s = mod(f + ho, 2.0) < 0.5 ? -1.0 : 1.0, L = (0.46 * (1.0 - 0.80 * y) + 0.04) * (0.85 + 0.25 * hz(f, 6.0 + ho)); vec2 c = mix(a, b, y), e = c + normalize(vec2(s, 0.85 + 0.5 * hz(f, 7.0 + ho))) * L; zweig(p, c, e, 0.005, 0.002); kamm(p, c, e, 0.040, 74.0, mix(0.48, 0.88, ho) + 0.16 * (hz(f, 8.0 + ho) - 0.5), f + ho * 40.0, 0.0056); } kamm(p, a, b, 0.045, 70.0, mix(0.55, 0.95, ho), 90.0 + ho, 0.0060); }
	} else if (K >= 18.0) { // Eiche: Blaetter sitzen gedraengt an den Zweigspitzen, dazwischen Luft
		for (int j = 0; j < 7; j++) { float f = float(j), w = f * 0.898 + hz(f, 1.0) * 0.5, L = j == 6 ? 0.10 : 0.24 + 0.09 * hz(f, 2.0); vec2 d = vec2(cos(w), sin(w)), e = 0.5 + d * L; zweig(p, vec2(0.5), e, 0.009, 0.004); if (distance(p, e) > 0.26) continue;
			for (int i = 0; i < 8; i++) { float n = f * 11.0 + float(i); buchten(p, e - d * 0.02 * float(i), w - 1.5708 + float(i) * 2.39996 * (i < 5 ? 0.42 : 1.0) - 1.6 + (hz(n, 3.0) - 0.5) * 0.7, 0.155 + 0.045 * hz(n, 4.0), 0.44 + 0.055 * float(i) + 0.18 * (hz(n, 5.0) - 0.5), n); } }
	} else if (K >= 16.0) { // Haengende Ruten: laufen oben und unten durch, damit sich Stueck an Stueck reiht; schmale Blaetter zeigen nach unten
		for (int j = 0; j < 5; j++) { float f = float(j), x0 = 0.12 + 0.19 * f, am = 0.018 + 0.03 * hz(f, 1.0), ph = hz(f, 2.0) * 6.283; float xr = x0 + am * sin(p.y * 6.2832 + ph); leg((0.0045 - abs(p.x - xr)) * 0.9, vec2(0.0), 0.30);
			for (int i = -1; i < 13; i++) { float n = f * 17.0 + mod(float(i) + 13.0, 13.0), y = (float(i) + 0.5 * hz(f, 6.0)) / 13.0, s = mod(float(i) + 14.0 + f, 2.0) < 0.5 ? -1.0 : 1.0; blatt(p, vec2(x0 + am * sin(y * 6.2832 + ph), y), s * (0.30 + 0.45 * hz(n, 3.0)), 0.155 + 0.04 * hz(n, 4.0), 0.105, 0.46 + 0.40 * hz(n, 5.0), n); } }
	} else { // Wedel: Farn, Palme
		vec2 a = vec2(0.5, 0.0), b = vec2(0.5 + 0.05 * (hz(1.0, 1.0) - 0.5), 0.97); zweig(p, a, b, 0.011, 0.004); if (K < 15.0) { for (int j = 0; j < 17; j++) { float f = float(j), y = 0.05 + f * 0.054, L = 0.44 * sin(3.1416 * pow(1.0 - y * 0.93, 1.35)) + 0.02; for (int s = -1; s <= 1; s += 2) { vec2 c = mix(a, b, y), e = c + normalize(vec2(float(s), 0.42)) * L; kamm(p, c, e, 0.036, 44.0, 0.56 + 0.34 * y + 0.14 * (hz(f, 4.0 + float(s)) - 0.5), f * 2.0 + float(s), 0.0098); } } } else kamm(p, a, b, 0.42, 26.0, 0.80, 3.0, 0.0165);
	}
	vec2 n = oben.xy; if (tief <= 0.0) n = vec2(0.0); o = vec4(clamp(n, vec2(-1.0), vec2(1.0)) * 0.5 + 0.5, saturate(tief > 0.0 ? oben.z : 0.55), saturate(0.5 + tief * 30.0));
}`;

// Schwellen aus den Mipstufen lesen: gleicher Anteil gedeckter Bildpunkte wie in der feinsten gelesenen Stufe. tex: WebGL-Textur (Reihe), kanal: Stelle der Deckung
// Gelesen wird in einen Puffer und abgeholt, wenn er fertig ist: Beim Start uebersetzt die Grafikseite noch Programme, sofort zu lesen hielte den Hauptfaden solange an. Alle GL-Rufe geschehen vor dem ersten Warten
export async function deckungsmass(gl, tex, zahl, b, h, stufen, ab = 1, kanal = 3) { // -> Float32Array zahl * stufen
	const M = new Float32Array(zahl * stufen).fill(.5), mass = s => [Math.max(1, b >> s), Math.max(1, h >> s)], lage = []; let gross = 0; for (let s = ab; s < stufen; ++s) { lage[s] = gross; const [w, v] = mass(s); gross += w * v * 4; }
	const fb = gl.createFramebuffer(), puffer = gl.createBuffer(); let da = stufen; gl.bindFramebuffer(gl.FRAMEBUFFER, fb); gl.pixelStorei(gl.PACK_ALIGNMENT, 1); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, puffer); gl.bufferData(gl.PIXEL_PACK_BUFFER, gross * zahl, gl.STREAM_READ);
	for (let k = 0; k < zahl; ++k) for (let s = ab; s < da; ++s) { gl.framebufferTextureLayer(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, tex, s, k); if (!k && gl.checkFramebufferStatus(gl.FRAMEBUFFER) !== gl.FRAMEBUFFER_COMPLETE) { da = s; break; } gl.readPixels(0, 0, ...mass(s), gl.RGBA, gl.UNSIGNED_BYTE, k * gross + lage[s]); }
	gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.deleteFramebuffer(fb); const zaun = gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE, 0); gl.flush();
	while (zaun && !gl.isContextLost() && gl.clientWaitSync(zaun, 0, 0) === gl.TIMEOUT_EXPIRED) await new Promise(r => setTimeout(r, 8));
	const alles = new Uint8Array(gross * zahl); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, puffer); gl.getBufferSubData(gl.PIXEL_PACK_BUFFER, 0, alles); gl.bindBuffer(gl.PIXEL_PACK_BUFFER, null); gl.deleteBuffer(puffer); gl.deleteSync(zaun);
	for (let k = 0; k < zahl; ++k) { let soll = 0; for (let s = ab; s < da; ++s) { const [w, v] = mass(s), n = w * v, von = k * gross + lage[s], H = new Uint32Array(257); for (let i = von + kanal; i < von + n * 4; i += 4) ++H[alles[i]];
		if (s === ab) { for (let a = 128; a < 256; ++a) soll += H[a]; soll /= n; continue; } let c = 0, a = 255; for (; a > 12; --a) { c += H[a]; if (c / n >= soll) break; } M[k * stufen + s] = Math.max(.08, Math.min(.62, a / 255)); } }
	return M;
}

// Dasselbe Mass aus einem einzigen gelesenen Bild (Stufe 0, RGBA): die groeberen Stufen werden hier gemittelt wie auf der Grafikkarte (je vier Bildpunkte). Ein Lesen statt eines je Stufe,
// fuer Aufnahmen waehrend des Spiels. -> Float32Array stufen
export function deckungAus(px, b, h, stufen, kanal = 3) {
	const M = new Float32Array(stufen).fill(.5); let a = new Uint8Array(b * h), n = b * h, soll = 0; for (let i = 0; i < n; ++i) { const v = px[i * 4 + kanal]; a[i] = v; if (v >= 128) ++soll; } soll /= n;
	for (let s = 1; s < stufen && b > 1 && h > 1; ++s) { const w = b >> 1, v = h >> 1, z = new Uint8Array(w * v), H = new Uint32Array(257); for (let y = 0; y < v; ++y) for (let x = 0; x < w; ++x) { const o = 2 * y * b + 2 * x, m = (a[o] + a[o + 1] + a[o + b] + a[o + b + 1] + 2) >> 2; z[y * w + x] = m; ++H[m]; }
		a = z; b = w; h = v; n = w * v; let c = 0, e = 255; for (; e > 12; --e) { c += H[e]; if (c / n >= soll) break; } M[s] = Math.max(.08, Math.min(.62, (e - .5) / 255)); } // halbe Stufe tiefer: genau auf der Schwelle gilt noch als gedeckt, auch nach dem Runden
	return M;
}

export async function karten(B, kante = 512) { // -> { bild: Textur, mass: Textur, kante, stufen }
	const { THREE, renderer } = B, gl = renderer.getContext(); const rt = new THREE.WebGLArrayRenderTarget(kante, kante, KARTENZAHL, { type: THREE.UnsignedByteType, format: THREE.RGBAFormat, minFilter: THREE.LinearMipmapLinearFilter, magFilter: THREE.LinearFilter, depthBuffer: false, generateMipmaps: false }); rt.texture.wrapS = rt.texture.wrapT = THREE.ClampToEdgeWrapping; rt.texture.anisotropy = 4;
	const m = B.stoff({ name: 'laubkarten malen', farbe: MALEN, uniforms: { uKarte: { value: 0 } }, mischung: 'voll' }); await B.uebersetze([m]);
	for (let k = 0; k < KARTENZAHL; ++k) { m.uniforms.uKarte.value = k; m.uniformsNeedUpdate = true; renderer.setRenderTarget(rt, k); B.quad(m); await (B.tor?.luft() ?? 0); }
	const roh = renderer.properties.get(rt.texture).__webglTexture; gl.bindTexture(gl.TEXTURE_2D_ARRAY, roh); gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MAX_LEVEL, 1000); gl.generateMipmap(gl.TEXTURE_2D_ARRAY); gl.texParameteri(gl.TEXTURE_2D_ARRAY, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
	const stufen = Math.log2(kante) + 1 | 0, liest = deckungsmass(gl, roh, KARTENZAHL, kante, kante, Math.min(stufen, 8), 1); renderer.resetState(); renderer.setRenderTarget(null); m.dispose(); const M = await liest;
	const mass = new THREE.DataTexture(M, Math.min(stufen, 8), KARTENZAHL, THREE.RedFormat, THREE.FloatType); mass.needsUpdate = true; return { bild: rt.texture, mass, kante, stufen: Math.min(stufen, 8), ziel: rt };
}
