// Leben: kleine Dinge, die zeigen, wer in einem Haus wohnt und was im Dorf gearbeitet wird. Werkzeug, Geschirr, Waesche, Kraeuter, Spielzeug, Bilder, Vorrat, draussen Zaeune, Karren, Holzstoesse, Leinen, Beete.
// Jedes Ding ist ein kurzer Bauteil mit eigenem Namen. Wo es steht, sagen die Listen in LebenOrte.inc (gefunden von Tests/tools/leben.cpp: nichts steht in einem Weg, vor einer Tuer oder in einem Moebel).
#pragma once
#include "Carve.h"

namespace aether::leben {
struct Stil { Col holz = hex(0x6a5038), hell = hex(0xa08058), tuch = hex(0x6f8a86), tuch2 = hex(0xb08a4a), ton = hex(0xa87a52), stein = hex(0x8a857c), halm = hex(0x93a34c); int gebiet = 0; /* Reihenfolge wie hamlets() */ };
const Stil& stil(int gebiet);
// Rahmen eines Dings: +X zeigt in den Raum (von der Wand weg), Y laeuft der Wand entlang, z = 0 ist der Boden. An der Wand haengende Dinge tragen ihre Hoehe selbst, Tischdinge stehen bei z = 0 auf der Platte
enum class Art : uint8_t { Wand, Boden, Tisch, Fleck /* flach, man geht darueber */, Hof };
struct Teil { const char* name; Art art; float hy, tief, lo, hi; /* Platzbedarf: halbe Breite, Tiefe, Hoehen */ void (*bau)(Kit&, const Stil&); bool fest = false; /* bekommt eine Kollision */ };
const std::vector<Teil>& teile(); const std::vector<Teil>& teileOrk(); /* Kleinzeug aus Glutzahn (LebenOrk.cpp) */ const std::vector<Teil>& teileElfen(); /* aus Hochlaub (LebenElfen.cpp) */ const Teil* teil(const std::string& name);
struct Ding { const char* name; V3 p; float grad; };                         // Platz im Rahmen des Hauses
struct Stube { const char *dorf, *haus; std::vector<Ding> dinge; };          // Einrichtung eines Hauses: wird zu HamletHouse::decor
struct Hof { const char *dorf, *name; V3 p; float grad; const char *id = "", *joint = nullptr; }; // Ding draussen: wird zu einem HamletItem
const std::vector<Stube>& stuben(); const std::vector<Hof>& hoefe();
void einrichten(HamletDef& H, int gebiet);                                   // haengt beides an ein Dorf, dazu den Rand des Platzes
void merkmal(HamletDef& H, int gebiet);                                      // Wahrzeichen und Marktbuden (Merkmale.cpp)
void talplatz(World& w);                                                      // Dorfplatz von Laerchenfall: Webermast, Faerberei, Rabatten, Mauern, Karren (LebenTal.cpp)
bool& kahl();                                                                // nur fuer Tests/tools/leben.cpp, vor dem ersten hamlets(): die Doerfer ohne diese Dinge
} // namespace aether::leben
