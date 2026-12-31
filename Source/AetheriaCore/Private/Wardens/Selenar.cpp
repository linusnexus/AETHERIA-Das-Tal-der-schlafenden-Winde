// Selenar (Stufe 79, der Steingarten im Mondgarten, Feldboss). Der letzte Priester des Mondgartens, laengst zu Stein geworden, die Betenden sind in sein Gewand gewachsen. Sicheln aus Mondgestein kreisen um ihn. Er zieht die Schwere an und laesst sie los. Lehrt, die Sicheln zu lesen: ihre Bahn wird eng, bevor es schwer wird
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* selenarKit() { static const WKit k = [] { bau::Satz s{.id = "selenar", .h = 16, .r = 2.7f, .hp = 1.10f, .flink = 1.02f, .elem = Elem::Light, .hover = .5f, .arena = 32, .ruf = "Das steinerne Gebet zu Ende sprechen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Zunehmender Mond", .folge = "gegen", .kette = .55f},
	{.art = Art::Gegen, .key = "gegen", .name = "Abnehmender Mond", .folge = "zoegern", .kette = .30f},
	{.art = Art::Hammer, .key = "hammer", .name = "Mondsturz"},
	{.art = Art::Salve, .key = "salve", .name = "Neun Sicheln", .zahl = 9},
	{.art = Art::Griff, .key = "griff", .name = "Knie nieder", .folge = "stampf", .kette = .60f},
	{.art = Art::Stampf, .key = "stampf", .name = "Volle Schwere", .weit = .80f},
	{.art = Art::Regen, .key = "regen", .name = "Was oben hing", .zahl = 8},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Umlaufbahn", .ab = 2, .zahl = 4},
	{.art = Art::Sprung, .key = "sprung", .name = "Ohne Gewicht", .ab = 2, .folge = "schwung", .kette = .45f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Angehaltener Fall", .ab = 2},
	{.art = Art::Welle, .key = "welle", .name = "Drei Viertel", .ab = 2, .zahl = 3},
	{.art = Art::Strahl, .key = "strahl", .name = "Das offene Gesicht", .ab = 3},
	{.art = Art::Mauer, .key = "mauer", .name = "Neumond", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Vollmond", .ab = 3, .zahl = 12}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
