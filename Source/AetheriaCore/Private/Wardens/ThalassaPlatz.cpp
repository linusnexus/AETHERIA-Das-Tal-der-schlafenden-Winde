// Thalassa: Kampfplatz (Gezeitentempel)
#include "Baukasten.h"

namespace aether { bool thalassaArena(ArenaDef& a) { return bau::platz(a, "thalassa", bau::Ort::Tempel); } void thalassaPlatz(World& w) { bau::platzBau(w, "thalassa", bau::Ort::Tempel); } }
