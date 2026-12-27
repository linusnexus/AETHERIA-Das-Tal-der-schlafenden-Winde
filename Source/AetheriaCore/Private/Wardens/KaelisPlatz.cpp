// Kaelis: Kampfplatz auf dem Sattelring
#include "Baukasten.h"

namespace aether { bool kaelisArena(ArenaDef& a) { return bau::platz(a, "kaelis", bau::Ort::Gewitter); } void kaelisPlatz(World& w) { bau::platzBau(w, "kaelis", bau::Ort::Gewitter); } }
