// Vharok, die Esse (Stufe 55, Krater, Haupthueter). Langsam, aber jeder Hammer hat einen Nachschlag, und der kommt nie im selben Takt
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* vharokKit() { static const WKit k = [] { bau::Satz s{.id = "vharok", .h = 15, .r = 3.0f, .hp = 1.15f, .flink = .95f, .elem = Elem::Ember, .haupt = true, .arena = 36, .ruf = "Dreimal auf den kalten Amboss schlagen", .zuege = {
	{.art = Art::Hammer, .key = "hammer", .name = "Erster Schlag", .folge = "hammer.2", .kette = 0.6f},
	{.art = Art::Hammer, .key = "hammer.2", .name = "Nachschlag", .tempo = 0.85f, .folge = "schwung", .kette = 0.4f},
	{.art = Art::Schwung, .key = "schwung", .name = "Zangenhieb", .folge = "gegen", .kette = 0.55f},
	{.art = Art::Gegen, .key = "gegen", .name = "Zurück ins Feuer"},
	{.art = Art::Stampf, .key = "stampf", .name = "Amboss", .weit = .8f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Das Eisen muss glühen", .tempo = 0.9f, .folge = "hammer", .kette = 0.4f},
	{.art = Art::Salve, .key = "salve", .name = "Funkenflug", .zahl = 7},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Rollender Berg", .ab = 2},
	{.art = Art::Griff, .key = "griff", .name = "In die Zange nehmen", .ab = 2, .folge = "hammer.2", .kette = 0.45f},
	{.art = Art::Welle, .key = "welle", .name = "Der Krater klingt", .ab = 2, .zahl = 3},
	{.art = Art::Strahl, .key = "strahl", .name = "Die Esse offen", .ab = 2},
	{.art = Art::Regen, .key = "regen", .name = "Glühende Rohlinge", .ab = 3, .zahl = 8},
	{.art = Art::Ruf, .key = "ruf", .name = "Neu geschmiedet", .ab = 3, .zahl = 8}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
