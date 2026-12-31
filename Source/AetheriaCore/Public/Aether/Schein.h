// Widerschein einer Glut ausser Reichweite (Schlotmuendung): leuchtet wie jede Lampe, ist aber keine Laterne, Glutfalter fliegen nicht hin.
// Steht im Alphawert der Lampenfarbe, den sonst niemand liest: ein eigenes Feld in Light liesse jede Uebersetzung neu bauen.
#pragma once
#include "Aether/World.h"
namespace aether {
inline Col alsSchein(Col c) { c.a = -1; return c; }
inline bool nurSchein(const Light& l) { return l.c.a < 0; }
} // namespace aether
