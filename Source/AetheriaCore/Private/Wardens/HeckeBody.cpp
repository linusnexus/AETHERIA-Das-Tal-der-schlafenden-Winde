// Hecke: Gaertner aus Hecke mit Riesenschere, die Maske aus Buchs geschnitten
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> heckeLook(int i) { return aufrecht(i, {.wesen = Wesen::Dorn, .haut = Stoff::Rinde, .ruestung = Stoff::Eisen, .farbe = {.055f, .115f, .035f}, .zweite = {.42f, .44f, .46f}, .glut = {.80f, 1.f, .50f}, .kopf = Kopf::Maske, .horn = Horn::Kranz, .behang = {Behang::Dornen, Behang::Fetzen, Behang::Platten}, .saat = 27,
	.arme = 2, .breit = 1.05f, .buckel = .5f, .dick = 1.05f, .armlang = 1.3f, .rechts = Waffe::Schere, .links = Waffe::Klaue, .kopfmass = 1.1f}); }
} // namespace aether
