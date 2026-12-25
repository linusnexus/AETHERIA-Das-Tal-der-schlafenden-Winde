// Beute, Ausruestung und Vorrat je Figur, siehe Docs/Ausbau.md Abschnitt 6.
#pragma once
#include "Aether/Modul.h"

namespace aether {
enum class Rarity : uint8_t { Plain, Solid, Rare, Fine, Fabled, Woven, Count };              // Schlicht, Solide, Selten, Kostbar, Sagenhaft, Himmelsgewebt
enum class Slot : uint8_t { ArmA, ArmB, Head, Chest, Hands, Legs, CharmA, CharmB, Count };   // zwei Waffen, vier Teile Ruestung, zwei Talismane
AETHERIACORE_API const char* rarityName(Rarity r); AETHERIACORE_API Col rarityCol(Rarity r); // Farbe linear, wie alle Col im Kern

enum class Source : uint8_t { Foe, Marked /* Gezeichneter */, Chest, Field /* Feldhueter */, Main /* Haupthueter */, Work /* Handwerk und Auftraege */, Count };
struct Spoils { Source from = Source::Foe; std::string id; /* Kennung des Hueters, Wesens oder der Truhe */ int level = 1, rank = 1; V3 at; int pl = -1; /* -1: alle Figuren in der Naehe, jede fuer sich */ };
struct Gear { int id = 0; std::string def; int level = 1, plus = 0; Rarity rar = Rarity::Plain; Elem elem = Elem::None; };

struct AETHERIACORE_API Bag : Modul {
	static constexpr const char* key = "tasche";
	void spoils(Game& g, const Spoils& s);                           // Beute wuerfeln und als Licht fallen lassen
	const Gear* worn(const Game& g, int pl, Slot s) const;           // nullptr: leer
};
} // namespace aether
