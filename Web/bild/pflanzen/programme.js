// Programme der Pflanzen: Kraut (Gras, Blumen, Farn), Laub, Rinde, Tafeln. Je Programm eine Farbfassung und eine Schattenfassung (define SCHATTEN).
// Alle Uebergaenge haengen stetig am Abstand zum Auge. Nichts erscheint oder verschwindet auf einen Schlag.

// Anteile ueber den Abstand d. Dieselben Formeln rechnet pflanzen.js beim Zaehlen der Standorte (WEITEN).
export const WEITEN = { halm1: [14, 30], halm2: [54, 82], duenn: [45, 92, 138], ende: [118, 160] };
export const bueschel = (d, k = 1) => { const st = (a, b) => { const t = Math.max(0, Math.min(1, (d * k - a) / (b - a))); return t * t * (3 - 2 * t); }, [a, b, c] = WEITEN.duenn; return 1.1 - .55 * st(a, b) - .33 * st(b - 4, c); };

const RASTER = `
// Punktraster eines Uebergangs. f > 0: sichtbar zum Anteil f; f < 0: die andere Haelfte dazu; >= 1 ganz sichtbar
void wechsel(float f) { if (f >= 1.0) return; float r = raster(gl_FragCoord.xy); if (f >= 0.0 ? r >= f : r < 1.0 + f) discard; }
// Sichtschneise zwischen Kamera und Figur, dazu die letzten Zentimeter vor der Kamera
void schneise(vec3 ort) { if (AeSight(ort, uAuge, uSchneise, gl_FragCoord.xy) < 0.5) discard; }
`;

// ---------------------------------------------------------------- Kraut
export const krautEcken = `
#include <wind>
#include <wiese>
in vec3 aMitte, aSeite; in vec2 aArt; in vec2 aFuss; in vec4 aNorm, aFarbe; // Seite in 0.1 mm; Art: 0 links 1 rechts 2 Spitze 3 anderes 4 Bluete 5 6 ihr Stiel links rechts 7 Rispe, Rang
in vec3 iOrt; in float iMass; in vec2 iRang; in vec4 iDreh, iTon, iHang;
uniform vec4 uReich; // x Massstab der Entfernungen (Blickwinkel), y Bildpunkt in 1 m Abstand, z 1: Schattenpass, w Dichte der Wiese (Guete)
out vec3 vOrt; out vec3 vNorm; out vec4 vFarbe; out vec4 vHalm; out vec3 vLaengs; // Halm: quer -1..1, Hoehenanteil, Glanz, Ferne
float st(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3.0 - 2.0 * t); }
void main() {
	float mass = iMass / 8192.0, rang = aArt.y / 255.0, wahl = iRang.x, saat = iRang.y; vec3 o = iOrt; float weg_ = distance(o, uAuge), d = (weg_ < NAH_VOLL ? weg_ : NAH_VOLL + (weg_ - NAH_VOLL) * NAH_DANN) * uReich.x, wiese_ = mix(1.0, uReich.w, st(NAH_VOLL, NAH_VOLL * 1.4, weg_)); // nah ist jede Guete voll
	float A = mix(1.06, HALM_1, st(HALM1_A, HALM1_B, d)); A = mix(A, HALM_2, st(HALM2_A, HALM2_B, d)); float D0 = 1.1 - 0.55 * st(DUENN_A, DUENN_B, d) - 0.33 * st(DUENN_B - 4.0, DUENN_C, d), D = D0 * wiese_, E = 1.0 - st(ENDE_A, ENDE_B, d);
	bool rispe = aArt.x > 6.5, stiel = aArt.x > 4.5 && !rispe, bluete = aArt.x > 3.5 && aArt.x < 4.5; float Ab = bluete || stiel ? max(A, 0.5) : A; float lebt = saturate((Ab - rang) / 0.06) * saturate((D - wahl) / 0.1) * E; lebt *= aArt.x > 2.5 ? smoothstep(0.35, 0.90, weg_) : smoothstep(0.12, 0.50, weg_); // Blueten und Rispen treten frueher zurueck, sonst haengen sie wie Papier vor dem Auge
	if (lebt <= 0.0) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); vOrt = o; vNorm = vec3(0.0, 0.0, 1.0); vFarbe = vec4(0.0); vHalm = vec4(0.0); vLaengs = vec3(0.0, 0.0, 1.0); weg(o, o); return; }
	vec2 w = wuchs(o.xy); if (rispe) lebt *= st(0.12, 0.42, w.y) * (1.0 - st(9.0, 20.0, d)); /* Rispen in lockeren Flecken, die im Gras auslaufen */ float hoch = aNorm.w, breit = pow(1.0 / (min(A, 1.0) * min(D0, 1.0)), 0.80) * pow(1.0 / wiese_, mix(0.25, 0.80, st(6.0, 50.0, d))); // wer bleibt, deckt fuer die anderen mit; nah bleibt ein Halm ein Halm
	vec3 seite = aSeite * 1e-4; float br = length(seite) * mass; if (stiel) breit = max(1.0, min(0.55 * uReich.y * weg_ / max(br, 1e-4), 5.0)); else if (aArt.x < 2.5) breit = max(breit * mix(0.50 / max(breit, 1.0), 1.0, st(0.8, 3.4, weg_)), min(0.55 * uReich.y * weg_ / max(br, 1e-4), 7.0)); else breit = 1.0 + (breit - 1.0) * (bluete ? 0.55 : 0.35);
	vec3 fuss = vec3(aFuss, 0.0), m = aMitte - fuss; m.z *= w.x; vec3 p = fuss + m * vec3(lebt, lebt, lebt) + seite * (breit * min(1.0, lebt * 2.0)); vec3 q = drehe(iDreh, p) * mass; vec3 fq = drehe(iDreh, fuss) * mass; vec3 grund = vec3(iHang.xy, 0.0); grund.z = sqrt(max(0.05, 1.0 - dot(grund.xy, grund.xy))); float hang = -dot(grund.xy, fq.xy) / grund.z - fq.z; fq.z += hang; q.z += hang; vec3 n = drehe(iDreh, aNorm.xyz);
	vec3 wo = o + fq; vec3 h = vec3(0.0, 0.0, max(q.z - fq.z, 0.0)), quer = q - fq - h; // Hoehe ueber dem eigenen Fuss biegt sich, was daneben liegt, wandert mit
	float steif = 0.35 + 0.65 * hoch; vec2 druck = druckwelle(o, 0.0).xy + tritt(o) * 1.35, nei = halmwind(wo, saat, 0.0) + druck * 1.05; vec3 ort = wo + quer + neige(h, nei, steif);
	vec2 bend = clamp(nei * steif, -1.2, 1.2); vec3 laengs = normalize(vec3(bend + quer.xy * 2.0, 1.0));
	float fern = st(22.0, 120.0, d);
	vec3 c = aFarbe.rgb / 0.8; c *= c; vec3 ton = iTon.rgb / 0.8; c *= ton * ton; vec3 boden = bodenton(o);
	if (bluete) c *= 1.05; else { c *= mix(vec3(0.84, 1.0, 0.92), vec3(1.03, 1.00, 0.84), w.y * 0.5 + 0.5); c = mix(c, boden * (dot(c, vec3(0.3, 0.6, 0.1)) / max(dot(boden, vec3(0.3, 0.6, 0.1)), 1e-3)), 0.38); c = mix(boden * 0.84, c, smoothstep(-0.05, 0.75, hoch) * (1.0 - 0.45 * fern)); c = mix(c, boden * (0.86 + 0.30 * hoch), fern * 0.88);
		c *= mix(1.0, mix(0.82, 1.34, smoothstep(0.06, 0.70, wiesenboe(o.xy, uZeit))), hoch * E); } // gelegte Halme zeigen ihre helle Unterseite: die Boe laeuft als Lichtwelle ueber die Wiese
	vOrt = ort; vNorm = normalize(mix(n + grund * 1.5, grund, fern * 0.85) + vec3(bend * 0.35, 0.0)); vFarbe = vec4(c, mix(mix(0.52, 1.0, smoothstep(0.0, 0.7, hoch)), 0.92, fern * 0.7)); vLaengs = laengs;
	vHalm = vec4(aArt.x < 0.5 || (stiel && aArt.x < 5.5) ? -1.0 : aArt.x < 1.5 || stiel ? 1.0 : 0.0, hoch, bluete ? 0.0 : 1.0, fern);
#if defined(TEMPO) && defined(BEWEGT)
	vec2 vorN = halmwind(wo, saat, uDt) + (druckwelle(o, uDt).xy + tritt(o) * 1.35) * 1.05; weg(ort, wo + quer + neige(h, vorN, steif));
#endif
	gl_Position = clip(ort); }`;
export const krautFarbe = `
#include <licht>
#include <nebel>
#include <wind>
in vec3 vOrt; in vec3 vNorm; in vec4 vFarbe; in vec4 vHalm; in vec3 vLaengs;
void main() {
	vec3 V = normalize(uAuge - vOrt), T = normalize(vLaengs), n = normalize(vNorm); vec3 q = cross(T, V); float ql = length(q); float nah = 1.0 - vHalm.w;
	n = normalize(n + (ql > 1e-3 ? q / ql : vec3(0.0)) * (vHalm.x * 0.42 * nah * vHalm.z)); // Halm gewoelbt, auch wenn das Netz flach ist
	n = normalize(n + uLicht * max(0.0, 0.30 - dot(n, uLicht))); // kein Halm steht ganz im eigenen Schatten: duenn, wie er ist, gaebe das schwarze Striche und Punkte
	Surf s = surf(); s.c = vFarbe.rgb * (1.0 - 0.10 * smoothstep(0.25, 0.0, abs(vHalm.x)) * nah * vHalm.z); s.n = n; s.ao = vFarbe.a; s.rau = mix(0.82, 0.44, uNass); s.glanz = 0.30 + 0.5 * uNass; s.klar = 0.50 * smoothstep(0.05, 0.8, vHalm.y); s.durch = vec3(0.90, 1.06, 0.50);
	vec3 sonne = schattenlicht(vOrt + uLicht * 0.24, n); /* am Nachbarhalm vorbei: Baeume und Haeuser werfen Schatten auf die Wiese, Halme nur auf den Boden */ vec3 c = beleuchteMit(s, vOrt, V, sonne);
	// Glanz laengs des Halms: Boeen kippen die Halme, der Schimmer laeuft als Welle ueber die Wiese. Nass deutlich staerker
	vec3 H = normalize(uLicht + V); float th = dot(T, H), g = pow(max(1.0 - th * th, 0.0), mix(26.0, 90.0, uNass)) * saturate(dot(n, uLicht) + 0.35); c += uSonneC * sonne * (g * vFarbe.a * vHalm.y * vHalm.z * mix(0.050, 0.26, uNass)) * mix(vec3(1.0), s.c * 2.2, 0.45 * (1.0 - uNass));
	fest(nebel(c, vOrt), n, 17.0, MERK_OHNE_TUSCHE); }`;

// ---------------------------------------------------------------- Laub und Rinde
const BAUMKOPF = `
#include <wind>
in vec4 iOrt; in vec4 iDreh; in vec4 iTon; in float iBlende; // Ort + Groesse, Drehung, Toenung + Zufall, Anteil im Punktraster (siehe wechsel)
uniform float uHoehe; // der Gestalt bei Groesse 1
`;
export const laubEcken = `${BAUMKOPF}
in vec3 aOrt; in vec4 aNorm, aFarbe, aKarteN; // Verdeckung in Norm.w; Karte: uv, Nummer / 255, Zufall

out vec3 vOrt; out vec3 vNorm; out vec4 vFarbe; out vec4 vKarte; out float vBlende; out float vAo;
void main() {
	float mass = iOrt.w; vec3 r = drehe(iDreh, aOrt) * mass, n = drehe(iDreh, aNorm.xyz), wind = baumwind(r, iOrt.xyz, uHoehe * mass, iTon.w, aFarbe.a, 0.0); vec3 ort = iOrt.xyz + r + wind;
	vec3 c = aFarbe.rgb / 0.8; c *= c; vec3 ton = iTon.rgb / 0.8; vOrt = ort; vNorm = n; vFarbe = vec4(c * ton * ton * (0.90 + 0.20 * fract(aKarteN.w * 7.0)), aFarbe.a); vKarte = vec4(aKarteN.xy, floor(aKarteN.z * 255.0 + 0.5), aKarteN.w); vBlende = iBlende; vAo = aNorm.w;
#if defined(TEMPO) && defined(BEWEGT)
	weg(ort, iOrt.xyz + r + baumwind(r, iOrt.xyz, uHoehe * mass, iTon.w, aFarbe.a, uDt));
#endif
	gl_Position = clip(ort); }`;
// Karte lesen: Deckung mit der Schwelle der getroffenen Mipstufe, damit Laub in jeder Entfernung gleich dicht bleibt
export const KARTE = `
uniform mediump sampler2DArray uKarten; uniform sampler2D uKartenMass; uniform vec2 uKartenK; // K: Kante, Zahl der Stufen
float kartenStufe(vec2 dx, vec2 dy) { float a = dot(dx, dx), b = dot(dy, dy); return clamp(0.5 * log2(max(max(min(a, b), max(a, b) * 0.10) * uKartenK.x * uKartenK.x, 1e-6)), 0.0, uKartenK.y - 1.0); } // flach gesehene Karten nicht nach ihrer langen Achse verwaschen
float kartenSchwelle(float nr, float l) { float i = floor(l); return mix(texelFetch(uKartenMass, ivec2(int(i), int(nr + 0.5)), 0).r, texelFetch(uKartenMass, ivec2(int(min(i + 1.0, uKartenK.y - 1.0)), int(nr + 0.5)), 0).r, l - i); }
`;
export const laubFarbe = `
#include <licht>
#include <nebel>
#include <wind>
${KARTE}${RASTER}
in vec3 vOrt; in vec3 vNorm; in vec4 vFarbe; in vec4 vKarte; in float vBlende; in float vAo;
void main() {
	vec2 uv = vKarte.xy, dx = dFdx(uv), dy = dFdy(uv); vec3 px = dFdx(vOrt), py = dFdy(vOrt); wechsel(vBlende); schneise(vOrt);
	vec3 n = normalize(vNorm), V = normalize(uAuge - vOrt); Surf s = surf(); s.c = vFarbe.rgb; s.klar = 0.75; { float gruen = smoothstep(-0.02, 0.10, (vFarbe.g - vFarbe.r) / max(max(vFarbe.r, vFarbe.g), 0.02)); s.durch = mix(vec3(1.10, 0.96, 0.80), vec3(1.02, 1.05, 0.48), gruen); } /* rosa und cremefarbene Kronen leuchten in ihrer Farbe durch, gruene gelbgruen */ s.rau = mix(0.80, 0.46, uNass); s.glanz = 0.35 + 0.4 * uNass; float ton = 0.75;
	if (vKarte.z < 200.0) {
		float stufe = kartenStufe(dx, dy); vec4 k = textureLod(uKarten, vec3(uv, vKarte.z), stufe); if (k.a < kartenSchwelle(vKarte.z, stufe)) discard; ton = k.b;
		vec3 r1 = cross(py, n), r2 = cross(n, px); vec3 T = r1 * dx.x + r2 * dy.x, W = r1 * dx.y + r2 * dy.y; float m = max(dot(T, T), dot(W, W)); vec2 e = (k.rg * 2.0 - 1.0) * 0.85; // Rahmen der Karte aus den Ableitungen
		float g = boe(vOrt.xy, uZeit) * uWind.z, id = AeHash(floor(uv * 8.0) + floor(vKarte.w * 255.0) * 3.0); e += sin(uZeit * vec2(7.3, 6.1) + id * 40.0) * (0.10 + 0.55 * g) * vFarbe.a; // jedes Blatt flirrt fuer sich
		if (m > 1e-14) n = normalize(n + (T * e.x + W * e.y) * inversesqrt(m) * 0.75); s.c *= mix(vec3(0.42, 0.50, 0.60), vec3(1.26, 1.20, 1.02), ton) * (0.92 + 0.16 * id); }
	else if (vKarte.z < 219.5) { // Blatt oder Bluetenblatt mit eigener Form: Mittelrippe, Seitenadern, gewoelbte Haelften, dunkler Grund. Helle Blueten bleiben unter dem Punkt, an dem der Lichthof anspringt
		float x = uv.x * 2.0 - 1.0, y = uv.y, hoch = max(s.c.r, max(s.c.g, s.c.b)), gruen = smoothstep(-0.02, 0.06, (vFarbe.g - max(vFarbe.r, vFarbe.b)) / max(hoch, 0.02)), da = smoothstep(26.0, 7.0, distance(vOrt, uAuge)) * smoothstep(0.30, 0.10, max(length(dx), length(dy))); s.c *= min(1.0, mix(0.40, 0.55, gruen) / max(hoch, 0.01));
		vec3 fl = normalize(cross(px, py)); if (dot(fl, V) < 0.0) fl = -fl; n = normalize(mix(n, fl * (dot(fl, n) < -0.2 ? -1.0 : 1.0), 0.42)); vec3 r1 = cross(py, n), r2 = cross(n, px), T = r1 * dx.x + r2 * dy.x; float tl = dot(T, T); if (tl > 1e-14) n = normalize(n + T * inversesqrt(tl) * (sin(x * 2.6) * 0.42 * da)); // die Haelften fallen von der Rippe ab
		float ader = abs(fract(y * 6.0 - abs(x) * 1.3) - 0.5) * 2.0, rippe = 1.0 - smoothstep(0.03, 0.14, abs(x)), seiten = smoothstep(0.72, 0.98, ader) * (1.0 - smoothstep(0.75, 1.0, abs(x))), strahl = AeNoise(vec2(x * 7.0 + 20.0, y * 1.6 + vKarte.w * 31.0)) * 0.6 + AeNoise(vec2(x * 19.0 + 40.0, y * 2.2)) * 0.4, fleck = AeNoise(uv * vec2(3.0, 5.0) + vKarte.w * 77.0);
		vec3 blatt = s.c * (0.80 + 0.34 * fleck) * (1.0 - 0.26 * seiten) * mix(vec3(1.0), vec3(1.30, 1.22, 1.10), rippe * 0.6) * mix(0.72, 1.06, smoothstep(0.0, 0.35, y)), bluete = s.c * mix(0.58, 1.12, smoothstep(0.20, 0.75, strahl * 0.6 + y * 0.45)) * mix(vec3(0.74, 0.66, 0.70), vec3(1.0), smoothstep(0.0, 0.55, y)) * (1.0 - 0.22 * smoothstep(0.80, 1.0, abs(x)) * (1.0 - y));
		s.c = mix(s.c * mix(0.85, 1.0, gruen), mix(bluete, blatt, gruen), da); ton = 0.86; s.klar = mix(0.34, 0.70, gruen); s.durch = mix(vec3(1.0), s.durch, gruen); }
	else if (distance(vOrt, uAuge) < 70.0) { // Ballen im Innern: aus der Naehe traegt auch er Blaetter und franst am Umriss aus, sonst steht unter der Krone ein schwarzer Klotz
		vec3 b = abs(normalize(vNorm)); bool oben = b.z > max(b.x, b.y), quer = b.x > b.y; vec2 w = oben ? vOrt.xy : quer ? vOrt.yz : vOrt.xz, wx = oben ? px.xy : quer ? px.yz : px.xz, wy = oben ? py.xy : quer ? py.yz : py.xz; float blatt = -1.0, da = 1.0 - smoothstep(35.0, 70.0, distance(vOrt, uAuge));
		for (int i = 0; i < 3; i++) { float f = float(i), g = 0.95 - 0.13 * f, a = 0.7 + 1.9 * f; mat2 D = mat2(cos(a), sin(a), -sin(a), cos(a)) * g; vec2 q = D * w + f * vec2(0.37, 0.61); float l = kartenStufe(D * wx, D * wy); vec4 k = textureLod(uKarten, vec3(fract(q), vKarte.z - 220.0), l); if (k.a >= kartenSchwelle(vKarte.z - 220.0, l)) { blatt = k.b * (1.0 - 0.22 * f); n = normalize(n + vec3(k.rg * 2.0 - 1.0, 0.0) * 0.45); break; } }
		if (blatt < 0.0 && raster(gl_FragCoord.xy) < da * 1.4) discard; /* von nah nur Blaetter, kein Klotz */ { float weg_ = distance(vOrt, uAuge), fetzen = AeNoise(w * 5.0 + 17.0), rand = abs(dot(normalize(vNorm), V)); if (fetzen * 0.9 + 0.05 < 1.0 - smoothstep(4.0, 13.0, weg_) || rand < (0.18 + 0.50 * fetzen) * da) discard; } /* ganz nah tragen die Karten allein, und am Umriss reisst der Ballen in Fetzen auf */ float hell = max(blatt, 0.0) * da; s.c *= 1.0 + 2.6 * hell; ton = mix(ton, 0.35 + 0.65 * max(blatt, 0.0), da); }
	s.n = n; s.ao = vAo * (0.45 + 0.55 * ton); s.klar *= 0.35 + 0.65 * vAo; vec3 sonne = schattenlicht(vOrt, normalize(vNorm)) * mix(0.42, 1.0, smoothstep(0.15, 0.75, vAo));
	fest(nebel(beleuchteMit(s, vOrt, V, sonne), vOrt), n, 16.0, MERK_OHNE_TUSCHE); }`;
export const laubSchatten = loch => `
#include <rauschen>
${loch ? '#include <werfer>' : ''}
${KARTE}${RASTER}
in vec3 vOrt; in vec4 vKarte; in float vBlende;
void main() { vec2 dx = dFdx(vKarte.xy), dy = dFdy(vKarte.xy); wechsel(vBlende); float stufe = kartenStufe(dx, dy); if (vKarte.z < 200.0 && textureLod(uKarten, vKarte.xyz, stufe).a < kartenSchwelle(vKarte.z, stufe)) discard; ${loch ? 'if (schattenLoch(LOCH_LAUB, vOrt)) discard;' : ''} }`;

export const rindeEcken = `${BAUMKOPF}
in vec3 aOrt; in vec4 aNorm, aFarbe; in vec2 aUv;
out vec3 vOrt; out vec3 vNorm; out vec4 vFarbe; out vec3 vRuhe; out vec2 vUv; out float vBlende;
void main() {
	float mass = iOrt.w; vec3 r = drehe(iDreh, aOrt) * mass, ort = iOrt.xyz + r + baumwind(r, iOrt.xyz, uHoehe * mass, iTon.w, 0.0, 0.0); vec3 c = aFarbe.rgb / 0.8; vOrt = ort; vNorm = drehe(iDreh, aNorm.xyz); vFarbe = vec4(c * c, aNorm.w); vRuhe = aOrt; vUv = aUv * mass; vBlende = iBlende;
#if defined(TEMPO) && defined(BEWEGT)
	weg(ort, iOrt.xyz + r + baumwind(r, iOrt.xyz, uHoehe * mass, iTon.w, 0.0, uDt));
#endif
	gl_Position = clip(ort); }`;
export const rindeFarbe = `
#include <licht>
#include <nebel>
${RASTER}
in vec3 vOrt; in vec3 vNorm; in vec4 vFarbe; in vec3 vRuhe; in vec2 vUv; in float vBlende;
// Borke: Riefen laufen den Stamm hinauf, verzweigen sich und sind quer in Platten gebrochen, jede Platte blaettert fuer sich. u.x laeuft den Stamm hinauf, u.y darum herum (m). Rueckgabe Hoehe 0..1, platte: Ton der Platte
float borke(vec2 u, out float platte) { float q = u.y * 8.5 + (AeNoise(vec2(u.x * 1.6, u.y * 3.0)) - 0.5) * 2.4 + (AeNoise(vec2(u.x * 6.0, u.y * 11.0) + 7.0) - 0.5) * 0.6, k = floor(q), f = q - k, y = u.x * 2.3 + AeHash(vec2(k, 5.0)) * 7.0 + (AeNoise(vec2(u.x * 5.0, k * 3.7)) - 0.5) * 0.9, m = floor(y), g = y - m;
	platte = AeHash(vec2(k * 7.0 + 3.0, m)) * 0.65 + AeNoise(u * vec2(1.3, 4.0) + 21.0) * 0.35; float rand = min(min(f, 1.0 - f), min(g, 1.0 - g) * 1.6 + 0.05) + (AeNoise(u * vec2(15.0, 36.0)) - 0.5) * 0.17; return smoothstep(0.0, 0.25, rand) * (0.70 + 0.30 * AeNoise(vec2(u.x * 9.0, u.y * 74.0) + platte * 9.0)); }
// Glatte helle Rinde (Birke, Buche, Himmelsbaum): Haut mit Querbaendern, feine Korkporen, dunkle Narben alter Aeste
float haut(vec2 u, out float narbe) { float band = AeNoise(vec2(u.x * 7.0, u.y * 1.3)) * 0.6 + AeNoise(vec2(u.x * 23.0, u.y * 2.5) + 3.0) * 0.4, pore = smoothstep(0.70, 0.80, AeNoise(vec2(u.x * 46.0, u.y * 7.0) + 11.0)) * smoothstep(0.40, 0.60, AeNoise(u * vec2(2.0, 3.0) + 31.0)); vec2 z = vec2(u.x * 1.5, u.y * 2.6); float n = AeNoise(z + 51.0) * 0.72 + AeNoise(z * 5.0) * 0.28; narbe = max(pore * 0.75, smoothstep(0.735, 0.79, n)); return clamp(0.62 + 0.5 * (band - 0.5) - 0.5 * narbe, 0.0, 1.0); }
// Auf verkohlter Rinde (fast schwarz und ohne Farbe) waechst kein Moos; dunkelbraune, graue und weisse Rinde behaelt es. Grenzen an den Flora-Daten geprueft, siehe Tests/asche_tests.cpp
float bewuchs(vec3 c) { float hell = dot(c, vec3(0.25, 0.60, 0.15)), hoch = max(c.r, max(c.g, c.b)), satt = (hoch - min(c.r, min(c.g, c.b))) / max(hoch, 0.001); return max(smoothstep(0.19, 0.24, satt), smoothstep(0.045, 0.060, hell)); }
void main() {
	wechsel(vBlende); if (vOrt.z > uSchneise.z + 1.6) schneise(vOrt); vec3 n = normalize(vNorm), V = normalize(uAuge - vOrt), wuchsN = n; float weit = distance(vOrt, uAuge), nah = smoothstep(34.0, 9.0, weit), platte, narbe = 0.0, h = borke(vUv, platte), leben = bewuchs(vFarbe.rgb);
	vec3 roh = vFarbe.rgb; float hell = dot(roh, vec3(0.30, 0.55, 0.15)), satt = (max(roh.r, max(roh.g, roh.b)) - min(roh.r, min(roh.g, roh.b))) / max(max(roh.r, max(roh.g, roh.b)), 0.001), glatt = smoothstep(0.24, 0.36, hell) * smoothstep(0.46, 0.30, satt), fuss = smoothstep(1.1, 0.0, vRuhe.z + (AeNoise(vUv * vec2(1.5, 5.0) + 61.0) - 0.5) * 0.9); // am Fuss reisst auch glatte Rinde auf
	if (glatt > 0.01) { float g = haut(vUv, narbe), ga = glatt * (1.0 - 0.75 * fuss); h = mix(h, g, ga); platte = mix(platte, 0.42, ga); narbe *= ga; }
	Surf s = surf(); s.c = roh * mix(1.0, mix(0.26, 1.18, h) * (0.76 + 0.48 * platte), mix(0.55, 1.0, nah)); s.c = mix(s.c, s.c * vec3(1.24, 0.93, 0.78), smoothstep(0.55, 0.85, platte) * 0.55 * (1.0 - glatt)); s.c *= mix(vec3(1.0), vec3(0.20, 0.18, 0.18), narbe);
	float r3 = AeNoise3(vOrt * 2.3), f3 = nah > 0.0 ? AeNoise3(vRuhe * 21.0) : 0.5; if (nah > 0.0) { // Krustenflechten: scharf begrenzte Flecken, graugruen, selten ockergelb
		float flechte = smoothstep(0.60, 0.65, AeNoise3(vRuhe * 4.3 + 17.0) * 0.72 + f3 * 0.28) * nah * leben, ocker = smoothstep(0.56, 0.62, AeNoise3(vRuhe * 1.7 + 5.0)); s.c = mix(s.c, mix(vec3(0.30, 0.34, 0.25), vec3(0.42, 0.29, 0.07), ocker) * (0.66 + 0.6 * f3), flechte * 0.62); }
	float moos = max(smoothstep(0.35, 0.80, n.x * -0.5 + 0.5 + (r3 - 0.5) * 0.7) * smoothstep(2.6, 0.2, vRuhe.z), smoothstep(0.42, 0.80, n.z + (r3 - 0.5) * 0.5) * smoothstep(7.0, 2.0, vRuhe.z)) * leben; s.c = mix(s.c, mix(vec3(0.090, 0.125, 0.036), vec3(0.235, 0.300, 0.085), saturate(f3 * 0.8 + r3 * 0.35)), moos * 0.74); h = mix(h, 0.55 + 0.45 * f3, moos * 0.7); // Moos am Fuss, auf der Wetterseite und oben auf Wurzeln und Aesten
	float erde = smoothstep(0.20, -0.03, vRuhe.z + (r3 - 0.5) * 0.22); s.c = mix(s.c, vec3(0.060, 0.046, 0.030) * (0.7 + 0.7 * f3), erde * 0.72); // der Boden zieht am Stamm hoch: keine gerade Kante
	vec3 px = dFdx(vOrt), py = dFdy(vOrt); float hh = h * mix(0.020, 0.005, glatt * (1.0 - moos)) * nah, hx = dFdx(hh), hy = dFdy(hh); vec3 r1 = cross(py, n), r2 = cross(n, px); float det = dot(px, r1); vec3 g = sign(det) * (hx * r1 + hy * r2); g *= min(1.0, 1.1 * abs(det) / max(length(g), 1e-9)); vec3 b = abs(det) * n - g; if (dot(b, b) > 1e-20) n = normalize(b);
	s.n = n; s.ao = vFarbe.a * mix(0.50 + 0.50 * h, 1.0, 1.0 - nah) * (1.0 - 0.25 * erde); s.rau = mix(0.92, 0.55, uNass * 0.8); s.glanz = 0.25 + 0.5 * uNass; s.c *= 1.0 - 0.35 * uNass; fest(nebel(beleuchte(s, vOrt, V), vOrt), n, 18.0, MERK_OHNE_TUSCHE * int(weit > 26.0)); }`;
export const rindeSchatten = `
#include <rauschen>
${RASTER}
in float vBlende;
void main() { wechsel(vBlende); }`;
