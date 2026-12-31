// Gemeinsamer Kopf jedes Programms, von B.stoff immer vorangestellt: Genauigkeit, Uniforms des Bildes, kleine Helfer.
// Gesetzt sind ECKEN oder FARBE, dazu die Mischung (FEST, SCHEIN, ZUSATZ, VERZERRUNG, AUFKLEBER, VOLL, NURTIEFE) und TEMPO, wenn zeitlich geglaettet wird.
precision highp float; precision highp int; precision highp sampler2D; precision highp sampler3D; precision highp sampler2DArray; precision highp samplerCube; precision highp sampler2DShadow; precision highp usampler2D; precision highp isampler2D; precision highp usampler3D; precision highp usampler2DArray;
uniform mat4 projectionMatrix, viewMatrix;            // Kamera des laufenden Durchgangs, auch im Schatten: nur ueber clip() benutzen
uniform mat4 uSicht, uProj, uSichtProj, uProjSichtUm; // Hauptkamera, mit Versatz der Glaettung
uniform mat4 uSichtProjRuhig, uVorSichtProj;          // dieses und voriges Bild ohne Versatz
uniform vec3 uAuge, uVorn, uStrahlV, uStrahlX, uStrahlY; // Strahl durch den Bildpunkt: strahl(uv), Laenge 1 m nach vorn
uniform vec4 uGroesse;                                // Breite, Hoehe, 1/Breite, 1/Hoehe
uniform float uUhr, uZeit, uDt, uBild;                // Uhr der Buehne (Umlauf 4096), Spielzeit (Umlauf 3600), Schritt, Bildnummer (Umlauf 1024)
uniform vec3 uSonne, uLicht, uSonneC, uNebelC; uniform float uNebelK; // uSonne steht nachts unter dem Horizont; uLicht zeigt zur Sonne oder zum Mond, uSonneC ist dessen Farbe
uniform float uNacht, uRegen, uNass, uWolken, uUnter, uBelichtung;    // 0..1; uUnter: Auge unter Wasser
uniform int uViel;                                    // immer 99. Als Grenze einer Schleife, min(4, uViel), bleibt sie eine Schleife: Der Uebersetzer von Windows rollt feste Grenzen aus und braucht dann Sekunden
uniform int uGebiete;                                 // Bit g: das Programm fuer den Boden von Gebiet g ist bereit (gebiete.js)
uniform vec4 uWelt;                                   // wie uWorld in Shaders/: x Himmel, y Tiefe, z Wolkendecke, w Aufklaren 0..3
uniform vec4 uWind;                                   // xy Richtung, z Staerke, w Wind der Stimmung
uniform vec4 uDruck[8];                               // Druckwellen: Mitte, w Alter in s (> 6: keine); uDruckK: x Reichweite, y Staerke
uniform vec4 uDruckK[8];
uniform vec4 uLichter;                                // Hochlaub: Mitte, Hoehe der Lichterwelle, Rest darueber (1 aus), siehe Aether/Lichterzug.h
uniform vec3 uKoerper; uniform vec4 uSchneise;        // Figur; Sichtschneise im Laub: Ort und Halbmesser (0 aus)
uniform vec3 uTonSonne, uTonZenit, uTonHorizont, uTonBoden, uTonNebel; // Stimmung (SkyTone), linear
uniform vec4 uTonA, uTonB, uTonGrad;                  // A: Dunst, Dunkel, Saettigung, Kontrast. B: Wind, Bodennebel, seine Oberkante, Sterne
uniform sampler2D uTiefe; uniform vec4 uTiefeK;       // Tiefe des Festen (Kopie, darf beim Zeichnen gelesen werden), siehe tiefe.glsl
uniform sampler2D uGeo, uKopie;                       // Normale + Stoff + Merkmale; Farbe mit Tusche vor Wasser und Effekten

const float PI = 3.14159265;
#define MERK_BEWEGT 1
#define MERK_OHNE_TUSCHE 2
#define MERK_LEUCHTET 4
#define MERK_KOERPER 8 // Figuren und bewegte Dinge, auch ohne zeitliche Glaettung: Aufkleber und Bodenzeichen laufen unter ihnen durch

vec3 drehe(vec4 q, vec3 v) { vec3 t = 2.0 * cross(q.xyz, v); return v + q.w * t + cross(q.xyz, t); }
vec2 okt(vec3 n) { n /= abs(n.x) + abs(n.y) + abs(n.z); return n.z >= 0.0 ? n.xy : (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0); }
vec3 oktUm(vec2 e) { vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y)); float t = max(-n.z, 0.0); n.xy += vec2(n.x >= 0.0 ? -t : t, n.y >= 0.0 ? -t : t); return normalize(n); }
vec3 strahl(vec2 uv) { return uStrahlV + (uv.x * 2.0 - 1.0) * uStrahlX + (uv.y * 2.0 - 1.0) * uStrahlY; }
vec4 wurzelfarbe(vec4 c) { return vec4(c.rgb * c.rgb, c.a); }              // Farben aus dem Kern liegen als Wurzel
vec4 farbe32(uint c) { return wurzelfarbe(vec4(c & 255u, (c >> 8) & 255u, (c >> 16) & 255u, c >> 24) / 255.0); }

#ifdef ECKEN
invariant gl_Position;
vec4 clip(vec3 ort) { return projectionMatrix * (viewMatrix * vec4(ort, 1.0)); }
 #if defined(TEMPO) && defined(BEWEGT)
out highp vec4 vWegJetzt, vWegVor;
void weg(vec3 jetzt, vec3 vorher) { vWegJetzt = uSichtProjRuhig * vec4(jetzt, 1.0); vWegVor = uVorSichtProj * vec4(vorher, 1.0); }
 #else
void weg(vec3 jetzt, vec3 vorher) {}
 #endif
#endif

#ifdef FARBE
#define VORN (!gl_FrontFacing)                        // die Ansicht spiegelt (Kern: +Y rechts), darum nie gl_FrontFacing selbst benutzen
 #if defined(FEST)
  #if defined(PAAR)
layout(location = 0) out vec4 oFarbe; layout(location = 1) out vec4 oGeo; // eigenes Ziel mit zwei Bildern (Baumtafeln)
  #else
layout(location = 0) out uvec4 oFest;                 // ein Ziel statt drei: Chrome uebersetzt unter Windows jedes Programm mit mehreren Zielen beim ersten Zeichnen ein zweites Mal, mitten im Bild. kette.js teilt danach auf
   #if defined(TEMPO) && defined(BEWEGT)
in highp vec4 vWegJetzt, vWegVor;
   #endif
// Einziger Ausgang fuer Festes: Farbe linear, Normale im Kernraum, Stoffnummer, Summe aus MERK_*. Gepackt: x rot und gruen, y blau und Normale, z Weg im Bild, w Stoff, Merkmal, belegt
void fest(vec3 c, vec3 n, float stoff, int merkmal) {
	c = clamp(c, vec3(0.0), vec3(200.0)); vec2 weg = vec2(0.0); uvec2 r = uvec2(clamp(okt(n) * 0.5 + 0.5, 0.0, 1.0) * 255.0 + 0.5);
   #if defined(TEMPO) && defined(BEWEGT)
	merkmal |= MERK_BEWEGT; weg = (vWegJetzt.xy / vWegJetzt.w - vWegVor.xy / vWegVor.w) * 0.5;
   #endif
	oFest = uvec4(packHalf2x16(c.rg), (packHalf2x16(vec2(c.b, 0.0)) & 65535u) | r.x << 16 | r.y << 24, packHalf2x16(weg), uint(stoff + 0.5) | uint(merkmal) << 8 | 65536u);
}
  #endif
 #elif defined(GANZZAHL)
layout(location = 0) out uvec4 o;                     // Ziel mit ganzen Zahlen (defines: { GANZZAHL: 1 })
 #elif !defined(NURTIEFE)
layout(location = 0) out vec4 o;                      // schein, zusatz, aufkleber: vormultipliziert, Alpha 0 leuchtet nur. verzerrung: xy Bildanteile
 #endif
 #if defined(VOLL)
in vec2 q;                                            // 0..1 ueber das Bild, y nach oben
 #endif
// Rauschen je Bildpunkt fuer Punktraster (0..1), ruhig und gut verteilt
float raster(vec2 px) { return fract(52.9829189 * fract(dot(floor(px), vec2(0.06711056, 0.00583715)))); }
#endif
