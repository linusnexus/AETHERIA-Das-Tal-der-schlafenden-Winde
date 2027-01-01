// Malt Baeche, Seen, Meer, den Schwarzen See und die Verwandten. Undurchsichtig: der Grund ist schon hineingebrochen.
#include <wasser>
in vec3 vOrt; in vec3 vNorm; in vec2 vUV; in vec4 vFarbe;

// Meereswellen, dieselbe Rechnung in der Ecke: Hoehe in z, Neigung in xy
vec3 wMeer(vec2 p, float t, float k) {
	vec3 o = vec3(0.); vec2 z = normalize(uMeer.zw + vec2(1e-4)); const vec4 A = vec4(.16, .11, .070, .045), W = vec4(27., 17., 9.7, 5.6), D = vec4(0., .55, -.70, 1.15);
	for (int i = 0; i < 4; i++) { float c = cos(D[i]), s = sin(D[i]), w = 6.2831853 / W[i]; vec2 d = vec2(z.x * c - z.y * s, z.x * s + z.y * c); float f = dot(d, p) * w - t * sqrt(9.81 * w) * .82, h = sin(f), b = .5 + .5 * h; o.z += A[i] * (b * b * 2. - .8); o.xy += d * (A[i] * w * 2. * b * cos(f)); }
	return o * k;
}
float wLinie(vec2 ql, float l, float steil) { // ein Pinselzug, wo das Muster die Mitte kreuzt
	l = clamp(l, 1.6, 7.); float lin = textureLod(uMuster, ql * .30, l).r * .74 + textureLod(uMuster, ql * .74 + .3, l).g * .26, lb = .013 + .022 * steil, lw = fwidth(lin) * 1.2;
	return hstufe(lb + lw, max(lb * .3 - lw, 0.), abs(lin - .5)) * clamp(lb / max(lw, 1e-4), 0., 1.) * hstufe(.48, .66, textureLod(uMuster, ql * .09 + .2, 1.).r + steil * .35);
}
float wSchaumbild(vec2 p, float t, float menge, float l) { // Blasennetz, reisst mit sinkender Menge auf
	float a = textureLod(uMuster, p * .34 + vec2(t * .012, -t * .009), max(l - 1.56, 0.)).b, b = textureLod(uMuster, p * .93 - vec2(t * .015, t * .011) + .3, max(l - .1, 0.)).b, c = textureLod(uMuster, p * .12, max(l - 3., 0.)).r; return hstufe(1.02 - menge, 1.30 - menge, (1. - a) * .55 + (1. - b) * .30 + c * .34);
}

vec3 wGlut(vec2 p, float t, vec3 V, out float leucht) { // Lava: dunkle Schollen treiben auf dem Fluss, in den Fugen und Rissen gluehts
	vec2 q = vec2(vUV.x - t, vUV.y); vec4 g = textureLod(uMuster, q * vec2(.030, .055), 0.); vec2 w = q + (g.rg - .5) * 2.6; vec4 a = textureLod(uMuster, w * vec2(.075, .11), 0.), b = textureLod(uMuster, w * vec2(.21, .27) + .4, 0.), f = textureLod(uMuster, w * vec2(.60, .74), 0.);
	float platte = a.b * .62 + b.b * .38, heiss = hstufe(.62, .26, platte + (g.r - .5) * .55 - vFarbe.r * .22), riss = hstufe(.055, .0, abs(b.g - .5)) * hstufe(.35, .6, a.r) * .55, rand = hstufe(.75, .98, vFarbe.g);
	heiss = clamp(heiss + riss, 0., 1.) * (1. - .6 * rand); float puls = .82 + .18 * sin(t * .7 + g.g * 12.); vec3 kruste = mix(vec3(.030, .024, .024), vec3(.105, .080, .070), f.a * f.r * 1.6) * (.35 + 1.1 * max(dot(normalize(vec3(-(f.r - .5) * 1.4, -(f.g - .5) * 1.4, 1.)), uLicht), 0.));
	vec3 gl = mix(vec3(.55, .045, .010), vec3(3.6, .78, .085), hstufe(.12, .62, heiss)); gl = mix(gl, vec3(7.5, 3.4, .80), hstufe(.66, 1., heiss)); leucht = heiss; return kruste * (uSonneC * .5 + umgebung(1.)) * (1. - heiss) + gl * heiss * heiss * puls + vec3(.32, .05, .01) * hstufe(.75, .3, platte) * .5;
}
vec3 wEis(vec2 p, vec3 V, float fern, vec3 grund, float dick, float sonne) { // Eis: Tiefe mit Blasen, Risse in drei Groessen, Schnee in Wehen
	vec2 v = V.xy / max(V.z, .25); vec4 a = textureLod(uMuster, p * .016, 0.), b = textureLod(uMuster, p * .061 + a.rg * .05, 0.), tiefer = textureLod(uMuster, (p - v * .35) * .23, 0.), blasen = textureLod(uMuster, (p - v * .55) * .9, 0.);
	float r1 = hstufe(.012, .0, abs(b.g - .5)), r2 = hstufe(.020, .002, abs(textureLod(uMuster, p * .17 + b.rg * .10, 0.).r - .5)) * .55, schatten2 = hstufe(.045, .0, abs(textureLod(uMuster, (p - v * .12) * .061 + a.rg * .05, 0.).g - .5)) * .45;
	vec3 licht = uSonneC * sonne * .62 + umgebung(1.), c = mix(vec3(.10, .30, .38), vec3(.030, .115, .185), hstufe(.35, .7, tiefer.r)) * licht; c = mix(grund * vec3(.55, .82, .90) + c * .35, c, clamp(dick * 1.3, .35, 1.)); c += vec3(.30, .42, .46) * licht * hstufe(.60, .80, blasen.b) * hstufe(.45, .65, tiefer.g) * .28;
	c = mix(c, vec3(.62, .78, .84) * licht, clamp(r1 + r2 + schatten2, 0., 1.) * .62); float schnee = hstufe(.50, .66, a.r * .7 + b.r * .3 + (textureLod(uMuster, p * .4, 0.).a - .5) * .10); vec3 nS = normalize(vec3((b.rg - .5) * -.5, 1.)); vec3 s = vec3(.86, .91, .97) * (uSonneC * sonne * max(dot(nS, uLicht), 0.) + umgebung(1.));
	vec3 R = reflect(-V, normalize(vec3((tiefer.rg - .5) * .05, 1.))); vec4 sp = wSpiegel(vOrt, R, 1.); float F = .035 + .8 * pow(1. - max(V.z, 0.), 4.); c = mix(c, mix(himmelWeich(R, .18), sp.rgb, sp.a * .8), F); c = mix(c, s, schnee); float gz = step(.985, textureLod(uMuster, p * 3.1, 0.).r + .33 * step(.3, sonne)) * schnee; return c + uSonneC * sonne * (gz * .6 + pow(max(dot(R, uLicht), 0.), 180.) * 3. * (1. - schnee));
}
vec3 wSalz(vec2 p, vec3 V, float sonne) { // Salzpfanne: Vielecke mit Wulst, dazwischen ein Hauch Wasser, der den Himmel traegt
	vec4 a = textureLod(uMuster, p * .045, 0.), b = textureLod(uMuster, p * .19 + a.rg * .04, 0.); float wulst = hstufe(.42, .14, a.b * .7 + b.b * .3), nass = hstufe(.50, .62, textureLod(uMuster, p * .010, 0.).r); vec3 n = normalize(vec3((b.rg - .5) * .5 * (1. - nass), 1.)), licht = uSonneC * sonne * max(dot(n, uLicht), 0.) + umgebung(1.);
	vec3 c = mix(vec3(.80, .77, .72), vec3(.96, .95, .92), wulst) * (.86 + .2 * b.a) * licht; vec3 R = reflect(-V, normalize(vec3((b.rg - .5) * .02, 1.))); vec4 sp = wSpiegel(vOrt, R, 1.); return mix(c, mix(himmelWeich(R, .05), sp.rgb, sp.a), nass * (1. - wulst * .7) * (.30 + .60 * pow(1. - max(V.z, 0.), 3.)));
}

void main() {
	vec3 V = uAuge - vOrt; float fern = length(V); V /= fern; vec2 p = vOrt.xy, uv = gl_FragCoord.xy * uGroesse.zw; float t = uZeit, art = vFarbe.b; bool unten = V.z < 0.; float sonne = schattenlicht(vOrt, vec3(0., 0., 1.)).g;
	if (art > 1.12 && art < 1.32) { float l; vec3 c = wGlut(p, t, V, l); o = vec4(nebel(c, vOrt), 1.); return; }
	bool meer = abs(vOrt.z - uMeer.x) < .9 && uMeer.x > -1e8 && art < 1.12, schwarz = vOrt.z < -40., oben = vOrt.z > 200.; float steil = clamp(vFarbe.r, 0., 1.), rand = clamp(vFarbe.g, 0., 1.);
	// Richtung und Tempo des Wassers aus der Laufzeit
	vec2 px = dFdx(p), py = dFdy(p); float det = px.x * py.y - px.y * py.x; vec2 du = vec2(dFdx(vUV.x), dFdy(vUV.x)); vec2 zug = abs(det) > 1e-12 ? vec2(du.x * py.y - du.y * px.y, du.y * px.x - du.x * py.x) / det : vec2(0.); float lang = length(zug), tempo = lang > 1e-4 ? clamp(1. / lang, 0., 6.) : 0.; zug = lang > 1e-4 ? zug / lang : normalize(uWind.xy);
	float fuss = wStufe(p), fussq = wStufe(vec2(vUV.x, vUV.y)), bach = hstufe(.12, .55, tempo); meer = meer && bach < .5; vec2 q = vec2(vUV.x - t, vUV.y), quer = vec2(-zug.y, zug.x);
	vec2 s = vec2(0.); float boe = hstufe(.34, .72, textureLod(uMuster, p * .0065 - uWind.xy * t * .0045, 0.).r); vec3 gross = vec3(0.);
	if (bach < .99) { float ruhe = meer ? .30 : schwarz ? .06 : .018 + .150 * boe * boe * uWind.z; s += wNeigung(p, normalize(uWind.xy), t, ruhe * (1. - .75 * rand * float(!meer)), fuss) * (1. - bach); }
	if (bach > .01) { // Stroemung: lange weiche Zungen, im Gefaelle kurz und steil
		float l = clamp(fussq - 1.9, 1.7, 7.), e = .10; vec2 k1 = vec2(.115, .21), k2 = vec2(.36, .55), a = q * k1, b = q * k2 + .4 + t * .012; float h0 = WH(a, b); vec2 g = vec2(WH(a + vec2(e * k1.x, 0.), b + vec2(e * k2.x, 0.)) - h0, WH(a + vec2(0., e * k1.y), b + vec2(0., e * k2.y)) - h0) / e;
		s += (zug * g.x / max(tempo, .6) + quer * g.y) * (.17 + .75 * steil) * bach;
	}
	if (meer) { gross = wMeer(p, t, uMeer.y * hstufe(1., .55, rand)); s += gross.xy; }
	s += wRegen(p, t, uRegen, fern) * (oben || schwarz ? 0. : 1.); vec2 ringe = wRinge(vOrt); s += ringe; s *= mix(1., .35, hstufe(60., 700., fern)); vec3 n = normalize(vec3(-s, 1.)); float glatt = clamp(max(fuss - 3.6, 0.) * .045, 0., .22), rau = clamp(.03 + length(s) * .12 + glatt + uRegen * .10, 0., .6);
	vec3 licht = umgebung(1.) + uSonneC * (.30 * sonne), farbe = schwarz ? vec3(.004, .010, .022) : oben ? vec3(.050, .235, .300) : meer ? vec3(.018, .150, .175) : mix(vec3(.030, .150, .135), vec3(.020, .115, .140), bach); farbe *= mix(1., .55, uWolken);
	if (unten) { // von unten: im Fenster ueber dem Kopf der Himmel, daneben spiegelt sich die Tiefe
		vec3 N = -n; float c0 = dot(V, N); vec3 r = refract(-V, N, 1.333); float durch = r == vec3(0.) ? 0. : 1. - pow(1. - clamp(dot(r, -N), 0., 1.), 4.); vec3 c = mix(uNWasser.rgb * licht * 1.2, himmelWeich(r == vec3(0.) ? vec3(0., 0., 1.) : normalize(r), .1) * vec3(.62, .95, 1.), durch); c += uSonneC * sonne * pow(max(dot(normalize(r + vec3(1e-4)), uLicht), 0.), 60.) * durch * 2.; o = vec4(nebel(c, vOrt), 1.); return;
	}
	float dick, tief; vec3 grund = wGrund(uv, vOrt, n, 1., dick, tief, farbe * licht * (1. + gross.z * .9)); if (schwarz) grund *= .55;
	if (art >= 1.32 && art < 1.48) { o = vec4(nebel(wEis(p, V, fern, grund, dick, sonne), vOrt), 1.); return; } if (art >= 1.48) { o = vec4(nebel(wSalz(p, V, sonne), vOrt), 1.); return; }
	if (meer) grund += vec3(.030, .240, .200) * licht * clamp(gross.z * 2.2 - .1, 0., 1.) * pow(clamp(dot(-V, uLicht) * .5 + .5, 0., 1.), 2.);   // Licht im Kamm
	float nv = clamp(dot(n, V), .02, 1.), F = .025 + .93 * pow(1. - nv, 4.2) * (1. - rau * .55); vec3 R = reflect(-V, n); R.z = abs(R.z) + .004; R = normalize(R); vec3 Rs = reflect(-V, normalize(vec3(-s * .55, 1.))); Rs.z = abs(Rs.z) + .004; vec4 sp = wSpiegel(vOrt, normalize(Rs), 1. + glatt * 12.); vec3 hi = himmelWeich(R, rau), c = mix(grund, mix(hi, sp.rgb, sp.a), F);
	// Sonnenglanz: breite Bahn aus einzelnen Tupfern
	vec3 H = normalize(uLicht + V); float nh = max(dot(n, H), 0.), eng = mix(420., 60., clamp(rau * 2.2, 0., 1.)), tupf = textureLod(uMuster, p * .62 + vec2(t * .021, -t * .017), clamp(fern * .02, 0., 3.)).r; c += uSonneC * sonne * pow(nh, eng) * (eng * .012 + .4) * mix(1., 2.6 * hstufe(.50, .62, tupf), hstufe(40., 8., fern)) * (1. - uWolken);
	// Gemalte Wellenlinien, wie sie der Bach schon immer trug
	float zeich = (mix(wLinie(p * vec2(.42, .60) + t * .06, fuss - 2., steil), wLinie(q * vec2(.55, 1.0), fussq - 1., steil), bach)) * min(vFarbe.a, 1.) * hstufe(60., 14., fern), lin = textureLod(uMuster, p * vec2(.126, .18) + t * .018, 1.6).r;   // zwei Zuege mischen, nie die Lagen selbst: sonst zerfaellt der Strich in Punkte
	if (schwarz) { float gw = hstufe(.030, .004, abs(lin - .5)) * hstufe(.44, .66, textureLod(uMuster, p * .035 + t * .004, 0.).r); c += vec3(.045, .58, .68) * (gw * (.5 + .5 * sin(t * .5 + lin * 40.)) + clamp(length(ringe) * 3.2, 0., 1.8)); zeich *= .2; }
	// Schaum: Ufersaum aus der Tiefe, Gischt im Gefaelle, Brandung am Meer
	float saum = tief + (textureLod(uMuster, p * .16 + t * .010, 0.).r - .5) * .34 + .03 * sin(t * .9 + p.x * .7 + p.y * .5), leib = uRingK.w < .5 ? 1. : mix(.12, 1., hstufe(1.3, 2.1, length(p - uRingK.xy))), menge = hstufe(.15, .01, saum) * .55 * leib * float(!schwarz);   // leib: die eigenen Beine knapp unter der Oberflaeche sind kein Ufer, sonst stehen sie weiss im Schaum
	 float gischt = steil * steil * .9 + hstufe(.55, 1., steil) * .5;
	if (bach > .01) { float streif = textureLod(uMuster, q * vec2(.085, .30), max(fussq - 1.7, 0.)).a * .62 + textureLod(uMuster, q * vec2(.26, .75) + .2, max(fussq - .4, 0.)).a * .38; menge = max(menge, hstufe(.74 - gischt * .55, .92 - gischt * .42, streif + rand * steil * .12) * (1. - hstufe(.72, .96, rand) * (1. - steil)) * bach * (.55 + .45 * gischt)); }
	if (meer) { float f = tief * 1.15 + t * .30 + textureLod(uMuster, p * .011, 0.).r * 2.4, w = fract(f), front = hstufe(.0, .10, w) * hstufe(.62, .14, w); menge = max(menge, front * hstufe(1.9, .15, tief) * 1.02 * leib); menge = max(menge, hstufe(.17, .30, gross.z) * .52 * hstufe(.45, .7, textureLod(uMuster, p * .021, 0.).g)); menge = max(menge, hstufe(.55, .0, tief) * .55 * leib); }
	menge = clamp(menge + clamp(length(ringe) * 1.3 - .25, 0., .45) * mix(.45, 1., leib), 0., 1.05); float schaum = menge > .01 ? wSchaumbild(bach > .5 ? vec2(q.x * .8, q.y) : p, t, menge, bach > .5 ? fussq : fuss) * hstufe(0., .12, menge) : 0.;
	vec3 weiss = vec3(.88, .95, .97) * (umgebung(1.) * 1.02 + uSonneC * sonne * .62); c = mix(c, weiss, clamp(schaum + zeich * .34, 0., 1.) * .94);
	float a = hstufe(0., .055, tief + menge * .02) * clamp(.35 + vFarbe.b, 0., 1.); o = vec4(nebel(c, vOrt) * a, a);
}
