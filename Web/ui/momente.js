// Grosse Momente ueber dem Bild: nie zwei zugleich, zwei bis vier Sekunden. Im laufenden Spiel laufen sie aus, denn dort ist jeder Klick ein Hieb.
// Wegtippen (Eingabe, Esc, Maus, Finger) geht nur ueber einer offenen Seite oder wenn der Moment haelt, und erst, wenn er fertig aufgebaut ist.
//   ui.moment({ art: 'sieg', titel, text, … })     Arten stehen in ARTEN; neue mit momentart(name, { dauer, haelt, fertig(e, t), bau(e, m, hilfe), takt(e, t, m) })
//   sofort: draengelt sich vor, der unterbrochene und die wartenden kommen danach. allein: verwirft alles andere (Niederlage)
//   Solange jemand spricht oder eine Antwort erwartet, warten alle ausser sofort und allein: sie laegen ueber den Worten und schluckten die Taste
//   haelt: wahr nimmt der Figur die Eingaben, bis der Moment vorbei ist
import * as B from './bausteine.js';
import { webschrift, webstuhl, SCHWALBE } from './gewebe.js';
const { el } = B, ARTEN = {};
export const momentart = (name, art) => { ARTEN[name] = art; };

export default function momente({ E, opt, klang, haus, seite = () => false, spricht = () => false }) {
  const reihe = []; let m = null, wurzel = null, t = 0, art = null, stillT = 9; // so lange ist es schon still; zwischen zwei Saetzen faengt nichts an
  function naechster() { if (reihe.length && !reihe[0].sofort && !reihe[0].allein && (stillT < .8 || spricht())) return; m = reihe.shift() || null; if (!m) return; art = ARTEN[m.art] || ARTEN.gross; t = 0; wurzel = el('div.moment.' + (ARTEN[m.art] ? m.art : 'gross')); art.bau(wurzel, m, { opt, klang, haus }); E.append(wurzel); m.dauer = m.dauer || (typeof art.dauer === 'function' ? art.dauer(m) : art.dauer) || 3; if (m.klang !== '') klang(m.klang || art.klang || 'ui.moment'); }
  function weg() { if (!wurzel) return; const w = wurzel; w.classList.add('weg'); setTimeout(() => w.remove(), opt.ruhig ? 0 : 420); wurzel = m = null; }
  return {
    neu(q) { if (q.allein) { reihe.length = 0; weg(); } else if (q.sofort && m && !m.sofort) { if (t < m.dauer * .7) reihe.unshift(m); /* sonst war er zu lesen */ weg(); } if (q.sofort) { const i = reihe.findIndex(r => !r.sofort); reihe.splice(i < 0 ? reihe.length : i, 0, q); } else reihe.push(q); if (!m) naechster(); },
    weiter() { if (m && (art.haelt || seite()) && (art.fertig ? art.fertig(wurzel, t) : t > .5)) weg(); }, get offen() { return !!m; }, get faengt() { return !!m && !!art.haelt; }, get art() { return m ? m.art : ''; },
    takt(dt) { stillT = spricht() ? 0 : stillT + dt; if (!m) { if (reihe.length) naechster(); return; } t += dt; if (art.takt) art.takt(wurzel, t, m, dt, opt); if (t > m.dauer) weg(); },
  };
}

// ------------------------------------------------------------------ Meilenstein: Pinselzug, Titel, ein Satz
ARTEN.gross = { dauer: m => 3.2 + ((m.titel || '').length + (m.text || '').length) * .034, bau(e, m) { e.append(el('div.zug'), el('h1', m.titel || ''), m.text ? el('p', m.text) : ''); } };

// ------------------------------------------------------------------ Sieg: das Siegerband webt sich quer durchs Bild
const mische = (m, i) => m.farben && m.farben[i] || ['#0c1a22', '#1d3a48', '#f0c25a', '#fdeab8'][i];
ARTEN.sieg = {
  dauer: 4.4, klang: 'ui.sieg', fertig: e => e._stuhl.fertig,
  bau(e, m) {
    const H = 31, schrift = webschrift(m.band || 'Besiegt', { hoch: 24, rand: 6 }), top = (H - schrift.length) >> 1, seite = 72, b = schrift[0].length + seite * 2, Z = [], vogel = SCHWALBE;
    for (let j = 0; j < H; ++j) { let z = ''; for (let i = 0; i < b; ++i) { const s = j >= top && j < top + schrift.length && i >= seite && i < b - seite ? schrift[j - top][i - seite] : '.'; if (s === 'o') { z += 'o'; continue; } const k = Math.min(j, H - 1 - j); if (k < 3) { z += k === 1 ? (i % 6 < 4 ? 'r' : 'd') : 'd'; continue; } if (k === 4) { z += i % 4 < 2 ? 'l' : '.'; continue; } const r = i < seite ? seite - 1 - i : i >= b - seite ? i - (b - seite) : -1; if (r >= 0) { const q = (r - 5) % 22, in2 = r >= 5 && r < 71, dx = Math.abs(q - 11), dy = Math.abs(j - 15), v = dx + dy; if (in2 && v < 10 && v > 7) { z += 'l'; continue; } if (in2 && dx <= 4 && j - 12 >= 0 && j - 12 < 7 && vogel[j - 12][q - 7] === 'o') { z += 'w'; continue; } } z += '.'; } Z.push(z); }
    const stuhl = webstuhl(Z, { '.': mische(m, 1), d: mische(m, 0), l: mische(m, 2), o: mische(m, 3), w: '#fffaf0', r: '#d8452c' }, { stich: 6 }); e._stuhl = stuhl; e._schiff = el('i.schiffchen'); e.append(el('div.zug'), el('h1', m.titel || ''), el('div.band', el('i.franse.links'), stuhl.bild, el('i.franse.rechts'), e._schiff), el('p', m.text || ''), m.werte ? el('div.werte', m.werte.map(w => el('span', el('small', w[0]), el('b', w[1])))) : '');
  },
  takt(e, t, m, dt, opt) { const s = e._stuhl; if (s.fertig) return; const k = s.weiter(opt.ruhig ? 9999 : Math.max(1, Math.round(s.spalten * dt / 1.05))); e.style.setProperty('--web', k.toFixed(4)); if (s.fertig) e.classList.add('fertig'); },
};

// ------------------------------------------------------------------ Niederlage: der Faden reisst, das Licht geht aus
ARTEN.niederlage = {
  dauer: 3.4, klang: 'ui.niederlage', haelt: false,
  bau(e, m) { const NS = 'http://www.w3.org/2000/svg', s = document.createElementNS(NS, 'svg'); s.setAttribute('viewBox', '0 0 1000 200'); s.setAttribute('preserveAspectRatio', 'none'); for (const [k, d] of [['l', 'M0 92 C160 70 330 112 496 98 C499 97 500 100 497 103'], ['r', 'M1000 88 C840 116 660 74 504 98 C501 99 500 94 503 92']]) { const p = document.createElementNS(NS, 'path'); p.setAttribute('d', d); p.setAttribute('class', k); s.append(p); } e.append(el('div.dunkel'), s, el('h1', m.titel || 'Dein letztes Licht ist aus.'), el('p', m.text || 'Der Faden hält. Du wachst dort auf, wo es hell ist.')); },
};
