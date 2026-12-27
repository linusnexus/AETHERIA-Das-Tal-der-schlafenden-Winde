// Vorschau-Renderer: zeigt die Geometrie aus AetheriaCore mit den .ush-Shadern des Projekts.
// Er ersetzt Unreal nicht (Licht vereinfacht), prueft aber Form, Farbe, Shader und Bildkomposition.
import * as THREE from 'three';
const txt = async u => (await fetch(u)).text();
const [cCommon, cSurf, cPost] = await Promise.all(['Common', 'Surface', 'Post'].map(n => txt(`/Shaders/Aether${n}.ush`)));
const MACRO = `#define float2 vec2\n#define float3 vec3\n#define float4 vec4\n#define lerp mix\n#define frac fract\n#define saturate(x) clamp(x,0.0,1.0)\n#define atan2(y,x) atan(y,x)\n`;
const VMACRO = MACRO + `#define fwidth(x) 0.0\n#define ddx(x) 0.0\n#define ddy(x) 0.0\n`, FMACRO = MACRO + `#define ddx dFdx\n#define ddy dFdy\n`;
const LIB = cCommon + cSurf;
const S = new THREE.Matrix4().set(1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1); // Kern (x,y,z oben) -> three (x,z,y)
const P = v => new THREE.Vector3(v[0], v[2], v[1]);

const U = { uTime: { value: 3 }, uSun: { value: new THREE.Vector3() }, uWet: { value: 0 }, uNight: { value: 0 }, uOver: { value: 0 }, uCam: { value: new THREE.Vector3() }, uSight: { value: new THREE.Vector4() }, uWind: { value: new THREE.Vector2(.8, .6) }, uWindS: { value: 1 },
  uSh0: { value: null }, uSh1: { value: null }, uM0: { value: new THREE.Matrix4() }, uM1: { value: new THREE.Matrix4() }, uL: { value: Array.from({ length: 24 }, () => new THREE.Vector4()) }, uLC: { value: Array.from({ length: 24 }, () => new THREE.Vector4()) }, uNL: { value: 0 }, uRes: { value: new THREE.Vector2() }, uSceneD: { value: null }, uSceneC: { value: null }, uExp: { value: 1 }, uUnder: { value: 0 }, uWorld: { value: new THREE.Vector4() }, uPush: { value: new THREE.Vector4(0, 0, 0, 9) }, uBody: { value: new THREE.Vector3(0, 0, -999) }, uOutline: { value: 0 } };

const VS = dep => `${VMACRO}${LIB}
in vec3 position; in vec2 uv; in vec4 nrm; in vec4 col;
#ifdef INST
in vec4 i0; in vec4 i1; in vec4 i2;
#endif
uniform mat4 projectionMatrix, viewMatrix, modelMatrix; uniform float uTime, uWindS, uMat; uniform vec2 uWind; uniform vec4 uPush; uniform vec3 uBody;
out vec3 vW; out vec3 vN; out vec2 vUV; out vec4 vC; out float vD;
vec3 qrot(vec4 q, vec3 v) { vec3 t = 2.0 * cross(q.xyz, v); return v + q.w * t + cross(q.xyz, t); }
void main() { vec3 p = position, n = nrm.xyz; vec4 c = vec4((col.rgb / 0.8) * (col.rgb / 0.8), col.a);
#ifdef INST
 p = qrot(i1, p * i0.w) + i0.xyz; n = qrot(i1, n); c.rgb *= i2.rgb;
#endif
 p += AeWindOffset(uMat, p, c.a, uWind, uWindS, uTime, uPush, uBody);
 vW = p; vN = n; vUV = uv; vC = c; vec4 v = viewMatrix * modelMatrix * vec4(p, 1.0); vD = -v.z; gl_Position = projectionMatrix * v; }`;
const FS = `${FMACRO}precision highp float; precision highp int;
${LIB}
${cPost}
in vec3 vW; in vec3 vN; in vec2 vUV; in vec4 vC; in float vD; layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2;
uniform float uMat, uTime, uWet, uNight, uOver; uniform vec3 uSun, uCam; uniform vec4 uWorld; uniform vec4 uSight; uniform highp sampler2D uSh0, uSh1, uSceneD, uSceneC; uniform mat4 uM0, uM1; uniform vec4 uL[24], uLC[24]; uniform int uNL; uniform vec2 uRes;
float shTap(highp sampler2D t, vec3 q, float r) { float s = 0.0; float a = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5) * 6.28; vec2 sz = 1.0 / vec2(textureSize(t, 0)); for (int i = 0; i < 9; i++) { float k = sqrt((float(i) + 0.5) / 9.0) * r, b = a + float(i) * 2.4; s += step(q.z, texture(t, q.xy + vec2(cos(b), sin(b)) * k * sz).r); } return s / 9.0; }
float shadow(vec3 p, vec3 n) { vec4 a = uM0 * vec4(p + n * 0.035, 1.0); vec3 q = a.xyz * 0.5 + 0.5; if (all(greaterThan(q.xy, vec2(0.02))) && all(lessThan(q.xy, vec2(0.98)))) return shTap(uSh0, vec3(q.xy, q.z - 0.0006), 2.2); a = uM1 * vec4(p + n * 0.3, 1.0); q = a.xyz * 0.5 + 0.5; if (any(lessThan(q.xy, vec2(0.0))) || any(greaterThan(q.xy, vec2(1.0)))) return 1.0; return shTap(uSh1, vec3(q.xy, q.z - 0.0012), 1.8); }
vec3 light(AeSurf s, vec3 n, vec3 V, float sh) {
  vec3 sc = AeSunColor(uSun, uOver, uNight, uWorld); vec3 L = uSun.z > -0.02 && uNight < 0.6 ? uSun : -uSun; if (L.z < 0.05) L = normalize(vec3(L.xy, 0.08));
  float nl = dot(n, L); float toon = AeStep(-0.02, 0.22, nl) * 0.72 + 0.28 * saturate(nl); float lit = toon * sh; vec3 a = AeAmbient(n.z, uOver, uNight, uWorld); a *= 0.12 + 0.88 * s.AO; vec3 c = s.Base * (1.0 - s.Metal * 0.6) * (sc * lit + a);
  c += s.Base * s.Trans * sc * s.Thru * sh * (0.25 * saturate(-nl + 0.35) + 0.55 * pow(saturate(dot(-V, L)), 5.0)); vec3 H = normalize(L + V); float pw = exp2(10.0 * (1.0 - s.Rough) + 1.0); vec3 f0 = mix(vec3(0.08 * s.Spec), s.Base, s.Metal); float fr = pow(1.0 - saturate(dot(n, V)), 5.0); c += (f0 + (1.0 - s.Rough) * fr * 0.6) * (pow(saturate(dot(n, H)), pw) * (pw + 6.0) * 0.05 * sc * lit * (1.0 - s.Rough * 0.6)); vec3 R = reflect(-V, n); if (s.Rough < 0.62) c += (f0 + fr * (1.0 - s.Rough) * 0.8) * AeSky(normalize(vec3(R.xy, abs(R.z) + 0.02)), uSun, uTime, uOver, uNight, uWorld) * (1.0 - s.Rough) * s.AO; c += AeStep(0.55, 0.85, 1.0 - dot(n, V)) * s.Base * a * 0.45;
  for (int i = 0; i < uNL; i++) { vec3 d = uL[i].xyz - vW; float r = length(d) / uL[i].w; if (r < 1.0) { float w = (1.0 - r * r); w *= w / (1.0 + 7.0 * r * r); c += s.Base * uLC[i].rgb * (0.25 + 0.75 * AeStep(-0.1, 0.5, dot(n, normalize(d)))) * w * (0.35 + 0.65 * s.AO); } } return c + s.Emis; }
vec3 fogv(vec3 c, vec3 p) { vec4 f = AeFog(p, uCam, uSun, uTime, uOver, uNight, uWorld); return mix(c, f.rgb, f.a); }
vec3 fog(vec3 c, vec3 p) { c = fogv(c, p); vec2 h = AeHidden(p, uCam, uWorld); if (h.x > 0.0) c = mix(c, AeVeilColor(p, uCam, uSun, uTime, uOver, uNight, uWorld, h.y), h.x); return c; }
void main() { vec3 V = normalize(uCam - vW); vec3 n = normalize(vN); int T = int(uMat + 0.5); if (!gl_FrontFacing && (T == 10 || T == 21 || T == 16 || T == 17 || T == 20 || T == 13)) n = T == 16 || T == 17 ? n : -n; AeSurf s;
  if (T == 15) { float dz = texelFetch(uSceneD, ivec2(gl_FragCoord.xy), 0).r; vec3 wn; s = AeWater(vW, V, vUV, vC, uTime, max(0.0, dz - vD) * abs(V.z) * 1.6, wn); n = normalize(wn); vec2 ruv = gl_FragCoord.xy / uRes + n.xy * 0.03; vec3 under = texture(uSceneC, ruv).rgb; float sh = shadow(vW, vec3(0, 0, 1)); vec3 c = light(s, n, V, sh); c = mix(under * vec3(0.72, 0.93, 0.95), c, s.Opacity); vec3 R = reflect(-V, n); R.z = abs(R.z); float fr = 0.03 + 0.75 * pow(1.0 - saturate(dot(n, V)), 4.0); c = mix(c, AeSky(R, uSun, uTime, uOver, uNight, uWorld), fr * 0.8 * (1.0 - s.Rough)); o0 = vec4(fog(c, vW), vC.b); o1 = vec4(0.0, 0.0, 1.0, 0.0); o2 = vec4(0.0); return; }
  if (T == 100) { s = AeFall(vUV, vC, uTime); vec3 c = light(s, normalize(vec3(-1.0, 0.0, 0.5)), V, mix(0.55, 1.0, shadow(vW, vec3(-1, 0, 0)))); o0 = vec4(fog(c, vW), s.Opacity * AeGrow(vW, uWorld) * (1.0 - AeHidden(vW, uCam, uWorld).x)); o1 = vec4(0.0); o2 = vec4(0.0); return; }
  if (T == 23) { s = AeVfx(vUV, vC, uTime); if (s.Opacity < 0.004) discard; o0 = vec4(fogv(s.Emis, vW), s.Opacity); o1 = vec4(0.0); o2 = vec4(0.0); return; }
  if (T == 25 && vC.r > 0.99) { s = AeCloud(vW, n, vC, uTime); if (s.Opacity < 0.5) discard; float sh = 1.0; vec3 c = light(s, n, V, 1.0); o0 = vec4(fog(c, vW), 1.0); o1 = vec4(n, 1.0); o2 = vec4(vD, 25.0, 0.0, 1.0); return; }
  if ((T == 16 || T == 18 && vW.z > uSight.z + 1.6) && AeSight(vW, uCam, uSight, gl_FragCoord.xy) < 0.5) discard;
  s = AeSurface(uMat, vW, n, vUV, vC, uTime, uWet, uNight, V); AeSleep(uMat, vW, uWorld, uTime, s.Base, s.Emis);
#ifndef TRANSP
  if (s.Opacity < 0.5) discard;
#endif
  if (T < 16) { vec3 px = dFdx(vW), py = dFdy(vW); float hx = dFdx(s.Height), hy = dFdy(s.Height); vec3 r1 = cross(py, n), r2 = cross(n, px); float det = dot(px, r1); vec3 g = sign(det) * (hx * r1 + hy * r2); g *= min(1.0, 0.8 * abs(det) / max(length(g), 1e-9)); float fade = AeStep(60.0, 8.0, vD); vec3 b = abs(det) * n - g; if (dot(b, b) > 1e-20) n = normalize(mix(n, normalize(b), fade)); }
  float sh = shadow(vW, n); vec3 c = light(s, n, V, sh); o0 = vec4(fog(c, vW), s.Opacity); o1 = vec4(n, 1.0); o2 = vec4(vD, uMat, 0.0, 1.0);
#ifdef TRANSP
  o1 = vec4(0.0); o2 = vec4(0.0);
#endif
}`;
const FSD = `${FMACRO}precision highp float;\n${LIB}\nin vec3 vW; in vec3 vN; in vec2 vUV; in vec4 vC; in float vD; uniform float uMat, uTime; out vec4 o; void main() { int T = int(uMat + 0.5); if (T == 29) { vec2 f = floor((vUV + 2.0) * 0.25); if (f.x < 0.5 || (f.x > 4.5 && f.y > 1.5)) discard; } if ((T == 16 || T == 29) && AeSurface(uMat, vW, vec3(0, 0, 1), vUV, vC, uTime, 0.0, 0.0, vec3(0, 0, 1)).Opacity < 0.5) discard; o = vec4(gl_FragCoord.z, 0.0, 0.0, 1.0); }`;

const renderer = new THREE.WebGLRenderer({ antialias: false, preserveDrawingBuffer: true }); renderer.setPixelRatio(1); document.body.append(renderer.domElement); renderer.autoClear = false; renderer.shadowMap.enabled = false;
const opaque = new THREE.Scene(), transp = new THREE.Scene(), actors = new THREE.Scene(); for (const s of [opaque, transp, actors]) s.matrixWorldAutoUpdate = true;
const twoSided = new Set([10, 21, 13, 16, 17, 15, 100, 20, 22, 23, 29]);
function material(mat, inst, isT, depth) { const m = new THREE.RawShaderMaterial({ glslVersion: THREE.GLSL3, vertexShader: VS(), fragmentShader: depth ? FSD : FS, uniforms: { ...U, uMat: { value: mat } }, defines: { ...(inst ? { INST: 1 } : {}), ...(isT ? { TRANSP: 1 } : {}) }, side: twoSided.has(mat) || depth ? THREE.DoubleSide : THREE.FrontSide }); if (isT) { m.transparent = true; m.depthWrite = mat === 15; } return m; }
const mcache = new Map(); const getMat = (...a) => { const k = a.join(); if (!mcache.has(k)) mcache.set(k, material(...a)); return mcache.get(k); };
async function load(name, target) {
  const js = await (await fetch(`/out/preview/${name}.json`)).json(), buf = await (await fetch(`/out/preview/${name}.bin`)).arrayBuffer(); return makeScene(js, buf, target);
}
function makeScene(js, buf, target) {
  const made = [];
  for (const m of js.meshes) { const g = m.inst !== undefined ? new THREE.InstancedBufferGeometry() : new THREE.BufferGeometry(); const vb = new THREE.InterleavedBuffer(new Float32Array(buf, m.v, m.nv * 7), 7), v8 = new THREE.InterleavedBuffer(new Int8Array(buf, m.v, m.nv * 28), 28), u8 = new THREE.InterleavedBuffer(new Uint8Array(buf, m.v, m.nv * 28), 28);
    g.setAttribute('position', new THREE.InterleavedBufferAttribute(vb, 3, 0)); g.setAttribute('uv', new THREE.InterleavedBufferAttribute(vb, 2, 3)); g.setAttribute('nrm', new THREE.InterleavedBufferAttribute(v8, 4, 20, true)); g.setAttribute('col', new THREE.InterleavedBufferAttribute(u8, 4, 24, true)); g.setIndex(new THREE.BufferAttribute(m.indices ?? new Uint32Array(buf, m.i, m.ni), 1));
    if (m.inst !== undefined) { const ib = new THREE.InstancedInterleavedBuffer((m.instances ?? new Float32Array(buf, m.inst, m.n * 12)), 12); for (let k = 0; k < 3; k++) g.setAttribute('i' + k, new THREE.InterleavedBufferAttribute(ib, 4, k * 4)); g.instanceCount = m.n; g.userData = { src: (m.instances ?? new Float32Array(buf, m.inst, m.n * 12)).slice(), ib, n: m.n, r: m.mat === 17 ? 75 : m.mat === 18 ? 240 : 460 }; } else g.computeBoundingSphere();
    const isT = m.mat === 13 || m.mat === 15 || m.mat === 100 || m.mat === 23; const o = new THREE.Mesh(g, getMat(m.mat, m.inst !== undefined, isT, false)); o.userData = { mat: m.mat, inst: m.inst !== undefined, isT, name: m.name }; o.matrixAutoUpdate = false; o.matrix.copy(S); o.frustumCulled = m.inst === undefined; if (m.mat === 15) o.renderOrder = -1; (isT ? transp : target).add(o); made.push(o); }
  return { js, made };
}
const stage = new URLSearchParams(location.search).get('w') || 'world'; const live = document.body.hasAttribute('data-game');
const world = live ? { js: { lights: [] }, made: [] } : await load(stage, opaque);
let moving = [];
export function receive(dynamic, name, mat, vertices, indices, instances) {
  const mesh = { name, mat, v: 0, nv: vertices.length / 28, indices };
  if (instances) Object.assign(mesh, { inst: 0, instances, n: instances.length / 12 });
  const { made } = makeScene({ meshes: [mesh] }, vertices.buffer, dynamic ? actors : opaque);
  (dynamic ? moving : world.made).push(...made);
}
export function clearMoving() {
  for (const obj of moving) {
    obj.removeFromParent();
    obj.geometry.dispose();
  }
  moving = [];
}
export function setLights(lights) { world.js.lights = lights; }
export function names() { return new Set(world.made.map(obj => obj.userData.name)); }
 let loaded = {};
const depthSwap = (s, on) => s.traverse(o => { if (o.isMesh) o.material = getMat(o.userData.mat, o.userData.inst, o.userData.isT, on); });
const mkSh = n => { const t = new THREE.WebGLRenderTarget(n, n, { type: THREE.FloatType, format: THREE.RedFormat, minFilter: THREE.NearestFilter, magFilter: THREE.NearestFilter }); return t; }; const sh0 = mkSh(4096), sh1 = mkSh(4096); U.uSh0.value = sh0.texture; U.uSh1.value = sh1.texture;
function shadowPass(rt, focus, half, mUni) { const night = U.uNight.value > .85; const d = U.uSun.value.clone().multiplyScalar(night ? -1 : 1); if (d.z < .05) d.z = .08; d.normalize(); const c = new THREE.OrthographicCamera(-half, half, half, -half, 1, half * 4 + 500); c.position.copy(P([focus[0] + d.x * (half * 2 + 220), focus[1] + d.y * (half * 2 + 220), focus[2] + d.z * (half * 2 + 220)])); c.up.set(0, 1, 0); c.lookAt(P(focus)); c.updateMatrixWorld(); renderer.setRenderTarget(rt); renderer.setClearColor(0xffffff, 1); renderer.clear(); renderer.render(opaque, c); renderer.render(actors, c); mUni.value.multiplyMatrices(c.projectionMatrix, c.matrixWorldInverse).multiply(S); }
const fsq = new THREE.Mesh(new THREE.PlaneGeometry(2, 2)); fsq.frustumCulled = false; const fsScene = new THREE.Scene(); fsScene.add(fsq); const oc = new THREE.OrthographicCamera(-1, 1, 1, -1, 0, 1);
const QV = `in vec3 position; out vec2 q; void main() { q = position.xy * 0.5 + 0.5; gl_Position = vec4(position.xy, 0.0, 1.0); }`;
const qm = (f, u, extra = {}) => new THREE.RawShaderMaterial({ glslVersion: THREE.GLSL3, vertexShader: QV, fragmentShader: FMACRO + 'precision highp float; in vec2 q;\n' + cCommon + cPost + f, uniforms: { ...U, ...u }, depthTest: false, depthWrite: false, ...extra });
const mSky = qm(`uniform mat4 uInv; uniform vec3 uSun; uniform vec4 uWorld; uniform float uTime, uOver, uNight; layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2; void main() { vec4 p = uInv * vec4(q * 2.0 - 1.0, 1.0, 1.0); vec3 d = normalize(p.xyz / p.w); d = d.xzy; o0 = vec4(AeSky(d, uSun, uTime, uOver, uNight, uWorld), 1.0); o1 = vec4(0.0, 0.0, 0.0, 1.0); o2 = vec4(9000.0, -1.0, 0.0, 1.0); }`, { uInv: { value: new THREE.Matrix4() } });
const mCopy = qm(`uniform vec2 uRes; uniform sampler2D tC, tN, tD, tZ; layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec4 o2; void main() { vec2 px = 1.0 / uRes; float w = 1.0; vec2 e = px * w; float d = texture(tD, q).r; float ink = AeInk(d, texture(tD, q + vec2(e.x, 0)).r, texture(tD, q - vec2(e.x, 0)).r, texture(tD, q + vec2(0, e.y)).r, texture(tD, q - vec2(0, e.y)).r, texture(tN, q).xyz, texture(tN, q + vec2(e.x, 0)).xyz, texture(tN, q - vec2(e.x, 0)).xyz, texture(tN, q + vec2(0, e.y)).xyz, texture(tN, q - vec2(0, e.y)).xyz, 0.72); float id = texture(tD, q).g; if (id > 15.5 && id < 17.5) ink *= 0.12; if (d > 8000.0) ink = 0.0; vec3 c = texture(tC, q).rgb; o0 = vec4(mix(c, c * vec3(0.17, 0.15, 0.20), ink), 1.0); o1 = texture(tN, q); o2 = texture(tD, q); gl_FragDepth = texture(tZ, q).r; }`, { tC: { value: null }, tN: { value: null }, tD: { value: null }, tZ: { value: null } }, { depthTest: true, depthWrite: true, depthFunc: THREE.AlwaysDepth });
// Lichthof: helle Stellen auf ein Viertel verkleinern, dann waagrecht und senkrecht weichzeichnen
const mBright = qm(`uniform sampler2D tC; uniform vec2 uRes; out vec4 o; void main() { vec3 b = vec3(0.0); for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) b += min(max(texture(tC, q + (vec2(float(i), float(j)) - 1.5) / uRes).rgb - 1.15, 0.0), vec3(12.0)); o = vec4(b / 16.0, 1.0); }`, { tC: { value: null } });
const mBlur = qm(`uniform sampler2D tC; uniform vec2 uDir; out vec4 o; void main() { vec3 b = vec3(0.0); float ws = 0.0; for (int i = -12; i <= 12; i++) { float k = exp(-float(i * i) * 0.0165); b += texture(tC, q + uDir * float(i)).rgb * k; ws += k; } o = vec4(b / ws, 1.0); }`, { tC: { value: null }, uDir: { value: new THREE.Vector2() } });
const mFinal = qm(`uniform sampler2D tC, tN, tD, tB; uniform vec2 uRes; uniform float uExp, uNight, uUnder, uTime; out vec4 o; void main() { vec2 px = 1.0 / uRes; vec3 c = texture(tC, q).rgb; 
 vec3 b = min(texture(tB, q).rgb, vec3(3.0)); c = AeUnder(c, texture(tD, q).r, q, uTime, uUnder); o = vec4(AeFinal(c, b * 0.75, uExp, q, q * uRes), 1.0); }`, { tC: { value: null }, tN: { value: null }, tD: { value: null }, tB: { value: null } });
const mk1 = (w, h) => new THREE.WebGLRenderTarget(w, h, { type: THREE.FloatType, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter, depthBuffer: false });
const mk3 = (w, h) => { const t = new THREE.WebGLRenderTarget(w, h, { count: 3, type: THREE.FloatType, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter }); t.depthTexture = new THREE.DepthTexture(w, h, THREE.FloatType); t.textures[1].minFilter = t.textures[1].magFilter = t.textures[2].minFilter = t.textures[2].magFilter = THREE.NearestFilter; return t; };
let A, B, G0, G1, W0, H0; const quad = m => { fsq.material = m; renderer.render(fsScene, oc); };
window.shot = async o => {
  const w = o.w || 1280, h = o.h || 720; if (w !== W0 || h !== H0) { for (const rt of [A,B,G0,G1]) rt?.dispose(); renderer.setSize(w, h); A = mk3(w, h); B = mk3(w, h); G0 = mk1(w >> 2, h >> 2); G1 = mk1(w >> 2, h >> 2); W0 = w; H0 = h; }
  if (!live) {
  while (actors.children.length) actors.remove(actors.children[0]); for (const x of [...transp.children]) if (x.userData.actor) transp.remove(x); for (const a of o.actors || []) { const l = loaded[a] || (loaded[a] = await load(a, actors)); for (const x of l.made) { x.userData.actor = 1; (x.userData.isT ? transp : actors).add(x); } }
  }
  U.uUnder.value = o.under || 0; U.uWorld.value.set(...(o.world || [0, 0, 0, 0])); U.uSight.value.set(...(o.sight || [0, 0, 0, 0])); U.uPush.value.set(...(o.push || [0, 0, 0, 9])); U.uBody.value.set(...(o.body || [0, 0, -999])); const hide = new Set(o.hide || ['kinderdrachen']); for (const s of [opaque, transp]) for (const x of s.children) x.visible = ![...hide].some(k => x.userData.name === k || k.endsWith(':') && x.userData.name.startsWith(k) || x.userData.name.startsWith(k + '.') && k === 'gelaende');
  const hr = o.hour ?? 16.2, a = (hr - 6) / 12 * Math.PI; U.uSun.value.set(Math.cos(a) * .86, -.42 - .1 * Math.sin(a), Math.sin(a) * .9).normalize(); const el = U.uSun.value.z; U.uNight.value = 1 - THREE.MathUtils.smoothstep(el, -.16, .08); if (o.sunv) { const n = hr < 5.4 || hr > 20.2; U.uSun.value.set(...o.sunv).multiplyScalar(n ? -1 : 1); U.uNight.value = n ? 1 : 1 - THREE.MathUtils.smoothstep(o.sunv[2], .03, .17); } U.uNight.value = Math.max(U.uNight.value, .80 * (o.dusk || 0)); U.uOver.value = o.over ?? o.rain ?? 0; U.uWet.value = o.wet ?? o.rain ?? 0; U.uTime.value = o.t ?? 3; U.uExp.value = o.exp ?? 1; U.uWindS.value = 1 + (o.rain || 0);
  const cam = new THREE.PerspectiveCamera(o.fov || 60, w / h, .06, 2600); cam.position.copy(P(o.from)); cam.up.set(0, 1, 0); cam.lookAt(P(o.to)); cam.updateMatrixWorld(); U.uCam.value.set(...o.from); U.uRes.value.set(w, h);
  const ls = world.js.lights.concat(o.lights || []).filter(l => l[8] !== 1 || U.uNight.value > .25 || o.lamps).map(l => [l, Math.hypot(l[0] - o.from[0], l[1] - o.from[1], l[2] - o.from[2])]).sort((p, q) => p[1] - q[1]).slice(0, 24); U.uNL.value = ls.length; ls.forEach(([l], i) => { U.uL.value[i].set(l[0], l[1], l[2], l[6]); U.uLC.value[i].set(l[3], l[4], l[5], 0).multiplyScalar(l[7] * 2.6 * (l[2] < 326 || l[2] > 374 || Math.hypot(l[0] - 372, l[1] - 98) > 24 ? 1 : .1 + .9 * Math.min(1, Math.max(0, o.world[3] - 2))) /* wie groveLamp */ * (l[8] ? Math.max(.42, U.uNight.value) : 1)); });
  const dir = [0, 1, 2].map(i => o.to[i] - o.from[i]), dl = Math.hypot(...dir), fd = o.near || Math.min(26, dl); const near = o.from.map((v, i) => v + dir[i] / dl * fd);
  { const ta = Math.tan(cam.fov * Math.PI / 360) * Math.hypot(1, w / h), cs = Math.cos(Math.atan(ta) + .12); opaque.traverse(m => { const G = m.isMesh && m.geometry.userData; if (!G || !G.src) return; const d = G.ib.array; let k = 0; for (let i = 0; i < G.n; i++) { const j = i * 12, x = G.src[j] - o.from[0], y = G.src[j + 1] - o.from[1], z = G.src[j + 2] - o.from[2], L = Math.hypot(x, y, z); if (L > G.r) continue; if (L > 24 && (x * dir[0] + y * dir[1] + z * dir[2]) / dl < cs * L - 9) continue; if (k !== i || G.moved) for (let q = 0; q < 12; q++) d[k * 12 + q] = G.src[j + q]; k++; } G.moved = true; G.ib.needsUpdate = true; m.geometry.instanceCount = k; m.visible = m.visible && k > 0; }); }
  U.uSceneD.value = U.uSceneC.value = null; depthSwap(opaque, true); depthSwap(actors, true); shadowPass(sh0, near, o.shR || 34, U.uM0); shadowPass(sh1, [o.from[0] + dir[0] / dl * 130, o.from[1] + dir[1] / dl * 130, 40], 260, U.uM1); depthSwap(opaque, false); depthSwap(actors, false);
  renderer.setRenderTarget(A); renderer.setClearColor(0, 1); renderer.clear(); mSky.uniforms.uInv.value.multiplyMatrices(new THREE.Matrix4().extractRotation(cam.matrixWorld), cam.projectionMatrixInverse); quad(mSky); renderer.render(opaque, cam); renderer.render(actors, cam);
  renderer.setRenderTarget(B); renderer.clear(); mCopy.uniforms.tC.value = A.textures[0]; mCopy.uniforms.tN.value = A.textures[1]; mCopy.uniforms.tD.value = A.textures[2]; mCopy.uniforms.tZ.value = A.depthTexture; quad(mCopy); U.uSceneD.value = A.textures[2]; U.uSceneC.value = A.textures[0]; renderer.render(transp, cam);
  renderer.setRenderTarget(G0); mBright.uniforms.tC.value = B.textures[0]; quad(mBright); renderer.setRenderTarget(G1); mBlur.uniforms.tC.value = G0.texture; mBlur.uniforms.uDir.value.set(4 / w, 0); quad(mBlur); renderer.setRenderTarget(G0); mBlur.uniforms.tC.value = G1.texture; mBlur.uniforms.uDir.value.set(0, 4 / h); quad(mBlur); mFinal.uniforms.tB.value = G0.texture;
  renderer.setRenderTarget(null); mFinal.uniforms.tC.value = B.textures[0]; mFinal.uniforms.tN.value = B.textures[1]; mFinal.uniforms.tD.value = B.textures[2]; quad(mFinal); if (!live) return renderer.domElement.toDataURL('image/png');
};
window.ready = true;
