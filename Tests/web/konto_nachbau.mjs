// Nachbau eines Kontodienstes im Arbeitsspeicher, fuer Proben. Stoerungen einstellbar: s.stoer = { art, wo: 'vor' | 'nach', bei: 'hochladen', mal: 1 }
export function server() { return { konten: new Map([['a@example.invalid', { id: 'konto-a', anzeige: 'Anna', wort: 'eins' }], ['b@example.invalid', { id: 'konto-b', anzeige: 'Beat', wort: 'zwei' }]]), koepfe: new Map(), texte: new Map(), verlauf: [], rufe: 0 }; }
export function nachbau(s, verzug = 0) {
	let ich = null, stoer = null; const k = platz => ich.id + '/' + platz, warte = () => new Promise(r => setTimeout(r, verzug)), wirf = art => { throw { art }; };
	const ruf = async (name, tun) => { ++s.rufe; await warte(); const trifft = stoer && (!stoer.bei || stoer.bei === name) && stoer.mal !== 0; if (trifft && stoer.mal > 0) --stoer.mal; if (trifft && stoer.wo !== 'nach') wirf(stoer.art); if (!['wer', 'anmelden', 'abmelden'].includes(name) && !ich) wirf('abgelaufen'); const r = await tun(); if (trifft) wirf(stoer.art); return r; };
	return {
		name: 'Nachbau', felder: [{ id: 'adresse', name: 'Adresse' }, { id: 'wort', name: 'Kennwort', geheim: true }], stoere: q => { stoer = q; },
		wer: () => ruf('wer', () => ich && { id: ich.id, anzeige: ich.anzeige }), anmelden: w => ruf('anmelden', () => { const q = s.konten.get(w.adresse); if (!q || q.wort !== w.wort) wirf('verboten'); ich = q; }), abmelden: () => ruf('abmelden', () => { ich = null; }), registrieren: w => ruf('anmelden', () => { if (s.konten.has(w.adresse)) wirf('vergeben'); if (w.wort.length < 8) wirf('schwach'); ich = { id: 'konto-' + w.adresse, anzeige: w.adresse, wort: w.wort }; s.konten.set(w.adresse, ich); }), vergessen: async () => {},
		kontoLoeschen: () => ruf('kontoLoeschen', () => { for (const i of [...s.koepfe.keys()]) if (i.startsWith(ich.id + '/')) s.koepfe.delete(i); ich = null; }),
		liste: () => ruf('liste', () => [...s.koepfe].filter(([i]) => i.startsWith(ich.id + '/')).map(([, id]) => { const { text, ...rest } = s.texte.get(id); return rest; })),
		hochladen: (st, erwartet) => ruf('hochladen', () => { const da = s.koepfe.get(k(st.platz)) ?? null; if (st.id && da === st.id) return; if (da !== erwartet) wirf('zusammenstoss'); if (!st.id) { s.koepfe.delete(k(st.platz)); return; } s.texte.set(st.id, structuredClone(st)); s.koepfe.set(k(st.platz), st.id); s.verlauf.push(st.id); }),
		herunterladen: id => ruf('herunterladen', () => ({ stand: structuredClone(s.texte.get(id)) })), verlauf: async p => s.verlauf.filter(i => s.texte.get(i).platz === p),
	};
}
