// Selenar: Kampfplatz. Steht erst, wenn Selenar.cpp einen Satz liefert (platz() fragt danach)
#include "Baukasten.h"

namespace aether {
bool selenarArena(ArenaDef& a) { return bau::platz(a, "selenar", bau::Ort::Steingarten); }
void selenarPlatz(World& w) { bau::platzBau(w, "selenar", bau::Ort::Steingarten); }
} // namespace aether
