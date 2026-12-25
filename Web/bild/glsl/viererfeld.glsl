// Mittel ueber die vier Bildpunkte eines Viererfelds, in dem die Karte ohnehin zusammen rechnet: vier verschiedene Probensaetze zum Preis von einem.
// Manche Karten leiten je Zeile und Spalte ab, andere einmal fuer das ganze Feld. schatten.js misst das beim Laden: uSchQ.x 0 je Zeile, 1 einmal je Feld (drei Werte erreichen alle vier Punkte), 2 nicht brauchbar; yz Ecke, von der die Ableitung ausgeht
uniform vec3 uSchQ;
vec2 viererPlatz() { vec2 b = vec2(ivec2(gl_FragCoord.xy) & 1); return vec2(dFdx(b.x) < 0. ? 1. - b.x : b.x, dFdy(b.y) < 0. ? 1. - b.y : b.y); } // 0 oder 1 je Richtung, auch wenn ein Feld auf einer ungeraden Zeile beginnt
float viererMittel(float v, vec2 q) {
	if (uSchQ.x > 1.5) return v; if (uSchQ.x < .5) { v -= dFdx(v) * (q.x - .5); return v - dFdy(v) * (q.y - .5); }
	vec2 p = abs(q - uSchQ.yz), s = 1. - 2. * uSchQ.yz; return (dFdx(v * (2. * p.x - 1.) * (1. - p.y)) * s.x + dFdy(v * (1. - p.x) * p.y) * s.y) / 3.;
}
