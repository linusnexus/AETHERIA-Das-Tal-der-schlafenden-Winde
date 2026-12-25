// Der letzte Saeumer: was Regeln und Gestalt teilen
#pragma once
#include "Wardens.h"

namespace aether {
constexpr float kLampeNah = 2.2f /* so nah wird sie warm */, kLampeWarm = .9f /* Sekunden bis sie brennt */, kLampeBrennt = 13, kLampeLicht = 5.6f /* Umkreis ihres Lichts */, kNebelWeg = .62f, kNebelDa = 1.08f /* so lange ist er im Nebelschritt fort */;
constexpr float kMass = 1.7f; // so viel groesser als sein Netz steht er da: rund fuenfzehn Meter samt Last
constexpr float kSaumHoch = 6.5f, kSaumAuf = 1.0f, kSaumOben = 2.0f, kSaumFall = 5.0f; // der letzte Saum: so hoch haengt er, ab wann er steigt, oben ist, aufschlaegt
V3 saeumerLampe(const WardenFight& w, int i); // Fuss der Laterne 0..2; Hoehe vom Kampfplatz
} // namespace aether
