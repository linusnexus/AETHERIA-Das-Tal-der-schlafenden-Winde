// Meister Silber (Stufe 76, Spiegelwerkstatt, Feldboss). Klein fuer einen Hueter und der schnellste von allen: er kommt nie dort heraus, wo er hineingegangen ist. Jede Folge endet mit einer Pause, in der er sich im Spiegel ansieht
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* silberKit() { static const WKit k = [] { bau::Satz s{.id = "silber", .h = 4, .r = .95f, .hp = 1.02f, .flink = 1.36f, .elem = Elem::Light, .arena = 24, .ruf = "Einen Fingerabdruck auf dem Spiegel lassen", .zuege = {
	{.art = Art::Sprung, .key = "sprung", .name = "Durch den Rahmen", .folge = "schwung", .kette = .4f},
	{.art = Art::Schwung, .key = "schwung", .name = "Zuschnitt", .folge = "gegen", .kette = .6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Seitenverkehrt", .folge = "stich", .kette = .45f},
	{.art = Art::Stich, .key = "stich", .name = "Glasschneider", .zahl = 3},
	{.art = Art::Salve, .key = "salve", .name = "Verschnitt", .zahl = 11},
	{.art = Art::Stampf, .key = "stampf", .name = "Sieben Jahre Pech"},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Noch feucht", .folge = "ansturm", .kette = .35f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Von Rahmen zu Rahmen"},
	{.art = Art::Griff, .key = "griff", .name = "Bitte nicht anfassen", .ab = 2, .folge = "stampf", .kette = .4f},
	{.art = Art::Regen, .key = "regen", .name = "Scherbenregen", .ab = 2, .zahl = 10},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Spiegelsaal", .ab = 2, .zahl = 4},
	{.art = Art::Strahl, .key = "strahl", .name = "Blendung", .ab = 3},
	{.art = Art::Mauer, .key = "mauer", .name = "Die Galerie", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Tausend Meister", .ab = 3, .zahl = 12}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
