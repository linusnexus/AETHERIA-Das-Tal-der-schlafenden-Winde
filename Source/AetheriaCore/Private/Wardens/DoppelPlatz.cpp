// Doppel: Kampfplatz am gespiegelten Dorfplatz. Steht erst, wenn das Gebiet hinter dem fuenften Portal gebaut ist
#include "Baukasten.h"

namespace aether {
bool doppelArena(ArenaDef& a) { return bau::platz(a, "doppel", bau::Ort::Spiegel); }
void doppelPlatz(World& w) { bau::platzBau(w, "doppel", bau::Ort::Spiegel); }
} // namespace aether
