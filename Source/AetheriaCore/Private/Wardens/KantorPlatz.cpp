// Der Kantor: Hohle Kathedrale in der umgedrehten Stadt. Ohne den Ort aus w/portale liefert platz() falsch und es gibt keinen Kampfplatz
#include "Baukasten.h"

namespace aether {
bool kantorArena(ArenaDef& a) { return bau::platz(a, "kantor", bau::Ort::Kathedrale); }
void kantorPlatz(World& w) { bau::platzBau(w, "kantor", bau::Ort::Kathedrale); }
} // namespace aether
