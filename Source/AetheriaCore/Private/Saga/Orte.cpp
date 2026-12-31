// Wo die zweite Haelfte spielt. Kampfplaetze und Doerfer kommen aus ihren eigenen Verzeichnissen, hier stehen nur Namen und die paar Plaetze im Tal.
#include "Daten.h"
#include "Aether/Arena.h"
#include "Aether/Archiv.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Berg.h"
#include "Aether/Gerippe.h"
#include "Aether/Hamlet.h"
#include "Aether/Isles.h"
#include "Aether/Mond.h"
#include "Aether/Layout.h"
#include "Aether/Outland.h"
#include "Aether/Region.h"
#include "Aether/Story.h"

namespace aether {
using namespace layout;

const std::vector<SagaPlace>& sagaPlaces() {
	static const std::vector<SagaPlace> v = [] {
		std::vector<SagaPlace> p = {
			{"rahmen", "am Rahmen auf dem Dorfplatz", kSagaRahmen, kSagaRahmenYaw, 7, ""}, {"weberei", "in der Weberei", kMill + V3{.4f, -1.2f, kMillF2}, 0, 5, ""}, {"mira", "vor Miras Haus", kHome + V3{0, -5.2f, 0}, -kPi * .5f, 6, ""}, {"zimmerei", "vor der Zimmerei", kCarp + V3{5.4f, 0, 0}, 0, 6, ""},
			{"siegelstein", "am Siegelstein beim Bergsee", sealFront(), 0, 7, ""}, {"nocthollow", "in Nocthollow", {149.4f, 52.f, -399.f}, 0, 7, ""}, {"seraphina", "in Seraphina", {322.f, 79.f, 329.f}, 0, 12, ""},
			{"spiegelplatz", "auf dem gespiegelten Dorfplatz", {}, 0, 12, "spiegel"}, {"spiegelhaus", "in Silbers Werkstatt", {}, 0, 9, "spiegel"},
			{"kaelis", "am Sattelring", {}, 0, 60, "sturmreich"}, {"astrolab", "am Rand des Himmels", {}, 0, 60, "sturmreich"}, {"kantor", "in der Hohlen Kathedrale", {}, 0, 40, "stadt"}, {"koenig", "auf dem Thronplatz der Vergessenen Stadt", {}, 0, 40, "stadt"},
			{"prismahydra", "im Prismengrund", {}, 0, 40, "kristall"}, {"silber", "in Silbers Werkstatt", {}, 0, 20, "spiegel"}, {"doppel", "auf dem gespiegelten Dorfplatz", {}, 0, 24, "spiegel"}, {"eclipse", "über dem Riss", {}, 0, 40, "leere"}, {"riss", "vor dem Schnitt", {}, 0, 40, "leere"},
			{"gerippe", "auf Isgards Ausguck im Gerippe", {}, 0, 8, "gerippe"}, {"archiv", "am Planschrank im Tintenarchiv", {}, 0, 12, "archiv"}, {"mond", "an Menas Kreidebeet im Mondgarten", {}, 0, 9, "mond"}, {"gallrich", "im Magen des Himmelswals", {}, 0, 40, "gerippe"}, {"rippmeister", "in der Werkstatt der Rippen", {}, 0, 44, "gerippe"}, {"zensor", "im gestrichenen Saal des Tintenarchivs", {}, 0, 34, "archiv"}, {"tintenmaul", "am Tintenmeer", {}, 0, 46, "archiv"}, {"selenar", "im Steingarten auf dem Mond", {}, 0, 40, "mond"}, {"hungermond", "am grossen Krater im Mondgarten", {}, 0, 52, "mond"},
			{"nyxar", "in der Thronhalle von Umbrael", kThroneFore, 0, 20, ""}, {"aurelion", "auf dem Sonnenrad", kCrownFore, 0, 20, ""}};
		// hinter einem Portal: gezeigt wird immer der Rahmen, durch den man geht
		for (SagaPlace& q : p) for (const PortalDef& d : portals()) if (std::string(q.portal) == d.id) { q.p = std::string(d.id) == "leere" ? sealFront() : d.p; q.yaw = d.yaw; q.there = d.to; if (const ArenaDef* a = arenaOf(q.id)) q.there = {a->p.x, a->p.y, a->z}, q.yaw = a->yaw; else if (const LandSite* s = landSite(q.id)) q.there = {s->p.x, s->p.y, s->z}, q.yaw = s->yaw; 
			if (const ArenaDef* a = arenaOf(std::string(q.id) == "spiegelplatz" ? "doppel" : std::string(q.id) == "spiegelhaus" ? "silber" : "-")) { q.there = V3{a->p.x, a->p.y, a->z} + yawDir(a->yaw) * std::min(13.f, a->r - 3); q.yaw = wrapPi(a->yaw + kPi); } /* dieselben Plaetze, am Rand zum Ankommenden: in der Mitte steht oder lag der Hueter */ } // sobald ein Kampfplatz oder ein LandSite diese Kennung traegt, gilt er; bis dahin die Ankunft
		for (SagaPlace& q : p) if (const std::string id = q.id; id == "gerippe") q.there = kGerippeBuehne, q.yaw = .95f - kPi; else if (id == "archiv") q.there = kArchivBuehne, q.yaw = kPi * .5f; else if (id == "mond") q.there = kMondBuehne, q.yaw = yawOf(kMondBlick * -1.f); // hinter den Leuten liegt, wovon sie reden
		{ size_t o = 0; while (o < hamlets().size() && std::string(hamlets()[o].id) != "glutzahn") ++o; if (o < hamlets().size()) { const Xf X = hamletPlan(o).at; p.push_back({"dorf.orks", "am Glutstrom in Glutzahn", X.at({15.2f, -31.2f, 0}), yawOf(X.dir({0, 1, 0})), 18, ""}); } }
		if (const LandSite* s = landSite("dorf.zwerge")) p.push_back({"dorf.zwerge", "vor dem Tor von Hallgrund", {kBergVor.x + 1, kBergVor.y, s->z}, kPi, 18, ""}); // die Leute stehen vor dem Tor, der Weg kommt von Westen
		static const char* const dorf[][2] = {{"dorf.glas", "in Siebenwimpel"}, {"dorf.frost", "in Winterruh"}, {"dorf.asche", "in Aschbrunn"}, {"dorf.uhr", "in Stundenbrunn"}, {"dorf.nebel", "in Heimholz"}, {"dorf.kueste", "in Ebbe"}, {"dorf.gras", "in Windhalm"}, {"dorf.dorn", "in Rosenried"}, {"dorf.elfen", "in Hochlaub"}};
		for (const auto& d : dorf) if (const LandSite* s = landSite(d[0])) p.push_back({d[0], d[1], V3{s->p.x, s->p.y, s->z} + rot(qYaw(s->yaw), V3{6.3f, 0, 0}), s->yaw, 22, ""}); // vor dem Brunnen, auf der Seite des Wegs
		static const char* const platz[][2] = {{"mahlgast", "an der Unteren Mühle"}, {"saeumer", "an der alten Wechselstation"}, {"eldorn", "auf der Lichtung im Nebelwald"}, {"velune", "am erloschenen Leuchtturm"}, {"heimweh", "im Moor hinter Heimholz"}, {"ormund", "auf der Glockenbank"}, {"glimmrachen", "in der Nebelbucht"}, {"thalassa", "im Gezeitentempel"},
			{"halmar", "in der offenen Steppe"}, {"hortulan", "in der Kornkammer"}, {"strohkoenig", "auf dem Galgenhügel ohne Galgen"}, {"unk", "am Laternenteich"}, {"hecke", "im verwachsenen Garten"}, {"ysra", "im Rosenkessel"}, {"trommler", "am Trommelpass"}, {"siebenschnur", "über dem Glasgrat"}, {"skerrin", "am Gipfelnest"}, {"reif", "auf dem gefrorenen See"},
			{"frostine", "im Eistheater"}, {"firnvater", "im Gletscherkessel"}, {"schlacke", "am Glutsee"}, {"aschenbraut", "an der verbrannten Kapelle"}, {"vharok", "im Krater"}, {"zeigerstich", "auf der Sonnenuhr"}, {"sandmann", "an der Oase"}, {"orun", "im Stundentempel"}};
		for (const auto& d : platz) if (const ArenaDef* a = arenaOf(d[0])) p.push_back({d[0], d[1], {a->p.x, a->p.y, a->z}, a->yaw, a->r, ""});
		return p; }();
	return v;
}
const SagaPlace* sagaPlace(const std::string& id) { for (const SagaPlace& p : sagaPlaces()) if (id == p.id) return &p; return nullptr; }
} // namespace aether
