// Der Sandmann (Stufe 59, Oase). Lang, duerr, mit einer Sense aus Mondlicht und einem Sack voll Schlaf. Lehrt, nicht auf die Bewegung hereinzufallen: er zoegert, springt und zieht heran
#include "Baukasten.h"

namespace aether { using bau::Art;
const WKit* sandmannKit() { static const WKit k = [] { bau::Satz s{.id = "sandmann", .h = 10, .r = 1.8f, .hp = 1.12f, .flink = 1.25f, .hover = .8f, .arena = 28, .ruf = "Einen Augenblick die Lider schliessen", .zuege = {
	{.art = Art::Schwung, .key = "schwung", .name = "Lidschlag", .folge = "gegen", .kette = 0.65f},
	{.art = Art::Gegen, .key = "gegen", .name = "Halbschlaf", .tempo = 1.1f, .folge = "zoegern", .kette = 0.4f},
	{.art = Art::Zoegern, .key = "zoegern", .name = "Einnicken", .folge = "stich", .kette = 0.35f},
	{.art = Art::Stich, .key = "stich", .name = "Traumriss", .zahl = 2},
	{.art = Art::Salve, .key = "salve", .name = "Handvoll Sand", .zahl = 9},
	{.art = Art::Griff, .key = "griff", .name = "Komm schlafen", .folge = "schwung", .kette = 0.6f},
	{.art = Art::Sprung, .key = "sprung", .name = "Wachtraum", .folge = "gegen", .kette = 0.4f},
	{.art = Art::Regen, .key = "regen", .name = "Sand in den Augen", .ab = 2, .zahl = 7},
	{.art = Art::Wirbel, .key = "wirbel", .name = "Sandhose", .ab = 2, .zahl = 4},
	{.art = Art::Mauer, .key = "mauer", .name = "Tiefer Schlaf", .ab = 2},
	{.art = Art::Welle, .key = "welle", .name = "Dünenatem", .ab = 3, .zahl = 2},
	{.art = Art::Ruf, .key = "ruf", .name = "Nacht ohne Morgen", .ab = 3, .zahl = 9}}
	}; return bau::satz(s); }(); return &k; }
} // namespace aether
