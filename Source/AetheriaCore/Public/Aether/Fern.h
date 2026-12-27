// Die fuenf Orte hinter den Portalen. Sie liegen im selben Raum wie die drei Welten, nur weit weg; Hoehe und Lage entscheiden, wo jemand ist.
// Jeder Ort hat eigene Netze (Vorsilbe im Namen), einen eigenen Rand und eine Tiefe, aus der man zurueckgeholt wird.
#pragma once
#include "Aether/Math.h"
#include <string>
#include <vector>

namespace aether {
enum class Fern : uint8_t { Kein, Sturm, Kristall, Stadt, Spiegel, Leere, Count };
struct FernDef { const char* id; /* Vorsilbe der Netze */ V2 mid; float rand; /* ab hier drueckt Gegenwind zur Mitte */ float grund; /* darunter holt einen der Ort zurueck */ };
constexpr float kSturmZ = 640.f, kSturmMeer = 808.f; // Grenze zu Elysara, Hoehe des Wolkenmeers unter dem Ring
AETHERIACORE_API const FernDef& fernDef(Fern f);
inline Fern fernAt(V3 p) { return p.z > kSturmZ ? Fern::Sturm : p.z < -1700.f ? Fern::Leere : p.z < -900.f ? Fern::Spiegel : p.z < -200.f && p.x > 430.f ? Fern::Kristall : p.z < -200.f && p.x < -130.f ? Fern::Stadt : Fern::Kein; }
AETHERIACORE_API Fern fernVon(const std::string& netz); // zu welchem Ort ein Netz gehoert, Kein: zu den drei Welten

// Kampfplaetze dort: Mitte auf dem Boden, Halbmesser der ebenen Flaeche, Richtung zum Ankommenden, Richtungen der Wege
struct FernPlatz { const char* id; const char* ort; /* Ortskennung der Karte */ V3 p; float r, yaw; std::vector<float> wege; };
AETHERIACORE_API const std::vector<FernPlatz>& fernPlaetze(); AETHERIACORE_API const FernPlatz* fernPlatz(const std::string& id);
AETHERIACORE_API const std::vector<V3>& fernWeg(Fern f); // begehbarer Weg vom Tor ueber alle Kampfplaetze
AETHERIACORE_API float grundlos(V3 p);          // darunter ist alles verloren, was faellt: Beute, Flaschen, wer nicht fliegt
AETHERIACORE_API const char* fernOrt(V3 p);             // Name der Stelle, nullptr: keine eigene
AETHERIACORE_API bool fernSicher(V3 p); // hier darf man nach einem Sturz wieder stehen: oben auf dem Ort, nicht auf einem Sims darunter
AETHERIACORE_API bool fernVerloren(V3 p); // steht auf einem Vorsprung unter dem Rand, von dem kein Weg hinauffuehrt: nach kurzer Zeit holt einen der Ort zurueck
} // namespace aether
