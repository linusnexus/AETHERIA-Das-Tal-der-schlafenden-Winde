// Der Heckenschneider (Stufe 27, verwachsener Garten). Die Schere oeffnet sich langsam und schliesst schnell. Schneidet den Garten in Bahnen. Lehrt, zwischen den Schnitten zu stehen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* heckeKit() { static const WKit k = [] { bau::Satz s{.id = "hecke", .h = 9.5f, .r = 1.8f, .hp = 1.1f, .flink = 1.08f, .elem = Elem::Thorn, .arena = 24, .ruf = "Einen Zweig abbrechen", .zuege = {
	{.art = Art::Stich, .key = "stich", .name = "Formschnitt", .zahl = 3},
	{.art = Art::Schwung, .key = "schwung", .name = "Kantenschnitt", .folge = "gegen", .kette = .65f},
	{.art = Art::Gegen, .key = "gegen", .name = "Rückschnitt", .folge = "stich", .kette = .45f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Die Schere steht offen", .weit = 1.1f, .wucht = 1.05f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Heckengang", .folge = "schwung", .kette = .4f},
	{.art = Art::Stampf, .key = "stampf", .name = "Wurzelstoss"},
	{.art = Art::Regen, .key = "regen", .name = "Setzlinge", .zahl = 5},
	{.art = Art::Strahl, .key = "strahl", .name = "Heckenwuchs", .ab = 2, .zahl = 10},
	{.art = Art::Hammer, .key = "hammer", .name = "Auf den Stock setzen", .ab = 2, .folge = "wirbel", .kette = .4f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Kugelbuchs", .ab = 2, .tempo = 1.05f},
	{.art = Art::Mauer, .key = "mauer", .name = "Laube", .ab = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Irrgarten", .ab = 3, .zahl = 6}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
