// Boden in Stuecken: ein Programm mit den Boeden aller Gebiete ist unter Windows nicht zu gebrauchen (FXC rechnet daran Minuten, siehe Docs/Web-Aufbau.md). Darum gibt es ein Grundprogramm
// fuer Tal, Himmel und Tiefe und je Gebiet eines, das nur seine eigenen Bildpunkte zeichnet (AE_GEBIET in Shaders/AetherSurface.ush). Das Grundprogramm steht vor dem ersten Bild; die anderen
// kommen nach, das naechste Gebiet zuerst, und bis dahin zeigt das Grundprogramm dort den schlichten Boden im Ton des Landes.
// Je Kachel steht fest, welche Gebiete darin vorkommen koennen: lieber eines zu viel (kostet einen Aufruf, der alles verwirft) als eines zu wenig (Loch im Boden).
const MITTEN = [[-640, 560], [-820, -20], [-600, -620], [20, -820], [600, 640], [-40, 820], [760, 40], [640, -600]]; // wie AeLand in AetherCommon.ush, Gebiet 1 bis 8
const SPIEL = 190, ASCHE = 7, ANZAHL = 10; // Spiel: so weit versetzt der Farbteil die Grenze hoechstens (zweimal die Summe seiner Verschiebungen, in m)
export const ZAHL_GEBIETE = ANZAHL;
const kern = (x, y, s) => { let h = Math.imul(x, 374761393) + Math.imul(y, 668265263) + Math.imul(s, 2246822519) >>> 0; h = Math.imul(h ^ (h >>> 13), 1274126177) >>> 0; h = (h ^ (h >>> 16)) >>> 0; return (h & 0xffffff) / 16777216; };
const rausch = (x, y, s) => { const i = Math.floor(x), j = Math.floor(y), w = f => f * f * f * (f * (f * 6 - 15) + 10), u = w(x - i), v = w(y - j), m = (a, b, t) => a + (b - a) * t; return m(m(kern(i, j, s), kern(i + 1, j, s), u), m(kern(i, j + 1, s), kern(i + 1, j + 1, s), u), v); };
const fbm = (x, y, s) => (rausch(x, y, s) * 2 - 1) * .66666667 + (rausch(x * 1.62 - y * 1.18, x * 1.18 + y * 1.62, s + 1) * 2 - 1) * .33333333;
export function landAbstaende(x, y) { const qx = x + 40 * fbm(x * .0052, y * .0052, 301), qy = y + 40 * fbm(x * .0052 + 9, y * .0052, 302); return MITTEN.map(([a, b]) => Math.hypot(qx - a, qy - b)); }
export function gebieteVon(v, nv) { // v: Ecken zu 28 Byte (Ort, uv, Normale, Farbe) -> { geb: moegliche Gebiete, grund: braucht das Grundprogramm auch, wenn alle Gebiete bereit sind }
	const f = new Float32Array(v.buffer, v.byteOffset, nv * 7), u8 = new Uint8Array(v.buffer, v.byteOffset, nv * 28), geb = new Set(), schon = new Set(); let grund = false;
	for (let k = 0; k < nv; k++) {
		const o = k * 7, u = f[o + 3]; if (!(u > 900)) { grund = true; continue; } const fest = Math.floor((u - 999.5) * .1); if (u - 1000 - 10 * Math.max(0, fest) > 1) geb.add(ASCHE);
		if (fest > 0) { if (fest > 1) geb.add(fest - 1); else grund = true; continue; } if (u8[k * 28 + 27] === 255) grund = true;
		const x = Math.round(f[o] / 10) * 10, y = Math.round(f[o + 1] / 10) * 10, s = x + ',' + y; if (schon.has(s)) continue; schon.add(s); const d = landAbstaende(x, y), a = Math.min(...d); d.forEach((e, i) => { if (e - a < SPIEL) geb.add(i + 1); });
	}
	return { geb: [...geb].filter(g => g >= 1 && g <= ANZAHL), grund };
}
export function gebiete(B) {
	const wunsch = new Map(), bereit = new Set(), offen = new Map(), u = B.u.uGebiete; let tot = false;
	const hole = g => { if (bereit.has(g)) return Promise.resolve(); let p = offen.get(g); if (!p) offen.set(g, p = B.uebersetze([B.weltstoff(0, { gebiet: g })]).then(() => { if (!tot) { bereit.add(g); u.value |= 1 << g; } }, e => { if (!B.gl.isContextLost()) B.fehler.push(`Boden ${g}: ${e.message}`); }).finally(() => offen.delete(g))); return p; };
	return {
		hole, bereit: g => bereit.has(g), stand: () => ({ bereit: [...bereit].sort((a, b) => a - b), offen: [...offen.keys()] }),
		naeher(geb, d) { for (const g of geb) if (!bereit.has(g) && d < (wunsch.get(g) ?? 1e9)) wunsch.set(g, d); },
		weiter() { if (!offen.size && wunsch.size) { let best = 0, w = 1e9; for (const [g, d] of wunsch) if (d < w) { best = g; w = d; } hole(best); } wunsch.clear(); }, // eines nach dem anderen: das Spiel laeuft schon
		alle: async (l = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]) => { await Promise.all(l.map(hole)); }, // fuer Bilder und Pruefungen
		zuege: teile => { const da = new Set(); for (const b of teile) for (const g of b.geb ?? []) if (bereit.has(g)) da.add(g); return [{ zweck: 'fest', stoff: B.weltstoff(0), nimmt: b => !b.geb || b.grund || b.geb.some(g => !bereit.has(g)) }, ...[...da].map(g => ({ zweck: 'fest.' + g, stoff: B.weltstoff(0, { gebiet: g }), nimmt: b => !!b.geb?.includes(g) }))]; },
		frei() { tot = true; },
	};
}
