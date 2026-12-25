// Netze auf der Grafikkarte ohne Umweg ueber three-Kopien: eigene GL-Puffer, verzahnte Ecken, viele Bereiche in einem Aufruf (WEBGL_multi_draw).
// Haengt an zwei inneren Stellen von three 0.188 (isGLBufferAttribute an verzahnten Daten, isBatchedMesh fuer multi_draw). Beim Wechsel der Fassung zuerst hier pruefen.
export function netzwerk(B) {
	const { THREE, gl } = B; let bytes = 0;
	const N = {
		// Hochladen immer ueber COPY_WRITE_BUFFER: laesst das gebundene VAO in Ruhe, auch bei Indizes
		puffer(daten, oft = false) { const p = gl.createBuffer(); gl.bindBuffer(gl.COPY_WRITE_BUFFER, p); gl.bufferData(gl.COPY_WRITE_BUFFER, daten, oft ? gl.DYNAMIC_DRAW : gl.STATIC_DRAW); p.bytes = typeof daten === 'number' ? daten : daten.byteLength; bytes += p.bytes; return p; },
		// Indexpuffer muessen in WebGL zuerst als solche gebunden werden; das VAO von three bleibt dabei unberuehrt
		indexpuffer(daten, oft = false) { const p = gl.createBuffer(), vao = gl.getParameter(gl.VERTEX_ARRAY_BINDING); gl.bindVertexArray(null); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, p); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, daten, oft ? gl.DYNAMIC_DRAW : gl.STATIC_DRAW); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, null); gl.bindVertexArray(vao); p.bytes = typeof daten === 'number' ? daten : daten.byteLength; bytes += p.bytes; return p; },
		schreibe(p, ab, daten) { gl.bindBuffer(gl.COPY_WRITE_BUFFER, p); gl.bufferSubData(gl.COPY_WRITE_BUFFER, ab, daten); },
		loesche(p) { if (p) { gl.deleteBuffer(p); bytes -= p.bytes || 0; } },
		// Geometrie freigeben, ohne die geteilten GL-Puffer mitzuloeschen (geometry.dispose() allein wuerde das tun). Puffer danach selbst mit loesche
		frei(geo) { geo.index = null; geo.attributes = {}; geo.dispose(); },
		belegt: () => bytes,
		// Sicht auf einen verzahnten Puffer: ART gl.FLOAT | gl.BYTE | gl.UNSIGNED_BYTE | gl.SHORT | gl.UNSIGNED_SHORT, schritt in Bytes; je Instanz, wenn jeInstanz > 0
		sicht(p, art, schritt, zahl, jeInstanz = 0) { const e = { [gl.FLOAT]: 4, [gl.UNSIGNED_INT]: 4, [gl.INT]: 4, [gl.SHORT]: 2, [gl.UNSIGNED_SHORT]: 2, [gl.HALF_FLOAT]: 2 }[art] ?? 1, d = jeInstanz ? new THREE.InstancedInterleavedBuffer(new Float32Array(0), schritt / e, jeInstanz) : new THREE.InterleavedBuffer(new Float32Array(0), schritt / e); return Object.assign(d, { isGLBufferAttribute: true, buffer: p, type: art, elementSize: e, count: zahl, version: 1 }); },
		feld(s, zahl, abByte, normiert = false) { return new THREE.InterleavedBufferAttribute(s, zahl, abByte / s.elementSize, normiert); },
		// 28 Byte: Ort, uv, Normale, Farbe (Welt aus dem Kern, FluxV)
		ecken28(geo, p, n) { const f = N.sicht(p, gl.FLOAT, 28, n), b = N.sicht(p, gl.BYTE, 28, n), u = N.sicht(p, gl.UNSIGNED_BYTE, 28, n); geo.setAttribute('position', N.feld(f, 3, 0)); geo.setAttribute('uv', N.feld(f, 2, 12)); geo.setAttribute('nrm', N.feld(b, 4, 20, true)); geo.setAttribute('col', N.feld(u, 4, 24, true)); return geo; },
		index(geo, p, n, klein = false) { geo.setIndex(new THREE.GLBufferAttribute(p, klein ? gl.UNSIGNED_SHORT : gl.UNSIGNED_INT, 1, klein ? 2 : 4, n)); return geo; },
		// Netz ohne eigene Lage. Teile sieben selbst (F.sicht), three siebt nicht
		netz(geo, stoff) { const o = new THREE.Mesh(geo, stoff); o.frustumCulled = false; o.matrixAutoUpdate = o.matrixWorldAutoUpdate = false; return o; },
		szene(...kinder) { const s = new THREE.Scene(); s.matrixAutoUpdate = s.matrixWorldAutoUpdate = false; if (kinder.length) s.add(...kinder); return s; },
		// Viele Bereiche eines Puffers in einem Aufruf: r.leer(); r.nimm(ersterIndex, zahl); ... r.fertig()
		reihe(geo, stoff, platz = 64, elementBytes = 4) {
			const o = N.netz(geo, stoff); o.isBatchedMesh = true; o._colorsTexture = o._matricesTexture = o._indirectTexture = o._multiDrawInstances = null; o._multiDrawStarts = new Int32Array(platz); o._multiDrawCounts = new Int32Array(platz); o._multiDrawCount = 0; o.dreiecke = 0;
			o.leer = () => { o._multiDrawCount = 0; o.dreiecke = 0; };
			o.nimm = (ab, zahl) => { let k = o._multiDrawCount; const s = o._multiDrawStarts, c = o._multiDrawCounts; if (k && s[k - 1] + c[k - 1] * elementBytes === ab * elementBytes) c[k - 1] += zahl; else { if (k === s.length) { const S = new Int32Array(k * 2), C = new Int32Array(k * 2); S.set(s); C.set(c); o._multiDrawStarts = S; o._multiDrawCounts = C; } o._multiDrawStarts[k] = ab * elementBytes; o._multiDrawCounts[k] = zahl; o._multiDrawCount = k + 1; } o.dreiecke += zahl / 3; };
			o.fertig = () => { o.visible = o._multiDrawCount > 0; return o.visible; }; return o;
		},
	};
	return N;
}
