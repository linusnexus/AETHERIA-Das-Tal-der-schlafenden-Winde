// Donnerbauch (Stufe 36, Trommelpass). Bergriese, dessen Bauch eine Trommel ist. Alles kommt im Takt: zwei kurz, einer lang. Lehrt Zuhoeren
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* trommlerKit() { static const WKit k = [] { bau::Satz s{.id = "trommler", .h = 18, .r = 3.4f, .hp = 1.1f, .flink = .9f, .elem = Elem::Storm, .haupt = true, .arena = 33, .ruf = "Dreimal auf den Fels klopfen", .zuege = {
	{.art = Art::Hammer, .key = "hammer", .name = "Schlegel", .folge = "hammer.2", .kette = 0.55f},
	{.art = Art::Hammer, .key = "hammer.2", .name = "Gegenschlag", .tempo = 1.25f, .folge = "stampf", .kette = 0.4f},
	{.art = Art::Stampf, .key = "stampf", .name = "Bergtritt", .zahl = 3},
	{.art = Art::Schwung, .key = "schwung", .name = "Paukenschwung", .zahl = 2},
	{.art = Art::Welle, .key = "welle", .name = "Trommelwirbel", .zahl = 3},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Die Pause", .wucht = 1.15f, .folge = "hammer", .kette = 0.4f},
	{.art = Art::Sprung, .key = "sprung", .name = "Steinschlag", .ab = 2},
	{.art = Art::Regen, .key = "regen", .name = "Blitzschlag", .ab = 2, .zahl = 6},
	{.art = Art::Strahl, .key = "strahl", .name = "Donnerrolle", .ab = 2},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Kreistanz", .ab = 2, .zahl = 4},
	{.art = Art::Mauer, .key = "mauer", .name = "Stille im Takt", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Das Gewitter", .ab = 3, .zahl = 8}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
