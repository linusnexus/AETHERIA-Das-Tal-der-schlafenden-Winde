// Thalassa: Leib aus Wasser auf einer drehenden Saeule, vier Arme, Rachen unter einer Krone aus Walknochen
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> thalassaLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Flut; q.haut = Stoff::Wasser; q.ruestung = Stoff::Knochen; q.farbe = ton(0x0f4a55); q.zweite = ton(0xb9b295); q.glut = {.25f, 1.f, .85f}; q.kopf = Kopf::Schaedel; q.horn = Horn::Kranz; q.behang = {Behang::Ketten, Behang::Schaedel, Behang::Fetzen}; q.saat = 20; q.arme = 4; q.beine = false; q.unten = 2; q.breit = 1.05f; q.buckel = .25f; q.dick = .95f; q.armlang = 1.12f; q.rechts = Waffe::Lanze; q.links = Waffe::Klaue; q.kopfmass = 1.12f; return q; }(); return aufrecht(i, a); }
} // namespace aether
