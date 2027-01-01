// Formen der acht Laender um das Tal: jede eine reine Funktion von (x, y), Hoehe in Metern ueber dem Tal-Null
#pragma once
#include "Aether/Outland.h"

namespace aether { struct World; }
namespace aether::land {
struct Cell { float d1 = 1e9f, d2 = 1e9f; V2 c; float q = 0, p = 0; }; // naechster und zweitnaechster Kern, zwei feste Zufallszahlen des Kerns
Cell cells(float x, float y, float size, uint32_t seed, float jitter = .8f);
inline float crest(float x, float y, int oct, uint32_t seed) { return std::max(0.f, 1.f - std::fabs(fbm(x, y, oct, seed)) * 2.4f); } // 1 auf dem Kamm
inline float steps(float h, float st, float lo, float hi) { const float f = h / st, i = std::floor(f); return (i + smooth(lo, hi, f - i)) * st; } // Stufen mit Boeschung
struct LineHit { float d = 1e9f, at = 0, z = 0; }; LineHit along(const V3* p, int n, float x, float y);

float shore(float x, float y);                    // Meter landeinwaerts, negativ im Meer
float nebel(float x, float y); float kueste(float x, float y); float gras(float x, float y); float dorn(float x, float y);
float glas(float x, float y); float frost(float x, float y); float asche(float x, float y); float uhr(float x, float y);
float form(float x, float y);                     // alle Laender gemischt, ohne Wasser, Plaetze und Wege
float form(float x, float y, const float w[kLands]); // dasselbe mit schon bekannten Gewichten (landMix)
struct Lake { const char* id; /* «tuempel»: die kleinen schwarzen im Nebelwald, alle in einem Netz */ V2 p; float rx, ry, yaw, z, deep; uint8_t wann = 0; /* 1: lag, wo jetzt ein neuer Platz oder Weg liegt, gibt es nur noch fuer den Wuerfel des Waldes. 2: Weiher auf einem neuen Dorfplatz, wird nach dem Platz geformt */ }; const std::vector<Lake>& lakes(); float lakeAt(const Lake& l, float x, float y); // 0 Mitte .. 1 Ufer
extern const V3 kGlacier[5]; constexpr float kGlacierW = 30.f; float glacierAt(float x, float y); // 1 auf dem Eis .. 0
constexpr V2 kKrater{978, 68}; constexpr float kKraterFloor = 134.f, kKraterTop = 180.f;

float shaped(float x, float y, bool ways);        // Form mit Fluessen, Seen und Plaetzen, auf Wunsch mit den Wegen: das Werkzeug legt sie erst
struct WayHit { float d = 1e9f; float z = 0, w = 0; }; WayHit wayAt(float x, float y); // naechster Weg
float wayEdge(float x, float y); // Abstand zum Rand des getretenen Wegs; auf Dorfplaetzen liegt keiner, dort geht man auf Bohlen und Platten
void skin(Vertex& v); // Farbe, Art und Wegrand einer Ecke, wie landTile sie setzt: auch der Rand des Tals traegt sie, wo das Land schon beginnt
V3 netzNormale(float x, float y); // Neigung des 2.5-m-Netzes im Land, auch am Rand des Tals, wo das Tal selbst nur eine Seite kennt
float cutRiver(float H, float d, float z, float w); const std::vector<std::vector<const char*>>& roads(); // Halte der Wege in ihrer Reihenfolge
// Aschelande: dieselben Zahlen wie AePlates, AeAshCover und AeRift in Shaders/AetherCommon.ush, damit Gelaende, Bild und Regel dieselbe Spalte meinen
struct Scholle { float d = 0, q = 0; V2 r; }; Scholle scholle(float x, float y); float ascheDecke(float x, float y); bool rauchloch(float x, float y, V2& p); /* das naechste Loch in den Aschefeldern, aus dem es qualmt: gleiche Lage wie in AeAshField */
struct Ader { float d = 1e9f, heiss = 0, halb = 0; }; Ader ader(float x, float y); // Abstand zur Mitte der Spalte in m, Hitze 0..1, halbe Breite
float freiland(float x, float y);                 // 1 offenes Land .. 0 auf Wegen, in Doerfern, Lagern, an Rastlichtern, auf Kampfplaetzen und Grundstuecken
float glutnetz(float x, float y);                 // dasselbe in den Aschelanden, dazu der Sims am Feuerberg
float feuerberg(float x, float y); /* Hoehe des Feuerbergs, weit weg -1e9 */ constexpr V2 kGipfel{1085, 148}, kSims{1140, -70}; /* ebener Sims an der Aussenflanke: der einzige Platz zum Kaempfen vor der Kante */ constexpr float kSimsZ = 121;
float ascheRelief(float x, float y, float netz);  // Schollen, Wehen, Grate und die Spalten selbst, kommt auf form() obendrauf
// Frostgipfel: dieselben Zahlen wie AeDrift, AeIceField und AeCrevasse in Shaders/AetherCommon.ush
V2 wehe(float x, float y);                        // Schneewehe: Lage im Zug 0 .. 1 (Kamm bei .74), Staerke 0 .. 1
float eisfeld(float x, float y);                  // 1 blankes Eis .. 0 Schnee
Ader spalte(float x, float y);                    // Gletscherspalte: Abstand zur Mitte in m, offen 0 .. 1, halbe Breite
float frostRelief(float x, float y, float netz);
// Nebelwald: dieselben Zahlen wie AeRootRun
float wurzelzug(float x, float y);                // 1 auf einem Strang aus Wurzeln .. 0 daneben
float nebelRelief(float x, float y, float netz);
// Dornenwald: dieselben Zahlen wie AeThorn und AeRampart
float dornranke(float x, float y);                // 1 im Dornicht am Boden .. 0
float wurzelwall(float x, float y);               // 1 auf einem Wall aus Wurzeln und Erde .. 0
float dornRelief(float x, float y, float netz);
// Glasgrat: dieselben Zahlen wie AeGlassPlate, AeGully und AeShardRim
Scholle glasplatte(float x, float y); float glasfeld(float x, float y); // Platten aus Glas auf dem Fels, d in m; wo sie liegen 0 .. 1
float rinne(float x, float y);                    // 1 in einer Rinne .. 0
Ader scherben(float x, float y);                  // Kamm aus stehenden Scherben: Abstand zur Mitte in m, Staerke 0 .. 1, halbe Breite
float glasRelief(float x, float y, float netz);
// Kueste, Uhrenwueste, Grasmeer: dieselben Zahlen wie AeReef, AePan, AeYardang, AeStoneRun und AeBog
float rippelfeld(float x, float y);               // 1 vom Wind geriffelter Sand am Strand («weht» in AeKuesteGround) .. 0: bleibt frei von Halmen
float riff(float x, float y); float kuesteRelief(float x, float y, float netz);   // 1 Felsbank am Strand .. 0 Sand
float pfanne(float x, float y); float windkante(float x, float y); float uhrRelief(float x, float y, float netz); // Salz- und Tonpfanne; vom Sand geschliffener Ruecken laengs zum Wind
float steinzug(float x, float y); float sumpf(float x, float y); float grasRelief(float x, float y, float netz);  // Steinruecken; nasse Mulde
// Plaetze und Wege, die dazukamen, als der Wald schon stand (die letzten in kSpots und kRoads). Der Wald wuerfelt weiter, als gaebe es sie nicht, und verliert danach nur, was dort im Weg stuende: ueberall sonst bleibt jeder Baum stehen
constexpr size_t kNeuOrte = 3, kNeuWege = 3; struct OhneNeu { OhneNeu(); ~OhneNeu(); OhneNeu(const OhneNeu&) = delete; OhneNeu& operator=(const OhneNeu&) = delete; }; bool ohneNeu(); // solange einer lebt, rechnet dieser Faden das Land von frueher
bool neuNah(float x, float y, float r); // reicht ein neuer Platz oder Weg samt seiner Boeschung bis hierher?
void waters(World& w); // Fluesse, Seen, Meer als World::sheets
void lay(std::vector<int> riverLen, std::vector<float> riverPts, std::vector<int> wayLen, std::vector<float> wayPts); // nur fuer das Werkzeug: andere Linien statt derer aus Ways.inl
struct Band { float lo = -1e9f, hi = 1e9f; void cone(float d, float z, float k, float far) { const float s = k * d + 60.f * sqr(sqr(d / far)); lo = std::max(lo, z - s); hi = std::min(hi, z + s); } float in(float H) const { return lo > hi ? (lo + hi) * .5f : clampf(H, lo, hi); } };
} // namespace aether::land
