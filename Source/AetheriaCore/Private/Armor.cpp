#include "Aether/Armor.h"
#include "Aether/Skin.h"

namespace aether {
const std::vector<ArmorSetDef>& armorSets() {
	static const std::vector<ArmorSetDef> S = {
		{"wanderleder", "Wanderleder", "tal", "Lärchenfall", 1, 1, true, {"Krempenhut", "Wanderkoller", "Handstulpen", "Wegbeinlinge"}, "Riecht nach Rauch, Käse und jemandem, der den Weg kennt.",
			"Ausdauer erholt sich 15 % schneller.", "Ein Ausweichen im letzten Augenblick schenkt dir 4 s lang freien Atem: Sprint, Klettern und Ausweichen kosten nichts.", hex(0x7d4f2e), hex(0xd9cdb4), hex(0x8c9a6b)},
		{"saeumerkette", "Säumerkette", "valdoria", "Valdoria", 8, 2, true, {"Säumerhaube", "Jochhemd", "Seilfäuste", "Kettenschurz"}, "Am Joch hing einmal ein halber Haushalt. Jetzt hängst du daran.",
			"8 % mehr Schutz. Abgewehrte Hiebe schieben dich nicht mehr zurück.", "Nach einer gelungenen Abwehr wirft das Joch ein Seil: Der Gegner wird herangezogen, dein nächster Hieb innert 3 s trifft 40 % härter.", hex(0x8d949a), hex(0x6e4a2f), hex(0xc99a4b)},
		{"nebelloden", "Nebelloden", "nebel", "Nebelwald", 11, 0, true, {"Spitzkapuze", "Moosumhang", "Filzstulpen", "Nebelbeinlinge"}, "Wird nie ganz trocken. Du auch nicht, aber es stört dich weniger.",
			"Gegner bemerken dich erst auf halbe Entfernung.", "Ausweichen lässt ein Nebelbild zurück, das 2 s lang alle Blicke auf sich zieht. Hiebe aus dem Nebel treffen 25 % härter.", hex(0x55624f), hex(0x8f9c9b), hex(0xc58b3c)},
		{"steinplatte", "Steinplatte", "steinmahr", "Steinmahr", 14, 2, false, {"Findlingshelm", "Schieferbrust", "Mörserfäuste", "Sockelbeine"}, "Der Steinmetz hat nur gefragt, ob du viel schwimmst.",
			"12 % mehr Schutz. Deine Haltung bricht seltener.", "Wer 1 s fest steht, wird zu Fels: Der nächste Treffer macht nur halben Schaden und die Splitter verletzen alle ringsum. Danach 12 s Pause.", hex(0x6f7780), hex(0x8a6a48), hex(0xb57a45)},
		{"tangpanzer", "Tangpanzer", "kueste", "Versunkene Küste", 17, 2, false, {"Krebshaube", "Napfbrust", "Scherenstulpen", "Tangschurz"}, "Bei Ebbe leicht muffig, bei Flut in bester Laune.",
			"Nässe schadet dir nicht. Im Wasser und im Regen machst du 10 % mehr Schaden.", "Jeder fünfte Treffer ruft eine Welle, die Gegner fünf Meter weit schiebt und Flutschaden macht.", hex(0x2f7f80), hex(0xd99a9a), hex(0xeae6d8)},
		{"falterseide", "Falterseide", "velune", "Nebelwald, erloschener Leuchtturm", 18, 0, true, {"Fühlerdiadem", "Falterkragen", "Staubhandschuhe", "Flügelrock"}, "Nicht zu nah an Lampen stehen. Es ist ihr peinlich.",
			"Fertigkeiten kosten 10 % weniger Glanz.", "Im Dunkeln laden Treffer 30 % mehr Glanz. Beim Gleiten rieselt Staub, der Gegner unter dir 1.5 s blendet.", hex(0xe6dcc4), hex(0x6f7b93), hex(0xc9d2dc)},
		{"graslaeufer", "Grasläufer", "gras", "Grasmeer", 21, 1, true, {"Halmkamm", "Halmumhang", "Garbenbinden", "Läuferbeine"}, "Raschelt. Wer zuhört, hört dich kommen, aber selten zweimal.",
			"Du läufst 6 % schneller.", "Nach 3 s Sprint wird dein nächster Hieb zum Ansturm: 60 % mehr Schaden, und er reisst eine Schneise durch alles, was im Weg steht.", hex(0xd2ad5a), hex(0x6fa3c4), hex(0xf2ead6)},
		{"dornenkleid", "Dornenkleid", "dorn", "Dornenwald", 27, 1, true, {"Rosenkranz", "Dornenmieder", "Rankenstulpen", "Blütenrock"}, "Umarmungen bitte nur nach Voranmeldung.",
			"Wer dich trifft, bekommt 15 % des Schadens zurück.", "Treffer setzen Dornen, höchstens fünf. Ein schwerer Hieb lässt sie aufblühen: 12 % Schaden je Dorn, und jede Blüte heilt dich ein wenig.", hex(0x2f4a35), hex(0xd98a94), hex(0xe0b04c)},
		{"nachtstahl", "Nachtstahl", "nyxar", "Umbrael, Thronhalle", 31, 2, false, {"Sichelkrone", "Nachtbrust", "Nachtklauen", "Schattenschienen"}, "Aus dem Schweigen zwischen zwei Glockenschlägen geschmiedet. Quietscht trotzdem.",
			"Schwere und geladene Hiebe treffen 10 % härter.", "Bricht die Haltung eines Gegners, öffnet sich ein dunkler Ring um ihn: 4 s lang trifft darin jeder Hieb 20 % härter und gibt dir Leben zurück.", hex(0x23262e), hex(0x8f9fb2), hex(0xa98a4c)},
		{"gaertnerornat", "Gärtnerornat", "elysara", "Elysara", 32, 0, true, {"Spalierkranz", "Gärtnerrobe", "Samenstulpen", "Beetschurz"}, "In der linken Tasche ist immer noch Erde. Sie gehört dorthin.",
			"Heilung wirkt 15 % stärker.", "Nach jeder Stärkung wächst ein Beet um dich: 6 s lang heilt es dich und deine Mitreisenden, seine Ranken halten Gegner fest.", hex(0xf1e9d6), hex(0x86b0cf), hex(0x7f9d58)},
		{"sonnenplatte", "Sonnenplatte", "aurelion", "Elysara, Sonnenrad", 34, 2, false, {"Sonnenhelm", "Strahlenbrust", "Lichtfäuste", "Federschienen"}, "Aurelion hat sie dir gegeben. Er will sie bei Gelegenheit poliert sehen.",
			"10 % mehr Schutz. Nach einer Abwehr heilst du ein wenig.", "Jede Abwehr im richtigen Augenblick lädt das Rad hinter deinen Schultern. Beim dritten Mal bricht ein Strahl hervor, der alle vor dir trifft und 2 s blendet.", hex(0xefe7d4), hex(0xd9ab4e), hex(0x7fb2d6)},
		{"scherbenkleid", "Scherbenkleid", "glas", "Glasgrat", 39, 1, false, {"Scherbenschnabel", "Bleiglasbrust", "Splitterhandschuhe", "Klirrschurz"}, "Bitte nicht setzen, bitte nicht fallen, bitte nicht niesen.",
			"8 % mehr Aussicht auf kritische Treffer.", "Kritische Treffer lassen eine Scherbe in der Luft stehen, höchstens drei. Ein schwerer Hieb bricht sie, jede macht 35 % Schaden.", hex(0xbfdfe6), hex(0xe7a9b4), hex(0x4a5058)},
		{"firnpelz", "Firnpelz", "frost", "Frostgipfel", 45, 1, true, {"Schneebrille", "Firnmantel", "Pelzfäuste", "Schneegamaschen"}, "Innen drin wohnt der Sommer. Er zahlt keine Miete.",
			"Kälte und Frost wirken nur halb so stark.", "Wirst du getroffen, legt sich Reif um dich: 5 s lang 25 % weniger Schaden, und wer dich schlägt, wird langsam. Danach 15 s Pause.", hex(0xe9edef), hex(0x5f93b5), hex(0xd9c7a0)},
		{"schlackenpanzer", "Schlackenpanzer", "asche", "Aschelande", 53, 2, false, {"Ofenhelm", "Essenbrust", "Zangenfäuste", "Schmiedeschurz"}, "Tee kocht er nebenbei.",
			"Glut verbrennt dich nicht. 12 % mehr Glutschaden.", "Jeder Treffer heizt die Esse. Nach zehn Treffern glüht sie 8 s lang: Deine Hiebe brennen nach und nichts bricht deine Haltung.", hex(0x35322f), hex(0xe8893a), hex(0x8a6f58)},
		{"stundenrobe", "Stundenrobe", "uhr", "Wüste der Uhren", 60, 0, true, {"Zeigerturban", "Zifferrobe", "Sandärmel", "Pendelrock"}, "Geht vier Minuten nach. Behauptet, alle anderen gingen vor.",
			"Fertigkeiten sind 12 % schneller wieder bereit.", "Fällst du unter ein Licht, dreht sich das Zifferblatt zurück: Du stehst, wo du vor 3 s standest, mit dem Leben von damals. Einmal in 90 s.", hex(0xd9b66b), hex(0x2f4f8a), hex(0xf0e8d4)},
		{"sturmgefieder", "Sturmgefieder", "kaelis", "Sturmreich", 64, 1, true, {"Böenhaube", "Schwingenharnisch", "Krallenstulpen", "Sturmschurz"}, "Beim ersten Anziehen den Hut festhalten. Vor allem den der anderen.",
			"Angriffe aus der Luft treffen 15 % härter.", "Windsprung durch einen Gegner lädt dich mit Blitz: Dein nächster Hieb springt auf bis zu vier weitere über.", hex(0x3f5f86), hex(0xeef1f2), hex(0xb8733f)},
		{"kristallpanzer", "Kristallpanzer", "kristall", "Kristallabgrund", 69, 2, false, {"Prismenhelm", "Säulenbrust", "Kantenfäuste", "Drusenbeine"}, "Wächst nach. Vor allem dort, wo man sitzt.",
			"10 % mehr Schaden mit allen Elementen.", "Jedes Element, das du austeilst, färbt eine Säule auf deinem Rücken. Drei verschiedene Farben brechen das Licht: ein Strahl in jeder Farbe.", hex(0xcfe3ea), hex(0x1d2027), hex(0x9fb4d8)},
		{"koenigswehr", "Königswehr", "koenig", "Vergessene Stadt, Thronplatz", 74, 2, false, {"Krone ohne Haupt", "Königsbrust", "Siegelhände", "Schienen, die nie knieten"}, "Die Krone sitzt nicht. Sie wartet.",
			"15 % mehr Leben.", "Je weniger Leben, desto härter deine Hiebe, bis 40 %. Einmal je Kampf weigert sich die Krone zu fallen: Ein tödlicher Treffer lässt dir ein halbes Licht.", hex(0xb08d4a), hex(0xe5ddc8), hex(0x26344f)},
		{"spiegelkleid", "Spiegelkleid", "doppel", "Spiegelreich", 80, 1, false, {"Silbermaske", "Halbharnisch", "Ungleiche Hände", "Achsenrock"}, "Steht dir. Und dem, der dir gegenübersteht.",
			"Abwehr wirft 30 % des Schadens zurück.", "Eine Sekunde nach jeder Fertigkeit macht dein Spiegelbild sie nach, mit 45 % der Stärke.", hex(0xc3ccd4), hex(0xe6dcdf), hex(0x20242c)},
		{"finsternis", "Kleid der Finsternis", "eclipse", "Die Leere", 92, 0, false, {"Schwarze Scheibe", "Kranz der Finsternis", "Schattenärmel", "Schleppe"}, "Man sieht nichts von dir. Das ist der Gedanke dahinter.",
			"12 % mehr Schaden, solange du unverletzt bist.", "Alle 20 s tritt für 5 s eine Finsternis ein: Nichts trifft dich aus der Ferne, und jeder Hieb zieht einen Lichtkranz nach sich, der noch einmal trifft.", hex(0x0d0e14), hex(0xf4f1e8), hex(0x7d8598)},
		{"urgewebe", "Urgewebe", "riss", "Der Riss", 100, 0, true, {"Fadenschleier", "Kettbaum", "Wickelhände", "Schussrock"}, "Noch nicht fertig. Das war von Anfang an der Plan.",
			"Jeder Treffer näht einen Stich. Zehn Stiche heilen ein halbes Licht.", "Stirbst du, hält der rote Faden: Einmal je Kampf stehst du mit halbem Leben wieder auf, und alle Stiche, die du genäht hast, reissen beim Gegner auf.", hex(0xe3d8c0), hex(0x1b1a1c), hex(0xc8402c)},
	};
	return S;
}
const ArmorSetDef* armorSet(const std::string& id) { const std::string k = id.substr(0, id.find('.')); for (const ArmorSetDef& s : armorSets()) if (k == s.id) return &s; return nullptr; }
const char* armorPartId(ArmorPart p) { static const char* n[] = {"kopf", "brust", "haende", "beine"}; return size_t(p) < 4 ? n[size_t(p)] : ""; }
std::string armorWear(const ArmorSetDef& s, ArmorPart p) { return std::string(s.id) + "." + armorPartId(p); }
Col armorTierCol(int r) { static const uint32_t c[] = {0x9a9c9e, 0x6fae62, 0x4f8fd0, 0x9a6bd0, 0xe6b34a, 0xe9e2f2}; return hex(c[r < 0 ? 0 : r > 5 ? 5 : r]); }
Col armorElementCol(int e) { static const uint32_t c[] = {0xffd98a, 0xffe2a0, 0xff9440, 0x9fdcf5, 0x7fb0ff, 0x9fd36a, 0x4fc8c0}; return hex(c[e < 0 || e > 6 ? 0 : e]); }
void armorFx(int rarity, int element, float charge, uint32_t seed, BodyFx& fx) { fx.arg[0] = float(element); fx.arg[1] = sat(charge); fx.arg[2] = float(rarity); fx.arg[3] = hash2(int(seed & 0xffff), 7, 3); }
} // namespace aether
