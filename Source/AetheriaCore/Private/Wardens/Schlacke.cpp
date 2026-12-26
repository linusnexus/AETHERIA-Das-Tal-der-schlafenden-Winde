// Morr, der Schlackenwurm (Stufe 49, Glutsee). Taucht unter, kommt unter den Fuessen wieder hoch, walzt durch. Lehrt, nie stehen zu bleiben
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* schlackeKit() { static const WKit k = [] { bau::Satz s{.id = "schlacke", .h = 12, .r = 2.9f, .hp = 1.1f, .flink = .95f, .elem = Elem::Ember, .arena = 34, .ruf = "Einen Stein in den Glutsee werfen", .zuege = {
	{.art = Art::Stich, .key = "stich", .name = "Schlundstoss", .zahl = 2},
	{.art = Art::Schwung, .key = "schwung", .name = "Plattenhieb", .folge = "gegen", .kette = 0.6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Zurückgewälzt", .folge = "hammer", .kette = 0.4f},
	{.art = Art::Hammer, .key = "hammer", .name = "Fallender Leib"},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Eingeringelt", .tempo = .95f, .zahl = 3},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Schlackenwalze", .folge = "schwung", .kette = 0.4f},
	{.art = Art::Sprung, .key = "sprung", .name = "Aus dem Glutsee"},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Glut holen", .folge = "stich", .kette = 0.4f},
	{.art = Art::Salve, .key = "salve", .name = "Schlackenauswurf", .ab = 2, .zahl = 8},
	{.art = Art::Welle, .key = "welle", .name = "Beben im Kessel", .ab = 2, .zahl = 3},
	{.art = Art::Sprung, .key = "sprung.2", .name = "Noch einmal hinab", .ab = 2, .tempo = 1.15f, .folge = "ansturm", .kette = 0.35f},
	{.art = Art::Strahl, .key = "strahl", .name = "Weissglut", .ab = 3},
	{.art = Art::Regen, .key = "regen", .name = "Schlackenregen", .ab = 3, .zahl = 8},
	{.art = Art::Ruf, .key = "ruf", .name = "Alle, die er verschlang", .ab = 3, .zahl = 7}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
