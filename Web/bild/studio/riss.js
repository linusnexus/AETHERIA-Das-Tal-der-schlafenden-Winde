// Einfacher Zeichner fuer Formpruefungen, unabhaengig vom Spielzeichner: Schattenriss (riss), Tonmodell (ton), Eckfarben (ecken), Drahtnetz (netz).
// Zeichnet, was fest ist: Koerper, Figuren, Teile. Der Boden der Buehne erscheint nur im Tonmodell, mit einem Meterraster als Massstab.
import { dreiecke, kamera } from './datei.js';

const VS = `#version 300 es
in vec3 ort; in vec4 norm; in vec4 farbe; uniform mat4 M; out vec3 w; out vec3 n; out vec4 c; void main() { w = ort; n = norm.xyz; c = vec4(farbe.rgb * farbe.rgb * 1.5625, farbe.a); gl_Position = M * vec4(ort, 1.0); }`;
const FS = `#version 300 es
precision highp float; in vec3 w; in vec3 n; in vec4 c; uniform int art, boden; uniform vec3 auge, dunkel, hell; uniform float bodenZ; out vec4 o;
void main() {
  if (art == 0) { o = vec4(dunkel, 1.0); return; } if (art == 3) { o = vec4(0.10, 0.10, 0.14, 1.0); return; }
  vec3 V = normalize(auge - w), N = normalize(n); if (dot(N, V) < 0.0) N = -N;
  if (boden == 1) { vec2 g = abs(fract(w.xy) - 0.5), f = fwidth(w.xy) + 1e-5; float l = max(smoothstep(0.5 - f.x * 1.5, 0.5, g.x), smoothstep(0.5 - f.y * 1.5, 0.5, g.y)); float d = length(auge.xy - w.xy); o = vec4(mix(hell * 0.86, hell * 0.66, l * exp(-d * 0.03)), 1.0); return; }
  float k = dot(N, normalize(vec3(0.45, -0.55, 0.70))), s = smoothstep(-0.25, 0.95, k), r = pow(1.0 - max(dot(N, V), 0.0), 3.0); vec3 t = mix(vec3(0.17, 0.17, 0.24), vec3(0.88, 0.83, 0.75), s) * (0.80 + 0.20 * N.z) + r * vec3(0.10, 0.12, 0.18);
  if (art == 2) t = pow(max(c.rgb, 0.0), vec3(0.4545)) * (0.45 + 0.65 * s); o = vec4(t, 1.0);
}`;

export function macheRiss() {
  const canvas = document.createElement('canvas'), gl = canvas.getContext('webgl2', { antialias: true, preserveDrawingBuffer: true }); if (!gl) throw new Error('Kein WebGL2');
  const sh = (art, q) => { const s = gl.createShader(art); gl.shaderSource(s, q); gl.compileShader(s); if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s)); return s; };
  const P = gl.createProgram(); gl.attachShader(P, sh(gl.VERTEX_SHADER, VS)); gl.attachShader(P, sh(gl.FRAGMENT_SHADER, FS)); ['ort', 'norm', 'farbe'].forEach((n, k) => gl.bindAttribLocation(P, k, n)); gl.linkProgram(P); const U = n => gl.getUniformLocation(P, n);
  const vb = gl.createBuffer(), ib = gl.createBuffer();
  return {
    name: 'riss', canvas,
    async bild(D, a) {
      canvas.width = a.w; canvas.height = a.h; gl.viewport(0, 0, a.w, a.h); const art = { riss: 0, ton: 1, ecken: 2, netz: 3 }[a.art] ?? 1, grund = art === 0 || art === 3 ? [.90, .87, .81] : [.80, .80, .80];
      gl.clearColor(...grund, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST); gl.depthFunc(gl.LEQUAL); gl.useProgram(P);
      const K = kamera(D), z = K.vorn, r = kreuz(z, K.hoch), h = K.hoch, near = .05, far = 4000, f = 1 / Math.tan(K.fovH / 2), q = a.w / a.h, e = K.auge, pt = (x, y) => x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
      const A = (near + far) / (near - far), B = 2 * near * far / (near - far), sx = f / q; // Zeilen: rechts, hoch, -vorn; der Kern ist linkshaendig, darum rechts = hoch x vorn
      gl.uniformMatrix4fv(U('M'), false, [r[0] * sx, h[0] * f, -z[0] * A, z[0], r[1] * sx, h[1] * f, -z[1] * A, z[1], r[2] * sx, h[2] * f, -z[2] * A, z[2], -pt(r, e) * sx, -pt(h, e) * f, pt(z, e) * A + B, -pt(z, e)]);
      gl.uniform1i(U('art'), art); gl.uniform3fv(U('auge'), e); gl.uniform3f(U('dunkel'), .07, .06, .09); gl.uniform3fv(U('hell'), grund);
      for (const t of dreiecke(D)) {
        const boden = t.wer.includes('studio.boden'); if (t.mat === 23 || t.mat === 15 || boden && art !== 1 && art !== 2 || art === 0 && t.mat === 13) continue; // Effekte, Wasser und Glas haben keinen Umriss
        let i = t.i; if (art === 3) { const l = new Uint32Array(i.length * 2); for (let k = 0, j = 0; k < i.length; k += 3) { l[j++] = i[k]; l[j++] = i[k + 1]; l[j++] = i[k + 1]; l[j++] = i[k + 2]; l[j++] = i[k + 2]; l[j++] = i[k]; } i = l; }
        gl.uniform1i(U('boden'), boden ? 1 : 0); gl.bindBuffer(gl.ARRAY_BUFFER, vb); gl.bufferData(gl.ARRAY_BUFFER, t.v, gl.STREAM_DRAW); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ib); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, i, gl.STREAM_DRAW);
        for (let k = 0; k < 3; k++) gl.enableVertexAttribArray(k); gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 28, 0); gl.vertexAttribPointer(1, 4, gl.BYTE, true, 28, 20); gl.vertexAttribPointer(2, 4, gl.UNSIGNED_BYTE, true, 28, 24); gl.drawElements(art === 3 ? gl.LINES : gl.TRIANGLES, i.length, gl.UNSIGNED_INT, 0);
      }
      gl.finish(); const err = gl.getError(); if (err) throw new Error('WebGL-Fehler ' + err);
    },
  };
}
function kreuz(a, b) { return [-(a[1] * b[2] - a[2] * b[1]), -(a[2] * b[0] - a[0] * b[2]), -(a[0] * b[1] - a[1] * b[0])]; } // im linkshaendigen Kern zeigt vorn x hoch nach links
