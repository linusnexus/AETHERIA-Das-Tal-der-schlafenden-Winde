// Anzeige im Spiel und im Kampf. Zeigt nur, was uiBild liefert (Felder: Private/HudData.cpp, Beispiele: lagen.js), und schreibt ins DOM nur, was sich geaendert hat.
// Links unten die Webkante der Figur, rechts unten Waffe und Fertigkeiten, oben Ziel, Kompass, Hueter, rechts Funde. Alles erscheint, wenn es gebraucht wird, und geht wieder.
import * as B from './bausteine.js';
import './zeichen-kunst.js';
import { momentart } from './momente.js';
const { el, zeichen, wechsle, schreibe, klasse, mass, taste, satz, SELTEN } = B, NS = 'http://www.w3.org/2000/svg', TAU = Math.PI * 2;
const svg = (box, ...teile) => { const s = document.createElementNS(NS, 'svg'); s.setAttribute('viewBox', box); s.setAttribute('aria-hidden', 'true'); for (const [d, k, l] of teile) { const p = document.createElementNS(NS, 'path'); p.setAttribute('d', d); p.setAttribute('class', k); if (l) p.setAttribute('pathLength', l); s.append(p); } return s; };
const RAUTE = 'M32 2.5L61.5 32L32 61.5L2.5 32Z', KREIS = 'M32 4A28 28 0 1 1 31.9 4', halt = (e, t) => { if (e._d !== t) { e._d = t; e.setAttribute('stroke-dasharray', t); } };
const naht = (k, n = 20) => { const v = Math.max(0, Math.min(n, k * n)), g = Math.floor(v); let t = ''; for (let i = 0; i < g; ++i) t += '2 1 '; return (v - g > .05 ? t + (2 * (v - g)).toFixed(2) + ' ' : t + '0 ') + '999'; }; // Stiche entlang einer Linie der Laenge 3n
const zahl = v => v >= 100000 ? Math.round(v / 1000) + ' k' : Math.round(v).toString().replace(/\B(?=(\d{3})+$)/g, '’'), weit = m => m >= 1000 ? (m / 1000).toFixed(1).replace('.', ',') + ' km' : Math.round(m) + ' m';
const KRAFT = { wind: 'wind', wasser: 'wasser', wurzel: 'wurzel', frost: 'frost', faden: 'faden', stein: 'stein', falter: 'falter', echo: 'echo' };
const WORT = { pariert: 'Pariert', geblockt: 'Geblockt', 'block.bricht': 'Deckung gebrochen', ausgewichen: 'Knapp ausgewichen' };

momentart('stufe', { dauer: 3.6, klang: 'ui.stufe', bau(e, m) { e.append(el('div.zug'), el('div.wappen', svg('0 0 64 64', [RAUTE, 'grund'], [RAUTE, 'naht', 60]), el('b', String(m.n))), el('h1', 'Stufe ' + m.n), el('p', m.kunst ? 'Neue Fertigkeit: ' + m.kunst : m.pkt > 0 ? (m.pkt === 1 ? 'Ein Punkt wartet auf dich.' : m.pkt + ' Punkte warten auf dich.') : 'Der Stoff wird dichter.')); } });

// Meilenstein mitten im Kampf: klein am oberen Rand, damit er den Gegner nicht verdeckt
momentart('leise', { dauer: m => 3 + ((m.titel || '').length + (m.text || '').length) * .034, bau(e, m) { e.append(el('div.zug'), el('h1', m.titel || ''), m.text ? el('p', m.text) : ''); } });

export default function anzeige({ E, ui, opt, klang, druck, moment }) {
  let warteT = 0, schau = 0, griffNr = 0, W = 1920, H = 1080, u = 1, zeit = 0, verdeckt = false, finger = false, kraefte = {}, vor = {};
  const hud = el('div.hud'), welt = el('div.welt'), T = {}; E.append(hud);
  // Sichtbar halten: an(e, bedingung, nachlauf) blendet nach dem Nachlauf aus
  const an = (e, ja, nach = 0) => { if (ja) e._bis = zeit + nach; klasse(e, 'da', ja || zeit < (e._bis || 0)); return e; };
  const ort = (e, x, y, mehr = '') => { const t = `translate3d(${x.toFixed(1)}px,${y.toFixed(1)}px,0)${mehr}`; if (e._o !== t) { e._o = t; e.style.transform = t; } };
  const topf = (n, bau) => { const a = []; return { hol(i) { while (a.length <= i) { const e = bau(); welt.append(e); a.push(e); } return a[i]; }, rest(i) { for (; i < a.length; ++i) klasse(a[i], 'da', false); }, alle: a }; };

  // ---------------------------------------------------------------- Rand des Bildes: Treffer, letztes Licht, Dunkel, Schleier
  T.wund = el('div.rand.wund'); T.ebbe = el('div.rand.ebbe'); T.dunkel = el('div.flaeche.dunkel'); T.schleier = el('div.flaeche.schleier');
  // ---------------------------------------------------------------- Kreis um die Mitte: woher es kam, woher es kommt
  T.ring = el('div.ring'); const bisse = [], drohen = []; let bissNr = 0;
  for (let i = 0; i < 4; ++i) { const b = el('div.biss', svg('0 0 200 60', ['M14 52Q100 -8 186 52', 'dick'], ['M14 52Q100 -8 186 52', 'hell', 60], ['M30 40L22 26M170 40L180 24M100 21L97 7', 'fusel'])); bisse.push({ e: b, t: 9 }); T.ring.append(b); const d = el('div.droht', svg('0 0 80 44', ['M40 4L75 38Q40 23 5 38Z', 'keil'], ['M40 11L62 31Q40 21 18 31', 'licht'])); drohen.push(d); T.ring.append(d); }
  T.kreuz = el('div.kreuz', el('i'), el('i'), el('i'), el('i')); T.laden = el('div.laden', svg('0 0 64 64', [KREIS, 'leer', 60], [KREIS, 'voll', 60]));

  // ---------------------------------------------------------------- Webkante der Figur
  const faden = (k, z) => { const v = el('i.voll'), e = el('div.faden.' + k, zeichen(z), el('span.bahn', v)); e._v = v; return e; };
  const marke = svg('0 0 64 64', [RAUTE, 'grund'], [RAUTE, 'leer', 60], [RAUTE, 'naht', 60]), markeZahl = el('b'); T.marke = el('div.stufenmarke', marke, markeZahl, el('i.perle', zeichen('plus')));
  T.leben = el('div.leben', el('i.warp'), el('i.nach'), el('i.voll'), el('i.riss')); T.glanz = el('div.glanz', el('i.leer'), el('i.voll')); T.ausdauer = faden('ausdauer', 'eile'); T.atem = faden('atem', 'wasser'); T.zustand = el('div.zustaende'); T.lohn = el('div.lohn');
  T.kante = el('div.webkante', T.lohn, el('div.reihe', T.marke, el('div.gewebe', T.zustand, el('div.faeden', T.atem, T.ausdauer), T.leben, T.glanz)));

  // ---------------------------------------------------------------- Hand: Waffe, zweite Waffe, Fertigkeiten, Kraft, Krug
  const flick = (tu, z, k = '') => { const e = el('div.flick' + k, { 'data-tu': tu }, el('span.tuch', zeichen(z)), el('i.kante')); return e; };
  T.waffe = flick('waffenwechsel', 'schwert', '.waffe'); T.elem = zeichen('licht', 'elem'); T.zwei = el('span.zwei', zeichen('bogen')); T.waffe.append(T.elem, T.zwei, taste(':waffenwechsel'));
  T.kunst = [1, 2, 3].map(i => { const d = zeichen('stern', 'hinten'), v = zeichen('stern', 'vorn'), s = svg('0 0 64 64', [RAUTE, 'grund'], [RAUTE, 'leer', 60], [RAUTE, 'naht', 60]), tu = i === 3 ? 'lichtwelle' : 'fertigkeit' + i, e = el('div.kunst', { 'data-tu': tu }, s, d, v, zeichen('schloss', 'riegel'), el('span.ab'), taste(':' + tu)); e._d = d; e._v = v; e._n = s.lastChild; e._a = e.querySelector('.ab'); return e; });
  T.krug = el('div.klein.krug', { 'data-tu': 'wurf' }, zeichen('krug'), el('b'), taste(':wurf')); T.kraft = el('div.klein.kraft', { 'data-tu': 'kraft' }, zeichen('wind'), taste(':kraft')); T.kraftwahl = el('div.kraftwahl', el('span.bilder'), el('b'));
  T.hand = el('div.hand', T.kraftwahl, el('div.reihe', T.krug, T.kraft, el('div.kuenste', T.kunst), T.waffe));

  // ---------------------------------------------------------------- Oben: Ziel, Kompass, Hueter, Welle, Bahn
  const pfeil = () => svg('0 0 40 40', ['M20 3L33 34L20 27L7 34Z', 'pfeil']); T.auftrag = el('div.auftrag', el('h2'), el('p'), el('div.weg', pfeil(), el('span')), el('div.bitte', pfeil(), el('b'), el('span')));
  T.kompass = el('div.kompass', el('div.band', el('i.mass')), el('i.nadel')); T.kZiel = el('i.kz', zeichen('drachen')); T.kBitte = el('i.kz.bitte', zeichen('bitte')); T.kompass.append(T.kZiel, T.kBitte);
  T.hueter = el('div.hueter', el('div.name', el('span.stufe'), el('b'), el('small'), el('span.stark', zeichen('schaedel'), el('span', 'zu stark'))), el('div.leib2', el('i.warp'), el('i.nach'), el('i.voll'), el('i.kerben')), el('div.haltung', el('i')), el('div.wort'));
  T.welle = el('div.welle', el('b'), el('span'), el('div.bahn', el('i'))); T.bahn = el('div.bahnzeit', el('b'), el('span.sterne', [0, 1, 2].map(() => zeichen('stern'))), el('span.serie'), el('div.bahn', el('i')));

  // ---------------------------------------------------------------- Rechts Funde, unten Rede, Hinweis, Toene; Ortsname; Trefferworte
  T.funde = el('div.funde', { role: 'log' }); T.rede = el('div.rede', el('div.papier', { 'data-tu': 'benutzen' }, el('b'), el('p'), el('span.mehr', taste(':benutzen')))); T.klang = el('div.klang', el('b'), el('span')); T.tipp = el('div.tipp', el('span')); T.toene = el('div.toene'); T.ort = el('div.ort', el('h1'), el('i'), el('p')); T.wort = el('div.wort2');
  T.freunde = el('div.freunde');
  // ---------------------------------------------------------------- Handlung vor der Figur
  T.tat = el('div.tat', el('span.knauf', svg('0 0 64 64', [KREIS, 'leer', 60], [KREIS, 'voll', 60]), taste(':benutzen')), el('span.text', el('b'), el('small'))); T.fest = el('div.fest', svg('0 0 64 64', ['M32 5L39 12M32 5L25 12M59 32L52 39M59 32L52 25M32 59L25 52M32 59L39 52M5 32L12 25M5 32L12 39', 'z1'])); welt.append(T.tat, T.fest);
  // ---------------------------------------------------------------- Griffe fuer Finger: rufen druck(handlung, an). Hier stehen alle Knoepfe des Spiels; Knueppel, Umsehen und die Knoepfe des Baumodus macht Web/finger.js
  const griff = (tu, z, k = '') => el('div.griff.g-' + tu.replace('.', '-') + k, { 'data-tu': tu }, zeichen(z)); T.griffe = el('div.griffe', griff('hieb', 'schwert', '.gross'), griff('schwer', 'staerker'), griff('block', 'schild'), griff('windsprung', 'eile'), griff('loslassen', 'runter'), griff('tauchen', 'runter'), griff('springen', 'hoch'), griff('ziel', 'ziel', '.klein2'), griff('gleiter', 'gleiter'), griff('kraft.vor', 'rechts', '.klein2'), T.zugriff = griff('benutzen', 'hand'), griff('pause', 'einstellungen', '.oben'), griff('kompass', 'nadel', '.oben'), griff('tagebuch', 'buch', '.oben'), griff('bauen', 'bauen', '.oben'));
  hud.append(T.wund, T.ebbe, T.dunkel, welt, T.ring, T.kreuz, T.laden, T.freunde, T.auftrag, T.kompass, T.welle, T.bahn, T.hueter, T.ort, T.funde, T.toene, T.klang, T.tipp, T.rede, T.wort, T.kante, T.hand, T.griffe, T.schleier);
  const gedrueckt = new Map(), zuSehen = g => { const e = g.closest('.kunst,.klein,.flick,.rede'); return !(e && !(e._k && e._k.da)) && !(hud._k && (hud._k.aus || hud._k.liegt)); }; // was gerade nicht da ist, laesst sich nicht druecken
  hud.addEventListener('pointerdown', e => { const g = e.target.closest('[data-tu]'); if (!finger || !g || !zuSehen(g)) return; e.preventDefault(); try { g.setPointerCapture(e.pointerId); } catch { /* Zeiger schon weg */ } gedrueckt.set(e.pointerId, g); klasse(g, 'zu', true); druck(g.dataset.tu, true); });
  const los = e => { const g = gedrueckt.get(e.pointerId); if (!g) return; gedrueckt.delete(e.pointerId); /* verschwindet die Anzeige, gilt alles als losgelassen */ klasse(g, 'zu', false); druck(g.dataset.tu, false); }; for (const n of ['pointerup', 'pointercancel', 'lostpointercapture']) hud.addEventListener(n, los);

  // ---------------------------------------------------------------- Dinge in der Welt
  const punkte = topf(0, () => el('div.punkt', el('i.pf', pfeil()), zeichen('drachen'), el('b'), el('span'))), gegner = topf(0, () => { const e = el('div.gegner', el('div.n', el('span.st'), el('b'), el('span.stark', zeichen('schaedel'), el('span', 'zu stark'))), el('div.leib2', el('i.warp'), el('i.nach'), el('i.voll'))); return e; }), zahlen = topf(0, () => el('div.zahl', el('b'))), leute = topf(0, () => el('div.freund', el('span.st'), el('b'), el('div.faden2', el('i')), el('small')));
  const fuelle = (e, k) => { mass(e, '--k', (+k).toFixed(3)); }; const stark = (e, ja) => klasse(e, 'stark', ja);

  // ---------------------------------------------------------------- Funde, Waren, Lohn
  const F = [], L = {}, WA = new Map(), warten = []; // waehrend das Siegerband webt, warten die Funde
  function fund(e) { const n = el('div.fund.s' + e.r, el('i.kante'), zeichen(e.z || 'talisman'), el('span.t', el('b', e.n || 'Fund'), el('small', SELTEN[e.r] + (e.st ? ', Stufe ' + e.st : ''))), e.b ? el('span.besser' + (e.b > 0 ? '.auf' : '.ab'), zeichen(e.b > 0 ? 'hoch' : 'runter'), e.b > 0 ? 'besser' : 'schwächer') : ''); T.funde.append(n); F.push({ e: n, t: 0, d: 4 + e.r * .7 }); while (F.length > (finger ? 2 : H / u < 800 ? 3 : 5)) F.shift().e.remove(); klang(e.r >= 3 ? 'ui.fund.gross' : 'ui.fund'); }
  function ware(e) { let w = WA.get(e.id); if (!w) { w = { e: el('div.ware', el('b'), el('span', e.n)), n: 0, t: 0 }; WA.set(e.id, w); (finger ? T.lohn : T.funde).append(w.e); } ++w.n; w.t = 0; schreibe(w.e.firstChild, '+' + w.n); w.e.classList.remove('puls'); void w.e.offsetWidth; w.e.classList.add('puls'); }
  function lohn(art, n) { let l = L[art]; if (!l || l.t > 2.6) { if (l) l.e.remove(); l = L[art] = { e: el('div.zeil.' + art, zeichen(art === 'xp' ? 'stern' : 'funken'), el('b'), el('span', art === 'xp' ? 'Erfahrung' : 'Funken')), n: 0, t: 0 }; T.lohn.append(l.e); } l.n += n; l.t = 0; schreibe(l.e.children[1], '+' + zahl(l.n)); }
  function wort(t, art = '') { schreibe(T.wort, t); T.wort.dataset.art = art; T.wort.classList.remove('da'); void T.wort.offsetWidth; T.wort.classList.add('da'); T.wort._bis = zeit + .8; T.wort._k = null; }

  function ereignis(e, d) {
    if (e.e === 'fund') { if (moment.art === 'sieg') warten.push(e); else fund(e); } else if (e.e === 'ware') ware(e); else if (e.e === 'lohn') { if (e.xp >= 1) lohn('xp', e.xp); if (e.funken >= 1) lohn('funken', e.funken); }
    else if (e.e === 'moment') moment.neu({ art: d.ich && d.ich.k ? 'leise' : 'gross', titel: e.t, text: e.s, bau: e.bau }); else if (e.e === 'stufe') { moment.neu({ art: 'stufe', n: e.n, pkt: e.pkt, kunst: e.kunst }); T.marke.classList.remove('neu'); void T.marke.offsetWidth; T.marke.classList.add('neu'); }
    else if (e.e === 'sieg') moment.neu({ art: 'sieg', titel: e.n, text: e.t, band: e.band, farben: SIEG[e.a], sofort: true, werte: e.st ? [['Stufe', e.st], ...(e.rang > 1 ? [['Rang', e.rang]] : [])] : null }); else if (e.e === 'niederlage') moment.neu({ art: 'niederlage', allein: true });
    else if (e.e === 'wort') wort(WORT[e.a] || e.a, e.a); else if (e.e === 'bricht') wort('Haltung gebrochen', 'bricht');
    else if (e.e === 'getroffen') { const b = bisse[bissNr++ % 4]; b.t = 0; b.e.style.setProperty('--w', e.w.toFixed(3) + 'rad'); b.e.classList.remove('da'); void b.e.offsetWidth; b.e.classList.add('da'); T.leben.classList.remove('zuckt'); void T.leben.offsetWidth; T.leben.classList.add('zuckt'); }
    else if (e.e === 'ort' && opt.ortstafeln && !(d.hueter)) { schreibe(T.ort.children[0], e.t); schreibe(T.ort.children[2], e.s || ''); T.ort._bis = zeit + 4.2; klang('ui.ort'); }
  }
  const SIEG = { nyxar: ['#120926', '#2c1b58', '#b59cff', '#f3eaff'], aurelion: ['#8a5a12', '#f7d58a', '#fffbe6', '#5b3508'], hueter: null };

  function takt(dt, d) {
    zeit += dt; if (!d) return; ui.vorhang(d.vorhang || 0); const da = !!d.an && !verdeckt && !d.alt && !d.seite, nur = finger && !verdeckt && !d.seite && (d.alt === 'fernrohr' || d.alt === 'vorspann'); /* dort bleiben die Griffe zum Verlassen */ klasse(hud, 'aus', !da && !nur); klasse(hud, 'alt', nur); klasse(T.griffe, 'fern', d.alt === 'fernrohr'); if (schau !== (schau = da ? 1 : nur ? 2 : 0)) for (const id of [...gedrueckt.keys()]) los({ pointerId: id }); if (d.ereignis && d.an) for (const e of d.ereignis) ereignis(e, d); altern(dt); if (!d.an) { vor = {}; return; }
    const I = d.ich, im = opt.immer, kampf = !!I.k;
    // Rand
    const wund = I.wund !== undefined ? Math.max(0, 1 - I.wund / .9) : 0; mass(T.wund, 'opacity', wund.toFixed(2)); klasse(T.ebbe, 'da', I.l <= 1.05 && !I.ab && kampf); mass(T.dunkel, 'opacity', Math.max(I.ab || 0, d.finster || 0).toFixed(3)); mass(T.schleier, 'opacity', (d.schleier || 0).toFixed(3));
    // Webkante
    const lebt = kampf || I.l < I.lv - .02 || im; an(T.leben, lebt, 2.5); if (I.lv !== vor.lv) mass(T.kante, '--lv', String(I.lv)); an(T.laden, I.laden !== undefined); if (I.laden !== undefined) { halt(T.laden.firstChild.lastChild, (I.laden * 60).toFixed(1) + ' 99'); klasse(T.laden, 'voll2', I.laden >= .995); } if (I.l !== vor.l || I.lv !== vor.lv) { fuelle(T.leben, I.l / I.lv); klasse(T.leben, 'ganz', I.l >= I.lv - .01); klasse(T.leben, 'heil', I.l > (vor.l ?? I.l)); klasse(T.leben, 'not', I.l <= 1.05); }
    an(T.glanz, I.g !== undefined && (kampf || im), 2.5); if (I.g !== undefined) { fuelle(T.glanz, I.g); klasse(T.glanz, 'voll2', I.g >= .995); }
    an(T.ausdauer, I.a < .995 || im, .7); fuelle(T.ausdauer, I.a); klasse(T.ausdauer, 'knapp', I.a < .25); an(T.atem, I.atem !== undefined, .5); if (I.atem !== undefined) { fuelle(T.atem, I.atem); klasse(T.atem, 'knapp', I.atem < .3); }
    if (I.st !== undefined) { an(T.marke, kampf || im || (vor.xp !== undefined && (I.xp !== vor.xp || I.st !== vor.st)), 4); schreibe(markeZahl, String(I.st)); if (I.xp !== vor.xp) halt(marke.lastChild, naht(I.xp)); klasse(T.marke, 'offen2', I.pkt > 0); }
    zustaende(d.zustand || []); hand(d, kampf || im);
    // Ziel und Kompass
    const Z = d.ziel, neu = Z.neu !== undefined, zeigt = (neu || !!d.kompass || im) && !d.hueter; an(T.auftrag, zeigt, .4); klasse(hud, 'fuehrt', !!T.auftrag._k && !!T.auftrag._k.da); if (zeigt) { schreibe(T.auftrag.children[0], Z.t); satz(T.auftrag.children[1], Z.s); klasse(T.auftrag, 'knapp', !neu && !d.kompass); weg(T.auftrag.children[2], Z); klasse(T.auftrag.children[3], 'da', !!d.bitte); if (d.bitte) { schreibe(T.auftrag.children[3].children[1], d.bitte.t); weg(T.auftrag.children[3], d.bitte); } }
    const KO = d.kompass; an(T.kompass, !!KO && !d.hueter); if (KO) { mass(T.kompass.firstChild.firstChild, '--y', (((KO.y / TAU + .25) % 1 + 1) % 1).toFixed(4)); peil(T.kZiel, Z.w); klasse(T.kBitte, 'da', !!d.bitte); if (d.bitte) peil(T.kBitte, d.bitte.w); }
    hueter(d.hueter); const V = d.welle; an(T.welle, !!V); if (V) { schreibe(T.welle.children[0], V.t); schreibe(T.welle.children[1], V.pause !== undefined ? 'Atem holen' : V.n === 1 ? 'noch einer' : 'noch ' + V.n); klasse(T.welle.children[2], 'da', V.pause !== undefined); fuelle(T.welle.children[2], V.pause || 0); }
    const R = d.bahn; an(T.bahn, !!R, 1.5); if (R) { schreibe(T.bahn.children[0], R.p + (R.p === 1 ? ' Punkt' : ' Punkte')); [...T.bahn.children[1].children].forEach((s, i) => klasse(s, 'an', i < R.sterne)); schreibe(T.bahn.children[2], R.serie > 1 ? R.serie + ' in Folge' : ''); fuelle(T.bahn.children[3], R.zeit / R.von); klasse(T.bahn, 'knapp', R.zeit < 10); }
    // Rede und Hinweise
    an(T.rede, !!d.rede); if (d.rede) { const p = T.rede.firstChild; schreibe(p.children[0], d.rede.wer || ''); schreibe(p.children[1], d.rede.t); klasse(p.children[2], 'letzt', !d.rede.rest); } klasse(hud, 'spricht', !!d.rede); an(T.klang, !!d.klang && !d.rede, .2); if (d.klang) { schreibe(T.klang.children[0], d.klang.wer || ''); schreibe(T.klang.children[1], d.klang.t); }
    an(T.tipp, !!d.hinweis && !d.rede && !moment.offen && !d.klang, .1); if (d.hinweis) satz(T.tipp.firstChild, finger && d.hinweis.includes('mit der Maus') ? 'Links gehen, rechts wischen zum Umsehen.' : d.hinweis); const tn = opt.untertitel && d.toene ? d.toene.join('\n') : ''; if (tn !== vor.toene) { vor.toene = tn; T.toene.replaceChildren(...tn.split('\n').filter(Boolean).slice(-3).map(t => el('span', t))); }
    if (d.kreuz !== vor.kreuz) klasse(T.kreuz, 'da', !!d.kreuz); an(T.ort, false); klasse(T.wort, 'da', zeit < (T.wort._bis || 0));
    inwelt(d, I); klasse(hud, 'kampf', kampf); klasse(hud, 'liegt', I.ab > .15); klasse(hud, 'boss', !!d.hueter); klasse(hud, 'peilt', !!KO && !d.hueter); if (da) { rand(d, I); platz(d); }
    { /* Meldungen stehen ueber dem, was gerade gesagt wird */ const s = d.rede ? T.rede : d.klang ? T.klang : d.hinweis ? T.tipp : null, sk = s ? [(d.rede || d.klang || {}).t || d.hinweis, W, H, u, vor.platz].join() : ''; if (sk !== vor.sk) { vor.sk = sk; mass(ui.element, '--hin', s ? (H - s.offsetTop + 10 * u).toFixed(0) + 'px' : ''); } }
    vor.l = I.l; vor.lv = I.lv; vor.xp = I.xp; vor.st = I.st; vor.kreuz = d.kreuz;
  }
  function altern(dt) {
    if (warten.length && moment.art !== 'sieg' && (warteT -= dt) < 0) { warteT = .22; fund(warten.shift()); }
    for (let i = F.length; i-- > 0;) { const f = F[i]; if ((f.t += dt) > f.d) { klasse(f.e, 'weg', true); if (f.t > f.d + .4) { f.e.remove(); F.splice(i, 1); } } } for (const [k, w] of WA) if ((w.t += dt) > 3) { klasse(w.e, 'weg', true); if (w.t > 3.4) { w.e.remove(); WA.delete(k); } }
    for (const k in L) { const l = L[k]; if ((l.t += dt) > 2.6) { klasse(l.e, 'weg', true); if (l.t > 3) { l.e.remove(); delete L[k]; } } } for (const b of bisse) if (b.t < 1.2 && (b.t += dt) >= 1.2) b.e.classList.remove('da');
  }
  // Wie viel Platz bleibt, sagen die Teile selbst: gemessen wird, wo Hand, Griffe und Hueterbalken wirklich anfangen, und nur, wenn sich daran etwas aendert
  const steht = e => !e.hidden && e.offsetWidth > 0;
  function rand(d, I) {
    const s = [W, H, u, finger, I.lv].join(); if (s === vor.rand) return; vor.rand = s; const rem = 16 * u, reihe = T.hand.lastChild, l = T.kante.offsetLeft + T.kante.lastChild.lastChild.offsetLeft, r = finger ? W / 2 - T.hueter.offsetWidth / 2 - rem : T.hand.offsetLeft + reihe.offsetLeft - 1.8 * rem; // die Webkante webt so schmal, dass sie davor endet
    mass(T.kante, '--z', Math.max(1.2 * rem, Math.min(3.2 * rem, (r - l) / I.lv)).toFixed(2) + 'px');
  }
  // Das Papier steht in der Mitte. Reicht die Webkante dorthin, rueckt es daneben; ist dort zu wenig Platz, darueber. Mit Fingern liegt es, wie Untertitel, Hinweis und Meldungen, zwischen linkem Rand und Griffen
  function platz(d) {
    const rem = 16 * u; if (finger) {
      const s = [W, H, u, !!d.rede, vor.wo, griffNr, T.griffe.className, !!d.ich.k, !!d.krug, !!d.hand, !!d.kraft].join(); if (s === vor.platz) return; vor.platz = s; const G = [...T.griffe.children].filter(e => steht(e) && !e.classList.contains('oben')); if (!d.rede) G.push(...[T.krug, T.kraft, T.waffe, ...T.kunst].filter(e => e._k && e._k.da));
      const l = T.kante.offsetLeft, kante = Math.min(W - l, ...G.map(e => e.offsetLeft)), schmal = kante - l < 27 * rem, r = schmal ? W - l : kante - 1.2 * rem, breit = Math.min(52 * rem, r - l); // im Hochformat bleibt neben den Griffen kein Satz stehen: dann darueber
      klasse(hud, 'hebt', schmal); mass(ui.element, '--mb', breit.toFixed(0) + 'px'); mass(ui.element, '--mx', Math.max(l + breit / 2, Math.min(r - breit / 2, W / 2)).toFixed(0) + 'px'); mass(hud, '--ru', (schmal ? H - Math.min(...G.map(e => e.offsetTop)) + rem : 0).toFixed(0) + 'px'); return;
    }
    if (!d.rede) return; const kante = [T.leben, T.glanz, T.marke, T.ausdauer].some(e => e._k && e._k.da), s = [W, H, u, vor.rand, kante].join(); if (s === vor.platz) return; vor.platz = s; const breit = Math.min(66 * rem, .62 * W), r = kante ? T.kante.lastChild.getBoundingClientRect() : null, L = r ? r.right + 1.8 * rem : 0, frei = W - L - 3.4 * rem, neben = r && L > (W - breit) / 2, hoch = neben && frei < Math.min(breit, 44 * rem);
    klasse(hud, 'hebt', hoch); mass(ui.element, '--mx', (neben && !hoch ? L + Math.min(breit, frei) / 2 : W / 2).toFixed(0) + 'px'); mass(ui.element, '--mb', (neben && !hoch ? Math.min(breit, frei) : breit).toFixed(0) + 'px'); mass(hud, '--ru', (hoch ? H - r.top + .6 * rem : 0).toFixed(0) + 'px');
  }
  const weg = (e, z) => { mass(e.firstChild, '--w', (z.w || 0).toFixed(2) + 'rad'); schreibe(e.lastChild, z.m < 6 ? 'Hier' : weit(z.m) + (z.h > 4 ? ', oben' : z.h < -4 ? ', unten' : '')); }, peil = (e, w) => { const k = Math.max(-.49, Math.min(.49, w / 2.6)); klasse(e, 'am-rand', Math.abs(w) > 1.27); mass(e, '--x', (k * 100).toFixed(1) + '%'); };
  function zustaende(L2) { const s = L2.map(q => q.z).join(); if (s !== vor.zs) { vor.zs = s; T.zustand.replaceChildren(...L2.map(q => { const e = el('span.zustand.' + q.z, svg('0 0 64 64', [KREIS, 'leer', 60], [KREIS, 'voll', 60]), zeichen(q.z)); e.title = q.n || ''; return e; })); } L2.forEach((q, i) => { const e = T.zustand.children[i]; if (e) halt(e.firstChild.lastChild, ((q.k ?? 1) * 60).toFixed(0) + ' 99'); }); }

  function hand(d, wach) {
    const h = d.hand, k = d.kunst, kr = d.kraft, kg = d.krug, w = finger || wach || !!(kr && kr.an) || !!(kg && kg.zielt); if (h && (vor.hn !== h.n || vor.hz !== (h.zwei && h.zwei.n))) { const neu = vor.hn !== undefined; vor.hn = h.n; vor.hz = h.zwei && h.zwei.n; T.waffe.className = 'flick waffe s' + h.r + (T.waffe._k && T.waffe._k.da ? ' da' : ''); wechsle(T.waffe.querySelector('.tuch .z'), h.z); wechsle(T.elem, h.el || ''); T.elem.setAttribute('data-el', h.el || ''); klasse(T.zwei, 'da', !!h.zwei); if (h.zwei) { T.zwei.className = 'zwei da s' + h.zwei.r; T.zwei._k = { da: true }; wechsle(T.zwei.firstChild, h.zwei.z); } if (neu) { T.waffe._bis = zeit + 2.5; if (!opt.ruhig) T.waffe.firstChild.animate([{ transform: 'rotateY(80deg)' }, { transform: 'none' }], { duration: 170, easing: 'ease-out' }); } }
    an(T.waffe, !!h && w, 2); for (let i = 0; i < 3; ++i) { const e = T.kunst[i], q = k && k[i]; an(e, !!q && w, 2); if (!q) continue; if (e._id !== q.id) { e._id = q.id; wechsle(e._d, q.id); wechsle(e._v, q.id); e.title = q.n; } const zu = q.ab !== undefined; klasse(e, 'zu2', zu); schreibe(e._a, zu ? String(q.ab) : ''); mass(e._v, '--k', (zu ? 0 : q.k).toFixed(2)); if (e._f !== (zu ? -1 : q.k)) { e._f = zu ? -1 : q.k; halt(e._n, naht(zu ? 0 : q.k)); } if (!!q.ok !== !!e._ok) { e._ok = !!q.ok; klasse(e, 'bereit', e._ok); if (e._ok && wach) { e.classList.remove('blitzt'); void e.offsetWidth; e.classList.add('blitzt'); klang('ui.bereit'); } } klasse(e, 'jetzt', !!q.jetzt); }
    an(T.krug, !!kg && (w || kg.n !== vor.kn), 2); if (kg) { schreibe(T.krug.children[1], kg.frei ? 'frei' : String(kg.n)); klasse(T.krug, 'leer', !kg.n && !kg.frei); klasse(T.krug, 'jetzt', !!kg.zielt); vor.kn = kg.n; }
    an(T.kraft, !!kr && w, 2); if (kr) { if (vor.ki !== kr.i || vor.kd !== kr.da.length) { const neu = vor.ki !== undefined; vor.ki = kr.i; vor.kd = kr.da.length; wechsle(T.kraft.firstChild, KRAFT[kr.i] || 'stern'); T.kraftwahl.firstChild.replaceChildren(...kr.da.map(n => { const z = zeichen(KRAFT[n] || 'stern'); if (n === kr.i) z.classList.add('an'); return z; })); schreibe(T.kraftwahl.children[1], (kraefte[kr.i] || {}).n || ''); if (neu) { T.kraftwahl._bis = zeit + 1.8; T.kraft._bis = zeit + 2.2; } } klasse(T.kraft, 'jetzt', !!kr.an); mass(T.kraft, '--m', (kr.m || 0).toFixed(2)); klasse(T.kraft, 'traegt', !!kr.m); } klasse(T.griffe, 'waehlt', !!kr && kr.da.length > 1); an(T.kraftwahl, false);
  }
  function hueter(b) {
    an(T.hueter, !!b); if (!b) { vor.hid = ''; return; } const K = T.hueter.children[0].children, L2 = T.hueter.children[1]; if (vor.hid !== b.id) { vor.hid = b.id; schreibe(K[1], b.n); schreibe(K[2], b.t); T.hueter.dataset.art = b.a; L2.lastChild.replaceChildren(...Array.from({ length: b.teile - 1 }, (_, i) => { const e = el('i'); e.style.left = ((i + 1) / b.teile * 100).toFixed(2) + '%'; return e; })); vor.hk = 2; }
    schreibe(K[0], String(b.st)); stark(T.hueter, b.stark); mass(T.hueter, '--da', b.da.toFixed(2)); if (vor.hk !== b.k) { fuelle(L2, b.k); vor.hk = b.k; } const H2 = T.hueter.children[2]; fuelle(H2, b.h); klasse(T.hueter, 'offen3', !!b.offen); if (b.offen) schreibe(T.hueter.children[3], b.wort || ''); klasse(T.hueter, 'hit', !!b.hit);
  }

  function inwelt(d, I) {
    let n = 0; // Am Handy liegen rechts und oben Griffe und Leben: derselbe Weg von der Mitte aus, nur ein engerer Rahmen
    const eng = p => { const a = p.x - .5, b = p.y - .5, k = Math.max(a > 0 ? a / .12 : a / -.44, b > 0 ? b / .2 : b / -.3); return k > 1 ? { x: .5 + a / k, y: .5 + b / k, rand: Math.atan2(a * W, -b * H) } : { x: p.x, y: p.y }; };
    for (const p of d.punkte || []) { const e = punkte.hol(n++), art = p.a; const o = finger && (art === 'ziel' || art === 'bitte') ? eng(p) : p, x = o.x * W, y = o.y * H; if (e._a !== art + (p.r ?? '')) { e._a = art + (p.r ?? ''); e.className = 'punkt ' + art + (p.r !== undefined ? ' s' + p.r : ''); e._k = {}; wechsle(e.children[1], art === 'ziel' ? 'drachen' : art === 'bitte' ? 'bitte' : art === 'paket' ? 'faden' : 'stern'); } klasse(e, 'da', true); klasse(e, 'am-rand', o.rand !== undefined); if (o.rand !== undefined) mass(e.firstChild, '--w', o.rand.toFixed(2) + 'rad'); schreibe(e.children[2], art === 'beute' ? (p.m < 5 ? p.n : '') : p.n || ''); schreibe(e.children[3], art === 'beute' || art === 'paket' ? '' : weit(p.m)); ort(e, x, y); } punkte.rest(n); n = 0;
    for (const f of d.gegner || []) { const e = gegner.hol(n++), K = e.firstChild.children; if (e._id !== f.id) { e._id = f.id; klasse(e, 'neu', false); e.children[1].style.setProperty('--k', f.k); if (e._m) delete e._m['--k']; } klasse(e, 'da', true); klasse(e, 'fest2', !!f.fest); schreibe(K[0], f.st ? String(f.st) : ''); schreibe(K[1], f.n); stark(e, f.stark); fuelle(e.children[1], f.k); ort(e, f.x * W, Math.max(f.y * H, 3.4 * 16 * u)); } gegner.rest(n); n = 0;
    klasse(T.fest, 'da', !!d.fest); if (d.fest) { klasse(T.fest, 'gross', !!d.fest.gross); ort(T.fest, d.fest.x * W, d.fest.y * H); }
    for (const z of d.zahlen || []) { const [id, x, y, w, art, t] = z; if (art < 2 && !opt.zahlen) continue; const e = zahlen.hol(n++), a = Math.min(1, t / (art === 1 ? 1.35 : 1.05)), auf = (1 - (1 - a) * (1 - a)) * (opt.ruhig ? 1.6 : 4.2) * 16 * u, seite = opt.ruhig ? 0 : ((id * 37) % 11 - 5) * .34 * 16 * u * a, pop = opt.ruhig ? 1 : 1 + Math.max(0, .16 - t) * 3.2; if (e._art !== art) { e._art = art; e.className = 'zahl a' + art; e._k = {}; } klasse(e, 'da', true); schreibe(e.firstChild, (art >= 2 ? '+' : '') + zahl(w)); ort(e, x * W + seite, y * H - auf, ` scale(${pop.toFixed(2)})`); mass(e, 'opacity', (a > .7 ? (1 - a) / .3 : 1).toFixed(2)); } zahlen.rest(n); n = 0;
    const X = d.freunde || []; if (X.length || vor.fr) { vor.fr = X.length; while (T.freunde.children.length > X.length) T.freunde.lastChild.remove(); X.forEach((f, i) => { let e = T.freunde.children[i]; if (!e) T.freunde.append(e = el('div.f1', el('span.st'), el('b'), el('div.faden2', el('i')))); schreibe(e.children[0], f.st ? String(f.st) : ''); schreibe(e.children[1], f.n); fuelle(e.children[2], f.l); klasse(e, 'ab2', !!f.ab); if (f.x !== undefined) { const q = leute.hol(n++); klasse(q, 'da', true); schreibe(q.children[0], f.st ? String(f.st) : ''); schreibe(q.children[1], f.n); fuelle(q.children[2], f.l); schreibe(q.children[3], f.ab ? 'liegt am Boden' : f.m > 12 ? weit(f.m) : ''); klasse(q, 'ab2', !!f.ab); ort(q, f.x * W, f.y * H); } }); } leute.rest(n);
    const t = d.tat; klasse(T.tat, 'da', !!t); klasse(T.griffe, 'tat2', !!t); klasse(T.griffe, 'erfasst', !!d.fest); klasse(T.griffe, 'redet', !!d.rede); if (t) { if (t.x !== undefined) ort(T.tat, Math.max(.08, Math.min(finger ? .5 : .84, t.x)) * W, Math.max(.12, Math.min(.74, t.y)) * H); if (t.t !== undefined) schreibe(T.tat.children[1].firstChild, t.t); schreibe(T.tat.children[1].lastChild, t.warum || (t.halten && !t.haelt ? 'halten' : '')); klasse(T.tat, 'geht-nicht', !!t.warum); klasse(T.tat, 'halten', !!t.halten || !!t.haelt); const endlos = !!t.haelt && t.k === undefined; halt(T.tat.firstChild.firstChild.lastChild, endlos ? '15 45' : ((t.k || 0) * 60).toFixed(1) + ' 99'); klasse(T.tat, 'endlos', endlos); mass(T.zugriff, '--k', endlos ? '.25' : (t.k || 0).toFixed(3)); klasse(T.zugriff, 'endlos', endlos); } klasse(T.zugriff, 'haelt', !!t && !!t.haelt); if ((I.wo || '') !== vor.wo) { vor.wo = I.wo || ''; T.griffe.dataset.wo = vor.wo; }
    const D = d.droht || []; for (let i = 0; i < 4; ++i) { const e = drohen[i], q = D[i]; klasse(e, 'da', !!q); if (q) { mass(e, '--w', q.w.toFixed(2) + 'rad'); mass(e, '--k', q.k.toFixed(2)); klasse(e, 'gleich', q.k > .72); } }
  }

  return {
    groesse(w, h, q) { W = w; H = h; u = q; klasse(hud, 'schmal', w / q < 1860); /* Kompassband und Auftrag haben nicht mehr nebeneinander Platz */ }, geraet(g) { finger = g === 'finger'; klasse(hud, 'finger', finger); }, verdeckt(b) { verdeckt = b; }, einstellen() {}, fest(f) { kraefte = {}; for (const k of f.kraefte || []) kraefte[k.id] = k; vor.ki = undefined; if (f.tasten) { const da = new Set(f.tasten.map(t => t.id)); for (const e of T.griffe.children) e.hidden = !da.has(e.dataset.tu); ++griffNr; } /* nur Griffe, deren Handlung der Kern kennt */ }, takt, element: hud,
  };
}
