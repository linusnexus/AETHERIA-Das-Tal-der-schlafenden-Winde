// Gebackene Welt: Das Werkzeug aether_bake rechnet die Welt einmal aus und schreibt sie in Dateien, das Spiel liest nur noch.
//   spiel.bin   alles, was die Regeln brauchen (Kollision, Gelaende, Orte, Lichter, Wege, Haeuser ...). World::open stellt daraus dieselbe Welt her wie World::build, nur ohne die festen Netze.
//   *.aew       Bilddateien: feste Netze je Welt, Quadrat und Feinheit, Gestalten (Baeume, Buesche, Felsen, Gras) und ihre Standorte. Gelesen von Web/bild/welt.js
//   welt.json   Verzeichnis der Bilddateien. Dateinamen tragen ihre Pruefsumme, duerfen also fuer immer im Zwischenspeicher bleiben
// Alles little endian. Ort in Metern im Kernsystem (+X vorn, +Y rechts, +Z oben), Farben als Wurzel mal .8 (Shader: (c / .8)^2), Alpha gerade.
#pragma once
#include "Aether/World.h"
#include <functional>

namespace aether {

// ---------------------------------------------------------------- Behaelter
// Kopf, danach count Abschnitte zu 32 Byte, danach die Inhalte, jeder auf 4 Byte aufgefuellt.
enum class BakeKind : uint32_t { Rules = 1, Tiles, Shapes, Spots };
struct BakeHead { char magic[4] = {'A', 'E', 'W', '1'}; uint32_t kind = 0, bytes = 0 /* ganze Datei */, check = 0 /* bakeCheck ueber alles nach dem Kopf */, count = 0, pad[3] = {0, 0, 0}; };
struct BakePart { char name[4] = {' ', ' ', ' ', ' '}; uint32_t a = 0, b = 0 /* Bedeutung je Abschnitt */, code = 0, n = 0, stride = 0 /* entpackt: n Saetze zu stride Byte */, at = 0, bytes = 0 /* gepackt */; };
// Verlustfreie Umordnung, damit Brotli viel findet. StepN: Saetze aus Zahlen zu N Bit, jede als Unterschied zur gleichen Stelle im Satz davor (mod 2^N), Vorzeichen im niedrigsten Bit (z = d << 1 ^ d >> N-1),
// danach byteweise zerlegt: erst alle niedrigen Byte der ersten Stelle, dann ihre hoeheren, dann die naechste Stelle.
// Index, Index32: Ecken zu 16 oder 32 Bit als "Zahl der bisher benutzten - Ecke" (0 = neue Ecke), dann ebenso zerlegt, aber ohne Unterschied. Lauter Einsen: ein neuer Bereich beginnt, wieder mit Ecke 0.
enum class BakeCode : uint32_t { Raw = 0, Step8, Step16, Step32, Index, Index32 };
AETHERIACORE_API uint32_t bakeCheck(const uint8_t* d, size_t n); // vier verschraenkte FNV-1a ueber Woerter zu 32 Bit

struct BakeData { BakePart head; std::vector<uint8_t> v; template <class T> const T* as() const { return reinterpret_cast<const T*>(v.data()); } }; // entpackter Abschnitt
struct AETHERIACORE_API BakeWriter {
	std::vector<BakePart> parts; std::vector<std::vector<uint8_t>> body;
	void add(const char* name, const void* d, size_t n, size_t stride, BakeCode code = BakeCode::Raw, uint32_t a = 0, uint32_t b = 0, const std::vector<uint32_t>& starts = {} /* Index: Anfaenge der Bereiche, aufsteigend */);
	std::vector<uint8_t> file(BakeKind kind) const;
};
AETHERIACORE_API bool bakeRead(const uint8_t* d, size_t n, BakeKind kind, std::vector<BakeData>& out); // false: abgeschnitten, falsche Fassung oder Pruefsumme

// ---------------------------------------------------------------- Regeldatei
constexpr uint32_t kRulesVersion = 1;
AETHERIACORE_API std::vector<uint8_t> bakeRules(const World& w); // aus einer frisch gebauten Welt, bevor Game::begin etwas anhaengt; lesen mit World::open

// ---------------------------------------------------------------- Bilddateien: feste Netze
// Eine Datei traegt die Netze eines Quadrats in einer Feinheit. Abschnitte: BER (BakeRange), ORT (3 x u16), UV (2 x u16), NORM (4 x i8), FARB (4 x u8), IND (u16, je Bereich ab 0).
// Beim Hochladen bekommt jede Ecke ihre Bereichsnummer als viertes u16 zum Ort: 20 Byte je Ecke.
constexpr float kBakeTile = 64.f, kBakeStep = 1.f / 1024.f; // Quadrat des alten Landes; Raster der Ecken, gemeinsam fuer alle Bereiche, darum keine Ritzen
enum BakeFlag : uint8_t { kRangeInside = 1 /* nur von innen oder durch Tueren zu sehen */, kRangeClear = 2 /* durchsichtig */, kRangeBoth = 4 /* beidseitig */, kRangeFixed = 8 /* gehoert in jeder Entfernung dazu, kennt nur eine Feinheit */ };
enum class BakeShow : uint8_t { Always, Heaven /* geoVisible himmel* */, Flow /* himmel.strom */, Ceiling /* himmel.decke */, Abyss /* tiefe* */, Kites /* kinderdrachen */, Outer /* Land um das Tal */ }; // wann ein Bereich ueberhaupt gezeigt wird
struct BakeRange {
	float o[3], step;          // Ort = o + q * step, step Zweierpotenz, meist kBakeStep
	float uv[2], uvStep, far;  // uv = uv + k * uvStep, ganze Zahlen bleiben genau (Feldkodierung); far: ab dieser Entfernung weglassen, 0 nie
	float c[3], r;             // Kugel
	int8_t cone[4];            // mittlere Normale und kleinster Kosinus dagegen, je mal 127; w <= 0: Kegel nutzlos
	uint8_t mat, flags, show, pad0; uint16_t room /* Nummer des Hauses in welt.json "haeuser", 0 keines */, pad1;
	uint32_t vn, in;           // Ecken und Indizes; Anfang ist die Summe davor
	uint32_t tag;              // frei fuer den Schreiber; Regeldatei: Nummer des beweglichen Teils << 8 | Stoff
};
static_assert(sizeof(BakeHead) == 32 && sizeof(BakePart) == 32 && sizeof(BakeRange) == 72);

// Stoffnummer wie Mat, dazu fallendes Wasser
constexpr uint8_t kMatFall = 100;

// ---------------------------------------------------------------- Bilddateien: Standorte der Pflanzen und Felsen
// Abschnitt FLEC: BakePatch, danach je Fleck ein Abschnitt SPOT oder TREE (a = Nummer des Flecks) mit den Standorten.
// Ein Fleck ist eine Sorte in einem Quadrat von 32 m. Seine Standorte liegen nach Vierteln (16 m) hintereinander, jedes Viertel in sich gleichmaessig gemischt: ein Anfangsstueck ist dieselbe Wiese, nur duenner.
constexpr float kPatchSize = 32.f;
struct BakePatch {
	float o[3], step;          // Ort = o + p * step
	float c[3], r;             // Kugel ueber alle Gestalten darin
	uint32_t n[4];             // Standorte je Viertel: (x- y-), (x+ y-), (x- y+), (x+ y+)
	uint16_t sort;             // Nummer in welt.json "sorten"
	uint16_t size;             // Kante des Quadrats in m
	int16_t ix, iy;            // Ecke = ix * size, iy * size
	uint32_t pad[2];
};
struct BakeSpot { uint16_t p[3], s; int8_t q[4]; uint8_t c[3], r; };   // 16 Byte: Groesse s / 8192, Drehung q / 127 (x, y, z, w), Toenung wie Farben, r Zufall 0..255 fuer den Wind
struct BakeTree { uint16_t p[3], s; int16_t q[4]; uint8_t c[3], r; };  // 20 Byte: dasselbe mit Drehung q / 32767, fuer Hohes
static_assert(sizeof(BakePatch) == 64 && sizeof(BakeSpot) == 16 && sizeof(BakeTree) == 20);

// welt.json (kurze Zeilen, feste Reihenfolge):
//   fassung, stand (Pruefsumme ueber alle Dateien), spiel: {datei, bytes}
//   kacheln:  [{w: 0 Tal 1 Himmel 2 Tiefe 3 Aussenland, m: Kante in m, x, y: Nummer (Ecke = x * m), f: Feinheit 0 fein, datei, o: [Mitte], r: Halbmesser, e: Ecken, d: Dreiecke, bis: gilt bis zu dieser Entfernung}]
//   sorten:   [{id, art: 'baum' | 'busch' | 'fels' | 'gras' | 'zeichen', r, h, weit: Sichtweite, wiegt: im Wind, nacht: [Licht, Staerke]}]  Nummer = Platz in der Liste
//   gestalten: Datei mit allen Netzen der Sorten;  flecken: [{w, datei, x, y, m: Quadrat der Datei, o, r, n: Standorte, art: 'gras' oder 'gross'}]
//   haeuser:  [{id, lo, hi}] Nummer 1 steht vorn: Innenraeume fuer Lampen und Bereiche

// Gestalten (eine Datei): Netze wie oben, dazu Abschnitt GEST. Ort der Ecken: Ursprung am Boden, +Z hoch.
struct BakeShape { uint32_t sort, lod, first, count /* Bereiche in BER */; float r, z0, z1 /* Halbmesser und Hoehe bei Groesse 1 */, upTo /* Feinheit gilt bis zu dieser Entfernung */; };
static_assert(sizeof(BakeShape) == 32);

// ---------------------------------------------------------------- Backen
struct BakeFile { std::string name; std::vector<uint8_t> data; };
struct BakeJob {
	bool ao = true;            // Umgebungsverdeckung rechnen (sonst steht sie schon in der Welt oder fehlt)
	bool land = true;          // Land um das Tal mitnehmen
	int step = 0;              // 0 alles; > 0: nur jede step-te Kachel (Tests)
};
AETHERIACORE_API std::vector<BakeFile> bakePictures(World& w, const BakeJob& job = {}, const std::function<void(const char*, float)>& tell = {}); // rechnet auf allen Kernen; welt.json steht zuletzt. Mit job.ao wird die Verdeckung in w eingetragen
AETHERIACORE_API void bakeShade(World& w); // Umgebungsverdeckung je Ecke in Alpha, wie World::build(true)

} // namespace aether
