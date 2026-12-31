// Leben in den Doerfern (Hamlets/Leben.h): jedes Haus eigen eingerichtet, nichts im Weg, der Aufwand im Rahmen.
#include "spiel.h"
#include "Aether/Hamlet.h"
#include "../Source/AetheriaCore/Private/Hamlets/Leben.h"
#include <set>
extern World& theWorld();
namespace {
float abstand(V2 p, V2 a, V2 b) { const V2 d = b - a; const float t = sat(dot(p - a, d) / std::max(1e-6f, dot(d, d))); return len(p - (a + d * t)); }
size_t ort(size_t h) { return villages().size() - hamlets().size() + h; }
}
TEST(leben_stuben, "Leben: jedes Haus der acht Doerfer hat seine eigene Einrichtung, keine zwei sind gleich, jedes Ding gibt es") {
	const auto& S = leben::stuben(); size_t haeuser = 0; std::vector<std::multiset<std::string>> alle; std::vector<std::string> wer;
	for (const HamletDef& H : hamlets()) for (const HamletHouse& h : H.houses) { ++haeuser; CHECK(h.decor && houseKind(h.decor), "%s.%s ohne Einrichtung", H.id, h.id); for (const leben::Stube& s : S) if (std::string(s.dorf) == H.id && std::string(s.haus) == h.id) { std::multiset<std::string> m; for (const leben::Ding& d : s.dinge) { const leben::Teil* t = leben::teil(d.name); CHECK(t && t->art != leben::Art::Hof, "%s kennt niemand", d.name); m.insert(d.name); } CHECK(m.size() >= 7, "%s.%s: nur %zu Dinge", H.id, h.id, m.size()); wer.push_back(std::string(H.id) + "." + h.id); alle.push_back(m); } }
	CHECK(alle.size() == haeuser, "%zu Haeuser, %zu Einrichtungen", haeuser, alle.size());
	for (size_t a = 0; a < alle.size(); ++a) for (size_t b = a + 1; b < alle.size(); ++b) { size_t gleich = 0; std::multiset<std::string> q = alle[b]; for (const std::string& s : alle[a]) if (const auto it = q.find(s); it != q.end()) { ++gleich; q.erase(it); } CHECK(float(gleich) < .8f * float(std::min(alle[a].size(), alle[b].size())), "%s und %s: %zu gleiche Dinge", wer[a].c_str(), wer[b].c_str(), gleich); }
}
TEST(leben_wege, "Leben: kein Ding steht auf einem Weg, vor einer Tuer oder ausserhalb des Hauses") {
	for (const HamletDef& H : hamlets()) for (const HamletHouse& h : H.houses) for (const leben::Stube& s : leben::stuben()) if (std::string(s.dorf) == H.id && std::string(s.haus) == h.id) { const bool berg = std::string(H.id) == "hallgrund"; const HousePlan& P = housePlan(h.kind); const auto kn = [&](const std::string& id) { for (const HouseNode& n : P.nodes) if (n.id == id) return n.p; return V3{0, 0, -99}; };
		std::vector<std::pair<V3, V3>> wege; for (const HouseNode& n : P.nodes) if (!n.from.empty()) wege.push_back({kn(n.from), n.p}); for (const auto& l : P.links) wege.push_back({kn(l.first), kn(l.second)}); for (const HouseSpot& p : P.spots) if (p.act != Act::Sleep) { const V3 n = kn(p.node); wege.push_back({n, {p.p.x, p.p.y, n.z}}); }
		for (const leben::Ding& d : s.dinge) { const leben::Teil* t = leben::teil(d.name); if (!t) continue; if (berg) { float da = 99; for (const HouseNode& n : P.nodes) if (const float hoch = d.p.z - n.p.z; n.id != "vor" && hoch > -.35f && hoch < (t->art == leben::Art::Tisch ? 1.25f : .35f)) da = std::min(da, len(V2{n.p.x - d.p.x, n.p.y - d.p.y})); CHECK(da < 7.5f, "%s in %s.%s steht %.1f m vom naechsten Wegpunkt desselben Bodens", d.name, H.id, h.id, double(da)); } /* Kammern im Berg sind tief und liegen auf vier Hoehen: dort zaehlt der Abstand zum Weg auf demselben Boden */ else CHECK(len(V2{d.p.x, d.p.y}) < 9.5f && d.p.z > -.2f && d.p.z < 7.f, "%s in %s.%s liegt daneben", d.name, H.id, h.id); if (t->art != leben::Art::Boden) continue; const V3 u = yawDir(rad(d.grad)), v{-u.y, u.x, 0}; float nah = 9; for (int i = 0; i <= 4; ++i) for (int j = -2; j <= 2; ++j) { const V3 q = d.p + u * (t->tief * float(i) / 4) + v * (t->hy * float(j) / 2); for (const auto& w : wege) if (std::fabs(w.first.z - d.p.z) < 1.f && std::fabs(w.second.z - d.p.z) < 1.f) nah = std::min(nah, abstand({q.x, q.y}, {w.first.x, w.first.y}, {w.second.x, w.second.y})); }
			CHECK(nah > .28f, "%s in %s.%s steht %.2f m neben einem Weg", d.name, H.id, h.id, double(nah)); for (const HouseDoor& T : P.doors) { const V3 q = d.p + u * (t->tief * .5f); CHECK(std::fabs(T.at.z - q.z) > 1.f || len(V2{T.at.x - q.x, T.at.y - q.y}) > .6f, "%s in %s.%s steht vor einer Tuer", d.name, H.id, h.id); } } }
}
TEST(leben_hoefe, "Leben: Zaeune, Karren und Holzstoesse stehen auf dem Boden, neben den Wegen und in keinem Haus") {
	const World& w = theWorld(); std::map<std::string, int> je; for (const leben::Hof& e : leben::hoefe()) { size_t h = 0; while (h < hamlets().size() && std::string(hamlets()[h].id) != e.dorf) ++h; CHECK(h < hamlets().size(), "%s gibt es nicht", e.dorf); if (h >= hamlets().size()) continue; ++je[e.dorf]; const HamletDef& H = hamlets()[h]; const HamletPlan& P = hamletPlan(h); const leben::Teil* t = leben::teil(e.name); CHECK(t && t->art == leben::Art::Hof, "%s kennt niemand", e.name); if (!t) continue;
		const V3 p = P.at.at(e.p); CHECK(std::fabs(p.z - w.terrain.height(p.x, p.y)) < .45f, "%s in %s schwebt %.2f m", e.name, e.dorf, double(p.z - w.terrain.height(p.x, p.y)));
		const V3 v = yawDir(rad(e.grad) + kPi * .5f); for (int j = -2; j <= 2; ++j) { const V3 q = e.p + v * (t->hy * float(j) * .5f); if (std::string(H.id) != "ebbe") for (const HamletLane& l : H.lanes) CHECK(abstand({q.x, q.y}, l.a, l.b) > l.r, "%s in %s steht auf einer Gasse", e.name, e.dorf); for (const HamletHouse& x : H.houses) if (const HouseKind* K = houseKind(x.kind)) { const V3 a = Xf{{x.at.x, x.at.y, 0}, qYaw(rad(x.deg))}.toLocal(q); CHECK(std::fabs(a.x) > K->size.x || std::fabs(a.y) > K->size.y, "%s in %s steckt in %s", e.name, e.dorf, x.id); } } }
	for (const HamletDef& H : hamlets()) CHECK(je[H.id] >= 4, "%s: nur %d Dinge draussen", H.id, je[H.id]);
}
TEST(leben_aufwand, "Leben: samt allem Kleinen kostet ein Dorf hoechstens 15 Prozent mehr als vorher") {
	static const size_t vorher[8] = {165338, 173470, 146280, 173509, 86289, 89727, 88236, 89826}; // Dreiecke aus der Naehe vor den Dingen des Lebens (Stand 63d4e01)
	const World& w = theWorld(); for (size_t h = 0; h < hamlets().size() && h < 8; ++h) { Geo a, f; hamletGeo(w, ort(h), 0, a); hamletGeo(w, ort(h), 4, f); const size_t n = a.triangles() + f.triangles(); printf("  %s: nah %zu, fein %zu Dreiecke, zusammen %.1f Prozent von vorher\n", hamlets()[h].id, a.triangles(), f.triangles(), 100. * double(n) / double(vorher[h])); CHECK(f.triangles() > 3000 && n * 100 <= vorher[h] * 115, "%s: %zu Dreiecke", hamlets()[h].id, n); }
	const auto alle = hamletNets(w, [](V3) { return 4; }); CHECK(!alle.empty(), "keine feinen Netze"); for (const Geo& g : alle) CHECK(g.id.size() > 5 && g.id.rfind(".fein") == g.id.size() - 5, "%s", g.id.c_str());
}
