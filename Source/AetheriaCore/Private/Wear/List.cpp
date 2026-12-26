// Vorlaeufig: Schnittstelle steht, Schnitt und Garderobe folgen. Bis dahin gibt es keine Stuecke.
#include "Aether/Wear.h"

namespace aether {
struct WearCharts {}; struct WearBuild { Geo spare; WearMesh out; };
Col yarnCol(Yarn) { return hex(0xf0e4c6); }
V2 wearUv(const Cloth&, float u, float v) { return {u, v}; }
Xf Pin::frame() const { return {p, lookQuat(n, up)}; }
WearKit::WearKit(const std::shared_ptr<const BodyFit>& f, uint32_t seed, int s) : fit(f), stage(s), rng(seed), b_(new WearBuild) {}
WearKit::~WearKit() = default;
Pin WearKit::on(Chart, float, float, float) const { return {}; }
Pin WearKit::skinPin(Chart, float, float, float) const { return {}; }
Pin WearKit::onBone(BodyBone, float, float, float) const { return {}; }
float WearKit::girth(Chart, float) const { return 1; }
float WearKit::along(Chart, float, float) const { return 1; }
Bind WearKit::weigh(V3) const { return {}; }
void WearKit::lay(const Panel&, const Cloth&) {}
void WearKit::drape(const Drape&, const Cloth&) {}
void WearKit::shell(uint32_t, float, float, const Cloth&, const std::function<float(V3)>&, float) {}
void WearKit::sleeve(int, const Sleeve&, const Cloth&) {}
void WearKit::trousers(const Trousers&, const Cloth&) {}
int WearKit::skirt(const Skirt&, const Cloth&) { return -1; }
int WearKit::cape(const Cape&, const Cloth&) { return -1; }
void WearKit::boot(int, const Boot&, const Cloth&) {}
void WearKit::glove(int, float, float, const Cloth&) {}
void WearKit::strap(const std::vector<Pin>&, const Strap&, const Cloth&) {}
void WearKit::belt(float, const Strap&, const Cloth&, float) {}
void WearKit::ribbon(Chart, const std::vector<V2>&, float, const Cloth&, float) {}
void WearKit::hem(Chart, float, float, const Cloth&, float, float) {}
void WearKit::seam(Chart, const std::vector<V2>&, Col, float) {}
void WearKit::lace(Chart, float, float, float, float, int, Col, float) {}
void WearKit::pocket(Chart, float, float, float, float, const Cloth&, bool, Col) {}
void WearKit::button(const Pin&, float, Col, Mat) {}
void WearKit::buttons(Chart, float, float, float, int, float, Col, Mat) {}
void WearKit::buckle(const Pin&, float, float, Col, Mat) {}
void WearKit::rivet(const Pin&, float, Col, Mat) {}
void WearKit::cord(const std::vector<Pin>&, float, Col, int, bool) {}
void WearKit::tassel(const Pin&, float, Col) {}
void WearKit::fringe(const std::vector<Pin>&, float, Col, int) {}
void WearKit::fur(const std::vector<Pin>&, float, Col, bool) {}
Kit WearKit::bone(BodyBone) { Kit k(b_->spare, {}, 1); k.collide = false; return k; }
Kit WearKit::at(const Pin&) { Kit k(b_->spare, {}, 1); k.collide = false; return k; }
void WearKit::bind(Kit&, const Bind&) {}
int WearKit::chain(BodyBone, V3, V3, int, float) { return -1; }
Bind WearKit::onChain(int, float) const { return {}; }
Bind WearKit::onRing(int, float, float) const { return {}; }
int WearKit::ringOf(uint8_t) const { return -1; }
void WearKit::add(Mat, const std::vector<SkinVertex>&, const std::vector<uint32_t>&) {}
size_t WearKit::triangles() const { return 0; }
std::shared_ptr<const WearMesh> WearKit::done(const char*) { return nullptr; }
namespace fold {
float ridge(float x, float) { return std::cos(x * kTau); }
float pleat(float u, int n, uint32_t, float) { return std::cos(u * float(n) * kTau); }
float crush(float, float, float, uint32_t) { return 0; }
float pull(float, float, int, float, uint32_t) { return 0; }
}
void WearSim::tick(const WearMesh&, const std::vector<Xf>& body, V3, float, float, std::vector<Xf>& out) { out = body; }
void WearSim::settle(const WearMesh&, const std::vector<Xf>& body, float, std::vector<Xf>& out, float) { out = body; }
const std::vector<WearDef>& wearDefs() { static const std::vector<WearDef> d; return d; }
const WearDef* wearDef(const std::string& id) { for (const WearDef& d : wearDefs()) if (id == d.id) return &d; return nullptr; }
std::shared_ptr<const WearMesh> wearMesh(const std::string&, const WearArgs&, const std::shared_ptr<const BodyFit>&) { return nullptr; }
std::shared_ptr<const WearMesh> outfitMesh(const std::vector<Wearing>&, const std::shared_ptr<const BodyFit>&) { return nullptr; }
uint32_t outfitHides(const std::vector<Wearing>& w) { uint32_t h = 0; for (const Wearing& q : w) if (const WearDef* d = wearDef(q.id)) h |= d->hides; return h; }
std::vector<Wearing> playerWear(int) { return {}; }
std::vector<Wearing> npcWear(int) { return {}; }
std::vector<Wearing> regionWear(int, int, uint32_t) { return {}; }
} // namespace aether
