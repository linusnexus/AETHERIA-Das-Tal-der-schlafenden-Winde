// Das Tintenarchiv: Regalschluchten ueber einem Meer aus Tinte. Lage und Plaetze. Welt in Archiv.cpp, Leben (Gegner, Schaetze, Person, geschriebene Bruecken) in ArchivLeben.cpp
#pragma once
#include "Aether/Fernwelt.h"

namespace aether {
constexpr V3 kArchivMitte{0.f, 800.f, -440.f}, kArchivAn{-150.f, 800.f, -440.f}, kArchivTor{-157.f, 800.f, -440.f}, kArchivRast{-150.f, 811.f, -440.f}, kArchivRast2{56.f, 822.f, -440.f};
constexpr V3 kArchivZensor{0.f, 800.f, -440.f}, kArchivTinte{124.f, 800.f, -440.f}; constexpr float kArchivR = 186.f, kArchivZensorR = 30.f, kArchivTinteR = 42.f; // Kampfplaetze, eben bis zu diesem Halbmesser
void archivPlaetze(std::vector<FernPlatz>& o); void archivStellen(std::vector<FernStelle>& o); // fuer Fern.cpp
} // namespace aether
