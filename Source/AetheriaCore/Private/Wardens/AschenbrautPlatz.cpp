// Aschenbraut: Kampfplatz (verbrannte Kapelle)
#include "Baukasten.h"

namespace aether { bool aschenbrautArena(ArenaDef& a) { return bau::platz(a, "aschenbraut", bau::Ort::Kapelle); } void aschenbrautPlatz(World& w) { bau::platzBau(w, "aschenbraut", bau::Ort::Kapelle); } }
