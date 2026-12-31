// Die Bitten der neuen Doerfer: je Dorf eine Datei mit Texten, Ablauf und Gestalt der Dinge. Der Ablauf selbst steht in Errand.cpp.
#pragma once
#include "Aether/Errand.h"
#include "Aether/Outland.h"

namespace aether {
std::vector<Errand> bittenSiebenwimpel(); std::vector<Errand> bittenWinterruh(); std::vector<Errand> bittenAschbrunn(); std::vector<Errand> bittenStundenbrunn(); std::vector<Errand> bittenHeimholz(); std::vector<Errand> bittenEbbe(); std::vector<Errand> bittenWindhalm(); std::vector<Errand> bittenRosenried();
std::vector<Errand> bittenElfendorf(); std::vector<Errand> bittenOrkdorf(); std::vector<Errand> bittenZwergenstadt(); // Elfen.cpp, Orks.cpp, Zwerge.cpp
inline V2 beiOrt(const char* site, float x, float y) { const LandSite* s = landSite(site); if (!s) return {x, y}; const float c = std::cos(s->yaw), q = std::sin(s->yaw); return {s->p.x + c * x - q * y, s->p.y + q * x + c * y}; } // Stelle im Rahmen eines Dorfs (Hamlet.h)
} // namespace aether
