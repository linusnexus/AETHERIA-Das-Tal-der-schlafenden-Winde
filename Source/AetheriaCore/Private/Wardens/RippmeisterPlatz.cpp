// Rippmeister: Kampfplatz. Steht erst, wenn Rippmeister.cpp einen Satz liefert (platz() fragt danach)
#include "Baukasten.h"

namespace aether {
bool rippmeisterArena(ArenaDef& a) { return bau::platz(a, "rippmeister", bau::Ort::Werkstatt); }
void rippmeisterPlatz(World& w) { bau::platzBau(w, "rippmeister", bau::Ort::Werkstatt); }
} // namespace aether
