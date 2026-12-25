// Ysra, die Mutter der Dornen (Stufe 29, Rosenkessel). Frau in einer Riesenrose, Ranken als zweites Armpaar. Bleibt, wo sie ist, und holt sich, wer flieht. Lehrt, nie lange stehen zu bleiben
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* ysraKit() { static const WKit k = [] { bau::Satz s{.id = "ysra", .h = 17, .r = 3.0f, .hp = 1.05f, .flink = .95f, .elem = Elem::Thorn, .haupt = true, .arena = 32, .ruf = "Eine Rose brechen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Rankenhieb", .zahl = 2, .folge = "stich", .kette = 0.4f},
	{.art = Art::Stich, .key = "stich", .name = "Dornenspiess", .zahl = 2},
	{.art = Art::Regen, .key = "regen", .name = "Dornensaat", .zahl = 6},
	{.art = Art::Griff, .key = "griff", .name = "Umarmung", .folge = "hammer", .kette = 0.55f},
	{.art = Art::Hammer, .key = "hammer", .name = "Rosenfall", .weit = 1.1f},
	{.art = Art::Stampf, .key = "stampf", .name = "Wurzelkranz", .zahl = 2},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Knospe", .folge = "wirbel", .kette = 0.35f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Blütensturm", .ab = 2, .zahl = 4},
	{.art = Art::Salve, .key = "salve", .name = "Dornenregen", .ab = 2, .zahl = 9},
	{.art = Art::Welle, .key = "welle", .name = "Pollenring", .ab = 2, .zahl = 3},
	{.art = Art::Mauer, .key = "mauer", .name = "Rosenkessel", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Tausend Dornen", .ab = 3, .zahl = 8}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
