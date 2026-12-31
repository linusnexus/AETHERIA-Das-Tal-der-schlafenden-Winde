// Stadt der Zwerge: Daten des Dorfs (Lage der Stuecke, Wege). Gebaut wird in Zwerg*.cpp
#include "Zwerg.h"

namespace aether {
using namespace zwerg;
HamletDef hamletZwergenstadt() {
	HamletDef d; d.id = "hallgrund"; d.name = "Hallgrund"; d.hello = "Tritt ein, der Berg ist warm."; d.site = "dorf.zwerge"; constexpr V2 u{.1f, .1f}; // unter dem Berg: oben darf alles wachsen
	const auto ort = [](int feld, float r, float quer = 0) { const V3 e = yawDir(float(feld) * kPi / 6), n{-e.y, e.x, 0}; return V2{kSchachtX + e.x * r + n.x * quer, e.y * r + n.y * quer}; };
	const auto fels = [](void (*f)(Kit&, const HouseArgs&)) { return [f](Kit& k, const HouseArgs& a) { k.kante = .045f; f(k, a); for (Geo* g : {&k.g, &a.room.g, &a.away.g, &a.fein.g}) behauen(*g); }; };
	d.kinds = {{"zg.tor", "hallgrund", u, fels(tor)}, {"zg.halle", "hallgrund", u, fels(halle)}, {"zg.schacht", "hallgrund", u, fels(schacht)}, {"zg.rast", "hallgrund", u, fels(schenke)}, {"zg.laden", "hallgrund", u, fels(laden)}, {"zg.schmiede", "hallgrund", u, fels(schmiede)}, {"zg.schatz", "hallgrund", u, fels(schatz)}, {"zg.bahn", "hallgrund", u, fels(bahnhof)}, {"zg.stube0", "hallgrund", u, fels(stube0)}, {"zg.stube1", "hallgrund", u, fels(stube1)}, {"zg.stube2", "hallgrund", u, fels(stube2)}, {"zg.stube3", "hallgrund", u, fels(stube3)}, {"zg.rad", "hallgrund", u, [](Kit& k, const HouseArgs&) { wasserrad(k); }}};
	const V2 w = ort(8, 10.9f, -2.6f); d.ground = "zg.tor"; d.items = {{"zg.halle", {0, 0, 0}, 0, "halle", "halle"}, {"zg.schacht", {0, 0, 0}, 0, "schacht", "halle.ende"}, {"zg.rad", {w.x, w.y, kF + kEbene[0] + 2.6f}, 240}};
	d.houses = {{"rast", "zg.rast", "Zum Kupferkessel", ort(3, kSchR), 90, "schacht.r2.3"}, {"laden", "zg.laden", "Edelsteinladen", ort(9, kSchR), 270, "schacht.r2.9"}, {"schmiede", "zg.schmiede", "Hauptschmiede", ort(8, kSchR), 240, "schacht.r0.8"}, {"schatz", "zg.schatz", "Schatzkammer", ort(6, kSchR), 180, "schacht.r2.6"}, {"bahn", "zg.bahn", "Lorenbahnhof", ort(3, kSchR), 90, "schacht.r1.3"},
		{"stube1", "zg.stube0", "Stube des Steinmetzen", ort(3, kSchR), 90, "schacht.r3.3"}, {"stube2", "zg.stube1", "Stube der Kartenzeichnerin", ort(5, kSchR), 150, "schacht.r3.5"}, {"stube3", "zg.stube2", "Stube der Spielleute", ort(7, kSchR), 210, "schacht.r3.7"}, {"stube4", "zg.stube3", "Stube der Schleiferin", ort(9, kSchR), 270, "schacht.r3.9"}};
	d.raum = 118; d.tief = 30; d.hoch = 26; d.fugen = {{"stirn", "halle.nstirn2"}, {"stirn", "halle.sstirn2"}, {"halle.nhinten", "schacht.r3.1"}, {"halle.shinten", "schacht.r3.11"}};
	d.lanes = {{{0, 0}, {0, 0}, 16.5f}, {{-18, 0}, {-29, 0}, 15.f}, {{0, 0}, {40, 0}, 2.4f}}; return d;
}
} // namespace aether
