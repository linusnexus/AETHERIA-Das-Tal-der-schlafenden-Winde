// Firnvater: Gletscherblau und Fels, ein Bart aus Zapfen bis auf die Brust, Stierhoerner, ein Hammer aus Findling
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> firnvaterLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Frost; q.haut = Stoff::Eis; q.ruestung = Stoff::Stein; q.farbe = ton(0x5f8ca8); q.zweite = ton(0x4a5058); q.glut = {.55f, .86f, 1.f}; q.kopf = Kopf::Schaedel; q.horn = Horn::Stier; q.behang = {Behang::Platten, Behang::Eiszapfen, Behang::Kristalle}; q.saat = 47; q.arme = 2; q.beine = true; q.breit = 1.32f; q.buckel = .62f; q.dick = 1.28f; q.armlang = 1.12f; q.bauch = .30f; q.rechts = Waffe::Hammer; q.links = Waffe::Klaue; q.kopfmass = 1.08f; q.bart = 2.3f; return q; }(); return aufrecht(i, a); }
} // namespace aether
