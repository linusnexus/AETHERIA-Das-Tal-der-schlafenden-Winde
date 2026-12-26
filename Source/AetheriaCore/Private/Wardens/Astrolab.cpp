// Astrolab (Stufe 68, Rand des Himmels, Haupthueter). Ein Himmelsuhrwerk, das nachgerechnet hat, dass es die Welt nicht mehr braucht. Langsam und genau: seine Planeten kommen immer wieder zurueck. Lehrt, Bahnen zu lesen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* astrolabKit() { static const WKit k = [] { bau::Satz s{.id = "astrolab", .h = 20, .r = 3.3f, .hp = 1.12f, .flink = .98f, .elem = Elem::Light, .haupt = true, .hover = .8f, .arena = 34, .ruf = "Den gefallenen Stern zurücklegen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Bahn des Mondes", .folge = "gegen", .kette = .7f},
	{.art = Art::Gegen, .key = "gegen", .name = "Rückläufig", .folge = "hammer", .kette = .5f},
	{.art = Art::Hammer, .key = "hammer", .name = "Untergang", .weit = .84f, .tempo = .95f, .folge = "stampf", .kette = .35f},
	{.art = Art::Stampf, .key = "stampf", .name = "Konjunktion", .weit = .8f},
	{.art = Art::Salve, .key = "salve", .name = "Wandelsterne", .zahl = 9},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Sonnenwende", .tempo = .95f, .folge = "schwung", .kette = .4f},
	{.art = Art::Stich, .key = "stich", .name = "Zeiger auf Norden", .zahl = 2},
	{.art = Art::Regen, .key = "regen", .name = "Sternfall", .ab = 2, .zahl = 9},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Alle Ringe", .ab = 2, .zahl = 5},
	{.art = Art::Griff, .key = "griff", .name = "Schwerkraft", .ab = 2, .folge = "stampf", .kette = .6f},
	{.art = Art::Strahl, .key = "strahl", .name = "Licht eines toten Sterns", .ab = 2},
	{.art = Art::Mauer, .key = "mauer", .name = "Finsternis", .ab = 3},
	{.art = Art::Welle, .key = "welle", .name = "Umlaufzeit", .ab = 3, .zahl = 4},
	{.art = Art::Ruf, .key = "ruf", .name = "Das letzte Sternbild", .ab = 3, .zahl = 12}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
