// Kaelis, die Sturmreiterin (Stufe 64, Gewitterring, Haupthueter). Lanzenreiterin, mit ihrem Wolkendaemon verwachsen. Immer in Bewegung: Sturzangriffe in Ketten, Blitze auf den, der stehen bleibt. Lehrt, unter ihr durchzugehen statt wegzulaufen
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* kaelisKit() { static const WKit k = [] { bau::Satz s{.id = "kaelis", .h = 14, .r = 2.8f, .hp = .95f, .flink = 1.0f, .elem = Elem::Storm, .haupt = true, .hover = 1.5f, .arena = 30, .ruf = "Die Lanze aus dem Amboss ziehen", .zuege = {
	{.art = Art::Stich, .key = "stich", .name = "Lanzenritt", .wucht = .8f, .zahl = 3, .folge = "schwung", .kette = .3f},
	{.art = Art::Schwung, .key = "schwung", .name = "Schwingenhieb", .folge = "gegen", .kette = .5f},
	{.art = Art::Gegen, .key = "gegen", .name = "Gegenwind", .folge = "ansturm", .kette = .3f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Durch die Reihen", .tempo = .88f, .wucht = .72f, .folge = "ansturm.2", .kette = .35f},
	{.art = Art::Stampf, .key = "stampf", .name = "Fallwind", .weit = .9f, .wucht = .9f, .folge = "stich", .kette = .3f},
	{.art = Art::Sprung, .key = "sprung", .name = "Sturz aus der Wolke", .wucht = .88f, .folge = "schwung", .kette = .35f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Auge des Sturms", .wucht = .8f, .folge = "stich", .kette = .4f},
	{.art = Art::Salve, .key = "salve", .name = "Kugelblitze", .zahl = 9},
	{.art = Art::Ansturm, .key = "ansturm.2", .name = "Kehrtwende", .ab = 2, .tempo = 1.f, .wucht = .72f, .folge = "sprung", .kette = .4f},
	{.art = Art::Regen, .key = "regen", .name = "Neun Einschläge", .ab = 2, .wucht = .78f, .zahl = 9},
	{.art = Art::Welle, .key = "welle", .name = "Donner", .ab = 2, .wucht = .85f, .zahl = 3},
	{.art = Art::Strahl, .key = "strahl", .name = "Der lange Blitz", .ab = 2},
	{.art = Art::Hammer, .key = "hammer", .name = "Lanze in den Fels", .ab = 3, .weit = .92f, .folge = "welle", .kette = .4f},
	{.art = Art::Ruf, .key = "ruf", .name = "Der Ring schliesst sich", .ab = 3, .zahl = 10}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
