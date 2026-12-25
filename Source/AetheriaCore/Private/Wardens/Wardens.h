// Ein Hueter je Datei: Satz aus Daten und Haken. Neue hier eintragen.
#pragma once
#include "Aether/Game.h"

namespace aether {
const WKit& mahlgastKit();
inline std::vector<const WKit*> wardenKits() { return {&mahlgastKit()}; }
} // namespace aether
