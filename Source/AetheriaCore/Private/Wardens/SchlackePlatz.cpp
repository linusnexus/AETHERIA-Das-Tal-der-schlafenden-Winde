// Schlacke: Kampfplatz (Glutsee)
#include "Baukasten.h"

namespace aether { bool schlackeArena(ArenaDef& a) { return bau::platz(a, "schlacke", bau::Ort::Glutsee); } void schlackePlatz(World& w) { bau::platzBau(w, "schlacke", bau::Ort::Glutsee); } }
