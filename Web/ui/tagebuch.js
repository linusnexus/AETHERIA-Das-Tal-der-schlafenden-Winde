// Tagebuch: der Weg mit Akten und Schritten, dazu Bitten, Vorrat, Ausbau, Kraefte und Naturbuch. Daten: Private/ViewSaga.cpp.
// Zeigt nur, was der Kern erzaehlt: vom Kommenden steht hier bloss, dass es kommt. «tun» ist der fertige Auftrag einer Zeile.
import { stil } from './stil.js';
import { el, zeichen, zeile, reiter, blatt, balken, leer, schreibe, liste } from './bausteine.js';

const FACH = [['weg', 'Weg', 'faden'], ['bitten', 'Bitten', 'bitte'], ['vorrat', 'Vorrat', 'truhe'], ['ausbau', 'Ausbau', 'bauen'], ['kraefte', 'Kräfte', 'kraft'], ['natur', 'Naturbuch', 'falter']], STERNE = ['sterne', 'Sterngärten', 'sternblume'], TURM = ['turm', 'Turm', 'turm'], KOPF = ['kopfgelder', 'Kopfgelder', 'kopfgeld']; // die Gaerten stehen erst da, wenn man von ihnen weiss
const ROEMISCH = ['', 'I', 'II', 'III', 'IV', 'V'], ruhig = t => el('p.ruhig-text', t), lese = (art, ...k) => el('div.f' + art, { tabindex: 0 }, ...k);
let D = null, A = null, S = null, fach = 'weg';

// ---------------------------------------------------------------- Weg: links die Akte, rechts der Faden mit seinen Knoten
const aktName = a => a.nr ? 'Akt ' + ROEMISCH[a.nr] : a.n;
function schritt(q, nr) {
  return lese('.schritt' + (q.jetzt ? '.jetzt' : '') + (q.s ? '' : '.kurz'), { 'data-id': 's' + nr, 'data-zuerst': q.jetzt || undefined }, el('i.knoten'), el('b', q.t), q.s && el('p', q.s), q.antwort && el('p.gesagt', { title: q.frage }, zeichen('sprechen'), el('span', el('small', `Du zu ${q.wer}`), `«${q.antwort}»`)));
}
const anfang = L => { const jetzt = L.filter(q => q.jetzt), zu = L.filter(q => !q.jetzt).reverse(); return [jetzt.length ? el('div.schritte.eins', jetzt.map(schritt)) : null, zu.length ? el('div.schritte.dicht', zu.map((q, i) => schritt(q, 'z' + i))) : el('p.leise.einzug', 'Was du erlebst, knüpft sich hier als Knoten an den Faden.')]; }; // die erste Haelfte: das Letzte zuoberst
const danach = () => el('div.danach', { 'data-gruppe': '' }, el('h3', 'Und jetzt?'), (D.danach || []).map((q, i) => lese('', { 'data-id': 'd' + i }, el('b', q.t), q.s)), zeile('Den Abspann noch einmal ansehen', () => A.auf('abspann'), { id: 'abspann', zeichen: 'faden' })); // was offen bleibt, wenn alles genaeht ist
function weg(w) {
  const da = D.akte.filter(a => !a.fern), fern = D.akte.filter(a => a.fern); if (!da.some(a => a.nr === S.akt)) S.akt = (da.find(a => a.jetzt) ?? da.at(-1)).nr; const a = da.find(a => a.nr === S.akt);
  const akte = el('div.akte', { 'data-gruppe': '' }, da.map(q => { const e = zeile(aktName(q), () => { if (S.akt === q.nr) return; S.akt = q.nr; male(true); }, { id: 'akt' + q.nr, unter: q.nr ? q.n : q.jetzt ? 'Der erste Teil' : 'Wie alles anfing', wert: q.von ? `${q.da}/${q.von}` : q.da || '', klang: 'ui.reiter', art: q.nr === S.akt ? 'gewaehlt' : '' }); if (q.nr === S.akt) e.setAttribute('aria-current', 'true'); return e; }), fern.length ? el('p.fern', zeichen('schloss'), fern.length === 1 ? 'Ein Akt ist noch nicht erzählt.' : `${['', '', 'Zwei', 'Drei', 'Vier', 'Fünf'][fern.length]} Akte sind noch nicht erzählt.`) : null);
  const blattweg = el('div.papier.fadenblatt', el('div.rollt', { 'data-gruppe': '' }, el('header', el('h2', a.nr ? `${aktName(a)}: ${a.n}` : a.n)), a.nr ? el('div.schritte', a.schritte.map(schritt)) : anfang(a.schritte), a.nr === 5 && D.abspann ? danach() : null)); w.append(el('div.fadenweg', akte, blattweg));
}

// ---------------------------------------------------------------- Die anderen Faecher
const tu = (q, e) => { if (q.tun) { A.auftrag(q.tun); A.klang('ui.ok'); } return e; };
const garten = Q => el('section.papier.sterngarten', { 'data-gruppe': '' }, el('header', zeichen('sternblume'), el('h2', Q.t), el('span.wert', `${Q.da} von ${Q.von}`), el('p', Q.s)), Q.liste.map(q => lese('.beet.st' + q.st, { 'data-id': 'st.' + q.nr }, el('b', q.n), el('small', q.w), q.h && el('p', `«${q.h}»`)))); // Hinweise statt Pfeil: was auf den Tafeln stand
const bitte = q => zeile(q.t, () => { if (q.zu) A.hinweis('Diese Bitte ist erfüllt.'); else tu(q); }, { id: 'b.' + q.id, zeichen: q.zu ? 'haken' : q.fest ? 'nadel' : 'bitte', klang: '', art: q.zu ? 'erledigt' : q.fest ? 'gewaehlt' : '', unter: el('span', el('em', `${q.wer}, ${q.ort}${q.weit ? ', ' + q.weit : ''}`), q.s) });
function bitten(w) {
  const B = D.bitten; if (!B.liste.length) return w.append(ruhig('Noch hat dich niemand um etwas gebeten. Sprich in den Dörfern zweimal mit den Leuten. Beim ersten Mal lernt man sich kennen, beim zweiten Mal vertraut man dir.'));
  w.append(el('div.rollt', el('div.raster', { 'data-gruppe': '' }, B.liste.map(bitte))));
}
function vorrat(w) {
  const V = D.vorrat, b = balken(); b.setze(V.von ? Math.min(1, V.da / V.von) : 0); w.append(el('div.lager', el('span', `Lager: ${V.da} von ${V.von} Plätzen belegt`), b)); if (!V.liste.length) return w.append(ruhig('Deine Taschen sind leer. Flachs liegt auf dem Boden des Lagerhauses, Bretter hat Aurel in der Zimmerei.'));
  w.append(el('div.rollt', el('div.raster', { 'data-gruppe': '' }, V.liste.map(q => lese('.vorratsding', { 'data-id': 'v.' + q.id }, el('b.zahl', q.c), el('span.name', q.n, el('small', q.t)))))));
}
function ausbau(w) {
  const B = D.ausbau; w.append(el('div.rollt', el('div.zweige', B.zweige.map(z => el('section.papier.zweig', { 'data-gruppe': '' }, el('header', el('h2', z.n), el('span.wert', z.da >= z.von ? 'vollendet' : `${z.da} von ${z.von}`), el('p', z.t)), z.teile.map(q => {
    const e = zeile(q.n, () => { if (q.tun) tu(q); else A.hinweis(q.hat ? 'Das steht schon.' : q.nein); }, { id: 'u.' + q.id, klang: '', zeichen: q.hat ? 'haken' : q.vorbei ? 'kreuz' : q.tun || q.kann ? 'bauen' : 'schloss', art: q.hat ? 'steht' : q.vorbei ? 'erledigt' : q.tun || q.kann ? 'geht' : '', unter: el('span', q.t, !q.hat && !q.kann && q.nein ? el('em', q.nein) : null), wert: q.hat ? 'gebaut' : q.vorbei ? '' : q.preis.replace(/ × /g, '\u00a0×\u00a0') }); e.style.setProperty('--tief', q.tief || 0); return q.oder ? [el('p.oder', 'oder'), e] : e; }))))));
}
const kraefte = w => w.append(el('div.rollt', el('div.raster', { 'data-gruppe': '' }, D.kraefte.map(q => zeile(q.n, () => { if (q.tun) tu(q); else A.hinweis('Noch nicht gelernt. ' + q.t); }, { id: 'k.' + q.id, klang: '', zeichen: q.id, art: q.an ? 'gewaehlt' : q.tun ? '' : 'erledigt', unter: q.tun ? q.t : 'Lernen: ' + q.t, wert: q.an ? 'gewählt' : '' })))));
const natur = w => w.append(el('div.rollt', el('div.raster.breit', { 'data-gruppe': '' }, D.natur.greif && lese('.tier.greif', { 'data-id': 'n.greif' }, el('b', D.natur.greif.n), el('small', D.natur.greif.lebt), el('p', D.natur.greif.t), el('div.gesehen', D.natur.greif.weg.map((s, i) => el('span' + (i < D.natur.greif.stufe ? '.da' : ''), el('i.knoten'), s)))), D.natur.wal && lese('.tier.greif', { 'data-id': 'n.wal' }, el('b', D.natur.wal.n), el('small', D.natur.wal.lebt), el('p', D.natur.wal.t), el('div.gesehen', D.natur.wal.weg.map((s, i) => el('span' + (D.natur.wal.hat[i] ? '.da' : ''), el('i.knoten'), s)))), (D.natur.blumen || []).map(q => { const e = lese('.tier.blume', { 'data-id': 'n.stern' + q.id }, el('b', q.n), el('small', q.lebt), el('p', q.t)); e.style.setProperty('--blatt', q.f); return e; }), D.natur.liste.map(q => lese('.tier' + (q.n ? '' : '.fremd'), { 'data-id': 'n.' + q.id }, el('b', q.n || 'Noch nicht gesehen'), el('small', q.lebt), el('p', q.t), q.seh && el('div.gesehen', q.seh.map(s => el('span' + (s ? '.da' : ''), el('i.knoten'), s || 'noch offen'))))))));

// ---------------------------------------------------------------- Seite
const sterne = w => D.sterne ? w.append(el('div.rollt', garten(D.sterne))) : w.append(ruhig('Von den Gärten der Sterne weisst du noch nichts.'));
const turm = w => { const Q = D.turm; if (!Q) return w.append(ruhig('Von diesem Turm weisst du noch nichts.')); w.append(el('div.rollt', el('section.papier.sterngarten.turmseite', { 'data-gruppe': '' }, el('header', zeichen('turm'), el('h2', Q.titel || 'Turm der Winde'), el('span.wert', `${Q.best} von ${Q.von}`), el('p', Q.s)), Q.liste.map(q => lese('.beet.st' + (q.da ? 5 : q.nah ? 2 : 0), { 'data-id': 'turm.' + q.nr, 'data-zuerst': q.nah || undefined }, el('b', `Stockwerk ${q.nr}`), el('small', q.w), el('p', q.t)))))); };
const jagd = q => zeile(q.n, () => { A.auftrag('kopfgeld.folgen ' + (q.folgt ? 0 : q.id)); A.klang('ui.ok'); }, { id: 'g.' + q.id, zeichen: q.fertig ? 'haken' : q.folgt ? 'nadel' : 'kopfgeld', klang: '', art: q.folgt ? 'gewaehlt' : '', unter: el('span', el('em', `${q.an}, ${q.dorf}${q.weit ? ', ' + q.weit : ''}`), q.tun), wert: 'Stufe ' + q.st });
const kopfgelder = w => { const K = D.kopfgelder; if (!K) return w.append(ruhig('An den Brettern in den Dörfern hängen Zettel. Nimm einen ab, dann steht er hier.')); w.append(el('div.rollt', K.liste.length ? el('div.raster', { 'data-gruppe': '' }, K.liste.map(jagd)) : ruhig('Du trägst gerade keinen Zettel. An jedem Dorfplatz hängen neue.'), K.ruf.length ? el('section.papier.ansehen', { 'data-gruppe': '' }, el('header', el('h2', 'Wo man dich kennt')), K.ruf.map(q => lese('.dorfzeile', { 'data-id': 'r.' + q.n }, el('b', q.n), el('span', [1, 2, 3].map(i => el('i' + (i <= q.st ? '.an' : ''), zeichen('stern')))), el('small', `${q.w}, ${q.p >= q.bis ? q.p : q.p + ' von ' + q.bis}`)))) : null)); };
const TEILE = { weg, bitten, kopfgelder, vorrat, ausbau, kraefte, natur, sterne, turm };
const band = () => reiter([...FACH.slice(0, 2), ...(D && D.kopfgelder || fach === 'kopfgelder' ? [KOPF] : []), ...FACH.slice(2), ...(D && D.sterne || fach === 'sterne' ? [STERNE] : []), ...(D && D.turm || fach === 'turm' ? [TURM] : [])].map(([id, name, z]) => ({ id, name, zeichen: z })), fach, id => { fach = id; if (D) { male(true); erstes(); } }, { innen: true });
function kopf() {
  const N = D.natur, B = D.bitten, offen = B.liste.filter(q => !q.zu).length, z = D.ziel, t = {
    weg: [z.t || 'Es ist alles erzählt', z.t ? z.m > 7 ? `Noch ${z.m} m bis dorthin.` : 'Du bist schon da.' : 'Setz dich zu jemandem. Du hast Zeit.'], bitten: ['Bitten', B.liste.length ? B.fertig === B.von ? 'Du hast jede Bitte erfüllt. Überall steht etwas von dir.' : offen ? `${offen === 1 ? 'Eine offene Bitte' : offen + ' offene Bitten'}, ${B.fertig} erfüllt. Auswählen heftet sie an den Kompass.` : `${B.fertig} erfüllt. In den Dörfern hat bestimmt noch jemand etwas auf dem Herzen.` : ''],
    kopfgelder: ['Kopfgelder', D.kopfgelder ? `${D.kopfgelder.zahl === 1 ? 'Ein Zettel' : D.kopfgelder.zahl + ' Zettel'} zu Ende gebracht, ${D.kopfgelder.liste.length} von ${D.kopfgelder.platz} bei dir. Auswählen heftet einen an den Kompass.` : ''], vorrat: ['Vorrat', 'Was ihr zusammengetragen habt. Alle, die mitspielen, bauen daraus.'], ausbau: ['Ausbau', D.ausbau.nah ? 'Aurel baut, was du auswählst.' : 'Bauen lassen kannst du in der Zimmerei.'], kraefte: ['Kräfte', 'Die gewählte liegt dir in der Hand.'], natur: ['Naturbuch', N.beob === N.von ? 'Alle Tiere dieses Buches kennen dich.' : `${N.da} von ${N.liste.length} Tieren gesehen, ${N.beob} von ${N.von} Beobachtungen`], sterne: ['Sterngärten', D.sterne ? `${D.sterne.samen} von ${D.sterne.von} Samen gefunden, ${D.sterne.tafeln} von ${D.sterne.von} Tafeln gelesen` : ''], turm: ['Turm der Winde', D.turm ? D.turm.best ? `Höchstes geschafftes Stockwerk: ${D.turm.best}. An der Windrose wählst du, wo du wieder anfängst.` : 'Du warst noch nicht oben.' : ''] }[fach]; schreibe(S.titel, t[0]); schreibe(S.unter, t[1]);
}
function male(leise) { // Rollstand und Fokus bleiben, wenn nur Zahlen neu sind
  const r = S.leib.querySelector('.rollt'), h = r ? r.scrollTop : 0, a = document.activeElement, id = a && S.leib.contains(a) ? a.dataset.id : ''; leer(S.leib); S.leib.dataset.fach = fach; TEILE[fach](S.leib); kopf(); const n = S.leib.querySelector('.rollt'); if (n && !leise) n.scrollTop = h; if (id) { const e = S.leib.querySelector(`[data-id="${CSS.escape(id)}"]`); if (e) e.focus({ preventScroll: true }); }
}
const erstes = () => { const e = S.leib.querySelector('[data-zuerst]') || S.leib.querySelector('.f'); if (e) A.fokus(e); };

export default {
  id: 'tagebuch', titel: 'Tagebuch', buch: true,
  aufbau(w, api, wert) {
    stil('saga.css').then(() => S && S.leib.contains(document.activeElement) && document.activeElement.scrollIntoView({ block: 'nearest' })); A = api; if (wert && TEILE[wert]) fach = wert; S = { akt: -1, titel: el('h1'), unter: el('p'), leib: el('div.fachleib'), kopfband: null };
    S.kopfband = band();
    const b = blatt({ reiter: S.kopfband, fuss: [{ taste: 'zurueck', text: 'Zurück', tat: () => api.zu() }] }); b.classList.add('tagebuch'); b.querySelector('.titel').append(S.titel, S.unter); b.inhalt.append(S.leib); w.append(b);
  },
  neu(d, api) { if (!S) return; D = d; if (!d) { queueMicrotask(() => api.zu()); return; } if (api.wert && TEILE[api.wert] && api.wert !== S.wert) { S.wert = fach = api.wert; S.kopfband.waehle(fach); } if ((D.sterne && !S.kopfband.querySelector('[data-r="sterne"]') || D.kopfgelder && !S.kopfband.querySelector('[data-r="kopfgelder"]')) || (D.turm && !S.kopfband.querySelector('[data-r="turm"]'))) { const e = band(); S.kopfband.replaceWith(e); S.kopfband = e; } const neu = !S.da; S.da = true; male(neu); if (neu) erstes(); },
  zu() { S = D = null; },
};
