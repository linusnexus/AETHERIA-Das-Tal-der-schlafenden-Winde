// Gallrich, der Untermieter (Stufe 34, im Magen des Himmelswals). Ein Leichenfuerst, der sich im Wal fettgefressen hat: Haken an der Kette, eine Walrippe als Keule, Saeure aus dem Bauch.
// Langsam und weit: wer nah bleibt, bekommt den Bauch, wer weit weg steht, den Haken. Gute Antwort ist fast immer schraeg an ihm vorbei
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* gallrichKit() { static const WKit k = [] { bau::Satz s{.id = "gallrich", .h = 15, .r = 3.2f, .hp = 1.12f, .flink = .92f, .elem = Elem::Tide, .arena = 30, .ruf = "Gegen die Magenwand klopfen", .zuege = {
	{.art = Art::Griff, .key = "griff", .name = "Der Haken holt dich zu Tisch", .folge = "hammer", .kette = .55f},
	{.art = Art::Hammer, .key = "hammer", .name = "Rippe auf Rippe", .weit = .9f, .folge = "schwung", .kette = .4f},
	{.art = Art::Schwung, .key = "schwung", .name = "Die Keule wischt den Tisch ab", .tempo = .92f, .folge = "gegen", .kette = .45f},
	{.art = Art::Gegen, .key = "gegen", .name = "Und wieder zurück"},
	{.art = Art::Stampf, .key = "stampf", .name = "Bauchplatscher", .weit = .78f},
	{.art = Art::Salve, .key = "salve", .name = "Er spuckt Galle", .tempo = .85f, .zahl = 7},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Er überlegt, wo er anfängt", .folge = "stampf", .kette = .35f},
	{.art = Art::Regen, .key = "regen", .name = "Es tropft von der Decke", .ab = 2, .zahl = 8},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Die Kette kreist", .ab = 2, .zahl = 4},
	{.art = Art::Strahl, .key = "strahl", .name = "Alles kommt wieder hoch", .ab = 2, .zahl = 10},
	{.art = Art::Hammer, .key = "hammer.2", .name = "Dreimal auf den Tisch", .ab = 2, .weit = .85f, .zahl = 3},
	{.art = Art::Sprung, .key = "sprung", .name = "Er lässt sich fallen", .ab = 3, .tempo = .92f, .folge = "stampf", .kette = .35f},
	{.art = Art::Mauer, .key = "mauer", .name = "Der Magen füllt sich", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Mietschuld", .ab = 3, .zahl = 6}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
