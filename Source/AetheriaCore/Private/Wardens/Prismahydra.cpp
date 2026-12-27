// Prismahydra (Stufe 70, Kristallabgrund, Haupthueter). Fuenf Haelse, fuenf Farben, jeder Kopf hat seinen eigenen Strahl. Der Strahl kommt von Anfang an: wer unter die Haelse laeuft, steht im toten Winkel
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* prismahydraKit() { static const WKit k = [] { bau::Satz s{.id = "prismahydra", .h = 22, .r = 3.8f, .hp = 1.12f, .flink = .95f, .elem = Elem::Light, .haupt = true, .arena = 36, .ruf = "Licht in den Abgrund fallen lassen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Der Gelbe zuerst", .folge = "gegen", .kette = .6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Dann der Grüne", .folge = "stich", .kette = .45f},
	{.art = Art::Stich, .key = "stich", .name = "Drei beissen zugleich", .zahl = 2},
	{.art = Art::Stampf, .key = "stampf", .name = "Der Abgrund wächst"},
	{.art = Art::Salve, .key = "salve", .name = "Farbsplitter", .zahl = 10},
	{.art = Art::Strahl, .key = "strahl", .name = "Fünf Farben"},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Alle holen Luft", .wucht = 1.1f, .folge = "stampf", .kette = .4f},
	{.art = Art::Griff, .key = "griff", .name = "Blau sagt: bleib", .ab = 2, .folge = "hammer", .kette = .45f},
	{.art = Art::Hammer, .key = "hammer", .name = "Rot sagt: geh", .ab = 2, .weit = .8f},
	{.art = Art::Regen, .key = "regen", .name = "Es regnet Kanten", .ab = 2, .zahl = 9},
	{.art = Art::Welle, .key = "welle", .name = "Brechung", .ab = 2, .zahl = 4},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Kaleidoskop", .ab = 3, .zahl = 5},
	{.art = Art::Mauer, .key = "mauer", .name = "Prismenwand", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Nur noch Licht", .ab = 3, .zahl = 12}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
