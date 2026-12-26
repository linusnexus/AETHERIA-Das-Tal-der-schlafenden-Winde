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
} // namespace aether
