// Eigene Formatdatei einer Seite nachladen, einmal. Gibt ein Versprechen, das nach dem Laden erfuellt ist
const da = new Map();
export function stil(datei) { if (!da.has(datei)) da.set(datei, new Promise(ja => { const l = document.createElement('link'); l.rel = 'stylesheet'; l.href = new URL(datei, import.meta.url); l.onload = l.onerror = ja; document.head.append(l); })); return da.get(datei); }
export const geladen = () => Promise.all(da.values()); // alles bisher Verlangte ist da
