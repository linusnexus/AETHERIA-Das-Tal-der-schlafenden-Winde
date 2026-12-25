// Zeigerstich: Kampfplatz (Sonnenuhr)
#include "Baukasten.h"

namespace aether { bool zeigerstichArena(ArenaDef& a) { return bau::platz(a, "zeigerstich", bau::Ort::Uhr); } void zeigerstichPlatz(World& w) { bau::platzBau(w, "zeigerstich", bau::Ort::Uhr); } }
