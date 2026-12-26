// Fuer Programme, die in ein Schattenbild zeichnen. Was Licht durchlaesst, laesst jeden vierten Bildpunkt offen; der Filter der Abfrage mittelt das genau auf ein Viertel Licht,
// und das Uebersichtsbild erkennt am Muster, dass hier Laub (gerade Zeile) oder Tuch und Papier (ungerade Zeile) haengt und faerbt den Rest.
//   if (schattenLoch(LOCH_LAUB, ort)) discard;       ort in Weltkoordinaten, am besten der Ort des ganzen Blatts oder Bueschels
#define LOCH_LAUB 0
#define LOCH_TUCH 1
// Zwei Lagen Laub uebereinander treffen meist verschiedene Punkte: dichte Kronen werden dunkel. Tuch bleibt gleichmaessig, dort saehe man die Grenzen
bool schattenLoch(int art, vec3 ort) { return ivec2(gl_FragCoord.xy) % 2 == ivec2(art == LOCH_LAUB ? int(floor(dot(ort, vec3(1.31, .87, 1.13)))) & 1 : 0, art); }
// Schrumpfen am Rand des nahen Feldes, damit Halme nicht an einer Kante aufhoeren zu werfen: 1 nah, 0 ab `ende` Metern
float schattenHalm(vec3 ort, vec3 auge, float ende) { return 1. - smoothstep(ende * .62, ende, distance(ort.xy, auge.xy)); }
