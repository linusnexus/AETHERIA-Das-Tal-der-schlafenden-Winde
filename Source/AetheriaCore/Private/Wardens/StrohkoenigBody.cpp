// Strohkoenig: Vogelscheuche mit zwei Sensen. Unter der Krone ist nichts, und die Kraehen sind sein Mantel
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> strohkoenigLook(int i) { return aufrecht(i, {.wesen = Wesen::Stroh, .haut = Stoff::Stroh, .ruestung = Stoff::Tuch, .farbe = {.48f, .33f, .11f}, .zweite = {.022f, .022f, .032f}, .glut = {.28f, .48f, 1.f}, .kopf = Kopf::Krone, .horn = Horn::Ohne, .behang = {Behang::Federn, Behang::Fetzen, Behang::Schaedel}, .saat = 24,
	.arme = 2, .beine = false, .breit = 1.1f, .buckel = .25f, .dick = .75f, .armlang = 1.35f, .rechts = Waffe::Sense, .links = Waffe::Sense, .unten = 0, .schlaff = .8f}); }
} // namespace aether
