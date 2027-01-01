// Rauh und Reif (Stufe 42, gefrorener See). Einst zwei, jetzt ein Leib mit zwei Koepfen und je einem Sichelarm. Der eine schlaegt, der andere wartet. Lehrt, auf beide zu achten
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* reifKit() { static const WKit k = [] { bau::Satz s{.id = "reif", .h = 11, .r = 2.0f, .hp = 1.05f, .flink = 1.07f, .elem = Elem::Frost, .arena = 29, .ruf = "Über das Eis rufen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Rauhs Sichel", .folge = "schwung.2", .kette = 0.7f},
	{.art = Art::Schwung, .key = "schwung.2", .name = "Reifs Sichel", .tempo = 1.2f, .folge = "hammer", .kette = 0.45f},
	{.art = Art::Gegen, .key = "gegen", .name = "Beide zugleich", .wucht = .88f, .folge = "stich", .kette = 0.35f},
	{.art = Art::Stich, .key = "stich", .name = "Eisdorn", .zahl = 2},
	{.art = Art::Hammer, .key = "hammer", .name = "Doppelte Ernte", .wucht = .85f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Schlittern", .folge = "schwung", .kette = 0.45f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Einer wartet", .folge = "schwung.2", .kette = 0.5f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Eistanz", .ab = 2, .zahl = 4},
	{.art = Art::Welle, .key = "welle", .name = "Frostriss", .ab = 2, .zahl = 2},
	{.art = Art::Regen, .key = "regen", .name = "Zapfenfall", .ab = 2, .zahl = 7},
	{.art = Art::Sprung, .key = "sprung", .name = "Durch das Eis", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Weisse Nacht", .ab = 3, .zahl = 8}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
