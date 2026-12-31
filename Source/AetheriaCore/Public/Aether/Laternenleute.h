// Hochlaub: wer im Lichterzug eine Laterne traegt. Ort und Gang rechnet Hamlets/Lichterzug.cpp, die Gestalt Hamlets/Laternenleute.cpp.
#pragma once
#include "Aether/Lichterzug.h"

namespace aether {
struct Traeger { V3 p; float yaw = 0, tempo = 0 /* m/s, 0: steht am Kreis */, gang = 0 /* Schrittwinkel */; int art = 0 /* 3: ein Kind */; uint32_t id = 0; };
AETHERIACORE_API std::vector<Traeger> laternenleute(const Game& g, const Lichterzug& z); // leer, solange keine Welle laeuft
V3 lichterMitte();           // Mitte der Lichtung, Welt
struct NahesGlas { Xf x; float s = 1; }; std::vector<NahesGlas>& nahesGlas(); // Laternen, deren Glas in diesem Bild zu zeichnen ist: setzt die Buehne, zeichnet Lichterzug::bau
const Geo& laternenGlas(); const Geo& laterneFern(int art, bool gelb, bool weit); // Gestalt ab kLaterneNah, weit: ab kLaterneWeit
constexpr float kLaterneNah = 14, kLaterneWeit = 26; bool laterneWarm(uint32_t id); // Flammenlicht oder gruenes Leuchten
} // namespace aether
