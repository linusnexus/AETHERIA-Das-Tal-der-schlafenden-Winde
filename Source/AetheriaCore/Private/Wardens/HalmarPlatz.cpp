// Halmar: Kampfplatz (offene Steppe)
#include "Baukasten.h"

namespace aether { bool halmarArena(ArenaDef& a) { return bau::platz(a, "halmar", bau::Ort::Steppe); } void halmarPlatz(World& w) { bau::platzBau(w, "halmar", bau::Ort::Steppe); } }
