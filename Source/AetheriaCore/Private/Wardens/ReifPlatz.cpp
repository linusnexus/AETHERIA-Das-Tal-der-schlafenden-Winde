// Reif: Kampfplatz (gefrorener See)
#include "Baukasten.h"

namespace aether { bool reifArena(ArenaDef& a) { return bau::platz(a, "reif", bau::Ort::See); } void reifPlatz(World& w) { bau::platzBau(w, "reif", bau::Ort::See); } }
