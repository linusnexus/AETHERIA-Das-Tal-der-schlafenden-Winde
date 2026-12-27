// Prismahydra: Kristallabgrund. Der Ort steht in w/portale (Fern::Kristall); ohne ihn liefert platz() falsch und es gibt keinen Kampfplatz
#include "Baukasten.h"

namespace aether {
bool prismahydraArena(ArenaDef& a) { return bau::platz(a, "prismahydra", bau::Ort::Kristall); }
void prismahydraPlatz(World& w) { bau::platzBau(w, "prismahydra", bau::Ort::Kristall); }
} // namespace aether
