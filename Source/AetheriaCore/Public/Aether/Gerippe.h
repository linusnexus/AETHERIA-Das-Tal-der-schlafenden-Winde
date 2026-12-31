// Das Gerippe: im Leib eines toten Himmelswals. Lage, Plaetze und der Atem. Welt in Gerippe.cpp, Leben (Gegner, Schaetze, Person, Regel) in GerippeLeben.cpp
#pragma once
#include "Aether/Fernwelt.h"

namespace aether {
constexpr V3 kGerippeMitte{0.f, -800.f, -440.f}, kGerippeAn{-150.f, -800.f, -440.f}, kGerippeTor{-157.f, -800.f, -440.f}, kGerippeRast{-150.f, -789.f, -440.f}, kGerippeRast2{56.f, -778.f, -440.f};
constexpr V3 kGerippeGallrich{4.f, -806.f, -440.f}, kGerippeMeister{124.f, -800.f, -440.f}; constexpr float kGerippeR = 186.f, kGerippeGallrichR = 36.f, kGerippeMeisterR = 40.f; // Kampfplaetze, eben bis zu diesem Halbmesser
constexpr float kGerippeAtem = 40, kGerippeStoss = 6, kGerippeSog = 5, kGerippeBei = .6f; // Sekunden von Stoss zu Stoss, Dauer, Ansage, und wann der jaehe Schub kommt
AETHERIACORE_API float gerippeAtem(double t); // -1 bis 0: er holt Luft, 0 bis 1: der Stoss, 0: Ruhe
struct Facts; struct Game; constexpr const char* kGerippeFrei = "film.gerippe.frei"; // steht nach dem Film: der Wal hat ausgeatmet und ruht
AETHERIACORE_API bool gerippeRuht(const Facts& f); AETHERIACORE_API float gerippeAtem(const Game& g); // ruht er, ist der Atem immer 0. Nur der Aufwind im Atemloch bleibt, dauernd und sanft
constexpr V3 kGerippeBuehne{43.f, -773.f, -439.4f}, kGerippeSpule{46.2f, -770.2f, -439.4f}; constexpr float kGerippeBuehneR = 5.5f; // Isgards Ausguck: eben und frei, davor der Farnwald und das Herz. Auf dem Sockel steckt der Heftfaden (Darmsaite, aufgespult), bis der Fakt «gabe.gerippe» steht
void gerippePlaetze(std::vector<FernPlatz>& o); void gerippeStellen(std::vector<FernStelle>& o); // fuer Fern.cpp
} // namespace aether
