// Astrolab: Kampfplatz am Rand des Himmels
#include "Baukasten.h"

namespace aether { bool astrolabArena(ArenaDef& a) { return bau::platz(a, "astrolab", bau::Ort::Sterne); } void astrolabPlatz(World& w) { bau::platzBau(w, "astrolab", bau::Ort::Sterne); } }
