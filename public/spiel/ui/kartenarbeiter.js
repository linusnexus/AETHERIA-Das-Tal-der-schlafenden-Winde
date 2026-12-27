// Kartenarbeiter: zeichnet Kacheln der Landkarte neben dem Spiel, damit das Bild nie stockt.
// Auftraege: {tu:'plan', blatt, x, y, zelle, nx, ny, see, h} einmal je Ort hinter einem Portal; {tu:'kachel', nr, blatt, z, x, y, kennt} Bekanntes als Text aus 0 1 2, leer: alles bekannt. Antwort: {nr, bild} oder {fehler}
const bereit = import(self.name || './karte.mjs') /* die Probeseite nennt einen anderen Ort */.then(m => m.default()).then(K => ({ K, bild: K._karteBild(), kennt: K._karteKennt() })); let alt = null;
bereit.then(() => postMessage({ bereit: true }), f => postMessage({ fehler: String(f && f.message || f) }));
onmessage = async e => {
  const a = e.data; let W; try { W = await bereit; } catch { return; } const { K } = W;
  if (a.tu === 'plan') { const p = K._karteHoehen(a.h.length) >> 2; for (let i = 0; i < a.h.length; ++i) K.HEAPF32[p + i] = a.h[i] < 0 ? -1e9 : a.h[i] / 5; K._kartePlan(a.blatt, a.x, a.y, a.zelle, a.nx, a.ny, a.see ?? -1e9); return; }
  if (a.kennt && a.kennt !== alt) { alt = a.kennt; for (let i = 0; i < alt.length; ++i) K.HEAPU8[W.kennt + i] = alt.charCodeAt(i) - 48; }
  K._karteKachel(a.blatt, a.z, a.x, a.y, a.kennt ? 0 : 1); const n = 256 * 256 * 4, d = new ImageData(new Uint8ClampedArray(K.HEAPU8.buffer, W.bild, n).slice(), 256, 256), bild = await createImageBitmap(d); postMessage({ nr: a.nr, bild }, [bild]);
};
