// Vharok: Kampfplatz (Krater)
#include "Baukasten.h"

namespace aether { bool vharokArena(ArenaDef& a) { return bau::platz(a, "vharok", bau::Ort::Krater); } void vharokPlatz(World& w) { bau::platzBau(w, "vharok", bau::Ort::Krater); } }
