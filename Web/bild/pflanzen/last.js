// Last der Kleinpflanzen je Guete: Anteil und Sichtweite. Reine Rechnung ohne three, laeuft auch in Node (Tests/pflanzennetz.mjs).
// Der Wald selbst (Baeume, Straeucher ab 2.2 m, Kronendach, Fernbilder) steht auf jeder Stufe gleich dicht; duenner werden nur Kraut und niedriger Unterwuchs.
// Nah (30 bis 50 m) steht auf jeder Stufe alles da, gespart wird erst dahinter (GUETE.nah in kette.js)
// kraut, busch: [Anteil nah, Anteil fern, ab, bis] (m, vor der Umrechnung mit weite); klein: [verblasst ab, weg ab]
export const LAST = {
	voll: { kraut: [1, 1, 30, 90], busch: [1, 1, 40, 110], klein: [120, 150] },
	hoch: { kraut: [1, .55, 50, 110], busch: [1, .85, 50, 110], klein: [120, 150] },
	mittel: { kraut: [1, .22, 50, 116], busch: [1, .55, 50, 110], klein: [92, 116] },
	leicht: { kraut: [1, .12, 26, 100], busch: [1, .45, 34, 90], klein: [84, 106] },
};
export const rang = (x, y) => { const h = x * 73.13 + y * 37.77; return h - Math.floor(h); }; // fester Wert je Standort: beim Naeherkommen kommen Pflanzen dazu, es springt keine an einen anderen Platz
const RAND = .07;
// d: Entfernung mal Verkleinerung (m), r: rang -> 0 weg .. 1 ganz da
export function da(regel, d, r) { const t = Math.max(0, Math.min(1, (d - regel[2]) / (regel[3] - regel[2]))), a = (regel[0] + (regel[1] - regel[0]) * t) * (1 + RAND); return Math.max(0, Math.min(1, (a - r) / RAND)); }
