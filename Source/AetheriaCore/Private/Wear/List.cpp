// Garderobe: Verzeichnis der Stuecke, wer was traegt, Netze mit drei Stufen
#include "Pieces.h"
#include "Aether/Figure.h"
#include <mutex>

namespace aether {
namespace {
constexpr uint32_t zb(Zone z) { return zoneBit(z); }
constexpr uint32_t kRumpf = zb(Zone::Brust) | zb(Zone::Bauch) | zb(Zone::Huefte) | kNoUnder, kArme = zb(Zone::OberarmL) | zb(Zone::OberarmR) | zb(Zone::UnterarmL) | zb(Zone::UnterarmR), kSchenkel = zb(Zone::OberschenkelL) | zb(Zone::OberschenkelR), kWaden = zb(Zone::UnterschenkelL) | zb(Zone::UnterschenkelR), kFuesse = zb(Zone::FussL) | zb(Zone::FussR), kHaende = zb(Zone::HandL) | zb(Zone::HandR);
WearArgs farbe(uint32_t main, uint32_t second, uint32_t trim) { WearArgs a; a.main = hex(main); a.second = hex(second); a.trim = hex(trim); return a; }
}
const std::vector<WearDef>& wearDefs() { // Kennungen bleiben, Reihenfolge nur hinten ergaenzen
	static const std::vector<WearDef> d{
		{"hemd", "Leinenhemd", WearSlot::Brust, kRumpf | kArme, wear::hemd, 10, false, farbe(0xe9dfc6, 0xcbbd9c, 0x8a6a48)},
		{"kittel", "Kittel", WearSlot::Brust, kRumpf | kArme, wear::kittel, 40, false, farbe(0x8f9a72, 0xe6d9b8, 0x6b4932)},
		{"pullover", "Wollpullover", WearSlot::Brust, kRumpf | kArme, wear::pullover, 40, false, farbe(0x5a6d84, 0xe9dfc6, 0x8a6a48)},
		{"hose", "Hose", WearSlot::Beine, zb(Zone::Huefte) | kSchenkel | kWaden | kNoUnder, wear::hose, 20, false, farbe(0x4a4650, 0x6b4932, 0xd0a24e)},
		{"pluderhose", "Pluderhose", WearSlot::Beine, zb(Zone::Huefte) | kSchenkel | kNoUnder, wear::pluderhose, 20, false, farbe(0x6f7f86, 0x55493c, 0xd0a24e)},
		{"rock.lang", "Langer Rock", WearSlot::Beine, zb(Zone::Huefte) | kSchenkel | kNoUnder, wear::rock, 25, false, farbe(0x7b5360, 0xe6d9b8, 0xd0a24e)},
		{"stiefel", "Stiefel", WearSlot::Fuesse, kFuesse | kWaden, wear::stiefel, 30, false, farbe(0x5b4030, 0x8a6446, 0xd0a24e)},
		{"windsohlen", "Windsohlen", WearSlot::Fuesse, kFuesse | kWaden, wear::windsohlen, 30, false, farbe(0x6b4932, 0x9b7450, 0xc63f26)},
		{"wickelschuhe", "Wickelschuhe", WearSlot::Fuesse, kFuesse | kWaden, wear::wickelschuhe, 30, false, farbe(0x7a5a3e, 0xd8ccaf, 0x5b4030)},
		{"wams", "Wams", WearSlot::Brust, 0, wear::wams, 45, false, farbe(0x6b5a45, 0x4e3a2b, 0xe2d6b8)},
		{"robe", "Robe", WearSlot::Brust, 0, wear::robe, 50, false, farbe(0x48557a, 0xcdb37a, 0xd9b45c)},
		{"fliegerjacke", "Fliegermantel", WearSlot::Brust, kRumpf | kArme, wear::fliegerjacke, 50, false, farbe(0x5c7d76, 0xe6d8b8, 0xc63f26)},
		{"schuerze", "Schürze", WearSlot::Beine, 0, wear::schuerze, 58, true, farbe(0xe2d6b8, 0x4d7f94, 0xd0a24e)},
		{"guertel", "Gürtel", WearSlot::Beine, 0, wear::guertel, 60, true, farbe(0x5e4230, 0x4a3426, 0xd0a24e)},
		{"schaerpe", "Schärpe", WearSlot::Beine, 0, wear::schaerpe, 60, true, farbe(0xb98a45, 0xe6d8b8, 0xd0a24e)},
		{"tasche", "Gürteltasche", WearSlot::Beine, 0, wear::tasche, 65, true, farbe(0x7d5637, 0x8f6643, 0xd0a24e)},
		{"schal", "Schal", WearSlot::Kopf, 0, wear::schal, 70, true, farbe(0xc63f26, 0xeddcb6, 0xc63f26)},
		{"kartenrolle", "Kartenrolle", WearSlot::Umhang, 0, wear::kartenrolle, 72, true, farbe(0xefe4c8, 0x7a4f30, 0xc63f26)},
		{"umhang.lang", "Reiseumhang", WearSlot::Umhang, 0, wear::umhang, 80, false, farbe(0x4f5d52, 0xcdbb92, 0x8a6a48)},
		{"wollmuetze", "Wollmütze", WearSlot::Kopf, 0, wear::wollmuetze, 90, false, farbe(0x9a5236, 0xb9714a, 0xe9dfc6)},
		{"strohhut", "Strohhut", WearSlot::Kopf, 0, wear::strohhut, 90, false, farbe(0xd9bd7a, 0xb89a5c, 0x4d7f94)},
		{"handschuhe", "Lederhandschuhe", WearSlot::Haende, kHaende, wear::handschuhe, 90, false, farbe(0x5e4433, 0x7d5a40, 0xd0a24e)},
		{"armband", "Armband", WearSlot::Haende, 0, wear::armband, 92, true, farbe(0x5e4230, 0xe8f6ff, 0xd9b45c)},
	}; return d;
}
const WearDef* wearDef(const std::string& id) { for (const WearDef& d : wearDefs()) if (id == d.id) return &d; return nullptr; }
uint32_t outfitHides(const std::vector<Wearing>& w) { uint32_t h = 0; for (const Wearing& q : w) if (const WearDef* d = wearDef(q.id)) h |= d->hides; return h; }

namespace {
constexpr size_t kNearLimit = 28000 /* Dreiecke nah, Haut und Kleid ohne Haar */, kHeadExtra = 2530 /* Augen, Zaehne, Wimpern, Brauen: was bodyMesh zur Haut legt */;
uint64_t mixKey(uint64_t h, uint64_t v) { return (h ^ v) * 1099511628211ull; } uint64_t bits(float f) { uint32_t u = 0; static_assert(sizeof u == sizeof f); std::copy(reinterpret_cast<const uint8_t*>(&f), reinterpret_cast<const uint8_t*>(&f) + 4, reinterpret_cast<uint8_t*>(&u)); return u; }
uint64_t keyOf(const std::vector<Wearing>& w, const BodyFit& f) { uint64_t h = 1469598103934665603ull; for (const Wearing& q : w) { for (char c : q.id) h = mixKey(h, uint8_t(c)); for (const Col* c : {&q.a.main, &q.a.second, &q.a.trim}) for (float v : {c->r, c->g, c->b}) h = mixKey(h, bits(v)); h = mixKey(h, uint64_t(q.a.rarity) | uint64_t(q.a.motif) << 8 | uint64_t(q.a.yarn) << 16 | uint64_t(q.a.cut) << 24); h = mixKey(h, q.a.seed); h = mixKey(h, bits(q.a.grime)); } for (size_t i = 0; i < f.p.size(); i += 97) h = mixKey(h, bits(f.p[i].x) ^ bits(f.p[i].y) << 20 ^ bits(f.p[i].z) << 32); return h; }
}
namespace {
std::mutex keptLock; std::vector<std::pair<uint64_t, std::shared_ptr<const WearMesh>>> kept; std::vector<std::pair<uint64_t, int>> usual; // usual: diese Garderobe kam zuletzt mit dieser Dichte aus
std::shared_ptr<const WearMesh> keptOf(uint64_t key) { std::lock_guard<std::mutex> g(keptLock); for (size_t i = 0; i < kept.size(); ++i) if (kept[i].first == key) { const auto hit = kept[i]; kept.erase(kept.begin() + long(i)); kept.insert(kept.begin(), hit); return hit.second; } return nullptr; }
constexpr float kDense[6] = {1.f, .84f, .72f, .62f, .54f, .46f};
}
struct OutfitJob::Work { // je Schritt ein Stueck angezogen oder eine Stufe fertig genaeht
	std::vector<Wearing> in; std::shared_ptr<const BodyFit> fit; std::vector<const Wearing*> w; std::shared_ptr<WearMesh> out; std::unique_ptr<WearKit> kit; uint64_t key = 0, cutKey = 0; uint32_t hides = 0; size_t room = 0, at = 0; int stage = 0, dense = 0; bool close = false, over = false; char id[32] = "";
};
OutfitJob::OutfitJob(const std::vector<Wearing>& in, const std::shared_ptr<const BodyFit>& fit, bool close) : w_(std::make_unique<Work>()) {
	Work& q = *w_; q.over = true; if (!fit || fit->p.empty() || !bodyReady()) return; q.key = keyOf(in, *fit) ^ (close ? 0x5bd1e995u : 0u); if ((done = keptOf(q.key))) return;
	q.in = in; q.fit = fit; q.close = close; for (const Wearing& e : q.in) if (wearDef(e.id)) q.w.push_back(&e); if (q.w.empty()) return; std::stable_sort(q.w.begin(), q.w.end(), [](const Wearing* a, const Wearing* b) { return wearDef(a->id)->lay < wearDef(b->id)->lay; });
	snprintf(q.id, sizeof q.id, "kleid.%016llx", static_cast<unsigned long long>(q.key)); q.hides = outfitHides(in); q.cutKey = 1469598103934665603ull; for (const Wearing* e : q.w) { for (char c : e->id) q.cutKey = mixKey(q.cutKey, uint8_t(c)); q.cutKey = mixKey(q.cutKey, e->a.cut); }
	size_t skin = kHeadExtra; const BodySkin& S = bodySkin(); for (size_t t = 0; t < S.tri.size(); t += 3) { bool hid = true; for (size_t e = 0; e < 3; ++e) hid = hid && ((q.hides >> uint32_t(S.zone[S.tri[t + e]])) & 1u); skin += !hid; } q.room = std::max<size_t>(5000, kNearLimit > skin ? kNearLimit - skin : 0); // Haut und Kleid zusammen halten die Grenze, wer viel traegt, bekommt groebere Raster
	std::lock_guard<std::mutex> g(keptLock); for (const auto& u : usual) if (u.first == q.cutKey) q.dense = u.second; q.over = false;
}
OutfitJob::~OutfitJob() = default;
bool OutfitJob::step() {
	Work& q = *w_; if (q.over) return false; wearDense(q.stage == 0 ? kDense[q.dense] : q.stage == 1 ? std::max(.72f, kDense[q.dense]) : 1.f); struct Dichte { ~Dichte() { wearDense(1); } } wieder;
	if (!q.kit) { q.kit = std::make_unique<WearKit>(q.fit, uint32_t(q.key), q.stage); q.at = 0; }
	if (q.at < q.w.size()) { WearKit& k = *q.kit; const Wearing* e = q.w[q.at++]; k.rng = Rng(e->a.seed * 7919u + uint32_t(wearDef(e->id)->lay)); k.grime = e->a.grime; k.build().seat[0] = {}; k.build().seat[1] = {}; wearDef(e->id)->build(k, e->a); return true; }
	const auto m = q.kit->done(q.id); q.kit.reset(); if (q.stage == 0) { if (!m) { q.over = true; return false; } q.out = std::make_shared<WearMesh>(*m); if (m->triangles(0) > q.room && q.dense < 5) { ++q.dense; return true; } } else if (m && m->bones.size() == q.out->bones.size()) q.out->lod.push_back(m->lod[0]);
	if (++q.stage < 3 && !q.close) return true;
	static const float upTo[3] = {9, 32, 1e9f}; for (size_t s = 0; s < q.out->lod.size(); ++s) q.out->lod[s].upTo = s + 1 == q.out->lod.size() ? 1e9f : upTo[s]; q.out->hides = q.hides; done = q.out; q.over = true;
	std::lock_guard<std::mutex> g(keptLock); kept.insert(kept.begin(), {q.key, q.out}); if (kept.size() > 64) kept.pop_back(); bool known = false; for (auto& u : usual) if (u.first == q.cutKey) { u.second = q.dense; known = true; } if (!known) { if (usual.size() > 200) usual.erase(usual.begin()); usual.push_back({q.cutKey, q.dense}); } return false;
}
std::shared_ptr<const WearMesh> outfitMesh(const std::vector<Wearing>& in, const std::shared_ptr<const BodyFit>& fit) { OutfitJob j(in, fit); while (j.step()) {} return j.done; }
std::shared_ptr<const WearMesh> wearMesh(const std::string& id, const WearArgs& a, const std::shared_ptr<const BodyFit>& fit) { return outfitMesh({{id, a}}, fit); }

namespace {
Wearing an(const char* id, uint32_t main = 0, uint32_t second = 0, uint32_t trim = 0, uint8_t cut = 0) { Wearing w; w.id = id; if (const WearDef* d = wearDef(id)) w.a = d->base; if (main) w.a.main = hex(main); if (second) w.a.second = hex(second); if (trim) w.a.trim = hex(trim); w.a.cut = cut; return w; }
Col ruhig(Col c) { c.a = 1; return c; }
}
std::vector<Wearing> playerWear(int slot) { // Farben wie playerLook
	const Look l = playerLook(slot); std::vector<Wearing> w{an("hemd"), an("hose"), an("windsohlen"), an("fliegerjacke"), an("guertel"), an("tasche"), an("schal"), an("kartenrolle"), an("armband")};
	w[0].a.main = ruhig(l.shirt); w[1].a.main = ruhig(l.pants); w[2].a.main = ruhig(l.boots); w[2].a.trim = ruhig(l.trim); w[3].a.main = ruhig(l.coat); w[3].a.second = ruhig(l.lining); w[3].a.trim = ruhig(l.trim); w[6].a.main = ruhig(l.scarf); for (Wearing& q : w) q.a.seed = uint32_t(11 + slot); return w;
}
std::vector<Wearing> npcWear(int style) { // Schnitt nach Beruf, Farben wie npcLook
	const Look l = npcLook(style); std::vector<Wearing> w; const uint32_t r = uint32_t(style) * 2654435761u >> 8; auto add = [&](Wearing q, Col main) { q.a.main = ruhig(main); q.a.seed = l.seed; w.push_back(q); }; const bool rock = l.skirt == 1; Col calm = l.trim; if (calm.r > .4f && calm.g < .12f) calm = hex(0xc89a4a); // Rot nur an Schnueren
	if (rock) { Wearing h = an("hemd"); add(h, l.shirt); Wearing q = an("rock.lang"); q.a.cut = l.skirtLen < .45f; add(q, l.coat); add(an("stiefel"), l.boots); Wearing v = an("wams"); v.a.second = ruhig(l.lining); v.a.cut = 1; add(v, l.lining); }
	else if (l.cape) { add(an("hemd"), l.shirt); add(an("hose"), l.pants); add(an("stiefel"), l.boots); Wearing q = an("wams"); q.a.second = ruhig(l.lining); add(q, l.coat); Wearing u = an("umhang.lang"); u.a.cut = 1; u.a.second = ruhig(l.lining); add(u, l.coat); }
	else switch (r % 3) { case 0: { Wearing q = an("kittel"); q.a.second = ruhig(l.lining); add(q, l.coat); add(an(r & 8 ? "pluderhose" : "hose"), l.pants); add(an("wickelschuhe"), l.boots); break; } case 1: { add(an("pullover"), l.coat); add(an("hose"), l.pants); add(an("stiefel"), l.boots); break; } default: { add(an("hemd"), l.shirt); add(an("hose"), l.pants); add(an("stiefel"), l.boots); Wearing q = an("wams"); q.a.second = ruhig(l.lining); add(q, l.coat); } }
	if (l.apron && (rock || r % 3 == 0)) { Wearing q = an("schuerze"); add(q, rock ? l.shirt : l.lining); } else w.push_back(an("guertel")); if (l.bag) w.push_back(an("tasche")); if (l.scarfOn) add(an("schal"), l.scarf); (void)calm; return w;
}
std::vector<Wearing> regionWear(int, int kind, uint32_t seed) { // Trachten der acht Gebiete folgen: bis dahin schlichte Kleidung
	std::vector<Wearing> w{an(kind ? "kittel" : "hemd"), an(kind ? "hose" : "rock.lang"), an("wickelschuhe"), an("guertel")}; for (Wearing& q : w) q.a.seed = seed; return w;
}
} // namespace aether
