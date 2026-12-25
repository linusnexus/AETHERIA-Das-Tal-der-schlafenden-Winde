// Hortulan: Kampfplatz (Kornkammer)
#include "Baukasten.h"

namespace aether { bool hortulanArena(ArenaDef& a) { return bau::platz(a, "hortulan", bau::Ort::Speicher); } void hortulanPlatz(World& w) { bau::platzBau(w, "hortulan", bau::Ort::Speicher); } }
