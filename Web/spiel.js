import {slot} from './speicher.js';
import {prepare, start} from './start.js';
import {receive, names, setLights, clearMoving} from './viewer.js';

const byId = id => document.getElementById(id);
const state = byId('state'), deck = byId('deck'), tip = byId('tip'), message = byId('message');
const keys = new Set();
let dx = 0, dy = 0, jump = false, use = false, notice = '', until = 0;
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
  setLights(core.lights);
  core.mesh = receive.bind(null, true);
  const ids = [...names()];
  const text = ptr => core.UTF8ToString(ptr);
  let previous = performance.now(), busy = false;
  addEventListener('blur', () => { keys.clear(); jump = use = false; });
  addEventListener('keyup', e => keys.delete(e.code));
  addEventListener('pointermove', e => {
    if (e.buttons & 1) { dx += e.movementX * .004; dy -= e.movementY * .004; }
  });
  addEventListener('keydown', async e => {
    if (e.code === 'F5' || e.code === 'F9') {
      e.preventDefault();
      if (busy || e.repeat) return;
      busy = true;
      try {
        if (e.code === 'F5') {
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
      return;
    }
    if (e.repeat) return;
    keys.add(e.code);
    if (e.code === 'Space') jump = true;
    if (e.code === 'KeyE') {
      if (message.textContent) { core._closeDialog(); message.textContent = ''; }
      else use = true;
    }
  });
  function update(now) {
    const dt = Math.max(.001, Math.min(.1, (now - previous) / 1000));
    previous = now;
    const held = key => Number(!message.textContent && keys.has('Key' + key));
    const ticks = Math.ceil(dt * 60);
    let ptr;
    for (let i = 0; i < ticks; ++i) {
      ptr = core._frame(dt / ticks, held('D') - held('A'), held('W') - held('S'), dx, dy, jump, use);
      dx = dy = 0;
      jump = use = false;
    }
    const v = Array.from(core.HEAPF32.subarray(ptr >>> 2, (ptr >>> 2) + 32));
    const hint = text(core._hint());
    message.textContent = text(core._lines());
    tip.textContent = message.textContent ? '' : now < until ? notice : hint ? 'E · ' + hint : '';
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
