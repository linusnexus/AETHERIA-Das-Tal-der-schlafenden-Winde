// Minikarte oben rechts: dieselbe gestickte Karte wie die grosse, um die Figur herum und mit dem Blick gedreht. Der rote Faden fuehrt ueber die Wege zum Ziel.
// Daten: uiBild.karte (Blatt, Ort, Figur, Blick, jedes Bild), Seite «wegweiser» (Zug und Ziele, jede Sekunde), Seite «karte» (Bekanntes und Orte, selten)
import { el, zeichen, schreibe, klasse } from './bausteine.js';
import { kartenblatt, dunkel } from './kartenblatt.js';
const ORT = { dorf: 'dorf', hueter: 'hueter', portal: 'portal', tor: 'sturm', rast: 'rastlicht', riss: 'riss', turm: 'turm', stern: 'sternblume' }, ZIEL = { marke: 'nadel', gesuch: 'kopfgeld', ziel: 'drachen' };
const weit = m => m >= 1000 ? (m / 1000).toFixed(1).replace('.', ',') + ' km' : Math.round(m / 5) * 5 + ' m', RADIUS = 92; // Meter vom Mittelpunkt bis zum Rand, zu Fuss

export function minikarte({ seite, opt }) {
  const bild = el('canvas'), dreh = el('div.mk-dreh', bild), lage = el('div.mk-lage'), ich = el('i.mk-ich'), nord = el('b.mk-nord', 'N'), wie = el('span.mk-weit'), e = el('div.minikarte', { 'aria-hidden': 'true' }, el('div.mk-rund', dreh), el('i.mk-rand'), lage, nord, ich, wie);
  let K = null, Z = null, orte = [], b = -1, t1 = 9, t2 = 99, warte = 1.2, neu = true, D = 0, zoom = 1, bx = 1e9, by = 0, bk = 0; const nadel = new Map(); new ResizeObserver(() => { neu = true; D = 0; }).observe(e);
  const lies = n => { try { return typeof n === 'string' ? JSON.parse(seite(n) || 'null') : null; } catch (f) { console.error('Minikarte ' + n + ': ' + f.message); return null; } };
  const setze = (id, z, x, y, k, rand, M, c, s) => { // ein Zeichen an seinen Ort; rand: bleibt am Ring stehen, wenn es weiter weg liegt
    let u = (y - M.y) * K.sicht.k, v = -(x - M.x) * K.sicht.k; const X = u * c - v * s, Y = u * s + v * c, r = Math.hypot(X, Y), R = D / 2; let f = 1; if (r > R - 4) { if (!rand) { const q = nadel.get(id); if (q) q.e.hidden = true; return; } f = (R - 2) / r; } let q = nadel.get(id); if (!q) { q = { e: el('i.mk-z.' + k, zeichen(z)) }; lage.append(q.e); nadel.set(id, q); } if (q.z !== z) { if (q.z) q.e.replaceChildren(zeichen(z)); q.z = z; } q.e.hidden = false; q.da = true; q.e.style.transform = `translate(${(X * f).toFixed(1)}px,${(Y * f).toFixed(1)}px) translate(-50%,-50%)`; klasse(q.e, 'am-rand', f < 1);
  };
  return { e, takt(dt, M, sichtbar) { // M: uiBild.karte
    if (!M || !sichtbar) { t1 = 9; return; } if ((warte -= dt) > 0) return; if (!K) { K = kartenblatt(bild); K.alleWege = true; K.neu(() => { neu = true; }); K.wege(lies('kartenwege')); }
    if (M.b !== b) { b = M.b; t1 = t2 = 99; neu = true; K.sicht.b = b; klasse(e, 'nacht', dunkel(b)); if (b > 2 && !K.hatPlan(b)) K.plan(lies('kartenplan.' + b)); }
    if ((t2 += dt) > 15) { t2 = 0; const q = lies('karte'); if (q) { for (const n in q.kennt) K.kennt(+n, q.kennt[n]); orte = q.orte.filter(o => o.b === b && ORT[o.t]); neu = true; } } else if ((t1 += dt) > .8) { t1 = 0; Z = lies('wegweiser'); K.zug(Z && { ...Z, breit: Math.max(3, D / 62) }); schreibe(wie, Z && Z.art ? weit(Z.m) : ''); neu = true; }
    if (!D) { D = e.clientWidth; if (!D) return; K.groesse(D, D); neu = true; } const ziel = D / 2 / RADIUS * (M.v ? .5 : 1); zoom = bk ? zoom + (ziel - zoom) * (1 - Math.exp(-dt * 2.5)) : ziel; if (Math.abs(ziel - zoom) < ziel * .004) zoom = ziel;
    if (neu || Math.hypot(M.x - bx, M.y - by) * zoom > .45 || Math.abs(zoom / bk - 1) > .01) { neu = false; bx = M.x; by = M.y; bk = zoom; Object.assign(K.sicht, { x: M.x, y: M.y, k: zoom }); K.male(); }
    const w = opt.ruhig ? 0 : -M.c, c = Math.cos(w), s = Math.sin(w); dreh.style.transform = `rotate(${w.toFixed(3)}rad)`; ich.style.transform = `translate(-50%,-50%) rotate(${(M.w + w).toFixed(3)}rad)`; { const R = D / 2; nord.style.transform = `translate(${(R * c).toFixed(1)}px,${(R * s).toFixed(1)}px) translate(-50%,-50%)`; } // Norden ist +Y, auf dem Blatt rechts
    for (const q of nadel.values()) q.da = false; for (const o of orte) setze(o.id, ORT[o.t], o.x, o.y, o.t + (o.fertig ? '.fertig' : ''), false, M, c, s);
    if (Z) { if (Z.bitte) setze('.bitte', 'bitte', Z.bitte.x, Z.bitte.y, 'bitte', true, M, c, s); if (Z.geschichte) setze('.g', 'drachen', Z.geschichte.x, Z.geschichte.y, 'ziel', true, M, c, s); for (const [i, p] of (Z.leute || []).entries()) setze('.p' + i, 'koop', p.x, p.y, 'leute', true, M, c, s); if (Z.ziel) setze('.ziel.' + Z.art, ZIEL[Z.art], Z.ziel.x, Z.ziel.y, Z.art + '.haupt', true, M, c, s); }
    for (const [id, q] of nadel) if (!q.da) { if (id[0] === '.' || !orte.some(o => o.id === id)) { q.e.remove(); nadel.delete(id); } else q.e.hidden = true; }
  } };
}
