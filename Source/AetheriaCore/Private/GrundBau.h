// Was auf den Grundstuecken steht. Rahmen aller Netze: lotFrame.
#pragma once
#include "Aether/Grund.h"

namespace aether {
struct Kit;
constexpr float kLotSeen = 230; // so weit weg wird ein Grundstueck gezeichnet
void lotGeo(const World& w, int lot, int stage /* -1: noch zu haben, verwildert */, Geo& out); // alles ausser dem Haus, reine Funktion
void lotWorks(World& w, const Grund& g, Kit& k);                                            // Teil von Game::rebuild: Kollision, Wegpunkte, Haus, Licht
} // namespace aether
