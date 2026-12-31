// Der Mondgarten: Silberduenen unter schwarzem Himmel. Lage, Plaetze und Schwere. Welt in Mond.cpp, Leben (Gegner, Schaetze, Person) in MondLeben.cpp
#pragma once
#include "Aether/Fernwelt.h"

namespace aether {
constexpr V3 kMondMitte{0.f, -1000.f, 1000.f}, kMondAn{-150.f, -1000.f, 1000.f}, kMondTor{-157.f, -1000.f, 1000.f}, kMondRast{-150.f, -989.f, 1000.f}, kMondRast2{52.f, -976.f, 1000.f};
constexpr V3 kMondSelenar{-4.f, -1000.f, 1000.f}, kMondHunger{124.f, -1000.f, 1000.f}; constexpr float kMondR = 186.f, kMondSelenarR = 36.f, kMondHungerR = 48.f; // Kampfplaetze, eben bis zu diesem Halbmesser
constexpr float kMondSchwere = .42f; // Anteil der gewohnten Schwere, siehe fernSchwere() in Fernland.h
void mondPlaetze(std::vector<FernPlatz>& o); void mondStellen(std::vector<FernStelle>& o); // fuer Fern.cpp
} // namespace aether
