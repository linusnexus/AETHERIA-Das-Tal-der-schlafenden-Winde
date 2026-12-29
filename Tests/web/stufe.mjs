// Erste Bildqualitaet je Grafikkarte (Web/bild/stufe.js), mit den Namen, wie Chrome, Edge, Firefox und Safari sie nennen
import { ersteStufe } from '../../Web/bild/stufe.js';
const A = n => `ANGLE (${n} Direct3D11 vs_5_0 ps_5_0, D3D11)`, soll = [
	[2, A('NVIDIA, NVIDIA GeForce RTX 3060 (0x00002504)')], [2, A('NVIDIA, NVIDIA GeForce GTX 1660 SUPER')], [2, A('NVIDIA, NVIDIA GeForce RTX 4070 Laptop GPU')], [2, A('AMD, AMD Radeon RX 6600 XT')], [2, A('AMD, AMD Radeon(TM) RX 5700')], [2, A('Intel, Intel(R) Arc(TM) A770 Graphics')], [2, 'ANGLE (Apple, ANGLE Metal Renderer: Apple M2 Pro, Unspecified Version)'], [2, 'ANGLE (NVIDIA, NVIDIA GeForce GTX 980 Direct3D11 vs_5_0 ps_5_0), or similar'],
	[1, A('Intel, Intel(R) UHD Graphics 770')], [1, A('Intel, Intel(R) Iris(R) Xe Graphics')], [1, A('AMD, AMD Radeon(TM) Graphics')], [1, A('NVIDIA, NVIDIA GeForce MX350')], [1, 'Apple GPU'], [1, ''], [1, A('Intel, Intel(R) Arc(TM) Graphics')],
	[0, A('Intel, Intel(R) HD Graphics 4000')], [0, A('NVIDIA, NVIDIA GeForce GT 710')], [0, 'ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device (Subzero)))'], [0, A('Microsoft, Microsoft Basic Render Driver')],
	[1, 'Apple GPU', true], [1, 'Adreno (TM) 740', true], [0, 'Adreno (TM) 619', true], [0, 'Mali-G78', true]];
let schlecht = 0; for (const [s, n, h] of soll) { const i = ersteStufe(n, h); if (i !== s) { schlecht++; console.log(`  FEHLER ${n}: ${i} statt ${s}`); } } console.log(`${schlecht ? '[FEHLER]' : '[ok]    '} Erste Bildqualität: ${soll.length} Grafikkarten, ${schlecht} falsch`); process.exit(schlecht ? 1 : 0);
