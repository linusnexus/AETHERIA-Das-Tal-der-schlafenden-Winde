// Der Strohkoenig (Stufe 24, Haupthueter, Galgenhuegel). Zwei Sensen mit wechselnder Zahl von Schnitten, dazwischen haelt er still wie eine Vogelscheuche. Lehrt Geduld
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* strohkoenigKit() { static const WKit k = [] { bau::Satz s{.id = "strohkoenig", .h = 12, .r = 1.8f, .hp = 1.2f, .flink = 1.08f, .haupt = true, .arena = 27, .ruf = "Dem Strohkönig den Hut richten", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Erster Schnitt", .weit = 1.1f, .folge = "gegen", .kette = .7f},
	{.art = Art::Gegen, .key = "gegen", .name = "Zweiter Schnitt", .weit = 1.1f, .folge = "schwung.3", .kette = .4f},
	{.art = Art::Schwung, .key = "schwung.3", .name = "Dreifache Mahd", .weit = 1.05f, .tempo = 1.1f, .zahl = 3},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Vogelscheuche", .folge = "gegen", .kette = .5f},
	{.art = Art::Hammer, .key = "hammer", .name = "Garbenschlag", .zahl = 2},
	{.art = Art::Salve, .key = "salve", .name = "Krähen", .tempo = .9f, .zahl = 7},
	{.art = Art::Stampf, .key = "stampf", .name = "Dreschen"},
	{.art = Art::Sprung, .key = "sprung", .name = "Vom Kreuz gestiegen", .ab = 2, .folge = "schwung.3", .kette = .4f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Windrad", .ab = 2, .weit = 1.1f, .zahl = 4},
	{.art = Art::Mauer, .key = "mauer", .name = "Krähenmantel", .ab = 2},
	{.art = Art::Ruf, .key = "ruf", .name = "Letzte Ernte", .ab = 3, .zahl = 7},
	{.art = Art::Regen, .key = "regen", .name = "Krähen fallen", .ab = 3, .zahl = 8}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
