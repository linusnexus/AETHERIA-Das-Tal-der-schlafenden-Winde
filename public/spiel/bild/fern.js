// Orte hinter den Portalen: gleiche Vorsilben und Grenzen wie Aether/Fern.h im Kern. Wer dort ist, sieht nur diesen Ort; von hier aus sieht man keinen davon.
const VOR = ['sturm.', 'kristall.', 'stadt.', 'spiegel.', 'leere.', 'gerippe.', 'archiv.', 'mond.', 'turm.', 'riss.'];
export const fernVon = n => VOR.findIndex(v => n.startsWith(v)) + 1;                                        // 0: gehoert zu den drei Welten
export const fernHier = (x, z, y) => (z > 640 ? (y > 700 ? (x > 300 ? 10 : 9) : y < -700 ? 8 : 1) : z < -1700 ? 5 : z < -900 ? 4 : z < -200 && y < -450 ? 6 : z < -200 && y > 450 ? 7 : z < -200 && x > 430 ? 2 : z < -200 && x < -130 ? 3 : 0);
export const SturmMeer = 808;                                                                             // Hoehe des Wolkenmeers im Sturmreich
