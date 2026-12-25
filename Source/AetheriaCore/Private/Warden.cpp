#include "Aether/Warden.h"
#include "Aether/Game.h"

namespace aether {
const std::vector<WardenDef>& wardenDefs() {
	static const std::vector<WardenDef> d = {
		{"mahlgast", "Mahlgast, der vergessene Mühlstein", 5, "tal", "Nordwestpass", 4, false},
		{"saeumer", "Der letzte Säumer", 9, "nebel", "Alte Wechselstation", 2.2f, false},
		{"eldorn", "Eldorn, der Waldträger", 11, "nebel", "Lichtung im Nebelwald", 6, false},
		{"velune", "Velune, die Nachtschwärmerin", 13, "nebel", "Erloschener Leuchtturm", 5, false},
		{"heimweh", "Heimweh, das wandernde Haus", 14, "nebel", "Moor hinter Heimholz", 9, true},
		{"ormund", "Ormund, der Glöckner der Ebbe", 16, "kueste", "Glockenbank", 8, false},
		{"glimmrachen", "Glimmrachen", 18, "kueste", "Nebelbucht", 8, false},
		{"thalassa", "Thalassa, die Herrin der Ebbe", 20, "kueste", "Gezeitentempel", 10, true},
		{"halmar", "Halmar, das Windross", 19, "gras", "Offene Steppe", 5, false},
		{"hortulan", "Graf Hortulan", 21, "gras", "Kornkammer", 4, false},
		{"strohkoenig", "Der Strohkönig", 24, "gras", "Galgenhügel ohne Galgen", 7, true},
		{"unk", "Muhme Unk", 25, "dorn", "Laternenteich", 6, false},
		{"hecke", "Der Heckenschneider", 27, "dorn", "Verwachsener Garten", 5, false},
		{"ysra", "Ysra, die Mutter der Dornen", 29, "dorn", "Rosenkessel", 9, true},
		{"nyxar", "Nyxar, Herrscher der Schatten", 31, "umbrael", "Halle der versunkenen Krone", 12, true},
		{"aurelion", "Aurelion, Wächter Elysaras", 34, "elysara", "Sonnenrad", 14, true},
		{"trommler", "Donnerbauch", 36, "glas", "Trommelpass", 9, false},
		{"siebenschnur", "Siebenschnur", 38, "glas", "Über dem Glasgrat", 30, false},
		{"skerrin", "Skerrin, der Scherbenvogel", 40, "glas", "Gipfelnest", 8, true},
		{"reif", "Rauh und Reif", 42, "frost", "Gefrorener See", 4, false},
		{"frostine", "Frostine, die letzte Tänzerin", 44, "frost", "Eistheater", 2.4f, false},
		{"firnvater", "Firnvater", 47, "frost", "Gletscherkessel", 13, true},
		{"schlacke", "Morr, der Schlackenwurm", 49, "asche", "Glutsee", 26, false},
		{"aschenbraut", "Die Aschenbraut", 52, "asche", "Verbrannte Kapelle", 3, false},
		{"vharok", "Vharok, die Esse", 55, "asche", "Krater", 12, true},
		{"zeigerstich", "Zeigerstich", 57, "uhr", "Sonnenuhr", 9, false},
		{"sandmann", "Der Sandmann", 59, "uhr", "Oase", 2.3f, false},
		{"orun", "Orun, Hüter der letzten Stunde", 62, "uhr", "Stundentempel", 11, true},
		{"kaelis", "Kaelis, die Sturmreiterin", 64, "sturmreich", "Gewitterring", 7, true},
		{"kantor", "Der Kantor", 66, "stadt", "Hohle Kathedrale", 10, false},
		{"astrolab", "Astrolab", 68, "sturmreich", "Rand des Himmels", 12, true},
		{"prismahydra", "Prismahydra", 70, "kristall", "Kristallabgrund", 14, true},
		{"koenig", "Der kopflose König", 74, "stadt", "Thronplatz", 4.5f, true},
		{"silber", "Meister Silber", 77, "spiegel", "Werkstatt", 3, false},
		{"doppel", "Der Doppelgänger", 80, "spiegel", "Gespiegelter Dorfplatz", 1.8f, true},
		{"eclipse", "Eclipse", 92, "leere", "Über dem Riss", 20, true},
		{"riss", "Der Riss", 100, "leere", "Dort, wo der Faden riss", 30, true}};
	return d;
}
int wardenIndex(const std::string& id) { const auto& d = wardenDefs(); for (size_t i = 0; i < d.size(); ++i) if (id == d[i].id) return int(i); return -1; }
} // namespace aether
