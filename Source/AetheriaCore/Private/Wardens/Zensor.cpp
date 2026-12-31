// Zensor (Stufe 54, der gestrichene Saal im Tintenarchiv. Ein schwarzer Balken, wo das Gesicht waere). Er schreitet und streicht: erst Zeilen, dann Boden, dann eine Fertigkeit (ArchivLeben.cpp, gestrichen)
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* zensorKit() { static const WKit k = [] { bau::Satz s{.id = "zensor", .h = 8, .r = 1.55f, .hp = 1.12f, .flink = 1.1f, .elem = Elem::None, .ruf = "Das gestrichene Wort laut lesen", .zuege = {
	{.art = Art::Zoegern, .key = "zoegern", .name = "Er liest noch zu Ende", .wucht = 1.08f, .folge = "schwung", .kette = .4f},
	{.art = Art::Schwung, .key = "schwung", .name = "Erste Streichung", .folge = "gegen", .kette = .6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Zweite Streichung", .folge = "stich", .kette = .4f},
	{.art = Art::Stich, .key = "stich", .name = "Randbemerkung", .zahl = 2},
	{.art = Art::Hammer, .key = "hammer", .name = "Siegel drauf"},
	{.art = Art::Stampf, .key = "stampf", .name = "Hier gibt es nichts zu sehen"},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Er schreitet ein"},
	{.art = Art::Salve, .key = "salve", .name = "Gestrichene Wörter", .ab = 2, .zahl = 8},
	{.art = Art::Regen, .key = "regen", .name = "Löcher im Text", .ab = 2, .weit = 1.12f, .zahl = 7},
	{.art = Art::Griff, .key = "griff", .name = "Beschlagnahmt", .ab = 2, .folge = "hammer", .kette = .45f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Der ganze Absatz", .ab = 2, .zahl = 4},
	{.art = Art::Welle, .key = "welle", .name = "Zeile um Zeile", .ab = 3, .zahl = 4},
	{.art = Art::Mauer, .key = "mauer", .name = "Nur ein Wort bleibt stehen", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Das Buch wird geschlossen", .ab = 3, .zahl = 12}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
