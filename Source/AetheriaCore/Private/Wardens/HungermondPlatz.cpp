// Hungermond: Kampfplatz. Steht erst, wenn Hungermond.cpp einen Satz liefert (platz() fragt danach)
#include "Baukasten.h"

namespace aether {
bool hungermondArena(ArenaDef& a) { return bau::platz(a, "hungermond", bau::Ort::Mondkrater); }
void hungermondPlatz(World& w) { bau::platzBau(w, "hungermond", bau::Ort::Mondkrater); }
} // namespace aether
