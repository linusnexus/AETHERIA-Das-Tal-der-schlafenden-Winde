// Siebenschnur (Stufe 38, ueber dem Grat). Sieben Drachen aus Papier und Schnur, zu einem Leib verknotet, fuenf Haelse noch frei. Lehrt, die Richtung zu lesen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* siebenschnurKit() { static const WKit k = [] { bau::Satz s{.id = "siebenschnur", .h = 15, .r = 3.0f, .hp = 1.05f, .flink = 1.05f, .elem = Elem::Storm, .haupt = true, .hover = 2.2f, .arena = 36, .ruf = "An der losen Schnur ziehen", .zuege = {
	{.art = Art::Stich, .key = "stich", .name = "Schnabelstoss", .zahl = 3},
	{.art = Art::Schwung, .key = "schwung", .name = "Schweifhieb", .folge = "gegen", .kette = 0.55f},
	{.art = Art::Gegen, .key = "gegen", .name = "Rückwind", .folge = "stich", .kette = 0.35f},
	{.art = Art::Salve, .key = "salve", .name = "Papierscharen", .zahl = 9},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Sturzflug", .folge = "ansturm.2", .kette = 0.4f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Gespannte Schnur"},
	{.art = Art::Strahl, .key = "strahl", .name = "Windschnitt", .ab = 2},
	{.art = Art::Ansturm, .key = "ansturm.2", .name = "Kehre", .ab = 2, .tempo = 1.2f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Verknotet", .ab = 2, .zahl = 4},
	{.art = Art::Griff, .key = "griff", .name = "Einholen", .ab = 2, .folge = "schwung", .kette = 0.5f},
	{.art = Art::Regen, .key = "regen", .name = "Schnurfall", .ab = 3, .zahl = 8},
	{.art = Art::Ruf, .key = "ruf", .name = "Sieben im Wind", .ab = 3, .zahl = 8}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
