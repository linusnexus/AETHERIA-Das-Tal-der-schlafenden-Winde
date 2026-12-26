// Skerrin: Kampfplatz (Gipfelnest)
#include "Baukasten.h"

namespace aether { bool skerrinArena(ArenaDef& a) { return bau::platz(a, "skerrin", bau::Ort::Gipfel); } void skerrinPlatz(World& w) { bau::platzBau(w, "skerrin", bau::Ort::Gipfel); } }
