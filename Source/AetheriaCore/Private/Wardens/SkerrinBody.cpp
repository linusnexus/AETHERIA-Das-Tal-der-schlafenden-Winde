// Skerrin: gefallener Engel aus Glas, eine leere Scherbe als Gesicht, sechs Schwingen, Lanze
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> skerrinLook(int i) { static const Aussehen a = [] { Aussehen q; q.wesen = Wesen::Licht; q.haut = Stoff::Glas; q.ruestung = Stoff::Glas; q.farbe = ton(0x9fc4d6); q.zweite = ton(0xe0a4a8); q.glut = {1.f, .80f, .72f}; q.kopf = Kopf::Scherbe; q.horn = Horn::Ohne; q.behang = {Behang::Kristalle, Behang::Fetzen, Behang::Ohne}; q.saat = 40; q.arme = 2; q.beine = false; q.breit = .88f; q.buckel = .05f; q.dick = .72f; q.armlang = 1.12f; q.schlaff = .5f; q.rechts = Waffe::Lanze; q.links = Waffe::Klaue; q.fluegel = 3; q.kopfmass = 1.05f; return q; }(); return aufrecht(i, a); }
} // namespace aether
