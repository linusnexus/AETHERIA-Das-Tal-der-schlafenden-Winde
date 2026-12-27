// Tonwert: vom belichteten linearen Licht zur Anzeige. Der Farbton haelt auch bei Leuchtstaerke 12: Violett wird helles Violett, Orange wird Gold, nichts wird weiss, was nicht weiss ist.
float hell(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float spitze(vec3 c) { return max(c.r, max(c.g, c.b)); }
float boden(vec3 c) { return min(c.r, min(c.g, c.b)); }
vec3 inOk(vec3 c) { return mat3(0.2104542553, 1.9779984951, 0.0259040371, 0.7936177850, -2.4285922050, 0.7827717662, -0.0040720468, 0.4505937099, -0.8086757660) * pow(max(mat3(0.4122214708, 0.2119034982, 0.0883024619, 0.5363325363, 0.6806995451, 0.2817188376, 0.0514459929, 0.1073969566, 0.6299787005) * c, vec3(1e-9)), vec3(0.33333333)); }
vec3 ausOk(vec3 o) { vec3 l = mat3(1.0, 1.0, 1.0, 0.3963377774, -0.1055613458, -0.0894841775, 0.2158037573, -0.0638541728, -1.2914855480) * o; return mat3(4.0767416621, -1.2684380046, -0.0041960863, -3.3077115913, 2.6097574011, -0.7034186147, 0.2309699292, -0.3413193965, 1.7076147010) * (l * l * l); }

// Kurve je Wert: leichter Fuss, gerade Mitte, lange Schulter. 0.18 -> 0.19, 1 -> 0.79, 2 -> 0.92, 12 -> 0.996
vec3 kurve(vec3 x) { x *= 1.12; x = x * x / (x + 0.004); vec3 u = 1.0 + max(x - 0.45, 0.0) / 1.10; return mix(1.0 - 0.55 / (u * u), x, lessThan(x, vec3(0.45))); }

// Geteilte Toene: kuehle Schatten, honigwarme Lichter. Kraeftige Leuchtfarben bleiben unberuehrt
vec3 geteilt(vec3 c) {
	float l = hell(c), g = 1.0 - 0.8 * smoothstep(0.45, 0.90, 1.0 - boden(c) / (spitze(c) + 1e-6));
	c *= mix(vec3(1.0), vec3(0.86, 0.97, 1.20), (1.0 - smoothstep(0.0, 0.35, l)) * 0.55 * g); return c * mix(vec3(1.0), vec3(1.07, 1.01, 0.90), smoothstep(0.35, 1.1, l) * 0.6 * g);
}

// c linear und belichtet; Ergebnis linear 0..1
vec3 tonwert(vec3 c) {
	c = geteilt(max(c, 0.0)); float mx = spitze(c) + 1e-7, buntheit = 1.0 - boden(c) / mx;
	vec3 je = kurve(c); float km = kurve(vec3(mx)).x; vec3 n = c * (km / mx);             // je Kanal wie gewohnt; daneben im Verhaeltnis
	n = mix(n, vec3(km), 1.0 - 1.0 / (1.0 + 0.035 * max(mx - km, 0.0)));                  // starkes Licht hellt auf, aber nur ein Stueck
	vec3 w = mix(je, n, smoothstep(0.45, 0.95, buntheit + 0.15 * smoothstep(1.2, 3.5, mx)) * smoothstep(0.3, 1.4, mx)); // Putz und Schnee in der Sonne duerfen cremig werden, Leuchtendes nicht
	vec3 a = inOk(c / mx), b = inOk(w), k = inOk(je); float cb = length(b.yz) + 1e-6; vec2 da = a.yz / (length(a.yz) + 1e-6), dk = k.yz / (length(k.yz) + 1e-6);
	vec2 d = normalize(mix(da, dk, 0.12 + 0.23 * smoothstep(0.35, 0.85, da.y) + 0.30 * smoothstep(0.90, 0.98, da.y)) + 1e-7); // Farbton der Quelle; Glut darf ein Stueck ins Goldene wandern, Gold ins Helle
	vec3 r = ausOk(vec3(b.x, d * cb * (1.18 - 0.18 * smoothstep(0.12, 0.30, cb)))); float pk = spitze(w), hi = spitze(r);
	r *= 1.0 + (min(pk / max(hi, 1e-6), 1.5) - 1.0) * smoothstep(0.25, 0.60, pk);         // Glanz nicht verlieren
	float l = clamp(hell(r), 0.0, 1.0); hi = spitze(r); float lo = boden(r); r = l + (r - l) * min(hi > 1.0 ? (1.0 - l) / (hi - l) : 1.0, lo < 0.0 ? l / max(l - lo, 1e-6) : 1.0); return clamp(r, 0.0, 1.0);
}
vec3 anzeige(vec3 c) { return pow(clamp(c, 0.0, 1.0), vec3(0.45454545)); }

// Umkehrbare Stauchung fuer Mittelwerte: ein heller Bildpunkt ueberstrahlt seine Nachbarn nicht
vec3 stauche(vec3 c) { return c / (1.0 + spitze(c)); }
vec3 entstauche(vec3 c) { return c / max(1.0 - spitze(c), 0.004); }
vec3 yco(vec3 c) { return vec3(0.25 * c.r + 0.5 * c.g + 0.25 * c.b, 0.5 * (c.r - c.b), 0.5 * c.g - 0.25 * (c.r + c.b)); }
vec3 ycoUm(vec3 y) { float t = y.x - y.z; return vec3(t + y.y, y.x + y.z, t - y.y); }
