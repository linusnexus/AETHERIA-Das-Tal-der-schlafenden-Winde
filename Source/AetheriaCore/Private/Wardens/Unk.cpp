// Muhme Unk (Stufe 25, Laternenteich). Springt, zieht mit der Zunge heran, laesst Blasen steigen. Lehrt, die Landung zu lesen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* unkKit() { static const WKit k = [] { bau::Satz s{.id = "unk", .h = 9.5f, .r = 2.6f, .hp = 1.05f, .elem = Elem::Tide, .arena = 25, .ruf = "Eine Laterne ins Wasser setzen", .zuege = {
	{.art = Art::Griff, .key = "griff", .name = "Zunge", .folge = "hammer", .kette = .55f},
	{.art = Art::Hammer, .key = "hammer", .name = "Stockschlag", .folge = "schwung", .kette = .4f},
	{.art = Art::Schwung, .key = "schwung", .name = "Schöpfkelle", .folge = "zoegern", .kette = .3f},
	{.art = Art::Sprung, .key = "sprung", .name = "Unkensprung", .folge = "sprung.2", .kette = .6f},
	{.art = Art::Sprung, .key = "sprung.2", .name = "Und noch einer", .tempo = 1.2f, .folge = "stampf", .kette = .3f},
	{.art = Art::Stampf, .key = "stampf", .name = "Bauchwelle"},
	{.art = Art::Salve, .key = "salve", .name = "Laichblasen", .tempo = .85f, .zahl = 8},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Sie hält die Luft an", .ab = 2},
	{.art = Art::Welle, .key = "welle", .name = "Quakkonzert", .ab = 2, .zahl = 4},
	{.art = Art::Regen, .key = "regen", .name = "Fallende Laternen", .ab = 2, .zahl = 7},
	{.art = Art::Mauer, .key = "mauer", .name = "Unter der letzten Laterne", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Der Teich kocht", .ab = 3, .zahl = 5}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
