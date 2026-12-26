// Ecke der festen Welt: 28 Byte (Ort f32, uv f32, Normale i8, Farbe als Wurzel u8). Wer ein anderes Format hat, gibt B.weltstoff({ ecke: '...' }) mit derselben Funktion.
in vec3 position; in vec2 uv; in vec4 nrm; in vec4 col;
#ifdef INSTANZ
in vec4 i0, i1, i2; // Ort + Mass, Drehung, Toenung
#endif
void ecke(out vec3 p, out vec3 n, out vec2 t, out vec4 c) {
	p = position; n = nrm.xyz; t = uv; vec3 w = col.rgb / 0.8; c = vec4(w * w, col.a);
#ifdef INSTANZ
	p = drehe(i1, p * i0.w) + i0.xyz; n = drehe(i1, n); c.rgb *= i2.rgb;
#endif
}
