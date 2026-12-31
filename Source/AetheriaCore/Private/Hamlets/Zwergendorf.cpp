// Stadt der Zwerge: Daten des Dorfs (Lage der Stuecke, Wege). Gebaut wird in Zwerg*.cpp
#include "Zwerg.h"

namespace aether {
using namespace zwerg;
HamletDef hamletZwerge() {
	HamletDef d; d.id = "erzgrund"; d.name = "Erzgrund"; d.hello = "Tritt ein, der Berg ist warm."; d.site = "dorf.zwerge";
	d.kinds = {{"zg.tor", "erzgrund", {.1f, .1f}, tor}, {"zg.halle", "erzgrund", {.1f, .1f}, halle}, {"zg.schacht", "erzgrund", {.1f, .1f}, schacht}};
	d.ground = "zg.tor"; d.items = {{"zg.halle", {0, 0, 0}, 0, "halle", "halle"}, {"zg.schacht", {0, 0, 0}, 0, "schacht", "halle.ende"}}; d.lanes = {{{0, 0}, {0, 0}, 16.5f}, {{-18, 0}, {-29, 0}, 15.f}, {{0, 0}, {40, 0}, 2.4f}}; d.houses = {}; return d;
}
} // namespace aether
