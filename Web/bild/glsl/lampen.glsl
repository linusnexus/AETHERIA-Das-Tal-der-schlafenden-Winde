// Punktlichter: vec3 lampen(Surf s, vec3 ort, vec3 blick), ohne eigenes Leuchten. Grundfassung mit den 24 naechsten, w/lampen ersetzt sie.
uniform vec4 uLampenP[24], uLampenC[24]; uniform int uLampenN;
vec3 lampen(Surf s, vec3 ort, vec3 blick) {
	vec3 c = vec3(0.0); for (int i = 0; i < uLampenN; i++) { vec3 d = uLampenP[i].xyz - ort; float r = length(d) / uLampenP[i].w; if (r < 1.0) { float w = 1.0 - r * r; w *= w / (1.0 + 7.0 * r * r); c += s.c * uLampenC[i].rgb * (0.25 + 0.75 * AeStep(-0.1, 0.5, dot(s.n, normalize(d)))) * w * (0.35 + 0.65 * s.ao) * lampenSchatten(uLampenP[i].xyz, ort, s.n); } } return c;
}
