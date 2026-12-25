// Grundfassung Himmel: zwei Tafeln (Spiegelung, Dunst) alle vier Bilder, Hintergrund voll gerechnet, nur wo nichts davor steht
export default function himmel(B) {
	const { THREE, u } = B; let a, b, mA, mB, mG; Object.assign(u, { uHimmelTafel: { value: null }, uDunstTafel: { value: null } });
	const ziel = () => { const t = B.bild(512, 256); t.texture.wrapS = THREE.RepeatWrapping; return t; };
	return {
		name: 'himmel',
		async laden(melde) {
			a = ziel(); b = ziel(); u.uHimmelTafel.value = a.texture; u.uDunstTafel.value = b.texture; const kopf = '#include <rauschen>\n#include <AeSkyValley>\n#include <AeSkyHeaven>\n#include <AeSkyAbyss>\n#include <AeSky>\nvec3 richtung(vec2 uv) { float a = (uv.x - 0.5) * 6.2831853, h = uv.y * 2.0 - 1.0; h = clamp(h * abs(h), -1.0, 1.0); return vec3(vec2(cos(a), sin(a)) * sqrt(max(0.0, 1.0 - h * h)), h); }\n';
			mA = B.stoff({ name: 'himmelstafel', mischung: 'voll', farbe: kopf + 'void main() { o = vec4(min(AeSky(richtung(q), uSonne, uZeit, uWolken, uNacht, uWelt), vec3(8.0)), 1.0); }' });
			mB = B.stoff({ name: 'dunsttafel', mischung: 'voll', farbe: kopf + 'void main() { o = vec4(min(AeSky(richtung(q), uSonne, uZeit, uWolken, uNacht, vec4(uWelt.x, 0.0, 0.0, 0.0)), vec3(8.0)), 1.0); }' });
			mG = B.stoff({ name: 'himmel', mischung: 'fest', voll: true, tiefe: 'lesen', farbe: '#include <himmel>\nvoid main() { oFarbe = vec4(himmelVoll(normalize(strahl(q))), 1.0); oGeo = vec4(0.5, 0.5, 0.0, 0.0);\n#ifdef TEMPO\n oTempo = vec2(0.0);\n#endif\n }' });
			await B.uebersetze([mA, mB, mG], melde);
		},
		tafel(F) { if (F.nr % 4 === 1 || F.sprung) { B.quad(mA, a); B.quad(mB, b); } },
		hintergrund() { B.quad(mG); },
		frei() { a?.dispose(); b?.dispose(); },
	};
}
