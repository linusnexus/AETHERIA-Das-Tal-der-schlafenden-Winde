// Bildvertrag: alles, was der Zeichner fuer ein Bild braucht, als Kopf aus Zahlen und Tabelle flacher Listen.
// Der Browser liest beides unveraendert aus dem Speicher, das Studio schreibt es mit writeFrame in eine Datei. frameLayout beschreibt den Aufbau, niemand zaehlt Bytes von Hand.
#pragma once
#include "Aether/LightRig.h"
#include "Aether/Occlude.h"
#include "Aether/Show.h"

namespace aether {

// Kopf: Name und Zahl der Werte, alles float. Nur hinten ergaenzen.
#define AETHER_FRAME_HEAD(X) \
	X(clock, 1)    /* Uhr der Buehne, laeuft bei 4096 um: t0 der Teilchen und Formen */ \
	X(dt, 1) X(time, 1) /* Spielzeit in s, Umlauf 3600: Wind, Wasser, Flackern */ X(hour, 1) \
	X(eye, 3) X(turn, 4) /* +X nach vorn, +Z oben */ X(fov, 1) /* waagrecht, Grad */ X(size, 2) X(cut, 1) /* 1: Kamera ist gesprungen, nichts aus dem vorigen Bild uebernehmen */ \
	X(sun, 3) /* Hauptlicht ueber dem Horizont: Sonne, nachts (vor 5.4, nach 20.2 Uhr) der Mond */ X(sunC, 3) X(fog, 3) X(fogK, 1) X(night, 1) X(over, 1) X(heaven, 1) X(abyss, 1) X(veil, 1) X(wind, 1) X(dusk, 1) \
	X(rain, 1) X(wet, 1) X(exposure, 1) X(under, 1) /* Auge unter Wasser */ X(daylight, 1) X(shelter, 1) \
	X(body, 3) X(sight, 4) /* Sichtschneise im Laub: Ort und Halbmesser */ X(push, 4) /* Druckwelle: Mitte und Alter */ \
	X(toneSun, 3) X(toneZenith, 3) X(toneHorizon, 3) X(toneGround, 3) X(haze, 1) X(dark, 1) X(sat, 1) X(contrast, 1) X(toneWind, 1) X(mist, 1) X(mistTop, 1) X(stars, 1) X(mistC, 3) X(grade, 4) \
	X(trauma, 1) X(punch, 1) X(stop, 1) X(slow, 1) X(flash, 1) X(flashC, 4) X(kick, 3) \
	X(fade, 1) /* 1 schwarz */ X(reduced, 1) X(title, 1) \
	X(open, 1) /* Aufklaren 0..3, Game::skyOpen */ \
	X(snow, 1) X(ash, 1) X(sand, 1) X(pollen, 1) /* Teilchen in der Luft 0..1, siehe Web/bild/wetter.js */ \
	X(tear, 1) /* Loch in der Sonne 0..1 */ X(seam, 1) /* 1: mit rotem Faden vernaeht, 2: Knopf. Beides aus sagaSky */ \
	X(focus, 2) /* Film: Abstand der Schaerfe in m, Staerke der Unschaerfe 0..1 */ X(line, 1) /* Fakt mond.linie: Kreidelinie am Himmel des Mondgartens */ \
	X(lights, 4) /* Hochlaub: Mitte, bis zu dieser Hoehe brennen die Lichter, Rest darueber (1: wie immer). Siehe Lichterzug.h */
struct FrameHead {
#define X(n, c) float n[c] = {};
	AETHER_FRAME_HEAD(X)
#undef X
};

enum class FrameList : uint8_t { Geo, FluxV, FluxI, Flux, Body, Prop, Bone, Ghost, Spark, Born, Live, Strip, StripV, Sign, Lamp, Push, Mark, MarkV, Light, LampRow, RoomRow, Cell, CellItem, Ambient, Count }; // ab Light: LightRig, gelesen von Web/bild/lampen.js
struct GeoDraw { uint32_t slot = 0, key = 0; float fade = 1, scale = 1; V3 p; float pad = 0; Quat q; };               // bleibendes Netz an einer Stelle
struct FluxV { V3 p; float u = 0, v = 0; int8_t n[4] = {0, 0, 0, 0}; uint8_t c[4] = {0, 0, 0, 0}; };                   // Farbe als Wurzel mal .8 wie bisher, Alpha gerade
struct FluxDraw { uint32_t mat = 0, first = 0, count = 0, key = 0; V3 mid; float radius = 1; };                        // Bereich in FluxI; key gruppiert, was zusammengehoert
struct MarkDraw { uint32_t first = 0, count = 0; float w = .03f; uint32_t c = ~0u; };                                  // Hilfslinie im Baumodus
static_assert(sizeof(GeoDraw) == 48 && sizeof(FluxV) == 28 && sizeof(FluxDraw) == 32 && sizeof(GlowLight) == 48);

// Netze zum Hochladen
struct FlatV { V3 p; int8_t n[4] = {0, 0, 0, 0}; float u = 0, v = 0; uint8_t c[4] = {0, 0, 0, 0}, b[4] = {0, 0, 0, 0}, w[4] = {255, 0, 0, 0}; }; // 36 Byte, Gewichte zusammen 255
struct FlatPart { uint32_t mat = 0, first = 0, count = 0, look = 0; };
struct FlatMesh { std::vector<FlatV> v; std::vector<uint32_t> i; std::vector<FlatPart> part; float upTo = 1e9f; };
struct FluxMesh { std::vector<FluxV> v; std::vector<uint32_t> i; std::vector<FlatPart> part; };
AETHERIACORE_API void flat(const SkinMesh& m, size_t lod, FlatMesh& out); AETHERIACORE_API void flat(const PropMesh& m, size_t lod, FlatMesh& out);
AETHERIACORE_API void flat(const Geo& g, FluxMesh& out);
AETHERIACORE_API FluxV fluxV(const Vertex& q);

struct AETHERIACORE_API Frame {
	FrameHead head; struct Ref { const void* p = nullptr; uint32_t n = 0, stride = 0; }; Ref list[size_t(FrameList::Count)];
	struct GeoSlot { std::string id; const Geo* g = nullptr; uint32_t rev = 0; }; std::vector<GeoSlot> geos; // Anbauten, feste Koerper, bewegliche Teile, Einzelteile: hochladen, wenn rev steigt; g == nullptr: weg
	void build(const Game& g, Show& s, int local, const Options& o, float dt, float w, float h, bool title = false, float fade = 0); // nach Show::tick
	LightRig rig;                                                                                                       // Lampenraster, Raeume, Streulicht
	int seen(const Game& g, const Show& s, const float* boxes /* je lo, hi */, int n, uint8_t* out); // Verdeckung fuer das letzte Bild: 0 ausser Sicht oder sicher verdeckt. Gerechnet erst, wenn jemand fragt
	void reset() { rig.reset(); veil = Occlude{}; geos.clear(); solids = Geo{}; solidK = 0; seenRev = ~0u; first = true; }                              // anderer Spielstand
private:
	Occlude veil; ClusterView view; bool veiled = false; Geo solids; uint32_t solidK = 0, seenRev = ~0u; size_t seenDyn = 0; bool first = true; int lastShot = -1; /* Schnitt im Film */ V3 lastEye; std::vector<uint64_t> print;
	std::vector<GeoDraw> gd; std::vector<FluxV> fv; std::vector<uint32_t> fi; std::vector<FluxDraw> fd; std::vector<GlowLight> lamps; std::vector<MarkDraw> md; std::vector<V3> mv; std::vector<PushWave> push;
	size_t slot(const std::string& id); void room(); void flux(const Geo& g, V3 off, uint32_t key); void figure(const Figure& f, uint32_t key, float far);
	struct Still { uint32_t key = 0, tick = 0; V3 at; std::vector<FluxV> v; std::vector<uint32_t> i; std::vector<FluxDraw> d; }; std::vector<Still> stills; Geo work; uint32_t tick = 0; size_t vn = 0, in = 0; /* belegt in fv und fi: die Speicher wachsen nur, damit nicht jedes Bild ein Megabyte genullt wird */ // Figuren in der Ferne behalten ihre Haltung ein Bild laenger
};
AETHERIACORE_API const std::string& frameLayout();   // JSON: Felder von Kopf, Listen und Netzen mit Stelle, Art, Zahl; dazu Stoffe, Effektsaetze, Aufzaehlungen
AETHERIACORE_API void writeFrame(const Frame& f, const Stage& s, const std::string& info, std::vector<uint8_t>& out, bool meshes = true); // Datei des Studios, Aufbau in Docs/Web-Aufbau.md
} // namespace aether
