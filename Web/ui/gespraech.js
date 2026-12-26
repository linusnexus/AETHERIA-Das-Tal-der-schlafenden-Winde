// Frage am Ende einer Szene. Das Bild dahinter bleibt sichtbar, denn man steht den Leuten gegenueber. Daten: Private/ViewSaga.cpp.
import { stil } from './stil.js';

let P = null;
export default {
  id: 'gespraech', titel: 'Antworten', licht: true,
  aufbau(w, api) {
    stil('saga.css'); const { el } = api, b = el('section.blatt.antwortblatt'); P = { api, wer: el('b.wer'), frage: el('h2'), liste: el('div.antworten', { 'data-gruppe': '' }), offen: true };
    b.append(el('div.frage', P.wer, P.frage), P.liste, api.fuss([{ taste: 'ok', text: 'Antworten', tat: () => { const a = document.activeElement; (P.liste.contains(a) ? a : P.liste.firstChild)?.click(); } }, { taste: 'zurueck', text: 'Noch überlegen', tat: () => api.zu() }])); w.classList.add('unten'); w.append(b);
  },
  neu(d) { // null: jemand anders hat geantwortet, oder man ist weggegangen
    if (!P) return; if (!d) { if (P.offen) { P.offen = false; queueMicrotask(() => P && P.api.zu()); } return; } const { api } = P; api.schreibe(P.wer, d.wer); api.schreibe(P.frage, d.frage);
    P.liste.replaceChildren(...d.antworten.map((a, i) => api.zeile(a.t, () => { if (!P.offen) return; P.offen = false; api.auftrag('saga.antwort ' + a.nr); api.hinweis('Daran wird man sich erinnern.'); api.zu(); }, { id: 'a' + i, zuerst: !i, zeichen: 'sprechen', art: 'antwort' })));
  },
  zu() { P = null; },
};
