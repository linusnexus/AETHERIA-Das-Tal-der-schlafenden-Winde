// Hungermond (Stufe 83, der grosse Krater im Mondgarten, Haupthueter). Der Mond selbst: eine Kugel aus Kratern, die in der Mitte aufreisst. Er steht auf vier Klauen im Krater und frisst den Platz stueckweise, jeder Biss bleibt als Loch. Lehrt, dem Maul zuzusehen: es geht auf, bevor er zubeisst
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* hungermondKit() { static const WKit k = [] { bau::Satz s{.id = "hungermond", .h = 34, .r = 4.4f, .hp = 1.22f, .flink = .98f, .elem = Elem::None, .haupt = true, .hover = 0, .arena = 48, .ruf = "Dem Hunger zuhören", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Die rechte Flut", .weit = .74f, .wucht = .84f, .folge = "gegen", .kette = .45f},
	{.art = Art::Gegen, .key = "gegen", .name = "Die linke Flut", .weit = .74f, .wucht = .84f, .folge = "hammer", .kette = .35f},
	{.art = Art::Hammer, .key = "hammer", .name = "Abgebissen", .weit = .56f, .wucht = .84f},
	{.art = Art::Stich, .key = "stich", .name = "Die Zunge", .weit = .80f, .wucht = .84f, .zahl = 2},
	{.art = Art::Stampf, .key = "stampf", .name = "Vier Klauen", .weit = .72f, .wucht = .84f},
	{.art = Art::Regen, .key = "regen", .name = "Ungeniessbar", .wucht = .84f, .zahl = 7},
	{.art = Art::Griff, .key = "griff", .name = "Der Sog", .weit = .80f, .wucht = .84f, .folge = "zoegern", .kette = .40f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Er rollt", .ab = 2, .wucht = .84f},
	{.art = Art::Sprung, .key = "sprung", .name = "Der Mond geht unter", .ab = 2, .weit = .66f, .wucht = .84f, .folge = "schwung", .kette = .45f},
	{.art = Art::Welle, .key = "welle", .name = "Springflut", .ab = 2, .wucht = .84f, .zahl = 3},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Er kaut noch", .ab = 2, .weit = .72f, .wucht = .84f},
	{.art = Art::Strahl, .key = "strahl", .name = "Was er gefressen hat", .ab = 3, .wucht = .84f},
	{.art = Art::Mauer, .key = "mauer", .name = "Der letzte Bissen", .ab = 3, .wucht = .84f},
	{.art = Art::Ruf, .key = "ruf", .name = "Leerer Himmel", .ab = 3, .wucht = .84f, .zahl = 7}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
