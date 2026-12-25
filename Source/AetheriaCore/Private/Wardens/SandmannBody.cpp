// Der Sandmann: duerr, in Fetzen, unter der Kapuze Mondlicht, Sense und lange Finger
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> sandmannLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Sand; q.haut = Stoff::Sand; q.ruestung = Stoff::Tuch; q.farbe = ton(0xa88a5c); q.zweite = ton(0x2b3a5e); q.glut = {.60f, .78f, 1.f}; q.kopf = Kopf::Kapuze; q.horn = Horn::Ohren; q.behang = {Behang::Fetzen, Behang::Laternen, Behang::Ohne}; q.saat = 59; q.arme = 4; q.beine = false; q.breit = .92f; q.buckel = .55f; q.dick = .70f; q.armlang = 1.22f; q.schlaff = .85f; q.rechts = Waffe::Sense; q.links = Waffe::Klaue; q.kopfmass = 1.12f; return q; }(); return aufrecht(i, a); }
} // namespace aether
