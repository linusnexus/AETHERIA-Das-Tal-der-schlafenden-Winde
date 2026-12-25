// Ein Zug zeichnet viele gleiche Pflanzen in einem Aufruf je Stoff. Je Bild werden die sichtbaren Standorte hintereinander kopiert und einmal hochgeladen.
// Drei Puffer im Kreis: die Karte liest noch aus dem vorigen, waehrend der naechste gefuellt wird.
// Geometrie loslassen, ohne die geteilten Puffer mitzunehmen: three loescht sonst alles, was an ihr haengt
export function loslassen(g) { g.index = null; g.attributes = {}; g.dispose(); }
export function zug(B, byte, teile, namen) { // teile: [{ felder(geo), index: Puffer, klein, ab, zahl, stoff }]; namen: (geo, puffer, platz) => Felder je Standort anlegen
	const { THREE } = B, N = B.netze; let platz = 0, n = 0, k = 0, daten = new Uint8Array(0), worte = new Uint32Array(0), ring = [];
	const netze = teile.map(t => { const o = N.netz(new THREE.InstancedBufferGeometry(), t.stoff); o.visible = false; o.name = t.name || ''; return o; });
	const bau = () => { const p = N.puffer(platz * byte, true); return { p, geos: teile.map(t => { const g = new THREE.InstancedBufferGeometry(); t.felder(g); namen(g, p, platz); N.index(g, t.index, t.ab + t.zahl, t.klein); g.setDrawRange(t.ab, t.zahl); return g; }) }; };
	const frei = () => { for (const r of ring) { N.loesche(r.p); for (const g of r.geos) loslassen(g); } ring = []; };
	const Z = { netze, byte, get n() { return n; }, dreiecke: 0, get worte() { return worte; },
		platz(z) { if (z <= platz) return; platz = Math.max(64, Math.ceil(z * 1.3 / 64) * 64); const d = new Uint8Array(platz * byte); d.set(daten.subarray(0, n * byte)); daten = d; worte = new Uint32Array(d.buffer); frei(); },
		leer() { n = 0; }, nimm(q, ab, zahl) { if (zahl <= 0) return; if (n + zahl > platz) Z.platz(n + zahl); daten.set(q.subarray(ab * byte, (ab + zahl) * byte), n * byte); n += zahl; },
		eins() { if (n + 1 > platz) Z.platz(n + 1); return n++ * (byte >> 2); }, // Stelle in worte fuer einen Standort
		fertig() { const da = n > 0; if (da) { if (!ring.length) ring = [bau(), bau(), bau()]; k = (k + 1) % 3; const r = ring[k]; N.schreibe(r.p, 0, daten.subarray(0, n * byte)); netze.forEach((o, j) => { o.geometry = r.geos[j]; o.geometry.instanceCount = n; }); } Z.dreiecke = 0; netze.forEach((o, j) => { o.visible = da && teile[j].zahl > 0; if (o.visible) Z.dreiecke += n * teile[j].zahl / 3; }); return da; },
		frei() { frei(); for (const o of netze) loslassen(o.geometry); } };
	return Z;
}
