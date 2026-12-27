// Ruestung am Koerper: was in der Tasche angelegt ist (Items.h), sieht man an der Figur.
// Es gibt keinen zweiten Speicher fuer das Aussehen: es folgt bei jedem Bild aus Pack::on. Darum stimmt es nach Anlegen, Ablegen, Laden und auch bei Mitspielern, deren Tasche im Abgleich ohnehin mitreist.
// Kennung eines Stuecks = Gear::def, «satz.<satz>.<kopf|brust|haende|beine>». wearDef() kennt sie, in wearDefs() stehen sie nicht: im Baukasten kann man sie nicht waehlen.
#pragma once
#include "Aether/Wear.h"

namespace aether {
struct Pack; struct Gear;
enum class ArmorWeight : uint8_t { Stoff, Leder, Platte };
struct ArmorLook { const char* set; ArmorWeight weight; bool crown /* Reif oder Kranz: das Haar bleibt frei */; Col main, second, trim; bool back = false /* Umhang, Fluegel, Scheibe am Ruecken: die Gleiterrolle weicht an den Gurt aus */; };
AETHERIACORE_API const std::vector<ArmorLook>& armorLooks();                    // Reihenfolge wie setDefs()
AETHERIACORE_API const WearDef* armorDef(const std::string& id);                // nullptr: kein Ruestungsstueck
AETHERIACORE_API bool gearPlain(const Gear& g);                                 // die vier Anfangsstuecke stehen fuer die Kleider aus dem Baukasten und ersetzen sie nicht
AETHERIACORE_API std::vector<Wearing> gearOn(const Pack* p, std::vector<Wearing> clothes); // Kleider der Figur, darueber die angelegte Ruestung. Ohne Tasche: nur die Kleider
AETHERIACORE_API bool gearBack(const std::vector<Wearing>& w);                  // traegt ein Bruststueck mit Rueckenschmuck
struct ArmorAura { float k = 0 /* 0 nichts, 1 ein ganzer Satz Himmelsgewebt */; Col c; }; AETHERIACORE_API ArmorAura armorAura(const std::vector<Wearing>& w); // Funken um Sagenhaftes und Himmelsgewebtes
AETHERIACORE_API uint64_t gearStamp(const Pack* p);                             // aendert sich mit dem, was man sieht, billig je Bild
} // namespace aether
