// Der Mondgarten: Silberduenen unter schwarzem Himmel. Lage, Plaetze und Schwere. Welt in Mond.cpp, Leben (Gegner, Schaetze, Person) in MondLeben.cpp
#pragma once
#include "Aether/Fernwelt.h"

namespace aether {
constexpr V3 kMondMitte{0.f, -1000.f, 1000.f}, kMondAn{-150.f, -1000.f, 1000.f}, kMondTor{-157.f, -1000.f, 1000.f}, kMondRast{-150.f, -989.f, 1000.f}, kMondRast2{52.f, -976.f, 1000.f};
constexpr V3 kMondSelenar{-4.f, -1000.f, 1000.f}, kMondHunger{124.f, -1000.f, 1000.f}; constexpr float kMondR = 186.f, kMondSelenarR = 36.f, kMondHungerR = 48.f; // Kampfplaetze, eben bis zu diesem Halbmesser
constexpr V3 kMondTeich{-26.f, -1088.f, 1000.4f}; constexpr float kMondTeichR = 8.f; // stilles Wasser suedlich des Steingartens, Mitte auf dem Spiegel (Angeln)
constexpr float kMondSchwere = .42f; // Anteil der gewohnten Schwere, siehe fernSchwere() in Fernland.h
constexpr V3 kMondBuehne{-44.f, -963.f, 1001.6f}, kMondBlick{.94f, .34f, 0.f}, kMondKreide{-37.98f, -960.82f, 1001.95f}; // Menas Kreidebeet: Mitte der freien Flaeche, Blick zur Erde, darunter das Beet mit dem Kreideblock (weg, sobald gabe.mond gesetzt ist)
void mondPlaetze(std::vector<FernPlatz>& o); void mondStellen(std::vector<FernStelle>& o); // fuer Fern.cpp
} // namespace aether
