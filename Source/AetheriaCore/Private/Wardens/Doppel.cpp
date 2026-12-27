// Der Doppelgaenger (Stufe 78, gespiegelter Dorfplatz). So gross wie die Spielfigur, mit ihrer Waffe in der Hand. Er hat dieselben Zuege, nur schlaegt bei ihm der Spiegel mit. Lehrt, die eigenen Hiebe von vorn zu lesen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* doppelKit() { static const WKit k = [] { bau::Satz s{.id = "doppel", .h = 1.8f, .r = .55f, .hp = 1.6f, .flink = 1.18f, .elem = Elem::None, .haupt = true, .hover = 0, .arena = 24, .ruf = "In den Spiegel greifen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Dein erster Hieb", .weit = 1.25f, .zahl = 2, .folge = "hammer", .kette = .4f},
	{.art = Art::Gegen, .key = "gegen", .name = "Dein zweiter Hieb", .weit = 1.25f, .folge = "stich", .kette = .35f},
	{.art = Art::Hammer, .key = "hammer", .name = "Dein schwerer Hieb", .weit = 1.2f},
	{.art = Art::Stich, .key = "stich", .name = "Dein Stoss", .weit = 1.25f, .zahl = 3},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Dein Windsprung", .folge = "gegen", .kette = .4f},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Dein Wirbel", .weit = 1.3f},
	{.art = Art::Salve, .key = "salve", .name = "Splitter von dir", .zahl = 7},
	{.art = Art::Stampf, .key = "stampf", .name = "Der Boden bricht wie Glas", .ab = 2, .weit = 1.25f},
	{.art = Art::Sprung, .key = "sprung", .name = "Dein Fall", .ab = 2, .weit = 1.3f, .folge = "schwung", .kette = .4f},
	{.art = Art::Regen, .key = "regen", .name = "Du, immer wieder", .ab = 2, .zahl = 5},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Er wartet, wie du wartest", .ab = 3, .weit = 1.25f},
	{.art = Art::Ruf, .key = "ruf", .name = "Acht Spiegel, ein Hieb", .ab = 3, .zahl = 8},
	{.art = Art::Mauer, .key = "mauer", .name = "Hinter dem Glas", .ab = 3}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
