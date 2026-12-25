// Frostine: Taenzerin aus Klareis, duerr und lang, statt Haenden Klingen, das Gesicht eine gesprungene Maske
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> frostineLook(int i) { return aufrecht(i, {.wesen = Wesen::Frost, .haut = Stoff::Eis, .ruestung = Stoff::Glas, .farbe = ton(0x6c8cb4), .zweite = ton(0x24304e), .glut = {.55f, .84f, 1.f}, .kopf = Kopf::Maske, .horn = Horn::Kranz, .behang = {Behang::Eiszapfen, Behang::Fetzen, Behang::Kristalle}, .saat = 44,
	.arme = 4, .breit = .85f, .buckel = .1f, .dick = .7f, .armlang = 1.35f, .rechts = Waffe::Schwert, .links = Waffe::Schwert, .kopfmass = .95f, .schlaff = .7f}); }
} // namespace aether
