// Hortulan: Fressdaemon in gestohlener Ruestung, der Bauch ist das Maul
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> hortulanLook(int i) { return aufrecht(i, {.wesen = Wesen::Sand, .haut = Stoff::Fleisch, .ruestung = Stoff::Bronze, .farbe = {.30f, .17f, .085f}, .zweite = {.62f, .42f, .14f}, .glut = {1.f, .66f, .16f}, .kopf = Kopf::Helm, .horn = Horn::Stier, .behang = {Behang::Platten, Behang::Ketten, Behang::Fetzen}, .saat = 21,
	.arme = 2, .breit = 1.45f, .buckel = .35f, .dick = 1.4f, .armlang = 1.05f, .rechts = Waffe::Hammer, .links = Waffe::Klaue, .bauch = 1.f, .kopfmass = .8f, .bauchart = 2}); }
} // namespace aether
