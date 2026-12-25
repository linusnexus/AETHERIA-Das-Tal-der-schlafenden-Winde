// Klang im Browser: macht aus den Listen des Kerns (Hear.h) WebAudio-Knoten. Hier steht keine Klangregel: Ort, Pegel, Waende, Vorrang und Absenken rechnet der Kern.
//   const klang = new Klang();            // gleich beim Laden der Seite: rechnet schon, waehrend die Welt entsteht, und wartet auf die erste Beruehrung
//   klang.verbinde(ausKern(core));        // sobald der Kern steht
//   klang.bild(still);                    // je Bild nach den Rechenschritten; still: das Spiel haelt an
//   klang.spiel('ui.ok');                 // Oberflaeche
//   klang.regler('musik', .5);            // laut musik klang stimmen oberflaeche
import {Vorrat} from './vorrat.js';

const FLACH = 1, NAH = 2, PLAN = 8;                         // HearFlag
const SEITE = 1.2, MITTE = 1.2 * Math.SQRT1_2, KOPF = 1.05;  // Pegel der drei Wege, gleich laut wie der Mischer im Kern
const KURVE = (() => { const n = 2049, k = new Float32Array(n), a = .84; for (let i = 0; i < n; ++i) { const x = i / (n - 1) * 2 - 1, b = Math.abs(x); k[i] = Math.sign(x) * (b < a ? b : a + (.985 - a) * Math.tanh((b - a) / (1 - a) * 1.4) / Math.tanh(1.4)); } return k; })();

// Quelle aus dem laufenden Spiel (Ausgaenge in Web/klang_aus.h). Aufnahmen fuer Pruefungen liefern dieselben Felder.
export function ausKern(core) {
  const q = {
    aufbau: JSON.parse(core.UTF8ToString(core._klangAufbau())),
    hole(still) { const t = core._klangBild(still ? 1 : 0) >>> 2; q.f32 = core.HEAPF32; q.u32 = core.HEAPU32; q.u16 = core.HEAPU16 ?? (q.u16?.buffer === core.HEAPU32.buffer ? q.u16 : new Uint16Array(core.HEAPU32.buffer)); q.f64 = core.HEAPF64 ?? (q.f64?.buffer === core.HEAPU32.buffer ? q.f64 : new Float64Array(core.HEAPU32.buffer)); q.kopf = q.u32[t]; q.cues = q.u32[t + 1]; q.loops = q.u32[t + 2]; q.rang = q.u32[t + 3]; },
    rangliste(n) { return new Uint8Array(core.HEAPU32.buffer, q.rang, n); },
    ende(key) { core._klangEnde(key); },
    spiel(id, laut, hoehe) { core.ccall('klangSpiel', null, ['string', 'number', 'number'], [id, laut, hoehe]); },
    regler(name, wert) { core.ccall('klangRegler', null, ['string', 'number'], [name, wert]); },
  };
  return q;
}

export class Klang {
  constructor({kontext = null, vorrat = null, kopf = 12, ...bau} = {}) {
    this.kopf = kopf; // so viele Stimmen werden rund um den Kopf geortet, die uebrigen nur links und rechts
    this.vorrat = vorrat ?? new Vorrat(bau); this.stimmen = new Map(); this.leben = new Set(); this.wartet = new Map(); this.aus = []; this.nr = 0; this.hrtf = 0; this.uhr = null; this.rangNr = -1; this.ms = 0; this.zeiten = new Float32Array(4 * 256); this.zn = 0; this.gestoert = 0; this.neuT = -1e9;
    this.fest = !!kontext; // Pruefung: Zeit kommt von einem OfflineAudioContext
    if (kontext) { this.ctx = kontext; this.bereit = this.baue(); this.blende.gain.value = 1; } else this.horche();
  }
  get laeuft() { return !!this.ctx && (this.fest || this.ctx.state === 'running'); }

  // ---------------------------------------------------------------- Entsperren, Hintergrund, Ausgabegeraet
  horche() {
    const hoert = () => this.wecke(true);
    for (const e of ['pointerdown', 'pointerup', 'touchend', 'mousedown', 'click', 'keydown']) addEventListener(e, hoert, {capture: true, passive: true});
    document.addEventListener('visibilitychange', () => this.sicht(!document.hidden));
    addEventListener('pagehide', () => this.sicht(false)); addEventListener('pageshow', () => this.sicht(!document.hidden));
    let uhr = 0;
    navigator.mediaDevices?.addEventListener?.('devicechange', () => { clearTimeout(uhr); uhr = setTimeout(() => { if (this.ctx && !document.hidden) { this.ctx.resume().catch(() => {}); this.pruefT = performance.now(); this.pruefC = this.ctx.currentTime; } }, 500); });
  }
  wecke(geste) { // Browser lassen Ton erst nach einer Beruehrung zu, iOS nur im Ereignis selbst
    if (this.laeuft || document.hidden) return;
    const darf = navigator.userActivation;
    if (geste && darf && !darf.isActive) return;
    try {
      if (!this.ctx) this.neu();
      this.ctx.resume().catch(() => {});
      if (!this.stupser) { const s = new AudioBufferSourceNode(this.ctx, {buffer: new AudioBuffer({length: 1, sampleRate: this.ctx.sampleRate})}); s.connect(this.ctx.destination); s.start(); this.stupser = true; }
    } catch (e) { console.warn('Kein Ton: ' + e.message); }
  }
  neu() { // Ausgabe anlegen, auch noch einmal, wenn sie haengt oder das Geraet verschwunden ist
    const alt = this.ctx;
    this.baueAb(); this.stupser = false; this.uhr = null; this.neuT = performance.now();
    if (navigator.audioSession) try { navigator.audioSession.type = 'ambient'; } catch { /* aeltere Geraete */ } // der Stummschalter am Telefon gilt
    const wunsch = {latencyHint: matchMedia('(pointer:coarse)').matches ? 'balanced' : 'interactive'};
    this.ctx = new AudioContext(wunsch);
    if (this.ctx.sampleRate > 50000) { this.ctx.close(); this.ctx = new AudioContext({...wunsch, sampleRate: 48000}); } // Studiogeraete: 192 kHz kosten vierfach und klingen gleich
    const c = this.ctx; this.offen = false;
    c.onstatechange = () => { if (c !== this.ctx || document.hidden) return; if (c.state === 'running') this.auf(); else if (c.state !== 'closed') setTimeout(() => { if (c === this.ctx && !document.hidden && c.state !== 'running') c.resume().catch(() => {}); }, 300); };
    c.onerror = () => { if (c === this.ctx) this.tot = true; };
    this.bereit = this.baue();
    if (alt) alt.close().catch(() => {});
  }
  auf() { this.offen = true; const g = this.blende.gain, t = this.ctx.currentTime; g.cancelScheduledValues(t); g.setValueAtTime(g.value, t); g.setTargetAtTime(1, t, .08); this.pruefT = 0; }
  sicht(da) { // im Hintergrund steht das Spiel, also schweigt es auch und macht danach genau dort weiter
    clearTimeout(this.schlaf);
    if (!this.ctx || this.fest) return;
    if (da) { this.uhr = null; this.ctx.resume().then(() => this.auf(), () => {}); return; }
    this.offen = false; const g = this.blende.gain, t = this.ctx.currentTime; g.cancelScheduledValues(t); g.setValueAtTime(g.value, t); g.setTargetAtTime(0, t, .025);
    this.schlaf = setTimeout(() => { if (document.hidden) this.ctx.suspend().catch(() => {}); }, 150);
  }
  wache() { // laeuft die Tonuhr noch? Ein abgezogenes Geraet haelt sie manchmal still an
    const jetzt = performance.now(), c = this.ctx.currentTime;
    if (!this.offen && !document.hidden) this.auf();
    if (c !== this.pruefC || !this.pruefT) { this.pruefC = c; this.pruefT = jetzt; } else if (jetzt - this.pruefT > 1500) this.tot = true;
    if (this.tot && jetzt - this.neuT > 5000) { this.tot = false; this.neu(); this.ctx.resume().catch(() => {}); }
  }

  // ---------------------------------------------------------------- Pult: Stimmen -> vier Busse -> Begrenzer; Hall quer dazu
  async baue() {
    const c = this.ctx, g = (v, ziel, o) => { const k = new GainNode(c, {gain: v, ...o}); if (ziel) k.connect(ziel); return k; };
    this.blende = g(0, c.destination);
    const kante = new WaveShaperNode(c, {curve: KURVE}); kante.connect(this.blende); // faengt, was der Begrenzer in den ersten Millisekunden durchlaesst
    const presse = new DynamicsCompressorNode(c, {threshold: -3, knee: 0, ratio: 20, attack: .002, release: .16}); presse.connect(g(10 ** (-1.71 / 20), kante)); // hebt von sich aus um 1.71 dB an, das nimmt der Regler dahinter zurueck
    this.presse = presse; this.summe = g(1, presse);
    this.dumpf = new BiquadFilterNode(c, {type: 'lowpass', frequency: 22000, Q: -6}); this.dumpf.connect(this.summe);
    this.bus = [0, 1, 2, 3].map(b => g(0, b === 1 ? this.dumpf : this.summe));
    const mono = {channelCount: 1, channelCountMode: 'explicit'}, hallein = g(1, null, mono);
    this.hallbus = this.bus.map(() => g(0, hallein, mono)); this.raum = [0, 1].map(() => g(0, null, mono)); for (const r of this.raum) hallein.connect(r);
    if (this.kopf) this.ohr = new PannerNode(c, {panningModel: 'HRTF'}); // laedt die Kopfmessungen des Browsers jetzt schon: bis sie da sind, schweigt jeder geortete Klang
    this.messer = null; this.werte = new Float32Array(8).fill(-1);
    const h = await this.vorrat.hall(c.sampleRate);
    if (c !== this.ctx) return;
    [h.kurz, h.lang].forEach((w, i) => { const b = new AudioBuffer({length: w[0].length, numberOfChannels: 2, sampleRate: h.rate}); b.copyToChannel(w[0], 0); b.copyToChannel(w[1], 1); const f = new ConvolverNode(c, {disableNormalization: true, buffer: b}); this.raum[i].connect(f).connect(this.summe); });
  }
  misst() { if (!this.messer) { this.messer = new AnalyserNode(this.ctx, {fftSize: 2048}); this.blende.connect(this.messer); } const w = new Float32Array(2048); this.messer.getFloatTimeDomainData(w); let s = 0, p = 0; for (const x of w) { s += x * x; p = Math.max(p, Math.abs(x)); } return {rms: Math.sqrt(s / w.length), spitze: p}; }

  // ---------------------------------------------------------------- je Bild
  verbinde(quelle) {
    this.verstumme();
    const a = quelle.aufbau, h = a.head.fields, f = a.cue.fields; this.q = quelle; this.schritt = a.cue.stride >> 2; this.namen = a.sounds;
    this.K = {now: h.now[0] >> 3, gain: h.gain[0] >> 2, size: h.size[0] >> 2, cut: h.musicCut[0] >> 2, cues: h.cues[0] >> 2, loops: h.loops[0] >> 2, rank: h.rank[0] >> 2, load: h.load[0] >> 2};
    this.F = {id: f.id[0] >> 1, fassung: f.variant[0] >> 1}; for (const n of ['key', 'p', 'vol', 'pitch', 'at', 'cut', 'send', 'pan', 'bus', 'flags']) this.F[n] = f[n][0] >> 2;
    this.uebersetzt = null; this.rangNr = -1;
  }
  bild(still = false) {
    if (!this.q || this.gestoert > 3) return;
    const a = performance.now(); this.kernMs = this.neuMs = this.neuN = 0;
    try { this.rechne(still); } catch (e) { ++this.gestoert; console.warn('Klang gestört:', e); }
    const d = performance.now() - a, z = (this.zn++ & 255) * 4; this.zeiten[z] = d; this.zeiten[z + 1] = this.kernMs; this.zeiten[z + 2] = this.neuMs; this.zeiten[z + 3] = this.neuN; this.ms += (d - this.ms) * .05; this.spitze = Math.max((this.spitze || 0) * .995, d);
  }
  rechne(still) {
    const q = this.q, K = this.K, F = this.F, V = this.vorrat; const t0 = performance.now(); q.hole(still); this.kernMs = performance.now() - t0; V.bild(this.laeuft); V.beginnt(); const nr = ++this.nr, u32 = q.u32, f32 = q.f32, kopf = q.kopf >> 2;
    if (!this.uebersetzt) { if (!V.klang.length) return; this.uebersetzt = this.namen.map(s => V.nummer.get(s[0]) ?? -1); }
    if (u32[kopf + K.rank] !== this.rangNr) { this.rangNr = u32[kopf + K.rank]; const r = q.rangliste(this.namen.length), o = new Uint8Array(V.klang.length).fill(4); this.uebersetzt.forEach((k, i) => { if (k >= 0) o[k] = Math.min(o[k], r[i]); }); V.ordne(o); }
    const nc = u32[kopf + K.cues], nl = u32[kopf + K.loops], S = this.schritt;
    if (!this.laeuft) { for (let i = 0, p = q.cues >> 2; i < nc; ++i, p += S) q.ende(u32[p + F.key]); this.wartet.clear(); this.uhr = null; if (this.ctx && !document.hidden && navigator.userActivation?.hasBeenActive && nr % 60 === 0) this.ctx.resume().catch(() => {}); return; } // was niemand hoert, ist vorbei
    const c = this.ctx, t = c.currentTime, jetzt = q.f64[(q.kopf >> 3) + K.now];
    if (!this.fest) { this.wache(); if (this.ctx !== c) return; } // neues Pult: seine Uhr beginnt bei null, mit der alten Zeit bliebe es minutenlang stumm
    const o = t - jetzt; this.uhr = this.uhr === null || Math.abs(o - this.uhr) > .12 ? o : this.uhr + (o - this.uhr) * .04; // Musikuhr des Kerns auf der Tonuhr
    const W = this.werte, stell = (n, param, v, tau, wo = t) => { if (Math.abs(v - W[n]) > 1e-4 + Math.abs(W[n]) * .004) { if (W[n] < 0) param.setValueAtTime(v, wo); else param.setTargetAtTime(v, wo, tau); W[n] = v; return true; } };
    for (let b = 0; b < 4; ++b) { const v = f32[kopf + K.gain + b]; if (stell(b, this.bus[b].gain, v, .02)) this.hallbus[b].gain.setTargetAtTime(v, t, .02); }
    const w = Math.min(1, Math.max(0, (f32[kopf + K.size] - .12) / .8)) * Math.PI / 2; stell(4, this.raum[0].gain, Math.cos(w), .25); stell(5, this.raum[1].gain, Math.sin(w), .25); stell(6, this.dumpf.frequency, Math.min(22000, f32[kopf + K.cut] * 1.55), .06);
    for (let art = 0; art < 2; ++art) for (let i = 0, n = art ? nl : nc, p = (art ? q.loops : q.cues) >> 2; i < n; ++i, p += S) {
      const key = u32[p + F.key], s = this.stimmen.get(key);
      if (s) { s.nr = nr; if (((nr + key) & 1) === 0) this.fuehre(s, p, t); } else { const t1 = performance.now(); if (this.beginne(key, p, art === 1, t, jetzt)) { this.neuMs += performance.now() - t1; ++this.neuN; } }
    }
    for (const s of this.stimmen.values()) if (s.nr !== nr && !s.geht) this.ende(s, t);
    if (this.wartet.size) for (const [k, x] of this.wartet) if (x.nr !== nr) this.wartet.delete(k);
    while (this.aus.length) { const s = this.aus.pop(); if (this.stimmen.get(s.key) === s) { this.stimmen.delete(s.key); if (!s.dauer) q.ende(s.key); } this.loese(s); }
  }
  weg(s, art, p, t) { // letzter Knoten vor dem Bus: flach, links und rechts, oder rund um den Kopf
    const c = this.ctx, f32 = this.q.f32, F = this.F, ziel = this.bus[this.q.u32[p + F.bus]];
    if (art === 0) return ziel;
    let k;
    if (art === 1) { k = new StereoPannerNode(c, {pan: f32[p + F.pan]}); s.panWert = f32[p + F.pan]; }
    else { k = new PannerNode(c, {panningModel: 'HRTF', distanceModel: 'linear', rolloffFactor: 0}); this.richte(k, p); ++this.hrtf; }
    k.connect(ziel); return k;
  }
  richte(k, p) { const f32 = this.q.f32, a = p + this.F.p, x = f32[a], y = f32[a + 1], z = f32[a + 2], n = 1 / Math.max(.01, Math.hypot(x, y, z)); if (k.positionX) { k.positionX.value = y * n; k.positionY.value = z * n; k.positionZ.value = -x * n; } else k.setPosition(y * n, z * n, -x * n); } // Kern: x vorn, y rechts, z oben
  beginne(key, p, dauer, t, jetzt) {
    const {u32, f32, u16} = this.q, F = this.F, k = this.uebersetzt[u16[p * 2 + F.id]], flags = u32[p + F.flags], at = f32[p + F.at];
    const teil = this.vorrat.hole(k, u16[p * 2 + F.fassung]);
    if (!teil) { // noch nicht gerechnet: Dauerklaenge warten, ein Schlag lohnt sich nach einer Viertelsekunde nicht mehr
      if (dauer) return;
      const x = this.wartet.get(key); if (!x) this.wartet.set(key, {nr: this.nr, t}); else { x.nr = this.nr; if (t - x.t > .25 + Math.max(0, at)) { this.wartet.delete(key); this.q.ende(key); } }
      return;
    }
    this.wartet.delete(key);
    const c = this.ctx, art = flags & FLACH ? 0 : flags & NAH && this.hrtf < this.kopf ? 2 : 1, laut = f32[p + F.vol], s = {key, dauer, art, teil, nr: this.nr, geht: false, umT: t};
    s.maass = art === 0 ? MITTE : art === 1 ? SEITE : KOPF; s.vol = laut * s.maass; s.cut = this.hell(f32[p + F.cut]); s.hoehe = f32[p + F.pitch]; s.send = f32[p + F.send] * (art ? .66 : 1);
    s.src = new AudioBufferSourceNode(c, {buffer: teil.puffer, playbackRate: s.hoehe, loop: dauer}); s.tief = new BiquadFilterNode(c, {type: 'lowpass', frequency: s.cut, Q: -6}); s.pegel = new GainNode(c, {gain: dauer ? 0 : s.vol}); s.hall = new GainNode(c, {gain: s.send});
    s.src.connect(s.tief).connect(s.pegel); s.ziel = this.weg(s, art, p, t); if (dauer && art) { s.ein = new GainNode(c); s.pegel.connect(s.ein).connect(s.ziel); } else s.pegel.connect(s.ziel); s.pegel.connect(s.hall).connect(this.hallbus[u32[p + F.bus]]);
    s.src.onended = () => this.aus.push(s); ++teil.spielt; this.leben.add(s);
    if (dauer) { s.src.start(t, at % teil.puffer.duration); s.pegel.gain.setTargetAtTime(s.vol, t, .07); } else s.src.start(flags & PLAN ? Math.max(t, this.uhr + jetzt + at) : t);
    this.stimmen.set(key, s);
    return true;
  }
  hell(cut) { return Math.min(cut * 1.55, this.ctx.sampleRate * .499); } // zwei Pole statt einem: gleiche Grenze, wenn sie um das 1.55-Fache hoeher liegt
  fuehre(s, p, t) {
    if (s.geht) return;
    const {u32, f32} = this.q, F = this.F, v = f32[p + F.vol] * s.maass, cut = this.hell(f32[p + F.cut]), h = f32[p + F.pitch], e = f32[p + F.send] * (s.art ? .66 : 1);
    if (Math.abs(v - s.vol) > .0006 + s.vol * .012) { s.pegel.gain.setTargetAtTime(v, t, .035); s.vol = v; }
    if (Math.abs(cut - s.cut) > s.cut * .02) { s.tief.frequency.setTargetAtTime(cut, t, .04); s.cut = cut; }
    if (Math.abs(h - s.hoehe) > .002) { s.src.playbackRate.setTargetAtTime(h, t, .04); s.hoehe = h; }
    if (Math.abs(e - s.send) > .01) { s.hall.gain.setTargetAtTime(e, t, .1); s.send = e; }
    if (s.art === 1) { const x = f32[p + F.pan]; if (Math.abs(x - s.panWert) > .008) { s.ziel.pan.setTargetAtTime(x, t, .03); s.panWert = x; } } else if (s.art === 2) this.richte(s.ziel, p);
    if (s.dauer && s.art && t - s.umT > 1.5) { const nah = u32[p + F.flags] & NAH ? 2 : 1; if (nah !== s.art && (nah === 1 || this.hrtf < this.kopf)) this.wechsle(s, nah, p, t); }
  }
  wechsle(s, art, p, t) { // Dauerklang kommt nah oder geht fern: ueberblenden
    const {ein, ziel} = s; ein.gain.setTargetAtTime(0, t, .06); setTimeout(() => { ein.disconnect(); ziel.disconnect(); }, 600);
    if (s.art === 2) --this.hrtf;
    s.ziel = this.weg(s, art, p, t); s.ein = new GainNode(this.ctx, {gain: 0}); s.pegel.connect(s.ein).connect(s.ziel); s.ein.gain.setTargetAtTime(1, t, .06); s.art = art; s.umT = t;
  }
  ende(s, t) { s.geht = true; s.pegel.gain.cancelScheduledValues(t); s.pegel.gain.setTargetAtTime(0, t, s.dauer ? .06 : .015); s.src.stop(t + (s.dauer ? .5 : .12)); this.stimmen.delete(s.key); }
  loese(s) { if (s.lose) return; s.lose = true; this.leben.delete(s); --s.teil.spielt; s.src.onended = null; s.src.disconnect(); s.tief.disconnect(); s.pegel.disconnect(); s.hall.disconnect(); if (s.art) s.ziel.disconnect(); if (s.art === 2) --this.hrtf; s.ein?.disconnect(); }
  baueAb() { // das alte Pult geht zu und meldet kein Ende mehr: jede Stimme sofort loesen, auch die gerade ausblendenden
    for (const s of this.stimmen.values()) if (!s.dauer) this.q?.ende(s.key);
    for (const s of [...this.leben]) this.loese(s);
    this.stimmen.clear(); this.wartet.clear(); this.aus.length = 0; this.hrtf = 0;
  }
  verstumme() { // anderer Spielstand: ausblenden
    if (this.ctx && this.stimmen.size) { const t = this.ctx.currentTime; for (const s of this.stimmen.values()) { if (!s.dauer) this.q?.ende(s.key); try { this.ende(s, t); } catch { /* Ausgabe schon zu */ } } }
    for (const s of this.aus) this.loese(s);
    this.stimmen.clear(); this.wartet.clear(); this.aus.length = 0;
  }
  spiel(id, laut = 1, hoehe = 1) { this.q?.spiel(id, laut, hoehe); }
  regler(name, wert) { this.q?.regler(name, wert); }
  // Zeit im Hauptfaden aus den letzten 256 Bildern, ohne das Zehntel der laengsten (dort hat ein anderer Faden den Kern gehabt). ms60: umgerechnet auf 60 Bilder je Sekunde,
  // denn ein langsames Bild beginnt mehr Stimmen auf einmal. proSekunde: so viele Stimmen beginnen im Spiel je Sekunde
  aufwand(proSekunde) {
    const n = Math.min(256, this.zn), z = this.zeiten, mitte = l => { l.sort((a, b) => a - b); const k = Math.max(1, Math.ceil(l.length * .9)); let s = 0; for (let i = 0; i < Math.min(k, l.length); ++i) s += l[i]; return s / k; }, kern = [], pult = [], je = [];
    for (let i = 0; i < n; ++i) { const [d, k, b, m] = z.subarray(i * 4, i * 4 + 4); kern.push(k); pult.push(Math.max(0, d - k - b)); if (m) je.push(b / m); }
    const o = {kern: mitte(kern), pult: mitte(pult), stimme: mitte(je)}; o.ms60 = o.kern + o.pult + o.stimme * proSekunde / 60; return o;
  }
  stand() { return {laeuft: this.laeuft, zustand: this.ctx?.state ?? 'wartet', stimmen: this.stimmen.size, hrtf: this.hrtf, ms: this.ms, spitze: this.spitze, uhr: this.uhr, presse: this.presse?.reduction ?? 0, leben: this.leben.size, stumm: this.vorrat.stumm, vorrat: this.vorrat.stand()}; }
}
