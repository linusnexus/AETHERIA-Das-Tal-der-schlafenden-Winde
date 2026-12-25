// Orun: Kampfplatz (Stundentempel)
#include "Baukasten.h"

namespace aether { bool orunArena(ArenaDef& a) { return bau::platz(a, "orun", bau::Ort::Stunden); } void orunPlatz(World& w) { bau::platzBau(w, "orun", bau::Ort::Stunden); } }
