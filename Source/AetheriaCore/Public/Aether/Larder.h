// Vorrat: teure Koerper (Tiere, die grossen Gegner) im Voraus bauen, Stueck fuer Stueck. Die Hueter gehoeren nicht dazu: sie entstehen, wenn man auf sie zugeht, und werden danach wieder frei (Wardens/WardenShow.cpp). Ohne Vorrat entsteht jeder beim ersten Anblick und haelt das Bild an.
// Der Browser liefert den fertigen Vorrat mit (Web/licht.mjs), sonst baut ihn der Ladebildschirm.
#pragma once
#include "Aether/Math.h"
#include <cstdint>
#include <string>

namespace aether {
AETHERIACORE_API int larderParts();          // Zahl der Stuecke
AETHERIACORE_API void larderPart(int k);     // ein Stueck bauen; schon gebaut kostet nichts
AETHERIACORE_API const char* larderName(int k); // Kennung, fuer Messungen
AETHERIACORE_API const char* larderSkin(int k);                 // Hautdatei des Zeichners, damit er ihre Programme vor dem ersten Anblick baut. Nach den Stuecken folgen die Haeute der Hueter, "" nach der letzten
AETHERIACORE_API void larderAll();           // alles auf einmal, samt Huetern: fuer die Datei der Haeute
// Haeute auf Vorrat (Datei des Browsers): growPelt fragt zuerst hier. Ohne Datei bleibt alles beim Alten
AETHERIACORE_API void peltKeep(bool on);                       // ab jetzt jede gewachsene Haut merken
AETHERIACORE_API std::string peltFile();                       // alles Gemerkte als Datei
AETHERIACORE_API int peltOpen(const uint8_t* d, size_t n);     // Datei vorlegen; Zahl der Haeute, 0: beschaedigt
AETHERIACORE_API void peltOnce(bool on);                       // was ab jetzt gebraucht wird, braucht es nur einmal: gleich danach vergessen
AETHERIACORE_API size_t peltBytes();                           // was gerade bereitliegt
AETHERIACORE_API void peltDrop();                              // alles vergessen
struct Anatomy; struct Pelt; AETHERIACORE_API uint64_t peltKey(const Anatomy& a); bool peltAsk(const Anatomy& a, Pelt& out); void peltGive(const Anatomy& a, const Pelt& p);
void growNyxar(); void growAurelion();
} // namespace aether
