// Ysra: hagere Frau, die aus einer Riesenrose waechst, Bluete statt Gesicht, Ranken als Arme
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> ysraLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Dorn; q.haut = Stoff::Rinde; q.ruestung = Stoff::Rinde; q.farbe = ton(0x8c2f4a); q.zweite = ton(0x24391f); q.glut = {1.f, .72f, .18f}; q.kopf = Kopf::Haube; q.horn = Horn::Kranz; q.behang = {Behang::Dornen, Behang::Fetzen, Behang::Ohne}; q.saat = 29; q.arme = 4; q.beine = false; q.unten = 1; q.breit = .82f; q.buckel = .1f; q.dick = .72f; q.armlang = 1.18f; q.schlaff = .7f; q.rechts = Waffe::Klaue; q.links = Waffe::Klaue; q.kopfmass = 1.25f; return q; }(); return aufrecht(i, a); }
} // namespace aether
