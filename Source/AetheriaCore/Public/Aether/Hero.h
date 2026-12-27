// Held: Aussehen, Herkunft, Startwaffe und Startwerte. Sechs Vorlagen, Zufall aus Farbfamilien, Ablage als Fakten, kurzer Text fuer das Netz.
// Hier stehen nur Daten und Regeln. Gezeichnet wird in Private/HeroStage.cpp, der Baukasten steht in HeroStudio.h, seine Seite im Browser in Private/ViewHero.cpp.
#pragma once
#include "Aether/Arms.h"
#include "Aether/Hair.h"
#include "Aether/Rpg.h"
#include "Aether/Wear.h"
#include <string>

namespace aether {
struct Facts;

// ------------------------------------------------------------------ Aussehen
enum class Dye : uint8_t { Stoff, Zweit, Schnur /* nur sie darf zinnoberrot sein */, Leder, Count };
enum class Peg : uint8_t { Hemd, Jacke /* Weste, Jacke, Mantel */, Beine, Fuesse, Kopf, Haende, Umhang, Guertel /* auch Schuerze */, Tasche, Schal, Count }; // Reihenfolge ist Vertrag: nur hinten ergaenzen
struct PegDef { const char *id, *name; bool bare /* darf leer bleiben */; };
AETHERIACORE_API const PegDef& pegDef(Peg p);
AETHERIACORE_API Peg pegOf(const WearDef& d);                      // wohin ein Stueck der Garderobe gehoert
struct HeroWear { std::string id; uint8_t mix = 0 /* 0 bis 3: welche der Farben das Stueck traegt */, cut = 0 /* Spielart des Schnitts */; };
struct AETHERIACORE_API HeroLook {
	BodyLook body;                                                     // Volk, Koerper, Gesicht, Haut, Narbe, Bemalung
	std::string hair = "kurz", beard = "ohne", brow = "natur"; HairColor hairC; // Kennungen aus hairDefs, beardDefs, browDefs
	HeroWear wear[size_t(Peg::Count)]; Motif motif = Motif::Count /* Count: wie im Schnitt vorgesehen */;
	Col dye[size_t(Dye::Count)] = {hex(0x5c7d76), hex(0xf1e6cf), hex(0xc8402c), hex(0x6b4a33)};
	uint8_t voice = 0; float pitch = 0;                                // Stimme aus voiceDefs(), -1 tiefer .. 1 hoeher
	HeroWear& operator[](Peg p) { return wear[size_t(p)]; } const HeroWear& operator[](Peg p) const { return wear[size_t(p)]; }
	Col& operator[](Dye d) { return dye[size_t(d)]; } Col operator[](Dye d) const { return dye[size_t(d)]; }
	std::vector<Wearing> dressed() const;                              // fuer outfitMesh: Stuecke mit Farben, von innen nach aussen
	uint64_t key() const;                                              // gleiche Zahl = gleiches Aussehen
};
AETHERIACORE_API void clampHero(HeroLook& l);                          // nach dem Laden und fuer alles aus dem Netz: gueltige Kennungen, Regler in ihren Grenzen, keine zinnoberroten Kleider
constexpr float kHeroTall = 2.04f; AETHERIACORE_API float heroTall(const BodyLook& b); // Koerperhoehe in m, auf gut 2 cm genau und ohne den Koerper zu bauen. Groesser wird kein Held, sonst steckt der Kopf im Tuersturz
AETHERIACORE_API HeroLook playerHero(int slot);                        // wer nie gewaehlt hat, sieht aus wie bisher: vier Fassungen je Platz
AETHERIACORE_API HeroLook folkHero(int style);                         // Bewohner nach Npc::style, jeder an seiner Eigenheit zu erkennen
AETHERIACORE_API std::vector<Wearing> folkWear(int style);           // dazu die Kleider: Tracht des Gebiets in den acht Doerfern um das Tal, sonst nach Beruf (npcWear)
AETHERIACORE_API void dressIn(HeroLook& l, const char* list);          // "hemd=hemd jacke=mantel.1.2 kopf=": Haken = Stueck.Mischung.Spielart, nicht genannte Haken werden leer
AETHERIACORE_API uint32_t hexOf(Col c);                                // Umkehrung von hex()

struct VoiceDef { const char *id, *name; float pitch; };               // Klaenge held.<id>.<anlass>, "still" bleibt stumm
AETHERIACORE_API const std::vector<VoiceDef>& voiceDefs();

// ------------------------------------------------------------------ Startwaffe und Startwerte
struct ArmDef { const char *id /* wie im Plan: sword, great ... */, *name, *text; };
AETHERIACORE_API const ArmDef& armDef(Arm a);
struct TraitDef { const char *id, *name, *text; };                     // die vier Werte aus Rpg.h
AETHERIACORE_API const TraitDef& traitDef(Trait t);
constexpr int kTraitSum = 12, kTraitMin = 1, kTraitMax = 6;
struct HeroStart { uint8_t held = 0 /* 1..6 Vorlage, 0 noch keine */; Arm arm = Arm::Sword; uint8_t trait[size_t(Trait::Count)] = {3, 3, 3, 3}; };
AETHERIACORE_API void clampStart(HeroStart& s);                        // jeder Wert 1..6, zusammen zwoelf

struct HeroDef { const char *id, *name, *from /* Herkunft in drei Saetzen */, *line /* sagt sie oder er auf dem Balkon */; HeroStart start; HeroLook look; };
constexpr int kHeroes = 6;
AETHERIACORE_API const std::vector<HeroDef>& heroDefs();

// ------------------------------------------------------------------ Zufall, der gut aussieht
struct DyeFamily { const char *id, *name; Col dye[size_t(Dye::Count)]; }; // aufeinander abgestimmte Kleiderfarben
AETHERIACORE_API const std::vector<DyeFamily>& dyeFamilies();
enum class HeroPart : uint8_t { Volk, Koerper, Gesicht, Haar, Farbe, Kleidung, Name, Count }; // Bereiche des Baukastens
AETHERIACORE_API HeroLook heroDice(uint32_t seed, int folk = -1 /* sonst frei */, float sex = 0 /* -1 oder 1: fest */);
AETHERIACORE_API void dicePart(HeroLook& l, HeroPart p, uint32_t seed); // wuerfelt nur diesen Bereich, der Rest bleibt
AETHERIACORE_API std::string heroName(uint32_t seed, float sex);
AETHERIACORE_API float heroScore(const HeroLook& l);                   // 0..1: Abstand und Zusammenklang von Haut, Haar und Kleidern

// ------------------------------------------------------------------ Ablage: Fakten p.<id>.aus.<key>, ganze Zahlen ab 1. Regler in der Mitte fehlen
AETHERIACORE_API bool heroKnown(const Facts& f, const std::string& id); // wurde im Baukasten gewaehlt
AETHERIACORE_API HeroLook heroOf(const Facts& f, const std::string& id, int slot = 0);
AETHERIACORE_API HeroStart startOf(const Facts& f, const std::string& id);
AETHERIACORE_API void heroKeep(Facts& f, const std::string& id, const HeroLook& l, const HeroStart& s);
AETHERIACORE_API uint64_t heroStamp(const Facts& f, const std::string& id); // aendert sich mit jedem Eintrag, billig je Bild
// Getragene Ruestung: p.<id>.an.<platz> = Kennung (wearCode), p.<id>.an.<platz>.sel = Seltenheit + 1. Ersetzt die Kleidung an diesem Platz
AETHERIACORE_API const WearDef* wearLike(const std::string& id, uint8_t& cut); // das Stueck selbst oder, solange es noch keinen Schnitt hat, ein aehnliches
AETHERIACORE_API int wearCuts(const std::string& id); // so viele Spielarten hat der Schnitt
AETHERIACORE_API uint32_t wearCode(const std::string& id); AETHERIACORE_API void gearKeep(Facts& f, const std::string& id, WearSlot s, const std::string& wear, int rarity);
AETHERIACORE_API std::vector<Wearing> gearOn(const Facts& f, const std::string& id, std::vector<Wearing> clothes);
// Kurzer Text aus [A-Za-z0-9._] fuer Order::s, dazu die Startwerte als Zahl fuer Order::n
AETHERIACORE_API std::string packHero(const HeroLook& l); AETHERIACORE_API bool readHero(const std::string& t, HeroLook& l);
AETHERIACORE_API int packStart(const HeroStart& s); AETHERIACORE_API bool readStart(int n, HeroStart& s);
AETHERIACORE_API std::string cleanName(const std::string& t, const std::string& fallback); // hoechstens 20 Zeichen, nur Buchstaben, Ziffern, Leerzeichen, . - '
// Alte Staende: nur die Zeilen des Helden kommen dazu, alles andere bleibt Zeichen fuer Zeichen gleich
AETHERIACORE_API bool heroIn(const std::string& save, const std::string& id);
AETHERIACORE_API std::string heroPatch(const std::string& save, const std::string& id, const std::string& name, const HeroLook& l, const HeroStart& s);
} // namespace aether
