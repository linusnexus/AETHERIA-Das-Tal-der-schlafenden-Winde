// Bild eines Spielstands: das Vorschaubild auf Leinen, an einer Klammer. Fehlt es, malt die Seite Ort und Stunde nach, statt ein leeres Feld zu zeigen.
import { el } from './bausteine.js';
import { leinwand, wuerfel } from './gewebe.js';
import * as S from '../speicher.js';

const TAG = [[5, '#4a5f86', '#e8b99a', '#6f8790'], [7, '#7fa6c4', '#f5d9ac', '#7d9a92'], [12, '#7db3d6', '#dcebe2', '#7fa07c'], [17, '#7d9fc4', '#f3d19a', '#8a9a74'], [19.5, '#54557f', '#ea9a6c', '#5d6672'], [21, '#1c2748', '#4d5a86', '#2f3d50'], [29, '#1c2748', '#4d5a86', '#2f3d50']];
const WELT = { Elysara: ['#6fa8de', '#f7ecd0', '#c9c1ae'], Umbrael: ['#130d26', '#5b468f', '#251b38'] };
export function gemalt(k, b = 640, h = 360) { // Berge in drei Staffeln, Wasserfall und Weg; gleicher Stand, gleiches Bild
	const c = leinwand(b, h), x = c.getContext('2d'), s = k?.stunde ?? 9, i = Math.max(0, TAG.findIndex(t => t[0] > (s < 5 ? s + 24 : s)) - 1), f = WELT[k?.welt] ?? TAG[i].slice(1), r = wuerfel(Math.round((k?.tag ?? 1) * 97 + (k?.gespielt ?? 0) + 5)); let v = x.createLinearGradient(0, 0, 0, h); v.addColorStop(0, f[0]); v.addColorStop(.72, f[1]); x.fillStyle = v; x.fillRect(0, 0, b, h);
	const nacht = s < 5 || s > 20.5 || k?.welt === 'Umbrael'; if (nacht) for (let j = 0; j < 90; ++j) { x.globalAlpha = .3 + r() * .6; x.fillStyle = '#fff6dc'; x.fillRect(r() * b, r() * h * .6, 1.6, 1.6); } x.globalAlpha = 1;
	x.fillStyle = nacht ? '#fdf3d3' : '#fff5d6'; x.beginPath(); x.arc(b * (.2 + .6 * r()), h * .25, nacht ? 13 : 22, 0, 7); x.fill();
	for (let j = 0; j < 4; ++j) { const y0 = h * (.42 + j * .14), k0 = j / 3, zack = 110 - j * 26; x.beginPath(); x.moveTo(0, h); let y = y0 + (r() - .5) * zack * .6; for (let q = 0; q <= b; q += 22 + r() * 34) { x.lineTo(q, y); y = y0 + (r() - .5) * zack * (r() > .8 ? 1.5 : .75); } x.lineTo(b, y); x.lineTo(b, h); x.closePath(); v = x.createLinearGradient(0, y0 - 60, 0, h); v.addColorStop(0, misch(f[1], f[2], .35 + k0 * .65)); v.addColorStop(1, misch(f[2], '#26323a', k0 * .55)); x.fillStyle = v; x.fill(); if (j === 1) { x.fillStyle = 'rgba(255,255,255,.72)'; const w = b * (.3 + .4 * r()); x.fillRect(w, y0 + 6, 9, h * .26); } }
	x.globalCompositeOperation = 'multiply'; for (let j = 0; j < 900; ++j) { x.globalAlpha = .05; x.fillStyle = r() > .5 ? '#3a2c30' : '#ffffff'; x.fillRect(r() * b, r() * h, 30 * r() + 6, 1.4); } x.globalAlpha = 1; x.globalCompositeOperation = 'source-over'; return c;
}
function misch(a, b, k) { const h = s => [1, 3, 5].map(i => parseInt(s.slice(i, i + 2), 16)), p = h(a), q = h(b); return '#' + p.map((v, i) => Math.round(v + (q[i] - v) * k).toString(16).padStart(2, '0')).join(''); }

/** Rahmen mit Bild. weg() gibt den Speicher frei. */
export function standbild(stand, klasse = '') {
	const bild = el('i.bild'), e = el('span.standbild' + klasse, bild, el('i.saum')); let adresse = ''; const zeige = u => { bild.style.backgroundImage = `url(${u})`; };
	if (stand) S.bildVon(stand.id).then(b => { if (b) zeige(adresse = URL.createObjectURL(b)); else { bild.append(gemalt(stand.karte)); e.classList.add('gemalt'); } }); e.weg = () => { if (adresse) URL.revokeObjectURL(adresse); adresse = ''; }; return e;
}
