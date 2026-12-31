// Die zehn Waechter des Turms der Winde (Turm.h), je Zehner einer, in dieser Reihenfolge. Aus dem Baukasten wie die Hueter im Land, aber ohne Kampfplatz: gekaempft wird im Stockwerk
#pragma once
#include "Gestalt.h"
#define TURMHUETER(X) X(knorrgram) X(modermutter) X(taktfrass) X(achsenhunger) X(welkherz) X(sturmdistel) X(kreisch) X(donnerschlund) X(blindstern) X(atemlos)
namespace aether {
#define HUETER_X(id) const WKit* id##Kit(); std::unique_ptr<WardenLook> id##Look(int i);
TURMHUETER(HUETER_X)
#undef HUETER_X
} // namespace aether
