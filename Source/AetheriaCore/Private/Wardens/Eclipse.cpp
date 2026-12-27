// Eclipse (Stufe 81, ueber dem Riss). Die schwarze Sonne, die uebrig blieb, als das Licht fortging. Lehrt den Blick auf den Rand: wo es hell aufreisst, schlaegt es ein. Vier Abschnitte, mit jedem wird der Himmel dunkler
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* eclipseKit() { static const WKit k = [] { bau::Satz s{.id = "eclipse", .h = 30, .r = 4.2f, .hp = 1.0f, .flink = .92f, .elem = Elem::None, .haupt = true, .hover = 1.2f, .arena = 46, .ruf = "In die schwarze Sonne sehen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Neumondsichel", .weit = .82f, .wucht = .88f, .folge = "gegen", .kette = .45f},
	{.art = Art::Gegen, .key = "gegen", .name = "Abnehmender Mond", .weit = .82f, .wucht = .88f, .folge = "stampf", .kette = .3f},
	{.art = Art::Hammer, .key = "hammer", .name = "Sonnensturz", .weit = .58f, .tempo = .93f, .wucht = .80f, .folge = "welle", .kette = .25f},
	{.art = Art::Stampf, .key = "stampf", .name = "Kernschatten", .weit = .74f, .tempo = .93f, .wucht = .80f},
	{.art = Art::Salve, .key = "salve", .name = "Sonnenflecken", .wucht = .88f, .zahl = 7},
	{.art = Art::Regen, .key = "regen", .name = "Gelöschte Sonnen", .wucht = .80f, .zahl = 6},
	{.art = Art::Welle, .key = "welle", .name = "Halbschatten", .wucht = .80f, .zahl = 2},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Korona", .ab = 2, .weit = .74f, .wucht = .85f, .folge = "hammer", .kette = .5f},
	{.art = Art::Strahl, .key = "strahl", .name = "Schwarzes Licht", .ab = 2, .wucht = .88f},
	{.art = Art::Griff, .key = "griff", .name = "Der Himmel zieht sich zu", .ab = 3, .weit = .85f, .wucht = .88f, .folge = "stampf", .kette = .3f},
	{.art = Art::Mauer, .key = "mauer", .name = "Totalität", .ab = 3, .wucht = .88f},
	{.art = Art::Sprung, .key = "sprung", .name = "Sonnenuntergang", .ab = 4, .weit = .62f, .wucht = .88f, .folge = "wirbel", .kette = .5f},
	{.art = Art::Ruf, .key = "ruf", .name = "Diamantring", .ab = 4, .wucht = .88f, .zahl = 9}}
	}; WKit q = bau::satz(s); q.phases = 4; return q; }(); return &k; }
} // namespace aether
