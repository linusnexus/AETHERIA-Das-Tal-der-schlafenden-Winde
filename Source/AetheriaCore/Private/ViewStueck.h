// Ein Stueck Ausruestung als JSON, gleich im Laden, an der Werkbank und in der Tasche. Inhalt: ViewHandel.cpp
#pragma once
#include "Aether/Items.h"
#include "ViewJson.h"

namespace aether {
std::string gearSign(const Gear& q); double worthOf(const Gear& q); // HudData.cpp
std::string percent(float k);                                                                       // «+6 %»
void piece(Json& j, const Pack& p, const Gear& q, int level);                                      // Felder in ein offenes Objekt: n z r sel st w plus an b um statt el eln schwer e sig satz
void harden(Json& j, const Forge& f, const Pack& p, const Gear& q, double cash, bool field);                        // Schluessel «haerten»
} // namespace aether
