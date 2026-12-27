// Buehne: alles, was neue Systeme je Bild zeigen, als flache Listen. Der Browser reicht sie unveraendert an die Grafikkarte.
// Regeln stehen woanders; hier entsteht nur, was man sieht und hoert. Unreal kennt die Buehne nicht.
#pragma once
#include "Aether/Skin.h"
#include "Aether/World.h"
#include <functional>

namespace aether {
struct Game; struct GameEvent; struct Show; struct Options;

// ------------------------------------------------------------------ Teilchen: einmal geboren, danach rechnet die Grafikkarte
// Bilder der Teilchen im gemeinsamen Satz (pack 0). Eigene Saetze zaehlen ihre Bilder selbst ab 0.
enum class Mote : uint8_t { Soft, Smoke, Flame, Dust, Ember, Streak, Star, Leaf, Petal, Feather, Snow, Ash, Drop, Shard, Thread, Rune, Bubble, Straw, Moth, Pollen, Sand, Ink, Spray, Mist, Count };
enum SparkFlag : uint8_t { kPull = 1 /* v ist ein Zielpunkt, das Teilchen zieht dorthin */, kLit = 2 /* von Sonne und Lichtern beleuchtet */, kNoFog = 4, kFlat = 8 /* liegt am Boden statt zur Kamera zu schauen */ };
struct Spark { // 96 Byte. Ort nach t Sekunden: p + v (1 - e^(-drag t)) / drag - grav t t / 2, dazu Wind, Wirbel und Kreisen
	V3 p; float t0 = 0; V3 v; float life = 1; uint32_t c0 = ~0u, c1 = ~0u /* Farbe am Anfang und Ende, siehe rgba */; float glow = 0 /* 0 deckt wie Rauch, 1 leuchtet, 4 blendet */, size = .1f; float grow = 1 /* Groesse am Ende als Faktor */, drag = 0, grav = 0, spin = 0; uint32_t kind = 0 /* Bild | Satz << 8 | Saat << 16 | Merkmale << 24 */; float stretch = 0 /* Laenge je Meter/s */, wind = 0, curl = 0 /* Wirbel in Metern */; float orbit = 0 /* Umdrehung um die Senkrechte, rad/s */, floor = -1e9f /* faellt nicht tiefer */, pad[2] = {0, 0};
};
static_assert(sizeof(Spark) == 96);

// ------------------------------------------------------------------ Formen: Ringe, Strahlen, Sicheln, Risse
enum class Form : uint8_t { Card /* zur Kamera */, Plane /* Ebene mit Normale d */, Beam /* von p nach d, dreht sich zur Kamera */, Tube /* offener Zylinder von p nach d */, Dome /* Halbkugel ueber der Ebene d */, Ball, Cone /* Spitze p, oeffnet sich nach d */, Ring /* flacher Ring, w Breite */, Wall /* stehender Ring, w Hoehe */, Arc /* Sichel in der Ebene d, Mitte u, arg[0] halber Winkel */, Decal /* auf den Boden gelegt */, Shard /* beleuchteter Splitter */, Slab /* beleuchtete Scholle */, Count };
// Zeichnungen im gemeinsamen Satz (pack 0): Web/bild/fx/allgemein.glsl. Jeder Hueter und jede Waffe hat einen eigenen Satz und zaehlt ab 0.
enum class Paint : uint8_t { Glow, Flare, Star, RingSoft, RingInk, RingTear, Slash, SlashInk, SlashWide, Needle, Shockwave, Crack, Scorch, FrostPatch, Puddle, Vines, Bolt, BeamHot, BeamWeave, Flame, SmokeColumn, DustWall, WindLines, Runes, WebPattern, Shield, Portal, Petals, Splash, Rays, Warp /* verzerrt nur */, Wave /* stehende Wasserwand, auch Sand und Glut */, Rift /* Spalt in der Luft */, Claw /* drei Krallen */, Veil /* Vorhang aus Lichtfaeden */, Count };
enum ShapeFlag : uint32_t { kWarpPass = 1 /* schreibt Verzerrung statt Farbe */, kOnTop = 2 /* scheint durch Kanten, fuer Kerne */, kLitShape = 4, kNoSoft = 8, kStay = 16 /* Boden: bleibt nach dem Ende als kalte Spur kurz stehen */, kInside = 32 /* Wand: nur von innen zu sehen */ };
struct Shape { // 112 Byte. Groesse laeuft in life Sekunden von s0 nach s1 (Kurve ease: 0 gerade, 1 schnell hinaus und langsam aus)
	V3 p; float t0 = 0; V3 d{0, 0, 1}; float life = .4f; V3 u{1, 0, 0}; float spin = 0; float s0 = 1, s1 = 1, w = .2f, soft = .3f; uint32_t c0 = ~0u, c1 = ~0u; float glow = 1; uint32_t kind = 0 /* Form | Zeichnung << 8 | Satz << 16 | Saat << 24 */; uint32_t flags = 0; float ease = 1, arg[4] = {0, 0, 0, 0}, pad[2] = {0, 0};
};
static_assert(sizeof(Shape) == 112);
struct StripV { V3 a; float u = 0; V3 b; uint32_t c = ~0u; }; // Querschnitt eines Bandes von a nach b, u laeuft in Metern oder 0..1
struct StripDraw { uint32_t first = 0, count = 0, kind = 0 /* 0 | Zeichnung << 8 | Satz << 16 | Saat << 24 */, flags = 0; float glow = 1, t = 0, arg[2] = {0, 0}; }; // Klingenspur, Schweif, Peitsche: je Bild neu
struct GhostDraw { uint32_t body = 0 /* Nummer in bodies */; float life = .3f, glow = 1; uint32_t c = ~0u, look = 0; };

// ------------------------------------------------------------------ Bodenzeichen: ueber allen Effekten, bei allen Gegnern dieselbe Bedeutung
enum class SignForm : uint8_t { Disc /* hinaus */, Ring /* springen */, Sector /* dahinter */, Strip /* seitwaerts */, Safe /* hinein */, Wave /* laufender Ring */, Count };
struct SignDraw { V3 p; float yaw = 0; float r0 = 0, r1 = 1, half = .5f /* halber Winkel oder halbe Breite */, len = 1; float fill = 0 /* 0..1 bis zum Treffer */, fade = 1; uint32_t c = ~0u; uint8_t form = 0, heavy = 0, muster = 0 /* Zeichnung in der Flaeche, 0 keine, siehe Web/bild/zeichen.js */, pad = 0; };
static_assert(sizeof(SignDraw) == 48);

// ------------------------------------------------------------------ Licht, Luft, Stoss
struct GlowLight { V3 p; float radius = 6; V3 c{1, 1, 1}; float power = 1; float prio = 1, pad[3] = {0, 0, 0}; }; // 48 Byte, nur dieses Bild
struct PushWave { V3 p; float t0 = 0; float reach = 8, power = 1, pad[2] = {0, 0}; };                           // Druck im Gras, Laub und Stoff
struct SkyTone { // Faktoren auf den gewohnten Himmel. Alles 1 und 0: wie bisher
	Col sun, zenith, horizon, ground; float haze = 1 /* Dunst */, dark = 0 /* 0..1 Finsternis */, sat = 1, contrast = 1, wind = 1, mist = 0 /* Bodennebel 0..1 */, mistTop = 8, stars = 1; Col mistC; Col grade{1, 1, 1, 0}; /* Farbstich, a Staerke */
};
struct Kick { float trauma = 0, fov = 0, stop = 0 /* Sekunden Innehalten im Bild, nie im Spiel */, slow = 0, flash = 0; V3 dir; Col flashC{1, 1, 1, 1}; };

inline uint32_t rgba(Col c) { auto q = [](float v) { return uint32_t(sat(std::sqrt(std::max(0.f, v))) * 255.f + .5f); }; return q(c.r) | q(c.g) << 8 | q(c.b) << 16 | uint32_t(sat(c.a) * 255.f + .5f) << 24; } // Farbe als Wurzel, Alpha gerade

struct FxKit;
struct AETHERIACORE_API Stage {
	double clock = 0; float now() const { return float(std::fmod(clock, 4096.0)); } // Uhr der Effekte, laeuft bei 4096 um
	std::vector<BodyDraw> bodies; std::vector<PropDraw> props; std::vector<BoneM> bones; std::vector<GhostDraw> ghosts;
	std::vector<Spark> sparks; std::vector<Shape> born /* einmal gemeldet, lebt life Sekunden */, live /* nur dieses Bild, t0 = Alter */; std::vector<StripDraw> strips; std::vector<StripV> stripV;
	std::vector<SignDraw> signs; std::vector<GlowLight> lights; std::vector<PushWave> pushes; SkyTone air; Kick kick;
	struct SkinSlot { std::shared_ptr<const SkinMesh> m; uint32_t rev = 0; double used = 0; }; std::vector<SkinSlot> skins; // Nummer = Platz; rev steigt, wenn der Platz neu belegt wurde
	struct PropSlot { std::shared_ptr<const PropMesh> m; uint32_t rev = 0; double used = 0; }; std::vector<PropSlot> propMeshes;
	struct Later { float t; std::function<void(FxKit&)> run; }; std::vector<Later> later; /* gestaffelte Effekte */ Rng rng{77};

	int skin(const std::shared_ptr<const SkinMesh>& m); int prop(const std::shared_ptr<const PropMesh>& m); // Platz des Netzes, traegt es noetigenfalls ein
	void body(const std::shared_ptr<const SkinMesh>& m, const std::vector<Xf>& pose, const BodyFx& f, uint32_t key, const std::vector<V3>* scale = nullptr); // pose: Lage jedes Knochens in der Welt
	void call(const BodyCall& c); // body mit allem, was darin steht
	void put(const std::shared_ptr<const PropMesh>& m, const Xf& x, const BodyFx& f = {}, uint32_t key = 0, V3 scale = {1, 1, 1});
	void strip(const std::vector<StripV>& v, int look, int pack, float glow, uint32_t flags = 0, float seed = 0);
	void begin(float dt);      // leert, was nur ein Bild gilt
	void reset();              // anderer Spielstand
	size_t bytes() const;      // was in diesem Bild hinuebergeht
};

// Effektsaetze: Nummer <-> Datei Web/bild/fx/<name>.glsl. 0 ist "allgemein". Reihenfolge nur hinten ergaenzen.
AETHERIACORE_API const std::vector<std::string>& fxPacks(); AETHERIACORE_API int fxPack(const std::string& name);

// ------------------------------------------------------------------ Mitspieler auf der Buehne
struct StageCtx { const Game& g; Show& s; Stage& st; FxKit& fx; const Options& o; int local; float dt /* Anzeigezeit, steht bei einer Trefferpause fast still */, real; V3 eye; };
struct StageActor { // ein sichtbares System: Hueter, Waffen, Beute, Gebiete ... Zustand der Anzeige gehoert hierher
	virtual ~StageActor() = default; virtual void tick(StageCtx& c) = 0; virtual void event(StageCtx&, const GameEvent&) {} virtual void reset() {}
};
std::vector<std::unique_ptr<StageActor>> stageActors(); // Private/StageList.cpp, eine Zeile je System
} // namespace aether
