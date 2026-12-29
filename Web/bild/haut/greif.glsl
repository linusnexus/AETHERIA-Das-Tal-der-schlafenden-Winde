// Sonnengreif: hinten Loewenfell, vorne Gefieder, nackte Faenge, goldene Schwungfedern. Netz aus greifNetz (GreifBau.h im Kern)
// Fassungen: 0 Karten nach FurUv, 1 Haut darunter, 2 Lider. arg: x Lidschluss, y gestraeubt, z mittlere Haarlaenge, w Licht in den Schwungfedern 0..1
#define SKIN_LOCH
#define SKIN_DUAL
#define SKIN_LIFT
const vec3 SONNE = vec3(1.0, 0.62, 0.20);
vec3 strich(vec3 n, vec2 uv) { const vec3 B = vec3(-0.94386, 0.0, -0.33035); vec3 a = normalize(B - n * dot(B, n)), b = cross(n, a), f = a * uv.x + b * uv.y; float l = length(uv); return l > 1e-5 ? f / l : a; } // Gegenstueck zu peltStroke im Kern
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) { if (fassung == 0 && (uv.x < 2.0 || uv.x > 18.0) && fract((uv.y + 2.0) * 0.25) > 0.5) p += n * (arg.z * 0.5 * arg.y); return p; } // Spitzen stehen auf, wenn er sich straeubt
#endif
void look(inout Surf s, in SkinIn i) {
	if (i.look == 2) { vec4 k = korn(i.p * 120.0); s.c *= mix(i.uv.x, 1.0, stufe(0.15, 0.9, i.arg.x)) * (0.86 + 0.28 * k.w); s.rau = mix(0.34, 0.8, i.arg.x); s.fell = i.arg.x; s.haut = 0.2; return; }
	float nv = satt(dot(i.n, i.v));
	if (i.look == 0) { stoffFellkarte(s, i); float art = floor((i.uv.x + 2.0) * 0.25), saat = floor((i.uv.y + 2.0) * 0.25); if (art < 4.5) return; // Federn: Seidenglanz im Streiflicht, in den Schwungfedern Sonne im Schaft und in den Aesten
		s.schimmer += s.c * vec3(0.55, 0.40, 0.16) * pow(1.0 - nv, 2.0); s.durch = vec3(1.0, 0.72, 0.34); s.klar = max(s.klar, 0.35); if (saat < 5.5) return;
		float x = i.uv.x - art * 4.0, h = (i.uv.y - saat * 4.0) * 0.5 + 0.5, ast = 0.5 + 0.5 * sin((h * 34.0 - abs(x) * 6.0) * 6.2831), f = satt(1.0 - fwidth(h * 34.0) * 1.2), w = 0.75 + 0.25 * sin(i.zeit * 2.1 - h * 7.0 + i.p.y * 5.0);
		s.glut += SONNE * i.arg.w * w * (0.75 * stufe(0.14, 0.01, abs(x)) + mix(0.26, 0.52 * ast * ast, f) * stufe(0.10, 0.75, h) + 0.60 * stufe(0.72, 1.0, h)); return; }
	float len = length(i.uv); vec3 st = strich(i.pn, i.uv);
	if (len < 0.004) { bool fang = i.p.z < 0.32; if (fang) { stoffSchuppen(s, i, vec3(0.0, 0.0, -1.0), 0.020, 0.35); s.schimmer *= 0.4; return; } vec4 k = korn(i.p * 90.0); s.c *= 0.82 + 0.36 * k.w; hub(s, i, richt(k.x) * 0.10 * feld(i, 0.010)); s.rau = 0.6; s.haut = 0.35; s.fell = 0.4; return; } // Faenge geschuppt, sonst Wachshaut
	if (len > 0.034 || i.p.x > 0.36) { stoffFedern(s, i, st, max(0.020, len * 0.40), 0.12); s.schimmer += s.c * vec3(0.30, 0.20, 0.06) * pow(1.0 - nv, 2.0); return; }
	stoffFell(s, i, st, max(0.020, len * 0.9), 0.10 + 0.25 * i.arg.y);
}
