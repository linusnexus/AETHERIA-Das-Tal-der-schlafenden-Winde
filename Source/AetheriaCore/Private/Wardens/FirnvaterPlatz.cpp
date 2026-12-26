// Firnvater: Kampfplatz (Gletscherkessel)
#include "Baukasten.h"

namespace aether { bool firnvaterArena(ArenaDef& a) { return bau::platz(a, "firnvater", bau::Ort::Gletscher); } void firnvaterPlatz(World& w) { bau::platzBau(w, "firnvater", bau::Ort::Gletscher); } }
