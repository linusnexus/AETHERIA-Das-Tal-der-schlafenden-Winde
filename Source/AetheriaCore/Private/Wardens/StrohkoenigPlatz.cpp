// Strohkoenig: Kampfplatz (Galgenhuegel)
#include "Baukasten.h"

namespace aether { bool strohkoenigArena(ArenaDef& a) { return bau::platz(a, "strohkoenig", bau::Ort::Acker); } void strohkoenigPlatz(World& w) { bau::platzBau(w, "strohkoenig", bau::Ort::Acker); } }
