#include "Aether/Adit.h"
#include "Aether/Game.h"
#include "test.h"
#include <fstream>
#include <iterator>
#include "tools/atlas.h"
#include "Aether/Layout.h"
#include "Aether/Mover.h"
using namespace aether;
bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run = true);
World& theWorld() { static World w; static bool b = (w = protoGame().world, true); (void)b; return w; }
static void openDoors(World& w, bool open) { for (DynBox& b : w.col.boxes) b.on = !open; }

TEST(winding, "Netz: Koerper sind geschlossen nach aussen orientiert") {
	Geo g; Kit k(g, {}, 1); auto volume = [&](Mat m) { float v = 0; Mesh& M = g[m]; for (size_t i = 0; i + 2 < M.i.size(); i += 3) { const Vertex &a = M.v[M.i[i]], &b = M.v[M.i[i + 1]], &c = M.v[M.i[i + 2]]; v += dot(a.p, cross(b.p, c.p)) / 6; const V3 n = cross(b.p - a.p, c.p - a.p); CHECK(dot(n, a.n + b.n + c.n) >= -1e-6f, "%s Dreieck %zu", matName(m), i / 3); } return v; };
	k.box(Mat::Planks, {1, 2, 3}, {.5f, .5f, .5f}, {}, .05f); CHECK(std::fabs(volume(Mat::Planks) - .99f) < .02f, "%f", volume(Mat::Planks));
	k.tube(Mat::Rope, {0, 0, 0}, {0, 0, 2}, 1, 1, 24); CHECK(std::fabs(volume(Mat::Rope) - 6.2f) < .2f, "%f", volume(Mat::Rope));
	k.sphere(Mat::Glow, {0, 0, 0}, {1, 1, 1}, 24); CHECK(std::fabs(volume(Mat::Glow) - 4.1f) < .25f, "%f", volume(Mat::Glow));
	k.lathe(Mat::Brass, {0, 0, 0}, {{0, 0}, {1, 0}, {1, 1}, {0, 1}}, 24); CHECK(volume(Mat::Brass) > 3, "%f", volume(Mat::Brass));
}
TEST(directory, "Verzeichnis: jedes Gebaeude hat Eingang, Raeume und Wegpunkte") {
	World& w = theWorld(); for (const Place& b : w.places) if (b.kind == PlaceKind::Building) { int e = 0, r = 0; for (const Place& q : w.places) if (q.building == b.id) { e += q.kind == PlaceKind::Entrance; r += q.kind == PlaceKind::Room; } const std::string dorf = b.id.substr(0, b.id.find('.')); bool far = false; for (const VillageDef& v : villages()) far |= v.far && dorf == v.id; /* Huetten der fernen Doerfer haben oft nur eine Stube */ CHECK(e >= 1 && r >= (b.id == "brennofen" || far ? 1 : 2), "%s Eingaenge %d Raeume %d", b.id.c_str(), e, r); }
	for (const Place& q : w.places) if (q.kind != PlaceKind::Peak) CHECK(q.nav >= 0, "%s ohne Wegpunkt", q.id.c_str());
	const Nav all = openNav(w.nav); for (const NavNode& n : all.n) if (n.id.rfind("weg.", 0) != 0) CHECK(!n.to.empty(), "Wegpunkt %s ist isoliert", n.id.c_str()); CHECK(w.doors.size() >= 7, "%zu Tueren", w.doors.size());
	std::string have; if (FILE* f = fopen(AETHER_DOCS "/Verzeichnis.md", "rb")) { char b[4096]; for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) have.append(b, n); fclose(f); } have.erase(std::remove(have.begin(), have.end(), '\r'), have.end()); CHECK(have == atlas(w), "Docs/Verzeichnis.md ist veraltet: Tools/verzeichnis.sh");
}
bool walkTo(World& w, Mover& m, const std::string& id, float limit, bool run) {
	const int a = w.nav.nearest(m.p), b = w.nav.find(id); const std::vector<int> r = w.nav.route(a, b); if (r.empty()) { CHECK(false, "kein Weg nach %s", id.c_str()); return false; } std::vector<V3> pts; for (int i : r) pts.push_back(w.nav.n[size_t(i)].p); Walker k; k.start(pts); MoveEnv e; e.world = &w; float t = 0; const float dt = 1.f / 30;
	while (!k.done() && t < limit) { m.tick(dt, k.drive(m, dt, run), e); t += dt; if (k.failed) break; }
	if (!k.done()) { const std::string& at = w.nav.n[size_t(r[std::min(k.i, r.size() - 1)])].id; const std::string& from = k.i ? w.nav.n[size_t(r[k.i - 1])].id : at; CHECK(false, "nach %s haengt zwischen %s und %s bei (%.2f %.2f %.2f) Modus %d", id.c_str(), from.c_str(), at.c_str(), m.p.x, m.p.y, m.p.z, int(m.mode)); return false; } return true;
}
TEST(water_map, "Wasser: das grobe Bachraster verschweigt nirgends einen Bach") {
	World& w = theWorld(); int wet = 0, empty = 0; Rng r(4); for (int i = 0; i < 200000; ++i) { const float x = r.range(-300, 300), y = r.range(-300, 300); const bool on = w.terrain.streamNear(x, y); empty += !on; bool in = false; if (!on || i % 10 == 0) for (const Polyline& l : w.terrain.streams) { const PolyHit q = Terrain::nearest(l, x, y); in |= q.d < q.w + .5f; } wet += in; CHECK(on || !in, "Bach bei (%.1f %.1f) fehlt", x, y); } CHECK(empty > 150000 && wet > 50, "Raster nutzlos: %d leer, %d nass", empty, wet);
}
TEST(walkable, "Begehbarkeit: jeder Ort zu Fuss hin und zurueck") {
	World& w = theWorld(); openDoors(w, true); for (const Place& q : w.places) if (q.nav >= 0 && !q.gated) { Mover m; m.teleport(w.nav.n[size_t(w.nav.find("platz"))].p + V3{0, 0, .1f}, 0); if (!walkTo(w, m, w.nav.n[size_t(q.nav)].id, 400)) continue; CHECK(std::fabs(m.p.z - w.nav.n[size_t(q.nav)].p.z) < .5f, "%s falsche Ebene %.2f", q.id.c_str(), m.p.z); walkTo(w, m, "platz", 400); } openDoors(w, false);
}
TEST(gondola_clear, "Gondelstrecke: keine Krone und kein Fels im Weg") {
	World& w = theWorld(); int bad = 0; for (float t = .015f; t < .985f; t += .002f) { const V3 p = gondelLine(t) - V3{0, 0, kGondelHang}; const RayHit h = w.col.ray(p + V3{0, 0, 1.f}, {0, 0, -1}, 1.6f, true); CHECK(!h.hit, "Boden unter der Gondel bei t=%.3f (%.1f %.1f %.1f)", t, p.x, p.y, p.z); }
	for (const Inst& i : w.inst) { if (i.proto > 5) continue; const Geo& g = w.protos[i.proto]; bool hit = false; for (const Vertex& v : g.m[size_t(Mat::Foliage)].v) { const V3 q = i.x.at(v.p * i.scale); const V3 a = gondelLine(0), b = gondelLine(1); const V2 d = b.xy() - a.xy(); const float t = dot(q.xy() - a.xy(), d) / dot(d, d); if (t < -.01f || t > 1.01f) continue; for (float side : {-1.f, 0.f, 1.f}) { const V3 p = gondelLine(clampf(t, 0, 1), side); hit |= len(q.xy() - p.xy()) < 1.3f && q.z > p.z - kGondelHang - .2f && q.z < p.z + .1f; } if (hit) break; } if (hit) { ++bad; CHECK(false, "Baum bei (%.1f %.1f) ragt in die Strecke", i.x.p.x, i.x.p.y); } }
	CHECK(bad == 0, "%d Baeume im Weg", bad);
}

TEST(floors, "Haeuser: das Gelaende liegt ueberall unter den Dielen, kein Flimmern") { using namespace layout;
	const World& w = theWorld(); struct B { const char* n; V3 c; float hx, hy; }; static const B b[] = {{"Weberei", kMill, kMillHX, kMillHY}, {"Lagerhaus", kStore, 4.5f, 3.5f}, {"Zimmerei", kCarp, 5, 4}, {"Wohnhaus", kHome, 3.8f, 3.3f}, {"Turm", kTower, 3.1f, 3.1f}};
	for (const B& q : b) { int n = 0; float mn = 9; V3 at; for (float x = -q.hx + .15f; x < q.hx - .1f; x += .25f) for (float y = -q.hy + .15f; y < q.hy - .1f; y += .25f) { const RayHit h = w.col.ray(q.c + V3{x, y, .3f}, {0, 0, -1}, 1.5f); if (!h.hit || h.n.z < .9f) continue; ++n; const float d = h.p.z - w.terrain.height(q.c.x + x, q.c.y + y); if (d < mn) { mn = d; at = {x, y, 0}; } } CHECK(n > 200 && mn > .02f, "%s: %d Punkte, kleinster Abstand %.3f m bei (%.1f %.1f)", q.n, n, double(mn), double(at.x), double(at.y)); }
}

TEST(water_flow, "Wasser: Muster zerrt sich nicht mit der Spielzeit, fliesst an steilen Stellen schneller") {
	const World& w = protoGame().world; const int K = 6; size_t n = 0; float lo = 9, hi = 0; for (size_t i = 0; i + 2 < w.water.i.size(); i += 3) for (int e = 0; e < 3; ++e) { const Vertex &a = w.water.v[w.water.i[i + size_t(e)]], &b = w.water.v[w.water.i[i + size_t((e + 1) % 3)]]; if (std::fabs(a.v - b.v) > .02f || dist(a.p, b.p) < .05f || distXY(a.p, layout::kPool) < 12) continue; ++n; const float v = dist(a.p, b.p) / std::max(.001f, std::fabs(a.u - b.u)); const float want = waterSpeed((a.c.r + b.c.r) * .5f); if (v < 4 && (v < want * .55f || v > want * 1.6f)) CHECK(false, "Tempo %.2f statt %.2f m/s bei (%.0f %.0f)", v, want, a.p.x, a.p.y); lo = std::min(lo, v); hi = std::max(hi, std::min(v, 9.f)); }
	CHECK(n > 200, "nur %zu Kanten laengs der Stroemung (K %d)", n, K); CHECK(hi > lo * 1.5f, "alles gleich schnell: %.2f bis %.2f", lo, hi); printf("  %zu Kanten, Tempo %.2f bis %.2f m/s\n", n, lo, hi);
	for (float side = -1.8f; side <= 1.8f; side += .6f) { float low = 1e9f; for (const Vertex& v : w.fall.v) if (std::fabs(v.p.y - side) < .5f) low = std::min(low, v.p.z); CHECK(low < layout::kPool.z - .02f, "Wasserfall endet %.2f m ueber dem Becken", low - layout::kPool.z); }
	std::ifstream f(std::string(AETHER_SRC) + "/../../../Shaders/AetherSurface.ush"); std::string src((std::istreambuf_iterator<char>(f)), {}); CHECK(src.size() > 1000, "Shader nicht gefunden"); CHECK(src.find("time * flow") == std::string::npos && src.find("(uv.x - time)") != std::string::npos, "Shader multipliziert die Zeit wieder mit einem oertlichen Tempo");
}
