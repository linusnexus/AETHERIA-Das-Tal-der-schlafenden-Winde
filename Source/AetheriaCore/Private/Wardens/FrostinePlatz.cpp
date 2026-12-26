// Frostine: Kampfplatz (Eistheater)
#include "Baukasten.h"

namespace aether { bool frostineArena(ArenaDef& a) { return bau::platz(a, "frostine", bau::Ort::Theater); } void frostinePlatz(World& w) { bau::platzBau(w, "frostine", bau::Ort::Theater); } }
