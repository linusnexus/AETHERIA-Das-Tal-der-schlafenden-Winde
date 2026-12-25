// Firnvater (Stufe 47, Gletscherkessel). Frostriese mit einem Bart aus Eis, so alt wie der Gletscher. Lehrt Geduld: langsam, aber jeder Schlag bebt nach
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* firnvaterKit() { static const WKit k = [] { bau::Satz s{.id = "firnvater", .h = 24, .r = 3.8f, .hp = 1.1f, .flink = .85f, .elem = Elem::Frost, .haupt = true, .arena = 36, .ruf = "Den alten Atem wecken", .zuege = {
	{.art = Art::Hammer, .key = "hammer", .name = "Bergsturz", .weit = 0.82f, .folge = "welle", .kette = 0.35f},
	{.art = Art::Schwung, .key = "schwung", .name = "Gletscherzunge", .folge = "gegen", .kette = 0.5f},
	{.art = Art::Gegen, .key = "gegen", .name = "Rückzug des Eises", .folge = "stampf", .kette = 0.4f},
	{.art = Art::Stampf, .key = "stampf", .name = "Der Boden bricht", .weit = 0.64f},
	{.art = Art::Welle, .key = "welle", .name = "Spalte", .zahl = 2},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Tausend Winter", .folge = "hammer", .kette = 0.35f},
	{.art = Art::Regen, .key = "regen", .name = "Lawine", .zahl = 7},
	{.art = Art::Strahl, .key = "strahl", .name = "Firnatem", .ab = 2},
	{.art = Art::Salve, .key = "salve", .name = "Kalbendes Eis", .ab = 2, .zahl = 6},
	{.art = Art::Sprung, .key = "sprung", .name = "Bergwanderung", .ab = 2},
	{.art = Art::Mauer, .key = "mauer", .name = "Eiswand", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Die erste Kälte", .ab = 3, .zahl = 9}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
