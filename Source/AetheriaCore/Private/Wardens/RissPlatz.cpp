// Riss: Kampfplatz dort, wo der Faden riss. Steht erst, wenn das Gebiet hinter dem fuenften Portal gebaut ist
#include "Baukasten.h"

namespace aether {
bool rissArena(ArenaDef& a) { return bau::platz(a, "riss", bau::Ort::Leere); }
void rissPlatz(World& w) { bau::platzBau(w, "riss", bau::Ort::Leere); }
} // namespace aether
