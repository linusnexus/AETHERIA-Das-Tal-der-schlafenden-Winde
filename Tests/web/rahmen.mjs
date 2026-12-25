// Rahmen fuer Browserproben. Eine Probe je Verhalten, eine Datei je Teil: Tests/web/<teil>.probe.mjs, sie wird von selbst gefunden.
//
//   import {probe, soll} from './rahmen.mjs';
//   probe('Speicher: ein Stand übersteht das Neuladen', async t => {
//     const s = await t.leer();                              // leere Seite derselben Herkunft, zum Pruefen einzelner Module ohne Spiel
//     const da = await s.evaluate(async () => (await import('/spiel/speicher.js')).slot('x'));
//     soll.equal(da, 'x');
//   });
//   probe('Steuerung: W führt nach vorn', async t => {
//     const s = await t.spiel();                             // Spiel mit ?probe, wartet auf window.spiel.bereit
//     await s.keyboard.down('w'); await t.takt(s, 2);        // zwei Sekunden Spielzeit, so schnell der Rechner kann
//   }, {baut: true});
//
// Wahl je Probe: baut     braucht das gebaute Spiel in out/web/spiel (sonst entfaellt sie auf einem Rechner ohne Bau)
//                paket    laeuft gegen das ausgelieferte Paket (out/paket) mit den Kopfzeilen von Vercel
//                fenster  [Breite, Hoehe], finger: true fuer ein Handy, zeit  Grenze in s (60)
//                erlaubt  Muster fuer Meldungen in der Konsole, die zur Probe gehoeren
// Jede andere Fehlermeldung in der Konsole, jeder ungefangene Fehler und jede fehlende Datei laesst die Probe durchfallen.
import assert from 'node:assert/strict';
import path from 'node:path';

export const soll = assert;
export const proben = [];
export const wurzel = path.resolve(import.meta.dirname, '../..');
export class Entfaellt extends Error {}
export const kurz = s => s.toLowerCase().replace(/ä/g, 'ae').replace(/ö/g, 'oe').replace(/ü/g, 'ue').replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '').slice(0, 60);

export function probe(titel, tun, wahl = {}) {
  if (!/^\S+: /.test(titel)) throw Error(`Titel beginnt mit dem Teil und einem Doppelpunkt: «${titel}»`);
  proben.push({titel, tun, wahl: {zeit: 60, fenster: [1280, 720], erlaubt: [], ...wahl}});
}

/** Was eine Probe in die Hand bekommt. Seiten und Zusammenhang entstehen erst, wenn sie gebraucht werden. */
export class Hilfe {
  meldungen = []; werte = []; #zusammenhang = null; #teardown = [];
  constructor(browser, server, wahl, ordner, name) { Object.assign(this, {browser, server, wahl, ordner, name}); }

  async zusammenhang() {
    if (this.#zusammenhang) return this.#zusammenhang;
    const [width, height] = this.wahl.fenster, c = this.#zusammenhang = await this.browser.newContext({viewport: {width, height}, hasTouch: !!this.wahl.finger, isMobile: !!this.wahl.finger, locale: 'de-CH', serviceWorkers: 'block'});
    c.setDefaultTimeout(this.wahl.zeit * 1000);
    return c;
  }
  /** Seite oeffnen; vorher(seite) laeuft, bevor sie laedt (Weichen stellen, Skripte einschieben). */
  async seite(pfad = '/spiel/', {vorher} = {}) {
    const s = await (await this.zusammenhang()).newPage(), nimm = (art, text) => this.meldungen.push({art, text: String(text), zeit: Date.now()});
    s.on('console', m => nimm(m.type(), m.text() + (m.type() === 'error' && m.location().url ? ` (${m.location().url.replace(this.server.url, '')}:${m.location().lineNumber})` : '')));
    s.on('pageerror', e => nimm('error', 'ungefangen: ' + (e.stack ?? e)));
    s.on('crash', () => nimm('error', 'Der Reiter ist abgestürzt'));
    s.on('response', a => { if (a.status() >= 400 && a.url().startsWith(this.server.url)) nimm('error', `${a.status()} ${a.url().replace(this.server.url, '')}`); });
    await vorher?.(s);
    await s.goto(this.server.url + pfad, {waitUntil: 'commit'});
    this.letzte = s; return s;
  }
  leer(wahl) { return this.seite('/proben/leer.html', wahl); }
  /** Spiel oeffnen und warten, bis es laeuft. bild: true laedt den Zeichner mit. */
  async spiel({bild = false, wahl = '', ...rest} = {}) {
    const s = await this.seite(`/spiel/?probe${bild ? '=bild' : ''}${wahl && '&' + wahl}`, rest);
    await s.waitForFunction(() => window.spiel?.bereit); await s.evaluate(() => window.spiel.bereit);
    return s;
  }
  takt(s, sekunden) { return s.evaluate(t => window.spiel.takt(t), sekunden); }
  stand(s) { return s.evaluate(() => window.spiel.stand()); }
  /** Bild als Beleg nach out/web_test ablegen. */
  async bild(s = this.letzte, wie = '') { const ort = path.join(this.ordner, this.name + (wie && '-' + wie) + '.png'); await s.screenshot({path: ort, timeout: 120000}); return ort; }
  /** Messwert, der im Ergebnis stehen soll. */
  messe(name, wert, einheit = '') { this.werte.push({name, wert, einheit}); }
  entfaellt(grund) { throw new Entfaellt(grund); }
  danach(tun) { this.#teardown.push(tun); }
  /** Fehler in der Konsole, die niemand erwartet hat. */
  unerwartet() { return this.meldungen.filter(m => m.art === 'error' && !this.wahl.erlaubt.some(r => r.test(m.text))); }
  async ende() { for (const f of this.#teardown.reverse()) await f(); await this.#zusammenhang?.close().catch(() => {}); }
}
