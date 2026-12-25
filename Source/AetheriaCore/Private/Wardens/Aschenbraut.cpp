// Die Aschenbraut (Stufe 52, verbrannte Kapelle). Schwebt, zoegert, greift dann mit vier Armen zugleich. Lehrt Geduld: ihr Schleier faellt immer spaeter, als man denkt
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* aschenbrautKit() { static const WKit k = [] { bau::Satz s{.id = "aschenbraut", .h = 7.5f, .r = 1.5f, .hp = .95f, .flink = 1.15f, .elem = Elem::Ember, .arena = 25, .ruf = "Das Brautlied zu Ende summen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Schleierhieb", .folge = "gegen", .kette = 0.7f},
	{.art = Art::Gegen, .key = "gegen", .name = "Schleppe", .folge = "stich", .kette = 0.45f},
	{.art = Art::Stich, .key = "stich", .name = "Ringfinger", .zahl = 3},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Vor dem Jawort", .tempo = 0.9f, .folge = "schwung", .kette = 0.45f},
	{.art = Art::Griff, .key = "griff", .name = "Der erste Tanz", .folge = "zoegern", .kette = 0.35f},
	{.art = Art::Salve, .key = "salve", .name = "Brennende Blüten", .zahl = 7},
	{.art = Art::Stampf, .key = "stampf", .name = "Asche zu Asche"},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Brautwalzer", .ab = 2, .zahl = 4},
	{.art = Art::Regen, .key = "regen", .name = "Die Gäste erheben sich", .ab = 2, .zahl = 7},
	{.art = Art::Sprung, .key = "sprung", .name = "Über die Schwelle", .ab = 2, .folge = "gegen", .kette = 0.4f},
	{.art = Art::Mauer, .key = "mauer", .name = "Nur am Altar ist Ruhe", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Die Kapelle brennt wieder", .ab = 3, .zahl = 7}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
