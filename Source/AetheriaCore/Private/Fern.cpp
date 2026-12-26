#include "Aether/Hollow.h"
#include "Aether/Layout.h"
#include "Aether/Realm.h"
#include "Aether/Fern.h"
#include "Aether/Sturm.h"

namespace aether {
static const FernDef kFern[] = {{"", {0, 0}, 0, 0}, {"sturm.", {0, 0}, 330.f, kSturmMeer - 6.f}, {"kristall.", {640, 60}, 210.f, -575.f}, {"stadt.", {-360, 60}, 230.f, -575.f}, {"spiegel.", {0, 0}, 420.f, -1480.f}, {"leere.", {0, 0}, 640.f, -2440.f}};
const FernDef& fernDef(Fern f) { return kFern[size_t(f) % size_t(Fern::Count)]; }
Fern fernVon(const std::string& n) { for (size_t i = 1; i < size_t(Fern::Count); ++i) if (n.rfind(kFern[i].id, 0) == 0) return Fern(i); return Fern::Kein; }

const std::vector<FernPlatz>& fernPlaetze() { static const std::vector<FernPlatz> v = [] { std::vector<FernPlatz> o; sturmPlaetze(o); return o; }(); return v; }
const FernPlatz* fernPlatz(const std::string& id) { for (const FernPlatz& p : fernPlaetze()) if (id == p.id) return &p; return nullptr; }
const std::vector<V3>& fernWeg(Fern f) { static const std::vector<V3> leer; return f == Fern::Sturm ? sturmWeg() : leer; }
const char* fernOrt(V3 p) { return fernAt(p) == Fern::Sturm ? sturmOrt(p) : nullptr; }
bool fernSicher(V3 p) { if (fernAt(p) != Fern::Sturm) return true; float z; return sturmGrund(p.x, p.y, z) && p.z > z - .8f; }
bool fernVerloren(V3 p) { if (fernAt(p) != Fern::Sturm) return false; for (size_t i = 0; i < size_t(kSturmRing); ++i) { const V3 c = sturmInseln()[i].c; if (distXY(c, p) < sturmInseln()[i].R * 1.4f && sturmRim(i, p.x, p.y) < 1.02f && p.z < sturmTop(i, p.x, p.y) - 2.5f) return true; } return false; }
float grundlos(V3 p) { const Fern f = fernAt(p); return f != Fern::Kein ? fernDef(f).grund : realmAt(p) == Realm::Deep ? kDeepFloor : layout::kCloudSea; }
} // namespace aether
