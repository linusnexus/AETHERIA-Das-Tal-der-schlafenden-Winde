// Unk: Kampfplatz (Laternenteich)
#include "Baukasten.h"

namespace aether { bool unkArena(ArenaDef& a) { return bau::platz(a, "unk", bau::Ort::Teich); } void unkPlatz(World& w) { bau::platzBau(w, "unk", bau::Ort::Teich); } }
