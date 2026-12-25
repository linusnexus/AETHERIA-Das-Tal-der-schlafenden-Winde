// Der letzte Saeumer: was Regeln und Gestalt teilen
#pragma once
#include "Wardens.h"

namespace aether {
constexpr float kLampeNah = 2.2f /* so nah wird sie warm */, kLampeWarm = .9f /* Sekunden bis sie brennt */, kLampeBrennt = 13, kLampeLicht = 4.4f /* Umkreis ihres Lichts */, kNebelWeg = .62f, kNebelDa = 1.08f /* so lange ist er im Nebelschritt fort */;
V3 saeumerLampe(const WardenFight& w, int i); // Fuss der Laterne 0..2; Hoehe vom Kampfplatz
} // namespace aether
