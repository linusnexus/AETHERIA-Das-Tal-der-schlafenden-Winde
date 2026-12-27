// Was auf den Grundstuecken steht. Rahmen aller Netze: lotFrame.
#pragma once
#include "Aether/Grund.h"

namespace aether {
struct Kit;
constexpr float kLotSeen = 230; // so weit weg wird ein Grundstueck gezeichnet
struct LotGap { V2 c, h; float yaw = 0; bool in(float x, float y, float m = 0) const { const V2 d{x - c.x, y - c.y}; const float a = std::cos(yaw), b = std::sin(yaw); return std::fabs(d.x * a + d.y * b) < h.x + m && std::fabs(d.y * a - d.x * b) < h.y + m; } }; // hier steht etwas Eigenes, da wird nicht gepflanzt
std::vector<LotGap> lotGaps(const Game& g, int lot); // Anbauten und Moebel auf dem Grundstueck, im Rahmen des Grundstuecks
constexpr int kLotBeds = 3; LotPart lotBed(const LotDef& l, int i); // Beete eines Feldes: hinten links, vorn rechts, neben dem Schopf (ab Stufe 2). Bei den anderen Arten leer
void lotGeo(const World& w, int lot, int stage /* -1: noch zu haben, verwildert */, Geo& out, const std::vector<LotGap>& gaps = {}); // alles ausser dem Haus, reine Funktion
void lotWorks(World& w, const Grund& g, Kit& k);                                            // Teil von Game::rebuild: Kollision, Wegpunkte, Haus, Licht
} // namespace aether
