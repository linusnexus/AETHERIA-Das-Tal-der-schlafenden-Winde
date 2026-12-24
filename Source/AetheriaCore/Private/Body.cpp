// Vorlaeufig: Schnittstelle steht, Daten und Rechnung folgen im naechsten Schritt. Bis dahin meldet bodyReady() false.
#include "Aether/Body.h"
#include <cstring>

namespace aether {
bool loadBody(const uint8_t*, size_t) { return false; }
bool bodyReady() { return false; }
uint64_t BodyLook::key() const { uint64_t h = 1469598103934665603ull; for (float v : k) { uint32_t q; std::memcpy(&q, &v, 4); h = (h ^ q) * 1099511628211ull; } return h; }
const std::vector<ShapeDef>& shapeDefs() { static const std::vector<ShapeDef> d; return d; }
const VolkDef& volkDef(int) { static const VolkDef d{"tal", "Talleute", "", {}, {}, {}, {}}; return d; }
BodyLook volkLook(int folk, float sex, uint32_t seed) { BodyLook l; l.folk = uint8_t(folk); l[Shape8::Geschlecht] = sex; l.seed = seed; return l; }
BodyLook bodyDice(int folk, uint32_t seed) { return volkLook(folk, seed & 1 ? 1.f : -1.f, seed); }
void clampBody(BodyLook&) {}
const BodySkin& bodySkin() { static const BodySkin s; return s; }
std::shared_ptr<const BodyFit> bodyFit(const BodyLook&) { return nullptr; }
std::vector<SkinBone> bodyRig(const BodyFit&) { return {}; }
const char* bodyBoneName(int) { return ""; }
SkinSpot skinRay(const BodyFit&, V3, V3, float, uint32_t, bool) { return {}; }
SkinSpot skinNear(const BodyFit&, V3, uint32_t) { return {}; }
SkinSpot skinRound(const BodyFit&, BodyBone, float, float) { return {}; }
void spotWeights(const SkinSpot&, SkinVertex&) {}
void bodyPose(const BodyFit&, const Face&, std::vector<Xf>&) {}
std::shared_ptr<const SkinMesh> bodyMesh(const BodyLook&, uint32_t) { return nullptr; }
void bodyFx(const BodyLook&, const Face&, BodyFx&) {}
const char* stanceName(Stance) { return ""; }
std::vector<Xf> bodyStance(const BodyFit&, Stance, const Face&, const Xf&) { return {}; }
std::vector<Xf> bodyChain(const BodyFit&, const std::array<Quat, kBodyBones>&, V3, const Xf&) { return {}; }
} // namespace aether
