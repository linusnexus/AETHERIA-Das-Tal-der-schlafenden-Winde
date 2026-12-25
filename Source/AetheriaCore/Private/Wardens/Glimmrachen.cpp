// Glimmrachen (Stufe 18, Nebelbucht). Fast nur Maul: er lockt mit der Laterne, zieht heran und beisst zu. Lehrt, dem Licht nicht zu trauen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* glimmrachenKit() { static const WKit k = [] { bau::Satz s{.id = "glimmrachen", .h = 9.5f, .r = 2.7f, .hp = 1.05f, .flink = .95f, .elem = Elem::Tide, .arena = 26, .ruf = "Dem Licht zuwinken", .zuege = {
	{.art = Art::Stich, .key = "stich", .name = "Zuschnappen", .folge = "schwung", .kette = .55f},
	{.art = Art::Schwung, .key = "schwung", .name = "Pranke", .folge = "gegen", .kette = .6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Andere Pranke", .folge = "hammer", .kette = .35f},
	{.art = Art::Hammer, .key = "hammer", .name = "Beide Fäuste"},
	{.art = Art::Griff, .key = "griff", .name = "Das Licht ruft", .folge = "stich", .kette = .4f},
	{.art = Art::Stampf, .key = "stampf", .name = "Bauchplatscher"},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Laterne aus", .ab = 2, .tempo = .92f},
	{.art = Art::Salve, .key = "salve", .name = "Irrlichter", .ab = 2, .tempo = .9f, .zahl = 7},
	{.art = Art::Sprung, .key = "sprung", .name = "Aus der Tiefe", .ab = 2},
	{.art = Art::Strahl, .key = "strahl", .name = "Leuchtfeuer", .ab = 3},
	{.art = Art::Mauer, .key = "mauer", .name = "Nur hier ist Licht", .ab = 3}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
