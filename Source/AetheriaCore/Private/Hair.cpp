// Haar, Bart und Brauen: Auswahl, Farben, Zusammenbau des Netzes und seine Bewegung. Wachstum in HairGrow.cpp, Frisuren in HairStyle.cpp.
#include "HairGrow.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>

namespace aether {
const std::vector<HairDef>& hairDefs() {
	static const std::vector<HairDef> d{
		{"kahl", "Kahl", 0, 47}, {"stoppeln", "Glatze mit Stoppeln", 0, 111}, {"kurz", "Kurz", 1, 79}, {"scheitel", "Seitenscheitel", 1, 31}, {"undercut", "Undercut", 1, 47}, {"wuschel", "Wuschel", 1, 79}, {"locken", "Locken", 2, 79}, {"irokese", "Irokese", 1, 44}, {"knoten", "Hoher Knoten", 2, 31, true}, {"kranz", "Flechtkranz", 2, 91, true},
		{"zopf", "Langer Zopf", 3, 127, true}, {"zoepfe", "Zwei Zöpfe", 3, 77, true}, {"pony", "Pony mit Zopf", 3, 15, true}, {"offen", "Offen und lang", 3, 31}, {"dreads", "Dreadlocks", 3, 44, true}, {"reihen", "Geflochtene Reihen", 2, 45, true}, {"kapuze", "Flach anliegend", 1}, {"kinnlang", "Kinnlang", 2, 31}, {"halb", "Halb hochgesteckt", 3, 26, true}, {"krause", "Krause Wolke", 2, 77},
		{"fluss", "Schläfenzöpfe, offen", 3, 16, true}, {"blaetter", "Blätterkrone", 2, 16, true}, {"strang", "Hoher Strang", 3, 32, true}, {"maehne", "Nackenmähne", 2, 32}, {"schlaufen", "Schlaufenzöpfe", 2, 64, true}, {"nackenzopf", "Nackenzopf mit Ringen", 2, 64, true}};
	return d;
}
const std::vector<HairDef>& beardDefs() { static const std::vector<HairDef> d{{"ohne", "Ohne", 0, 127}, {"stoppeln", "Stoppeln", 0, 47}, {"schnauz", "Schnauz", 1}, {"kinnbart", "Kinnbart", 1, 47}, {"kurz", "Vollbart, kurz", 1, 79}, {"lang", "Vollbart, lang", 3, 77}, {"geflochten", "Geflochtener Bart", 3, 77, true}, {"backen", "Backenbart", 1, 41}, {"zottel", "Zottelbart", 2, 108},
	{"brust", "Brustbart", 3, 64}, {"doppelt", "Zwei Bartzöpfe", 3, 64, true}, {"schnauzzoepfe", "Schnauzzöpfe", 3, 64, true}, {"dreistrang", "Drei Stränge", 2, 32, true}, {"feinstrang", "Feiner Kinnzopf", 2, 16, true}}; return d; }
const std::vector<HairDef>& browDefs() { static const std::vector<HairDef> d{{"ohne", "Ohne", 0}, {"natur", "Natürlich"}, {"schmal", "Schmal geschwungen"}, {"buschig", "Buschig"}, {"gerade", "Gerade"}, {"steil", "Steil"}, {"kerbe", "Mit Kerbe"}}; return d; }
int hairIndex(const std::vector<HairDef>& d, const std::string& id) { for (size_t k = 0; k < d.size(); ++k) if (id == d[k].id) return int(k); return -1; }
const std::vector<HairTone>& hairTones() {
	static const std::vector<HairTone> t{
		{"schwarz", "Rabenschwarz", {hex(0x0f0d0e), hex(0x24201f), hex(0x3a3436, .15f)}, 127}, {"dunkelbraun", "Dunkelbraun", {hex(0x23160f), hex(0x4a3020), hex(0x6e4a30, .2f)}, 111}, {"braun", "Kastanie", {hex(0x3a2114), hex(0x6f4126), hex(0x96603a, .25f)}, 95}, {"hellbraun", "Haselnuss", {hex(0x4f3520), hex(0x8a6038), hex(0xb48a55, .3f)}},
		{"blond", "Weizenblond", {hex(0x6e5330), hex(0xb89658), hex(0xdcc080, .35f)}, 95}, {"hellblond", "Flachs", {hex(0x927a50), hex(0xd6bf8a), hex(0xeedcae, .3f)}, 31}, {"rot", "Fuchsrot", {hex(0x5a2410), hex(0x9a4a1e), hex(0xc27030, .25f)}, 111}, {"kupfer", "Kupfer", {hex(0x4a2416), hex(0x86482a), hex(0xb4703e, .3f)}, 95},
		{"grau", "Eisengrau", {hex(0x3a3a3c), hex(0x77787a), hex(0xa4a5a6, .4f), .5f}, 111}, {"weiss", "Schneeweiss", {hex(0x9a9a98), hex(0xd8d8d2), hex(0xf0f0ea, .3f), 1}, 127}, {"silber", "Mondsilber", {hex(0x8088a0), hex(0xc4cce0), hex(0xe6ecf8, .4f)}, 18}, {"tiefblau", "Tiefenblau", {hex(0x0c1420), hex(0x1c3046), hex(0x2f5d6b, .3f)}, 4},
		{"birke", "Birkenrinde", {hex(0x6a6256), hex(0xc9bfa6), hex(0xefe8d4, .4f)}, 16}, {"rost", "Rostrot", {hex(0x2e1610), hex(0x6a3020), hex(0x91503a, .3f)}, 96}, {"kohle", "Kalte Kohle", {hex(0x1a1c1c), hex(0x34383a), hex(0x565c5e, .3f)}, 32}};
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
	const int s = style & 255; const Col grey = hex(0x9a9892); l.hair = mix(c.root, grey, sat(c.grey) * .8f); l.crop = s == 0 ? 0.f : s == 1 ? .85f : 1.f; l.stubble = beard == 1 ? .75f : beard == 12 ? .60f : beard >= 4 && beard != 7 && beard != 13 ? 1.f : 0.f; /* unter dem Vollbart dunkler Grund, sonst scheint zwischen den Haaren Haut durch */ l.browInk = brow == 0 ? 0.f : 1.f;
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
constexpr float kPush = .006f; // hoechstens so weit weicht ein Knoten je Durchgang aus: wer durch eine neue Haltung im Koerper steckt, wird hinausgeschoben, nicht geschleudert
float HairDome::at(V3 d) const {
	if (r.empty()) return 0; const float a = (std::atan2(d.y, d.x) + kPi) / kTau * NA - .5f, e = clampf((std::asin(clampf(d.z, -1, 1)) + kPi / 2) / kPi * NE - .5f, 0, NE - 1.001f); const int i = int(std::floor(a)), j = int(e); const float s = a - float(i), t = e - float(j);
	auto g = [&](int x, int y) { return r[size_t(y) * NA + size_t((x + NA) % NA)]; }; return mix(mix(g(i, j), g(i + 1, j), s), mix(g(i, j + 1), g(i + 1, j + 1), s), t);
}
bool HairSim::skull(const HairMesh& m, const Xf& head, size_t i) {
	const SkinBone& r = m.bones[size_t(BodyBone::Head)]; const V3 mid = head.at(rot(r.rest.q.inv(), m.dome.mid - r.rest.p)), v = p[i] - mid; const float l = len(v); if (l > .17f * m.dome.k) return false; const V3 d = l > 1e-5f ? rot((r.rest.q * head.q.inv()).normalized(), v * (1 / l)) : V3{-1, 0, 0};
	const float need = m.dome.at(d) + own[i]; if (l >= need) return false;
	const float to = std::min(need, l + kPush); const V3 now = mid + (l > 1e-5f ? v * (to / l) : rot(head.q, {-to, 0, 0})); hit[i] = norm(now - p[i], hit[i]); p[i] = now; return true;
}
void HairSim::tick(const HairMesh& m, const std::vector<Xf>& body, float dt, const HairAir& air, std::vector<Xf>& pose) {
	hairRest(m, body, pose); if (m.chain.empty() || pose.size() < m.bones.size() || body.size() < size_t(m.body)) { p.clear(); return; }
	size_t n = 0; for (const HairChain& c : m.chain) n += size_t(c.count) + 1; const uint64_t key = uint64_t(reinterpret_cast<uintptr_t>(&m)) * 31u + n; const Xf root = body[size_t(BodyBone::Head)];
	if (air.reduced) { p.clear(); return; } // fern oder sparsam: starr am Koerper
	if (p.size() != n || of != key || last.empty() || dist(last[0].p, root.p) > 1.5f || std::max(dist(rot(last[0].q, {1, 0, 0}), rot(root.q, {1, 0, 0})), dist(rot(last[0].q, {0, 0, 1}), rot(root.q, {0, 0, 1}))) > .85f || !(dt >= 0)) { // neu, anderes Netz, versetzt oder in einem Bild ueber 50 Grad gedreht (Filmschnitt): in Ruhelage beginnen, sonst bleibt eine Straehne quer im Gesicht
		of = key; p.clear(); for (const HairChain& c : m.chain) for (int j = 0; j <= c.count; ++j) p.push_back(rigidNode(m, pose, c, j)); vel.assign(n, V3{}); going = V3{}; last.assign(1, root); still = 0;
		lim.assign(n * m.block.size(), 1e9f); size_t o = 0; for (const HairChain& c : m.chain) for (int j = 0; j <= c.count; ++j, ++o) for (size_t b = 0; b < m.block.size(); ++b) { V3 on; lim[o * m.block.size() + b] = segDist(restNode(m, c, j), m.block[b].a, m.block[b].b, on); }
			own.clear(); reach.clear(); for (const HairChain& c : m.chain) for (int j = 0; j <= c.count; ++j) { const V3 v = restNode(m, c, j) - m.dome.mid; const float l = len(v); own.push_back(std::min(c.r, l - m.dome.at(norm(v)) - .0005f)); reach.push_back(j ? dist(restNode(m, c, j), restNode(m, c, j - 1)) : 0); }
	}
	const Xf torso = body[size_t(BodyBone::Spine3)]; auto far = [](const Xf& a, const Xf& b) { return std::max(dist(a.p, b.p), .4f * dist(rot(a.q, {1, 0, 0}), rot(b.q, {1, 0, 0})) + .4f * dist(rot(a.q, {0, 0, 1}), rot(b.q, {0, 0, 1}))); };
	if (asleep() && far(root, bed) < .004f && far(torso, chest) < .004f && dist(air.wind, breeze) < .15f && air.water <= 0) { // schlaeft: mit dem Kopf mitgetragen
		const Quat turn = (root.q * last[0].q.inv()).normalized(); for (V3& x : p) x = root.p + rot(turn, x - last[0].p); vel.assign(n, V3{}); going = V3{}; last[0] = root; }
	else {
	const Xf before = last[0]; if (asleep()) still = 0; if (dt > 1e-5f) { // gerechnet wird im Rahmen, der mit dem Kopf wandert: Haar und Hindernisse bleiben auch im schnellen Lauf beisammen
		const float span = std::min(dt, .1f); const int want = std::clamp(int(std::ceil(span * 90 - .01f)), 1, 9); const float h = span / float(want); const V3 shift = root.p - before.p, speed = shift * (1 / dt); V3 kick = (going - speed) * .85f; { const float l = len(kick); if (l > 5) kick = kick * (5 / l); } going = speed; // wer anfaehrt oder bremst, laesst das Haar zurueck oder voraus
		for (size_t i = 0; i < n; ++i) { p[i] += shift; vel[i] += kick; } prev = p; from.clear(); { size_t o = 0; for (const HairChain& c : m.chain) { from.push_back(p[o]); o += size_t(c.count) + 1; } }
		for (int k = 0; k < want; ++k) step(m, pose, h, float(k + 1) / float(want), air); last[0] = root;
		float stir = far(root, before); for (size_t i = 0; i < n; ++i) stir = std::max(stir, dist(p[i], prev[i])); still = stir < .00025f && len(air.wind) < .4f && air.water <= 0 ? still + 1 : 0; if (asleep()) { bed = root; chest = torso; breeze = air.wind; } } }
	size_t o = 0; for (const HairChain& c : m.chain) { for (int i = 0; i < c.count; ++i) { const V3 was = norm(rigidNode(m, pose, c, i + 1) - rigidNode(m, pose, c, i), {0, 0, -1}), now = norm(p[o + size_t(i) + 1] - p[o + size_t(i)], was); const size_t b = size_t(c.first + i); pose[b] = Xf{p[o + size_t(i)], (Quat::between(was, now) * pose[b].q).normalized()}; } o += size_t(c.count) + 1; } // rigidNode liest pose: von oben nach unten ersetzt, der Nachfolger ist noch starr
}
void HairSim::step(const HairMesh& m, const std::vector<Xf>& at, float h, float part, const HairAir& air) {
	clock += h; const float wet = sat(air.wet), water = sat(air.water), g = 9.81f * (1 + .5f * wet) * (1 - .93f * water), damp = std::exp(-h * mix(mix(3.6f, 4.8f, wet), 9.5f, water)); const size_t nb = m.block.size(); const Xf& head = at[size_t(BodyBone::Head)];
	ba.resize(nb); bb.resize(nb); for (size_t b = 0; b < nb; ++b) { const HairBlock& k = m.block[b]; const SkinBone& r = m.bones[size_t(k.bone)]; const Xf& x = at[size_t(k.bone)]; const Quat qi = r.rest.q.inv(); ba[b] = x.at(rot(qi, k.a - r.rest.p)); bb[b] = x.at(rot(qi, k.b - r.rest.p)); }
	hit.assign(p.size(), V3{}); q = p; start.clear(); size_t o = 0; for (const HairChain& c : m.chain) { p[o] = mix(from[start.size()], rigidNode(m, at, c, 0), part); start.push_back(o); // der Ansatz wandert gleichmaessig ueber die Schritte eines Bilds
		const float grip = std::min(.5f, (water > 0 ? 6.f : 1.6f) * c.air * (1 - .5f * wet) / std::max(.2f, c.mass) * h);
		for (int j = 1; j <= c.count; ++j) { const size_t i = o + size_t(j); V3& w = vel[i]; w = w * damp; const V3 gust = air.wind * (1 + .35f * std::sin(clock * 2.3f + float(i) * 1.7f) + .2f * std::sin(clock * 5.1f + float(i) * .9f)); w += (gust - going - w) * grip; w.z -= g * h; const float l = len(w); if (l > 6) w = w * (6 / l); p[i] += w * h; }
		o += size_t(c.count) + 1; }
	auto link = [&](size_t i) { const V3 d = p[i] - p[i - 1]; const float l = len(d); p[i] = l > 1e-6f ? p[i - 1] + d * (reach[i] / l) : p[i - 1] + V3{0, 0, -reach[i]}; };
	for (int it = 0; it < 4; ++it) for (size_t ci = 0; ci < m.chain.size(); ++ci) { const HairChain& c = m.chain[ci]; const size_t s0 = start[ci];
		for (int j = 1; j <= c.count; ++j) { const size_t i = s0 + size_t(j); p[i] += (rigidNode(m, at, c, j) - p[i]) * (sat(c.stiff) * .005f); link(i); skull(m, head, i); // Form: schwach, die Schwere soll gewinnen, wenn der Kopf sich neigt. Dann Laenge, Kopf
			for (size_t b = 0; b < nb; ++b) { V3 on; const float need = std::min(m.block[b].r + c.r, lim[i * nb + b] - .002f), dd = segDist(p[i], ba[b], bb[b], on); if (dd < need) { const V3 now = on + norm(p[i] - on, {-1, 0, 0}) * std::min(need, dd + kPush); hit[i] = norm(now - p[i], hit[i]); p[i] = now; } } } // Hals, Schultern, Ruecken
		if (c.next >= 0 && size_t(c.next) < m.chain.size()) { const HairChain& e = m.chain[size_t(c.next)]; const size_t s1 = start[size_t(c.next)]; for (int j = 1; j <= std::min(c.count, e.count); ++j) { const float D = dist(restNode(m, c, j), restNode(m, e, j)); const V3 d = p[s1 + size_t(j)] - p[s0 + size_t(j)]; const float l = len(d); if (l > 1e-6f) { const V3 fix = d * ((l - D) / l * .06f); p[s0 + size_t(j)] += fix; p[s1 + size_t(j)] = p[s1 + size_t(j)] - fix; } } } } // Nachbarn halten zusammen
	for (size_t ci = 0; ci < m.chain.size(); ++ci) for (int j = 1; j <= m.chain[ci].count; ++j) { const size_t i = start[ci] + size_t(j); for (int t = 0; t < 4; ++t) { link(i); if (t == 3 || !skull(m, head, i)) break; } } // zuletzt gilt die Laenge: Haar dehnt sich nicht
	for (size_t i = 0; i < p.size(); ++i) { V3 w = (p[i] - q[i]) * (1 / h); if (dot(hit[i], hit[i]) > .5f) w = (w - hit[i] * dot(w, hit[i])) * std::exp(-h * 20); const float l = len(w); vel[i] = l > 4.5f ? w * (4.5f / l) : w; } // wer anliegt, gleitet mit Reibung und prallt nicht ab
}

// ------------------------------------------------------------------ alter Zeichner und Tests
void hairGeo(const SkinMesh& m, const std::vector<Xf>& pose, const HairColor& c, int stage, V3 origin, Geo& out) {
	if (stage < 0 || size_t(stage) >= m.lod.size()) return; SkinMesh t; t.bones = m.bones; t.lod.push_back(m.lod[size_t(stage)]); const Col grey = hex(0x9a9892);
	for (SkinVertex& v : t.lod[0].v) { const float along = sat((v.v - std::floor(v.v)) / .98f), ao = v.c.a; Col q = mix(mix(c.root, c.tip, smooth(.05f, .95f, along)), grey, sat(c.grey) * .8f); v.c = {q.r * ao, q.g * ao, q.b * ao, 1}; }
	for (const SkinPart& p : t.lod[0].parts) if (p.look == 4) for (uint32_t i = p.first; i < p.first + p.count; ++i) t.lod[0].v[t.lod[0].i[i]].c = c.band;
	skinTo(t, pose, 0, origin, out);
}
} // namespace aether
