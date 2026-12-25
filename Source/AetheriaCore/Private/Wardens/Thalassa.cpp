// Thalassa, die Herrin der Ebbe (Stufe 20, Gezeitentempel). Vier Arme aus Wasser, eine Krone aus Walknochen. Wellen und Regen, dazwischen lange Hiebe. Lehrt Springen im Takt der Flut
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* thalassaKit() { static const WKit k = [] { bau::Satz s{.id = "thalassa", .h = 20, .r = 3.2f, .hp = 1, .flink = .92f, .elem = Elem::Tide, .haupt = true, .arena = 34, .ruf = "Die Hand ins stille Becken legen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Brandung", .folge = "gegen", .kette = 0.6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Sog", .folge = "hammer", .kette = 0.4f},
	{.art = Art::Welle, .key = "welle", .name = "Flut", .zahl = 2},
	{.art = Art::Hammer, .key = "hammer", .name = "Wellenbruch"},
	{.art = Art::Stampf, .key = "stampf", .name = "Grundsee"},
	{.art = Art::Regen, .key = "regen", .name = "Tiefe Tropfen", .zahl = 6},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Ebbe", .folge = "welle", .kette = 0.4f},
	{.art = Art::Griff, .key = "griff", .name = "Strömung", .ab = 2, .folge = "hammer", .kette = 0.6f},
	{.art = Art::Strahl, .key = "strahl", .name = "Wasserader", .ab = 2},
	{.art = Art::Stich, .key = "stich", .name = "Dreizack der Tiefe", .ab = 2, .zahl = 3},
	{.art = Art::Mauer, .key = "mauer", .name = "Springflut", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Die ganze See", .ab = 3, .zahl = 7}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
