// Kleidung und Ruestung: Stoffe, Schnitt am Koerper, Garderobe, dazu Ketten fuer Roecke, Umhaenge und Baender.
// Alles entsteht in der Ruhelage eines BodyFit und folgt denselben Knochen wie die Haut, passt also jeder Koerperform.
// Lage ueber Lage: jede Bahn legt sich ueber das, was schon da ist. Was ganz verdeckt liegt, faellt am Schluss weg.
#pragma once
#include "Aether/Body.h"
#include "Aether/Mesh.h"
#include <functional>
#include <memory>

namespace aether {

// ------------------------------------------------------------------ Stoff
// Oberflaeche in Web/bild/haut/kleid.glsl. Gewebe, Muster und Garn stecken in der uv jeder Ecke (wearUv), darum genuegt je Figur ein Bereich fuer alles Tuch.
enum class Fabric : uint8_t { Linen, Twill, Wool, Knit, Felt, Silk, Quilt /* gesteppt */, Leather, Suede, Fur, Straw, Mail /* Ringgeflecht */, Count };
enum class Motif : uint8_t { None, Waves /* Windwellen */, Swallows /* Schwalben */, Peaks /* Bergrauten */, Bells /* Glocken: die vier vom Webstuhl */, Stripes, Check, Herring /* Fischgrat */, Vines /* Dornenwald */, Scales /* Kueste */, Stalks /* Grasmeer */, Shards /* Glasgrat */, Snow /* Frostgipfel */, Embers /* Aschelande */, Hours /* Wueste der Uhren */, Ferns /* Nebelwald */, Count };
enum class Yarn : uint8_t { Linen, Chalk, Ochre, Rust, Moss, Pine, Lake, Indigo, Earth, Coal, Silver, Gold, Teal, Rose, Vermilion /* nur Schnuere und Baender */, Tone /* gleiche Farbe, heller */, Count };
AETHERIACORE_API Col yarnCol(Yarn y);
struct Cloth { // Stoff einer Bahn
	Fabric f = Fabric::Linen; Col c = hex(0xe9dfc6); Motif m = Motif::None; Yarn y = Yarn::Tone; float scale = 1 /* Groesse von Faden und Muster */, thick = .0022f /* m */;
	Mat mat = Mat::Count /* Count: nach Gewebe. Platten: Mat::Iron, Mat::Brass */; Col inner = {0, 0, 0, -1} /* Innenseite; a < 0: wie aussen, dunkler */;
	Mat stuff() const { return mat != Mat::Count ? mat : f == Fabric::Leather || f == Fabric::Suede ? Mat::Leather : f == Fabric::Mail ? Mat::Iron : Mat::Cloth; }
	Cloth in(Col k) const { Cloth q = *this; q.c = k; return q; }
};
// u, v in Metern auf dem Tuch. Im Shader: k = floor(uv / 8 + .5), Rest = Meter; k.x = Gewebe + 12 * (Muster & 3), k.y = Garn + 16 * (Muster >> 2)
AETHERIACORE_API V2 wearUv(const Cloth& c, float u, float v);

// ------------------------------------------------------------------ Karten: Orte auf dem Koerper, fuer jede Form gleich benannt
// u laeuft um den Koerper, v laengs. Rumpf, Rock, Hals, Kopf: u 0 vorn, .25 rechts, .5 hinten, .75 links. Arme und Beine gespiegelt: u 0 vorn, .25 aussen, .5 hinten, .75 innen.
// Trunk v: 0 Schritt, kHipV, kWaistV, kBustV, kPitV Achsel, 1 Halsansatz. Skirt: v 0 Taille .. 1 Boden, um beide Beine. Arm: 0 Armloch, .5 Ellbogen, 1 Handgelenk (bis 1.12). Leg: 0 Schritt, .5 Knie, 1 Knoechel. Neck: 0 Ansatz, 1 Kiefer. Head: 0 Stirnband (vorn Brauen, hinten Nacken), 1 Scheitel
enum class Chart : uint8_t { Trunk, Skirt, ArmL, ArmR, LegL, LegR, Neck, Head, Count };
constexpr float kHipV = .22f, kWaistV = .42f, kBustV = .62f, kPitV = .72f;
constexpr Chart armOf(int side) { return side ? Chart::ArmR : Chart::ArmL; }
constexpr Chart legOf(int side) { return side ? Chart::LegR : Chart::LegL; }
struct Bind { uint8_t b[4] = {0, 0, 0, 0}; float w[4] = {1, 0, 0, 0}; };                              // Knochen des Netzes und Anteile
struct AETHERIACORE_API Pin { V3 p, n{1, 0, 0} /* hinaus */, up{0, 0, 1} /* laengs, zum Kopf oder zur Schulter hin */; Bind k; Xf frame() const; }; // frame: +X hinaus, +Z laengs, +Y quer

// ------------------------------------------------------------------ Bahnen
using WearFn = std::function<float(float u, float v)>;
enum WearEdge : uint8_t { kLow = 1 /* v0 */, kHigh = 2 /* v1 */, kSideA = 4 /* u0 */, kSideB = 8 /* u1 */, kCutA = 16, kCutB = 32, kCutC = 64 /* eigene Schnitte 0, 1, 2 */, kArmhole = 128, kEveryEdge = 255 };
struct WearCut { WearFn keep; /* Abstand zum Rand in m, unter 0 faellt weg */ uint8_t tag = kCutA; };
struct Border { uint8_t tags = kEveryEdge; float roll = .012f /* Umschlag nach innen; unter 0: Rand bleibt roh, weil er verdeckt ist */; float band = 0 /* Breite eines aufgesetzten Bandes */; Cloth c /* Stoff von Band und Kordel */; float cord = 0 /* Halbmesser einer Kordel am Rand */; float inset = 0 /* Band beginnt so weit innen */; Col cordC = {0, 0, 0, -1} /* Farbe der Kordel, a < 0: wie c */; };
struct AETHERIACORE_API Panel { // eine Stoffbahn auf einer Karte
	Chart at = Chart::Trunk; float u0 = 0, u1 = 1 /* u1 - u0 == 1: geschlossen */, v0 = 0, v1 = 1; int nu = 40, nv = 16; std::vector<float> cols, rows; // cols, rows: eigene Teilung statt nu, nv
	float ease = .006f;                                         // Luft ueber der Lage darunter
	WearFn off, fold;                                           // zusaetzliche Weite und Falten, m
	float hull = .5f /* 0 folgt jeder Mulde, 1 spannt darueber */, hang = 0 /* 0 anliegend, 1 faellt gerade von der weitesten Stelle */, blur = .3f;
	float belt = -1 /* v einer Schnuerung */, beltW = .05f /* Reichweite in v */, bag = 0 /* Bausch darueber und darunter, m */;
	std::vector<WearCut> cuts; bool armholes = true /* nur Trunk: Armloecher schneiden */;
	std::vector<Border> border = {Border{}};
	std::function<Col(float u, float v, Col c)> paint;          // Farbe je Stelle
	float shade = .55f;                                         // wie dunkel Faltentaeler werden
	float lining = 0;                                           // 1: ganze Innenseite sichtbar (offene Maentel), dazwischen: Innenseite nur oberhalb dieser Hoehe (weiter Halsausschnitt), 0: nur der Umschlag
	bool covers = true;                                         // was tief darunter liegt, faellt weg
	bool packs = false;                                         // haelt alles darunter zusammen: auch was weiter ist, steckt drin
	int rig = -1;                                               // Kettenkranz (WearKit::ring), nur Skirt
	int rigid = -1;                                             // alles starr an diesem Knochen: Platten
	float lift = 0;                                             // Abstand zur Haut mindestens so viel, auch ohne Lage darunter
	WearFn warp;                                                // verschiebt u je Hoehe: schraege Vorderkanten ohne Schnitt
};
struct Drape { // freie Flaeche ohne Karte: Krempe, Umhang, Lasche, Band
	int nu = 8, nv = 8; bool ring = false; std::vector<float> cols, rows; std::function<Pin(float u, float v)> at; std::function<Col(float u, float v, Col c)> paint; std::vector<Border> border = {Border{}}; float lining = 0, shade = .4f; V2 size{0, 0} /* Meter fuer uv, 0: gemessen */; bool flip = false;
};

// ------------------------------------------------------------------ Schnittteile
struct Sleeve { float v0 = 0, v1 = 1; float ease = .010f, elbow = .013f, cuff = .006f /* Luft oben, am Ellbogen, am Saum */, flare = 0 /* Trompete am Saum */, puff = 0 /* Puffschulter */, bag = 0 /* Bausch vor dem Buendchen */; float folds = 1; int nu = 13, nv = 17; std::vector<Border> border = {Border{}}; std::function<Col(float, float, Col)> paint; bool hang = false /* weiter Saum haengt an einer Kette */; float lining = 0 /* weite Aermel: man sieht hinein */; };
struct Trousers { float top = kWaistV, len = 1 /* Bein-v des Saums */; float ease = .010f, knee = .012f, hem = .010f /* Luft */, bag = 0 /* Pluder: Weite zwischen Huefte und Saum */; float folds = 1, crotch = 0 /* tiefer Schritt, m */; int nu = 20, nv = 19; std::vector<Border> border = {Border{}}; std::function<Col(int side, float u, float v, Col c)> paint; /* v unter 0: Huefte, -1 oben */ };
struct Skirt { float top = kWaistV /* Rumpf-v */, len = .8f /* m */, flare = .10f /* Weite am Saum */, ease = .006f; int pleats = 16; float depth = .014f /* Faltentiefe am Saum */, crisp = .35f /* 0 weich, 1 gebuegelt */; float gap = 0, gapTop = 0 /* offener Spalt vorn, halbe Breite unten und oben, m */; float u0 = 0, u1 = 1; int chains = 12, seg = 4; float stiff = .25f; int rig = -1 /* an einem vorhandenen Kranz */; int nv = 12; WearFn keep /* Saumlinie: m bis zum Rand */; std::vector<Border> border = {Border{}}; std::function<Col(float u, float v, Col c)> paint; float lining = 0; float yoke = 0 /* glatte Passe oben, m */; bool covers = true; };
struct Cape { float top = .97f /* Rumpf-v der Schulterlinie */, len = 1.0f /* m ab Schulter */, wide = .56f /* Anteil des Umfangs */, flare = .16f, depth = .018f; int folds = 9, chains = 7, seg = 5; float stiff = .2f; bool mantle = false /* deckt auch die Schultern vorn */; WearFn keep; std::vector<Border> border = {Border{}}; std::function<Col(float u, float v, Col c)> paint; float lining = 1; };
struct Boot { float shaft = .55f /* 0 Knoechel .. 1 Knie */, ease = .009f, toe = .5f /* 0 spitz .. 1 breit */, heel = .024f, sole = .011f, slouch = 0 /* Falten am Knoechel */, cuff = 0 /* Umschlag, m */, flare = 0 /* Weite am Schaftrand */; Cloth soleC{Fabric::Leather, hex(0x3a2a20)}, cuffC{Fabric::Leather, hex(0x8a6240)}; int nu = 16; bool welt = true, nurSohle = false /* Sandale: kein Oberleder */; std::function<Col(float u, float s, Col c)> paint; /* s: 0 Schaftrand, 1 Zehenspitze */ };
struct Strap { float w = .03f, thick = .004f; float sag = 0; bool stitched = true, closed = false; int seg = 24; };

// ------------------------------------------------------------------ Ketten
struct WearChain { // Kette aus Knochen: first .. first + n - 1. Knochen k laeuft von seinem Ursprung zum naechsten, der letzte nach tip
	uint8_t first = 0, n = 0, root = 0 /* Koerperknochen */, kind = 0 /* 0 Band, 1 Rock, 2 Umhang, 3 Aermel */; int16_t left = -1, right = -1 /* Nachbarn im Kranz. Band: left ist das Band, auf dem dieses liegt */; float stiff = .25f, thick = .012f /* Abstand der Mitte vom Koerper */, wide = 0 /* halber Abstand zum Nachbarn */; V3 tip;
};
struct AETHERIACORE_API WearMesh : SkinMesh { std::vector<WearChain> chain; uint32_t hides = 0 /* zoneBit: Haut darunter weglassen */; float legR[3] = {.09f, .06f, .05f} /* Oberschenkel, Knie, Wade samt Hose: weicht der Stoff aus */; float trunkR = .14f; };
// Aus der Ferne: Ketten starr am Koerper, Schoesse gehen mit den Schenkeln
AETHERIACORE_API void wearRest(const WearMesh& m, const std::vector<Xf>& body, float floor, std::vector<Xf>& out);
// Arme so weit abspreizen, dass die Haende neben Rock und Schoss haengen statt darin. Nach der Haltung und vor bodyPose rufen; body: 53 Lagen in der Welt. arms: 1 links, 2 rechts (Arme, die etwas festhalten, weglassen)
AETHERIACORE_API void wearClear(const WearMesh& m, std::vector<Xf>& body, uint8_t arms = 3);
// Knochen eines WearMesh: zuerst die 53 des Koerpers und die 14 Helfer wie in bodyRig, das Gesicht fehlt, danach die Ketten
constexpr int kWearBones = kBodyBones + kHelpBones, kWearChainBones = kSkinBones - kWearBones;
struct AETHERIACORE_API WearSim { // Ketten einer Figur, Zustand der Anzeige. Gleiche Schritte, gleiche Bewegung
	std::vector<V3> p /* Gelenke in der Welt, je Kette n + 1 */, q; float acc = 0; V3 last; bool on = false; const WearMesh* of = nullptr;
	void reset() { on = false; }
	bool asleep() const { return still >= 24; } // im Stand ohne Wind wird nichts gerechnet, der Stoff haengt starr, bis sich Becken, Brust oder Beine um mehr als ein paar Millimeter bewegen
	int still = 0 /* so viele Bilder ohne Regung */; std::vector<Xf> bed /* Lagen beim Einschlafen */, was /* Lagen im vorigen Bild */; std::vector<V3> vel, goal, lead /* Richtung nach aussen */; std::vector<float> ride /* so weit liegt der Knoten auf einem Schenkel */; V3 going, breeze; float clock = 0;
	// body: Lagen aus bodyPose oder bodyStance (mindestens kWearBones) in der Welt, floor: Hoehe des Bodens. out: Lagen aller Knochen von m
	void tick(const WearMesh& m, const std::vector<Xf>& body, V3 wind, float floor, float dt, std::vector<Xf>& out);
	void settle(const WearMesh& m, const std::vector<Xf>& body, float floor, std::vector<Xf>& out, float seconds = 1.5f); // zur Ruhe kommen lassen, fuer Bilder und Vorschau
};

// ------------------------------------------------------------------ Baukasten
struct WearCharts; struct WearBuild; // Private/Wear/
struct AETHERIACORE_API WearKit {
	std::shared_ptr<const BodyFit> fit; int stage = 0 /* 0 nah, 1 mittel, 2 fern: Teilung wird groeber, Kleinteile fallen weg */; Rng rng; std::string skin = "kleid"; uint8_t look = 0 /* SkinPart::look fuer alles Folgende, fuer eigene Hautdateien */; float grime = 0 /* 0..1 Schmutz am Saum, Abrieb */;
	explicit WearKit(const std::shared_ptr<const BodyFit>& f, uint32_t seed = 1, int stage = 0); ~WearKit(); WearKit(const WearKit&) = delete; WearKit& operator=(const WearKit&) = delete;

	// Orte und Masse
	Pin on(Chart c, float u, float v, float off = 0) const;             // auf der obersten Lage
	Pin skinPin(Chart c, float u, float v, float off = 0) const;        // auf der Haut
	Pin onBone(BodyBone b, float t, float angle, float off = 0) const;  // rund um einen Knochen wie skinRound, ueber den Lagen von Arm und Bein
	float girth(Chart c, float v) const, along(Chart c, float v0, float v1) const; // Umfang bei v, Laenge von v0 bis v1, m
	V3 joint(BodyBone b) const { return fit->bone(b).p; }
	Bind weigh(V3 p) const;                                             // Anteile der naechsten Hautstelle

	// Flaechen
	void lay(const Panel& p, const Cloth& c); void drape(const Drape& s, const Cloth& c);
	void shell(uint32_t zones, float off, float thick, const Cloth& c, const std::function<float(V3 p)>& keep = {}, float relax = .5f); // anliegende Lage aus der Haut selbst: Handschuhe, Struempfe, Unterkleid
	void sleeve(int side, const Sleeve& s, const Cloth& c); void trousers(const Trousers& t, const Cloth& c); int skirt(const Skirt& s, const Cloth& c) /* Nummer des Kranzes */; int cape(const Cape& s, const Cloth& c); void boot(int side, const Boot& b, const Cloth& c); void glove(int side, float v0 /* Arm-v der Stulpe */, float ease, const Cloth& c);

	// Besatz und Kleinteile, folgen dem Stoff darunter
	void strap(const std::vector<Pin>& way, const Strap& s, const Cloth& c); void belt(float v, const Strap& s, const Cloth& c, float tilt = 0); void ribbon(Chart c, const std::vector<V2>& way, float w, const Cloth& cl, float off = .0012f); // Band auf einer Karte
	void hem(Chart c, float v, float w, const Cloth& cl, float u0 = 0, float u1 = 1); void seam(Chart c, const std::vector<V2>& way, Col col, float r = .0011f); void lace(Chart c, float u, float v0, float v1, float gap, int n, Col col, float r = .0022f); void pocket(Chart c, float u, float v, float w, float h, const Cloth& cl, bool flap = true, Col button = {0, 0, 0, 0});
	void button(const Pin& p, float r, Col c, Mat m = Mat::Brass); void buttons(Chart c, float u, float v0, float v1, int n, float r, Col col, Mat m = Mat::Brass); void buckle(const Pin& p, float w, float h, Col c, Mat m = Mat::Brass); void rivet(const Pin& p, float r, Col c, Mat m = Mat::Brass); void cord(const std::vector<Pin>& way, float r, Col c, int seg = 5, bool twist = true); void tassel(const Pin& p, float len, Col c); void fringe(const std::vector<Pin>& way, float len, Col c, int perCm = 1);
	void fur(const std::vector<Pin>& way, float r, Col c, bool closed = false); // Pelzbesatz: Wulst mit Zotteln

	// Harte Teile. Der Kit bleibt gueltig, bis done() ruft
	Kit bone(BodyBone b);                                               // Ursprung und Achsen des Knochens, alles starr daran
	Kit at(const Pin& p);                                               // +X hinaus, +Z laengs; folgt dem Stoff an dieser Stelle
	void bind(Kit& k, const Bind& b);                                   // andere Anteile fuer alles aus diesem Kit

	// Ketten
	int chain(BodyBone root, V3 from, V3 to, int n, float stiff);       // Nummer der Kette, -1 wenn keine Knochen mehr frei sind
	Bind onChain(int chain, float s) const;                             // s 0 Ansatz .. 1 Spitze
	Bind onRing(int ring, float u, float v) const;                      // v 0 Oberkante .. 1 Saum
	int ringOf(uint8_t kind) const;                                     // letzter Kranz dieser Art, -1: keiner. 1 Rock, 2 Umhang

	void add(Mat m, const std::vector<SkinVertex>& v, const std::vector<uint32_t>& i); // fertiges Stueck
	size_t triangles() const; std::shared_ptr<const WearMesh> done(const char* id); // eine Stufe
	WearBuild& build() { return *b_; }
private:
	std::unique_ptr<WearBuild> b_; std::shared_ptr<const WearCharts> c_;
};
namespace fold { // Faltenwurf, -1..1. x in Falten, y laengs in m
AETHERIACORE_API float ridge(float x, float crisp = .35f);                                             // runder Kamm, enges Tal, Periode 1
AETHERIACORE_API float pleat(float u, int n, uint32_t seed, float crisp = .35f);                       // unregelmaessige Laengsfalten rundum
AETHERIACORE_API float crush(float u, float y, float len, uint32_t seed);                              // Stauchfalten quer: Ellbogen, Knie, Knoechel
AETHERIACORE_API float pull(float dx, float dy, int n, float reach, uint32_t seed);                    // Zugfalten strahlen von einem Punkt aus
}

// ------------------------------------------------------------------ Garderobe
// Nicht Slot: so heissen in Items.h die Plaetze der Tasche
enum class WearSlot : uint8_t { Kopf, Brust, Haende, Beine, Fuesse, Umhang, Count };
struct WearArgs { Col main = hex(0x5c7d76), second = hex(0xe9dfc6), trim = hex(0xc8a45c); Mat cloth = Mat::Cloth; uint8_t rarity = 0; float grime = 0; uint32_t seed = 1; Motif motif = Motif::Count /* Count: wie im Schnitt vorgesehen */; Yarn yarn = Yarn::Count; uint8_t cut = 0 /* Spielart des Schnitts */; };
struct WearDef {
	const char* id; const char* name; WearSlot slot; uint32_t hides; void (*build)(WearKit&, const WearArgs&);
	uint8_t lay = 50; // Reihenfolge von innen nach aussen: 0 Unterkleid, 10 Hemd, 20 Hose, Rock, 30 Schuhe, 40 Weste, 50 Jacke, Mantel, 60 Schuerze, Guertel, 65 Tasche, 70 Schal, 80 Umhang, 90 Kopf, Haende
	bool extra = false; // Beiwerk: belegt seinen Platz nicht
	WearArgs base = {}; // gewohnte Farben
};
AETHERIACORE_API const std::vector<WearDef>& wearDefs(); AETHERIACORE_API const WearDef* wearDef(const std::string& id);
AETHERIACORE_API std::shared_ptr<const WearMesh> wearMesh(const std::string& id, const WearArgs& a, const std::shared_ptr<const BodyFit>& fit); // ein Stueck, drei Stufen
struct Wearing { std::string id; WearArgs a; };
// Ganze Garderobe einer Figur als ein Netz: Lagen kennen einander, Verdecktes faellt weg, alle teilen die Ketten. So zeichnen, wo es geht
AETHERIACORE_API std::shared_ptr<const WearMesh> outfitMesh(const std::vector<Wearing>& w, const std::shared_ptr<const BodyFit>& fit);
struct AETHERIACORE_API OutfitJob { // dasselbe in kleinen Schritten, damit das Bild nicht stockt. close: nur die nahe Stufe, fuer den Baukasten
	OutfitJob(const std::vector<Wearing>& w, const std::shared_ptr<const BodyFit>& fit, bool close = false); ~OutfitJob(); OutfitJob(const OutfitJob&) = delete; OutfitJob& operator=(const OutfitJob&) = delete;
	bool step(); /* wahr: es fehlt noch etwas */ std::shared_ptr<const WearMesh> done;
private:
	struct Work; std::unique_ptr<Work> w_;
};
AETHERIACORE_API uint32_t outfitHides(const std::vector<Wearing>& w);
AETHERIACORE_API std::vector<Wearing> playerWear(int slot);   // vier Fassungen des Helden wie playerLook
AETHERIACORE_API std::vector<Wearing> npcWear(int style);     // Bewohner wie npcLook: 1 bis 6 und kFolkStyle + i
AETHERIACORE_API std::vector<Wearing> regionWear(int region, int kind, uint32_t seed); // Tracht der acht neuen Gebiete: 0 nebel, 1 kueste, 2 gras, 3 dorn, 4 glas, 5 frost, 6 asche, 7 uhr; kind 0 Rock, 1 Hose
// Stuecke kommen aus eigenen Dateien: je Datei eine Funktion, eine Zeile in Private/Wear/List.cpp
} // namespace aether
