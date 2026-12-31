// Die acht Orte hinter den Portalen. Sie liegen im selben Raum wie die drei Welten, nur weit weg; Hoehe und Lage entscheiden, wo jemand ist.
// Jeder Ort hat eigene Netze (Vorsilbe im Namen), einen eigenen Rand und eine Tiefe, aus der man zurueckgeholt wird.
#pragma once
#include "Aether/Math.h"
#include <string>
#include <vector>

namespace aether {
enum class Fern : uint8_t { Kein, Sturm, Kristall, Stadt, Spiegel, Leere, Gerippe, Archiv, Mond, Count, Turm = Count, Riss /* aus einer Saat gewuerfelte Raeume hinter dem Nahtrahmen, siehe Riss.h; sonst wie der Turm */ /* Inneres des Turms der Winde (Turm.h): eigener Raum wie die acht, aber ohne Portal, Kartenblatt und Gebiet. Schleifen ueber die Orte mit Karte enden bei Count */ };
constexpr size_t kFernOrte = size_t(Fern::Riss) + 1; // so viele Plaetze braucht, wer je Ort etwas haelt
struct FernDef { const char* id; /* Vorsilbe der Netze */ V2 mid; float rand; /* ab hier drueckt Gegenwind zur Mitte */ float grund; /* darunter holt einen der Ort zurueck */ };
constexpr float kSturmZ = 640.f, kSturmMeer = 808.f; // Grenze zu Elysara, Hoehe des Wolkenmeers unter dem Ring
constexpr float kTurmY = 700.f, kRissX = 300.f; /* oestlich davon liegen auf derselben Hoehe die Risse */ constexpr V3 kTurmMid{0.f, 1000.f, 1000.f}; // auf der Hoehe des Sturmreichs, weit suedlich seines Rings: so passt der Turm in die Hoehen, die ein Paket kennt
constexpr int kReiseTurm = 200, kReiseTurmAb = 201, kReiseRiss = 202, kReiseRissAb = 203; // Player::reise: 0.. durch ein Portal, 100.. zurueck, 200 ins Stockwerk, 201 hinunter vor die Tuer
AETHERIACORE_API const FernDef& fernDef(Fern f);
constexpr float kMondY = -700.f, kSeiteY = 450.f; // der Mondgarten liegt gegenueber dem Turm auf derselben Hoehe; Gerippe (-y) und Archiv (+y) in der Tiefe beiderseits von Umbrael
inline Fern fernAt(V3 p) { return p.z > kSturmZ ? (p.y > kTurmY ? (p.x > kRissX ? Fern::Riss : Fern::Turm) : p.y < kMondY ? Fern::Mond : Fern::Sturm) : p.z < -1700.f ? Fern::Leere : p.z < -900.f ? Fern::Spiegel : p.z < -200.f && p.y < -kSeiteY ? Fern::Gerippe : p.z < -200.f && p.y > kSeiteY ? Fern::Archiv : p.z < -200.f && p.x > 430.f ? Fern::Kristall : p.z < -200.f && p.x < -130.f ? Fern::Stadt : Fern::Kein; }
inline bool fernInnen(Fern f) { return f >= Fern::Turm; } // Turm und Riss: ohne Karte, Gebiet und Tageslicht
constexpr float kFernSchwere = .42f; inline float fernSchwere(V3 p) { return fernAt(p) == Fern::Mond ? kFernSchwere : 1.f; } // Schwerkraft im Mondgarten; fuer Figuren, Wesen und Wuerfe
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
