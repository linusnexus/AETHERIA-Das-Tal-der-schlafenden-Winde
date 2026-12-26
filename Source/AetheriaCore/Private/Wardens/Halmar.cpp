// Halmar, der Sturmlaeufer (Stufe 19, offene Steppe). Schnell und nie lange am selben Ort: Klingen in Ketten, Schneisen quer durch das Gras. Lehrt Seitwaertsgehen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* halmarKit() { static const WKit k = [] { bau::Satz s{.id = "halmar", .h = 9, .r = 1.7f, .hp = 1, .flink = 1.2f, .elem = Elem::Storm, .arena = 27, .ruf = "Den Halmkreis betreten und pfeifen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Sensenhieb", .folge = "gegen", .kette = .75f},
	{.art = Art::Gegen, .key = "gegen", .name = "Gegen den Strich", .folge = "stich", .kette = .5f},
	{.art = Art::Stich, .key = "stich", .name = "Halmstich", .zahl = 2},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Schneise", .folge = "ansturm.2", .kette = .45f},
	{.art = Art::Stampf, .key = "stampf", .name = "Hufdonner"},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Windstille", .folge = "schwung", .kette = .4f},
	{.art = Art::Sprung, .key = "sprung", .name = "Fallwind", .ab = 2},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Wirbelwind", .ab = 2, .zahl = 4},
	{.art = Art::Ansturm, .key = "ansturm.2", .name = "Kehre", .ab = 2, .tempo = 1.25f, .folge = "sprung", .kette = .4f},
	{.art = Art::Ruf, .key = "ruf", .name = "Sturm über der Steppe", .ab = 3, .zahl = 5},
	{.art = Art::Regen, .key = "regen", .name = "Blitz im Gras", .ab = 3, .zahl = 6}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
