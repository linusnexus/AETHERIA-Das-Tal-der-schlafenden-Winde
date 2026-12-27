// Der Kantor (Stufe 66, Hohle Kathedrale, Feldboss). Jede Tonhoehe ein Zug: tief kommt langsam und breit, hoch schnell und schmal. Die Stille ist die Luecke
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* kantorKit() { static const WKit k = [] { bau::Satz s{.id = "kantor", .h = 17, .r = 2.9f, .hp = 1.08f, .flink = .98f, .elem = Elem::Light, .hover = .7f, .arena = 32, .ruf = "Einen falschen Ton singen", .zuege = {
	{.art = Art::Welle, .key = "welle", .name = "Grundton", .zahl = 3},
	{.art = Art::Stampf, .key = "stampf", .name = "Subbass"},
	{.art = Art::Schwung, .key = "schwung", .name = "Quinte", .folge = "gegen", .kette = .6f},
	{.art = Art::Gegen, .key = "gegen", .name = "Verminderte Terz", .folge = "stich", .kette = .4f},
	{.art = Art::Stich, .key = "stich", .name = "Taktstock"},
	{.art = Art::Salve, .key = "salve", .name = "Sechzehntel", .zahl = 9},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Generalpause", .wucht = 1.15f, .folge = "welle", .kette = .4f},
	{.art = Art::Strahl, .key = "strahl", .name = "Orgelpunkt", .ab = 2},
	{.art = Art::Hammer, .key = "hammer", .name = "Schlag auf die Eins", .ab = 2, .weit = .85f},
	{.art = Art::Griff, .key = "griff", .name = "Die Gemeinde erhebe sich", .ab = 2, .folge = "hammer", .kette = .45f},
	{.art = Art::Mauer, .key = "mauer", .name = "Kanon", .ab = 2},
	{.art = Art::Regen, .key = "regen", .name = "Fallende Pfeifen", .ab = 3, .zahl = 9},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Fuge", .ab = 3, .zahl = 5},
	{.art = Art::Ruf, .key = "ruf", .name = "Alle Register", .ab = 3, .zahl = 12}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
