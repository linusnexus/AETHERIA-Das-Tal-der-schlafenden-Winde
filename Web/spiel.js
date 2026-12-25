import {controls} from './steuerung.js';
import {slot} from './speicher.js';
import {prepare, start} from './start.js';
import {Klang, ausKern} from './klang/klang.js';
import {receive, names, setLights, clearMoving} from './viewer.js';

const byId = id => document.getElementById(id);
const state = byId('state'), deck = byId('deck'), tip = byId('tip'), message = byId('message');
const klang = window.klang = new Klang(); // rechnet schon, waehrend die Welt entsteht, und wartet auf die erste Beruehrung
let notice = '', until = 0;
function notify(text) {
  notice = text;
  until = performance.now() + 3200;
}

async function play() {
  const {core, light} = await prepare();
  core.mesh = receive.bind(null, false);
  core.lights = [];
  state.textContent = 'Das Tal entsteht · Landschaft, Häuser und Licht …';
  await new Promise(resolve => setTimeout(resolve, 80));
  start(core, light);
  klang.verbinde(ausKern(core));
  setLights(core.lights);
  core.mesh = receive.bind(null, true);
  const ids = [...names()];
  const text = ptr => core.UTF8ToString(ptr);
  let previous = performance.now(), busy = false, stumm = false;
  const read = controls(async writing => {
    if (busy) return;
    busy = true;
    try {
      if (writing) {
        await slot(text(core._saveGame()));
        notify('Im Browser gespeichert');
      } else {
        const save = await slot();
        if (!save) return notify('Noch kein Spielstand vorhanden');
        if (!core.ccall('loadGame', 'number', ['string'], [save])) throw Error();
        message.textContent = '';
        notify('Spielstand geladen');
      }
    } catch { notify('Der Spielstand konnte nicht verarbeitet werden.'); }
    finally { busy = false; }
  }, () => { core._closeDialog(); message.textContent = ''; });
  function update(now) {
    const dt = Math.max(.001, Math.min(.1, (now - previous) / 1000));
    previous = now;

    const ticks = Math.ceil(dt * 60);
    let ptr;
    for (let i = 0; i < ticks; ++i) {
      ptr = core._frame(dt / ticks, ...read());
      const info = text(core._feedbackText());
      if (info) notify(info);
    }
    klang.bild();
    if (klang.vorrat.stumm !== stumm && (stumm = klang.vorrat.stumm)) notify('Der Ton lädt gerade nicht. Es wird weiter versucht.');
    const glow = core._bladeGlow();
    const power = text(core._powerName());
    byId('status').textContent = power + ' · ' + (glow < 0 ? 'Klinge fehlt' : 'Glanz ' + glow + '%');
    byId('power').textContent = power;
    const v = Array.from(core.HEAPF32.subarray(ptr >>> 2, (ptr >>> 2) + 32));
    const hint = text(core._hint());
    message.textContent = text(core._lines());
    tip.textContent = message.textContent ? '' : now < until ? notice : hint ? (document.body.classList.contains('touch') ? 'Aktion · ' : 'E · ') + hint : '';
    const hide = ids.filter(id => !core.ccall('visible', 'number', ['string'], [id]));
    clearMoving();
    core.lights = [];
    core._draw();
    const w = Math.round(innerWidth * devicePixelRatio), h = Math.round(innerHeight * devicePixelRatio);
    const fov = Math.atan(Math.tan(v[6] * Math.PI / 360) * h / w) * 360 / Math.PI;
    return {w,h,from:v.slice(0,3),to:v.slice(3,6),fov,hour:v[7],rain:v[8],wet:v[9],
      over:v[10],t:v[11],exp:v[12],under:v[13],sunv:v.slice(14,17),body:v.slice(17,20),
      world:v.slice(20,24),sight:v.slice(24,28),push:v.slice(28),lights:core.lights,hide};
  }
  async function loop(now) {
    try {
      await window.shot(update(now));
      deck.hidden = true;
      requestAnimationFrame(loop);
    } catch (error) { fail(error); }
  }
  requestAnimationFrame(loop);
}
function fail(error) {
  console.error(error);
  deck.hidden = false;
  state.textContent = 'Das Tal konnte nicht geladen werden. ' + error.message;
}
play().catch(fail);
