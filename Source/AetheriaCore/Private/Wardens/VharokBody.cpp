// Vharok: Schmiedetitan aus Basalt und Eisen. Der Bauch ist die Esse, auf dem Ruecken rauchen die Kamine
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> vharokLook(int i) { return aufrecht(i, {.wesen = Wesen::Glut, .haut = Stoff::Schlacke, .ruestung = Stoff::Eisen, .farbe = ton(0x3c3836), .zweite = ton(0x7c746c), .glut = {1.f, .60f, .16f}, .kopf = Kopf::Helm, .horn = Horn::Stier, .behang = {Behang::Platten, Behang::Pfeifen, Behang::Ketten}, .saat = 55,
	.arme = 2, .breit = 1.5f, .buckel = .8f, .dick = 1.45f, .armlang = 1.3f, .rechts = Waffe::Hammer, .links = Waffe::Zange, .bauch = .8f, .kopfmass = .9f, .bauchart = 2}); }
} // namespace aether
