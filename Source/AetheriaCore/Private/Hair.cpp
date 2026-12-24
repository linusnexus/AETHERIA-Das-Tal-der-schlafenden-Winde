// Vorlaeufig: Auswahl und Schnittstelle stehen, Netz und Bewegung folgen.
#include "Aether/Hair.h"

namespace aether {
const std::vector<HairDef>& hairDefs() {
	static const std::vector<HairDef> d{
		{"kahl", "Kahl", 0}, {"stoppeln", "Glatze mit Stoppeln", 0}, {"kurz", "Kurz", 1}, {"scheitel", "Seitenscheitel", 1}, {"undercut", "Undercut", 1}, {"wuschel", "Wuschel", 1}, {"locken", "Locken", 2}, {"irokese", "Irokese", 1, 12}, {"knoten", "Hoher Knoten", 2, 15, true}, {"kranz", "Flechtkranz", 2, 11, true},
		{"zopf", "Langer Zopf", 3, 15, true}, {"zoepfe", "Zwei Zöpfe", 3, 13, true}, {"pony", "Pony mit Zopf", 3, 15, true}, {"offen", "Offen und lang", 3, 15}, {"dreads", "Dreadlocks", 3, 12, true}, {"reihen", "Geflochtene Reihen", 2, 13, true}, {"kapuze", "Flach anliegend", 1}, {"kinnlang", "Kinnlang", 2}, {"halb", "Halb hochgesteckt", 3, 10, true}, {"krause", "Krause Wolke", 2, 13}};
	return d;
}
const std::vector<HairDef>& beardDefs() { static const std::vector<HairDef> d{{"ohne", "Ohne", 0}, {"stoppeln", "Stoppeln", 0}, {"schnauz", "Schnauz", 1}, {"kinnbart", "Kinnbart", 1}, {"kurz", "Vollbart, kurz", 1}, {"lang", "Vollbart, lang", 3, 13}, {"geflochten", "Geflochtener Bart", 3, 13, true}, {"backen", "Backenbart", 1, 9}, {"zottel", "Zottelbart", 2, 12}}; return d; }
const std::vector<HairDef>& browDefs() { static const std::vector<HairDef> d{{"ohne", "Ohne", 0}, {"natur", "Natürlich"}, {"schmal", "Schmal geschwungen"}, {"buschig", "Buschig"}, {"gerade", "Gerade"}, {"steil", "Steil"}, {"kerbe", "Mit Kerbe"}}; return d; }
int hairIndex(const std::vector<HairDef>& d, const std::string& id) { for (size_t k = 0; k < d.size(); ++k) if (id == d[k].id) return int(k); return -1; }
const std::vector<HairTone>& hairTones() { static const std::vector<HairTone> t{{"braun", "Braun", {}}}; return t; }
BodyFx hairFx(const HairColor&, const BodyFx& like) { return like; }
std::shared_ptr<const HairMesh> hairMesh(int, int, int, const BodyFit&, uint32_t) { return nullptr; }
void hairRest(const HairMesh&, const std::vector<Xf>& body, std::vector<Xf>& pose) { pose = body; }
void HairSim::tick(const HairMesh& m, const std::vector<Xf>& body, float, const HairAir&, std::vector<Xf>& pose) { hairRest(m, body, pose); }
void HairSim::step(const HairMesh&, const std::vector<Xf>&, float, const HairAir&) {}
void hairGeo(const SkinMesh& m, const std::vector<Xf>& pose, const HairColor&, int stage, V3 origin, Geo& out) { skinTo(m, pose, stage, origin, out); }
} // namespace aether
