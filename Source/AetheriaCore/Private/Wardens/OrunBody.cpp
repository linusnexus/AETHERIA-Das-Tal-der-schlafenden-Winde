// Orun: Sandgold, Lapis und Elfenbein. Der Kopf eine Sanduhr, sechs Arme, Zeiger als Lanze, Zahnraeder im Ruecken
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> orunLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Licht; q.haut = Stoff::Bronze; q.ruestung = Stoff::Stein; q.farbe = ton(0x8c6a34); q.zweite = ton(0x24407c); q.glut = {1.f, .74f, .30f}; q.kopf = Kopf::Sanduhr; q.horn = Horn::Kranz; q.behang = {Behang::Zahnraeder, Behang::Platten, Behang::Ketten}; q.saat = 62; q.arme = 6; q.beine = true; q.breit = 1.22f; q.buckel = .25f; q.dick = 1.12f; q.armlang = 1.08f; q.rechts = Waffe::Lanze; q.links = Waffe::Schwert; q.kopfmass = 1.15f; return q; }(); return aufrecht(i, a); }
} // namespace aether
