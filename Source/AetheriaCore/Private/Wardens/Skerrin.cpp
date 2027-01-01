// Skerrin, der Scherbenengel (Stufe 40, Gipfelnest). Gesichtslos, sechs Schwingen aus Glas. Schnell, hoch und praezise. Lehrt, den zweiten Schlag abzuwarten
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* skerrinKit() { static const WKit k = [] { bau::Satz s{.id = "skerrin", .h = 14, .r = 2.2f, .hp = 1.34f, .flink = 1.12f, .elem = Elem::Frost, .haupt = true, .hover = .8f, .arena = 32, .ruf = "Die Scherbe ins Licht halten", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Schwingenschnitt", .folge = "gegen", .kette = 0.65f},
	{.art = Art::Gegen, .key = "gegen", .name = "Spiegelhieb", .folge = "stich", .kette = 0.45f},
	{.art = Art::Stich, .key = "stich", .name = "Lichtlanze", .zahl = 2},
	{.art = Art::Salve, .key = "salve", .name = "Federn aus Glas", .zahl = 11},
	{.art = Art::Sprung, .key = "sprung", .name = "Sturz", .folge = "schwung", .kette = 0.4f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Atem anhalten", .wucht = 1.15f},
	{.art = Art::Regen, .key = "regen", .name = "Splitterwald", .ab = 2, .zahl = 7},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Sechs Schwingen", .ab = 2, .zahl = 4},
	{.art = Art::Strahl, .key = "strahl", .name = "Gebrochenes Licht", .ab = 2},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Gleitflug", .ab = 2, .folge = "sprung", .kette = 0.35f},
	{.art = Art::Mauer, .key = "mauer", .name = "Das Fenster", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Tausend Scherben", .ab = 3, .zahl = 9}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
