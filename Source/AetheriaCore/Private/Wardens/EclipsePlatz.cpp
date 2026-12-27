// Eclipse: Kampfplatz ueber dem Riss. Steht erst, wenn das Gebiet hinter dem fuenften Portal gebaut ist
#include "Baukasten.h"

namespace aether {
bool eclipseArena(ArenaDef& a) { return bau::platz(a, "eclipse", bau::Ort::Leere); }
void eclipsePlatz(World& w) { bau::platzBau(w, "eclipse", bau::Ort::Leere); }
} // namespace aether
