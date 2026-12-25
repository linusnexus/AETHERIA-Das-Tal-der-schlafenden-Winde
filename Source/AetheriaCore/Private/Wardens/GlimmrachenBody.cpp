// Glimmrachen: Tiefseedaemon, fast nur Rachen, auf zwei Riesenarmen. Die Laterne vor dem Maul luegt
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> glimmrachenLook(int i) { return aufrecht(i, {.wesen = Wesen::Flut, .haut = Stoff::Fleisch, .ruestung = Stoff::Knochen, .farbe = {.018f, .035f, .045f}, .zweite = {.55f, .55f, .46f}, .glut = {.25f, 1.f, .55f}, .kopf = Kopf::Rachen, .horn = Horn::Ohne, .behang = {Behang::Laternen, Behang::Fetzen, Behang::Dornen}, .saat = 18,
	.arme = 2, .beine = false, .breit = 1.35f, .buckel = 1.f, .dick = 1.4f, .armlang = 1.5f, .rechts = Waffe::Klaue, .links = Waffe::Klaue, .schweif = true, .kopfmass = 1.9f, .unten = 0}); }
} // namespace aether
