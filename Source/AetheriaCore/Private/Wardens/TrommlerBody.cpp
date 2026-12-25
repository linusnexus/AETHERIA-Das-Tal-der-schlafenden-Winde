// Donnerbauch: Bergriese aus Schiefer, der Bauch eine Trommel, zwei Schlegel, Widderhoerner
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> trommlerLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Sturm; q.haut = Stoff::Stein; q.ruestung = Stoff::Bronze; q.farbe = ton(0x46525f); q.zweite = ton(0xa5633a); q.glut = {.55f, .85f, 1.f}; q.kopf = Kopf::Schaedel; q.horn = Horn::Widder; q.behang = {Behang::Platten, Behang::Ketten, Behang::Schaedel}; q.saat = 36; q.breit = 1.42f; q.buckel = .7f; q.dick = 1.35f; q.armlang = 1.08f; q.rechts = Waffe::Hammer; q.links = Waffe::Hammer; q.bauch = .85f; q.bauchart = 1; q.kopfmass = 1.05f; return q; }(); return aufrecht(i, a); }
} // namespace aether
