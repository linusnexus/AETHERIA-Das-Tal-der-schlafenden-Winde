// Laeuft in einem eigenen Faden, siehe rechner.js
import { effekte } from './tafeln.js';
import { kornTafel, zellTafel } from './koerper.js';
const ganz = g => { let r; while (!(r = g.next()).done); return r.value; };
const TUN = { effekte: () => ganz(effekte()), korn: () => ganz(kornTafel(64)), zelle: () => ganz(zellTafel(128)) };
const puffer = (o, l = new Set()) => { if (ArrayBuffer.isView(o)) l.add(o.buffer); else if (o && typeof o === 'object') for (const x of Object.values(o)) puffer(x, l); return l; };
onmessage = ({ data: name }) => { const wert = TUN[name]?.() ?? null; postMessage([name, wert], [...puffer(wert)]); };
