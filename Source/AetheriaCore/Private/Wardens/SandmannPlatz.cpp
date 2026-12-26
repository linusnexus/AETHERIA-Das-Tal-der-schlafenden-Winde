// Sandmann: Kampfplatz (Oase)
#include "Baukasten.h"

namespace aether { bool sandmannArena(ArenaDef& a) { return bau::platz(a, "sandmann", bau::Ort::Oase); } void sandmannPlatz(World& w) { bau::platzBau(w, "sandmann", bau::Ort::Oase); } }
