// Auf- und Abbau der Orte hinter den Portalen, siehe Aether/FernBau.h
#include "Aether/FernBau.h"
#include "Aether/Arena.h"
#include "Aether/Game.h"
#include "Aether/Fernwelt.h"
#include "Aether/Sturm.h"
#include "Regions/Regions.h"
#include <chrono>

namespace aether {
void buildFernTor(World& o, Fern f); void bakeAO(std::vector<Geo>& geos, const std::vector<Tri>& tris, const Terrain& terrain); // RegionSites.cpp, World.cpp
template <class T> static void knapp(std::vector<T>& a) { if (a.capacity() > a.size() + a.size() / 16) { std::vector<T> b(a.begin(), a.end()); a.swap(b); } } // shrink_to_fit tut im Browser nichts
static int eigene(Fern f) { const Fernwelt* w = fernwelt(f); return f == Fern::Sturm ? sturmTeile() : w ? w->teile : 0; }
int fernTeile(Fern f) { return f == Fern::Kein ? 0 : eigene(f) + 2; }
void fernTeil(World& o, Fern f, int k) {
	const int n = eigene(f); if (k < n) { if (f == Fern::Sturm) sturmTeil(o, k); else fernwelt(f)->teil(o, k); return; }
	if (k == n) { buildArenas(o, f); buildFernTor(o, f); return; }
	std::vector<Tri> t; size_t m = 0; for (const Geo& g : o.geos) m += g.col.size(); t.reserve(m); for (Geo& g : o.geos) { t.insert(t.end(), g.col.begin(), g.col.end()); std::vector<Tri>().swap(g.col); } o.col.build(nullptr, std::move(t));
	for (auto* l : {&o.geos, &o.protos}) for (Geo& g : *l) for (Mesh& q : g.m) { knapp(q.v); knapp(q.i); }
}
void fernWelt(World& o, Fern f, const Terrain* verdeckung) { for (int k = 0; k < fernTeile(f); ++k) fernTeil(o, f, k); if (verdeckung) bakeAO(o.geos, o.col.all(), *verdeckung); }

void fernAn(World& w, World& o, Fern f, size_t licht) {
	World::Hang& h = w.hang; const uint32_t s = h.stand + 1; h = {f, w.geos.size(), w.protos.size(), w.inst.size(), w.grass.size(), o.lights.size(), s};
	w.geos.reserve(h.geos + o.geos.size()); for (Geo& g : o.geos) w.geos.push_back(std::move(g)); w.protos.reserve(h.protos + o.protos.size()); for (Geo& g : o.protos) w.protos.push_back(std::move(g));
	auto dazu = [&](std::vector<Inst>& a, std::vector<Inst>& b) { a.reserve(a.size() + b.size()); for (Inst i : b) { i.proto = uint16_t(i.proto + h.protos); a.push_back(i); } std::vector<Inst>().swap(b); }; dazu(w.inst, o.inst); dazu(w.grass, o.grass);
	w.lights.insert(w.lights.begin() + std::ptrdiff_t(licht), o.lights.begin(), o.lights.end());
}
void fernAb(World& w, size_t licht) {
	World::Hang& h = w.hang; if (h.f == Fern::Kein) return; w.lights.erase(w.lights.begin() + std::ptrdiff_t(licht), w.lights.begin() + std::ptrdiff_t(licht + h.lights)); w.geos.resize(h.geos); w.protos.resize(h.protos); w.inst.resize(h.inst); w.grass.resize(h.grass);
	knapp(w.inst); knapp(w.grass); h = {Fern::Kein, 0, 0, 0, 0, 0, h.stand + 1};
}

// ------------------------------------------------------------------ im Spiel
bool Game::fernDa(V3 p) const { const Fern o = fernAt(p); return eigene(o) == 0 || world.col.ort[size_t(o)]; }
bool Game::fernReist(int pl) const { return pl >= 0 && size_t(pl) < players.size() && (players[size_t(pl)].reise >= 0 || !fernDa(players[size_t(pl)].m.p) || (fern.vorab != Fern::Kein && pl == ich)); }
void Game::fernBauen(Fern o, bool alles) {
	if (fern.wird != o) { fern.bau = std::make_shared<World>(); fern.wird = o; fern.teil = 0; }
	const auto t0 = std::chrono::steady_clock::now(); const int n = fernTeile(o); spiegelTal(&world); while (fern.teil < n) { fernTeil(*fern.bau, o, fern.teil++); if (!alles && std::chrono::steady_clock::now() - t0 > std::chrono::milliseconds(24)) return; }
	if (!world.col.ort[size_t(o)]) { world.col.ort[size_t(o)] = std::make_shared<const Collision>(std::move(fern.bau->col)); ++world.col.rev; fern.licht[size_t(o)] = fern.bau->lights; } if (fern.verdeckung) fern.verdeckung(o, *fern.bau);
	const Player* P = size_t(ich) < players.size() ? &players[size_t(ich)] : nullptr; if (P && fernZiel(*P) == o) { if (world.hang.f != Fern::Kein) { baseLights -= world.hang.lights; fernAb(world, baseLights); } fernAn(world, *fern.bau, o, baseLights); baseLights += world.hang.lights; }
	fern.bau.reset(); fern.wird = Fern::Kein; fern.teil = 0;
}
Fern Game::fernZiel(const Player& P) const { // wo diese Figur gleich steht
	if (&P == &players[size_t(ich)] && fern.vorab != Fern::Kein) return fern.vorab; return P.reise >= 0 ? fernAt(P.reise < 100 ? portals()[size_t(P.reise)].to : portals()[size_t(P.reise - 100)].p) : fernAt(P.m.p);
}
void Game::tickFern(float dt) {
	if (size_t(ich) >= players.size()) return; if (fern.vorab != Fern::Kein && ((fern.vorabT += dt) > 15 || fernAt(players[size_t(ich)].m.p) == fern.vorab)) fern.vorab = Fern::Kein;
	bool braucht[6] = {}; Fern los = Fern::Kein; bool drin = false; const Fern sicht = fernZiel(players[size_t(ich)]);
	for (size_t i = 0; i < players.size(); ++i) { const Player& P = players[i]; if (!P.used || (!authority && int(i) != ich)) continue; for (const Fern o : {fernAt(P.m.p), fernZiel(P)}) { if (o == Fern::Kein || eigene(o) == 0) continue; braucht[size_t(o)] = true; if (world.col.ort[size_t(o)] && (o != sicht || world.hang.f == o)) continue; const bool d = o == fernAt(P.m.p) && !world.col.ort[size_t(o)]; if (los == Fern::Kein || (d && !drin)) { los = o; drin = d; } } }
	if (los != Fern::Kein) fernBauen(los, !fern.ruhig); else if (fern.bau) { fern.bau.reset(); fern.wird = Fern::Kein; fern.teil = 0; }
	if (world.hang.f != Fern::Kein && world.hang.f != sicht && world.hang.f != fernAt(players[size_t(ich)].m.p)) { baseLights -= world.hang.lights; fernAb(world, baseLights); }
	for (size_t o = 1; o < 6; ++o) if (world.col.ort[o] && world.hang.f != Fern(o)) { fern.leer[o] = braucht[o] ? 0.f : fern.leer[o] + dt; if (fern.leer[o] > 1) { world.col.ort[o].reset(); ++world.col.rev; std::vector<Light>().swap(fern.licht[o]); fern.leer[o] = 0; } }
	if (!authority) return; for (size_t i = 0; i < players.size(); ++i) { Player& P = players[i]; if (P.reise < 0) continue; // hinter dem Schwarzbild
		const bool heim = P.reise >= 100; const PortalDef& p = portals()[size_t(P.reise % 100)]; const V3 to = heim ? p.p - yawDir(p.yaw) * 2.6f + V3{0, 0, .3f} : p.to; const float y = heim ? wrapPi(p.yaw + kPi) : p.toYaw; P.reiseT += dt; P.in = {}; P.m.v = {}; P.fight.safe = std::max(P.fight.safe, 1.f);
		if (P.fight.down > 0 || !P.used) { P.reise = -1; continue; } if (P.reiseT < .3f || !fernDa(to) || (int(i) == ich && fernAt(to) != Fern::Kein && world.hang.f != fernAt(to))) continue;
		P.reise = -1; if (!heim) f.set(std::string("gebiet.") + p.id, 1); emit(EvKind::Effect, -1, to, "rast.reise", std::to_string(i), y, P.m.p); P.m.teleport(to, y); taleFeel(events.back()); }
}
} // namespace aether
