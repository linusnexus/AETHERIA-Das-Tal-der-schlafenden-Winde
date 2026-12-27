// Tiere: Fell, Gefieder, Lider. Netz aus peltSkin (Kern), Fassungen: 0 Karten nach FurUv, 1 Haut unter dem Fell, 2 Lider, 3 Haut unter dem Gefieder
// arg: x Lidschluss 0..1, y gestraeubt 0..1, z mittlere Haarlaenge in Metern
#define SKIN_LOCH
#define SKIN_DUAL
#define SKIN_LIFT
#define SKIN_FELL 2
vec3 strich(vec3 n, vec2 uv) { const vec3 B = vec3(-0.94386, 0.0, -0.33035); vec3 a = normalize(B - n * dot(B, n)), b = cross(n, a), f = a * uv.x + b * uv.y; float l = length(uv); return l > 1e-5 ? f / l : a; } // Gegenstueck zu peltStroke im Kern
vec4 fell(vec3 p, vec3 n, vec4 c, vec2 uv, int fassung) { if (fassung != 1) return vec4(0.0); float auf = hautArg.y; vec3 s = strich(n, uv); return vec4(s * (1.0 - 0.75 * auf), min(length(uv), 0.35) * (0.62 + 0.55 * auf)); }
#ifdef ECKEN
vec3 lift(vec3 p, vec3 n, vec4 c, int fassung, vec4 arg, float zeit) { if (fassung == 0 && uv.x < 2.0 && fract((uv.y + 2.0) * 0.25) > 0.5) p += n * (arg.z * 0.62 * arg.y); return p; } // Spitzen der Bueschel stehen auf
#endif
void look(inout Surf s, in SkinIn i) {
	if (i.look == 0) { stoffFellkarte(s, i); return; }
	if (i.look == 2) { vec4 k = korn(i.p * 220.0); s.c *= mix(i.uv.x, 1.0, stufe(0.15, 0.9, i.arg.x)) * (0.86 + 0.28 * k.w); s.rau = mix(0.34, 0.8, i.arg.x); s.fell = i.arg.x; s.haut = 0.2; return; }
	float len = length(i.uv); vec3 st = strich(i.pn, i.uv); if (i.look == 3) { stoffFedern(s, i, st, max(0.016, len * 0.34), 0.1); return; }
	if (len < 0.002) { vec4 k = korn(i.p * 160.0); s.c *= 0.82 + 0.36 * k.w; hub(s, i, richt(k.x) * 0.10 * feld(i, 0.006)); s.rau = 0.62; s.haut = 0.35; s.fell = 0.4; return; } // kahle Haut: Ballen, Nasenruecken
	stoffFell(s, i, st, max(0.009, len * 0.55), 0.10 + 0.25 * i.arg.y);
}
