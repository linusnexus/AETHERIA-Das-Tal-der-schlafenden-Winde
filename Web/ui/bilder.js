// Bilder der Gegenstaende: einmal aufgenommen, danach aus dem Vorrat. Wer keines hat, behaelt sein Tuschezeichen.
let nimm = null; const da = new Map(), wartet = new Map();
export function bilderQuelle(f) { nimm = f; for (const look of wartet.keys()) hole(look); } // f(look) => Promise<Adresse | ''>
export function gegenstand(look, ruf) { if (!look) return ruf(''); if (da.has(look)) return ruf(da.get(look)); if (!wartet.has(look)) wartet.set(look, []); wartet.get(look).push(ruf); if (nimm) hole(look); }
const laeuft = new Set();
async function hole(look) { if (laeuft.has(look)) return; laeuft.add(look); let url = ''; try { url = await nimm(look) || ''; } catch (f) { console.warn('Bild fehlt: ' + look, f); } da.set(look, url); laeuft.delete(look); const r = wartet.get(look) || []; wartet.delete(look); for (const f of r) f(url); }
