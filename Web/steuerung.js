// Angriffsbits entsprechen frame() im Spielkern.
const actions = [
  ['Mouse2', 1, 'Rechtsklick', 'Erster Hieb', 'Hieb ↻'],
  ['KeyV', 2, 'V', 'Lichtwelle', 'Welle'],
  ['ControlLeft', 4, 'Strg links', 'Windsprung', 'Windsprung'],
  ['KeyF', 8, 'F', 'Kraft', 'Kraft'],
  ['KeyQ', 16, 'Q', 'Kraft wechseln', 'Wechsel'],
  ['KeyG', 32, 'G halten · loslassen', 'Lichtkrug', 'Krug'],
  ['Space', 64, 'Leertaste', 'Springen', 'Sprung'],
  ['KeyE', 128, 'E', 'Benutzen', 'Aktion']
];
const get = id => document.getElementById(id);
export function controls(save, close) {
  const active = new Map(), stick = get('stick'), pad = get('pad');
  let x=0, y=0, dx=0, dy=0, pressed=0, released=0, move, look;
  const mode = touch => document.body.classList.toggle('touch', touch);
  mode(matchMedia('(any-pointer: coarse)').matches);
  const down = (id, bit) => {
    if (get('message').textContent) {
      if (bit === 128) close();
      return;
    }
    active.set(id, bit);
    pressed |= bit;
  };
  function up(id, cancel=false) {
    const bit = active.get(id);
    active.delete(id);
    if (bit && !cancel) released |= bit;
    if (bit && cancel) pressed &= ~bit;
    if (move === id) {
      move = null; x=y=0;
      stick.firstElementChild.style.transform = '';
    }
    if (look?.id === id) look = null;
  }
  function reset() {
    for (const id of active.keys()) up(id,true);
    up(move,true); look=null; dx=dy=pressed=released=0;
  }
  for (const [,bit,key,label,short] of actions) {
    const button = document.createElement('button');
    button.textContent = short;
    button.setAttribute('aria-label', label);
    button.dataset.bit = bit;
    pad.append(button);
    const row = document.createElement('div');
    const binding = document.createElement('kbd');
    binding.textContent = key;
    row.append(label, binding);
    if (bit !== 8 && bit !== 1) get('bindings').append(row);
  }
  addEventListener('blur', reset);
  document.addEventListener('visibilitychange', reset);
  addEventListener('keydown', e => {
    if (e.repeat || e.metaKey || e.altKey) return;
    const action = actions.find(a => a[0] === e.code);
    if (!action && !['KeyW','KeyA','KeyS','KeyD','F5','F9'].includes(e.code)) return;
    e.preventDefault();
    mode(false);
    if (e.code === 'F5' || e.code === 'F9') save(e.code === 'F5');
    else down(e.code, action?.[1] ?? 0);
  });
  addEventListener('keyup', e => up(e.code));
  function steer(e) {
    const r=stick.getBoundingClientRect();
    const a=e.clientX-r.left-r.width/2, b=e.clientY-r.top-r.height/2;
    const scale=Math.max(r.width*.32,Math.hypot(a,b));
    x=a/scale; y=-b/scale;
    stick.firstElementChild.style.transform='translate('+x*r.width*.32+'px,'+(-y*r.height*.32)+'px)';
  }
  addEventListener('contextmenu', e => e.preventDefault());
  addEventListener('pointerdown', e => {
    if (!get('deck').hidden) return;
    const id=e.pointerId, target=e.target;
    if (e.pointerType !== 'mouse') mode(true);
    else if (!target.closest('button')) mode(false);
    if (target.closest('#message')) return close();
    if (target.closest('#files')) return;
    target.setPointerCapture(id);
    if (target.closest('#stick')) {
      if (move == null) { move=id; steer(e); }
    } else if (target.dataset.bit) down(id, Number(target.dataset.bit));
    else if (e.button === 2) { mode(false); down(id,1); }
    else if (!look) look={id,x:e.clientX,y:e.clientY};
  });
  addEventListener('pointermove', e => {
    if (move === e.pointerId) steer(e);
    if (look?.id === e.pointerId) {
      dx+=(e.clientX-look.x)*.004; dy-=(e.clientY-look.y)*.004;
      look.x=e.clientX; look.y=e.clientY;
    }
  });
  addEventListener('pointerup', e => up(e.pointerId));
  addEventListener('pointercancel', e => up(e.pointerId,true));
  get('save').onclick=()=>save(true);
  get('load').onclick=()=>{ reset(); save(false); };
  return () => {
    if (get('message').textContent) reset();
    let held=0;
    for (const bit of active.values()) held |= bit;
    const key = k => Number(active.has('Key'+k));
    const args=[x+key('D')-key('A'),y+key('W')-key('S'),dx,dy,!!(pressed&64),!!(pressed&128),pressed,held,released];
    dx=dy=pressed=released=0;
    return args;
  };
}
