// Hecke: Kampfplatz (verwachsener Garten)
#include "Baukasten.h"

namespace aether { bool heckeArena(ArenaDef& a) { return bau::platz(a, "hecke", bau::Ort::Garten); } void heckePlatz(World& w) { bau::platzBau(w, "hecke", bau::Ort::Garten); } }
