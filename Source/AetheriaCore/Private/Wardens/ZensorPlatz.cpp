// Zensor: Kampfplatz. Steht erst, wenn Zensor.cpp einen Satz liefert (platz() fragt danach)
#include "Baukasten.h"

namespace aether {
bool zensorArena(ArenaDef& a) { return bau::platz(a, "zensor", bau::Ort::Streichsaal); }
void zensorPlatz(World& w) { bau::platzBau(w, "zensor", bau::Ort::Streichsaal); }
} // namespace aether
