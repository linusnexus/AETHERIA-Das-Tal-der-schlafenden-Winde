// Ysra: Kampfplatz (Rosenkessel)
#include "Baukasten.h"

namespace aether { bool ysraArena(ArenaDef& a) { return bau::platz(a, "ysra", bau::Ort::Rosen); } void ysraPlatz(World& w) { bau::platzBau(w, "ysra", bau::Ort::Rosen); } }
