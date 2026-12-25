// Zeigerstich (Stufe 57, Sonnenuhr). Uhrwerk auf acht Klingenbeinen, ueber ihm ein Uhrzeiger als Stachel. Lehrt, den Takt zu zaehlen: der Zeiger faellt immer spaeter, als man denkt
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* zeigerstichKit() { static const WKit k = [] { bau::Satz s{.id = "zeigerstich", .h = 15, .r = 3.0f, .hp = 1.1f, .flink = 1.15f, .elem = Elem::Light, .arena = 33, .ruf = "Den Schatten des Zeigers betreten", .zuege = {
	{.art = Art::Stich, .key = "stich", .name = "Sekundenstich", .zahl = 3, .folge = "schwung", .kette = 0.4f},
	{.art = Art::Schwung, .key = "schwung", .name = "Viertelschlag", .folge = "gegen", .kette = 0.65f},
	{.art = Art::Gegen, .key = "gegen", .name = "Rücklauf", .tempo = 1.15f, .folge = "zoegern", .kette = 0.3f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Fünf vor zwölf", .folge = "stich", .kette = 0.4f},
	{.art = Art::Stampf, .key = "stampf", .name = "Unruh", .weit = 0.8f},
	{.art = Art::Ansturm, .key = "ansturm", .name = "Ablauf", .folge = "schwung", .kette = 0.45f},
	{.art = Art::Salve, .key = "salve", .name = "Lose Zahnräder", .zahl = 7},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Aufgezogen", .ab = 2, .zahl = 4},
	{.art = Art::Hammer, .key = "hammer", .name = "Mittagsschlag", .ab = 2, .wucht = 1.15f},
	{.art = Art::Strahl, .key = "strahl", .name = "Brennender Schatten", .ab = 2},
	{.art = Art::Regen, .key = "regen", .name = "Stundenfall", .ab = 3, .zahl = 8},
	{.art = Art::Ruf, .key = "ruf", .name = "Zwölf auf einmal", .ab = 3, .zahl = 9}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
