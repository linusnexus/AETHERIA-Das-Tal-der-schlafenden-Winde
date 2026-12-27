// Ringe um Figuren: Wellengleichung auf einem Feld, das mitwandert. r Hoehe, g Hoehe im vorigen Schritt, b Hoehe der Quelle ueber Meer, a Kielwasser (Schaum)
uniform sampler2D uAlt; uniform vec4 uSchub; uniform vec4 uQuell[8]; uniform vec4 uQuellK[8];   // Schub: Versatz xy in Anteilen, Daempfung, 1/n. Quell: Ort xy im Feld, z ueber Meer, Halbmesser; K: Staerke, Schaum
void main() {
	vec2 p = q + uSchub.xy; float e = uSchub.w; if (any(lessThan(p, vec2(e))) || any(greaterThan(p, vec2(1. - e)))) { o = vec4(0.); return; }
	vec4 m = textureLod(uAlt, p, 0.), l = textureLod(uAlt, p - vec2(e, 0.), 0.), r = textureLod(uAlt, p + vec2(e, 0.), 0.), u = textureLod(uAlt, p - vec2(0., e), 0.), d = textureLod(uAlt, p + vec2(0., e), 0.);
	float h = m.r * 2. - m.g + ((l.r + r.r + u.r + d.r) * .25 - m.r) * .62; h = mix(h, (l.r + r.r + u.r + d.r) * .25, .035) * uSchub.z; float z = m.b, w = abs(m.r), s = (m.a * 4. + l.a + r.a + u.a + d.a) / 8. * .984;
	if (abs(l.r) > w) { w = abs(l.r); z = l.b; } if (abs(r.r) > w) { w = abs(r.r); z = r.b; } if (abs(u.r) > w) { w = abs(u.r); z = u.b; } if (abs(d.r) > w) z = d.b;
	for (int i = 0; i < 8; i++) { vec4 k = uQuellK[i]; if (k.x == 0. && k.y == 0.) continue; float a = length(q - uQuell[i].xy) / uQuell[i].w; if (a < 2.2) { h += k.x * exp(-a * a * 1.6); s = max(s, k.y * exp(-a * a * 1.2)); if (a < 1.4) z = uQuell[i].z; } }
	float rand = min(min(q.x, q.y), min(1. - q.x, 1. - q.y)); h *= smoothstep(0., .06, rand); o = vec4(clamp(h, -.4, .4), m.r, z, clamp(s, 0., 1.));
}
