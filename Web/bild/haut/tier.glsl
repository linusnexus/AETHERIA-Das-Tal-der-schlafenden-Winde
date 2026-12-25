#define SKIN_DUAL
void look(inout Surf s, in SkinIn i) { // arg.x Herzschlag 0..1
	if (i.look == 2) { float nv = satt(dot(i.n, i.v)); s.c = ton(0x2a1a08); s.glut = vec3(1.0, 0.55, 0.12) * (0.4 + 1.2 * i.arg.x) * (0.4 + 0.8 * nv); return; }
	s.c = ton(0x5a4632); stoffRinde(s, i, vec3(0.0, 0.0, 1.0), 0.06, 0.5);
	s.c = mix(s.c, ton(0x4c6a34), stufe(0.52, 0.66, wolke(i.p * 1.6).w) * satt(i.pn.z + 0.4) * 0.7); // Moos, wo Regen liegt
}
