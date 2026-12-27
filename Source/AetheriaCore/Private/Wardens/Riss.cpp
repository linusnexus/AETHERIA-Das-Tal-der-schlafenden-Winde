// Riss (Stufe 84, dort, wo der Faden riss). Kein Wesen, sondern die Stelle, an der die Welt aufging, und was von drueben hereingreift. Trennt den Boden auf und naeht zu, wo man eben noch stand. Lehrt, den Haenden zuzusehen: sie sagen alles an
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* rissKit() { static const WKit k = [] { bau::Satz s{.id = "riss", .h = 30, .r = 4.0f, .hp = 1.2f, .flink = 1.f, .elem = Elem::None, .haupt = true, .hover = 0, .arena = 46, .ruf = "Den losen Faden aufheben", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Die rechte Hand", .weit = .80f, .wucht = .84f, .folge = "gegen", .kette = .45f},
	{.art = Art::Gegen, .key = "gegen", .name = "Die linke Hand", .weit = .80f, .wucht = .84f, .folge = "stich", .kette = .4f},
	{.art = Art::Hammer, .key = "hammer", .name = "Beide Fäuste", .weit = .58f, .wucht = .84f},
	{.art = Art::Stich, .key = "stich", .name = "Nadelstich", .weit = .85f, .wucht = .84f, .zahl = 3},
	{.art = Art::Stampf, .key = "stampf", .name = "Die Naht platzt", .weit = .74f, .wucht = .84f},
	{.art = Art::Salve, .key = "salve", .name = "Hundert Nadeln", .wucht = .84f, .zahl = 8},
	{.art = Art::Griff, .key = "griff", .name = "Komm herüber", .weit = .85f, .wucht = .84f, .folge = "stampf", .kette = .45f},
	{.art = Art::Welle, .key = "welle", .name = "Auftrennen", .ab = 2, .wucht = .84f, .zahl = 3},
	{.art = Art::Sprung, .key = "sprung", .name = "Zugenäht, aufgerissen", .ab = 2, .weit = .64f, .wucht = .84f, .folge = "schwung", .kette = .5f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Acht Arme", .ab = 2, .weit = .74f, .wucht = .84f},
	{.art = Art::Strahl, .key = "strahl", .name = "Der Blick von drüben", .ab = 3, .wucht = .84f},
	{.art = Art::Mauer, .key = "mauer", .name = "Das letzte Stück Welt", .ab = 3, .wucht = .84f},
	{.art = Art::Ruf, .key = "ruf", .name = "Alle Nähte offen", .ab = 3, .wucht = .84f, .zahl = 7}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
