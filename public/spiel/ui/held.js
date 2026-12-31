// Baukasten am Spielanfang: zuerst neun Helden auf dem Balkon, dann Koerper, Gesicht, Haar, Farben, Kleider und Name.
// Der Kern haelt den Zustand (HeroStudio.h, Seite «held») und was es zu waehlen gibt («heldkatalog»), hier stehen nur die Griffe daran.
// Die Figur zeichnet das Spiel. .heldfrei ist der Platz, den diese Seite ihr laesst; seine Lage geht mit held.platz an den Kern.
import { stil } from './stil.js';

const WAFFE = { sword: 'schwert', great: 'grossschwert', twin: 'zwillinge', spear: 'speer', hammer: 'hammer', bow: 'bogen', staff: 'stab', scythe: 'sense', axe: 'axt', rings: 'ringe', crossbow: 'armbrust', claws: 'klauen', chain: 'kette', shield: 'schwertschild' };
const LICHT = { morgen: 'licht', mittag: 'warm', nacht: 'nacht' };
let T = null; const innen = { gesicht: '1', haar: 'haar', farbe: 'haut', kleidung: 'oben' }; // welche zweite Ebene zuletzt offen war

export default {
	id: 'held', titel: 'Deine Figur', licht: true, fest: true,
	aufbau(w, api) {
		w.style.opacity = 0; stil('held.css').then(() => { w.style.opacity = ''; if (T) T.platz = ''; }); const { el } = api, ab = []; w.classList.add('held');
		const frei = el('div.heldfrei', { 'aria-hidden': 'true' }), leib = el('div.heldleib'), griffe = el('div.heldgriffe'); w.append(leib, frei, griffe); T = { w, api, el, frei, leib, griffe, kat: api.seite('heldkatalog'), d: null, form: '', nach: [], platz: '', zieht: false, ab, dreh: 0 };
		ziehen(frei); const hoch = () => { if (T) T.zieht = false; }, tief = () => { if (T) T.zieht = true; }; w.addEventListener('pointerdown', tief, true); addEventListener('pointerup', hoch); addEventListener('pointercancel', hoch); ab.push(() => { removeEventListener('pointerup', hoch); removeEventListener('pointercancel', hoch); });
		const taste = e => { if (!T || w.inert || e.target instanceof HTMLInputElement || !T.d || T.d.schritt !== 'bau') return; const k = e.key.toLowerCase(); if (k === 'z' || k === 'y') { e.preventDefault(); e.stopPropagation(); los(k === 'z' && !e.shiftKey ? 'zurueck' : 'vor'); } else if (k === ',' || k === '.') { e.preventDefault(); tu('dreh', k === ',' ? .2 : -.2); } }; addEventListener('keydown', taste); ab.push(() => removeEventListener('keydown', taste));
	},
	neu(d) { if (!T || !d) return; T.d = d; if (!T.kat) T.kat = T.api.seite('heldkatalog'); if (T.kat) zeige(); },
	taste(n) {
		if (!T || !T.d) return false; const wahl = T.d.schritt === 'wahl', a = document.activeElement;
		if (wahl && (n === 'links' || n === 'rechts') && !a?.closest?.('.heldgriffe')) { blaettere(n === 'links' ? -1 : 1); return true; }
		if (n === 'zurueck') { zurueck(); return true; } if (wahl) return false; if (n === 'eins') { wuerfle(); return true; } if (n === 'zwei') { vergleiche(!T.d.vergleich); return true; } if (n === 'ansicht') { los('zurueck'); return true; } return false;
	},
	takt(dt) {
		if (!T) return; const r = T.frei.getBoundingClientRect(), z = v => Math.min(1, Math.max(0, v)).toFixed(3), p = [z(r.left / innerWidth), z(r.top / innerHeight), z(r.right / innerWidth), z(r.bottom / innerHeight)].join(' '); if (r.width > 8 && p !== T.platz && T.api.befehl('held.platz', p)) T.platz = p;
		if (T.dreh) { T.api.befehl('held.dreh', T.dreh.toFixed(4)); T.dreh = 0; } if (T.api.geraet() !== 'pad') return; const P = [...(navigator.getGamepads ? navigator.getGamepads() : [])].find(q => q && q.connected && q.mapping === 'standard'), x = P ? P.axes[2] || 0 : 0; if (Math.abs(x) > .2 && Math.abs(x) > Math.abs(P.axes[3] || 0)) T.dreh -= x * Math.abs(x) * 3.2 * dt;
	},
	zu() { if (!T) return; for (const f of T.ab) f(); T = null; dispatchEvent(new Event('heldzu')); /* der Titel darunter stickt sich neu */ },
};

// ------------------------------------------------------------------ Befehle
const tu = (was, wert = '') => T.api.befehl('held.' + was, wert), setz = (k, v) => tu('setz', k + '=' + v);
function los(was, wert) { const geht = tu(was, wert); T.api.klang(geht ? 'ui.ok' : 'ui.nein'); return geht; }
const held = () => T.kat.helden[T.d.wahl] ?? T.kat.helden[0];
function blaettere(d) { const n = T.kat.helden.length; T.api.klang('ui.waehlen'); tu('waehle', (T.d.wahl + d + n) % n); }
const wuerfle = teil => { T.api.klang('ui.moment'); tu('wuerfel', teil ?? T.d.teil); };
const vergleiche = an => { T.api.klang('ui.schalter'); tu('vergleich', an ? 1 : 0); };
async function zurueck() {
	const { api, d } = T; if (d.schritt === 'wahl') { api.klang('ui.zurueck'); tu('titel'); return; }
	if (d.alt) { if (await api.frage({ titel: 'Später entscheiden?', text: 'Dein Spiel geht weiter wie bisher, mit dem gewohnten Aussehen. Hier wird danach nicht noch einmal gefragt.', ja: 'Weiterspielen', nein: 'Hier bleiben' }) && T) tu('spaeter'); return; }
	if (d.undo && !await api.frage({ titel: 'Zurück zu den Helden?', text: 'Was du an dieser Figur geändert hast, geht dabei verloren.', ja: 'Zurück', nein: 'Hier bleiben', gefahr: true })) return; if (T) los('helden');
}
// Ziehen dreht, das Rad und zwei Finger holen heran
function ziehen(e) {
	const F = new Map(); let weit = 0; const abstand = () => { const [a, b] = [...F.values()]; return Math.hypot(a.x - b.x, a.y - b.y); };
	e.addEventListener('pointerdown', q => { e.setPointerCapture(q.pointerId); F.set(q.pointerId, { x: q.clientX, y: q.clientY }); if (F.size === 2) weit = abstand(); e.classList.add('zieht'); });
	e.addEventListener('pointermove', q => { const p = F.get(q.pointerId); if (!p || !T) return; const dx = q.clientX - p.x; p.x = q.clientX; p.y = q.clientY; if (F.size === 1) T.dreh -= dx / Math.max(240, e.clientWidth) * 4.4; else if (F.size === 2) { const n = abstand(); if (Math.abs(n - weit) > 6) { tu('naehe', ((n - weit) / 260).toFixed(3)); weit = n; } } });
	const weg = q => { F.delete(q.pointerId); if (!F.size) e.classList.remove('zieht'); }; e.addEventListener('pointerup', weg); e.addEventListener('pointercancel', weg); e.addEventListener('wheel', q => { q.preventDefault(); tu('naehe', q.deltaY < 0 ? .14 : -.14); }, { passive: false });
}

// ------------------------------------------------------------------ Aufbau: neu gebaut wird nur, wenn sich die Gestalt der Seite aendert, sonst gehen bloss Werte hinein
function zeige() {
	const { d, w } = T, form = d.schritt === 'wahl' ? 'wahl' : ['bau', d.alt, d.teil, innen[d.teil] ?? '', d.teil === 'farbe' || d.teil === 'volk' ? d.w.volk : ''].join('|');
	if (form !== T.form) { const teil = d.schritt + d.teil, weiter = T.teil === teil; T.form = form; T.teil = teil; T.nach = []; w.classList.toggle('waehlt', d.schritt === 'wahl'); (d.schritt === 'wahl' ? wahlseite : bauseite)(weiter); griffe(); T.platz = ''; }
	for (const f of T.nach) f(d.w, d);
}
const merke = f => { T.nach.push(f); };

function wahlseite() {
	const { el, api, leib, kat } = T, { reiter, knopf, zeichen, fuss } = api, namen = reiter(kat.helden.map((h, i) => ({ id: String(i), name: h.n })), String(T.d.wahl), i => tu('waehle', i)), blatt = el('div.papier.herkunft');
	const weiter = knopf(' ', () => tu('gleich'), { art: 'haupt', zuerst: true, id: 'gleich' }), bau = knopf(' ', () => tu('nimm'), { id: 'nimm' });
	merke((_, d) => {
		const h = held(); if (blatt.dataset.h === h.id) return; namen.waehle(String(d.wahl)); insBild(leib); blatt.dataset.h = h.id; const wf = kat.waffen.find(q => q.id === h.waffe);
		blatt.replaceChildren(el('h1', h.n), el('p.volk', h.volk), el('p', h.aus), el('p.satz', '«' + h.satz + '»'), el('div.mitgift', zeichen(WAFFE[h.waffe] ?? 'schwert'), el('span', el('b', h.waffeN), el('small', wf?.t))), el('div.werte', kat.werte.map((q, i) => el('span', el('small', q.n), perlen(h.werte[i], kat.wertMax)))), gabe(kat.voelker.find(q => q.n === h.volk)) ?? '');
		api.schreibe(weiter.querySelector('span'), 'Mit ' + h.n + ' losgehen'); api.schreibe(bau.querySelector('span'), h.n + ' umgestalten');
	});
	leib.replaceChildren(el('div.wahlkopf', el('h2', 'Wer bricht auf?'), namen), el('div.wahlblatt', blatt, el('div.knopfreihe', weiter, bau, knopf('Ganz eigene Figur', () => tu('eigen'), { id: 'eigen' }))), fuss([{ taste: 'zurueck', text: 'Zurück', tat: zurueck }])); namen.rutsche = blaettere;
}
const perlen = (n, von) => T.el('i.perlen', { 'aria-label': n + ' von ' + von }, Array.from({ length: von }, (_, i) => T.el('i' + (i < n ? '.an' : ''))));

function bauseite(weiter) {
	const { el, api, leib, kat, d } = T, alt = leib.querySelector('.inhalt'), rollt = weiter && alt ? alt.scrollTop : 0, b = api.blatt({ titel: d.alt ? 'Wie siehst du aus?' : 'Deine Figur', unter: d.alt ? 'Dein Spielstand kennt noch kein Gesicht. Such dir eins aus, alles andere bleibt, wie es war.' : '', art: 'halb', reiter: api.reiter(kat.teile.map(q => ({ id: q.id, name: q.n })), d.teil, t => tu('teil', t)), fuss: [{ taste: 'zurueck', text: d.alt ? 'Später' : 'Helden', tat: zurueck }, { taste: 'eins', text: 'Teil auswürfeln', tat: () => wuerfle() }, { taste: 'zwei', text: 'Vergleichen', tat: () => vergleiche(!T.d.vergleich) }] });
	b.inhalt.append(...SEITEN[d.teil]().flat().filter(Boolean)); leib.replaceChildren(b); b.inhalt.scrollTop = rollt; insBild(b);
}
function griffe() {
	const { api, el, griffe: g, kat, d } = T, { knopf, zeichen } = api, rund = (z, text, tat, id) => { const k = api.sperre(el('button.rundgriff.f', { type: 'button', title: text, 'aria-label': text, 'data-id': id }, zeichen(z)), false); k.addEventListener('click', tat); return k; };
	const L = kat.lichter, licht = rund('licht', 'Licht', () => { const i = L.findIndex(q => q.id === T.d.licht); api.klang('ui.schalter'); tu('licht', L[(i + 1) % L.length].id); }, 'licht'); merke((_, q) => { const l = L.find(e => e.id === q.licht); if (licht.dataset.l === q.licht) return; licht.dataset.l = q.licht; licht.replaceChildren(zeichen(LICHT[q.licht] ?? 'licht')); licht.title = l?.n; licht.setAttribute('aria-label', 'Licht: ' + l?.n); });
	const drehe = [rund('padlinks', 'Nach links drehen', () => tu('dreh', .45), 'dl'), rund('padrechts', 'Nach rechts drehen', () => tu('dreh', -.45), 'dr')]; drehe[0].replaceChildren(zeichen('links')); drehe[1].replaceChildren(zeichen('rechts'));
	if (d.schritt === 'wahl') { const naechst = [rund('links', 'Voriger Held', () => blaettere(-1), 'vh'), rund('rechts', 'Nächster Held', () => blaettere(1), 'nh')]; g.replaceChildren(...naechst, licht); return; }
	const undo = rund('wieder', 'Rückgängig', () => los('zurueck'), 'undo'), redo = rund('wieder', 'Wiederholen', () => los('vor'), 'redo'), nah = rund('lupe', 'Näher heran', () => { T.nah = !T.nah; tu('naehe', T.nah ? .5 : -.5); }, 'nah'), alles = knopf('Zufall', () => wuerfle(''), { zeichen: 'stern', id: 'zufall', klang: '' }), fertig = knopf(d.alt ? 'So sehe ich aus' : 'Losgehen', () => abschluss(), { art: 'haupt', id: 'fertig' }); undo.classList.add('gespiegelt');
	merke((_, q) => { api.sperre(undo, !q.undo); api.sperre(redo, !q.redo); }); g.replaceChildren(undo, redo, ...drehe, nah, licht, alles, fertig); const v = el('div.vorher', 'So fing es an'); g.prepend(v); merke((_, q) => { v.hidden = !q.vergleich; });
}
async function abschluss() {
	const { api, d } = T; if (d.teil !== 'name' && !d.alt && !T.gefragt) { T.gefragt = true; tu('teil', 'name'); return; } // einmal am Namen vorbei
	const offen = T.w.querySelector('input:focus'); if (offen) offen.blur(); if (d.w.frei > 0 && !d.alt && !await api.frage({ titel: 'Noch nicht alles verteilt', text: d.w.frei === 1 ? 'Ein Punkt ist noch frei. Losgehen verteilt ihn für dich.' : d.w.frei + ' Punkte sind noch frei. Losgehen verteilt sie für dich.', ja: 'Losgehen', nein: 'Selbst verteilen' })) return; if (T) { api.klang('ui.moment'); tu('fertig'); }
}

// ------------------------------------------------------------------ Griffe
const titel = (t, unter) => T.el('h3.abschnitt', t, unter && T.el('small', unter));
function schieber(k, name, von, bis, o = {}) {
	const e = T.api.regler({ id: k, name, unter: o.unter, von, bis, schritt: o.schritt ?? .02, wert: T.d.w[k] ?? 0, zeige: o.zeige ?? (von < 0 ? v => (v > .004 ? '+' : v < -.004 ? '−' : '') + Math.abs(Math.round(v * 100)) : v => Math.round(v * 100) + ' %'), tat: v => setz(k, v) });
	const schritt = o.schritt ?? .02; e._quer = d => { const v = Math.min(bis, Math.max(von, Math.round(((T.d.w[k] ?? 0) + d * Math.max(.05, schritt)) * 100) / 100)); T.d.w[k] = v; e.setze(v); T.api.klang('ui.regler'); setz(k, v); return true; };
	merke(w => { if (!(T.zieht && document.activeElement === e)) e.setze(w[k] ?? 0); }); return e;
}
const form = k => { const f = T.kat.formen.find(q => q.k === k); return f && schieber(k, f.n, f.von, f.bis, { unter: f.lo + ' bis ' + f.hi }); };
const formen = g => T.kat.formen.filter(f => f.g === g && f.k !== 'form.geschlecht' && f.k !== 'form.alter').map(f => form(f.k));
function faecher(k, L, o = {}) { // Auswahl nach Namen
	const { el, api } = T, e = el('div.faecher' + (o.gross ? '.gross' : ''), { 'data-gruppe': '' }, L.map(q => { const b = el('button.fach.f', { type: 'button', 'data-v': q.id, 'data-id': k + ':' + q.id }, q.z && api.zeichen(q.z), o.gross ? el('span', el('b', q.n), q.t && el('small', q.t)) : q.n); b.addEventListener('click', () => { api.klang('ui.ok'); setz(k, q.id); }); return b; }));
	merke(w => { for (const b of e.children) { const an = b.dataset.v === String(w[k] ?? ''); if (b.classList.contains('an') !== an) b.classList.toggle('an', an); b.setAttribute('aria-pressed', an); } }); return e;
}
const bildnis = i => T.el('i.bildnis', { 'aria-hidden': 'true', stil: { '--n': i } }), gabe = q => q?.gabe && T.el('div.gabe', T.api.zeichen('stern'), T.el('span', T.el('b', q.gabe), T.el('small', q.gabet)));
function voelker() { // sieben Bildnisse, darunter Herkunft und Vorteil. Wer nur hinschaut (Fokus oder Zeiger), liest schon mit, gewaehlt wird erst mit dem Druck
	const { el, api, kat } = T, text = el('div.volktext', { 'aria-live': 'polite' }), lies = i => { const q = kat.voelker[i]; if (!q || text.dataset.v === String(i)) return; text.dataset.v = i; text.replaceChildren(el('h3', q.n), el('p', q.t), gabe(q) ?? ''); };
	const wer = () => Number(T.d.w.volk) || 0, e = el('div.voelker', { 'data-gruppe': '', role: 'group', 'aria-label': 'Volk' }, kat.voelker.map((q, i) => { const b = el('button.volkkarte.f', { type: 'button', 'data-zuerst': i === wer() ? '' : undefined, 'data-v': i, 'data-id': 'volk:' + i, 'aria-label': [q.n, q.t, q.gabe, q.gabet].filter(Boolean).join('. ') }, bildnis(i), el('b', q.n)); b.addEventListener('click', () => { api.klang('ui.ok'); setz('volk', i); }); b.addEventListener('focus', () => lies(i)); b.addEventListener('pointerenter', p => { if (p.pointerType === 'mouse') lies(i); }); b.addEventListener('pointerleave', p => { if (p.pointerType === 'mouse') lies(wer()); }); return b; }));
	merke(w => { for (const b of e.children) { const an = b.dataset.v === String(w.volk ?? 0); b.classList.toggle('an', an); b.setAttribute('aria-pressed', an); } lies(wer()); }); return el('div.volktafel', e, text);
}
const zahl = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16)), fern = (a, b) => { const p = zahl(a), q = zahl(b); return Math.abs(p[0] - q[0]) + Math.abs(p[1] - q[1]) + Math.abs(p[2] - q[2]); };
function toepfe(k, name, L, o = {}) { // Farbtoepfe. nummer: der Kern will die Stelle in der Reihe
	const { el, api } = T, e = el('div.toepfe', { 'data-gruppe': '' }, L.map((c, i) => { const b = el('button.topf.f', { type: 'button', 'aria-label': name + ' ' + (i + 1), 'data-id': k + ':' + i, 'data-c': c, stil: { '--c': c } }); b.addEventListener('click', () => { api.klang('ui.ok'); setz(k, o.nummer ? i : c); }); return b; }));
	if (o.frei) { const f = el('input.freifarbe', { type: 'color', 'aria-label': name + ', eigene Farbe', title: 'Eigene Farbe', 'data-id': k + ':frei' }); f.addEventListener('input', () => setz(k, f.value)); e.append(el('label.topf.frei', api.zeichen('farbe'), f)); merke(w => { if (w[k] && document.activeElement !== f) f.value = w[k]; }); }
	merke(w => { let best = null, wert = 14; for (const b of e.querySelectorAll('[data-c]')) { const n = w[k] ? fern(b.dataset.c, w[k]) : 99; if (n < wert) { wert = n; best = b; } } for (const b of e.children) b.classList.toggle('an', b === best); }); return el('div.farbzeile', el('span.name', name), e);
}
// Der gewaehlte Reiter steht auf schmalen Bildschirmen sonst ausserhalb
function insBild(e) { const r = e.querySelector('.reiter:not(.innen)'), an = r && r.querySelector('.an'); if (an) r.scrollLeft = an.offsetLeft - r.offsetLeft - (r.clientWidth - an.offsetWidth) / 2; }
function ebene(teil, L) { return T.api.reiter(L.map(([id, name]) => ({ id, name })), innen[teil], id => { innen[teil] = id; zeige(); }, { innen: true }); }
const bandmut = h => T.kat.haare.find(q => q.id === h)?.band;

const SEITEN = {
	volk() {
		const { kat, d } = T, v = kat.voelker[d.w.volk] ?? kat.voelker[0]; return [voelker(), form('form.geschlecht'), form('form.alter'), form('form.groesse'), toepfe('haut', 'Haut', v.haut, { nummer: true })];
	},
	koerper: () => formen(0),
	gesicht() {
		const { kat } = T, i = innen.gesicht, L = kat.gruppen.map((n, k) => [String(k), n]).slice(1); L.push(['haut', 'Spuren']);
		return [ebene('gesicht', L), i === 'haut' ? [schieber('roete', 'Röte', 0, 1), schieber('sprossen', 'Sommersprossen', 0, 1), titel('Narbe'), faecher('narbe.art', kat.narben.map((n, k) => ({ id: k, n }))), schieber('narbe', 'Wie deutlich', 0, 1), titel('Bemalung'), faecher('bemalung.art', kat.bemalungen.map((n, k) => ({ id: k, n }))), schieber('bemalung', 'Wie kräftig', 0, 1), toepfe('farbe.gesicht', 'Farbe', kat.voelker[T.d.w.volk]?.farben ?? kat.stoffe, { frei: true })] : formen(+i)];
	},
	haar() {
		const { kat } = T, i = innen.haar; const band = i === 'haar' && toepfe('band', 'Haarband', kat.schnuere, { frei: true }); if (band) merke(w => { band.hidden = !bandmut(w.haar); });
		return [ebene('haar', [['haar', 'Frisur'], ['bart', 'Bart'], ['brauen', 'Brauen'], ['ton', 'Farbe']]), i === 'haar' ? [faecher('haar', kat.haare), band] : i === 'bart' ? faecher('bart', kat.baerte) : i === 'brauen' ? [faecher('brauen', kat.brauen), form('form.brauen'), form('form.brauenlage')] : [toene(), toepfe('ansatz', 'Ansatz', kat.haarfarben, { frei: true }), toepfe('spitzen', 'Spitzen', kat.haarfarben, { frei: true }), schieber('grau', 'Grau', 0, 1), schieber('straehnen', 'Strähnen', 0, 1), toepfe('straehnen.farbe', 'Farbe der Strähnen', kat.haarfarben, { frei: true })]];
	},
	farbe() {
		const { kat, d } = T, v = kat.voelker[d.w.volk] ?? kat.voelker[0]; return [ebene('farbe', [['haut', 'Haut und Augen'], ['stoff', 'Kleider']]), innen.farbe === 'haut' ? [toepfe('haut', 'Haut', v.haut, { nummer: true }), toepfe('augen', 'Augen', v.augen, { nummer: true }), toepfe('lippen', 'Lippen', v.lippen, { nummer: true }), schieber('roete', 'Röte', 0, 1)] : [familien(), toepfe('stoff', 'Hauptstoff', kat.stoffe, { frei: true }), toepfe('zweit', 'Zweiter Stoff', kat.stoffe, { frei: true }), toepfe('schnur', 'Schnüre', kat.schnuere, { frei: true }), toepfe('leder', 'Leder', kat.leder, { frei: true }), titel('Muster'), faecher('motiv', kat.motive.map((n, k) => ({ id: k, n })))]];
	},
	kleidung() {
		const { kat } = T, G = { oben: ['hemd', 'jacke', 'umhang', 'schal'], unten: ['beine', 'schuhe', 'guertel'], klein: ['kopf', 'haende', 'tasche'] }; return [ebene('kleidung', [['oben', 'Oben'], ['unten', 'Unten'], ['klein', 'Beiwerk']]), G[innen.kleidung].map(id => haken(kat.haken.find(q => q.id === id)))];
	},
	name() {
		const { kat, api, el, d } = T, f = api.feld({ id: 'name', name: 'Name', wert: d.name, max: 20, tat: t => tu('name', t) }), i = f.querySelector('input'); merke((_, q) => { if (document.activeElement !== i) i.value = q.name; });
		const stimme = api.wahl({ id: 'stimme', name: 'Stimme', werte: kat.stimmen, i: d.w.stimme, tat: k => setz('stimme', k) }); merke(w => stimme.setze(w.stimme)); const L = [f, api.knopf('Anderer Name', () => wuerfle('name'), { zeichen: 'wieder', id: 'namenswurf', klang: '' }), stimme, schieber('stimmlage', 'Stimmlage', -1, 1, { unter: 'tiefer bis höher' })];
		if (d.alt) return L; const satz = el('p.waffensatz'); merke(w => api.schreibe(satz, kat.waffen.find(q => q.id === w.waffe)?.t ?? '')); return [...L, titel('Erste Waffe', 'Die anderen findest du unterwegs.'), faecher('waffe', kat.waffen.map(q => ({ id: q.id, n: q.n, z: WAFFE[q.id] }))), satz, werte(), el('p.trost', 'Geht dir im Kampf das Licht aus, trägt dich der Wind zu deinem Rastlicht oder ins Dorf zurück. Verloren ist nur der Weg.')];
	},
};
function toene() { const { el, api, kat } = T, e = el('div.toene', { 'data-gruppe': '' }, kat.toene.map(t => { const b = el('button.ton.f', { type: 'button', 'data-v': t.id, 'data-id': 'ton:' + t.id, title: t.n, stil: { '--a': t.a, '--b': t.b } }, el('i'), el('span', t.n)); b.addEventListener('click', () => { api.klang('ui.ok'); setz('ton', t.id); }); return b; })); merke(w => { for (const b of e.children) b.classList.toggle('an', b.dataset.v === w.ton); }); return e; }
function familien() { const { el, api, kat } = T, e = el('div.familien', { 'data-gruppe': '' }, kat.familien.map(t => { const b = el('button.familie.f', { type: 'button', 'data-v': t.id, 'data-id': 'familie:' + t.id }, el('i', t.f.map(c => el('i', { stil: { background: c } }))), el('span', t.n)); b.addEventListener('click', () => { api.klang('ui.ok'); setz('familie', t.id); }); return b; })); merke(w => { for (const b of e.children) b.classList.toggle('an', b.dataset.v === w.familie); }); return e; }
function haken(h) { // ein Platz am Koerper: Stuecke, darunter Farbmischung und Schnitt des gewaehlten
	const { el, api } = T, L = [...(h.leer ? [{ id: '', n: 'Ohne' }] : []), ...h.stuecke], mix = api.wahl({ id: h.id + '.farbe', name: 'Farben', werte: ['Haupt', 'Umgekehrt', 'Naturton', 'Dunkel'], i: 0, tat: k => setz(h.id + '.farbe', k) }), macharten = [2, 3].map(n => ({ n, e: api.wahl({ id: h.id + '.schnitt', name: 'Machart', werte: ['Erste', 'Zweite', 'Dritte'].slice(0, n), i: 0, tat: k => setz(h.id + '.schnitt', k) }) }));
	merke(w => { mix.setze(w[h.id + '.farbe'] ?? 0); mix.hidden = !w[h.id]; const s = h.stuecke.find(q => q.id === w[h.id])?.s ?? 1; for (const m of macharten) { m.e.hidden = m.n !== s; if (m.n === s) m.e.setze(w[h.id + '.schnitt'] ?? 0); } }); return el('section.haken', titel(h.n), L.length ? faecher(h.id, L) : el('p.leer', 'Dafür gibt es noch nichts.'), mix, macharten.map(m => m.e));
}
function werte() {
	const { el, api, kat } = T, frei = el('span.frei'); merke(w => api.schreibe(frei, w.frei === 0 ? 'Alles verteilt' : w.frei === 1 ? 'Noch 1 Punkt' : 'Noch ' + w.frei + ' Punkte'));
	return el('section.startwerte', titel('Stärken'), frei, kat.werte.map(q => { const k = 'wert.' + q.id, p = el('span.wert'), e = el('div.wahl.f', { tabindex: 0, role: 'slider', 'aria-label': q.n, 'data-id': k }, el('span.name', q.n, el('small', q.t)), el('i.pfeil', api.zeichen('minus'), { onclick: () => e._quer(-1) }), p, el('i.pfeil', api.zeichen('plus'), { onclick: () => e._quer(1) })); e._quer = d => { const v = T.d.w[k] + d, geht = v >= kat.wertMin && v <= kat.wertMax && setz(k, v); api.klang(geht ? 'ui.regler' : 'ui.nein'); if (!geht && d > 0 && T.d.w.frei < 1) api.hinweis('Zieh zuerst woanders einen Punkt ab.'); return true; }; merke(w => { if (p.dataset.n === String(w[k])) return; p.dataset.n = w[k]; p.replaceChildren(perlen(w[k], kat.wertMax)); e.setAttribute('aria-valuetext', w[k]); }); return e; }));
}
