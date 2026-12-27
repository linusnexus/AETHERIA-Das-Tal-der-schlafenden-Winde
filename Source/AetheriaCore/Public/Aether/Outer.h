// Das Land um das Tal zum Anfassen: Boden, Wasser, feste Koerper. Gefragt wird es nur ausserhalb des Quadrats +-320 m, innen gelten Terrain und das Gitter in Collision.
// Beim Aufbau der Welt einmal gefuellt, danach unveraenderlich und von allen Kopien der Welt geteilt. Was spaeter noch gerechnet wird, ist nur Zwischenspeicher:
// keine Antwort haengt davon ab, ob eine Kachel schon bereit war. Darum duerfen Gastgeber, Gast und Test zu verschiedenen Zeiten fragen und bekommen dasselbe.
#pragma once
#include "Aether/Collision.h"
#include "Aether/Outland.h"
#include <atomic>
#include <memory>

namespace aether {
constexpr float kOuterIn = 320.f; // Rand des alten Quadrats, gleich Terrain::kHalf
inline bool outerAt(float x, float y) { return x < -kOuterIn || x > kOuterIn || y < -kOuterIn || y > kOuterIn; }

// ------------------------------------------------------------------ Boden und Wasser: dieselben Funktionen wie in Outland.h, nur schnell (jede Hoehe wird hoechstens einmal gerechnet)
AETHERIACORE_API float landGround(float x, float y);                     // = landHeight
AETHERIACORE_API V3 landNormal(float x, float y);                        // weich wie Terrain::normal
AETHERIACORE_API V3 landFace(float x, float y);                          // Normale des Dreiecks, auf dem man steht
struct LandWater { float z = -1e9f; V3 flow; const char* id = ""; };    // Spiegel, Stroemung in m/s, "meer", "see" oder Kennung des Flusses
AETHERIACORE_API LandWater landWater(float x, float y);
AETHERIACORE_API void landFeed(int ix, int iy, const float* h);          // 65 x 65 Hoehen einer Landkachel aus einer Datei (Reihenfolge wie landGrid): danach gelten sie statt der eigenen Rechnung

// ------------------------------------------------------------------ Rand des Landes
struct RimHit { float over = 0; V3 in; float top = -1e9f; };            // over > 0: so viele Meter ueber den Rand hinaus, in: waagrecht zurueck, top: Boden, auf den die Boee zuruecktraegt
AETHERIACORE_API RimHit landRim(V3 p);
AETHERIACORE_API bool inLand(float x, float y, float margin = 0);         // im Tal oder im Land darum, mindestens margin Meter vom Rand weg
constexpr float kLandSky = 204.f, kLandSkyTop = 214.f;                  // zwischen diesen Hoehen verliert der Aufwind ueber dem Land seine Kraft: kein Gipfel und kein Gleiter kommt in die Wolkendecke

// ------------------------------------------------------------------ Feste Koerper
struct Pole { V3 p; float r = .3f, h = 3.f; uint8_t mat = uint8_t(Mat::Bark), flags = 0; }; // stehender runder Koerper (Stamm, Pfahl, Saeule): p = Mitte am Fuss. Oben flach, man kann darauf stehen und daran klettern

struct AETHERIACORE_API Outer {
	static constexpr float kTile = 80.f, kCell = 2.f; static constexpr int kTiles = 32, kCells = 40; // 32 x 32 Kacheln, Ecke bei -1280
	static int tileAt(float x, float y); // -1: ausserhalb
	Outer(); ~Outer(); Outer(const Outer&) = delete; Outer& operator=(const Outer&) = delete;

	// Fuellen, nur waehrend World::build (World::outer()). Orte in Weltkoordinaten. tile ist die Kachel, in der die Koerper hauptsaechlich stehen (-1: egal); was darueber hinausragt, landet von selbst auch bei den Nachbarn.
	void add(int tile, const std::vector<Tri>& t);
	void add(int tile, const std::vector<Pole>& p);
	int shape(std::vector<Tri> t);                       // Form fuer mehrere Stellen (Haus, Felsen): liegt nur einmal im Speicher
	void place(int shape, const Xf& x, float scale = 1);
	using Fill = void (*)(int ix, int iy, std::vector<Tri>& t, std::vector<Pole>& p); // Nachschub je Landkachel (160 m, ix und iy wie in Outland.h): reine Funktion, wird je Kachel hoechstens einmal gerufen, erst wenn jemand in die Naehe kommt
	void source(Fill f);

	// Fragen. Der Boden gehoert dazu.
	void ray(V3 o, V3 d /* Laenge 1 */, RayHit& r /* r.t ist die Reichweite und wird kuerzer */, bool camera, bool fest = false /* ohne Nachschub: nur was beim Aufbau gefuellt wurde, die Pflanzen bleiben aus */) const;
	void festWeg() const;                                // die Gitter fuer fest wieder freigeben; niemand darf gerade fragen
	void capsule(V3 a, V3 b, float r, std::vector<Contact>& out) const;
	bool clear(V3 lo, V3 hi) const;                      // true: in diesem Quader steht sicher kein fester Koerper (der Boden zaehlt nicht)
	void posts(V3 lo, V3 hi, std::vector<Pole>& out) const; // Staemme und Pfaehle im Umkreis

	// Vorarbeit in kleinen Schritten: macht bereit, was um at und in Laufrichtung v liegt. work ist eine Arbeitsmenge, keine Zeit (der Kern kennt keine Uhr): 1 = eine Hoehe des Bodens. Zurueck: verbrauchte Arbeit, 0 = alles bereit
	int ready(const V3* at, const V3* v, int n, int work) const;

	size_t bodies() const;                               // Dreiecke und Pfosten, die schon bekannt sind (ohne Nachschub)
	void write(std::vector<uint8_t>& o) const;           // fuer die Regeldatei; der Nachschub wird dabei geholt
	bool read(const uint8_t*& p, const uint8_t* end);    // false: beschaedigt, dann ist der Inhalt leer

private:
	struct Ref { int shape; Xf x; float scale; V3 lo, hi; };
	struct Grid; struct Tile { std::vector<Tri> tris; std::vector<Pole> posts; std::vector<uint32_t> refs; std::atomic<Grid*> grid{nullptr}, fest{nullptr}; bool any = false; uint32_t tris0 = 0, posts0 = 0; /* so viel stand schon vor dem Nachschub da */ };
	std::unique_ptr<Tile[]> tile; std::vector<std::vector<Tri>> shapes; std::vector<Ref> refs; std::vector<Fill> fills; std::unique_ptr<std::atomic<uint8_t>[]> filled; mutable std::unique_ptr<struct OuterLock> lock;
	const Grid* grid(int t) const; const Grid* gridFest(int t) const; void fill(int land) const; static void build(const Outer& o, int t, Grid& g, bool fest = false);
};
} // namespace aether
