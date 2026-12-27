// Baumodus: Leiste mit allem, was sich bauen laesst, dem Satz zur Stelle und den Tasten. Daten «bauen» aus uiBild (Private/ViewBauen.cpp). Gerechnet wird im Kern.
// Mit den Fingern liegt sie oben (unten sind die Daumen, siehe finger.js) und Antippen waehlt.
import { el, schreibe, klasse, taste, zeichen } from './bausteine.js';
import { stil } from './stil.js';

export default function bauleiste({ E, befehl, klang }) {
  let T = null, art = '', wahl = -1; const TASTEN = [['benutzen', 'Setzen'], ['kraft.vor', 'Nächstes'], ['drehen', 'Drehen'], ['gleiter', 'Farbe', 'haus'], ['kompass', '', 'haus'], ['entfernen', '', 'weg'], ['undo', 'Rückgängig'], ['bauen', 'Fertig']];
  function baue() { stil('bauen.css'); T = { e: el('section.bauleiste', { 'aria-label': 'Bauen' }), liste: el('div.bauwahl'), satz: el('p.bausatz', { role: 'status' }), vorrat: el('span.bauvorrat'), schere: el('p.bauschere'), tasten: {} }; const f = el('footer.bautasten', TASTEN.map(([t, n]) => { const w = el('span'), k = el('span.t', taste(':' + t), w); schreibe(w, n); T.tasten[t] = { k, w }; return k; })); T.e.append(T.liste, el('div.bauzeile', T.satz, T.vorrat), f); E.append(T.e, T.schere); new ResizeObserver(mitte).observe(T.liste); }
  const mitte = () => { const b = T.liste.children[wahl]; if (b) T.liste.scrollLeft = b.offsetLeft - (T.liste.clientWidth - b.offsetWidth) / 2; }; // auch wenn das Blatt erst nach dem ersten Bild geladen ist
  function zeig(d) {
    if (!d) { if (T) { klasse(T.e, 'da', false); klasse(T.schere, 'da', false); } return; } if (!T) baue(); klasse(T.e, 'da', true);
    const neu = JSON.stringify(d.liste); if (neu !== art) { art = neu; wahl = -1; T.liste.replaceChildren(...d.liste.map((q, i) => { const b = el('button.bauding' + (q.k ? '' : '.fehlt'), { type: 'button', tabindex: -1 }, el('b', q.n), el('small', q.l ? `${q.l} im Lager` : q.p)); b.addEventListener('click', () => { klang('ui.waehlen'); befehl('bauen.wahl', String(i)); }); return b; })); }
    if (wahl !== d.w) { const a = T.liste.children[wahl], b = T.liste.children[d.w]; if (a) klasse(a, 'an', false); if (b) klasse(b, 'an', true); wahl = d.w; mitte(); }
    schreibe(T.satz, d.s); klasse(T.satz, 'geht', d.ok); schreibe(T.vorrat, `Vorrat: ${d.v[0]} Bretter, ${d.v[1]} Garn`); klasse(T.e, 'haus', d.haus); klasse(T.e, 'weg', !!d.weg); schreibe(T.tasten.kompass.w, ['Vor der Tür stehen', 'Im Raum stehen', 'Von oben planen'][d.sicht] || ''); schreibe(T.tasten.entfernen.w, d.weg || ''); schreibe(T.schere, 'Schere: ' + (d.weg || '')); klasse(T.schere, 'da', !!d.weg);
  }
  return { zeig, haelt: () => !!T && T.e._k.da };
}
