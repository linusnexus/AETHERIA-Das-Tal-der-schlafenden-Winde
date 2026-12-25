// Sonnenschatten: 1 beleuchtet, 0 im Schatten. Grundfassung mit zwei Karten, w/schatten ersetzt sie.
uniform sampler2DShadow uSchattenNah, uSchattenFern; uniform mat4 uSchattenM0, uSchattenM1; uniform vec4 uSchattenK; // K: Texel nah, Texel fern, an, frei
float schattenProben(sampler2DShadow t, vec3 q, float r) { float s = 0.0, a = raster(gl_FragCoord.xy) * 6.2831853; for (int i = 0; i < 6; i++) { float k = sqrt((float(i) + 0.5) / 6.0) * r, b = a + float(i) * 2.4; s += textureLod(t, q + vec3(cos(b) * k, sin(b) * k, 0.0), 0.0); } return s / 6.0; }
float schatten(vec3 ort, vec3 n) {
	if (uSchattenK.z < 0.5) return 1.0;
	vec4 a = uSchattenM0 * vec4(ort + n * 0.035, 1.0); if (all(greaterThan(a.xy, vec2(0.02))) && all(lessThan(a.xy, vec2(0.98)))) return schattenProben(uSchattenNah, vec3(a.xy, a.z - 0.0006), 2.2 * uSchattenK.x);
	a = uSchattenM1 * vec4(ort + n * 0.3, 1.0); if (any(lessThan(a.xy, vec2(0.0))) || any(greaterThan(a.xy, vec2(1.0)))) return 1.0; return schattenProben(uSchattenFern, vec3(a.xy, a.z - 0.0012), 1.8 * uSchattenK.y);
}
float lampenSchatten(vec3 lampe, vec3 ort, vec3 n) { return 1.0; }
