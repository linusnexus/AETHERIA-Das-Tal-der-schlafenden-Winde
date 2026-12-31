// Doerfer der acht Gebiete: Liste, Bau an Ort und Stelle, Tagesplaene, Handel. Was ein Dorf ausmacht, steht in seinen eigenen Dateien.
#include "Aether/Hamlet.h"
#include "Aether/Figure.h"
#include "Aether/Game.h"
#include "Leben.h"
#include "Volkshaus.h"
#include <cstring>
#include <map>
#include <memory>
#include <set>

namespace aether {
// ------------------------------------------------------------------ Listen
const std::vector<HamletDef>& hamlets() {
	static const std::vector<HamletDef> v = [] { std::vector<HamletDef> o; for (HamletDef (*f)() : {hamletHeimholz, hamletEbbe, hamletWindhalm, hamletRosenried, hamletSiebenwimpel, hamletWinterruh, hamletAschbrunn, hamletStundenbrunn, hamletElfendorf, hamletOrkdorf, hamletZwergenstadt}) if (HamletDef d = f(); !d.houses.empty()) { leben::einrichten(d, !std::strcmp(d.id, "hallgrund") ? 18 /* eigene Farben */ : int(o.size())); o.push_back(std::move(d)); } return o; }();
	return v;
}
const HouseKind* houseKind(const std::string& id) { for (const HamletDef& H : hamlets()) for (const HouseKind& K : H.kinds) if (id == K.id) return &K; return nullptr; }
static size_t gFirst = 0; // so viele alte Doerfer stehen in villages() davor
std::vector<VillageDef> withHamlets(std::vector<VillageDef> v) {
	gFirst = v.size(); for (const HamletDef& H : hamlets()) { const LandSite* s = landSite(H.site); VillageDef d{H.id, H.name, H.hello, H.biome, Realm::Valley, s ? s->p : V2{}, nullptr, {}, {}}; d.far = true; d.weit = H.raum / kHamletR; v.push_back(std::move(d)); } return v;
}
int hamletOf(size_t village) { const size_t n = villages().size(); return village >= gFirst && village < n ? int(village - gFirst) : -1; }
std::vector<FolkDef> withHamlets(std::vector<FolkDef> d) {
	const size_t first = villages().size() - hamlets().size(); size_t h = 0; const auto put = [&](std::vector<FolkDef> q, const char* site) { if (h < hamlets().size() && std::string(hamlets()[h].site) == site) { for (FolkDef& p : q) { p.village = int(first + h); d.push_back(std::move(p)); } ++h; } };
	put(folkHeimholz(), "dorf.nebel"); put(folkEbbe(), "dorf.kueste"); put(folkWindhalm(), "dorf.gras"); put(folkRosenried(), "dorf.dorn"); put(folkSiebenwimpel(), "dorf.glas"); put(folkWinterruh(), "dorf.frost"); put(folkAschbrunn(), "dorf.asche"); put(folkStundenbrunn(), "dorf.uhr");
	const auto dazu = [&](std::vector<FolkDef> q, const char* site) { for (size_t i = 0; i < hamlets().size(); ++i) if (std::string(hamlets()[i].site) == site) for (FolkDef& p : q) { p.village = int(first + i); d.push_back(std::move(p)); } }; dazu(folkElfen(), "dorf.nebel"); dazu(folkOrks(), "dorf.glas"); dazu(folkZwerge(), "dorf.frost"); // Zugezogene hinter allen, damit die alten Nummern bleiben
	dazu(folkElfendorf(), "dorf.elfen"); dazu(folkOrkdorf(), "dorf.orks"); dazu(folkZwergenstadt(), "dorf.zwerge"); return d; // und dahinter die Doerfer der Voelker
}

// ------------------------------------------------------------------ Stuecke
static uint32_t seedOf(const std::string& s) { uint32_t h = 2166136261u; for (const char c : s) h = (h ^ uint8_t(c)) * 16777619u; return h | 1u; }
// Stubenwaende altern: unten abgenutzt und dunkel, oben vom Rauch getoent, je naeher am Herd desto mehr. Hohe Wandstuecke bekommen dafuer in 60 cm Hoehe eine Naht
static void patina(Geo& g, const HousePlan& p) {
	if (p.doors.empty()) return; std::vector<float> boden; for (const HouseNode& n : p.nodes) if (n.id != "vor") boden.push_back(n.p.z); if (boden.empty()) return; std::sort(boden.begin(), boden.end());
	const auto unter = [&](float z) { float o = boden[0]; for (const float b : boden) if (b < z + .3f) o = b; return o; };
	for (const Mat m : {Mat::Plaster, Mat::Floor, Mat::Planks}) { Mesh& M = g[m]; std::vector<uint32_t> ix; ix.reserve(M.i.size()); std::vector<uint8_t> wand(M.v.size(), 0);
		for (size_t t = 0; t + 2 < M.i.size(); t += 3) { uint32_t q[3] = {M.i[t], M.i[t + 1], M.i[t + 2]}; float lo = 1e9f, hi = -1e9f, breit = 0; for (const uint32_t i : q) { lo = std::min(lo, M.v[i].p.z); hi = std::max(hi, M.v[i].p.z); breit = std::max(breit, len(flat(M.v[i].p - M.v[q[0]].p))); } if (hi - lo > .5f && breit < .95f && std::fabs(M.v[q[0]].n.z) < .35f) for (const uint32_t i : q) wand[i] = 1; /* schmale Bretter: nur Farbe */ if (hi - lo < .5f || breit < .95f || std::fabs(M.v[q[0]].n.z) > .35f) { ix.insert(ix.end(), q, q + 3); continue; }
			const float zs = unter(lo) + .6f; std::vector<uint32_t> u, o; const auto ecke = [&](uint32_t a, uint32_t b) { const Vertex A = M.v[a], B = M.v[b]; const float w = (zs - A.p.z) / (B.p.z - A.p.z); Vertex v; v.p = mix(A.p, B.p, w); v.n = norm(mix(A.n, B.n, w)); v.u = mix(A.u, B.u, w); v.v = mix(A.v, B.v, w); v.c = mix(A.c, B.c, w); v.c.a = mix(A.c.a, B.c.a, w); wand.push_back(1); return M.add(v); };
			for (int e = 0; e < 3; ++e) { const uint32_t a = q[e], b = q[(e + 1) % 3]; const bool ua = M.v[a].p.z < zs, ub = M.v[b].p.z < zs; (ua ? u : o).push_back(a); if (ua != ub) { const uint32_t s = ecke(a, b); u.push_back(s); o.push_back(s); } }
			for (const std::vector<uint32_t>* f : {&u, &o}) for (size_t e = 1; e + 1 < f->size(); ++e) { ix.push_back((*f)[0]); ix.push_back((*f)[e]); ix.push_back((*f)[e + 1]); } for (const uint32_t i : q) wand[i] = 1; }
		M.i = std::move(ix); for (size_t i = 0; i < M.v.size(); ++i) if (wand[i]) { Vertex& v = M.v[i]; const float h = v.p.z - unter(v.p.z); float k = mix(.66f, 1.f, smooth(-.05f, .6f, h)) * mix(1.f, .90f, smooth(1.6f, 2.8f, h)); for (const V3& q : p.hearths) k *= mix(.55f, 1.f, sat(len(V2{v.p.x - q.x, v.p.y - q.y}) / 1.7f + (h < .9f ? .6f : 0.f))); v.c.r *= k; v.c.g *= k * mix(.96f, 1.f, k); v.c.b *= k * mix(.88f, 1.f, k); } }
}
// Aussen altern: Daecher setzen Moos, Flechten, Russ oder Sand an und haengen leicht durch, Waende dunkeln am Fuss vom Spritzwasser. Kostet kein Dreieck, nur Farbe und ein paar Zentimeter
static void wetter(Geo& g, const HousePlan& p, const char* id) {
	struct Klima { const char* kurz; Col dach; float viel; Col fuss; }; static const Klima all[] = {{"hz.", hex(0x4d5f2c), .55f, hex(0x3a4226)}, {"eb.", hex(0x6c7560), .40f, hex(0x46503f)}, {"wh.", hex(0xb09a58), .38f, hex(0x6d5c3c)}, {"ro.", hex(0x6a7a42), .48f, hex(0x4a4030)}, {"sw.", hex(0x8d9270), .42f, hex(0x5b5f64)}, {"wr.", hex(0x7f8a86), .38f, hex(0x6f7a84)}, {"ab.", hex(0x3e3835), .50f, hex(0x3b3330)}, {"sb.", hex(0xd0b080), .50f, hex(0xb08e60)}};
	const Klima* w = nullptr; for (const Klima& k : all) if (std::string(id).rfind(k.kurz, 0) == 0) w = &k; if (!w || p.doors.empty()) return; const float ph = float(seedOf(id) % 628u) * .01f;
	const auto fleck = [&](V3 q) { return std::sin(q.x * 1.7f + q.y * 1.1f + ph) * std::sin(q.y * 2.1f - q.z * 1.3f + ph * 2) + .55f * std::sin(q.x * 4.3f + q.z * 3.7f + ph) * std::sin(q.y * 4.9f - ph); };
	for (const Mat m : {Mat::Shingle, Mat::Planks, Mat::Stone, Mat::Plaster, Mat::Floor, Mat::Timber, Mat::Log, Mat::Leather, Mat::Cloth}) for (Vertex& v : g[m].v) { const float n = fleck(v.p); float k = 1 + .07f * n; const bool dach = v.n.z > .22f && v.n.z < .985f && v.p.z > 2.f; float t = dach && m != Mat::Cloth ? w->viel * smooth(.25f, 1.05f, n) : 0; Col q = w->dach;
		if (std::fabs(v.n.z) < .3f && m != Mat::Cloth) { k *= mix(.80f, 1.f, smooth(0.f, .8f, v.p.z)); t = .30f * (1 - smooth(-.1f, .55f, v.p.z)); q = w->fuss; } v.c.r = mix(v.c.r * k, q.r, t); v.c.g = mix(v.c.g * k, q.g, t); v.c.b = mix(v.c.b * k, q.b, t); }
	for (Mesh& m : g.m) for (Vertex& v : m.v) if (v.p.z > 2.4f) v.p.z += .032f * smooth(2.4f, 3.2f, v.p.z) * (1 + .7f * std::sin(v.p.x * 1.15f + ph) * std::sin(v.p.y * .95f + ph * 2) + .3f * std::sin(v.p.x * 2.6f - v.p.y * 1.9f + ph)); // First und Traufe sind nie ganz gerade
}
static void make(const HouseKind& K, Block& b, HousePlan& p) {
	const uint32_t s = seedOf(K.id); b.id = K.id; Kit full(b.full, {}, s), room(b.room, {}, s + 2), away(b.away, {}, s + 4), fein(b.fein, {}, s + 6); away.collide = false; room.klein = &b.fein; full.kante = .0155f; room.kante = fein.kante = .0125f; K.build(full, {room, away, p, fein}); patina(b.room, p); wetter(b.full, p, K.id);
	V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; for (const Geo* g : {&b.full, &b.room, &b.fein, &b.away}) for (const Mesh& m : g->m) for (const Vertex& v : m.v) { lo = vmin(lo, v.p); hi = vmax(hi, v.p); } if (lo.x < hi.x) { b.mid = (lo + hi) * .5f; for (const Geo* g : {&b.full, &b.room, &b.fein, &b.away}) for (const Mesh& m : g->m) for (const Vertex& v : m.v) b.r = std::max(b.r, dist(v.p, b.mid)); }
}
static const HousePlan& planOf(const char* kind) { // Plaetze und Lampen eines Stuecks, ohne Netze zu behalten
	static std::map<std::string, HousePlan> all; const auto it = all.find(kind); if (it != all.end()) return it->second; HousePlan& p = all[kind]; if (const HouseKind* K = houseKind(kind)) { Block b; make(*K, b, p); } return p;
}

const HousePlan& housePlan(const char* kind) { return planOf(kind); }

// ------------------------------------------------------------------ Lage
struct Moved { bool on = false; Xf x; };
static std::vector<Moved>& moved() { static std::vector<Moved> m(hamlets().size()); return m; }
static std::vector<std::unique_ptr<HamletPlan>>& plans() { static std::vector<std::unique_ptr<HamletPlan>> p(hamlets().size()); return p; }
void hamletMove(size_t h, const Xf* at) { moved()[h] = at ? Moved{true, *at} : Moved{}; plans()[h].reset(); }
static Xf local(const HamletHouse& q) { return {{q.at.x, q.at.y, 0}, qYaw(rad(q.deg))}; }
struct Piece { const char* kind; Xf x; std::string pre; /* "" Dorf selbst, "laden." Haus; "-": namenlos */ const char* joint; };
static std::vector<Piece> pieces(const HamletDef& H) {
	std::vector<Piece> o{{H.ground, {}, "", nullptr}}; for (const HamletHouse& q : H.houses) { o.push_back({q.kind, local(q), std::string(q.id) + ".", q.joint}); if (q.decor) o.push_back({q.decor, local(q), std::string(q.id) + ".", nullptr}); }
	for (const HamletItem& q : H.items) o.push_back({q.kind, {q.at, qYaw(rad(q.deg))}, *q.id ? std::string(q.id) + "." : "-", q.joint}); return o;
}
const HamletPlan& hamletPlan(size_t h) {
	std::unique_ptr<HamletPlan>& P = plans()[h]; if (P) return *P; P = std::make_unique<HamletPlan>(); const HamletDef& H = hamlets()[h]; const LandSite* s = landSite(H.site);
	if (moved()[h].on) P->at = moved()[h].x; else if (s) P->at = {{s->p.x, s->p.y, s->z}, qYaw(s->yaw)}; const std::string dorf = std::string(H.id) + ".";
	for (const HamletHouse& q : H.houses) P->houses.push_back(P->at * local(q));
	for (const Piece& q : pieces(H)) { const Xf X = P->at * q.x; const float yaw = yawOf(X.dir({1, 0, 0})); const HousePlan& B = planOf(q.kind); for (const V3& p : B.smokes) P->smokes.push_back(X.at(p)); for (const V3& p : B.hearths) P->hearths.push_back(X.at(p)); for (const Flamme& f : B.flammen) P->flammen.push_back({X.at(f.p), f.s, f.draussen}); if (q.pre == "-") continue;
		for (const HouseSpot& p : B.spots) P->spots.push_back({q.pre + p.id, dorf + q.pre + p.node, X.at(p.p), wrapPi(p.yaw + yaw), p.act, p.dry});
		for (const HouseTrade& t : B.trades) { HamletTrade o{t.kind, std::string(t.kind == Trade::Shop ? "laden." : t.kind == Trade::Smith ? "schmied." : "rast.") + H.id, X.at(t.p), -1}; const auto& F = folkDefs(); for (size_t i = 0; i < F.size() && o.keeper < 0; ++i) if (F[i].trade == t.kind && hamletOf(size_t(std::max(0, F[i].village))) == int(h)) o.keeper = int(i); P->trades.push_back(std::move(o)); } }
	return *P;
}
float hamletRand(size_t village, V3 p) { const int h = hamletOf(village); if (h < 0) return 1e9f; const HamletDef& H = hamlets()[size_t(h)]; const V3 c = villageMid(village); const float dz = p.z - c.z; return dz > -H.tief && dz < H.hoch ? distXY(p, c) * kHamletR / H.raum : 1e9f; }
bool hamletSite(float x, float y, float m) {
	static const std::vector<float> weit = [] { std::vector<float> w; for (const HamletDef& H : hamlets()) { float r = H.raum + 20; for (const HamletItem& e : H.items) r = std::max(r, len(V2{e.at.x, e.at.y}) + 7); w.push_back(r); } return w; }(); // auch was ausserhalb des Dorfs steht (Ahnenbaeume von Hochlaub)
	for (size_t h = 0; h < hamlets().size(); ++h) { const HamletDef& H = hamlets()[h]; const V3 p = hamletPlan(h).at.toLocal({x, y, 0}); const V2 q{p.x, p.y}; if (len(q) > weit[h] + m) continue;
		for (const HamletHouse& e : H.houses) if (const HouseKind* K = houseKind(e.kind)) { const V3 a = local(e).toLocal({q.x, q.y, 0}); if (std::fabs(a.x) < K->size.x + .8f + m && std::fabs(a.y) < K->size.y + .8f + m) return true; }
		for (const HamletItem& e : H.items) if (const HouseKind* K = houseKind(e.kind)) if (len(q - V2{e.at.x, e.at.y}) < std::max(K->size.x, K->size.y) + .2f + m) return true;
		for (const HamletLane& e : H.lanes) { const V2 d = e.b - e.a; const float t = sat(dot(q - e.a, d) / std::max(1e-6f, dot(d, d))); if (len(q - (e.a + d * t)) < e.r + m) return true; } }
	return false;
}

// ------------------------------------------------------------------ Tuer: Bretter unter einem Bogen, Guckloch, holzerne Baender
static void hamletDoor(World& w, const Xf& X, const HouseDoor& D, const std::string& id) {
	Dyn d; d.id = "door." + id; const Xf F = X * Xf{D.at, qYaw(D.yaw)}; d.rest = F * Xf{{0, -D.w * .5f, .02f}, qYaw(kPi * .5f)}; Kit k(d.geo, {}, seedOf(id)); k.collide = false; // Angel links, Blatt laeuft nach +X, aussen ist -Y
	const int n = 5; const float bw = D.w / float(n), r = D.w * .5f; const auto top = [&](float x) { return D.arch ? D.h - r * .55f * (1 - std::sqrt(std::max(0.f, 1 - sqr((x - r) / (r * 1.02f))))) : D.h; };
	for (int i = 0; i < n; ++i) { const float x0 = bw * float(i) + .005f, x1 = bw * float(i + 1) - .005f, z0 = top(x0), z1 = top(x1), t = .028f; const Col c = k.vary(D.paint, .16f); for (const float s : {-1.f, 1.f}) { const V3 a{x0, s * t, 0}, b{x1, s * t, 0}, e{x1, s * t, z1}, f{x0, s * t, z0}; if (s < 0) k.quad(Mat::Planks, a, b, e, f, c); else k.quad(Mat::Planks, b, a, f, e, c); } k.quad(Mat::Planks, {x0, -t, z0}, {x1, -t, z1}, {x1, t, z1}, {x0, t, z0}, c * .8f); if (i == 0) k.quad(Mat::Planks, {x0, t, 0}, {x0, -t, 0}, {x0, -t, z0}, {x0, t, z0}, c); if (i == n - 1) k.quad(Mat::Planks, {x1, -t, 0}, {x1, t, 0}, {x1, t, z1}, {x1, -t, z1}, c); }
	for (int i = 1; i < n; ++i) { const float x = bw * float(i), z = top(x) - .01f; const Col c = D.paint * .34f; for (const float s : {-1.f, 1.f}) { const float y = s * .016f, a = x - .009f, b = x + .009f; if (s < 0) k.quad(Mat::Planks, {a, y, 0}, {b, y, 0}, {b, y, z}, {a, y, z}, c); else k.quad(Mat::Planks, {b, y, 0}, {a, y, 0}, {a, y, z}, {b, y, z}, c); } } // Feder in der Fuge: niemand schaut hindurch
	for (const float z : {.34f, D.h - .62f}) for (const float s : {-1.f, 1.f}) k.box(Mat::Timber, {D.w * .46f, s * .042f, z}, {D.w * .43f, .014f, .055f}, k.vary(hex(0x3f3024), .1f)); // Baender aus Astholz
	for (const float s : {-1.f, 1.f}) { k.lathe(Mat::Timber, {r, s * .032f, D.h * .74f}, {{.15f, 0}, {.15f, .03f}, {.105f, .03f}, {.105f, 0}}, 12, hex(0x4a3828), lookQuat({0, 0, 1}, {0, s, 0})); k.lathe(Mat::Glass, {r, s * .031f, D.h * .74f}, {{.108f, 0}, {0, .001f}}, 12, {.5f + .5f * F.dir({s < 0 ? 1.f : -1.f, 0, 0}).x, .5f + .5f * F.dir({s < 0 ? 1.f : -1.f, 0, 0}).y, 1, 1}, lookQuat({0, 0, 1}, {0, s, 0})); k.path(Mat::Timber, {{D.w - .13f, s * .03f, .92f}, {D.w - .13f, s * .085f, .97f}, {D.w - .13f, s * .085f, 1.12f}, {D.w - .13f, s * .03f, 1.17f}}, .014f, 5, hex(0x7a5c3a)); } // Griff aus einer Astgabel
	Door o; o.id = id; o.label = D.label; o.dyn = int(w.dyn.size()); o.half = {D.w * .5f, .05f, D.h * .5f}; o.center = d.rest.at({D.w * .5f, 0, D.h * .5f}); o.yaw = yawOf(d.rest.dir({1, 0, 0})); w.dyn.push_back(std::move(d)); w.doors.push_back(o);
}

// ------------------------------------------------------------------ Bau
static int block(World& w, const char* kind) { for (size_t i = 0; i < w.blocks.size(); ++i) if (w.blocks[i].id == kind) return int(i); const HouseKind* K = houseKind(kind); if (!K) return -1; Block b; HousePlan p; make(*K, b, p); w.blocks.push_back(std::move(b)); return int(w.blocks.size()) - 1; }
void hamletHouse(World& w, Geo& g, const char* kind, const Xf& X, const std::string& pre) { // ein einzelnes Haus ausserhalb der Doerfer, als eigenes Netz: Huelle, Einrichtung, Tueren, Lampen, Wegpunkte
	const HouseKind* K = houseKind(kind); if (!K) return; Block b; HousePlan p; make(*K, b, p); for (const Geo* q : {&b.full, &b.room, &b.fein}) { for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!q->m[m].empty()) g.m[m].append(q->m[m], X); for (const Tri& c : q->col) g.col.push_back({X.at(c.a), X.at(c.b), X.at(c.c), c.mat, c.flags}); }
	for (const HouseNode& n : p.nodes) { w.nav.add(pre + n.id, X.at(n.p)); if (!n.from.empty()) w.nav.link(pre + n.from, pre + n.id); } for (const auto& l : p.links) w.nav.link(pre + l.first, pre + l.second); for (size_t i = 0; i < p.doors.size(); ++i) hamletDoor(w, X, p.doors[i], pre + "tuer" + (i ? std::to_string(i) : std::string())); for (const HouseLamp& l : p.lamps) w.lights.push_back({X.at(l.p), l.c, l.radius, l.power, l.nightOnly, l.indoor});
}
static void buildHamlet(World& w, size_t h) {
	const HamletDef& H = hamlets()[h]; const HamletPlan& P = hamletPlan(h); const int village = int(villages().size() - hamlets().size() + h); const std::string dorf = std::string(H.id) + "."; std::vector<std::pair<std::string, std::string>> joints; std::string first;
	for (const Piece& q : pieces(H)) {
		const int b = block(w, q.kind); if (b < 0) continue; const Xf X = P.at * q.x; w.sets.push_back({b, X, village}); for (const std::vector<Tri>* t : {&w.blocks[size_t(b)].full.col, &w.blocks[size_t(b)].room.col, &w.blocks[size_t(b)].fein.col}) for (const Tri& c : *t) w.farTris.push_back({X.at(c.a), X.at(c.b), X.at(c.c), c.mat, c.flags});
		const HousePlan& B = planOf(q.kind); if (q.pre == "-") continue; const std::string pre = dorf + q.pre; for (size_t i = 0; i < B.nodes.size(); ++i) { const HouseNode& n = B.nodes[i]; w.nav.add(pre + n.id, X.at(n.p)); if (!n.from.empty()) w.nav.link(pre + n.from, pre + n.id); if (i == 0 && first.empty()) first = pre + n.id; if (i == 0 && q.joint) joints.push_back({pre + n.id, *q.joint ? dorf + q.joint : first}); }
		for (const auto& l : B.links) w.nav.link(pre + l.first, pre + l.second); for (size_t i = 0; i < B.doors.size(); ++i) hamletDoor(w, X, B.doors[i], pre + "tuer" + (i ? std::to_string(i) : std::string())); }
	for (const auto& j : joints) w.nav.link(j.first, j.second); for (const auto& f : H.fugen) w.nav.link(dorf + f.first, dorf + f.second); hamletMoves(w, h);
	w.places.push_back({H.id, H.name, "", PlaceKind::Landmark, P.at.p, 0, w.nav.find(first), true});
	for (size_t i = 0; i < H.houses.size(); ++i) { const HamletHouse& q = H.houses[i]; const HousePlan& B = planOf(q.kind); const std::string id = dorf + q.id, vor = id + "." + (B.nodes.empty() ? "" : B.nodes[0].id); w.places.push_back({id, std::string(q.name) + " in " + H.name, id, PlaceKind::Building, P.houses[i].p, 0, w.nav.find(vor), true});
		if (!B.doors.empty() || !B.nodes.empty()) /* Zelte und offene Bogen haben keine Tuer, ihr erster Wegpunkt liegt davor */ w.places.push_back({id + ".eingang", "Eingang", id, PlaceKind::Entrance, P.houses[i].at(B.doors.empty() ? B.nodes[0].p : B.doors[0].at), 0, w.nav.find(vor), true}); for (size_t r = 0; r < B.rooms.size(); ++r) { const int n = w.nav.find(id + "." + B.rooms[r].node); w.places.push_back({id + ".raum" + std::to_string(r + 1), B.rooms[r].name, id, PlaceKind::Room, n >= 0 ? w.nav.n[size_t(n)].p : P.houses[i].p, B.rooms[r].floor, n, true}); } }
}
void buildHamlets(World& w) { for (size_t h = 0; h < hamlets().size(); ++h) buildHamlet(w, h); }
void hamletLights(std::vector<Light>& out) { for (size_t h = 0; h < hamlets().size(); ++h) { const HamletPlan& P = hamletPlan(h); for (const Piece& q : pieces(hamlets()[h])) for (const HouseLamp& l : planOf(q.kind).lamps) out.push_back({(P.at * q.x).at(l.p), l.c, l.radius, l.power, l.nightOnly, l.indoor}); } }
void hamletGeo(const World& w, size_t village, int level, Geo& out) { for (const BlockSet& s : w.sets) if (s.village == int(village)) { const Block& b = w.blocks[size_t(s.block)]; for (const Geo* g : {level == 4 ? &b.fein : level == 2 ? &b.away : &b.full, level == 0 ? &b.room : nullptr}) if (g) for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!g->m[m].empty()) out.m[m].append(g->m[m], s.x); } }
std::vector<Geo> hamletNets(const World& w, const std::function<int(V3)>& level, int village) {
	std::vector<Geo> o; std::map<int, int> nr; for (const BlockSet& s : w.sets) { const int n = nr[s.village]++; if (village >= 0 && s.village != village) continue; const Block& b = w.blocks[size_t(s.block)]; const int l = level(s.x.at(b.mid)); if (l < 0) continue; Geo out; out.id = std::string("haus.") + villages()[size_t(s.village)].id + "." + std::to_string(n) + (l == 2 ? ".fern" : l == 3 ? ".stube" : l == 4 ? ".fein" : "");
		for (const Geo* g : {l == 2 ? &b.away : l == 3 || l == 4 ? nullptr : &b.full, l == 0 || l == 3 || l == 5 ? &b.room : nullptr, l == 4 || l == 5 ? &b.fein : nullptr}) if (g) for (size_t m = 0; m < size_t(Mat::Count); ++m) if (!g->m[m].empty()) out.m[m].append(g->m[m], s.x); o.push_back(std::move(out)); } return o;
}

// ------------------------------------------------------------------ Leute
static const char* keep(const std::string& s) { static std::set<std::string> k; return k.insert(s).first->c_str(); } // Spot haelt nur einen Zeiger
static Spot spotOf(const HamletPlan& P, const char* id, float hour) { const HamletSpot* q = P.spot(id); if (!q) return {hour, "", Act::Stand, P.at.p, 0}; return {hour, keep(q->node), q->act, q->p, q->yaw, q->dry}; }
std::vector<Spot> hamletDay(int folk) { const FolkDef& d = folkDefs()[size_t(folk)]; const HamletPlan& P = hamletPlan(size_t(hamletOf(size_t(d.village)))); std::vector<Spot> s; for (const FolkStep& q : d.steps) s.push_back(spotOf(P, q.spot, q.hour)); return s; }
Spot hamletWet(int folk) { const FolkDef& d = folkDefs()[size_t(folk)]; return spotOf(hamletPlan(size_t(hamletOf(size_t(d.village)))), d.wet, 0); }
Look hamletLook(int folk) {
	const FolkDef& d = folkDefs()[size_t(folk)]; const FolkWear& q = d.wear; Look l; l.seed = seedOf(d.name) % 9973; l.h = d.height; l.style = HairStyle(d.hair % 6); l.beard = d.beard; l.skirt = d.skirt; l.skirtLen = q.skirtLen; l.bulk = q.bulk; l.iris = q.iris; l.apron = q.apron; l.collar = q.collar; l.cape = q.cape; l.scarfOn = q.scarfOn;
	l.skin = hex(q.skin); l.hair = hex(q.hair); l.coat = hex(q.coat); l.lining = hex(q.lining); l.shirt = hex(q.shirt); l.pants = hex(q.pants); l.boots = hex(q.boots); l.trim = hex(q.trim); l.scarf = hex(q.scarf); if (d.height < .85f) { l.head = 1.2f; l.leg = .94f; } return l;
}
} // namespace aether
