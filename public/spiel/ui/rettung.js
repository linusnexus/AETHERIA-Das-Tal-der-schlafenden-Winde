// Ein Stand, der sich nicht sichern liess, bleibt hier liegen, bis er auf der Platte oder in einer Datei ist. Anschluss.js legt ihn ab, die Pause bietet ihn an.
import * as S from '../speicher.js';
let offen = null; export const liegt = () => offen;
/** Wahr beim ersten Mal in einer Reihe: nur dann einen Hinweis zeigen */
export function misslungen(platz, fehler, text) { if (!S.PLAETZE.includes(platz) || !text) return false; const erst = !offen; offen = { platz, text, grund: fehler.message, zeit: Date.now() }; return erst; }
export function alsDatei() { if (!offen) return ''; let k = null; try { k = S.karteVon(offen.text); } catch { /* ohne Ort im Namen */ } const n = S.dateiname(k, offen.zeit); S.herunter(n, offen.text); offen = null; return n; }
S.bei('gesichert', ({ platz }) => { if (S.PLAETZE.includes(platz)) offen = null; });
