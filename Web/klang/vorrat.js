// Vorrat an Klaengen: verteilt die Rechenarbeit auf die Arbeiter, haelt fertige Klaenge im Speicher und wirft lange nicht gebrauchte weg (sie liegen dann noch in der Ablage).
// Was wann gebraucht wird, sagt der Kern: 0 jetzt, 1 immer, 2 an diesem Ort, 3 im Tal, 4 erst beim Naeherkommen (HearRank in Hear.h).
const FEHLT = 0, UNTERWEGS = 1, ABGELEGT = 2, DA = 3;

export class Vorrat {
  constructor({zahl, mb, arbeiter = () => new Worker(new URL('arbeiter.js', import.meta.url), {type: 'module'})} = {}) {
    const kerne = navigator.hardwareConcurrency || 4, klein = (navigator.deviceMemory || 8) <= 4 || matchMedia('(any-pointer:coarse) and (max-width:1100px)').matches;
    this.grenze = (mb || (klein ? 64 : 144)) * 1048576;
    this.klang = []; this.nummer = new Map(); this.bytes = 0; this.eilig = []; this.reihe = []; this.eingang = []; this.rang = null; this.nr = 0; this.spielt = false; this.fertig = false;
    this.zahlen = {gerechnet: 0, geladen: 0, ms: 0, verworfen: 0, fehler: 0}; this.raeume = new Map(); this.bereit = new Promise(ja => { this.istBereit = ja; });
    const n = zahl || (kerne >= 8 ? 3 : kerne >= 4 ? 2 : 1);
    this.arbeiter = Array.from({length: n}, (_, i) => {
      const w = arbeiter(i), a = {w, offen: 0, tot: false};
      w.onmessage = ({data}) => this.nachricht(a, data);
      w.onerror = e => { e.preventDefault?.(); this.stirbt(a, e.message); };
      w.postMessage({tu: 'auf', teil: i, von: n});
      return a;
    });
  }
  nachricht(a, m) {
    if (m.tu === 'bereit') {
      a.wach = true;
      if (!this.klang.length) {
        this.rate = m.rate; this.ablage = m.ablage;
        m.liste.forEach(([id, n, schleife, frueh], k) => { this.klang.push({id, schleife: !!schleife, teile: Array.from({length: n}, () => ({st: frueh ? UNTERWEGS : FEHLT, puffer: null, zuletzt: 0, spielt: 0}))}); if (!this.nummer.has(id)) this.nummer.set(id, k); });
        for (const name of m.abgelegt) { const i = name.lastIndexOf('/'), t = this.klang[this.nummer.get(name.slice(0, i))]?.teile[+name.slice(i + 1)]; if (t?.st === FEHLT) t.st = ABGELEGT; }
        if (this.rang) this.ordne(this.rang);
        this.istBereit();
      }
      this.weiter();
    } else if (m.tu === 'fertig') {
      const t = this.klang[m.k].teile[m.v];
      if (m.her && a.offen && t.bei === a) { --a.offen; t.bei = null; }
      if (m.fehler) { ++this.zahlen.fehler; t.st = FEHLT; t.kaputt = (t.kaputt || 0) + 1; console.warn('Klang ' + this.klang[m.k].id + ': ' + m.fehler); }
      else if (m.s) { this.eingang.push(m); if (!this.spielt) this.nimm(8); else if (!this.uhr) this.uhr = setTimeout(() => { this.uhr = 0; this.nimm(4); }, 120); } // sonst nimmt sie das naechste Bild
      else if (m.abgelegt && t.st !== DA) t.st = ABGELEGT;
      if (m.aus === 'rechner') { ++this.zahlen.gerechnet; this.zahlen.ms += m.ms; } else if (m.s) ++this.zahlen.geladen;
      this.weiter();
    } else if (m.tu === 'hall') { this.raeume.get(m.rate)?.(m); }
    else if (m.tu === 'ablage') { this.ablage = false; for (const k of this.klang) for (const t of k.teile) if (t.st === ABGELEGT) t.st = FEHLT; }
    else if (m.tu === 'fehler') this.stirbt(a, m.text);
  }
  stirbt(a, warum) { // ein Arbeiter faellt aus: seine Auftraege uebernehmen die uebrigen
    if (a.tot) return;
    a.tot = true; a.w.terminate(); console.warn('Klangarbeiter: ' + (warum || 'ausgefallen'));
    for (const k of this.klang) for (const t of k.teile) if (t.st === UNTERWEGS && (!t.bei || t.bei === a)) { t.st = FEHLT; t.bei = null; }
    if (this.rang) this.ordne(this.rang); else this.weiter();
  }
  // Fertige Werte in Klangpuffer legen, hoechstens ms Millisekunden lang
  nimm(ms) {
    const ende = performance.now() + ms;
    while (this.eingang.length && performance.now() < ende) {
      const {k, v, s, abgelegt} = this.eingang.shift(), t = this.klang[k].teile[v];
      if (t.st === DA) continue;
      t.puffer = new AudioBuffer({length: Math.max(1, s.length), numberOfChannels: 1, sampleRate: this.rate}); t.puffer.copyToChannel(s, 0);
      t.st = DA; t.ab = abgelegt; t.zuletzt = this.nr; this.bytes += s.length * 4;
    }
  }
  // Reihenfolge vom Kern: eine Zahl je Klang
  ordne(rang) {
    this.rang = rang.slice();
    if (!this.klang.length) return;
    const wie = [[], [], []];
    this.klang.forEach((q, k) => { const r = this.rang[k]; if (r < 3 && this.nummer.get(q.id) === k) q.teile.forEach((t, v) => { if (t.st !== DA && t.st !== UNTERWEGS) wie[r].push([k, v]); }); });
    this.reihe = wie.flat().reverse(); // hinten steht, was zuerst drankommt
    this.eilig = this.eilig.filter(([k, v]) => this.klang[k].teile[v].st < UNTERWEGS || this.klang[k].teile[v].st === ABGELEGT);
    this.kehre(); this.weiter();
  }
  weiter() {
    for (const a of this.arbeiter) while (a.wach && !a.tot && a.offen < 2) {
      const q = this.eilig.shift() || this.reihe.pop();
      if (!q) break;
      const t = this.klang[q[0]].teile[q[1]];
      if (t.st === DA || t.st === UNTERWEGS || t.kaputt > 2) continue;
      a.w.postMessage({tu: 'mach', k: q[0], v: q[1], her: true, da: t.st === ABGELEGT}); t.st = UNTERWEGS; t.bei = a; ++a.offen;
    }
  }
  // Ab jetzt laeuft das Spiel: nur noch ein Arbeiter rechnet nebenher, mit Pausen
  beginnt() {
    if (this.spielt || !this.klang.length) return;
    this.spielt = true;
    const liste = [], frueh = [];
    this.klang.forEach((q, k) => q.teile.forEach((t, v) => { if (this.nummer.get(q.id) !== k) return; if (t.st === FEHLT) liste.push({k, v}); else if (t.st === UNTERWEGS && !t.bei) frueh.push({k, v, her: true}); }));
    const wer = this.arbeiter.filter(a => !a.tot);
    wer.forEach((a, i) => a.w.postMessage({tu: 'hinten', liste: [...frueh.filter((_, j) => j % wer.length === i), ...(i || !this.ablage ? [] : liste)], ruhe: 1.5}));
  }
  // Klang fuer eine Stimme. Fehlt die Fassung, tut es eine andere; fehlen alle, wird sie dringend bestellt
  hole(k, v) {
    const q = this.klang[k];
    if (!q?.teile.length) return null;
    let t = q.teile[v % q.teile.length];
    if (t.st !== DA) { this.bestelle(k, v % q.teile.length); t = q.teile.find(x => x.st === DA); if (!t) return null; }
    t.zuletzt = this.nr;
    return t;
  }
  bestelle(k, v) {
    const t = this.klang[k].teile[v];
    if (t.st === DA || t.st === UNTERWEGS && t.bei || this.eilig.some(q => q[0] === k && q[1] === v)) return;
    if (t.st === UNTERWEGS) t.st = FEHLT; // steht noch hinten in der Reihe eines Arbeiters: vorziehen
    this.eilig.push([k, v]); this.weiter();
  }
  kehre() {
    if (this.bytes <= this.grenze) return;
    const weg = [];
    this.klang.forEach((q, k) => { for (const t of q.teile) if (t.st === DA && !t.spielt && (this.rang?.[k] ?? 9) > 1) weg.push([(this.rang?.[k] ?? 9) > 2 ? 0 : 1, t.zuletzt, t]); });
    weg.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
    for (const [ort, , t] of weg) { if (this.bytes <= this.grenze * (ort ? 1 : .85)) break; this.bytes -= t.puffer.length * 4; t.puffer = null; t.st = this.ablage && t.ab ? ABGELEGT : FEHLT; ++this.zahlen.verworfen; }
  }
  // Je Bild: Eingang leeren, dann und wann aufraeumen
  bild() {
    ++this.nr;
    if (this.eingang.length) this.nimm(.12);
    if (this.nr % 240) return;
    this.kehre();
    const wer = this.arbeiter.filter(a => !a.tot); // alles erledigt: einer genuegt, die uebrigen geben ihren Speicher frei
    if (this.spielt && wer.length > 1 && this.nr > 3600 && !this.reihe.length && !this.eilig.length && wer.every(a => !a.offen)) for (const a of wer.slice(1)) { a.tot = true; a.w.terminate(); }
  }
  hall(rate) { // die zwei Raeume fuer eine Abtastrate
    return this.bereit.then(() => new Promise(ja => { this.raeume.set(rate, ja); this.arbeiter.find(a => a.wach && !a.tot)?.w.postMessage({tu: 'hall', rate}); }));
  }
  stand() { let da = 0, alle = 0, ab = 0; for (const q of this.klang) for (const t of q.teile) { ++alle; da += t.st === DA; ab += t.st === ABGELEGT; } return {alle, da, abgelegt: ab, mb: this.bytes / 1048576, offen: this.reihe.length + this.eilig.length, ...this.zahlen}; }
  frei() { for (const a of this.arbeiter) a.w.terminate(); }
}
