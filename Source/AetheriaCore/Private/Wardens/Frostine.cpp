// Frostine, die letzte Taenzerin (Stufe 44, Eistheater). Klein, aber die Schnellste von allen: Pirouetten, Klingen, kaum eine Pause. Lehrt den Takt
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* frostineKit() { static const WKit k = [] { bau::Satz s{.id = "frostine", .h = 5, .r = 1.1f, .hp = 1.15f, .flink = 1.32f, .elem = Elem::Frost, .arena = 25, .ruf = "Allein im Theater klatschen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Arabeske", .folge = "gegen", .kette = 0.75f},
	{.art = Art::Gegen, .key = "gegen", .name = "Gegenschwung", .folge = "stich", .kette = 0.55f},
	{.art = Art::Stich, .key = "stich", .name = "Spitzentanz", .zahl = 3, .folge = "wirbel", .kette = 0.3f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Pirouette", .zahl = 3},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Schlittschuh", .folge = "ansturm.2", .kette = 0.5f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Angehaltener Atem", .folge = "schwung", .kette = 0.45f},
	{.art = Art::Sprung, .key = "sprung", .name = "Grand Jeté", .folge = "gegen", .kette = 0.4f},
	{.art = Art::Ansturm, .key = "ansturm.2", .name = "Kante", .ab = 2, .tempo = 1.2f},
	{.art = Art::Salve, .key = "salve", .name = "Splitterfächer", .ab = 2, .zahl = 8},
	{.art = Art::Stampf, .key = "stampf", .name = "Das Eis reisst", .ab = 2},
	{.art = Art::Mauer, .key = "mauer", .name = "Im Lichtkegel", .ab = 3},
	{.art = Art::Regen, .key = "regen", .name = "Kristallregen", .ab = 3, .zahl = 8},
	{.art = Art::Ruf, .key = "ruf", .name = "Letzter Vorhang", .ab = 3, .zahl = 7}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
