// Halmar: Sturmlaeufer aus Knochen, Gras und Wind: vier Arme, die in Klingen enden, Grasmaehne, langer Schaedel
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> halmarLook(int i) { return aufrecht(i, {.wesen = Wesen::Sturm, .haut = Stoff::Stroh, .ruestung = Stoff::Knochen, .farbe = {.42f, .29f, .10f}, .zweite = {.62f, .55f, .42f}, .glut = {.30f, .72f, 1.f}, .kopf = Kopf::Schaedel, .horn = Horn::Ohren, .behang = {Behang::Federn, Behang::Fetzen, Behang::Dornen}, .saat = 19,
	.arme = 4, .breit = .85f, .buckel = .55f, .dick = .8f, .armlang = 1.3f, .rechts = Waffe::Sichelarm, .links = Waffe::Sichelarm, .schweif = true, .schlaff = .7f}); }
} // namespace aether
