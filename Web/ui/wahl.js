// Einstellungen, die nur der Browser braucht: Bild im Einzelnen, Zeichen des Controllers, Lage der Fingerknoepfe. Alles andere steht im Kern (Options.cpp).
//   guete(stufe, GUETE)  Felder fuer den Zeichner (Web/bild/kette.js): die Stufe, darueber was von Hand gewaehlt ist
//   wuensche(nach)       B.teile.nach.wunsch: wirkt sofort, ohne den Zeichner neu zu bauen
//   bei(art, tun)        'guete' (Zeichner neu bauen), 'wunsch', 'zeichen', 'finger'
const LADE = 'aetheria.anzeige', NEU = () => ({ bild: {}, zeichen: 'auto', finger: { groesse: 1, deck: 1, lage: {} } });
export const EINZELN = [ // art: guete baut den Zeichner neu, wunsch wirkt gleich. Der erste Wert ist immer die Stufe selbst
	{ id: 'massstab', art: 'guete', name: 'Auflösung', unter: 'Weniger Bildpunkte rechnen, das Bild wird weicher und schneller.', werte: [['Wie die Stufe'], ['66 %', .66], ['80 %', .8], ['100 %', 1]] },
	{ id: 'schatten', art: 'guete', name: 'Schatten', unter: 'Wie scharf Bäume und Häuser ihre Schatten werfen.', werte: [['Wie die Stufe'], ['Weich', 1536], ['Klar', 3072], ['Scharf', 4096]] },
	{ id: 'ao', art: 'guete', name: 'Schatten in Winkeln', unter: 'Dunkelt Ecken, Ritzen und den Boden unter Dingen ab.', werte: [['Wie die Stufe'], ['Aus', false], ['An', true]] },
	{ id: 'gras', art: 'guete', name: 'Gras und Blumen', unter: 'Wie dicht die Wiesen stehen.', werte: [['Wie die Stufe'], ['Licht', .3], ['Mittel', .6], ['Dicht', 1]] },
	{ id: 'weite', art: 'guete', name: 'Fernsicht', unter: 'Wie weit entfernte Wälder jeden Ast behalten.', werte: [['Wie die Stufe'], ['Nah', .5], ['Mittel', .75], ['Weit', 1]] },
	{ id: 'haare', art: 'guete', name: 'Fell', unter: 'Einzelne Haare bei Tieren und Hütern statt einer glatten Haut.', werte: [['Wie die Stufe'], ['Glatt', 0], ['Mittel', .5], ['Dicht', 1]] },
	{ id: 'lichthof', art: 'wunsch', name: 'Leuchten', unter: 'Ein Schimmer um Sonne, Laternen und Klingen.', werte: [['An', 1], ['Schwach', .5], ['Aus', 0]] },
	{ id: 'felder', art: 'wunsch', name: 'Unscharfer Hintergrund', unter: 'In Gesprächen und bei Ausblicken wie durch eine Kamera.', werte: [['An', true], ['Aus', false]] },
];
const lies = () => { const n = NEU(); try { const w = JSON.parse(localStorage.getItem(LADE) ?? 'null'); if (w && typeof w === 'object') { for (const e of EINZELN) if (e.werte.some(q => q.length > 1 && q[1] === w.bild?.[e.id])) n.bild[e.id] = w.bild[e.id]; if (['auto', 'xbox', 'ps'].includes(w.zeichen)) n.zeichen = w.zeichen; const f = w.finger ?? {}, zahl = (x, a, b, s) => Number.isFinite(x) ? Math.min(b, Math.max(a, x)) : s; n.finger.groesse = zahl(f.groesse, .8, 1.4, 1); n.finger.deck = zahl(f.deck, .3, 1, 1); for (const [k, l] of Object.entries(f.lage ?? {})) if (Array.isArray(l) && l.every(Number.isFinite)) n.finger.lage[k] = l.slice(0, 2); } } catch { /* unlesbar oder gesperrt: Vorgaben */ } return n; };
export const wahl = lies(); const hoerer = new Set(), sichere = () => { try { localStorage.setItem(LADE, JSON.stringify(wahl)); } catch { /* gesperrt: gilt bis zum Schliessen */ } }, melde = art => { sichere(); for (const [a, f] of hoerer) if (a === art) try { f(wahl); } catch (e) { console.error(e); } };
export function bei(art, tun) { const e = [art, tun]; hoerer.add(e); return () => hoerer.delete(e); }

export function setzeBild(id, wert) { const e = EINZELN.find(q => q.id === id); if (wert === undefined || wert === e.werte[0][1]) delete wahl.bild[id]; else wahl.bild[id] = wert; melde(e.art); }
export const eigenes = () => Object.keys(wahl.bild).length > 0;
export function alleBilder() { const war = EINZELN.filter(e => e.id in wahl.bild); wahl.bild = {}; for (const a of new Set(war.map(e => e.art))) melde(a); }
export function guete(stufe, GUETE) { const g = { ...GUETE[stufe] }; for (const e of EINZELN) if (e.art === 'guete' && e.id in wahl.bild) g[e.id] = wahl.bild[e.id]; return g; }
export function wuensche(nach) { if (!nach?.wunsch) return; for (const e of EINZELN) if (e.art === 'wunsch') nach.wunsch[e.id] = wahl.bild[e.id] ?? e.werte[0][1]; }

export function setzeZeichen(z) { wahl.zeichen = z; melde('zeichen'); }
/** Welche Knopfzeichen gelten: nach Wahl, sonst nach dem Controller, der sich meldet */
export function zeichensatz() { if (wahl.zeichen !== 'auto') return wahl.zeichen; const p = [...(globalThis.navigator?.getGamepads?.() ?? [])].find(q => q?.connected); return p && /054c|dualse|dualsh|playstation|wireless controller/i.test(p.id) ? 'ps' : 'xbox'; }

// Fingerknoepfe: die Anzeige (.griff, .kunst, .klein mit data-tu) und Web/finger.js (button mit data-taste) legen sie, hier kommen nur Verschiebung, Groesse und Deckkraft dazu. Lage in Hundertsteln der kuerzeren Bildseite, damit sie auf jedes Geraet passt
export const KNOEPFE = '.hud.finger [data-tu], .finger:not(.hud) button[data-taste]', knopfname = b => b.dataset.tu ?? `${b.dataset.taste}|${b.dataset.wann ?? ''}`;
let blatt = null;
export function richteFinger() {
	const f = wahl.finger, L = f.groesse === 1 ? [] : [`${KNOEPFE}{scale:${f.groesse}}`]; if (f.deck < 1) L.push(`.hud.finger:not(.liegt)>:is(.griffe,.hand),.finger:not(.hud)>:is(button,.stock){opacity:${f.deck}}`);
	for (const [k, [x, y]] of Object.entries(f.lage)) { const [t, w] = k.split('|'); if (/^[\w.]+$/.test(t) && /^\w*$/.test(w ?? '')) L.push(`${w === undefined ? `.hud.finger [data-tu="${t}"]` : `.finger:not(.hud) button[data-taste="${t}"][data-wann="${w}"]`}{translate:${x.toFixed(2)}vmin ${y.toFixed(2)}vmin}`); }
	if (!blatt) document.head.append(blatt = document.createElement('style')); blatt.textContent = L.join('\n');
}
export function setzeFinger(o) { Object.assign(wahl.finger, o); richteFinger(); melde('finger'); }
if (typeof document !== 'undefined') richteFinger();
