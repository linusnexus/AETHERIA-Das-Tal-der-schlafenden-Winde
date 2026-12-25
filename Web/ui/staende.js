// Spielstaende: jeder Stand haengt als Bild an der Leine. wert: 'laden' oder 'sichern'. Alles, was einen Stand ersetzt oder wegnimmt, laesst sich zuruecknehmen: Weggeraeumtes liegt zwei Wochen im Korb (speicher.js)
import { tuch, schnur, klammer, wind, HANF } from './leine.js';
import { standbild } from './standbild.js';
import { steckbrief, wann, uhr, dauer, gross } from './worte.js';
import { stil } from './stil.js';
import { wechsle } from './wechsel.js';
import * as S from '../speicher.js';

let P = null;
const ZAHL = { 2: 'zwei', 3: 'drei', 4: 'vier', 5: 'fünf' }, anfang = s => s.charAt(0).toUpperCase() + s.slice(1);

const seite = {
	id: 'staende', titel: 'Spielstände', daten: 'pause', licht: true,
	aufbau(w, api, wert) {
		stil('menue.css'); const { el } = api, datei = el('input', { type: 'file', accept: '.txt,text/plain', tabindex: -1, hidden: true });
		P = { w, api, el, datei, modus: wert === 'sichern' ? 'sichern' : 'laden', titelbild: true, rolle: 0, ansicht: 'stand', wahl: '', t: 0, liste: null, lage: null, korb: [], eben: 0, fremd: null, ab: [], bilder: new Map(), schwung: new Map(), wand: el('div.standwand', { 'data-gruppe': '' }), kopf: el('h1'), unter: el('p'), karte: el('section.standkarte', { 'aria-live': 'polite' }), fuss: el('div') };
		const blatt = el('div.standblatt', el('header.standkopf', P.kopf, P.unter), P.wand, P.karte, P.fuss, datei); w.append(blatt); P.tuch = tuch(blatt); P.wand.addEventListener('focusin', e => { const b = e.target.closest('.haenger'); if (b) waehle(b.dataset.id); });
		datei.addEventListener('change', () => { const f = datei.files[0]; datei.value = ''; if (f) nimmDatei(f); }); w.addEventListener('dragover', e => e.preventDefault()); w.addEventListener('drop', e => { e.preventDefault(); const f = e.dataTransfer?.files[0]; if (f) nimmDatei(f); });
		P.ab.push(S.bei('geaendert', frisch)); frisch();
	},
	neu(d) { if (!P || !d) return; const war = P.titelbild; P.titelbild = d.titelbild; P.rolle = d.rolle ?? 0; if (war !== P.titelbild && P.liste) male(); },
	taste(n) { if (P && n === 'zurueck') { if (P.ansicht !== 'stand') { zeige('stand'); return true; } if (P.fremd) { P.fremd = null; male(); return true; } } return false; },
	takt(dt) { if (P) zeichne(Math.min(dt, .05)); },
	zu() { if (!P) return; for (const f of P.ab) f(); for (const b of P.bilder.values()) b.weg(); P = null; },
};
export default seite;

// ------------------------------------------------------------------ Inhalt
let holt = 0;
async function frisch() { const n = ++holt; let l = null, g = null, k = null, f = null; try { [l, g, k] = await Promise.all([S.liste(), S.lage(), S.korb()]); } catch (e) { f = e; } if (!P || n !== holt) return; if (f) { P.unter.textContent = f.message; return; } P.liste = l; P.lage = g; P.korb = k; P.eben = Math.min(P.eben, k.length); if (!P.wahl) P.wahl = (P.modus === 'sichern' ? l.find(p => p.platz === zuletztGesichert) ?? l.find(p => p.platz.startsWith('platz') && !p.kopf) : null)?.platz ?? S.juengster(l)?.platz ?? 'platz1'; male(); }
let zuletztGesichert = '';
const platz = () => P.liste.find(p => p.platz === P.wahl), ziel = () => P.modus === 'sichern' || P.fremd, name = p => p.name || p.titel, bilde = s => { let b = P.bilder.get(s.id); if (!b) P.bilder.set(s.id, b = standbild(s)); return b; };
function male() {
	const { el, api } = P, voll = P.liste.some(p => p.kopf), drin = P.wand.contains(document.activeElement);
	P.kopf.textContent = P.fremd ? 'Wohin mit diesem Stand?' : P.modus === 'sichern' ? 'Sichern' : 'Spielstände'; P.unter.textContent = P.fremd ? `Aus der Datei: ${steckbrief(P.fremd.karte)}. Wähle einen Platz.` : P.lage.fluechtig ? 'Dieses Fenster merkt sich nichts, wenn es zugeht. Hol dir deinen Stand als Datei, bevor du gehst.' : !voll ? 'Noch hängt hier nichts. Ein Stand aus einer Datei findet hier seinen Platz.' : `Alles liegt in diesem Browser, ${gross(P.lage.belegt)}${P.lage.fest ? ', geschützt vor dem Aufräumen' : ''}.`;
	P.wand.replaceChildren(...P.liste.map(p => {
		const s = p.kopf, frei = !s, zu = ziel() ? p.platz === 'auto' : frei, k = s?.karte, b = el('button.haenger' + (frei ? '.frei' : s.gut ? '' : '.kaputt'), { type: 'button', 'data-id': p.platz, 'data-zuerst': p.platz === P.wahl || undefined, 'aria-label': frei ? p.titel + ', frei' : `${name(p)}, ${s.gut ? steckbrief(k) : 'beschädigt'}` }, frei ? el('span.leerbild', el('b', p.titel), el('small', p.platz === 'auto' ? 'schreibt das Spiel selbst' : 'frei')) : el('span.haengebild', bilde(s), el('span.schrift', el('b', name(p)), el('small', s.gut ? `${k?.ort ?? ''}, Tag ${k?.tag ?? '?'}` : 'beschädigt'))));
		b.classList.add('f'); if (zu) b.classList.add('ruht'); b.addEventListener('click', () => { const war = P.wahl; waehle(p.platz); if (api.geraet() === 'finger' && war !== p.platz) return; haupt(); }); return b; }));
	const da = [...P.wand.children].find(b => b.dataset.id === P.wahl); if (da && !P.w.inert && (drin || !P.karte.contains(document.activeElement))) api.fokus(da); for (const [id, b] of P.bilder) if (!P.liste.some(p => p.kopf?.id === id)) { b.weg(); P.bilder.delete(id); } P.karteText = ''; zeige(P.ansicht); fuesse();
}
function fuesse() {
	const { api, korb } = P, letzt = P.eben > 0 && korb[0]; P.fuss.replaceChildren(api.fuss([
		letzt ? { taste: 'zwei', text: `«${name(letzt)}» zurückholen${P.eben > 1 ? ` (${P.eben})` : ''}`, tat: () => allein(() => hole(P.korb[0])) } : korb.length && { taste: 'zwei', text: `Weggeräumtes (${korb.length})`, tat: () => zeige(P.ansicht === 'korb' ? 'stand' : 'korb') },
		P.lage?.darf && P.liste?.some(p => p.kopf) && { taste: korb.length ? 'weiter' : 'zwei', text: 'Vor dem Aufräumen schützen', tat: () => allein(schuetze) },
		{ taste: 'eins', text: 'Stand aus Datei holen', tat: () => { if (navigator.userActivation && !navigator.userActivation.isActive) return api.hinweis('Um eine Datei auszuwählen, braucht der Browser einen Klick oder eine Taste.'); P.datei.click(); } }, { taste: 'zurueck', text: 'Zurück', tat: () => { if (!seite.taste('zurueck')) api.zu(); } }].filter(Boolean)));
}
function waehle(id) { if (P.wahl === id) return; P.wahl = id; const s = P.schwung.get(id); if (s) s.v += .9; if (P.ansicht !== 'stand') P.ansicht = 'stand'; P.karteText = ''; zeige('stand'); }

// ------------------------------------------------------------------ Karte des gewaehlten Stands
function zeige(ansicht) {
	const { el, api, karte } = P, p = platz(); P.ansicht = ansicht; if (!p) return; const s = p.kopf, k = s?.karte, knopf = (text, tat, o = {}) => api.knopf(text, tat, { id: 'k-' + text, ...o }), war = karte.contains(document.activeElement); let innen;
	if (ansicht === 'korb' && !P.korb.length) return zeige('stand');
	if (ansicht === 'korb') innen = [el('div.standtext', el('h2', 'Weggeräumt'), el('p', `Hier liegt es ${S.KORBTAGE} Tage, auch wenn du das Spiel zumachst. Wähle, was zurück an die Leine soll.`)), el('div.vorherliste.rollt', { 'data-gruppe': '' }, P.korb.map((r, i) => api.zeile(name(r), () => allein(() => hole(r)), { id: 'w' + i, zuerst: i === 0, unter: `${r.stand ? steckbrief(r.stand.karte) : 'Beschädigter Stand'} · weggeräumt ${wann(r.weg)}`, zeichen: 'wieder' }))), el('div.knopfreihe', knopf('Zurück', () => { zeige('stand'); }, { art: 'leise' }))];
	else if (ansicht === 'vorher') innen = [el('div.standtext', el('h2', 'Frühere Stände von «' + name(p) + '»'), el('p', 'Beim Sichern rutscht der alte Stand hierher. Holst du einen zurück, bleibt der heutige ebenfalls liegen.')), el('div.vorherliste.rollt', { 'data-gruppe': '' }, p.vorher.map((v, i) => api.zeile(v.gut ? steckbrief(v.karte) : 'Beschädigter Stand', () => allein(() => nimm(p, v)), { id: 'v' + i, zuerst: i === 0, unter: v.gut ? anfang(wann(v.zeit)) : v.grund, zeichen: v.gut ? 'wieder' : 'schloss', aus: !v.gut, warum: 'Dieser Stand ist beschädigt und hilft nicht weiter.' })), el('div.knopfreihe', knopf('Zurück', () => { zeige('stand'); }, { art: 'leise' })))];
	else if (ansicht === 'name') { const f = api.feld({ id: 'name', name: 'Name', wert: p.name, max: 40, platz: p.titel }), i = f.querySelector('input'), fertig = () => allein(async () => { const n = i.value; P.ansicht = 'stand'; await tu(() => S.benenne(p.platz, n)); }); i.addEventListener('keydown', e => { if (e.key === 'Enter') fertig(); if (e.key === 'Escape') zeige('stand'); }); innen = [el('div.standtext', el('h2', 'Wie soll er heissen?'), el('p', steckbrief(k))), el('div.namenfeld', f, el('div.knopfreihe', knopf('Abbrechen', () => zeige('stand'), { art: 'leise' }), knopf('Übernehmen', fertig, { art: 'haupt' })))]; }
	else if (!s) innen = [el('div.standtext', el('h2', p.titel), el('p', p.platz === 'auto' ? 'Hier legt das Spiel von selbst ab: alle paar Minuten, bei jedem Schritt der Geschichte und wenn du gehst.' : p.platz === 'schnell' ? 'Der Stand für zwischendurch.' : 'Dieser Platz ist frei.')), el('div.knopfreihe', ziel() && p.platz !== 'auto' && knopf(P.fremd ? 'Hier aufhängen' : 'Hier sichern', haupt, { art: 'haupt', aus: P.rolle === 2 && !P.fremd, warum: GAST }))];
	else if (!s.gut) { const heil = p.vorher.find(v => v.gut); innen = [el('div.standtext', el('h2', name(p)), el('p', heil ? `Dieser Stand ist beschädigt. Der davor ist heil: ${steckbrief(heil.karte, ', ')}, gesichert ${wann(heil.zeit)}.` : 'Dieser Stand ist beschädigt, und ein früherer liegt nicht da. Gelöscht wird er trotzdem erst, wenn du es willst.')), el('div.knopfreihe', heil && knopf('Den heilen nehmen', () => allein(() => nimm(p, heil)), { art: 'haupt' }), knopf('Als Datei', () => alsDatei(s), { art: heil ? '' : 'haupt' }), knopf('Wegräumen', () => allein(() => raeume(p)), { art: 'leise' }))]; }
	else innen = [el('div.standtext', el('h2', name(p)), k.titel && el('p.schritt', `Als Nächstes: ${k.titel}`), el('p', [`${k.ort}${k.welt && k.welt !== k.ort ? ', ' + k.welt : ''}`, `Tag ${k.tag}, ${uhr(k.stunde)} Uhr`, `Stufe ${k.stufe}`, dauer(k.gespielt) + ' gespielt'].join(' · ')), el('p', [k.hueter === 1 ? '1 Hüter besiegt' : k.hueter ? `${k.hueter} Hüter besiegt` : '', k.bauten === 1 ? '1 Bau' : k.bauten ? `${k.bauten} Bauten` : '', k.klinge, k.gaeste === 1 ? 'einmal zu zweit' : k.gaeste ? `mit ${k.gaeste} Gästen` : ''].filter(Boolean).join(' · ')), el('p.zeit', 'Gesichert ' + wann(s.zeit) + (p.vorher.length ? p.vorher.length === 1 ? ', ein früherer Stand liegt dahinter' : `, ${ZAHL[p.vorher.length] ?? p.vorher.length} frühere Stände liegen dahinter` : ''))),
		el('div.knopfreihe', { 'data-gruppe': '' }, ziel() ? knopf(P.fremd ? 'Hier aufhängen' : 'Darüber sichern', haupt, { art: 'haupt', aus: p.platz === 'auto' || (P.rolle === 2 && !P.fremd), warum: p.platz === 'auto' ? 'Die Selbstsicherung schreibt das Spiel selbst.' : GAST }) : knopf('Weiterspielen', haupt, { art: 'haupt' }), p.vorher.length > 0 && knopf('Frühere Stände', () => zeige('vorher')), p.platz.startsWith('platz') && knopf('Umbenennen', () => zeige('name')), knopf('Kopieren', () => allein(() => kopiere(p))), knopf('Als Datei', () => alsDatei(s)), knopf('Wegräumen', () => allein(() => raeume(p)), { art: 'leise' }))];
	const text = ansicht + p.platz + (s?.id ?? '') + (ansicht === 'korb' ? P.korb.map(r => r.id) : ''); if (P.karteText === text) return; P.karteText = text; karte.replaceChildren(...innen); if (ansicht !== 'stand') api.fokus(karte.querySelector('input,.zeile,.knopf')); else if (war) api.fokus([...P.wand.children].find(b => b.dataset.id === P.wahl));
}

// ------------------------------------------------------------------ Handlungen
const GAST = 'Zu Gast sichert, wer eingeladen hat. Deine Ausrüstung und deine Stufe kommen trotzdem mit nach Hause.';
async function tu(tat) { try { await tat(); if (P) await frisch(); return true; } catch (e) { if (P) await scheitert(e); return false; } }
async function scheitert(e) { // was nicht auf die Platte passt, bekommt man wenigstens in die Hand
	const { api } = P; api.klang('ui.nein'); if (e.text && ['voll', 'gesperrt', 'sonst'].includes(e.art)) { if (await api.frage({ titel: 'Das liess sich nicht sichern', text: e.message + ' Als Datei kommt der Stand in deinen Ordner für Heruntergeladenes, von dort holst du ihn jederzeit zurück.', ja: 'Als Datei sichern', nein: 'Nicht jetzt' })) S.herunter(S.dateiname(null, Date.now()), e.text); } else api.hinweis(e.message); if (P) frisch();
}
let beschaeftigt = false;
async function allein(tat) { if (beschaeftigt || !P) return; beschaeftigt = true; try { await tat(); } finally { beschaeftigt = false; } } // ein zweiter Klick, bevor der erste fertig ist, zaehlt nicht
const haupt = () => allein(handle);
async function handle() {
	const p = platz(), { api } = P, s = p.kopf; if (ziel()) {
		if (p.platz === 'auto') { api.klang('ui.nein'); return api.hinweis('Die Selbstsicherung schreibt das Spiel selbst. Nimm einen der acht Plätze.'); } if (!P.fremd && P.rolle === 2) { api.klang('ui.nein'); return api.hinweis(GAST); }
		if (s && !await api.frage({ titel: `Über «${name(p)}» sichern?`, text: (s.gut ? `Dort hängt ein Stand aus ${s.karte.ort}, Tag ${s.karte.tag}, gesichert ${wann(s.zeit)}. ` : 'Dort liegt ein beschädigter Stand. ') + 'Er bleibt als früherer Stand erhalten.', ja: 'Darüber sichern', nein: 'Zurück' })) return; if (!P) return;
		const f = P.fremd; if (await tu(() => f ? S.schreibe(p.platz, f.text, { name: f.name, lauf: f.lauf, erwartet: s?.id ?? null }) : S.lege(p.platz, { erwartet: s?.id ?? null }))) { if (!P) return; P.fremd = null; zuletztGesichert = p.platz; api.klang('ui.moment'); api.hinweis(f ? `Der Stand hängt auf ${p.titel}.` : `Gesichert auf ${name(p)}.`); const g = P.schwung.get(p.platz); if (g) g.v += 3.2; male(); } return;
	}
	if (!s) { api.klang('ui.nein'); return api.hinweis('Dieser Platz ist frei. Hier gibt es nichts zu laden.'); } if (!s.gut) { const heil = p.vorher.find(v => v.gut); return heil ? nimm(p, heil) : api.hinweis('Dieser Stand ist beschädigt. Du kannst ihn als Datei ausgeben oder wegräumen.'); }
	if (P.rolle && !await api.frage({ titel: 'Das gemeinsame Spiel verlassen?', text: P.rolle === 1 ? 'Du hast eingeladen. Gehst du, ist für alle Schluss.' : 'Die anderen spielen ohne dich weiter.', ja: 'Verlassen', nein: 'Zurück' })) return; if (!P) return;
	try { await wechsle(api, s.id, { vorher: !P.titelbild && P.rolle !== 2 }); } catch (e) { if (P) await scheitert(e); }
}
async function nimm(p, v) { P.ansicht = 'stand'; if (await tu(() => S.nimmVorgaenger(p.platz, v.id))) { P?.api.klang('ui.moment'); P?.api.hinweis('Zurückgeholt. Der andere Stand liegt jetzt dahinter.'); } }
async function kopiere(p) { const wo = S.freierPlatz(P.liste); if (!wo) return P.api.hinweis('Alle acht Plätze sind besetzt. Räume zuerst einen weg.'); if (await tu(() => S.kopiere(p.kopf.id, wo, p.name ? `${p.name} (Kopie)`.slice(0, 40) : ''))) P?.api.hinweis(`Die Kopie hängt auf ${S.platztitel(wo)}.`); }
async function alsDatei(s) { try { const { name: n, text } = await S.ausfuhr(s.id); S.herunter(n, text); P?.api.hinweis(`«${n}» liegt bei deinen heruntergeladenen Dateien.`); } catch (e) { P?.api.hinweis(e.message); } }
async function raeume(p) { let id = null; if (!await tu(async () => { id = await S.loesche(p.platz); if (id && P) ++P.eben; }) || !P) return; P.api.hinweis(id ? `«${name(p)}» ist weggeräumt und bleibt ${S.KORBTAGE} Tage im Korb.` : 'Dieser Platz ist schon leer.'); }
async function hole(r) { // aus dem Korb zurueck an die Leine
	const { api } = P, kam = P.eben; let wo; P.eben = Math.max(0, kam - 1); if (!await tu(async () => { wo = await S.stelleHer(r.id); }) || !P) return; if (wo === null) { P.eben = kam; fuesse(); api.klang('ui.nein'); return api.hinweis('Alle acht Plätze sind besetzt. Räume zuerst einen weg.'); } if (!wo) return api.hinweis('Das liegt nicht mehr im Korb.');
	P.wahl = wo; P.ansicht = 'stand'; male(); api.klang('ui.moment'); api.hinweis(wo === r.platz ? `«${name(r)}» hängt wieder.` : `«${name(r)}» hängt jetzt auf ${S.platztitel(wo)}.`);
}
async function schuetze() { const { api } = P, ok = await S.festigen(); if (!P) return; if (ok) { api.klang('ui.moment'); api.hinweis('Gut. Der Browser räumt deine Stände nicht mehr von selbst weg.'); frisch(); } else await api.frage({ titel: 'Der Browser verspricht es nicht', text: 'Wird der Speicher knapp, darf er alte Seiten aufräumen, auch dein Tal. Ein Lesezeichen auf das Spiel oder das Installieren als App stimmt ihn meist um. Ganz sicher ist ein Stand als Datei.', ja: 'Verstanden', nein: 'Zurück' }); }
async function nimmDatei(f) { const { api } = P; try { const d = await S.leseDatei(f); if (!P) return; const wo = S.freierPlatz(P.liste), n = f.name.replace(/\.[a-z0-9]+$/i, '').replace(/^aetheria-/, '').slice(0, 40); P.fremd = { ...d, name: n }; if (wo) P.wahl = wo; P.ansicht = 'stand'; api.klang('ui.ok'); male(); } catch (e) { api.klang('ui.nein'); if (P) api.hinweis(e.message); } }

// ------------------------------------------------------------------ Leinen und Klammern
function zeichne(dt) {
	const X = P, ruhig = X.api.opt.ruhig, z = X.tuch.neu().z; X.t += dt; const t = ruhig ? 1 : X.t, rem = parseFloat(getComputedStyle(document.documentElement).fontSize), B = innerWidth, W = X.wand, r0 = W.getBoundingClientRect(), kinder = [...W.children]; if (!kinder.length) return;
	const reihen = new Map(); for (const b of kinder) { const k = b.offsetTop; if (!reihen.has(k)) reihen.set(k, []); reihen.get(k).push(b); }
	const tief = rem * (reihen.size > 1 ? 1.5 : 1.1), f = x => { const k = x / B; return 4 * k * (1 - k) * tief + Math.sin(k * 9 + t * .8) * rem * .10 * wind(t * .7, 40); };
	for (const [oben, L] of reihen) {
		const y0 = r0.top + oben - rem * .6, P2 = []; for (let i = 0; i <= 30; ++i) { const x = B * (i / 30 * 1.04 - .02); P2.push([x, y0 + f(x)]); } schnur(z, P2, Math.max(2, rem * .30), HANF);
		for (const b of L) { const x = r0.left + b.offsetLeft - W.scrollLeft + b.offsetWidth / 2, id = b.dataset.id; if (x < -b.offsetWidth || x > B + b.offsetWidth) continue; let s = X.schwung.get(id); if (!s) X.schwung.set(id, s = { w: .25 * Math.sin(x), v: 0 }); if (ruhig) { s.w = 0; s.v = 0; } else { s.v += (-s.w * 34 - s.v * 1.5 + wind(t * 1.15 + x * .004, x) * 1.3) * dt; s.w += s.v * dt; }
			const h = b.offsetWidth, steig = Math.atan2(f(x + h * .3) - f(x - h * .3), h * .6), w = steig + s.w * .055, an = id === X.wahl; b.style.transform = `translateY(${f(x).toFixed(2)}px) rotate(${w.toFixed(5)}rad)`; b.classList.toggle('an', an); const frei = b.classList.contains('frei'); for (const q of frei ? [.5] : [.18, .82]) { const kx = x + h * (q - .5); klammer(z, kx, y0 + f(kx) + rem * .45, rem * (frei ? 1.55 : 1.9), w * .8 + (q - .5) * .12); } }
	}
}
