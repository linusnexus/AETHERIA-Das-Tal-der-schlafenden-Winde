// Satz 0 «allgemein»: ordnet die Zeichnungen Paint und Mote aus Stage.h den Bildern aus bilder.glsl zu. Reihenfolge ist Vertrag mit dem Kern.
vec4 look(int id, FxIn f) {
  switch (id) {
    case 0: return malSchein(f); case 1: return malBlitzstern(f); case 2: return malStern(f); case 3: return malReif(f); case 4: return malTuschring(f, .82); case 5: return malRissring(f);
    case 6: return malSichel(f, .55, 1.); case 7: { FxIn g = f; g.glow *= .55; return malSichel(g, .98, 1.); } case 8: return malSichel(f, .72, 1.35); case 9: return malNadel(f); case 10: return malDruck(f);
    case 11: return malRiss(f); case 12: return malBrand(f); case 13: return malFrost(f); case 14: return malPfuetze(f); case 15: return malRanken(f); case 16: return malBlitz(f); case 17: return malStrahl(f); case 18: return malWebstrahl(f);
    case 19: return malFlamme(f); case 20: return malRauchsaeule(f); case 21: return malStaubwand(f); case 22: return malWindlinien(f); case 23: return malRunen(f); case 24: return malGewebe(f); case 25: return malSchild(f); case 26: return malPortal(f);
    case 27: return malBlueten(f); case 28: return malSpritzer(f); case 29: return malBahnen(f); case 31: return malWelle(f); case 32: return malSpalt(f); case 33: return malKralle(f); case 34: return malVorhang(f); default: return malSchein(f);
  }
}
#define FX_BEND
vec2 bend(int id, FxIn f) { // Druckwelle: ein Ring, der nach aussen drueckt, mit feiner Unruhe
  vec2 p = f.form == F_RING ? vec2(cos(f.uv.x * 2. * FX_PI), sin(f.uv.x * 2. * FX_PI)) * (.7 + .3 * f.uv.y) : f.form == F_CARD || f.form == F_PLANE ? f.uv : vec2(f.uv.x * 2. - 1., f.uv.y); float r = length(p), e = 1. - f.t; vec2 n = p / max(r, .02); float w = r - .68; float ring = -w * exp(-w * w * 26.) * 7.; vec2 u = wirbel(p * 2.4 + f.seed * 9., f.now * 9.); return (n * ring + u * .35 * glatt(1., .3, r)) * .011 * f.glow * e * glatt(1., .82, r); // Staerke steckt in glow, bei 1 rund ein Hundertstel des Bildes: die Luft flimmert, Koerper dahinter bleiben ganz
}
vec4 mote(int id, FxIn f) { return mote_(id, f); }
