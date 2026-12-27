// Meister Silber: Werkstatt in der Spiegelwelt. Ohne den Ort aus w/portale liefert platz() falsch und es gibt keinen Kampfplatz
#include "Baukasten.h"

namespace aether {
bool silberArena(ArenaDef& a) { return bau::platz(a, "silber", bau::Ort::Spiegel); }
void silberPlatz(World& w) { bau::platzBau(w, "silber", bau::Ort::Spiegel); }
} // namespace aether
