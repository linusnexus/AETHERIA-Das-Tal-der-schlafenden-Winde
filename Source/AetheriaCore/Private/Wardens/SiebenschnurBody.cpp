// Siebenschnur: sieben Papierdrachen, zu einem Leib verknotet. Zinnoberrot, Papierweiss, Tusche. Fuenf Haelse, dreissig Meter Leib, Schnuere und Wimpel
#include "Baukasten.h"

namespace aether { std::unique_ptr<WardenLook> siebenschnurLook(int i) { bau::Aussehen a; a.wesen = bau::Wesen::Sturm; a.haut = bau::Stoff::Papier; a.ruestung = bau::Stoff::Papier; a.farbe = bau::ton(0x9c2716); a.zweite = bau::ton(0xcdbf9e); a.glut = {1.f, .36f, .10f}; a.kopf = bau::Kopf::Rachen; a.horn = bau::Horn::Geweih; a.behang = {bau::Behang::Wimpel, bau::Behang::Wimpel, bau::Behang::Laternen}; a.haelse = 5; a.glieder = 18; a.fluegel = 1; a.dick = .95f; a.saat = 77; return bau::lang(i, a); } }
