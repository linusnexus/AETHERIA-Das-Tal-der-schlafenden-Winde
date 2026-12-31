// Zeichnet die Oberflaeche des Kerns (Aether/Ui.h): Dreiecke und Textzeilen in Bildpunkten, in der Reihenfolge der Befehle.
// Flaechen tragen vT.x = -1. Die Schwelle liegt bei -.5, weil geglaettete Raender einer Textzeile am linken Atlasrand knapp unter 0 geraten und sonst als Strich erscheinen.
// Eigene Leinwand ueber dem Spielbild, damit die Schrift immer in voller Schaerfe steht. Textzeilen liegen als Bilder in einem Atlas und werden nur einmal gesetzt.
const ATLAS = 2048, RAND = 3, FARBE = `#version 300 es
precision highp float; in vec4 vC; in vec2 vT; uniform sampler2D uA; out vec4 o; void main() { o = vT.x < -.5 ? vec4(vC.rgb * vC.a, vC.a) : vec4(vC.rgb, 1.0) * (texture(uA, vT).a * vC.a); }`, ECKE = `#version 300 es
in vec2 p; in vec4 c; in vec2 t; uniform vec2 uG; out vec4 vC; out vec2 vT; void main() { vC = c; vT = t; gl_Position = vec4(p.x / uG.x * 2.0 - 1.0, 1.0 - p.y / uG.y * 2.0, 0.0, 1.0); }`;

export async function schrift(adresse) { // die Schrift des Spiels, sonst stimmen die Breiten nicht
	await Promise.all([['500', 'AlegreyaSans-Medium.ttf'], ['800', 'AlegreyaSans-ExtraBold.ttf']].map(async ([weight, datei]) => { const f = new FontFace('Aetheria', `url(${adresse(datei)})`, { weight }); await f.load(); document.fonts.add(f); }));
}

export function tafel(leinwand, core) {
	let gl, prog, vao, puffer, tex, uG, roh = new Float32Array(1 << 16), ganz = null, B = 1, H = 1, leer = true, fehlt = false;
	const text = new Map(), stift = document.createElement('canvas'), x = stift.getContext('2d', { willReadFrequently: true }); stift.width = 1024; stift.height = 160;
	let zeileX = 0, zeileY = 0, zeileH = 0;
	function baue() {
		gl = leinwand.getContext('webgl2', { alpha: true, premultipliedAlpha: true, antialias: true, depth: false, stencil: false }); if (!gl) throw Error('Kein WebGL2 für die Oberfläche');
		const sh = (art, s) => { const o = gl.createShader(art); gl.shaderSource(o, s); gl.compileShader(o); return o; }; prog = gl.createProgram(); gl.attachShader(prog, sh(gl.VERTEX_SHADER, ECKE)); gl.attachShader(prog, sh(gl.FRAGMENT_SHADER, FARBE)); ['p', 'c', 't'].forEach((n, i) => gl.bindAttribLocation(prog, i, n)); gl.linkProgram(prog); if (!gl.getProgramParameter(prog, gl.LINK_STATUS)) throw Error('Tafel: ' + gl.getProgramInfoLog(prog));
		vao = gl.createVertexArray(); gl.bindVertexArray(vao); puffer = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, puffer); [[0, 2, 0], [1, 4, 8], [2, 2, 24]].forEach(([i, n, ab]) => { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, gl.FLOAT, false, 32, ab); }); ganz = null;
		tex = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, tex); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA8, ATLAS, ATLAS); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
		uG = gl.getUniformLocation(prog, 'uG'); gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); gl.disable(gl.DEPTH_TEST); vergiss();
	}
	function vergiss() { text.clear(); zeileX = zeileY = zeileH = 0; }
	leinwand.addEventListener('webglcontextlost', e => { e.preventDefault(); fehlt = true; }); leinwand.addEventListener('webglcontextrestored', () => { fehlt = false; baue(); });
	baue();

	function setze(t, groesse, fett) { // Platz im Atlas, null wenn er voll ist
		const g = Math.max(4, Math.round(groesse * 2) / 2), key = (fett ? 'F' : 'm') + g + t; let q = text.get(key); if (q) return q;
		const font = `${fett ? 800 : 500} ${g}px Aetheria, sans-serif`; x.font = font; const b = Math.ceil(x.measureText(t).width) + 2 * RAND + 2, h = Math.ceil(g * 1.36) + 2 * RAND; if (b > ATLAS || h > ATLAS) return null;
		if (zeileX + b > ATLAS) { zeileX = 0; zeileY += zeileH; zeileH = 0; } if (zeileY + h > ATLAS) return null;
		if (stift.width < b || stift.height < h) { stift.width = Math.max(stift.width, b); stift.height = Math.max(stift.height, h); } x.clearRect(0, 0, b, h); x.font = font; x.textBaseline = 'alphabetic'; x.fillStyle = '#fff'; x.fillText(t, RAND, RAND + g * .92);
		gl.bindTexture(gl.TEXTURE_2D, tex); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, true); gl.texSubImage2D(gl.TEXTURE_2D, 0, zeileX, zeileY, b, h, gl.RGBA, gl.UNSIGNED_BYTE, x.getImageData(0, 0, b, h));
		q = { u: zeileX, v: zeileY, b, h, g, w: b - 2 * RAND - 2 }; text.set(key, q); zeileX += b; zeileH = Math.max(zeileH, h); return q;
	}
	function bild() {
		if (fehlt) return; const kopf = core._tafel() >>> 2, U = core.HEAPU32, F = core.HEAPF32, I = new Int32Array(U.buffer), ecken = U[kopf] >>> 2, befehle = U[kopf + 2] >>> 2, n = U[kopf + 3];
		if (!n) { if (!leer) { gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT); leer = true; } return; }
		const platz = k => { if (k > roh.length) { const neu = new Float32Array(Math.max(roh.length * 2, k)); neu.set(roh); roh = neu; } };
		for (let versuch = 0; versuch < 2; versuch++) { // voller Atlas: einmal leeren und neu setzen
			let z = 0, passt = true;
			for (let i = 0; i < n; i++) {
				const o = befehle + i * 12, zahl = I[o + 1];
				if (zahl > 0) { platz(z + zahl * 8); let q = ecken + I[o] * 6; for (let k = 0; k < zahl; k++, q += 6, z += 8) { roh[z] = F[q]; roh[z + 1] = F[q + 1]; roh[z + 2] = F[q + 2]; roh[z + 3] = F[q + 3]; roh[z + 4] = F[q + 4]; roh[z + 5] = F[q + 5]; roh[z + 6] = -1; roh[z + 7] = 0; } continue; }
				const size = F[o + 5], a = F[o + 9]; if (a < .004 || size < 2) continue; const t = core.UTF8ToString(U[o + 2]); if (!t.trim()) continue; const s = setze(t, size, I[o + 11] !== 0); if (!s) { if (versuch) continue; passt = false; break; }
				const m = size / s.g, art = I[o + 10], w = s.w * m; let l = F[o + 3] - (art === 1 ? w / 2 : art === 2 ? w : 0), ob = F[o + 4] - size * .12; if (Math.abs(m - 1) < 1e-3) { l = Math.round(l); ob = Math.round(ob); } l -= RAND * m; ob -= RAND * m;
				const r = l + s.b * m, u = ob + s.h * m, u0 = s.u / ATLAS, v0 = s.v / ATLAS, u1 = (s.u + s.b) / ATLAS, v1 = (s.v + s.h) / ATLAS, R = F[o + 6], G = F[o + 7], C = F[o + 8]; platz(z + 48);
				for (const [px, py, tu, tv] of [[l, ob, u0, v0], [r, ob, u1, v0], [r, u, u1, v1], [l, ob, u0, v0], [r, u, u1, v1], [l, u, u0, v1]]) { roh[z] = px; roh[z + 1] = py; roh[z + 2] = R; roh[z + 3] = G; roh[z + 4] = C; roh[z + 5] = a; roh[z + 6] = tu; roh[z + 7] = tv; z += 8; }
			}
			if (!passt) { vergiss(); continue; }
			gl.viewport(0, 0, B, H); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT); gl.useProgram(prog); gl.bindVertexArray(vao); gl.uniform2f(uG, B, H); gl.bindTexture(gl.TEXTURE_2D, tex); gl.bindBuffer(gl.ARRAY_BUFFER, puffer); if (ganz !== roh.length) { gl.bufferData(gl.ARRAY_BUFFER, roh.byteLength, gl.STREAM_DRAW); ganz = roh.length; } gl.bufferSubData(gl.ARRAY_BUFFER, 0, roh, 0, z); gl.drawArrays(gl.TRIANGLES, 0, z / 8); leer = false; return;
		}
	}
	return { bild, groesse(b, h) { b = Math.max(1, Math.round(b)); h = Math.max(1, Math.round(h)); if (b === B && h === H) return; B = leinwand.width = b; H = leinwand.height = h; } };
}
