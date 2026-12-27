// Der kopflose Koenig: Thronplatz der umgedrehten Stadt. Ohne den Ort aus w/portale liefert platz() falsch und es gibt keinen Kampfplatz
#include "Baukasten.h"

namespace aether {
bool koenigArena(ArenaDef& a) { return bau::platz(a, "koenig", bau::Ort::Thron); }
void koenigPlatz(World& w) { bau::platzBau(w, "koenig", bau::Ort::Thron); }
} // namespace aether
