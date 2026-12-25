// Schlacke: Endloser Leib aus Schlackenplatten, darunter Glut. Vorn ein Schlund mit Armen, die nicht seine sind
#include "Baukasten.h"

namespace aether { using namespace bau;
std::unique_ptr<WardenLook> schlackeLook(int i) { return lang(i, {.wesen = Wesen::Glut, .haut = Stoff::Schlacke, .ruestung = Stoff::Schlacke, .farbe = ton(0x3a3230), .zweite = ton(0x6a5a34), .glut = {1.f, .52f, .10f}, .kopf = Kopf::Rachen, .horn = Horn::Kranz, .behang = {Behang::Platten, Behang::Schaedel, Behang::Dornen}, .saat = 49,
	.dick = 1.35f, .haelse = 1, .laeufe = 1, .glieder = 20, .stachel = true, .kopfmass = 1.25f}); }
} // namespace aether
