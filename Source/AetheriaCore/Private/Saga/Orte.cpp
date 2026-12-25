// Wo die zweite Haelfte spielt und wer dort neu dazukommt.
#include "Daten.h"
#include "Aether/Figure.h"
#include "Aether/Folk.h"
#include "Aether/Grove.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Hollow.h"
#include "Aether/Isles.h"
#include "Aether/Layout.h"
#include "Aether/Story.h"
#if __has_include("Aether/Outland.h")
#include "Aether/Outland.h"
#define SAGA_LAND 1
#endif

namespace aether {
using namespace layout;

// ------------------------------------------------------------------ Orte. Das neue Land kommt aus seiner eigenen Karte, sobald es sie gibt; die Zahlen hier sind dieselben wie dort.
const std::vector<SagaPlace>& sagaPlaces() {
	static const std::vector<SagaPlace> v = [] {
		std::vector<SagaPlace> p = {
			{"rahmen", "am Rahmen auf dem Dorfplatz", {-3.6f, 14.6f, 21.9f}, .9f, 7}, {"weberei", "in der Weberei", kMill + V3{.4f, -1.2f, kMillF2}, 0, 5}, {"platz", "auf dem Dorfplatz", kSquare, 0, 9}, {"mira", "vor Miras Haus", kHome + V3{0, -5.2f, 0}, -kPi * .5f, 6}, {"zimmerei", "vor der Zimmerei", kCarp + V3{5.4f, 0, 0}, 0, 6},
			{"siegelstein", "am Siegelstein beim Bergsee", sealFront(), 0, 7}, {"tisch", "an Miras Tisch", kHome + V3{0, -5.2f, 0}, -kPi * .5f, 6},
			{"dorf.glas", "in Siebenwimpel", {468, 436, 120}, 0, 22}, {"dorf.frost", "in Winterruh", {31, 589, 100}, 0, 22}, {"dorf.asche", "in Aschbrunn", {594, 84, 78}, 0, 22}, {"dorf.uhr", "in Stundenbrunn", {567, -443, 60}, 0, 22},
			{"dorf.nebel", "in Heimholz", {-435, 352, 44}, 0, 22}, {"dorf.kueste", "in Ebbe", {-760, -13, 13}, 0, 22}, {"dorf.gras", "in Windhalm", {-453, -453, 30}, 0, 22}, {"dorf.dorn", "in Rosenried", {29, -559, 40}, 0, 22},
			{"stadttor", "am Tor der Vergessenen Stadt", {152.f, 236.f, -404.f}, -kPi * .5f, 12}, {"nocthollow", "am Lesepult in Nocthollow", {149.4f, 52.0f, -399.f}, 0, 7}, {"seraphina", "in Seraphina", {322.f, 79.f, 329.f}, 0, 12},
			{"spiegeltor", "am Bergsee, wo der Spiegel steht", sealFront(), 0, 7}, {"spiegelplatz", "auf dem gespiegelten Dorfplatz", {-4.f, 21.f, -900.f}, 0, 12}, {"spiegelhaus", "in Silbers Werkstatt", {-28.f, 25.f, -900.f}, 0, 9}, {"fadenriss", "wo der Faden riss", sealFront(), 0, 7},
			// Arenen: Kennung gleich Kennung des Hueters
			{"mahlgast", "am Nordwestpass", {-270, 226, 70}, 0, 26}, {"saeumer", "an der alten Wechselstation", {-367, 524, 44}, 0, 24}, {"eldorn", "auf der wandernden Lichtung", {-596, 518, 44}, 0, 36}, {"velune", "am erloschenen Leuchtturm", {-883, 490, 44}, 0, 32}, {"heimweh", "im Moor hinter Heimholz", {-511, 679, 44}, 0, 40},
			{"ormund", "auf der Glockenbank", {-941, 132, 13}, 0, 40}, {"glimmrachen", "in der Nebelbucht", {-752, 274, 13}, 0, 40}, {"thalassa", "im Gezeitentempel", {-935, -216, 13}, 0, 44}, {"halmar", "in der offenen Steppe", {-678, -424, 30}, 0, 44}, {"hortulan", "in der Kornkammer", {-345, -598, 30}, 0, 28}, {"strohkoenig", "auf dem Galgenhügel ohne Galgen", {-762, -663, 30}, 0, 36},
			{"unk", "am Laternenteich", {-160, -640, 40}, 0, 36}, {"hecke", "im verwachsenen Garten", {189, -705, 40}, 0, 32}, {"ysra", "im Rosenkessel", {152, -958, 40}, 0, 44}, {"nyxar", "in der Thronhalle von Umbrael", kThroneFore, 0, 20}, {"aurelion", "auf dem Sonnenrad", kCrownFore, 0, 20},
			{"trommler", "am Trommelpass", {665, 368, 120}, 0, 40}, {"siebenschnur", "über dem Glasgrat", {546, 651, 120}, 0, 46}, {"skerrin", "am Gipfelnest", {777, 676, 120}, 0, 38}, {"reif", "am gefrorenen See", {-157, 682, 100}, 0, 44}, {"frostine", "im Eistheater", {132, 748, 100}, 0, 28}, {"firnvater", "im Gletscherkessel", {-103, 985, 100}, 0, 48},
			{"schlacke", "am Glutsee", {794, -97, 78}, 0, 48}, {"aschenbraut", "an der verbrannten Kapelle", {708, 216, 78}, 0, 28}, {"vharok", "im Krater", {978, 68, 78}, 0, 48}, {"zeigerstich", "auf der Sonnenuhr", {373, -495, 60}, 0, 45}, {"sandmann", "an der Oase", {787, -436, 60}, 0, 36}, {"orun", "im Stundentempel", {812, -681, 60}, 0, 46},
			{"kaelis", "im Sturmreich", {372.f, 112.f, 520.f}, 0, 60}, {"astrolab", "am Rand des Himmels", {600.f, 240.f, 560.f}, 0, 60}, {"kantor", "in der Hohlen Kathedrale", {152.f, 420.f, -430.f}, 0, 40}, {"koenig", "auf dem Thronplatz der Vergessenen Stadt", {152.f, 480.f, -430.f}, 0, 40}, {"prismahydra", "im Kristallabgrund", {20.f, 120.f, -520.f}, 0, 40},
			{"silber", "in Silbers Werkstatt", {-28.f, 25.f, -900.f}, 0, 20}, {"doppel", "auf dem gespiegelten Dorfplatz", {-4.f, 21.f, -900.f}, 0, 24}, {"eclipse", "über dem Riss", {185.f, 35.f, 900.f}, 0, 40}, {"riss", "in der Leere", {185.f, 35.f, 940.f}, 0, 40}};
#ifdef SAGA_LAND
		for (SagaPlace& q : p) if (const LandSite* s = landSite(q.id)) { q.p = {s->p.x, s->p.y, s->z}; q.yaw = s->yaw; }
#endif
		return p; }();
	return v;
}
const SagaPlace* sagaPlace(const std::string& id) { for (const SagaPlace& p : sagaPlaces()) if (id == p.id) return &p; return nullptr; }
} // namespace aether
