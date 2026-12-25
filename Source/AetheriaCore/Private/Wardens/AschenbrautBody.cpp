// Aschenbraut: Schwebende Braut aus Asche und Elfenbein, der Schleier brennt. Zwei ihrer vier Arme gehoerten dem Braeutigam
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> aschenbrautLook(int i) { return aufrecht(i, {.wesen = Wesen::Glut, .haut = Stoff::Knochen, .ruestung = Stoff::Tuch, .farbe = ton(0x4a4442), .zweite = ton(0xc8bda6), .glut = {1.f, .58f, .18f}, .kopf = Kopf::Kapuze, .horn = Horn::Kranz, .behang = {Behang::Fetzen, Behang::Ketten, Behang::Laternen}, .saat = 52,
	.arme = 4, .beine = false, .breit = .9f, .buckel = .3f, .dick = .75f, .armlang = 1.4f, .rechts = Waffe::Klaue, .links = Waffe::Klaue, .unten = 0, .schlaff = .85f}); }
} // namespace aether
