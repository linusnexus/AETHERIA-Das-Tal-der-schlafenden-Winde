// Beute, Ausruestung und Vorrat je Figur, siehe Docs/Ausbau.md Abschnitt 6.
// Wer keine Tasche hat (alte Tests, Werkzeuge), kaempft wie frueher: jeder Faktor ist dann 1.
#pragma once
#include "Aether/Modul.h"
#include <array>
#include <map>

namespace aether {
enum class Rarity : uint8_t { Plain, Solid, Rare, Fine, Fabled, Woven, Count };              // Schlicht, Solide, Selten, Kostbar, Sagenhaft, Himmelsgewebt
enum class GearSlot : uint8_t { ArmA, ArmB, Head, Chest, Hands, Legs, CharmA, CharmB, Count };   // zwei Waffen, vier Teile Ruestung, zwei Talismane
enum class Boon : uint8_t { Might, Life, Wind /* Ausdauer */, Luck, Sparks /* mehr Funken */, Lore /* mehr Erfahrung */, Crit /* staerkere Volltreffer */, Guard, Count }; // Eigenschaften
constexpr int kSlots = int(GearSlot::Count), kBoons = int(Boon::Count), kMaxPlus = 10, kFieldPlus = 3 /* so weit geht es ohne Werkbank */, kBagRoom = 120, kWearAhead = 3 /* so viele Stufen darf ein Stueck ueber der Figur liegen */, kPity = 5;
AETHERIACORE_API const char* rarityName(Rarity r); AETHERIACORE_API Col rarityCol(Rarity r); // Farbe linear, wie alle Col im Kern
AETHERIACORE_API const char* slotName(GearSlot s); AETHERIACORE_API const char* slotKey(GearSlot s); AETHERIACORE_API const char* boonName(Boon b); AETHERIACORE_API const char* armName(Arm a); AETHERIACORE_API const char* armKey(Arm a);
AETHERIACORE_API float boonBase(Boon b);                                                     // Anteil eines vollen Wurfs, .06 = 6 Prozent

struct SetDef { const char* id; const char* name; int level; const char* from; /* Kennung des Hueters, sonst "" */ Boon two; float twoK; Boon four; float fourK; }; // Ruestungssatz: Wirkung ab zwei und ab vier Teilen
// Eigene Waffe eines Hueters. sig: Name ihrer Signatur, sie ersetzt die dritte Fertigkeit der Art (nullptr: noch wie die Art); text: ein Satz dazu; c: Hauptfarbe, heller Kern, Gegenfarbe, Tusche. Regel in Relics.cpp, Gestalt in RelicBody.cpp, Inszenierung in RelicShow.cpp
struct RelicDef { const char* boss; Arm arm; const char* name; const char* sig = nullptr; const char* text = ""; uint32_t c[4] = {0xffd873, 0xfff2cf, 0x8a74e0, 0x1b1626}; };
enum class Relik : uint8_t { Mahlgast, Saeumer, Eldorn, Velune, Heimweh, Ormund, Glimmrachen, Thalassa, Halmar, Hortulan, Strohkoenig, Unk, Hecke, Ysra, Nyxar, Aurelion, Trommler, Siebenschnur, Skerrin, Reif, Frostine, Firnvater, Schlacke, Aschenbraut, Vharok, Zeigerstich, Sandmann, Orun, Kaelis, Kantor, Astrolab, Prismahydra, Koenig, Silber, Doppel, Eclipse, Riss, Gallrich, Rippmeister, Zensor, Tintenmaul, Selenar, Hungermond, Count, Jahrring = Count, Schwalben, Schicht, Katzengold, Anker, Burgfrieden, Morgenscherbe, Nachtstab, Dreistrang, Himmelsnadel, All, None = 255 }; // Reihenfolge wie relicDefs(), ab Count wie namedDefs()
AETHERIACORE_API Relik relicId(const std::string& def); // Relik::None: keine Boss-Waffe
AETHERIACORE_API const std::vector<SetDef>& setDefs(); AETHERIACORE_API const std::vector<RelicDef>& relicDefs();
AETHERIACORE_API const std::vector<RelicDef>& namedDefs(); AETHERIACORE_API const RelicDef& relicDef(Relik r); AETHERIACORE_API const char* namedAt(const std::string& place); // benannte Einzelwaffen «werk.<Kennung>», die keinem Hueter gehoeren, und wo sie zu haben sind (Werk.cpp)
AETHERIACORE_API const SetDef* setOf(const std::string& def); AETHERIACORE_API const RelicDef* relicOf(const std::string& def);

enum class Source : uint8_t { Foe, Marked /* Gezeichneter */, Chest, Field /* Feldhueter */, Main /* Haupthueter */, Work /* Handwerk und Auftraege */, Count };
struct Spoils { Source from = Source::Foe; std::string id; /* Kennung des Hueters, Wesens oder der Truhe */ int level = 1, rank = 1; V3 at; int pl = -1; /* -1: alle Figuren in der Naehe, jede fuer sich */ };
struct Perk { Boon b = Boon::Might; float roll = 1; /* .5 bis 1 */ };
// def: «arm.<Art>», «eigen.<Hueter>», «werk.<Kennung>», «satz.<Satz>.<kopf|brust|haende|beine>», «talisman.<Eigenschaft>»
struct AETHERIACORE_API Gear {
	int id = 0; std::string def; int level = 1, plus = 0; Rarity rar = Rarity::Plain; Elem elem = Elem::None; std::vector<Perk> perks; bool keep = false; // keep: gesperrt gegen Zerlegen
	bool valid() const; bool fits(GearSlot s) const; bool weapon() const; Arm arm() const; std::string name() const; float power() const; // power: Wert gegenueber einem blauen Stueck +3 derselben Stufe
};
struct AETHERIACORE_API Pack { // Tasche einer Figur
	std::string who; std::vector<Gear> all; std::array<int, kSlots> on{}; /* Kennung oder 0 */ std::map<std::string, int> mats, luck; /* Rohstoffe; Siege ohne eigenes Stueck je Hueter */ int next = 1, hand = 0; // hand: 0 oder 1, gefuehrte Waffe
	const Gear* find(int id) const; Gear* find(int id); int worn(int id) const; /* Platz oder -1 */ const Gear* at(GearSlot s) const { return find(on[size_t(s)]); }
	float boon(Boon b) const; int pieces(const char* set) const;
};
struct Geo;
struct Drop { int id = 0; std::string who; Gear gear; V3 at; float t = 0; };                  // liegt als Licht am Boden, nur fuer eine Figur

struct AETHERIACORE_API Bag : Modul {
	static constexpr const char* key = "tasche"; std::vector<Pack> all; std::vector<Drop> drops; int nextDrop = 1; Rng dice{20251};
	const Pack* pack(const Game& g, int pl) const; Pack& grant(Game& g, int pl);              // grant legt sie mit der alten Klinge und Wanderkleidung an
	void spoils(Game& g, const Spoils& s); Gear named(const char* def, int level); void gift(Game& g, const char* def, int level, V3 at, int pl = -1); /* eine benannte Waffe, mindestens kostbar: einer Figur oder allen in der Naehe */                          // Beute wuerfeln und als Licht fallen lassen
	const Gear* worn(const Game& g, int pl, GearSlot s) const;           // nullptr: leer
	const Gear* held(const Game& g, int pl) const;                   // gefuehrte Waffe
	Gear roll(const Spoils& s, float luck, const char* own = nullptr); int put(Game& g, int pl, Gear gear); // put: Kennung; volle Tasche zerlegt das Stueck
	float deal(const Game& g, int pl, int level) const; float take(const Game& g, int pl, int level) const; float boon(const Game& g, int pl, Boon b) const; // Faktoren der Ausruestung, 1 und 0 ohne Tasche
	void tick(Game& g, float dt); bool order(Game& g, int pl, const std::string& what, int n, V3 at, float yaw); // «anlegen.<Platz>», «ablegen.<Platz>», «zerlegen», «sperren», «verstaerken», «hand»
	void save(ModLines& l, bool withPlayers) const; bool read(const ModLines& l, int ver); uint64_t sig() const;
};
AETHERIACORE_API float rarityMean(Source s, int level, int rank);     // mittlerer Wurf: 2.5 heisst zwischen Selten und Kostbar
AETHERIACORE_API const char* matFor(int level); AETHERIACORE_API const char* matName(const std::string& id); // Rohstoff einer Stufe; «rest» vom Hueter
AETHERIACORE_API void dropGeo(const Drop& d, float time, Geo& out);
struct Forge { double funken = 0; std::string mat; int n = 0, rest = 0; }; AETHERIACORE_API Forge forgeCost(const Gear& g); // naechste Verstaerkung
AETHERIACORE_API Forge meltGain(const Gear& g); // was beim Zerlegen herauskommt: Funken vor dem Zuschlag der Ausruestung, dazu ein Rohstoff
} // namespace aether
