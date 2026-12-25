// Unk: Sumpfhexe, aufgequollen, mit Laternen im Rueckenfleisch
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> unkLook(int i) { return aufrecht(i, {.wesen = Wesen::Flut, .haut = Stoff::Fleisch, .ruestung = Stoff::Rinde, .farbe = {.13f, .17f, .055f}, .zweite = {.30f, .22f, .11f}, .glut = {1.f, .74f, .22f}, .kopf = Kopf::Kapuze, .horn = Horn::Geweih, .behang = {Behang::Laternen, Behang::Fetzen, Behang::Schaedel}, .saat = 25,
	.arme = 2, .breit = 1.3f, .buckel = 1.f, .dick = 1.25f, .armlang = 1.25f, .rechts = Waffe::Stab, .links = Waffe::Klaue, .bauch = .8f, .kopfmass = 1.2f, .bauchart = 0}); }
} // namespace aether
