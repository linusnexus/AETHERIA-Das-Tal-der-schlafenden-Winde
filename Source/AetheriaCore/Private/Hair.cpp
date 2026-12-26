// Haar, Bart und Brauen: Auswahl, Farben, Zusammenbau des Netzes und seine Bewegung. Wachstum in HairGrow.cpp, Frisuren in HairStyle.cpp.
#include "HairGrow.h"
#include <algorithm>
#include <cmath>
#include <mutex>

namespace aether {
const std::vector<HairDef>& hairDefs() {
	static const std::vector<HairDef> d{
		{"kahl", "Kahl", 0}, {"stoppeln", "Glatze mit Stoppeln", 0}, {"kurz", "Kurz", 1}, {"scheitel", "Seitenscheitel", 1}, {"undercut", "Undercut", 1}, {"wuschel", "Wuschel", 1}, {"locken", "Locken", 2}, {"irokese", "Irokese", 1, 12}, {"knoten", "Hoher Knoten", 2, 15, true}, {"kranz", "Flechtkranz", 2, 11, true},
		{"zopf", "Langer Zopf", 3, 15, true}, {"zoepfe", "Zwei Zöpfe", 3, 13, true}, {"pony", "Pony mit Zopf", 3, 15, true}, {"offen", "Offen und lang", 3, 15}, {"dreads", "Dreadlocks", 3, 12, true}, {"reihen", "Geflochtene Reihen", 2, 13, true}, {"kapuze", "Flach anliegend", 1}, {"kinnlang", "Kinnlang", 2}, {"halb", "Halb hochgesteckt", 3, 10, true}, {"krause", "Krause Wolke", 2, 13}};
	return d;
}
const std::vector<HairDef>& beardDefs() { static const std::vector<HairDef> d{{"ohne", "Ohne", 0}, {"stoppeln", "Stoppeln", 0}, {"schnauz", "Schnauz", 1}, {"kinnbart", "Kinnbart", 1}, {"kurz", "Vollbart, kurz", 1}, {"lang", "Vollbart, lang", 3, 13}, {"geflochten", "Geflochtener Bart", 3, 13, true}, {"backen", "Backenbart", 1, 9}, {"zottel", "Zottelbart", 2, 12}}; return d; }
const std::vector<HairDef>& browDefs() { static const std::vector<HairDef> d{{"ohne", "Ohne", 0}, {"natur", "Natürlich"}, {"schmal", "Schmal geschwungen"}, {"buschig", "Buschig"}, {"gerade", "Gerade"}, {"steil", "Steil"}, {"kerbe", "Mit Kerbe"}}; return d; }
int hairIndex(const std::vector<HairDef>& d, const std::string& id) { for (size_t k = 0; k < d.size(); ++k) if (id == d[k].id) return int(k); return -1; }
const std::vector<HairTone>& hairTones() {
	static const std::vector<HairTone> t{
		{"schwarz", "Rabenschwarz", {hex(0x0f0d0e), hex(0x24201f), hex(0x3a3436, .15f)}}, {"dunkelbraun", "Dunkelbraun", {hex(0x23160f), hex(0x4a3020), hex(0x6e4a30, .2f)}}, {"braun", "Kastanie", {hex(0x3a2114), hex(0x6f4126), hex(0x96603a, .25f)}}, {"hellbraun", "Haselnuss", {hex(0x4f3520), hex(0x8a6038), hex(0xb48a55, .3f)}},
		{"blond", "Weizenblond", {hex(0x6e5330), hex(0xb89658), hex(0xdcc080, .35f)}}, {"hellblond", "Flachs", {hex(0x927a50), hex(0xd6bf8a), hex(0xeedcae, .3f)}}, {"rot", "Fuchsrot", {hex(0x5a2410), hex(0x9a4a1e), hex(0xc27030, .25f)}}, {"kupfer", "Kupfer", {hex(0x4a2416), hex(0x86482a), hex(0xb4703e, .3f)}},
		{"grau", "Eisengrau", {hex(0x3a3a3c), hex(0x77787a), hex(0xa4a5a6, .4f), .5f}}, {"weiss", "Schneeweiss", {hex(0x9a9a98), hex(0xd8d8d2), hex(0xf0f0ea, .3f), 1}}, {"silber", "Mondsilber", {hex(0x8088a0), hex(0xc4cce0), hex(0xe6ecf8, .4f)}, 2}, {"tiefblau", "Tiefenblau", {hex(0x0c1420), hex(0x1c3046), hex(0x2f5d6b, .3f)}, 4}};
	return t;
}
namespace {
float pack(Col c) { auto b = [](float x) { return float(std::clamp(int(std::sqrt(std::max(0.f, x)) * 255 + .5f), 0, 255)); }; return b(c.r) * 65536 + b(c.g) * 256 + b(c.b); }
}
BodyFx hairFx(const HairColor& c, const BodyFx& like) {
	BodyFx f = like; f.arg[0] = pack(c.root); f.arg[1] = pack(c.tip); f.arg[2] = pack(c.streak); auto q = [](float x, int n) { return float(std::clamp(int(sat(x) * float(n) + .5f), 0, n)); }; auto b4 = [](float x) { return float(std::clamp(int(std::sqrt(std::max(0.f, x)) * 15 + .5f), 0, 15)); };
	f.arg[3] = q(c.grey, 63) + 64 * q(c.streak.a, 63) + 4096 * (b4(c.band.r) * 256 + b4(c.band.g) * 16 + b4(c.band.b)); return f;
}
void hairSkin(int style, int beard, int brow, const HairColor& c, BodyLook& l) {
	const int s = style & 255; const Col grey = hex(0x9a9892); l.hair = mix(c.root, grey, sat(c.grey) * .8f); l.crop = s == 0 ? 0.f : s == 1 ? .85f : 1.f; l.stubble = beard == 1 ? .75f : beard >= 4 && beard != 7 ? .55f : 0.f; l.browInk = brow == 0 ? 0.f : 1.f;
}

std::shared_ptr<const HairMesh> hairMesh(int style, int beard, int brow, const BodyFit& fit, uint32_t rev) {
	static std::mutex lock; static std::vector<std::pair<uint64_t, std::shared_ptr<const HairMesh>>> kept; const uint64_t key = uint64_t(rev) << 32 | uint64_t(uint32_t(style) & 0xfff) << 20 | uint64_t(uint32_t(beard) & 0x3ff) << 10 | uint64_t(uint32_t(brow) & 0x3ff);
	{ std::lock_guard<std::mutex> g(lock); for (size_t i = 0; i < kept.size(); ++i) if (kept[i].first == key) { auto hit = kept[i]; kept.erase(kept.begin() + long(i)); kept.insert(kept.begin(), hit); return hit.second; } }
	if (!bodyReady() || fit.p.empty()) return nullptr; const int s = style & 255; const bool helm = (style & kUnderHelm) != 0;
	auto m = std::make_shared<HairMesh>(); m->id = "haar." + std::to_string(style) + "." + std::to_string(beard) + "." + std::to_string(brow) + "." + std::to_string(rev); m->skin = "haar"; m->bones = bodyRig(fit); m->body = int(m->bones.size());
	hair::Head head(fit); hair::Coat c(head, *m, uint32_t(s) * 7919u + 17u); hair::style(c, s, helm); c.rng = Rng(uint32_t(beard) * 104729u + 5u); hair::beard(c, beard); c.rng = Rng(uint32_t(brow) * 1299709u + 3u); hair::brows(c, brow);
	std::shared_ptr<const HairMesh> out; if (!c.item.empty()) { c.finish(); out = m; }
	std::lock_guard<std::mutex> g(lock); kept.insert(kept.begin(), {key, out}); if (kept.size() > 64) kept.pop_back(); return out;
}

// ------------------------------------------------------------------ Bewegung
void hairRest(const HairMesh& m, const std::vector<Xf>& body, std::vector<Xf>& pose) {
	const size_t n = m.bones.size(), nb = std::min(size_t(m.body), body.size()); pose.resize(n); for (size_t b = 0; b < nb; ++b) pose[b] = body[b];
	for (size_t b = nb; b < n; ++b) { const int par = m.bones[b].parent; if (par < 0 || size_t(par) >= b) { pose[b] = m.bones[b].rest; continue; } const Xf& r = m.bones[size_t(par)].rest; const Quat qi = r.q.inv(); pose[b] = pose[size_t(par)] * Xf{rot(qi, m.bones[b].rest.p - r.p), (qi * m.bones[b].rest.q).normalized()}; }
}
void HairSim::tick(const HairMesh& m, const std::vector<Xf>& body, float, const HairAir&, std::vector<Xf>& pose) { hairRest(m, body, pose); }
void HairSim::step(const HairMesh&, const std::vector<Xf>&, float, const HairAir&) {}

// ------------------------------------------------------------------ alter Zeichner und Tests
void hairGeo(const SkinMesh& m, const std::vector<Xf>& pose, const HairColor& c, int stage, V3 origin, Geo& out) {
	if (stage < 0 || size_t(stage) >= m.lod.size()) return; SkinMesh t; t.bones = m.bones; t.lod.push_back(m.lod[size_t(stage)]); const Col grey = hex(0x9a9892);
	for (SkinVertex& v : t.lod[0].v) { const float along = sat((v.v - std::floor(v.v)) / .98f), ao = v.c.a; Col q = mix(mix(c.root, c.tip, smooth(.05f, .95f, along)), grey, sat(c.grey) * .8f); v.c = {q.r * ao, q.g * ao, q.b * ao, 1}; }
	for (const SkinPart& p : t.lod[0].parts) if (p.look == 4) for (uint32_t i = p.first; i < p.first + p.count; ++i) t.lod[0].v[t.lod[0].i[i]].c = c.band;
	skinTo(t, pose, 0, origin, out);
}
} // namespace aether
