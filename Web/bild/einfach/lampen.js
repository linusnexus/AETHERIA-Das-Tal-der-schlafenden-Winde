// Grundfassung Lampen: die 24 naechsten von festen und bewegten Lichtern
export default function lampen(B) {
	const { THREE, u } = B, V4 = () => new THREE.Vector4(); Object.assign(u, { uLampenP: { value: Array.from({ length: 24 }, V4) }, uLampenC: { value: Array.from({ length: 24 }, V4) }, uLampenN: { value: 0 } }); const alle = [];
	return { name: 'lampen', bild(F) {
		const e = F.kopf.eye, n = F.kopf.night[0], auf = u.uWelt.value.w; alle.length = 0; const nimm = (x, y, z, r, g, b, R, k, art) => { if (art === 1 && n <= .25 && !B.quelle.lampenAn) return; k *= 2.6 * (z < 326 || z > 374 || Math.hypot(x - 372, y - 98) > 24 ? 1 : .1 + .9 * Math.min(1, Math.max(0, auf - 2))) * (art ? Math.max(.42, n) : 1); alle.push({ x, y, z, R, r: r * k, g: g * k, b: b * k, d: Math.hypot(x - e[0], y - e[1], z - e[2]) }); };
		for (const l of B.quelle.lampenFest) nimm(...l); for (const l of B.quelle.lampenJetzt ?? []) nimm(...l); const L = F.liste('lamp'); for (let i = 0; i < L.n; i++) { const o = i * L.stride >> 2, f = L.f32; nimm(f[o], f[o + 1], f[o + 2], f[o + 4], f[o + 5], f[o + 6], f[o + 3], f[o + 7], f[o + 9]); }
		alle.sort((a, b) => a.d - b.d); const z = Math.min(24, alle.length); u.uLampenN.value = z; for (let i = 0; i < z; i++) { const l = alle[i]; u.uLampenP.value[i].set(l.x, l.y, l.z, l.R); u.uLampenC.value[i].set(l.r, l.g, l.b, 0); }
	} };
}
