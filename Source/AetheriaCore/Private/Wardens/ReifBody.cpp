// Rauh und Reif: zwei Schaedel auf einem Leib aus Eis, links und rechts ein Sichelarm
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> reifLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Frost; q.haut = Stoff::Eis; q.ruestung = Stoff::Eisen; q.farbe = ton(0x8fb0c8); q.zweite = ton(0x1f2c48); q.glut = {1.f, .86f, .52f}; q.kopf = Kopf::Schaedel; q.horn = Horn::Ohren; q.behang = {Behang::Eiszapfen, Behang::Fetzen, Behang::Dornen}; q.saat = 42; q.koepfe = 2; q.breit = 1.18f; q.buckel = .45f; q.dick = .85f; q.armlang = 1.05f; q.schlaff = .6f; q.rechts = Waffe::Sichelarm; q.links = Waffe::Sichelarm; q.schweif = true; q.kopfmass = .92f; return q; }(); return aufrecht(i, a); }
} // namespace aether
