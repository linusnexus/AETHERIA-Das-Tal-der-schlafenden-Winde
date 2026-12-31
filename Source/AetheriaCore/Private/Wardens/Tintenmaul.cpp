// Tintenmaul (Stufe 58, am Tintenmeer, Haupthueter). Mutter Tinte: alles, was angefangen und nie fertig geschrieben wurde, haengt an ihr. Sie laesst die Kinder zuerst zuschlagen und kommt dann selbst
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* tintenmaulKit() { static const WKit k = [] { bau::Satz s{.id = "tintenmaul", .h = 21, .r = 3.4f, .hp = 1.08f, .flink = .95f, .elem = Elem::Tide, .haupt = true, .ruf = "Einen Satz zu Ende sagen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Sie wischt die Seite ab", .folge = "gegen", .kette = .5f},
	{.art = Art::Gegen, .key = "gegen", .name = "Und wischt zurück", .folge = "hammer", .kette = .3f},
	{.art = Art::Hammer, .key = "hammer", .name = "Klecks", .weit = .82f},
	{.art = Art::Griff, .key = "griff", .name = "Alle meine Kinder", .folge = "schwung", .kette = .4f},
	{.art = Art::Stampf, .key = "stampf", .name = "Das Fass läuft über", .weit = .90f},
	{.art = Art::Salve, .key = "salve", .name = "Tropfen mit Augen", .zahl = 9},
	{.art = Art::Stich, .key = "stich", .name = "Die Feder ansetzen", .zahl = 2},
	{.art = Art::Regen, .key = "regen", .name = "Es tropft von der Decke", .ab = 2, .zahl = 8},
	{.art = Art::Strahl, .key = "strahl", .name = "Ein einziger langer Satz", .ab = 2, .zahl = 11},
	{.art = Art::Welle, .key = "welle", .name = "Drei Wellen, drei Entwürfe", .ab = 2, .zahl = 3},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Gedankenstrich", .ab = 2, .wucht = 1.05f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Alle Arme auf einmal", .ab = 3, .zahl = 4},
	{.art = Art::Mauer, .key = "mauer", .name = "Das Meer klappt zu", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Die nie fertig wurden", .ab = 3, .zahl = 14}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
