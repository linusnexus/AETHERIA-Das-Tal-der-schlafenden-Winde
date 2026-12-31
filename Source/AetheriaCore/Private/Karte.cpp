// Karte: Blaetter, Spur, Bekanntes, eigene Marke. Siehe Karte.h.
#include "Aether/Turm.h"
#include "Aether/Karte.h"
#include "Aether/Fernwelt.h"
#include "Aether/Game.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Layout.h"
#include "Aether/Region.h"
#include "Aether/Sturm.h"
#include "Regions/Regions.h"

namespace aether {
using namespace layout;
int mapSheet(V3 p) { if (fernAt(p) == Fern::Turm) return 0; if (const Fern f = fernAt(p); f != Fern::Kein) return int(f) + 2; return int(realmAt(p)); }
const char* sheetName(int b) { return b == 0 ? "Lärchenfall und die Länder" : regionBook(b == 1 ? kRegElysara : b == 2 ? kRegUmbrael : kRegSturm + std::clamp(b, 3, kMapSheets - 1) - 3).def.name; }
bool sheetOpen(const Facts& f, int b) { if (b <= 0) return b == 0; if (b >= kMapSheets) return false; return b == 1 ? f.has("himmel.betreten") || f.has("gebiet.elysara") : b == 2 ? f.has("umbrael.betreten") || f.has("gebiet.umbrael") : f.has(std::string("gebiet.") + regionBook(kRegSturm + b - 3).def.id); }

// ------------------------------------------------------------------ Spur
static std::string trailKey(int b, int row, int half) { return "spur." + std::to_string(b) + "." + std::to_string(row) + (half ? ".1" : ".0"); }
static bool trailCell(V2 p, int& c, int& r) { const V2 q = mapUv(p); c = int(std::floor(q.x / kTrailCell)); r = int(std::floor(q.y / kTrailCell)); return c >= 0 && r >= 0 && c < kTrailCells && r < kTrailCells; }
bool trailAt(const Facts& f, int b, V2 p) { int c, r; return b >= 0 && b < 3 && trailCell(p, c, r) && (uint32_t(f.get(trailKey(b, r, c / 16))) >> (c % 16) & 1); }
bool trailMark(Facts& f, V3 p) {
	const int b = mapSheet(p); if (b > 2 || fernAt(p) == Fern::Turm) return false; bool neu = false; // was man ringsum sieht, zaehlt mit: rund einen halben Zellenschritt weit
	for (const V2 d : {V2{0, 0}, V2{42, 0}, V2{-42, 0}, V2{0, 42}, V2{0, -42}}) { int c, r; if (!trailCell(p.xy() + d, c, r)) continue; const std::string k = trailKey(b, r, c / 16); const uint32_t old = uint32_t(f.get(k)), now = old | 1u << (c % 16); if (now != old) { f.set(k, float(now)); neu = true; } } return neu;
}
MapKnown mapKnown(const Game& g, int pl, int b) {
	MapKnown k; const Facts& f = g.f; if (b < 0 || b >= kMapSheets || !sheetOpen(f, b)) { k.cell.assign(size_t(kMapCells * kMapCells), 0); return k; } if (b > 2) return k;
	k.cell.assign(size_t(kMapCells * kMapCells), b ? 1 : 0); const auto each = [&](auto&& fn) { for (int r = 0; r < kMapCells; ++r) for (int c = 0; c < kMapCells; ++c) fn(k.cell[size_t(r * kMapCells + c)], mapXy({(float(c) + .5f) * kMapCell, (float(r) + .5f) * kMapCell})); };
	std::vector<std::array<uint32_t, 2>> rows(size_t(kTrailCells), {0, 0}); for (int r = 0; r < kTrailCells; ++r) for (int h = 0; h < 2; ++h) rows[size_t(r)][size_t(h)] = uint32_t(f.get(trailKey(b, r, h)));
	if (b == 0) { bool been[kLands]; for (size_t i = 0; i < kLands; ++i) been[i] = !i || f.has(std::string("gebiet.") + regionBook(int(i)).def.id); each([&](uint8_t& q, V2 p) { if (len(p) < landEdge(std::atan2(p.y, p.x)) + 40.f && been[size_t(landAt(p.x, p.y))]) q = 1; }); }
	for (int r = 0; r < kMapCells; ++r) for (int c = 0; c < kMapCells; ++c) if (rows[size_t(r / 2)][size_t(c / 32)] >> (c / 2 % 16) & 1) k.cell[size_t(r * kMapCells + c)] = 2;
	const auto spot = [&](V2 at, float R, uint8_t v) { const V2 q = mapUv(at); for (int r = std::max(0, int((q.y - R) / kMapCell)); r <= std::min(kMapCells - 1, int((q.y + R) / kMapCell)); ++r) for (int c = std::max(0, int((q.x - R) / kMapCell)); c <= std::min(kMapCells - 1, int((q.x + R) / kMapCell)); ++c) if (len(V2{(float(c) + .5f) * kMapCell, (float(r) + .5f) * kMapCell} - q) < R) k.cell[size_t(r * kMapCells + c)] = std::max(k.cell[size_t(r * kMapCells + c)], v); };
	const MapData m = mapData(g, pl); for (const MapPlace& p : m.places) if (p.known != Known::No && p.kind != "land" && mapSheet(p.p) == b) spot(p.p.xy(), p.kind == "dorf" ? 110.f : 75.f, p.known == Known::Been ? 2 : 1); if (!b) { spot(kSquare.xy(), 130, 2); for (const MapWay& w : m.ways) if (w.known != Known::No) for (const V2 p : w.pts) spot(p, 45, w.known == Known::Been ? 2 : 1); }
	return k;
}

// ------------------------------------------------------------------ Eigene Marke
float mapFloor(const Game& g, int b, float x, float y) {
	if (b == 0) { const float r = len(V2{x, y}); return r < landEdge(std::atan2(y, x)) ? std::max(r < 262.f ? g.world.terrain.height(x, y) : landHeight(x, y), mapWater(x, y)) : -1e9f; } // nicht mapGround: das legt sich ein zweites Tal an if (b == 1) { float top = -1e9f; for (size_t q = 0; q < isles().size(); ++q) if (isleRim(q, x, y) < 1) top = std::max(top, isleTop(q, x, y)); return top; } if (b == 2) return hollowRim(x, y) < 1 ? hollowFloor(x, y) : -1e9f;
	float z = -1e9f; if (b == 3) return sturmGrund(x, y, z) ? z : -1e9f; const Fernwelt* w = fernwelt(sheetFern(b)); return w && w->grund(x, y, z) ? z : -1e9f;
}
static std::string markKey(const Game& g, int pl) { return "p." + g.players[size_t(pl)].id + ".marke"; }
MapMark mapMark(const Game& g, int pl) { MapMark m; if (pl < 0 || pl >= int(g.players.size())) return m; const std::string k = markKey(g, pl); const int b = int(g.f.get(k)) - 1; if (b < 0 || b >= kMapSheets) return m; m.on = true; m.sheet = b; const float x = g.f.get(k + ".x"), y = g.f.get(k + ".y"), z = mapFloor(g, b, x, y); m.p = {x, y, z > -1e8f ? z : b == 1 ? 300.f : b == 2 ? -396.f : b == 3 ? 920.f : 0.f}; return m; }
bool Game::mapUse(int pl, const std::string& id, int sheet, V3 at) {
	const std::string k = markKey(*this, pl); if (id == "marke.weg") { for (const char* e : {"", ".x", ".y"}) f.set(k + e, 0); return true; }
	if (id != "marke" || !sheetOpen(f, sheet) || std::fabs(at.x) > kMapHalf || std::fabs(at.y) > kMapHalf) return false; f.set(k, float(sheet + 1)); f.set(k + ".x", std::round(at.x)); f.set(k + ".y", std::round(at.y)); return true;
}
void Game::tickMap(int pl) { const Player& P = players[size_t(pl)]; trailMark(f, P.m.p); if (const MapMark m = mapMark(*this, pl); m.on && fernAt(P.m.p) != Fern::Turm && m.sheet == mapSheet(P.m.p) && distXY(m.p, P.m.p) < 7) { mapUse(pl, "marke.weg", 0, {}); emit(EvKind::Toast, pl, P.m.p, "Hier ist deine Marke. Der Faden ist wieder frei."); } }

// ------------------------------------------------------------------ Hoehen fuer den Plan
MapField mapField(Fern f) {
	MapField m; const auto ground = [&](float x, float y, float& z) { if (f == Fern::Sturm) return sturmGrund(x, y, z); const Fernwelt* w = fernwelt(f); return w && w->grund(x, y, z); }; if (f == Fern::Kein) return m;
	V2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}; const FernDef& d = fernDef(f); const float R = d.rand + 60, c = 4; float z; for (float y = d.mid.y - R; y <= d.mid.y + R; y += 8) for (float x = d.mid.x - R; x <= d.mid.x + R; x += 8) if (ground(x, y, z)) { lo = {std::min(lo.x, x), std::min(lo.y, y)}; hi = {std::max(hi.x, x), std::max(hi.y, y)}; } if (hi.x < lo.x) return m;
	m.lo = lo - V2{20, 20}; m.cell = c; m.nx = int((hi.x - lo.x + 40) / c) + 1; m.ny = int((hi.y - lo.y + 40) / c) + 1; m.lake = f == Fern::Kristall ? kKristallSee : -1e9f; m.h.reserve(size_t(m.nx * m.ny)); for (int j = 0; j < m.ny; ++j) for (int i = 0; i < m.nx; ++i) m.h.push_back(ground(m.lo.x + float(i) * c, m.lo.y + float(j) * c, z) ? z : -1e9f); return m;
}
} // namespace aether
