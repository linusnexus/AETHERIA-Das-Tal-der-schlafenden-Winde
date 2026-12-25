// Siebenschnur: Kampfplatz (ueber dem Glasgrat)
#include "Baukasten.h"

namespace aether { bool siebenschnurArena(ArenaDef& a) { return bau::platz(a, "siebenschnur", bau::Ort::Gewitter); } void siebenschnurPlatz(World& w) { bau::platzBau(w, "siebenschnur", bau::Ort::Gewitter); } }
