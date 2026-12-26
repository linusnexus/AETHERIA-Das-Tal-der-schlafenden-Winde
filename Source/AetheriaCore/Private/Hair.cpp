// Haar, Bart und Brauen: Auswahl, Farben, Zusammenbau des Netzes und seine Bewegung. Wachstum in HairGrow.cpp, Frisuren in HairStyle.cpp.
#include "HairGrow.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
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
namespace {
V3 restNode(const HairMesh& m, const HairChain& c, int j) { return j < c.count ? m.bones[size_t(c.first + j)].rest.p : c.tip; }
V3 rigidNode(const HairMesh& m, const std::vector<Xf>& at, const HairChain& c, int j) { if (j < c.count) return at[size_t(c.first + j)].p; const size_t b = size_t(c.first + c.count - 1); return at[b].at(rot(m.bones[b].rest.q.inv(), c.tip - m.bones[b].rest.p)); }
float segDist(V3 p, V3 a, V3 b, V3& on) { const V3 d = b - a; const float t = clampf(dot(p - a, d) / std::max(1e-9f, dot(d, d)), 0, 1); on = a + d * t; return dist(p, on); }
}
void HairSim::tick(const HairMesh& m, const std::vector<Xf>& body, float dt, const HairAir& air, std::vector<Xf>& pose) {
	hairRest(m, body, pose); if (m.chain.empty() || pose.size() < m.bones.size() || body.size() < size_t(m.body)) { p.clear(); return; }
	size_t n = 0; for (const HairChain& c : m.chain) n += size_t(c.count) + 1; const uint64_t key = uint64_t(reinterpret_cast<uintptr_t>(&m)) * 31u + n; const Xf root = body[size_t(BodyBone::Head)];
	if (air.reduced) { p.clear(); return; } // fern oder sparsam: starr am Koerper
	if (p.size() != n || of != key || last.empty() || dist(last[0].p, root.p) > 1.5f || !(dt >= 0)) { // neu, anderes Netz oder versetzt: in Ruhelage beginnen
		of = key; p.clear(); for (const HairChain& c : m.chain) for (int j = 0; j <= c.count; ++j) p.push_back(rigidNode(m, pose, c, j)); q = p; acc = 0;
		lim.assign(n * m.block.size(), 1e9f); size_t o = 0; for (const HairChain& c : m.chain) for (int j = 0; j <= c.count; ++j, ++o) for (size_t b = 0; b < m.block.size(); ++b) { V3 on; lim[o * m.block.size() + b] = segDist(restNode(m, c, j), m.block[b].a, m.block[b].b, on); }
	}
	last.assign(1, root); acc += std::min(dt, .1f); const float h = 1 / 90.f; const int want = std::min(9, int(acc / h)); { from.clear(); size_t o = 0; for (const HairChain& c : m.chain) { from.push_back(p[o]); o += size_t(c.count) + 1; } } for (int k = 0; k < want; ++k) { part = float(k + 1) / float(want); step(m, pose, h, air); acc -= h; } if (want == 9) acc = 0; // der Ansatz wandert gleichmaessig ueber die Schritte eines Bilds
	size_t o = 0; for (const HairChain& c : m.chain) { for (int i = 0; i < c.count; ++i) { const V3 was = norm(rigidNode(m, pose, c, i + 1) - rigidNode(m, pose, c, i), {0, 0, -1}), now = norm(p[o + size_t(i) + 1] - p[o + size_t(i)], was); const size_t b = size_t(c.first + i); pose[b] = Xf{p[o + size_t(i)], (Quat::between(was, now) * pose[b].q).normalized()}; } o += size_t(c.count) + 1; } // rigidNode liest pose: von oben nach unten ersetzt, der Nachfolger ist noch starr
}
void HairSim::step(const HairMesh& m, const std::vector<Xf>& at, float h, const HairAir& air) {
	clock += h; const float wet = sat(air.wet), water = sat(air.water), g = 9.81f * (1 + .5f * wet) * (1 - .93f * water), damp = mix(mix(.976f, .965f, wet), .90f, water); const size_t nb = m.block.size();
	std::vector<V3> ba(nb), bb(nb); for (size_t b = 0; b < nb; ++b) { const HairBlock& k = m.block[b]; const SkinBone& r = m.bones[size_t(k.bone)]; const Xf& x = at[size_t(k.bone)]; const Quat qi = r.rest.q.inv(); ba[b] = x.at(rot(qi, k.a - r.rest.p)); bb[b] = x.at(rot(qi, k.b - r.rest.p)); }
	size_t o = 0; std::vector<size_t> start; for (const HairChain& c : m.chain) { start.push_back(o);
		const V3 was = p[o], root = mix(from[start.size() - 1], rigidNode(m, at, c, 0), part), carry = root - was; p[o] = q[o] = root; // carry: so weit traegt der Koerper das Haar in diesem Schritt mit
		for (int j = 1; j <= c.count; ++j) { const size_t i = o + size_t(j); V3 v = carry + (p[i] - q[i] - carry) * damp; const V3 vel = v * (1 / h), gust = air.wind * (1 + .35f * std::sin(clock * 2.3f + float(i) * 1.7f) + .2f * std::sin(clock * 5.1f + float(i) * .9f));
			v += (gust - vel) * (std::min(.5f, (water > 0 ? 6.f : 1.6f) * c.air * (1 - .5f * wet) / std::max(.2f, c.mass) * h)) * h; v.z -= g * h * h; q[i] = p[i]; p[i] += v; }
		o += size_t(c.count) + 1; }
	for (int it = 0; it < 4; ++it) { size_t ci = 0; for (const HairChain& c : m.chain) { const size_t s0 = start[ci++];
		for (int j = 1; j <= c.count; ++j) { const size_t i = s0 + size_t(j); const V3 goal = rigidNode(m, at, c, j); p[i] += (goal - p[i]) * (sat(c.stiff) * .005f); // Form: schwach, die Schwere soll gewinnen, wenn der Kopf sich neigt
			const float L = dist(restNode(m, c, j), restNode(m, c, j - 1)); const V3 d = p[i] - p[i - 1]; const float l = len(d); p[i] = l > 1e-6f ? p[i - 1] + d * (L / l) : p[i - 1] + V3{0, 0, -L}; // Laenge
			for (size_t b = 0; b < nb; ++b) { V3 on; const float need = std::min(m.block[b].r + c.r, lim[i * nb + b] - .002f), dd = segDist(p[i], ba[b], bb[b], on); if (dd < need) p[i] = on + norm(p[i] - on, {-1, 0, 0}) * need; } } // Kopf, Hals, Schultern, Ruecken
		if (c.next >= 0 && size_t(c.next) < m.chain.size()) { const HairChain& e = m.chain[size_t(c.next)]; const size_t s1 = start[size_t(c.next)]; for (int j = 1; j <= std::min(c.count, e.count); ++j) { const float D = dist(restNode(m, c, j), restNode(m, e, j)); const V3 d = p[s1 + size_t(j)] - p[s0 + size_t(j)]; const float l = len(d); if (l > 1e-6f) { const V3 fix = d * ((l - D) / l * .06f); p[s0 + size_t(j)] += fix; p[s1 + size_t(j)] = p[s1 + size_t(j)] - fix; } } } } } // Nachbarn halten zusammen
	{ size_t ci = 0; for (const HairChain& c : m.chain) { const size_t s0 = start[ci++]; for (int j = 1; j <= c.count; ++j) { const size_t i = s0 + size_t(j); const float L = dist(restNode(m, c, j), restNode(m, c, j - 1)); const V3 d = p[i] - p[i - 1]; const float l = len(d); p[i] = l > 1e-6f ? p[i - 1] + d * (L / l) : p[i - 1] + V3{0, 0, -L}; } } } // zuletzt gilt die Laenge: Haar dehnt sich nicht
}

// ------------------------------------------------------------------ alter Zeichner und Tests
void hairGeo(const SkinMesh& m, const std::vector<Xf>& pose, const HairColor& c, int stage, V3 origin, Geo& out) {
	if (stage < 0 || size_t(stage) >= m.lod.size()) return; SkinMesh t; t.bones = m.bones; t.lod.push_back(m.lod[size_t(stage)]); const Col grey = hex(0x9a9892);
	for (SkinVertex& v : t.lod[0].v) { const float along = sat((v.v - std::floor(v.v)) / .98f), ao = v.c.a; Col q = mix(mix(c.root, c.tip, smooth(.05f, .95f, along)), grey, sat(c.grey) * .8f); v.c = {q.r * ao, q.g * ao, q.b * ao, 1}; }
	for (const SkinPart& p : t.lod[0].parts) if (p.look == 4) for (uint32_t i = p.first; i < p.first + p.count; ++i) t.lod[0].v[t.lod[0].i[i]].c = c.band;
	skinTo(t, pose, 0, origin, out);
}
} // namespace aether
