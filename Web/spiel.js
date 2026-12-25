import {controls} from './steuerung.js';
import {slot} from './speicher.js';
import {prepare, start} from './start.js';
import {bericht} from './bericht.js';

const byId = id => document.getElementById(id);
const state = byId('state'), deck = byId('deck'), tip = byId('tip'), message = byId('message');
// ?probe: der Takt kommt von aussen (window.spiel), gezeichnet wird nur mit ?probe=bild und nur auf Wunsch. Docs/Web-Aufbau.md, Abschnitt 8
const probe = new URLSearchParams(location.search).get('probe');
let notice = '', until = 0;
function notify(text) {
  notice = text;
  until = performance.now() + 3200;
}

async function play() {
  const nichts = {receive() {}, names: () => [], setLights() {}, clearMoving() {}};
  const [{core, light}, {receive, names, setLights, clearMoving}] = await Promise.all([prepare(), probe === '' ? nichts : import('./viewer.js')]);
  core.mesh = receive.bind(null, false);
  core.lights = [];
  state.textContent = 'Das Tal entsteht · Landschaft, Häuser und Licht …';
  await new Promise(resolve => setTimeout(resolve, 80));
  start(core, light);
  setLights(core.lights);
  core.mesh = receive.bind(null, true);
  const ids = [...names()];
  const text = ptr => core.UTF8ToString(ptr);
  let previous = performance.now(), busy = false, view = [];
  const save = async () => { await slot(text(core._saveGame())); return 'dieser Browser'; };
  const read = controls(async writing => {
    if (busy) return;
    busy = true;
    try {
      if (writing) {
        await save();
        notify('Im Browser gespeichert');
      } else {
        const stored = await slot();
        if (!stored) return notify('Noch kein Spielstand vorhanden');
        if (!core.ccall('loadGame', 'number', ['string'], [stored])) throw Error('Der Kern nimmt den Stand nicht an');
        message.textContent = '';
        notify('Spielstand geladen');
      }
    } catch (error) {
      notify('Der Spielstand konnte nicht verarbeitet werden.');
      if (writing) bericht.melde(error, 'speicher'); else bericht.notiz('Laden: ' + error.message);
    } finally { busy = false; }
  }, () => { core._closeDialog(); message.textContent = ''; });

  function step(dt) {
    const ticks = Math.ceil(dt * 60 - 1e-6);
    let ptr;
    for (let i = 0; i < ticks; ++i) {
      ptr = core._frame(dt / ticks, ...read());
      const info = text(core._feedbackText());
      if (info) notify(info);
    }
    view = Array.from(core.HEAPF32.subarray(ptr >>> 2, (ptr >>> 2) + 32));
    const glow = core._bladeGlow(), power = text(core._powerName()), hint = text(core._hint());
    byId('status').textContent = power + ' · ' + (glow < 0 ? 'Klinge fehlt' : 'Glanz ' + glow + '%');
    byId('power').textContent = power;
    message.textContent = text(core._lines());
    tip.textContent = message.textContent ? '' : performance.now() < until ? notice : hint ? (document.body.classList.contains('touch') ? 'Aktion · ' : 'E · ') + hint : '';
  }
  function picture() {
    const v = view, hide = ids.filter(id => !core.ccall('visible', 'number', ['string'], [id]));
    clearMoving();
    core.lights = [];
    core._draw();
    const w = Math.round(innerWidth * devicePixelRatio), h = Math.round(innerHeight * devicePixelRatio);
    const fov = Math.atan(Math.tan(v[6] * Math.PI / 360) * h / w) * 360 / Math.PI;
    return window.shot({w,h,from:v.slice(0,3),to:v.slice(3,6),fov,hour:v[7],rain:v[8],wet:v[9],
      over:v[10],t:v[11],exp:v[12],under:v[13],sunv:v.slice(14,17),body:v.slice(17,20),
      world:v.slice(20,24),sight:v.slice(24,28),push:v.slice(28),lights:core.lights,hide});
  }
  // Der Kern haelt beim ersten Fehler an, sein Speicher ist danach nicht mehr verlaesslich. Der Zeichner darf stolpern.
  const rechne = bericht.wache('kern', step, {nach: 1}), zeichne = bericht.wache('zeichner', picture);
  async function loop(now) {
    if (bericht.steht) return;
    const dt = Math.max(.001, Math.min(.1, (now - previous) / 1000));
    previous = now;
    rechne(dt);
    if (bericht.steht) return;
    await zeichne();
    deck.hidden = true;
    if (!bericht.steht) requestAnimationFrame(loop);
  }
  const go = () => { previous = performance.now(); requestAnimationFrame(loop); };
  bericht.anbinden({kern: core, sichern: save, weiter: probe === null ? go : () => {},
    datei: async () => ({name: 'aetheria-stand.txt', text: await slot()}),
    lage: () => ({Ort: view.slice(17, 20).map(x => x.toFixed(1)).join(' '), Spielzeit: Math.round(view[11] ?? 0) + ' s', Stunde: (view[7] ?? 0).toFixed(1)})});
  if (probe === null) return go();
  rechne(1 / 60);
  deck.hidden = true;
  return {kern: core, zeichne: () => probe ? zeichne() : Promise.reject(Error('Zeichnen nur mit ?probe=bild')),
    takt(seconds) { for (let n = Math.round(seconds * 60); n > 0; --n) rechne(1 / 60); },
    stand: () => ({titel: false, seite: message.textContent ? 'gespraech' : '', ort: view.slice(17, 20), leben: null, stunde: view[7], zeit: view[11], meldung: notice, hinweis: tip.textContent})};
}

const started = play();
if (probe !== null) window.spiel = {bereit: started.then(griff => { Object.assign(window.spiel, griff); })};
started.catch(error => {
  state.textContent = 'Das Tal konnte nicht geladen werden.';
  bericht.melde(error, 'start');
});
