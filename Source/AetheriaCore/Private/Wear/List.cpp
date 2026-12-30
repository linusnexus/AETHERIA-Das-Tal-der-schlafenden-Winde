// Garderobe: Verzeichnis der Stuecke, wer was traegt, Netze mit drei Stufen
#include "Pieces.h"
#include "Aether/Armor.h"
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
		{"wollmuetze", "Wollmütze", WearSlot::Kopf, 0, wear::wollmuetze, 90, false, farbe(0x8a6b45, 0xb0905c, 0xe9dfc6)},
		{"strohhut", "Strohhut", WearSlot::Kopf, 0, wear::strohhut, 90, false, farbe(0xd9bd7a, 0xb89a5c, 0x4d7f94)},
		{"handschuhe", "Lederhandschuhe", WearSlot::Haende, kHaende, wear::handschuhe, 90, false, farbe(0x5e4433, 0x7d5a40, 0xd0a24e)},
		{"armband", "Armband", WearSlot::Haende, 0, wear::armband, 92, true, farbe(0x5e4230, 0xe8f6ff, 0xd9b45c)},
		{"bluse", "Bluse", WearSlot::Brust, kRumpf | kArme, wear::bluse, 10, false, farbe(0xefe6d2, 0xcbbd9c, 0x4d7f94)},
		{"weste", "Weste", WearSlot::Brust, 0, wear::weste, 45, false, farbe(0x6f5a3e, 0x4a3a2c, 0xd9c8a0)},
		{"koller", "Lederkoller", WearSlot::Brust, 0, wear::koller, 46, false, farbe(0x7a5638, 0x4a3426, 0xd0a24e)},
		{"fischerjacke", "Fischerjacke", WearSlot::Brust, kRumpf | kArme, wear::fischerjacke, 50, false, farbe(0x3f5a66, 0xc9bd9f, 0xe2d6b8)},
		{"mantel", "Langer Mantel", WearSlot::Brust, kRumpf | kArme, wear::mantel, 50, false, farbe(0x4c4a55, 0xb9a985, 0xd0a24e)},
		{"rock.kurz", "Kurzer Rock", WearSlot::Beine, zb(Zone::Huefte) | kSchenkel | kWaden | kNoUnder, wear::rockkurz, 25, false, farbe(0x5e6f52, 0xe0d3b0, 0xd0a24e)},
		{"bergstiefel", "Bergstiefel", WearSlot::Fuesse, kFuesse | kWaden, wear::bergstiefel, 30, false, farbe(0x6a4a32, 0xb9ad94, 0xd8c79a)},
		{"fellstiefel", "Fellstiefel", WearSlot::Fuesse, kFuesse | kWaden, wear::fellstiefel, 30, false, farbe(0x7d6248, 0xd9cbb2, 0x5b4030)},
		{"sandalen", "Sandalen", WearSlot::Fuesse, 0, wear::sandalen, 30, false, farbe(0x7d5637, 0x5b4030, 0xd0a24e)},
		{"fingerlinge", "Fingerlinge", WearSlot::Haende, 0, wear::fingerlinge, 90, false, farbe(0x6d7f8c, 0xe2d8c4, 0xe2d8c4)},
		{"armriemen", "Armriemen", WearSlot::Haende, 0, wear::armriemen, 90, false, farbe(0x6b4932, 0x4a3426, 0xd0a24e)},
		{"guertel.breit", "Breiter Gürtel", WearSlot::Beine, 0, wear::guertelbreit, 60, true, farbe(0x5e4230, 0x3c2c22, 0xd0a24e)},
		{"umhang.kurz", "Kurzer Umhang", WearSlot::Umhang, 0, wear::umhangkurz, 80, false, farbe(0x56687a, 0xd5c7a2, 0xd0a24e)},
		{"schulterumhang", "Schulterumhang", WearSlot::Umhang, 0, wear::schulterumhang, 80, false, farbe(0x5f7f86, 0xd9c48a, 0xc8a45c)},
		{"pelzkragen", "Pelzkragen", WearSlot::Umhang, 0, wear::pelzkragen, 80, false, farbe(0x8d7a62, 0x5b4030, 0xd0a24e)},
		{"stirnband", "Stirnband", WearSlot::Kopf, 0, wear::stirnband, 90, false, farbe(0x4d7f94, 0xe9dfc6, 0xe9dfc6)},
		// Tracht der Elfen, Orks und Zwerge, danach Schmuck
		{"rankenhemd", "Rankenhemd", WearSlot::Brust, kRumpf | kArme, wear::rankenhemd, 10, false, farbe(0xe6e4d6, 0x6f8a6a, 0xc9d0d6)},
		{"blattwams", "Blattwams", WearSlot::Brust, 0, wear::blattwams, 45, false, farbe(0x5f7a4c, 0xd2c79a, 0xc9d0d6)},
		{"mondmantel", "Mondmantel", WearSlot::Brust, 0, wear::mondmantel, 50, false, farbe(0x5c6f8f, 0xdfe3e6, 0xc9d0d6)},
		{"laubumhang", "Laubumhang", WearSlot::Umhang, 0, wear::laubumhang, 80, false, farbe(0x47603f, 0xc9bf8e, 0xc9d0d6)},
		{"spitzstiefel", "Blattstiefel", WearSlot::Fuesse, kFuesse | kWaden, wear::spitzstiefel, 30, false, farbe(0x6d6248, 0x9a8a5e, 0xc9d0d6)},
		{"brustwickel", "Brustwickel", WearSlot::Brust, kRumpf | zb(Zone::UnterarmL) | zb(Zone::UnterarmR), wear::brustwickel, 10, false, farbe(0xcbbd9c, 0x6b4932, 0xb9764a)},
		{"hornkoller", "Hornkoller", WearSlot::Brust, 0, wear::hornkoller, 46, false, farbe(0x6b4c34, 0x3c2c22, 0xe2d3ae)},
		{"riemenrock", "Riemenrock", WearSlot::Beine, zb(Zone::Huefte) | kSchenkel | kNoUnder, wear::riemenrock, 25, false, farbe(0x6a4a32, 0x3f3026, 0xb9764a)},
		{"schulterfell", "Schulterfell", WearSlot::Umhang, 0, wear::schulterfell, 80, false, farbe(0x7a6248, 0x4a3426, 0xb9764a)},
		{"zahnkette", "Zahnkette", WearSlot::Kopf, 0, wear::zahnkette, 70, true, farbe(0xe2d3ae, 0x4a3426, 0xb9764a)},
		{"schuppenwams", "Steppwams mit Eisen", WearSlot::Brust, 0, wear::schuppenwams, 46, false, farbe(0x6d4b3a, 0x4a3528, 0xd0a24e)},
		{"bergmantel", "Bergmantel", WearSlot::Brust, kRumpf | kArme, wear::bergmantel, 50, false, farbe(0x4b5564, 0xb79a62, 0xd0a24e)},
		{"eisenstiefel", "Eisenstiefel", WearSlot::Fuesse, kFuesse | kWaden, wear::eisenstiefel, 30, false, farbe(0x4f3a2b, 0x6b4a32, 0xd0a24e)},
		{"runengurt", "Plattengurt", WearSlot::Beine, 0, wear::runengurt, 60, true, farbe(0x4a3426, 0x3c2c22, 0xd0a24e)},
		{"grubenkappe", "Grubenkappe", WearSlot::Kopf, 0, wear::grubenkappe, 90, false, farbe(0x6b4932, 0x4a3426, 0xd0a24e)},
		{"ohrringe", "Ohrringe", WearSlot::Kopf, 0, wear::ohrringe, 95, true, farbe(0x4d7f94, 0xe9dfc6, 0xd0a24e)},
		{"ohrranken", "Ohrranken", WearSlot::Kopf, 0, wear::ohrranken, 95, true, farbe(0x6fb7a0, 0xe9dfc6, 0xc9d0d6)},
		{"stirnreif", "Stirnreif", WearSlot::Kopf, 0, wear::stirnreif, 95, true, farbe(0x6fb7a0, 0xe9dfc6, 0xc9d0d6)},
		{"nasenring", "Nasen- und Ohrringe", WearSlot::Kopf, 0, wear::nasenring, 95, true, farbe(0xb9764a, 0xe9dfc6, 0xb9764a)},
	}; return d;
}
const WearDef* wearDef(const std::string& id) {
	for (const WearDef& d : wearDefs()) if (id == d.id) return &d;
	static const WearDef gurt{"gleitergurt", "Gleitergurt", WearSlot::Umhang, 0, wear::gleitergurt, 66, true, farbe(0x6b4932, 0x8a6446, 0xd0a24e)}; return id == gurt.id ? &gurt : armorDef(id); // beide stehen in keiner Auswahl: der Gurt traegt die Rolle, die Ruestung kommt aus der Tasche
}
uint32_t outfitHides(const std::vector<Wearing>& w) { uint32_t h = 0; for (const Wearing& q : w) if (const WearDef* d = wearDef(q.id)) h |= d->hides; return h; }

namespace {
constexpr size_t kNearLimit = 28000 /* Dreiecke nah, Haut und Kleid ohne Haar */, kHeadExtra = 2530 /* Augen, Zaehne, Wimpern, Brauen: was bodyMesh zur Haut legt */;
uint64_t mixKey(uint64_t h, uint64_t v) { return (h ^ v) * 1099511628211ull; } uint64_t bits(float f) { uint32_t u = 0; static_assert(sizeof u == sizeof f); std::copy(reinterpret_cast<const uint8_t*>(&f), reinterpret_cast<const uint8_t*>(&f) + 4, reinterpret_cast<uint8_t*>(&u)); return u; }
uint64_t keyOf(const std::vector<Wearing>& w, const BodyFit& f) { uint64_t h = 1469598103934665603ull; for (const Wearing& q : w) { for (char c : q.id) h = mixKey(h, uint8_t(c)); for (const Col* c : {&q.a.main, &q.a.second, &q.a.trim}) for (float v : {c->r, c->g, c->b}) h = mixKey(h, bits(v)); h = mixKey(h, uint64_t(q.a.rarity) | uint64_t(q.a.motif) << 8 | uint64_t(q.a.yarn) << 16 | uint64_t(q.a.cut) << 24); h = mixKey(h, q.a.seed); h = mixKey(h, bits(q.a.grime)); } for (size_t i = 0; i < f.p.size(); i += 97) h = mixKey(h, bits(f.p[i].x) ^ bits(f.p[i].y) << 20 ^ bits(f.p[i].z) << 32); return h; }
}
namespace {
std::mutex keptLock; std::vector<std::pair<uint64_t, std::shared_ptr<const WearMesh>>> kept; std::vector<std::pair<uint64_t, int>> usual; // usual: diese Garderobe kam zuletzt mit dieser Dichte aus
std::shared_ptr<const WearMesh> keptOf(uint64_t key) { std::lock_guard<std::mutex> g(keptLock); for (size_t i = 0; i < kept.size(); ++i) if (kept[i].first == key) { const auto hit = kept[i]; kept.erase(kept.begin() + long(i)); kept.insert(kept.begin(), hit); return hit.second; } return nullptr; }
constexpr float kDense[8] = {1.f, .84f, .72f, .62f, .54f, .46f /* groeber nur Ruestungen */, .39f, .33f}; constexpr size_t kFernRoom[2] = {9300, 3190}; // Ruestung mittel und fern, dazu kommt die Haut
size_t fremd(const BodyFit& f, int stufe) { static constexpr size_t kHauer[3] = {480, 120, 24}; return f.folk < kAlteVoelker ? 0 : (f.folk == int(Volk::Orks) ? kHauer[stufe] : 0) + (stufe == 2 ? 70 : stufe == 1 ? 20 : 0); } // was die neuen Voelker mehr brauchen: Hauer, dazu etwas Luft in der Ferne
}
struct OutfitJob::Work { // je Schritt ein Stueck angezogen oder eine Stufe fertig genaeht
	std::vector<Wearing> in; std::shared_ptr<const BodyFit> fit; std::vector<const Wearing*> w; std::shared_ptr<WearMesh> out; std::unique_ptr<WearKit> kit; uint64_t key = 0, cutKey = 0; uint32_t hides = 0; size_t room = 0, at = 0; int stage = 0, dense = 0, grob = 0 /* Ruestungen: auch mittel und fern wird nachgezaehlt */; bool close = false, over = false; char id[32] = "";
};
OutfitJob::OutfitJob(const std::vector<Wearing>& in, const std::shared_ptr<const BodyFit>& fit, bool close) : w_(std::make_unique<Work>()) {
	Work& q = *w_; q.over = true; if (!fit || fit->p.empty() || !bodyReady()) return; q.key = keyOf(in, *fit) ^ (close ? 0x5bd1e995u : 0u); if ((done = keptOf(q.key))) return;
	q.in = in; q.fit = fit; q.close = close; for (const Wearing& e : q.in) if (wearDef(e.id)) q.w.push_back(&e); if (q.w.empty()) return; std::stable_sort(q.w.begin(), q.w.end(), [](const Wearing* a, const Wearing* b) { return wearDef(a->id)->lay < wearDef(b->id)->lay; });
	snprintf(q.id, sizeof q.id, "kleid.%016llx", static_cast<unsigned long long>(q.key)); q.hides = outfitHides(in); q.cutKey = 1469598103934665603ull; for (const Wearing* e : q.w) { for (char c : e->id) q.cutKey = mixKey(q.cutKey, uint8_t(c)); q.cutKey = mixKey(q.cutKey, e->a.cut); }
	size_t skin = kHeadExtra + fremd(*fit, 0); const BodySkin& S = bodySkin(); for (size_t t = 0; t < S.tri.size(); t += 3) { bool hid = true; for (size_t e = 0; e < 3; ++e) hid = hid && ((q.hides >> uint32_t(S.zone[S.tri[t + e]])) & 1u); skin += !hid; } q.room = std::max<size_t>(5000, kNearLimit > skin ? kNearLimit - skin : 0); // Haut und Kleid zusammen halten die Grenze, wer viel traegt, bekommt groebere Raster
	std::lock_guard<std::mutex> g(keptLock); for (const auto& u : usual) if (u.first == q.cutKey) q.dense = u.second; q.over = false;
}
OutfitJob::~OutfitJob() = default;
static int weiter(int d, int top, float room, float ist) { // naechste Dichte: Stufen, die sicher noch zu viel waeren, werden uebersprungen (Dreiecke wachsen hoechstens mit dem Quadrat der Dichte)
	const float ziel = kDense[d] * std::sqrt(std::max(.01f, room / ist)); ++d; while (d < top && kDense[d] > ziel) ++d; return d;
}
bool OutfitJob::step() {
	Work& q = *w_; if (q.over) return false; wearDense(q.stage == 0 ? kDense[q.dense] : q.stage == 1 ? std::max(.72f, kDense[q.dense]) * kDense[q.grob] : kDense[q.grob] * (q.grob == 7 && fremd(*q.fit, 2) ? .50f : 1.f)); struct Dichte { ~Dichte() { wearDense(1); } } wieder;
	if (!q.kit) { q.kit = std::make_unique<WearKit>(q.fit, uint32_t(q.key), q.stage); q.at = 0; }
	if (q.at < q.w.size()) { WearKit& k = *q.kit; const Wearing* e = q.w[q.at++]; k.rng = Rng(e->a.seed * 7919u + uint32_t(wearDef(e->id)->lay)); k.grime = e->a.grime; k.build().seat[0] = {}; k.build().seat[1] = {}; wearDef(e->id)->build(k, e->a); return true; }
	const auto m = q.kit->done(q.id); q.kit.reset(); if (q.stage == 0) { if (!m) { q.over = true; return false; } q.out = std::make_shared<WearMesh>(*m); if (m->triangles(0) > q.room && q.dense < (m->skin == "kleid" ? 5 : 7)) { q.dense = weiter(q.dense, m->skin == "kleid" ? 5 : 7, float(q.room), float(m->triangles(0))); return true; } } else if (m && m->skin != "kleid" && m->triangles(0) > kFernRoom[q.stage - 1] - fremd(*q.fit, q.stage) && q.grob < 7) { q.grob = weiter(q.grob, 7, float(kFernRoom[q.stage - 1] - fremd(*q.fit, q.stage)), float(m->triangles(0))); return true; } else if (m && m->bones.size() == q.out->bones.size()) q.out->lod.push_back(m->lod[0]);
	q.grob = 0;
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
std::vector<Wearing> regionWear(int region, int kind, uint32_t seed) { // Trachten: vorhandene Schnitte, je Gebiet eigene Farben, Webmuster am Saum und ein bis zwei Kleinteile. Der Samen waehlt Farbreihe und Beiwerk
	struct Stoffe { uint32_t main[3], zweit[3], hemd, hose, leder; Motif m; Yarn y; }; static const Stoffe T[8] = {
		{{0x5f7358, 0x6e7f73, 0x4f6660}, {0xd9d6bd, 0xcfd6c4, 0xe0d9bf}, 0xdedcc8, 0x4d5148, 0x5c4a38, Motif::Ferns, Yarn::Pine},      // Nebelwald: feuchtes Gruen, Farn am Saum
		{{0x3f6a82, 0x55808c, 0x4b5f86}, {0xe6e0cc, 0xdfe4dc, 0xe9dcc0}, 0xeae6d8, 0x5d6670, 0x6d5138, Motif::Scales, Yarn::Lake},     // Kueste: Seeblau, Schuppen
		{{0xb9a04e, 0x93a35c, 0xc49a5a}, {0xf0e6c4, 0xeee3c0, 0xf1e7cd}, 0xf0e8d0, 0x7d7350, 0x86613c, Motif::Stalks, Yarn::Moss},     // Grasmeer: Stroh und junges Gruen, Halme
		{{0x6d3f58, 0x4f5a3c, 0x5a4468}, {0xd8c7a6, 0xd9cda9, 0xdcc6b0}, 0xdccfb6, 0x453c40, 0x5a3c2c, Motif::Vines, Yarn::Rose},      // Dornenwald: Brombeere, Ranken, viel Leder
		{{0x8fb4bd, 0xa9b9cc, 0x9cc0ae}, {0xf1f1ea, 0xe8eef0, 0xeef2e6}, 0xf0f0ea, 0x6f7f8e, 0x7d7468, Motif::Shards, Yarn::Teal},     // Glasgrat: helle klare Farben, Splitter
		{{0x4f6582, 0x6d5866, 0x5b6a5c}, {0xf0ece0, 0xeee6d8, 0xece8dc}, 0xe6e0d2, 0x4c4b55, 0x6e5540, Motif::Snow, Yarn::Indigo},      // Frostgipfel: dicke Wolle, Fell, Schneesterne
		{{0x56504f, 0x6a5148, 0x4b525c}, {0xc9a878, 0xc7b394, 0xd0a574}, 0xb9ad9c, 0x3d3a3b, 0x4a3830, Motif::Embers, Yarn::Rust},     // Aschelande: Russ, Glut am Saum, Leder gegen Funken
		{{0xcfae74, 0x4d5e8a, 0xb98062}, {0xf2e6c6, 0xeedfb8, 0xf3e3c8}, 0xf3ead2, 0x9b8560, 0x94683e, Motif::Hours, Yarn::Gold}};     // Wueste der Uhren: Sand und Indigo, weit geschnitten, Stundenstriche
	region = std::clamp(region, 0, 7); const Stoffe& t = T[region]; Rng w(seed * 2654435761u + uint32_t(region * 131 + 7)); const size_t f = size_t(w.next() % 3); const uint32_t beiwerk = w.next() >> 7; const bool a = beiwerk & 1, b = beiwerk & 2; const uint32_t M = t.main[f], N = t.main[(f + 1) % 3], Z = t.zweit[f]; constexpr uint32_t kSchnur = 0xc63f26; std::vector<Wearing> o;
	auto gibt = [&](const char* id, uint32_t main = 0, uint32_t second = 0, uint32_t trim = 0, uint8_t cut = 0) { o.push_back(an(id, main, second, trim, cut)); }; auto web = [&](const char* id, uint32_t main = 0, uint32_t second = 0, uint32_t trim = 0, uint8_t cut = 0) { gibt(id, main, second, trim, cut); o.back().a.motif = t.m; o.back().a.yarn = t.y; };
	const bool hosen = kind != 0; switch (region) {
	case 0: if (hosen) { gibt("hemd", t.hemd); gibt("hose", t.hose); gibt("wickelschuhe", t.leder, 0xb9b79c); gibt("weste", N, 0x3f4a3c, 0, 1); web("umhang.kurz", M, Z); gibt("guertel"); if (a) gibt("tasche"); } else { web("bluse", t.hemd, 0, kSchnur, 1); web("rock.lang", M, Z); gibt("wickelschuhe", t.leder, 0xb9b79c); web("schulterumhang", N, Z, kSchnur); gibt("guertel"); if (a) gibt("tasche"); } break;
	case 1: if (hosen) { if (a) { gibt("hemd", t.hemd); web("fischerjacke", M, Z, 0xe2d6b8); } else web("pullover", M, Z); gibt("pluderhose", t.hose); gibt(b ? "stiefel" : "sandalen", t.leder); if (!a) gibt("guertel"); gibt("wollmuetze", 0xa9793f, 0xc99a5c); } else { gibt("bluse", t.hemd, 0, M); web("rock.kurz", M, Z); gibt(b ? "stiefel" : "sandalen", t.leder); web("schuerze", Z); web("stirnband", N); } break;
	case 2: if (hosen) { web("kittel", M, Z, kSchnur); gibt("pluderhose", t.hose); gibt("sandalen", t.leder); gibt("guertel"); gibt("strohhut", 0, 0, a ? kSchnur : 0x6f8f4e); } else { gibt("bluse", t.hemd, 0, kSchnur); web("rock.lang", M, Z); gibt("wickelschuhe", t.leder, 0xe8dcb8); gibt("wams", N, t.leder, Z); web("schuerze", Z); gibt("strohhut", 0, 0, 0x6f8f4e); } break;
	case 3: if (hosen) { gibt("hemd", t.hemd); gibt("hose", t.hose); gibt("bergstiefel", t.leder, 0xa89c86); gibt("koller", 0x6e4a34, 0x3c2a22, 0, a); gibt("armriemen", t.leder, 0x3c2a22); gibt("guertel.breit"); web("umhang.kurz", M, Z); } else { web("bluse", t.hemd, 0, M, 1); web("rock.lang", M, Z); gibt("bergstiefel", t.leder, 0xa89c86); gibt("wams", 0x5f4030, 0x3c2a22, kSchnur); gibt("armriemen", t.leder, 0x3c2a22); gibt("guertel"); if (a) gibt("tasche"); } break;
	case 4: if (hosen) { web("kittel", M, Z, 0x8a9aa6); gibt("hose", t.hose); gibt("wickelschuhe", t.leder, 0xe2e2d8); web("schaerpe", N); web("stirnband", N); if (a) web("schulterumhang", N, Z, 0xc9d4dc); } else { gibt("hemd", t.hemd); gibt("hose", t.hose); gibt("sandalen", t.leder); web("robe", M, Z, 0xc9d4dc); web("schaerpe", N); if (a) web("stirnband", N); } break;
	case 5: if (hosen) { web("pullover", M, Z); gibt("hose", t.hose); gibt("fellstiefel", 0x7d6248, 0xe6dccb); gibt("weste", 0x8a6c4c, 0xd9cbb2, kSchnur, 2); web("fingerlinge", N, Z); web("wollmuetze", N, Z); } else { web("pullover", N, Z); web("rock.kurz", M, Z); gibt("fellstiefel", 0x7d6248, 0xe6dccb); gibt("pelzkragen", a ? 0xb9a78c : 0x8d7a62, 0x5b4030); web("wollmuetze", M, Z); gibt("guertel"); if (b) web("fingerlinge", N, Z); } break;
	case 6: if (hosen) { gibt("hemd", t.hemd); gibt("hose", t.hose); gibt("stiefel", t.leder, 0x6b4c3a); gibt("koller", 0x4a3a34, 0x2c2523, 0, 2); gibt("handschuhe", t.leder); gibt("guertel", t.leder); web("stirnband", N); if (a) web("umhang.kurz", M, Z); } else { gibt("bluse", t.hemd, 0, 0x8f4a2c); web("rock.lang", M, Z); gibt("stiefel", t.leder, 0x6b4c3a); gibt("weste", N, 0x2c2523); gibt("schuerze", 0x5b4336, 0, 0, 1); web("stirnband", N); if (b) gibt("armriemen", t.leder, 0x2c2523); } break;
	default: if (hosen) { web("kittel", Z, M, kSchnur); gibt("pluderhose", t.hose); gibt("sandalen", t.leder); web("schulterumhang", M, Z, kSchnur); gibt("guertel", t.leder); web("stirnband", M); } else { gibt("hemd", t.hemd); gibt("hose", t.hose); gibt("wickelschuhe", t.leder, 0xe9d9b2); web("robe", M, Z); web("schaerpe", N); if (a) web("stirnband", N); else web("schulterumhang", N, Z, kSchnur); } break; }
	for (size_t i = 0; i < o.size(); ++i) o[i].a.seed = seed * 31u + uint32_t(i) + 1; return o;
}
} // namespace aether
