// Der kopflose Koenig (Stufe 74, Thronplatz, Haupthueter). Ein Ritterduell: Gruss, drei Hiebe, Luecke. Ab dem zweiten Abschnitt schlaegt sein Hof mit, immer im selben Takt wie er
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* koenigKit() { static const WKit k = [] { bau::Satz s{.id = "koenig", .h = 6, .r = 1.25f, .hp = 1.04f, .flink = 1.17f, .elem = Elem::Light, .haupt = true, .arena = 27, .ruf = "Sich vor den leeren Thron stellen", .zuege = {
	{.art = Art::Zoegern, .key = "zoegern", .name = "Gruss vor dem Duell", .folge = "schwung", .kette = .35f},
	{.art = Art::Schwung, .key = "schwung", .name = "Erster Gang", .folge = "gegen", .kette = .55f},
	{.art = Art::Gegen, .key = "gegen", .name = "Zweiter Gang", .folge = "stich", .kette = .45f},
	{.art = Art::Stich, .key = "stich", .name = "Der dritte sticht", .zahl = 2},
	{.art = Art::Hammer, .key = "hammer", .name = "Ritterschlag"},
	{.art = Art::Stampf, .key = "stampf", .name = "Kniet nicht"},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Lanzenritt ohne Pferd"},
	{.art = Art::Salve, .key = "salve", .name = "Die Klingen des Hofs", .ab = 2, .zahl = 9},
	{.art = Art::Griff, .key = "griff", .name = "Audienz", .ab = 2, .folge = "hammer", .kette = .4f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Hoftanz", .ab = 2, .zahl = 4},
	{.art = Art::Sprung, .key = "sprung", .name = "Vom Thron herab", .ab = 2, .folge = "schwung", .kette = .35f},
	{.art = Art::Regen, .key = "regen", .name = "Sie legen die Schwerter nieder", .ab = 3, .zahl = 9},
	{.art = Art::Welle, .key = "welle", .name = "Tafelrunde", .ab = 3, .zahl = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Sein ganzer Hof", .ab = 3, .zahl = 12}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
