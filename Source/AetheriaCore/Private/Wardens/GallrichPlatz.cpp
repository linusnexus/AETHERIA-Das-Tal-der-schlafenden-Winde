// Gallrich: Kampfplatz. Steht erst, wenn Gallrich.cpp einen Satz liefert (platz() fragt danach)
#include "Baukasten.h"

namespace aether {
bool gallrichArena(ArenaDef& a) { return bau::platz(a, "gallrich", bau::Ort::Magen); }
void gallrichPlatz(World& w) { bau::platzBau(w, "gallrich", bau::Ort::Magen); }
} // namespace aether
