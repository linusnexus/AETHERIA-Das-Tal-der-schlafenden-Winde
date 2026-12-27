// Ruestkammer: ein Stueck bauen. set: Stelle in armorLooks(), part: 0 Kopf, 1 Brust, 2 Haende, 3 Beine
#pragma once
#include "Aether/Wear.h"
#include <array>

namespace aether {
constexpr int kArmorSets = 24;
void armorPiece(WearKit& k, const WearArgs& a, int set, int part);
} // namespace aether
