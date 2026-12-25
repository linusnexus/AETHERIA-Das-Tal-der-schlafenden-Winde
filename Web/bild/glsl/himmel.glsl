// Himmel. himmelVoll rechnet alles (nur Hintergrund und Tafel), himmelWeich liest die Tafel (Spiegelung, Umgebungslicht), dunstfarbe die Tafel fuer den Nebel.
// Tafel: u Himmelsrichtung, v Hoehe mit Wurzelverlauf (mehr Zeilen am Horizont).
#include <rauschen>
#include <AeSkyValley>
#include <AeSkyHeaven>
#include <AeSkyAbyss>
#include <AeSky>
uniform sampler2D uHimmelTafel, uDunstTafel;
vec2 tafelOrt(vec3 d) { return vec2(atan(d.y, d.x) * 0.15915494 + 0.5, 0.5 + 0.5 * sign(d.z) * sqrt(abs(d.z))); }
vec3 tafelRichtung(vec2 uv) { float a = (uv.x - 0.5) * 6.2831853, h = uv.y * 2.0 - 1.0; h = clamp(h * abs(h), -1.0, 1.0); return vec3(vec2(cos(a), sin(a)) * sqrt(max(0.0, 1.0 - h * h)), h); }
vec3 himmelVoll(vec3 d) { return AeSky(d, uSonne, uZeit, uWolken, uNacht, uWelt); }
vec3 himmelWeich(vec3 d, float rau) { return textureLod(uHimmelTafel, tafelOrt(d), 0.0).rgb; }
vec3 dunstfarbe(vec3 d) { return textureLod(uDunstTafel, tafelOrt(d), 0.0).rgb; }
