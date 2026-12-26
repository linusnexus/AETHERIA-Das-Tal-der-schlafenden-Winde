// Vergabe der Fernbilder (Baumtafeln): eine Reihe mit fester Zahl von Lagen, mehr Sorten als Lagen. Reine Rechnung ohne three und ohne WebGL, laeuft auch in Node (Tests/pflanzennetz.mjs).
// Regel: Zuerst bekommt jede Art (alles vor dem «#») ein Bild, die naechste Gestalt zuerst; danach die uebrigen Gestalten nach Entfernung. Wer kein eigenes Bild hat,
// steht mit dem einer Schwester derselben Art da: kein Baum fehlt, nur sehen sich in der Ferne mehr Baeume gleich. Reicht der Platz, hat jede Gestalt ihr eigenes.
// Eine Lage wechselt den Besitzer erst, wenn der neue deutlich naeher steht (ZAEH), sonst wuerde an einer Grenze hin und her gebacken.
const ZAEH = .8;
const artVon = id => id.split('#')[0], nummer = id => +(id.split('#')[1] ?? 0);

export function lagen(platz) {
	const frei = [], eigen = new Map(), fest = new Set(); for (let k = platz - 1; k >= 0; --k) frei.push(k); // eigen: Sorte -> Lage
	const L = {
		platz, eigen, get frei() { return frei.length; }, get feste() { return fest.size; },
		// Sorte, die ihre Lage nie abgibt (Baeume des Tals). -> Lage oder -1
		halte(id) { if (eigen.has(id)) { fest.add(id); return eigen.get(id); } if (!frei.length) return -1; const l = frei.pop(); eigen.set(id, l); fest.add(id); return l; },
		// Sorte ist weg: ihre Lage wird frei
		gib(id) { const l = eigen.get(id); if (l === undefined) return -1; eigen.delete(id); fest.delete(id); frei.push(l); return l; },
		// Lage, mit der eine Sorte jetzt gezeichnet wird: die eigene, sonst die der Schwester mit der kleinsten Nummer, sonst -1
		fuer(id) { const l = eigen.get(id); if (l !== undefined) return l; const a = artVon(id); let best = -1, n = 1e9; for (const [o, lage] of eigen) if (artVon(o) === a && nummer(o) < n) { n = nummer(o); best = lage; } return best; },
		// wuensche: [{ id, d }] alle Sorten, die jetzt als Tafel gebraucht werden, d: Entfernung der naechsten. -> Reihenfolge, in der sie Bilder bekommen sollen
		rang(wuensche) {
			const je = new Map(); for (const w of wuensche) { const a = artVon(w.id), v = je.get(a); if (!v || (eigen.has(w.id) ? !eigen.has(v.id) || w.d < v.d : !eigen.has(v.id) && w.d < v.d)) je.set(a, w); } // wer schon ein Bild hat, bleibt Vertreter seiner Art
			const erste = new Set(je.values()), nachD = (a, b) => a.d - b.d || (a.id < b.id ? -1 : 1); return [...[...erste].sort(nachD), ...wuensche.filter(w => !erste.has(w)).sort(nachD)].map((w, k) => ({ ...w, vertreter: erste.has(w), rang: k }));
		},
		// Was als Naechstes zu backen ist, hoechstens n Auftraege: [{ id, lage, statt }] (statt: Sorte, die die Lage verliert). Die Vergabe gilt sofort: der Rufer backt alle Auftraege gleich
		plane(wuensche, n = 1e9) {
			const R = L.rang(wuensche), soll = R.slice(0, platz - fest.size), drin = new Set(soll.map(w => w.id)), wo = new Map(R.map(w => [w.id, w])), auf = [];
			const opfer = () => { let best = null, wert = -1; for (const id of eigen.keys()) { if (fest.has(id) || drin.has(id)) continue; const w = wo.get(id), v = w ? w.rang : 1e9; if (v > wert) { wert = v; best = id; } } return best; }; // zuerst, wen keine Kachel mehr haelt, dann der Fernste
			for (const w of soll) { if (auf.length >= n) break; if (eigen.has(w.id)) continue;
				if (frei.length) { const l = frei.pop(); eigen.set(w.id, l); auf.push({ id: w.id, lage: l, statt: null }); continue; }
				const o = opfer(); if (o === null) break; const alt = wo.get(o); if (alt && !w.vertreter && !(w.d < alt.d * ZAEH)) continue; const l = eigen.get(o); eigen.delete(o); eigen.set(w.id, l); auf.push({ id: w.id, lage: l, statt: o }); }
			return auf;
		},
	};
	return L;
}
