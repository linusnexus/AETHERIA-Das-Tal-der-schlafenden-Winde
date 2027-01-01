// Siehe Wegweiser.h. Ein Netz je Blatt, einmal gebaut: alle Wege in Stuecken von hoechstens 7 m, verbunden, wo sie sich treffen. Was fuer sich liegt, haengt ueber die kuerzeste Luecke am Rest
#include "Aether/Wegweiser.h"
#include "Aether/Fernwelt.h"
#include "Aether/Game.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Karte.h"
#include "Aether/Kopfgeld.h"
#include "Aether/Outland.h"
#include "Aether/Quest.h"
#include "Aether/Region.h"
#include "Aether/Riss.h"
#include "Aether/Sturm.h"
#include "Aether/Turm.h"
#include "Regions/Regions.h"
#include <algorithm>
#include <array>
#include <functional>
#include <numeric>
#include <queue>

namespace aether {
namespace {
bool auf(const Facts& f, int land) { return regionOpen(f, land) || f.has(std::string("tor.") + regionBook(land).def.id); }
constexpr float kStueck = 7, kTreffen = 8, kQuer = 1.9f; // querfeldein zaehlt jeder Meter fast doppelt
struct Kante { int zu; float preis; bool quer; };
struct Netz { std::vector<V3> p; /* z: -1e9 unbekannt */ std::vector<int> linie; std::vector<std::vector<Kante>> zu; std::vector<int8_t> land; std::vector<float> s; /* Meter entlang der eigenen Strasse */ };
void band(Netz& n, int a, int b, float preis, bool quer) { n.zu[size_t(a)].push_back({b, preis, quer}); n.zu[size_t(b)].push_back({a, preis, quer}); }
int knoten(Netz& n, V3 p, int linie, int b) { n.s.push_back(!n.p.empty() && n.linie.back() == linie ? n.s.back() + distXY(n.p.back(), p) : 0.f); n.p.push_back(p); n.linie.push_back(linie); n.zu.emplace_back(); n.land.push_back(b == 0 ? int8_t(landAt(p.x, p.y)) : int8_t(0)); return int(n.p.size()) - 1; }

float boden(const World& w, int b, float x, float y) { // grob, nur um Waende, Schluchten und Wasser teuer zu machen
	if (b == 0) return len(V2{x, y}) < 262.f ? w.terrain.height(x, y) : landHeight(x, y); if (b == 1) { float t = -1e9f; for (size_t q = 0; q < isles().size(); ++q) if (isleRim(q, x, y) < 1) t = std::max(t, isleTop(q, x, y)); return t; } if (b == 2) return hollowFloor(x, y); const Fern f = sheetFern(b); float z; if (f == Fern::Sturm) return sturmGrund(x, y, z) ? z : -1e9f; const Fernwelt* q = fernwelt(f); return q && q->grund(x, y, z) ? z : -1e9f;
}
float quer(const World& w, int b, V2 a, V2 c) { // Preis der geraden Strecke: Steiles und Nasses kostet, Abgrund sehr
	const float d = len(c - a); if (d < .01f) return 0; const int n = std::max(1, int(std::ceil(d / 6))); float preis = d * kQuer, vor = boden(w, b, a.x, a.y); for (int i = 1; i <= n; ++i) { const V2 q = a + (c - a) * (float(i) / float(n)); const float h = boden(w, b, q.x, q.y), s = std::fabs(h - vor) / (d / float(n)); vor = h; if (h < -1e8f) preis += 300; else if (s > 1.1f) preis += 18 * std::min(s, 6.f); if (b == 0 && mapWater(q.x, q.y) > h + 1.1f) preis += 25; } return preis;
}
Netz baue(const World& w, int b) {
	Netz n; int linie = 0; const auto zug = [&](size_t zahl, auto&& pt) { if (zahl < 2) return; int vor = -1; V3 a; for (size_t i = 0; i < zahl; ++i) { const V3 q = pt(i); if (!i) { vor = knoten(n, q, linie, b); a = q; continue; } const float d = distXY(a, q); if (d < .2f) continue; const int k = std::max(1, int(std::ceil(d / kStueck))); for (int s = 1; s <= k; ++s) { const int e = knoten(n, a + (q - a) * (float(s) / float(k)), linie, b); band(n, vor, e, d / float(k), false); vor = e; } a = q; } ++linie; };
	if (b == 0) { for (const Polyline& l : w.terrain.trails) zug(l.pts.size(), [&](size_t i) { return l.pts[i].p; }); for (const LandWay& l : landWays()) zug(l.pts.size(), [&](size_t i) { const V2 q = l.pts[i]; return V3{q.x, q.y, landHeight(q.x, q.y)}; }); }
	else if (b > 2) { const std::vector<V3>& l = fernWeg(sheetFern(b)); zug(l.size(), [&](size_t i) { return l[i]; }); }
	else { std::vector<int> neu(w.nav.n.size(), -1); for (size_t i = 0; i < w.nav.n.size(); ++i) if (mapSheet(w.nav.n[i].p) == b) neu[i] = knoten(n, w.nav.n[i].p, int(i), b); for (size_t i = 0; i < w.nav.n.size(); ++i) for (int k : w.nav.n[i].to) if (neu[i] >= 0 && neu[size_t(k)] > neu[i]) band(n, neu[i], neu[size_t(k)], distXY(w.nav.n[i].p, w.nav.n[size_t(k)].p), false); }
	const int zahl = int(n.p.size()); if (b != 1 && b != 2) for (int i = 0; i < zahl; ++i) for (int k = i + 1; k < zahl; ++k) if (const bool eigen = n.linie[size_t(i)] == n.linie[size_t(k)]; (!eigen || n.s[size_t(k)] - n.s[size_t(i)] > 24) /* manche Strasse macht einen Stich und kommt neben sich selbst zurueck */ && std::fabs(n.p[size_t(i)].x - n.p[size_t(k)].x) < kTreffen && distXY(n.p[size_t(i)], n.p[size_t(k)]) < kTreffen && std::fabs(n.p[size_t(i)].z - n.p[size_t(k)].z) < (eigen ? 2.f : 6.f)) band(n, i, k, distXY(n.p[size_t(i)], n.p[size_t(k)]), false);
	// Wo eine Strasse auf einem Platz oder vor einer Bruecke endet, geht es dort zu Fuss weiter: Enden ohne Anschluss greifen bis 45 m weit
	if (b == 0 || b > 2) for (int i = 0; i < zahl; ++i) { int eigen = 0, fremd = 0; for (const Kante& k : n.zu[size_t(i)]) ++(n.linie[size_t(k.zu)] == n.linie[size_t(i)] ? eigen : fremd); if (eigen != 1 || fremd) continue; std::vector<std::pair<float, int>> L; for (int k = 0; k < zahl; ++k) if (n.linie[size_t(k)] != n.linie[size_t(i)]) if (const float d = distXY(n.p[size_t(i)], n.p[size_t(k)]); d < 45) { bool da = false; for (auto& q : L) if (n.linie[size_t(q.second)] == n.linie[size_t(k)]) { da = true; if (d < q.first) q = {d, k}; } if (!da) L.push_back({d, k}); } for (const auto& q : L) band(n, i, q.second, quer(w, b, n.p[size_t(i)].xy(), n.p[size_t(q.second)].xy()), true); }
	// Inseln im Netz anhaengen, immer ueber die billigste Luecke
	std::vector<int> g(size_t(zahl), -1); const auto male = [&](int von, int farbe) { std::vector<int> o{von}; g[size_t(von)] = farbe; while (!o.empty()) { const int i = o.back(); o.pop_back(); for (const Kante& k : n.zu[size_t(i)]) if (g[size_t(k.zu)] != farbe) { g[size_t(k.zu)] = farbe; o.push_back(k.zu); } } };
	int farben = 0; for (int i = 0; i < zahl; ++i) if (g[size_t(i)] < 0) male(i, farben++); for (; farben > 1; --farben) { const int f = farben - 1; float best = 1e9f; int a = -1, c = -1; for (int i = 0; i < zahl; ++i) if (g[size_t(i)] == f) for (int k = 0; k < zahl; ++k) if (g[size_t(k)] != f) if (const float d = distXY(n.p[size_t(i)], n.p[size_t(k)]); d < best) { best = d; a = i; c = k; } if (a < 0) break; band(n, a, c, quer(w, b, n.p[size_t(a)].xy(), n.p[size_t(c)].xy()), true); male(a, g[size_t(c)]); }
	return n;
}
const Netz& netz(const World& w, int b) { static std::array<Netz, size_t(kMapSheets)> N; static std::array<bool, size_t(kMapSheets)> da{}; if (!da[size_t(b)]) { N[size_t(b)] = baue(w, b); da[size_t(b)] = true; } return N[size_t(b)]; } // die Wege stehen fest, fuer jede Partie dieselben

struct Ein { int k; float preis; };
std::vector<Ein> einstiege(const World& w, const Netz& n, int b, V3 p) { // je Linie der naechste Punkt, hoechstens acht, geprueft auf Steilheit
	std::vector<std::pair<float, int>> L; for (size_t i = 0; i < n.p.size(); ++i) { const float d = distXY(n.p[i], p) + std::max(0.f, std::fabs(n.p[i].z - p.z) - 5) * (b == 1 ? 2.f : .5f); if (!L.empty() && n.linie[size_t(L.back().second)] == n.linie[i]) { if (d < L.back().first) L.back() = {d, int(i)}; } else L.push_back({d, int(i)}); }
	std::sort(L.begin(), L.end()); std::vector<Ein> r; for (const auto& [d, i] : L) { if (r.size() >= 8 || (r.size() >= 3 && d > 220)) break; r.push_back({i, quer(w, b, p.xy(), n.p[size_t(i)].xy()) + (d - distXY(n.p[size_t(i)], p)) * 2}); } return r;
}
V2 fuss(V2 p, V2 a, V2 b, float& t) { const V2 d = b - a; const float l = dot(d, d); t = l < 1e-6f ? 0 : sat(dot(p - a, d) / l); return a + d * t; }
void glatt(Wegzug& z) { // Punkte, die keine Biegung zeigen, fallen weg (Abweichung unter 0.7 m)
	std::vector<uint8_t> da(z.p.size(), 0); da.front() = da.back() = 1; for (size_t i = 1; i + 1 < z.p.size(); ++i) if (z.quer[i - 1] != z.quer[i]) da[i] = 1; size_t a = 0; const std::function<void(size_t, size_t)> teile = [&](size_t i, size_t k) { float best = .7f; size_t m = 0; for (size_t q = i + 1; q < k; ++q) { float t; const float d = len(z.p[q] - fuss(z.p[q], z.p[i], z.p[k], t)); if (d > best) { best = d; m = q; } } if (m) { da[m] = 1; teile(i, m); teile(m, k); } }; const std::vector<uint8_t> fest = da; for (size_t i = 1; i < fest.size(); ++i) if (fest[i]) { teile(a, i); a = i; }
	Wegzug n; for (size_t i = 0; i < z.p.size(); ++i) if (da[i]) { n.p.push_back(z.p[i]); if (i + 1 < z.p.size()) n.quer.push_back(z.quer[i]); } n.lang = z.lang; z = std::move(n);
}
} // namespace

Wegzug wegweiser(const World& w, const Facts& f, V3 von, V3 bis) {
	Wegzug z; const int b = mapSheet(von); if (b != mapSheet(bis) || fernInnen(fernAt(von)) != fernInnen(fernAt(bis)) || fernInnen(fernAt(von))) return z; const V2 a = von.xy(), c = bis.xy(); const auto gerade = [&] { z.p = {a, c}; z.quer = {1}; z.lang = len(c - a); return z; }; if (len(c - a) < 12) return gerade();
	const Netz& n = netz(w, b); const size_t N = n.p.size(); if (!N) return gerade(); const std::vector<Ein> A = einstiege(w, n, b, von), B = einstiege(w, n, b, bis);
	std::array<bool, 64> zu{}; if (b == 0) { const int hier = int(landAt(a.x, a.y)), dort = int(landAt(c.x, c.y)); for (int i = 1; i < int(kLands); ++i) zu[size_t(i)] = i != hier && i != dort && !auf(f, i); }
	std::vector<float> k(N, 1e9f); std::vector<int> vor(N, -1); std::vector<uint8_t> q(N, 0); using E = std::pair<float, int>; std::priority_queue<E, std::vector<E>, std::greater<E>> o; for (const Ein& e : A) if (e.preis < k[size_t(e.k)]) { k[size_t(e.k)] = e.preis; o.push({e.preis, e.k}); }
	float best = len(c - a) < 400 ? quer(w, b, a, c) : 1e9f; int ende = -1; while (!o.empty()) { const auto [d, i] = o.top(); o.pop(); if (d >= best) break; if (d > k[size_t(i)]) continue; for (const Ein& e : B) if (e.k == i && d + e.preis < best) { best = d + e.preis; ende = i; } for (const Kante& e : n.zu[size_t(i)]) if (const float s = d + e.preis * (zu[size_t(n.land[size_t(e.zu)])] ? 6.f : 1.f); s < k[size_t(e.zu)]) { k[size_t(e.zu)] = s; vor[size_t(e.zu)] = i; q[size_t(e.zu)] = e.quer; o.push({s, e.zu}); } }
	if (ende < 0) return gerade(); std::vector<int> r; for (int i = ende; i >= 0; i = vor[size_t(i)]) r.push_back(i); std::reverse(r.begin(), r.end()); std::vector<V2> p; std::vector<uint8_t> u; for (size_t i = 0; i < r.size(); ++i) { p.push_back(n.p[size_t(r[i])].xy()); if (i) u.push_back(q[size_t(r[i])]); }
	// Wer schon auf dem Weg steht, geht nicht zum letzten Punkt zurueck, und am Ende nicht ueber das Ziel hinaus
	float t; while (p.size() > 1) { const V2 s = fuss(a, p[0], p[1], t); if (t <= 0 || len(a - s) > len(a - p[0]) + .1f) break; p[0] = s; if (t < 1) break; p.erase(p.begin()); u.erase(u.begin()); } while (p.size() > 1) { const V2 s = fuss(c, p[p.size() - 1], p[p.size() - 2], t); if (t <= 0 || len(c - s) > len(c - p.back()) + .1f) break; p.back() = s; if (t < 1) break; p.pop_back(); u.pop_back(); }
	z.p = {a}; z.quer.clear(); if (len(p[0] - a) > .3f) { z.quer.push_back(len(p[0] - a) > 4); z.p.push_back(p[0]); } for (size_t i = 1; i < p.size(); ++i) { z.quer.push_back(u[i - 1]); z.p.push_back(p[i]); } if (len(c - z.p.back()) > .3f) { z.quer.push_back(len(c - z.p.back()) > 4); z.p.push_back(c); } if (z.p.size() < 2) return gerade(); for (size_t i = 1; i < z.p.size(); ++i) z.lang += len(z.p[i] - z.p[i - 1]); glatt(z); return z;
}
V2 wegVoraus(const Wegzug& z, float m) { if (z.p.empty()) return {}; for (size_t i = 1; i < z.p.size(); ++i) { const float d = len(z.p[i] - z.p[i - 1]); if (m <= d) return z.p[i - 1] + (z.p[i] - z.p[i - 1]) * (d > 1e-4f ? m / d : 0.f); m -= d; } return z.p.back(); }

float wegBoden(const World& w, V3 bei, V2 p) { const float z = boden(w, mapSheet(bei), p.x, p.y); return z > -1e8f ? z : bei.z; }

Wohin wohin(const Game& g, int pl) {
	Wohin r; if (pl < 0 || pl >= int(g.players.size())) return r; const V3 p = g.players[size_t(pl)].m.p; if (fernInnen(fernAt(p))) return r; const int b = mapSheet(p);
	if (const MapMark m = mapMark(g, pl); m.on && m.sheet == b) return {"marke", m.p, "Deine Marke"}; const Kopfgeld& K = g.mod.kopfgeld; if (const Auftrag* a = K.find(K.folgt(g))) if (const KopfZiel z = K.ziel(g, *a); z.p.z > -900 && mapSheet(z.p) == b) return {"gesuch", z.p, kopfTitel(a->z)};
	const QuestStep q = questStep(g.f, p); V3 to = q.target; if (const Fern i = fernAt(to); i == Fern::Turm) to = turmFuss(); else if (i == Fern::Riss) to = rissFuss(); if (mapSheet(to) != b) return r; return {"ziel", to, q.title};
}
const Wegzug& wegJetzt(const Game& g, int pl, Wohin* ziel) {
	struct Merk { const Game* g = nullptr; int pl = -1; Wohin z; V3 bei; float tore = -1; Wegzug w; }; static Merk M; const Wohin z = wohin(g, pl); if (ziel) *ziel = z; static const Wegzug leer; if (!*z.art) { M.g = nullptr; return leer; } const V3 p = g.players[size_t(pl)].m.p; float tore = 0; for (int i = 1; i < int(kLands); ++i) tore += auf(g.f, i) ? 1.f : 0.f;
	if (M.g != &g || M.pl != pl || dist(M.z.p, z.p) > 1 || M.tore != tore || distXY(M.bei, p) > 4) { M.g = &g; M.pl = pl; M.tore = tore; M.bei = p; M.w = wegweiser(g.world, g.f, p, z.p); } M.z = z; return M.w;
}
} // namespace aether
