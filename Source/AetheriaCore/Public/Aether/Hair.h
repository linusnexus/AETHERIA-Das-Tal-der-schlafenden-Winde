// Haar, Bart und Brauen: gewoelbte Straehnen auf der echten Kopfhaut, bewegt von Ketten aus Zusatzknochen.
//   Einmal je Aussehen:  hairSkin(frisur, bart, brauen, farbe, look); auto m = hairMesh(frisur, bart, brauen, *fit, uint32_t(look.key()));   liegt danach im Speicher, nullptr: nichts zu zeichnen (kahl)
//   Je Bild:             bodyPose(*fit, face, pose); sim.tick(*m, pose, dt, air, haar); stage.body(m, haar, hairFx(farbe), key);
// Aus der Ferne genuegt hairRest statt sim.tick: die Ketten haengen dann starr am Kopf.
#pragma once
#include "Aether/Body.h"

namespace aether {

// ------------------------------------------------------------------ Auswahl
struct HairDef { const char *id /* fuer Fakten und Netz, bleibt */, *name /* im Baukasten */; uint8_t len = 1 /* 0 kahl, 1 kurz, 2 mittel, 3 lang */, folk = 15 /* 1 << Volk: wem es bei Zufallsfiguren steht. 16 Elfen, 32 Orks, 64 Zwerge */; bool band = false /* traegt Baender oder Spangen, HairColor::band faerbt sie */; };
AETHERIACORE_API const std::vector<HairDef>& hairDefs();                          // Reihenfolge nur hinten ergaenzen, 0 = kahl
AETHERIACORE_API const std::vector<HairDef>& beardDefs();                         // 0 = ohne
AETHERIACORE_API const std::vector<HairDef>& browDefs();                          // 0 = ohne
AETHERIACORE_API int hairIndex(const std::vector<HairDef>& d, const std::string& id); // -1: gibt es nicht
constexpr int kUnderHelm = 256; // zur Frisur addieren: flach am Schaedel (hoechstens kHelmGap ueber der Haut), frei faellt nur, was unter dem Helmrand hervorkommt
constexpr float kHelmGap = .009f;

// ------------------------------------------------------------------ Farbe
struct HairColor { Col root = hex(0x2b1d17), tip = hex(0x6a4631), streak = hex(0x9a6b45, .2f) /* a: Anteil der Straehnen */; float grey = 0 /* 0..1 ergraut */; Col band = hex(0xb9482f) /* Baender und Schnuere im Haar */; };
struct HairTone { const char *id, *name; HairColor c; uint8_t folk = 15; };
AETHERIACORE_API const std::vector<HairTone>& hairTones();
AETHERIACORE_API BodyFx hairFx(const HairColor& c, const BodyFx& like = {});       // Farben fuer Web/bild/haut/haar.glsl, Zustand (Naesse, Treffer, Frost ...) vom Koerper uebernommen
AETHERIACORE_API void hairSkin(int style, int beard, int brow, const HairColor& c, BodyLook& l); // was die Haut selbst malt, passend zur Wahl: geschorenes Haar unter der Frisur, Bartschatten, Brauen, Farbe. Vor bodyMesh rufen

// ------------------------------------------------------------------ Netz
struct HairChain { // bones first .. first + count - 1, jeder vom eigenen Gelenk zum naechsten, das letzte Ende ist tip
	int bone = 0 /* daran haengt sie */, first = 0, count = 0, next = -1 /* Nachbarkette: offenes Haar haelt zusammen */; V3 tip; float stiff = .5f /* 1 steht, 0 haengt */, air = 1 /* Angriff des Windes */, mass = 1 /* Zoepfe schwingen traeger */, r = .008f /* halbe Dicke */;
};
struct HairBlock { int bone = 0; V3 a, b; float r = .1f; }; // Kapsel in Ruhelage, an der Haar abgleitet: Schaedel, Gesicht, Hals, Schultern, Ruecken
struct HairDome { static constexpr int NA = 48, NE = 24; V3 mid; float k = 1; std::vector<float> r; AETHERIACORE_API float at(V3 d) const; }; // Kopf als Karte in Ruhelage: Abstand der Haut (Ohren angelegt) je Richtung ab mid. Daran gleitet bewegtes Haar ab
struct HairMesh : SkinMesh { std::vector<HairChain> chain; std::vector<HairBlock> block; HairDome dome; int body = 0 /* so viele Knochen gehoeren dem Koerper (bodyRig), dahinter die Ketten */; };
AETHERIACORE_API std::shared_ptr<const HairMesh> hairMesh(int style, int beard, int brow, const BodyFit& fit, uint32_t rev); // passt als shared_ptr<const SkinMesh>. rev: andere Zahl bei anderem Koerper

// ------------------------------------------------------------------ Bewegung
struct HairAir { V3 wind /* m/s in der Welt */; float wet = 0 /* 1 nass: schwer, straehnig */, water = 0 /* 1 untergetaucht: schwebt */; bool reduced = false; };
AETHERIACORE_API void hairRest(const HairMesh& m, const std::vector<Xf>& body, std::vector<Xf>& pose); // body: Lagen aus bodyPose. pose: alle Knochen von m, Ketten starr
class AETHERIACORE_API HairSim { // eine je Figur
public:
	void tick(const HairMesh& m, const std::vector<Xf>& body, float dt, const HairAir& air, std::vector<Xf>& pose);
	void reset() { p.clear(); still = 0; }
	bool asleep() const { return still >= kRest; }                                  // im Stand ohne Wind: nichts wird gerechnet, das Haar haengt starr am Kopf, bis er sich um mehr als ein paar Millimeter bewegt
	const std::vector<V3>& nodes() const { return p; }                             // Gelenke in der Welt, je Kette count + 1
private:
	static constexpr int kRest = 24; int still = 0 /* so viele Bilder ohne Regung */; Xf bed, chest /* Kopf und Brust beim Einschlafen */; V3 breeze; std::vector<V3> ba, bb /* Hindernisse in diesem Schritt */, hit /* je Knoten: Richtung, in die er ausweicht */;
	std::vector<V3> p, q /* Orte vor dem Schritt */, vel /* Tempo gegen den Kopf, m/s */, prev /* Orte vor dem Bild */; V3 going /* Tempo des Kopfs */; std::vector<size_t> start; std::vector<float> lim /* je Knoten und Block: so nah liegt das Haar in Ruhe an */, own /* je Knoten: Luft zur Kopfhaut */, reach /* Laenge des Glieds zum Vorgaenger */; std::vector<V3> from /* Ansatz jeder Kette zu Beginn des Bilds */; std::vector<Xf> last; uint64_t of = 0; float clock = 0;
	bool skull(const HairMesh& m, const Xf& head, size_t i); // schiebt einen Knoten aus dem Kopf
	void step(const HairMesh& m, const std::vector<Xf>& at, float h, float part /* Anteil des Bilds, den dieser Schritt erreicht */, const HairAir& air);
};

// ------------------------------------------------------------------ Alter Zeichner und Tests: Eckfarben tragen im Netz Daten, hier werden daraus Farben (Mat::Hair, Baender Mat::Cloth)
AETHERIACORE_API void hairGeo(const SkinMesh& m, const std::vector<Xf>& pose, const HairColor& c, int stage, V3 origin, Geo& out);
} // namespace aether
