// Teil «lampen»: laedt die Lichtlisten des Kerns (Aether/LightRig.h) in drei Texturen und zeichnet die Lichthoefe. Gerechnet wird im Bild in glsl/lampen.glsl.
// Ohne Listen des Kerns (Probeseite, alte Vorschaudateien) reihen sich die naechsten Lampen in eine einzige Zelle, das Streulicht bleibt dann beim festen Wert.
const LAMPEN = 512, ZEILEN = 640, WORTE = 256, ZELLEN = 6912, HOEHE = 156; // 27 Zeilen Zellen, dahinter bis 65535 Eintraege, zwei je Wort
export default function lampen(B, einfach = false) {
	const { THREE, gl, renderer, u } = B, naechst = t => { t.minFilter = t.magFilter = THREE.NearestFilter; t.generateMipmaps = false; t.needsUpdate = true; return t; };
	const tex = naechst(new THREE.DataTexture(new Float32Array(8 * ZEILEN * 4), 8, ZEILEN, THREE.RGBAFormat, THREE.FloatType)), raster = naechst(new THREE.DataTexture(new Uint32Array(WORTE * HOEHE), WORTE, HOEHE, THREE.RedIntegerFormat, THREE.UnsignedIntType)), streu = new THREE.Data3DTexture(new Uint32Array(16 * 16 * 54), 16, 16, 54);
	streu.format = THREE.RGBFormat; streu.type = THREE.UnsignedInt5999Type; streu.internalFormat = 'RGB9_E5'; streu.minFilter = streu.magFilter = THREE.LinearFilter; streu.wrapS = streu.wrapT = THREE.RepeatWrapping; streu.unpackAlignment = 4; streu.needsUpdate = true;
	const kopf = new Float32Array(64); Object.assign(u, { uLampen: { value: tex }, uLampenRaster: { value: raster }, uStreu: { value: streu }, uLampenKopf: { value: kopf } }); let bereit = false, zahl = 0, streuNr = -1, hof = null, hofNetz = null, hofSzene = null, hofAn = false;
	const griff = t => renderer.properties.get(t).__webglTexture, vorbereiten = () => { for (const t of [tex, raster, streu]) renderer.initTexture(t); bereit = true; };
	// Nur die belegten Zeilen hochladen, unmittelbar aus dem Speicher des Kerns
	function zeilen(t, breite, ab, worte, format, art, daten) { const S = renderer.state; S.bindTexture(gl.TEXTURE_2D, griff(t)); S.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); S.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false); S.pixelStorei(gl.UNPACK_ALIGNMENT, 4); const je = format === gl.RGBA ? 4 : 1, n = Math.floor(worte / breite), rest = worte - n * breite; if (n) gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, ab, breite, n, format, art, daten, 0); if (rest) gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, ab + n, rest, 1, format, art, daten, n * breite * je); }
	const worte = (l, F) => { const n = l.u8.byteLength + 3 >> 2, ab = l.u8.byteOffset; if (!(ab & 3) && ab + n * 4 <= l.u8.buffer.byteLength) return new F(l.u8.buffer, ab, n); const c = new Uint8Array(n * 4); c.set(l.u8); return new F(c.buffer); };

	// --- Ersatz ohne Kern: die 24 naechsten Lampen, jede Zelle liest dieselbe Liste
	const eZeilen = new Float32Array(24 * 32), eRaster = new Uint32Array(ZELLEN + 12), alle = [];
	function ersatz(F) {
		const e = F.kopf.eye, n = F.kopf.night[0], auf = u.uWelt.value.w; alle.length = 0; const nimm = (x, y, z, r, g, b, R, k, art) => { if (art === 1 && n <= .25 && !B.quelle.lampenAn) return; k *= 2.6 * (z < 326 || z > 374 || Math.hypot(x - 372, y - 98) > 24 ? 1 : .1 + .9 * Math.min(1, Math.max(0, auf - 2))) * (art ? Math.max(.42, n) : 1); alle.push([Math.hypot(x - e[0], y - e[1], z - e[2]), x, y, z, R, r * k, g * k, b * k, art]); };
		for (const l of B.quelle.lampenFest ?? []) nimm(...l); for (const l of B.quelle.lampenJetzt ?? []) nimm(...l); const L = F.liste('lamp'); for (let i = 0; i < L.n; i++) { const o = i * L.stride >> 2, f = L.f32; nimm(f[o], f[o + 1], f[o + 2], f[o + 4], f[o + 5], f[o + 6], f[o + 3], f[o + 7], f[o + 9]); }
		alle.sort((a, b) => a[0] - b[0]); const z = Math.min(24, alle.length); eZeilen.fill(0); for (let i = 0; i < z; i++) { const [, x, y, zz, R, r, g, b, art] = alle[i], o = i * 32, kegel = art && r > b * 1.6 && R < 12; eZeilen.set([x, y, zz, R, r, g, b, kegel ? 1 : 0, 0, 0, -1, -.28, 0, 0, 0, .52], o); eZeilen.set([kegel ? .34 : 0, kegel ? .07 : Math.min(.6, .05 * R), kegel ? 1 : .55, 7], o + 28); }
		for (let i = 0; i < ZELLEN; i += 2) { eRaster[i] = z << 16; eRaster[i + 1] = 0; } for (let i = 0; i < 24; i += 2) eRaster[ZELLEN + (i >> 1)] = (i | 127 << 9) | (i + 1 | 127 << 9) << 16; zeilen(tex, 8, 0, z * 8, gl.RGBA, gl.FLOAT, eZeilen); zeilen(raster, WORTE, 0, ZELLEN + 12, gl.RED_INTEGER, gl.UNSIGNED_INT, eRaster);
		kopf.fill(0); kopf.set([...e, z], 0); const v = u.uVorn.value, x = u.uStrahlX.value, y = u.uStrahlY.value, a = 1 / x.lengthSq(), b = 1 / y.lengthSq(); kopf.set([v.x, v.y, v.z, 0, x.x * a, x.y * a, x.z * a, 1.5, y.x * b, y.y * b, y.z * b, 23 / Math.log(800 / 1.5)], 4); kopf[24] = .018 + .06 * F.kopf.rain[0] + .10 * F.kopf.mist[0] + .022 * F.kopf.abyss[0] + .1 * F.kopf.veil[0]; kopf[25] = n; zahl = z;
	}

	return {
		name: 'lampen',
		async laden() {
			hof = B.stoff({ name: 'lichthof', mischung: 'zusatz', seite: 'beide', tiefe: 'lesen', ecken: `
uniform highp sampler2D uLampen; uniform highp vec4 uLampenKopf[16];
in vec2 position; flat out vec4 vP, vC; flat out int vNr; out vec3 vStrahl;
void main() { // Karte vor der Kugel um die Lampe; steht das Auge darin, fuellt sie das Bild
 vNr = gl_InstanceID; vP = texelFetch(uLampen, ivec2(0, vNr), 0); vC = texelFetch(uLampen, ivec2(1, vNr), 0); float hell = max(vC.r, max(vC.g, vC.b)) * texelFetch(uLampen, ivec2(7, vNr), 0).z; vec3 d = vP.xyz - uAuge; float D = length(d), R = min(vP.w, 5.0 + 0.25 * vP.w) * 0.8; vP.w = R; vC.rgb *= mix(0.25, 1.0, smoothstep(0.3 * R, 1.9 * R, D)); // wer im Schein steht, soll noch sehen
 if (hell * uLampenKopf[6].x < 0.002 || dot(d, uVorn) < -R || D > 240.0) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); vStrahl = vec3(1.0, 0.0, 0.0); return; }
 if (D < R * 1.15 + 0.2) { vStrahl = strahl(position * 0.5 + 0.5); gl_Position = vec4(position, -1.0, 1.0); return; }
 vec3 w = d / D, x = normalize(cross(w, vec3(0.0, 0.0, 1.0)) + vec3(1e-5, 0.0, 0.0)), y = cross(x, w); float vorn = D - R, breit = R / sqrt(D * D - R * R) * vorn; vec3 o = uAuge + w * vorn + (x * position.x + y * position.y) * breit; vStrahl = o - uAuge; gl_Position = clip(o); }`, farbe: `
#include <rauschen>
#include <tiefe>
#include <licht>
flat in vec4 vP, vC; flat in int vNr; in vec3 vStrahl;
void main() {
 vec3 w = normalize(vStrahl), d = vP.xyz - uAuge; float t = dot(d, w), h2 = dot(d, d) - t * t, R2 = vP.w * vP.w; if (h2 >= R2) discard; float s = sqrt(R2 - h2), a = max(0.0, t - s), b = min(t + s, szeneHier() / max(dot(w, uVorn), 0.05)); if (b <= a) discard;
 int art = int(vC.w + 0.5); vec4 K = LT(vNr, 7), A = LT(vNr, 2), Q = LT(vNr, 3); float h = sqrt(h2 + K.y * K.y + 0.004), I = (atan((b - t) / h) - atan((a - t) / h)) / h, rand = 1.0 - h2 / R2; I *= rand * rand; vec3 q = uAuge + w * clamp(t, a, b) - vP.xyz; // naechster Punkt des sichtbaren Stuecks
 if (art >= 4) { I *= 1.0 - smoothstep(0.0, 0.25, jenseits(q, LT(vNr, 4), LT(vNr, 5), LT(vNr, 6), Q.xyz)); art -= 4; if (art == 2) Q.xyz = himmelsort(vP.xyz, A.xyz); }
 if (art == 1) { float l = length(q); I *= mix(0.7, mix(K.x, 1.0, smoothstep(A.w, Q.w, dot(q, A.xyz) / max(l, 0.01))), smoothstep(0.05, 0.6, l)); }
 else if (art == 2) { // Lichtbahn aus dem Fenster: Strecke im Lichtkegel hinter der Scheibe, ausgerechnet; drei Weiten fuer den weichen Rand
  I *= 0.35 * smoothstep(-0.1, 0.3, dot(q, A.xyz)); vec3 X = vec3(-A.y, A.x, 0.0), s0 = uAuge - Q.xyz, p = vP.xyz - Q.xyz; float hin = dot(p, A.xyz), g0 = dot(s0, A.xyz), g1 = dot(w, A.xyz), z = raster(gl_FragCoord.xy + 7.0 * float(vNr)), f = 0.0;
  vec4 u = vec4(dot(s0, X) * hin - dot(p, X) * g0, dot(w, X) * hin - dot(p, X) * g1, s0.z * hin - p.z * g0, w.z * hin - p.z * g1); // Ort auf der Scheibe mal Abstand, linear entlang des Blicks
  for (int i = 0; i < 3; i++) { float k = mix(0.72, 1.30, (float(i) + z) / 3.0); vec2 e = vec2(a, b), m = vec2(A.w, Q.w) * k; vec4 c0 = vec4(m.x * g0 - u.x, m.x * g0 + u.x, m.y * g0 - u.z, m.y * g0 + u.z), c1 = vec4(m.x * g1 - u.y, m.x * g1 + u.y, m.y * g1 - u.w, m.y * g1 + u.w);
   for (int j = 0; j < 5; j++) { float n0 = j < 4 ? c0[j] : g0 - hin, n1 = j < 4 ? c1[j] : g1, x = -n0 / (abs(n1) < 1e-6 ? 1e-6 : n1); if (n1 > 0.0) e.x = max(e.x, x); else e.y = min(e.y, x); }
   if (e.y > e.x) { float mitte = clamp(t, e.x, e.y), r2 = (h2 + (mitte - t) * (mitte - t)) / R2; f += (atan((e.y - t) / (h + 0.7)) - atan((e.x - t) / (h + 0.7))) / (h + 0.7) * (1.0 - r2) * (1.0 - r2); } }
  I += f * 0.75; }
 o = vec4(vC.rgb * (I * LK[6].x * K.z * exp(-length(d) * 0.006)), 0.0); }` });
			const g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, -1, 1, -1, 1, 1, -1, -1, 1, 1, -1, 1]), 2)); g.instanceCount = 0; hofNetz = B.netze.netz(g, hof); hofSzene = B.netze.szene(hofNetz); await B.uebersetze([hof]);
		},
		bild(F) {
			if (!bereit) vorbereiten(); const L = F.liste('light'); if (!L.n || einfach) { ersatz(F); hofAn = zahl > 0 && !einfach; return; }
			kopf.set(L.f32.subarray(0, 64)); const l = F.liste('lamprow'), r = F.liste('roomrow'), c = F.liste('cell'), i = F.liste('cellitem'), a = F.liste('ambient'); zahl = Math.min(LAMPEN, l.n);
			if (l.n) zeilen(tex, 8, 0, l.n * 8, gl.RGBA, gl.FLOAT, l.f32); if (r.n) zeilen(tex, 8, LAMPEN, r.n * 16, gl.RGBA, gl.FLOAT, r.f32); zeilen(raster, WORTE, 0, c.n, gl.RED_INTEGER, gl.UNSIGNED_INT, c.u32); if (i.n) zeilen(raster, WORTE, ZELLEN / WORTE, i.n + 1 >> 1, gl.RED_INTEGER, gl.UNSIGNED_INT, worte(i, Uint32Array));
			if (a.n) { const S = renderer.state; S.bindTexture(gl.TEXTURE_3D, griff(streu)); S.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); S.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false); S.pixelStorei(gl.UNPACK_ALIGNMENT, 4); gl.texSubImage3D(gl.TEXTURE_3D, 0, 0, 0, 0, 16, 16, 54, gl.RGB, gl.UNSIGNED_INT_5_9_9_9_REV, a.u32, 0); }
			hofAn = zahl > 0 && kopf[24] > .001;
		},
		effekte(P) { if (!hofAn) return; hofNetz.geometry.instanceCount = zahl; B.zeichne(hofSzene, P.kamera); },
		frei() { tex.dispose(); raster.dispose(); streu.dispose(); },
	};
}
