// Orun, Hueter der letzten Stunde (Stufe 62, Stundentempel). Koloss ohne Gesicht, der Kopf eine Sanduhr, sechs Arme aus Uhrwerk. Lehrt Ausdauer: seine Ketten sind die laengsten der Wueste
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* orunKit() { static const WKit k = [] { bau::Satz s{.id = "orun", .h = 18, .r = 3.0f, .hp = 1.15f, .flink = 1.0f, .elem = Elem::Light, .haupt = true, .arena = 34, .ruf = "Die letzte Stunde schlagen lassen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Erste Stunde", .folge = "gegen", .kette = 0.75f},
	{.art = Art::Gegen, .key = "gegen", .name = "Zweite Stunde", .folge = "hammer", .kette = 0.6f},
	{.art = Art::Hammer, .key = "hammer", .name = "Dritte Stunde", .folge = "stampf", .kette = 0.35f},
	{.art = Art::Stampf, .key = "stampf", .name = "Pendelschritt", .weit = 0.76f},
	{.art = Art::Stich, .key = "stich", .name = "Zeigerstoss", .zahl = 3},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Angehaltene Zeit", .folge = "schwung", .kette = 0.5f},
	{.art = Art::Salve, .key = "salve", .name = "Splitter der Minuten", .zahl = 8},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Sechs Arme", .ab = 2, .zahl = 5},
	{.art = Art::Strahl, .key = "strahl", .name = "Blick der Mittagssonne", .ab = 2},
	{.art = Art::Regen, .key = "regen", .name = "Rieselnde Jahre", .ab = 2, .zahl = 8},
	{.art = Art::Griff, .key = "griff", .name = "Zurückgedreht", .ab = 2, .folge = "hammer", .kette = 0.6f},
	{.art = Art::Mauer, .key = "mauer", .name = "Stundenwand", .ab = 3},
	{.art = Art::Welle, .key = "welle", .name = "Dreizehn Schläge", .ab = 3, .zahl = 3},
	{.art = Art::Ruf, .key = "ruf", .name = "Die letzte Stunde", .ab = 3, .zahl = 10}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
