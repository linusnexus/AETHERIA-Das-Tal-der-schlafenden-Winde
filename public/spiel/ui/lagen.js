// Beispiele fuer jeden Zustand der Anzeige, zugleich die Beschreibung der Felder von uiBild. Probe: probe.html?lage=kampf, Bilder: Tools/Preview/oberflaeche.mjs
// LAGEN[name](zeit, nr) liefert ein uiBild. Winkel in rad: 0 geradeaus, > 0 rechts. x und y sind Bildanteile 0..1. Was fehlt, ist nicht da oder null.
export const FEST = {
  rev: 1, opt: { text: 1, ruhig: false, immer: false, zahlen: true, untertitel: true, farben: '', ortstafeln: true },
  tasten: [['vor', 'W', ''], ['zurueck', 'S', ''], ['links', 'A', ''], ['rechts', 'D', ''], ['springen', 'Leertaste', 'A'], ['windsprung', 'C', 'B'], ['benutzen', 'E', 'Y'], ['kraft', 'V', 'LT'], ['hieb', 'Linke Maustaste', 'RB'], ['schwer', 'R', 'RT'], ['block', 'Rechte Maustaste', 'LB'], ['fertigkeit1', '1', 'Steuerkreuz links'], ['fertigkeit2', '2', 'Steuerkreuz rechts'], ['lichtwelle', '3', 'Steuerkreuz runter'], ['wurf', 'G', 'R3'], ['waffenwechsel', 'X', 'Steuerkreuz hoch'], ['kompass', 'K', 'Zurück'], ['pause', 'Esc', 'Start'], ['gleiter', 'F', 'X'], ['loslassen', 'C', 'B'], ['tauchen', 'C', 'R3'], ['ziel', 'T', 'R3'], ['kraft.vor', 'Mausrad ab', 'Steuerkreuz rechts'], ['tagebuch', 'J', 'Steuerkreuz rechts'], ['tasche', 'I', ''], ['greif', 'H', 'LB + Steuerkreuz hoch'], ['bauen', 'B', 'Steuerkreuz hoch']].map(([id, a, pad]) => ({ id, name: id, a, b: '', pad })),
  buch: ['karte', 'tasche', 'werte', 'fertigkeiten', 'tagebuch', 'hueterbuch', 'schatz', 'grund'],
  kraefte: [['wind', 'Windstoss'], ['wasser', 'Wasserlenkung'], ['wurzel', 'Wurzelruf'], ['frost', 'Frostpfad'], ['faden', 'Lichtfaden']].map(([id, n]) => ({ id, n, s: '', lernen: '' })),
};
const ziel = (mehr = {}) => ({ id: 'turm', t: 'Rotes Tuch am Wasserfall', s: 'Der Drachen verschwand hinter dem Wasserfall. Ein Steg führt an der Rinne entlang.', m: 238, w: .6, h: 17, ...mehr });
const ruhe = (mehr = {}) => ({ rev: 1, welt: 1, seite: '', an: 1, ich: { l: 5, lv: 5, a: 1, g: .4, st: 12, xp: .43, xpd: 516, xpn: 1200, pkt: 0, funken: 840, x: .5, y: .55 }, zustand: [], ziel: ziel(), wo: { d: 'Lärchenfall', l: 'Tal der schlafenden Winde', st: 1, bis: 10 }, kompass: { y: -.7 }, karte: { b: 0, x: 60, y: -50, w: -.5, c: -.7, v: 0 }, punkte: [], gegner: [], droht: [], ...mehr });
const hand = { hand: { z: 'schwert', r: 3, n: 'Schwert aus Dornstahl +2', el: 'frost', zwei: { z: 'bogen', r: 2, n: 'Bogen aus Lärchenstahl' } } };
const kunst = (g, l = 12) => ({ kunst: [['sw.f1', 'Klingentanz', .35, 1], ['sw.f2', 'Sonnenkreis', .6, 6], ['welle', 'Lichtwelle', 1, 12]].map(([id, n, preis, ab]) => l < ab ? { id, n, ab } : { id, n, k: Math.min(1, g / preis), ...(g >= preis ? { ok: 1 } : {}) }) });
const kampf = (ich = {}, mehr = {}) => { const r = ruhe({ ...hand, ...kunst(ich.g ?? .7), kraft: { i: 'wasser', da: ['wind', 'wasser', 'frost'] }, krug: { n: 3, von: 5 }, ...mehr }); r.ich = { ...r.ich, k: 1, g: .7, ...ich }; return r; };
const hueter = (h = {}, ich = {}, mehr = {}) => kampf(ich, { hueter: { id: 'mahlgast', a: 'hueter', n: 'Mahlgast', t: 'der vergessene Mühlstein', st: 14, rang: 1, k: .74, h: .45, teile: 3, da: 1, ...h }, ...mehr });
const einmal = (nr, ...e) => nr === 0 ? { ereignis: e } : {};
export const LAGEN = {
  ruhe: () => ruhe({ ...hand, ...kunst(.4), krug: { n: 3, von: 5 } }), anfang: () => ruhe({ ich: { ...ruhe().ich, g: undefined, st: 1, xp: .1 } }),
  ziel: t => ruhe({ ziel: ziel({ neu: t }), punkte: [{ a: 'ziel', x: .66, y: .36, m: 238 }] }),
  kompass: t => ruhe({ ziel: ziel({ w: .45 }), kompass: { y: -.7 + t * .1 }, bitte: { t: 'Drei Brote für den Fährmann', s: 'Brote bringen', m: 64, w: -.5 }, punkte: [{ a: 'ziel', x: .66, y: .36, m: 238 }, { a: 'bitte', x: .28, y: .44, m: 64 }] }),
  kampf: t => kampf({ l: 3.2, a: .55 }, { gegner: [{ id: 7, n: 'Russling', k: .45, st: 12, x: .56, y: .34, fest: 1 }, { id: 8, n: 'Dunkelfalter', k: .8, st: 14, x: .74, y: .3 }], fest: { x: .56, y: .46 }, zahlen: [[1, .55, .44, 128, 0, .2 + t % .1], [2, .6, .4, 412, 1, .3], [3, .75, .4, 36, 0, .5]], droht: [{ w: -2.1, k: .8 }] }),
  treffer: (t, nr) => kampf({ l: nr ? 2.4 : 3.2, wund: t }, einmal(nr, { e: 'getroffen', w: -1.2 }, { e: 'getroffen', w: 2.6 })),
  knapp: () => kampf({ l: .8, a: .15, atem: .22 }),
  warm: () => ruhe({ ich: { ...ruhe().ich, a: .6 }, zustand: [{ z: 'warm', k: .7, n: 'Warm vom Bad' }, { z: 'nass', k: .4, n: 'Nass' }] }),
  ritt: () => { const r = ruhe(); return { ...r, ich: { ...r.ich, wo: 'schwingen', zahm: 1, greif: .62 }, hinweis: '{springen} halten steigt und kostet ihn Atem, {loslassen} halten stürzt in die Tiefe.' }; }, sattel: () => { const r = ruhe(); return { ...r, ich: { ...r.ich, wo: 'sattel', zahm: 1, greif: .14 } }; }, gezaehmt: () => { const r = ruhe(); return { ...r, ich: { ...r.ich, zahm: 1 } }; },
  neuling: () => { const r = kampf({ st: 3, g: .2, xp: .1 }); return { ...r, ...kunst(.2, 3), krug: undefined, hand: { z: 'schwert', r: 0, n: 'Alte Klinge' } }; },
  fuenf: () => { const r = kampf({ l: 7.5, lv: 8, st: 61, pkt: 4, g: 1 }); return { ...r, ...kunst(1), hand: { z: 'sense', r: 5, n: 'Sense', el: 'dorn', zwei: { z: 'stab', r: 4, n: 'Stab' } } }; },
  bogen: () => kampf({ g: 1 }, { ...kunst(1), kreuz: 1 }),
  krug: () => kampf({}, { krug: { n: 2, von: 5, zielt: 1 } }),
  kraft: t => ruhe({ kraft: { i: t < .3 ? 'wind' : 'wasser', da: ['wind', 'wasser', 'frost', 'faden'], an: 1, m: .6 } }),
  hueter: () => hueter({}, { l: 3.6, a: .7 }, { zahlen: [[1, .54, .42, 388, 0, .2]] }),
  // Volles Leben mit acht Lichtern, Kompass und Hueter: die langen Baender duerfen sich nie in die Quere kommen
  kopfgeld: t => ruhe({ ziel: ziel({ w: .45 }), kompass: { y: -.7 + t * .1 }, kopf: { t: 'Harrgrim, der Laternenfresser', s: 'Such am Hohlen Weg nach einer Fährte.', m: 212, w: -.4 }, punkte: [{ a: 'ziel', x: .66, y: .36, m: 238 }, { a: 'gesuch', x: .3, y: .42, m: 212 }] }), gesuchter: () => { const d = hueter({}, { l: 7.5, lv: 8, st: 34, a: .6 }); Object.assign(d.hueter, { id: 'gesucht', a: 'gesucht', n: 'Harrgrim', t: 'Der Laternenfresser', rang: 0, teile: 1, k: .72, h: .4, schirm: 1, wort: 'Seine Diener schützen ihn' }); return d; },
  hueterVoll: () => hueter({}, { l: 7.5, lv: 8, st: 34, a: .6 }, { toene: ['[Der Mühlstein mahlt, links]'] }), kompassVoll: () => kampf({ l: 6, lv: 8, st: 31 }, { ziel: ziel({ neu: 2, w: .45 }), kompass: { y: .4 }, bitte: { t: 'Drei Brote für den Fährmann', s: 'Brote bringen', m: 64, w: -.5 } }), kompassToene: () => ruhe({ ziel: ziel({ neu: 2 }), kompass: { y: .4 }, toene: ['[Hämmern, rechts]', '[Wasser rauscht, links]'], hinweis: '{kompass} schliesst den Kompass wieder.' }),
  offen: () => hueter({ k: .31, h: .7, offen: 1, wort: 'Haltung gebrochen' }, { g: 1 }),
  stark: () => hueter({ st: 27, stark: 1, k: .98, h: .05 }, {}, { gegner: [{ id: 3, n: 'Steinmahr', k: .9, st: 24, x: .3, y: .4, stark: 1 }] }),
  nyxar: () => hueter({ id: 'nyxar', a: 'nyxar', n: 'Nyxar', t: 'Königin der letzten Nacht', st: 31, k: .62 }, {}, { finster: .16 }),
  aurelion: () => hueter({ id: 'aurelion', a: 'aurelion', n: 'Aurelion', t: 'Der gefesselte Morgen', st: 34, k: .5, offen: 1, h: .6, wort: 'Himmelssiegel 2 von 3' }),
  worte: (t, nr) => hueter({}, {}, einmal(nr, { e: 'wort', a: 'pariert' })),
  sieg: (t, nr) => ruhe(einmal(nr, { e: 'sieg', n: 'Mahlgast', t: 'Der vergessene Mühlstein', a: 'hueter', st: 14, rang: 2, band: 'Besiegt' }, { e: 'fund', r: 3, id: 1, n: 'Hammer aus Lärchenstahl', z: 'hammer', st: 14, b: 1 }, { e: 'lohn', xp: 640, funken: 218 })),
  frei: (t, nr) => ruhe(einmal(nr, { e: 'sieg', n: 'Aurelion', t: 'Das Siegel ist gelöst.', a: 'aurelion', st: 34, rang: 1, band: 'Befreit' })),
  nyxfrei: (t, nr) => ruhe(einmal(nr, { e: 'sieg', n: 'Nyxar', t: 'Der Thron ist leer.', a: 'nyxar', st: 31, rang: 1, band: 'Besiegt' })),
  niederlage: (t, nr) => kampf({ l: 0, ab: Math.min(1, t / 1.2) }, einmal(nr, { e: 'niederlage' })),
  funde: (t, nr) => ruhe(einmal(nr, ...[['bogen', 'Bogen aus Lärchenholz', -1], ['brust', 'Wanderleder, Brustteil', 1], ['speer', 'Speer aus Dornstahl', 0], ['talisman', 'Zahn des Mahlgasts', 1], ['sense', 'Sense der letzten Garbe', 1], ['zwillinge', 'Zwei Handvoll Morgen', 1]].map(([z, n, b], r) => ({ e: 'fund', r, id: r + 1, n, z, st: 12 + r, b })).slice(1), { e: 'ware', id: 'a', n: 'Lichtsplitter' }, { e: 'ware', id: 'a', n: 'Lichtsplitter' }, { e: 'lohn', xp: 96, funken: 31 })),
  boden: () => ruhe({ punkte: [2, 4, 5].map((r, i) => ({ a: 'beute', r, n: ['Speer aus Dornstahl', 'Sense der letzten Garbe', 'Zwei Handvoll Morgen'][i], x: .4 + i * .13, y: .62 - i * .04, m: 3 + i })) }),
  stufe: (t, nr) => ruhe({ ich: { ...ruhe().ich, st: 6, xp: .08, pkt: 3 }, ...einmal(nr, { e: 'stufe', n: 6, pkt: 3, kunst: 'Sonnenkreis' }) }),
  moment: (t, nr) => ruhe(einmal(nr, { e: 'moment', t: 'Die erste Glocke', s: 'Sie klingt bis hinauf zum Gletscher. Im Dorf bleiben alle stehen.' })),
  ort: (t, nr) => ruhe(einmal(nr, { e: 'ort', t: 'Valdoria', s: 'Bergdorf am See' })),
  tat: () => ruhe({ tat: { id: 'tor', t: 'Schleuse öffnen', x: .58, y: .52, halten: 1 } }),
  haelt: () => ruhe({ tat: { id: 'tor', t: 'Schleuse öffnen', x: .58, y: .52, haelt: 1, k: .64 } }), haeltlang: () => ruhe({ tat: { id: 'spiegel', t: 'Spiegel drehen', x: .58, y: .52, haelt: 1 } }), // ohne k: kein Ende
  tatnicht: () => ruhe({ tat: { id: 'flachs', t: 'Flachs ernten', x: .58, y: .52, warum: 'Der Flachs ist noch nicht reif. Wasser hilft.' } }),
  rede: () => ruhe({ rede: { wer: 'Mira', t: 'Ich trage Briefe, wo früher Gondeln fuhren. Einer ist noch übrig, und niemand will wissen, für wen.', rest: 2 } }),
  // Im Kampf, mit verlorenem Licht und langem Text: nichts darf auf etwas anderem liegen
  redeWach: (t, nr) => kampf({ l: 5.5, lv: 8, st: 31 }, { zustand: [{ z: 'warm', k: .7, n: 'Warm vom Bad' }], rede: { wer: 'Die älteste Weberin', t: 'Wenn du den Müller siehst, sag ihm, dass sein Rad seit drei Tagen rückwärts läuft. Er wird es nicht glauben. Dann nimm ihn am Ärmel und zeig es ihm, bevor das Mehl wieder zu Korn wird.', rest: 3 } , ...einmal(nr, { e: 'meldung', t: 'Am Brunnen von Seraphina gespeichert.' }) }),
  klangWach: (t, nr) => kampf({ l: 5.5, lv: 8, st: 31, a: .5, atem: .4 }, { zustand: [{ z: 'nass', k: .4, n: 'Nass' }], kraft: { i: 'wasser', da: ['wind', 'wasser', 'frost', 'faden'], an: 1, m: .6 }, klang: { wer: 'Die älteste Weberin', t: 'Wir haben den Wind nicht gefangen. Wir haben ihn gebeten zu bleiben, und er hat gefragt, wie lange, und keine von uns wusste eine Zahl.' } , ...einmal(nr, { e: 'meldung', t: 'Am Brunnen von Seraphina gespeichert.' }) }),
  hinweisWach: (t, nr) => kampf({ l: 5.5, lv: 8, st: 31 }, { hinweis: '{block} halten und im letzten Augenblick loslassen: Wer pariert, bekommt Glanz und einen Augenblick Ruhe.', toene: ['[Flügel sirren, rechts]', '[Hämmern, links]'] , ...einmal(nr, { e: 'meldung', t: 'Am Brunnen von Seraphina gespeichert.' }) }),
  redeTal: () => ruhe({ ziel: ziel({ neu: 1 }), punkte: [{ a: 'ziel', x: .06, y: .62, rand: -1.9, m: 98 }], toene: ['[Hämmern, rechts]', '[Wasser rauscht, links]', '[Eine Tür geht auf, vorn]'], rede: { wer: 'Mira', t: 'Ich bin Mira. Ich trage Briefe, wo früher Gondeln fuhren.', rest: 2 } }),
  zielToene: () => ruhe({ ziel: ziel({ neu: 1 }), toene: ['[Hämmern, rechts]', '[Wasser rauscht, links]', '[Eine Tür geht auf, vorn]'], hinweis: '{springen} springt, {sprint} halten rennt.' }),
  laden: t => kampf({ l: 4, laden: Math.min(1, .35 + t * .3) }, { kreuz: 1 }),
  luft: () => ruhe({ ich: { ...ruhe().ich, wo: 'luft', a: .7 }, kraft: { i: 'wind', da: ['wind', 'wasser'] } }), gleitet: () => ruhe({ ich: { ...ruhe().ich, wo: 'gleiter', a: .6 }, kraft: { i: 'wind', da: ['wind', 'wasser'] } }),
  wand: () => ruhe({ ich: { ...ruhe().ich, wo: 'wand', a: .4 } }), wasser: () => ruhe({ ich: { ...ruhe().ich, wo: 'wasser', atem: .5 } }),
  hinten: t => ruhe({ ziel: ziel({ w: -2.4 }), kompass: { y: 0 }, punkte: [{ a: 'ziel', x: .06, y: .72, rand: -2.05, m: 238 }] }),
  bauen: () => ruhe({ alt: 'bauen' }), fernrohr: () => ruhe({ alt: 'fernrohr' }), vorspann: () => ({ rev: 1, welt: 1, seite: '', alt: 'vorspann', an: 0 }), film: () => ({ rev: 1, welt: 1, seite: '', alt: 'film', an: 1 }),
  klang: () => ruhe({ klang: { wer: 'Die älteste Weberin', t: 'Wir haben den Wind nicht gefangen. Wir haben ihn gebeten zu bleiben.' } }),
  hinweis: () => ruhe({ hinweis: '{springen} springt, {sprint} halten rennt.', toene: ['[Flügel sirren, rechts]', '[Hämmern, links]'] }),
  meldung: (t, nr) => ruhe(einmal(nr, { e: 'meldung', t: 'Gespeichert.' }, { e: 'meldung', t: 'Die Klinge braucht vollen Glanz. Treffer und knappes Ausweichen laden sie auf.' })),
  koop: () => kampf({ l: 4 }, { freunde: [{ n: 'Lena', l: .7, st: 14, m: 9, x: .34, y: .4 }, { n: 'Jonas', l: .2, st: 11, m: 31, x: .7, y: .38, ab: 1 }] }),
  welleVoll: () => kampf({ l: 6, lv: 8, st: 31 }, { welle: { t: 'Letzte Welle', n: 0, pause: .6 } }),
  welle: () => kampf({}, { welle: { t: 'Zweite Welle', n: 4 } }), pause: () => kampf({}, { welle: { t: 'Letzte Welle', n: 0, pause: .6 } }),
  drill: t => ruhe({ angel: { z: 'drill', sp: .55 + .3 * Math.sin(t * 2), k: .6, w: .5, zieht: true } }), drillFlucht: () => ruhe({ angel: { z: 'drill', sp: .93, k: .7, w: .7, zieht: true, flieht: true } }), fang: () => ruhe({ angel: { z: 'fang', n: 'Laternenbarsch', cm: '41,7 cm', s: 1, neu: true, t: 'Seine Binden fangen an zu glimmen, sobald die Laternen brennen. Niemand weiss, wer damit angefangen hat.' } }),
  turm: () => kampf({}, { turm: { nr: 23, von: 100, a: 'wellen', t: 'Wellen', st: 26, lage: 'lauf', best: 22, r: 'gegenwind', rn: 'Gegenwind', welle: 2, wellen: 3, rest: 5 } }), turmLichter: () => kampf({}, { turm: { nr: 34, von: 100, a: 'lichter', t: 'Lichter schützen', st: 37, lage: 'lauf', best: 33, licht: [1, .4, 0], rest: 7 } }), riss: () => kampf({}, { riss: { nr: 3, von: 6, t: 'Loser Lesesaal', st: 34, lage: 'lauf', best: 31, r: 'riss', rn: 'Dunkelheit, Nachhall', welle: 1, wellen: 2, rest: 4, faeden: 2 } }), turmFrei: () => ruhe({ turm: { nr: 47, von: 100, a: 'aufstieg', t: 'Aufstieg', st: 50, lage: 'frei', best: 47 } }),
  bahn: () => ruhe({ bahn: { p: 31, serie: 4, zeit: 18, von: 45, sterne: 2 }, zahlen: [[1, .62, .4, 3, 3, .2], [2, .4, .42, 1, 2, .3]], krug: { n: 4, von: 5, frei: 1, zielt: 1 } }),
};
export const SEITEN = {};
