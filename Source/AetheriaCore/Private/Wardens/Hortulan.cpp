// Graf Hortulan (Stufe 21, Kornkammer). Rollt, stopft, spuckt. Je hungriger, desto gieriger der Griff. Lehrt Springen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* hortulanKit() { static const WKit k = [] { bau::Satz s{.id = "hortulan", .h = 9, .r = 2.6f, .hp = .98f, .flink = .92f, .arena = 24, .ruf = "Am Riegel der Kornkammer rütteln", .zuege = {
	{.art = Art::Hammer, .key = "hammer", .name = "Das volle Mass", .folge = "schwung", .kette = .45f},
	{.art = Art::Schwung, .key = "schwung", .name = "Tafel abräumen", .zahl = 2, .folge = "stampf", .kette = .35f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Der Graf rollt", .tempo = .95f},
	{.art = Art::Stampf, .key = "stampf", .name = "Aufstossen", .zahl = 2},
	{.art = Art::Salve, .key = "salve", .name = "Erbrochene Beute", .zahl = 8},
	{.art = Art::Griff, .key = "griff", .name = "Nachschlag", .folge = "hammer", .kette = .5f},
	{.art = Art::Sprung, .key = "sprung", .name = "Plumps", .ab = 2, .weit = 1.15f, .folge = "ansturm", .kette = .4f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Tischgebet", .ab = 2},
	{.art = Art::Regen, .key = "regen", .name = "Kornsturz", .ab = 2, .zahl = 7},
	{.art = Art::Welle, .key = "welle", .name = "Magenknurren", .ab = 3, .zahl = 4},
	{.art = Art::Ruf, .key = "ruf", .name = "Der letzte Gang", .ab = 3}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
