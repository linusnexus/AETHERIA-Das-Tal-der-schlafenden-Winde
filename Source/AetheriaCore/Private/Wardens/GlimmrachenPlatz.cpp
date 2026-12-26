// Glimmrachen: Kampfplatz (Nebelbucht)
#include "Baukasten.h"

namespace aether { bool glimmrachenArena(ArenaDef& a) { return bau::platz(a, "glimmrachen", bau::Ort::Wrack); } void glimmrachenPlatz(World& w) { bau::platzBau(w, "glimmrachen", bau::Ort::Wrack); } }
