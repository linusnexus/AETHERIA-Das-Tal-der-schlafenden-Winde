// Trommler: Kampfplatz (Trommelpass)
#include "Baukasten.h"

namespace aether { bool trommlerArena(ArenaDef& a) { return bau::platz(a, "trommler", bau::Ort::Pass); } void trommlerPlatz(World& w) { bau::platzBau(w, "trommler", bau::Ort::Pass); } }
