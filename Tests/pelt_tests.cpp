// Haut und Fell: Netz, Gewichte, Bewegung. Geprueft an einem einfachen Bein aus zwei Knochen, unabhaengig von den Tieren.
#include "Aether/Pelt.h"
#include "test.h"
#include <map>
#include <set>

using namespace aether;
namespace {
Anatomy leg() { Anatomy a; a.joint = {{0, 0, 0}, {.4f, 0, 0}}; Muscle m; m.k = .04f; m.soft = .03f; m.bone = 0; m.a = {0, 0, 0}; m.b = {.4f, 0, 0}; m.ra = .10f; m.rb = .07f; a.m.push_back(m); m.bone = 1; m.a = {.4f, 0, 0}; m.b = {.8f, 0, 0}; m.ra = .07f; m.rb = .04f; a.m.push_back(m); a.cell = .02f; a.fine = .02f; a.tri[0] = 1200; a.tri[1] = 500; a.tri[2] = 160; a.tufts = 400;
	a.paint = [](const PeltSpot& s) { return Col{s.p.x < .4f ? .2f : .8f, .5f, .5f, 1}; }; a.groom = [](const PeltSpot&) { PeltLook g; g.flow = {1, 0, 0}; g.len = .04f; g.wide = .02f; return g; }; return a; }
}

TEST(pe_mesh, "Fell: jede Stufe ist eine geschlossene Haut, liegt auf den Muskeln und haelt die Dreieckszahl ein") {
	const Anatomy a = leg(); const Pelt P = growPelt(a); for (int s = 0; s < 3; ++s) { const Pelt::Stage& S = P.lod[s]; const int tri = int(S.i.size() / 3); CHECK(tri > 40 && tri <= a.tri[s], "Stufe %d: %d Dreiecke", s, tri); std::map<std::pair<uint32_t, uint32_t>, int> e; int out = 0; for (size_t t = 0; t < S.i.size(); t += 3) { for (size_t k = 0; k < 3; ++k) ++e[{S.i[t + k], S.i[t + (k + 1) % 3]}]; const V3 n = cross(S.v[S.i[t + 1]].p - S.v[S.i[t]].p, S.v[S.i[t + 2]].p - S.v[S.i[t]].p); out += dot(n, S.v[S.i[t]].n + S.v[S.i[t + 1]].n + S.v[S.i[t + 2]].n) <= 0; }
		int open = 0; for (const auto& q : e) { const auto r = e.find({q.first.second, q.first.first}); open += q.second != 1 || r == e.end() || r->second != 1; } CHECK(open == 0, "Stufe %d: %d offene Kanten", s, open); CHECK(out == 0, "Stufe %d: %d Dreiecke zeigen nach innen", s, out);
		float off = 0, sum = 0; for (const PeltV& v : S.v) { off = std::max(off, std::fabs(P.dist(v.p))); float w = 0; for (float q : v.b.w) w += q; sum = std::max(sum, std::fabs(w - 1)); } CHECK(off < .004f, "Stufe %d liegt %.4f m neben den Muskeln", s, double(off)); CHECK(sum < 1e-3f, "Gewichte ergeben nicht 1 (%.4f)", double(sum)); }
	CHECK(P.tufts.size() > 200, "nur %zu Bueschel", P.tufts.size()); int in = 0; for (const Tuft& t : P.tufts) in += P.dist(t.p + norm(t.f + t.n * t.lift) * t.len) < 0; CHECK(in * 50 < int(P.tufts.size()), "%d Spitzen unter der Haut", in);
}

TEST(pe_bend, "Fell: ein gebeugtes Gelenk knickt nicht ein, die Enden folgen genau ihrem Knochen, die Dreiecke bleiben dieselben") {
	const Pelt P = growPelt(leg()); auto pose = [&](float bend) { const Quat q = qPitch(-bend); return std::vector<Xf>{{{0, 0, 1}, {}}, {{.4f, 0, 1}, q}}; }; Mesh a, b; P.skin(pose(0), 1, 0, a); P.skin(pose(1.5f), 1, 0, b); CHECK(a.i == b.i && a.v.size() == b.v.size(), "andere Dreiecke"); const V3 tip = V3{.4f, 0, 1} + rot(qPitch(-1.5f), V3{.44f, 0, 0}); float best = 9, thin = 9; for (const Vertex& v : b.v) best = std::min(best, dist(v.p, tip)); CHECK(best < .012f, "Spitze %.3f m daneben", double(best));
	for (size_t i = 0; i < a.v.size(); ++i) if (std::fabs(a.v[i].p.x - .4f) < .02f) thin = std::min(thin, dist(b.v[i].p, V3{.4f, 0, 1})); CHECK(thin > .045f, "am Gelenk nur noch %.3f m dick", double(thin)); int bad = 0; for (const Vertex& v : b.v) bad += std::fabs(len(v.n) - 1) > .01f; CHECK(bad == 0, "%d krumme Normalen", bad);
	Mesh f, g; P.fur(pose(.8f), 1, 1, 1, 0, f); P.fur(pose(.8f), 1, .25f, 2, 0, g); CHECK(g.v.size() * 3 < f.v.size() && !g.v.empty(), "der Anteil wirkt nicht: %zu von %zu", g.v.size(), f.v.size()); V3 lo{9, 9, 9}, hi = -lo; for (const Vertex& v : g.v) { lo = vmin(lo, v.p); hi = vmax(hi, v.p); } CHECK(hi.x - lo.x > .5f, "ein Teil des Fells laesst Stellen kahl");
}
