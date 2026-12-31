// Tintenmaul: Kampfplatz. Steht erst, wenn Tintenmaul.cpp einen Satz liefert (platz() fragt danach)
#include "Baukasten.h"

namespace aether {
bool tintenmaulArena(ArenaDef& a) { return bau::platz(a, "tintenmaul", bau::Ort::Tintenmeer); }
void tintenmaulPlatz(World& w) { bau::platzBau(w, "tintenmaul", bau::Ort::Tintenmeer); }
} // namespace aether
