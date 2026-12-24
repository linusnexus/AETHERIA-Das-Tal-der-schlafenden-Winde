// Die 21 Ruestungssaetze: Namen, Herkunft, Farben, Wirkung. Gezeichnet werden die vier Stuecke als WearDef (Wear.h) mit der Kennung "<satz>.<teil>", gebaut in Private/Wear/<Satz>.cpp.
#pragma once
#include "Aether/Math.h"

namespace aether {
struct BodyFx;
enum class ArmorPart : uint8_t { Kopf, Brust, Haende, Beine, Count };
constexpr int kArmorSets = 21, kArmorTiers = 6 /* Schlicht, Solide, Selten, Kostbar, Sagenhaft, Himmelsgewebt */;
struct ArmorSetDef {
	const char *id, *name, *from /* Kennung des Gebiets oder Hueters */, *place /* Herkunft in Worten */; int level; uint8_t weight /* 0 Stoff, 1 Leder, 2 schwer: Schritt, Klang, Rolle */; bool open /* Gesicht bleibt sichtbar */;
	const char* piece[size_t(ArmorPart::Count)]; const char *saying /* eine Zeile fuer die Tasche */, *two, *four /* Regeltext bei zwei und vier Teilen */; Col main, second, trim;
};
AETHERIACORE_API const std::vector<ArmorSetDef>& armorSets();                    // nach Stufe geordnet
AETHERIACORE_API const ArmorSetDef* armorSet(const std::string& id);              // auch "<satz>.<teil>", sonst nullptr
AETHERIACORE_API const char* armorPartId(ArmorPart p);                            // kopf, brust, haende, beine
AETHERIACORE_API std::string armorWear(const ArmorSetDef& s, ArmorPart p);        // "<satz>.<teil>", Kennung in wearDefs()
AETHERIACORE_API Col armorTierCol(int rarity); AETHERIACORE_API Col armorElementCol(int element); // element: 0 keines, 1 Licht, 2 Glut, 3 Frost, 4 Sturm, 5 Dorn, 6 Flut
// Fuellt fx.arg fuer Web/bild/haut/ruestung.glsl: [0] Element der Einlagen, [1] Ladung der Satzwirkung 0..1, [2] Seltenheit, [3] Saat, damit zwei Traeger nicht im Gleichtakt schimmern
AETHERIACORE_API void armorFx(int rarity, int element, float charge, uint32_t seed, BodyFx& fx);
} // namespace aether
