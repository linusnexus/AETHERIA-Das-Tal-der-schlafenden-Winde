// Die Bitten der Dorfleute: Texte, Ablauf, Wegweiser. Gestalt der Dinge in ErrandGeo.cpp.
#include "Aether/Berg.h"
#include "Aether/Outland.h"
#include "Aether/Errand.h"
#include "Aether/Folk.h"
#include "Aether/Game.h"
#include "Aether/Layout.h"
#include "Aether/Hamlet.h"
#include "Aether/Market.h"
#include "Errands/Bitten.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace aether {
const std::vector<Errand>& errands() {
	using S = Relic; static const std::vector<Errand> d = [] { std::vector<Errand> a = {
	// ---- Valdoria
	{"schwimmer", "Ragna", "Drei Schwimmer auf Reisen", "", {"Gut, dass du da bist. Der letzte Sturm hat mir drei Schwimmer vom Netz gerissen. Rot-weiss ist keiner davon, schön wäre es.", "Sie liegen irgendwo am Ufer. Der See gibt alles zurück, er sagt nur nicht wo."},
		{{Ask::Find, "Such am Ufer des Bergsees nach drei Schwimmern aus Kork.", "Schwimmer aufheben", S::Float, S::None, {{156.1f, 34.4f}, {152.1f, 13.9f}, {144.6f, 26.9f}}}}, "Bring Ragna die drei Schwimmer nach Valdoria.",
		{"Alle drei! Der eine hat sogar noch meinen Knoten. Schau, jetzt hängt das Netz wieder, wie es soll.", "Nimm Flachs dafür. Netze haben wir, Geduld auch. Flachs nie."}, S::NetRack, {150.6f, -.6f}, 0, "Ragnas Netz hängt wieder am Dorfrand zum Trocknen.", "flachs:4"},
	{"stein", "Corvin", "Drei Steine mit Namen", "", {"Unter dem Moos liegen drei behauene Steine, ich habe die Kanten gesehen. Mein Grossvater hat sie gesetzt, bevor es Valdoria gab.", "Mein Knie mag den Hang nicht mehr. Deine schon."},
		{{Ask::Find, "Such rund um Valdoria nach drei behauenen Steinen.", "Moos vom Stein wischen", S::Hewn, S::None, {{184.1f, -5.1f}, {178.1f, -31.1f}, {145.6f, -19.6f}}}}, "Erzähl Corvin, was auf den Steinen steht.",
		{"«Wer hier ruht, baut weiter.» Das also stand darauf. Das ist länger als alles, was er je gesagt hat.", "Ich habe sie zusammengefügt. Geh hin, leg die Hand auf. Unten rechts ist noch Platz für deinen Namen."}, S::Stele, {165.6f, -18.6f}, 0, "Die drei Steine stehen zusammen vor dem Werkhaus, mit deinem Namen darauf.", "ziegel:3"},
	{"garn", "Elin", "Garn für hundert Knoten", "rad.lief", {"Du kommst doch von Yuna. Drei Rollen Leinengarn, mehr brauche ich nicht. Es wird kein Netz. Es wird etwas Besseres."},
		{{Ask::Give, "Elin braucht drei Rollen Leinengarn. Gesponnen wird es im Getriebe der Weberei.", "garn:3", S::None, S::None, {}, {"Fühl einmal, wie glatt. Setz dich, das dauert genau hundert Knoten.", "So. Leg dich hinein. Los! Man muss Dinge benutzen, sonst werden sie traurig."}}}, "",
		{}, S::Hammock, {152.6f, -13.6f}, 0, "Zwischen zwei Pfosten hängt eine geknüpfte Matte mit Blick auf den See.", "seil:1"},
	{"boot", "Mattis", "Boot Nummer drei", "segel.erstes", {"Es fehlen nur noch der Boden, die Bank und das Segel. Also fast nichts!", "Vier Lärchenbretter und eine Bahn Segeltuch, dann schwimmt es. Diesmal bestimmt."},
		{{Ask::Give, "Mattis braucht vier Lärchenbretter und eine Bahn Segeltuch.", "bretter:4,segeltuch:1", S::None, S::None, {}, {"Klopf einmal. Hörst du? Kein bisschen hohl. Moment, das ist schlecht. Nein! Bei Böden ist das gut!", "Es schwimmt! Es schwimmt wirklich! Ich nenne es «Drei». Einfallslos, aber ehrlich."}}}, "",
		{}, S::Boat, {176.5f, 26.5f}, .9f, "Mattis' drittes Boot liegt auf dem Bergsee. Es schwimmt.", "bretter:1"},
	{"gruss", "Oda", "Ein Gruss nach unten", "umbrael.betreten", {"Du warst dort, wo es dunkel ist. Meine Schwester ist mit den Kristallsuchern hinabgestiegen, vor sechzig Wintern.", "Frag die, die dort die Laternen hütet, ob sie den Namen Alva kennt. Sag, Oda habe das Fenster nie zugemacht."},
		{{Ask::Talk, "Frag Vesna in Nocthollow nach Alva.", "Vesna", S::None, S::None, {}, {"Alva? Das war meine Grossmutter. Sie hat jeden Abend eine Laterne ans Fenster gestellt und nie gesagt, für wen.", "Jetzt weiss ich es. Nimm die hier. Sie brennt seit sechzig Jahren. Gib sie der Frau mit dem offenen Fenster."}}}, "Bring Oda die Laterne aus Nocthollow.",
		{"Sie hat also auch gewartet. Wir zwei Sturen.", "Stell sie dort hin, wo man sie vom See aus sieht. Heute Nacht mache ich das Fenster zu. Es zieht."}, S::VioletLamp, {168.1f, 7.4f}, 0, "Alvas Laterne aus Nocthollow leuchtet in Valdoria.", "vorrat:1"},
	// ---- Dreistegen
	{"farben", "Hanne", "Drei Farben aus der Aue", "", {"Ich habe acht Laken und eine einzige Farbe. Grau. Das ist gar keine.", "Bring mir Färberwaid, Goldrute und Salbei. Sie wachsen dort, wo der Boden nass und niemand ist."},
		{{Ask::Find, "Sammle drei Färberpflanzen rund um Dreistegen.", "Färberpflanze pflücken", S::Plant, S::None, {{-118.9f, -5.1f}, {-81.4f, 15.4f}, {-109.9f, 27.9f}}}}, "Bring Hanne die Pflanzen.",
		{"Riech einmal am Waid. Nein, tu es nicht. Zu spät? Verzeih.", "Blau, Gelb, Grün! Schau, wie es im Wind steht. Dreistegen hat wieder Farbe."}, S::Washing, {-110.4f, 4.9f}, 0, "Hannes gefärbte Tücher wehen in Dreistegen.", "garn:2"},
	{"mahlstein", "Veit", "Der Stein im Bach", "", {"Der Fluss hat mein Rad geholt, aber einen Mühlstein trägt auch ein Fluss nicht weit. Er wird zerbrochen sein.", "Zwei Hälften müssten es sein. Finde sie, dann mahle ich wieder. Von Hand, aber mit Würde."},
		{{Ask::Find, "Such die beiden Hälften des Mühlsteins nahe am Bach.", "Hälfte des Mühlsteins bergen", S::Millstone, S::None, {{-101.9f, -7.6f}, {-122.9f, 8.9f}}}, {Ask::Give, "Veit braucht drei Lärchenbretter für das Gestell der Mühle.", "bretter:3", S::None, S::None, {}, {"Die Hälften passen. Siehst du den Riss? Da kommt Zinn hinein, dann hält er noch hundert Jahre.", "Hör, wie er singt! Das erste Mehl ist für dich. Selma, wenn sie bei euch wohnt, weiss, was man damit macht."}}}, "",
		{}, S::Mill, {-108.4f, 16.9f}, 0, "Veit mahlt wieder, auf einer Handmühle aus dem alten Stein.", "vorrat:1"},
	{"samen", "Rosa", "Der Samen, der summt", "himmel.betreten", {"In meinem Thymian liegt ein Samen, der leuchtet und summt. Ich kenne jedes Kraut in diesem Tal. Das hier ist keines.", "Du warst doch oben. Frag dort jemanden mit Erde unter den Fingernägeln."},
		{{Ask::Talk, "Frag Caelia in Seraphina nach dem summenden Samen.", "Caelia", S::None, S::None, {}, {"Ein Sternsamen! Und er summt noch? Dann hat er es gut bei ihr.", "Sag ihr: nicht giessen, sondern vorsingen. Und nachts den Topf nicht zudecken, sonst wird er beleidigt."}}}, "Erzähl Rosa, was der Samen braucht.",
		{"Vorsingen. Ich. Na gut. Dreh dich um.", "Sieh dir das an! Es war «Der Bach geht heim», zweite Strophe. Bei der ersten hat er sich nur geschüttelt."}, S::StarBed, {-96.9f, 20.9f}, 0, "Hinter Dreistegen blühen Sternblumen, die ersten im Tal.", "gemuese:2"},
	{"franz", "Kilian", "Franz, Agathe und der Dritte", "", {"Ich will den Weg am Bach zeichnen, damit auch andere trocken heimkommen. Dafür muss man die Steine kennen.", "Drei fehlen mir. Franz, Agathe und einer, der noch keinen Namen hat. Setz jedem ein Männchen auf den Kopf."},
		{{Ask::Find, "Setz drei Steinen am Bach ein Steinmännchen auf.", "Steinmännchen setzen", S::Boulder, S::Cairn, {{-128.9f, 19.9f}, {-126.9f, -1.1f}, {-120.9f, 27.4f}}}}, "Sag Kilian, dass die Steine bezeichnet sind.",
		{"Und wie heisst der Dritte? … So wie du? Das ist gut. Auf den kann man sich verlassen.", "Jetzt findet jeder heim. Sogar ich, und ich wohne hier."}, S::None, {}, 0, "Drei Steinmännchen mit Laternen weisen den Weg am Bach.", "ton:3"},
	{"kaese", "Berta", "Ein Laib auf Reisen", "glocke.1", {"Dieser Laib ist reif, und er gehört unter Leute. Früher ging jedes Jahr einer durch alle Dörfer.", "Lass Mira in Lärchenfall kosten, dann Ragna in Valdoria. Und iss ihn nicht unterwegs. Ich habe ihn gewogen."},
		{{Ask::Talk, "Lass Mira in Lärchenfall vom Käse kosten.", "Mira", S::None, S::None, {}, {"Bertas Käse! Den habe ich zuletzt als Kind gegessen, unter dieser Lärche.", "Sag ihr, die Tafel in Lärchenfall hat einen Platz für sie. Und nimm Brot für den Weg mit."}}, {Ask::Talk, "Bring Ragna in Valdoria ihr Stück.", "Ragna", S::None, S::None, {}, {"Der wandernde Laib! Ich dachte, der Brauch sei mit den Drachen eingeschlafen.", "Gib Berta diesen Saibling. Nein, lieber ausrichten: Er kommt nach. Er schwimmt noch."}}}, "Erzähl Berta, wie es geschmeckt hat.",
		{"Unter der Lärche, sagt sie? Da habe ich ihr damals auch die Zöpfe zusammengebunden.", "Ich mache einen Stand auf. Wer durchs Tal geht, soll nicht hungrig ankommen."}, S::Cheese, {-86.4f, 4.4f}, 0, "Bertas Käsestand steht am Weg nach Dreistegen.", "vorrat:2"},
	// ---- Seraphina
	{"beete", "Caelia", "Drei durstige Beete", "", {"Drei Beete am Rand habe ich aufgeben müssen. Meine Kanne fasst nur eine Wolke, und die Arme sind auch nicht mehr neu.", "Nimm die hier. Halt sie über das Beet und denk an Regen. Du kennst doch Regen?"},
		{{Ask::Find, "Giess die drei trockenen Beete rund um Seraphina.", "Beet mit Wolkenwasser giessen", S::DryBed, S::Bloom, {{339.6f, 85.4f}, {309.6f, 89.4f}, {325.1f, 61.4f}}}}, "Sag Caelia, dass die Beete trinken.",
		{"Ich habe es gerochen, bevor du da warst. Das letzte Mal roch es so, als meine Mutter noch hier goss.", "Du denkst guten Regen. Das kann nicht jeder."}, S::None, {}, 0, "Die drei Beete am Rand von Seraphina blühen.", "flachs:4"},
	{"sterne", "Lucan", "Vier Sterne zu wenig", "", {"Vier fehlen. Ich habe dreimal gezählt, einmal sogar richtig. Gestern standen sie noch über dem Tempel.", "Sterne gehen nicht verloren. Sie fallen. Schau im Gras nach, bitte vorsichtig, sie sind kitzlig."},
		{{Ask::Find, "Such im Gras von Elysara nach vier gefallenen Sternen.", "Stern aufheben", S::Star, S::None, {{351.1f, 68.4f}, {319.1f, 95.4f}, {301.1f, 71.4f}, {336.1f, 103.4f}}}}, "Bring Lucan die vier Sterne.",
		{"Eins, zwei, drei … vier! Sie waren mir also doch nicht böse.", "Zurückwerfen kann ich sie nicht. Aber hier dürfen sie kreisen, und ich habe endlich etwas, das stillhält, während ich zähle."}, S::Orrery, {334.1f, 83.4f}, 0, "In Lucans Himmelsmodell kreisen vier echte Sterne.", "lichtsplitter:2"},
	{"sand", "Isaura", "Sand aus der Morgenröte", "", {"Für Fensterglas reicht jeder Himmelssand. Für etwas, das man nicht vergisst, brauche ich rosafarbenen.", "Er sammelt sich in Mulden, wo die Sonne zuerst hinkommt. Drei Handvoll, bitte ohne Käfer."},
		{{Ask::Find, "Sammle drei Handvoll rosafarbenen Himmelssand.", "Himmelssand sammeln", S::Sand, S::None, {{345.1f, 87.4f}, {333.6f, 58.9f}, {301.6f, 86.4f}}}}, "Bring Isaura den Sand.",
		{"Ein Käfer. Schon gut, er wollte mit. Er bekommt ein Fenster.", "Stell dich darunter, wenn die Sonne tief steht. Dann trägst du alle Farben gleichzeitig, und keine davon macht Flecken."}, S::Mobile, {311.6f, 70.4f}, 0, "Isauras Glasspiel malt Farben ins Gras.", "lichtsplitter:1"},
	{"wind", "Theon", "Dem Wind eine Stimme", "", {"Vor dem Tempel hingen drei Glöckchen. Der Wind hat sie ausgeliehen und vergessen, wohin er sie gelegt hat.", "Er meint es nicht böse. Er ist nur alt."},
		{{Ask::Find, "Such drei Windglöckchen in den Gärten.", "Windglöckchen aufheben", S::Chime, S::None, {{317.6f, 103.9f}, {345.6f, 78.9f}, {304.6f, 64.4f}}}}, "Bring Theon die Glöckchen.",
		{"Hör. Jetzt kann er wieder sagen, dass er da ist, ohne an die Türen zu stossen.", "Wer hier vorbeigeht, geht seither langsamer. Mehr wollte ich nicht."}, S::Bells, {324.1f, 90.9f}, 0, "Drei Windglöckchen klingen wieder in Seraphina.", "lichtsplitter:1"},
	{"saite", "Miriel", "Die dreizehnte Saite", "", {"Zwölf Saiten habe ich. Die dreizehnte soll der Wind spielen, aber jede, die ich spanne, reisst.", "Bei euch im Tal webt jemand Tücher, die Drachen tragen. So ein Faden müsste halten."},
		{{Ask::Talk, "Bitte Yuna in Lärchenfall um einen Faden, der den Wind aushält.", "Yuna", S::None, S::None, {}, {"Eine Harfe im Himmel? Mit einem Faden von mir? Warte. Nicht den. Den hier.", "Er ist aus dem Rest von deinem Drachen. Der weiss schon, wie Wind sich anfühlt."}}}, "Bring Miriel Yunas Faden.",
		{"Rot! Eine rote Saite. Hier oben gibt es sonst nichts Rotes.", "Sie hält. Hörst du, was er spielt? Das ist euer Lied. Er hat es die ganze Zeit gekannt."}, S::Harp, {315.1f, 90.9f}, 0, "Eine Windharfe spielt am Rand der Gärten, mit einer roten Saite aus dem Tal.", "garn:3"},
	// ---- Nocthollow
	{"laternen", "Vesna", "Vier dunkle Laternen", "", {"Vier Laternen draussen sind ausgegangen, und ich komme nicht gegen die Schatten an. Du trägst Licht mit dir. Das sehe ich.", "Leg die Hand auf den Kristall, bis er sich erinnert. Mehr braucht es nicht."},
		{{Ask::Find, "Weck die vier erloschenen Laternen rund um Nocthollow.", "Laterne wecken", S::DeadLamp, S::Lamp, {{139.1f, 51.4f}, {180.6f, 44.9f}, {160.1f, 26.4f}, {160.6f, 65.4f}}}}, "Sag Vesna, dass die Laternen brennen.",
		{"Ich habe sie vom Fenster aus angehen sehen. Eine, zwei, drei … Bei der vierten habe ich mich hingesetzt.", "Violett heisst: Hier wohnt jemand. Jetzt reicht das bis zum Rand der Halle."}, S::None, {}, 0, "Vier Laternen leuchten wieder am Rand von Nocthollow.", "schattenseide:1"},
	{"sporen", "Rurik", "Sporen auf Wanderschaft", "", {"Meine Pilze stehen zu eng. Wie Verwandte: Man liebt sie, aber nicht alle auf einmal.", "Setz drei davon draussen aus. Loch, Spore, ein freundliches Wort. Das Wort nicht vergessen."},
		{{Ask::Find, "Setz drei Sporen in die weiche Erde um Nocthollow.", "Spore setzen", S::Spores, S::Mushrooms, {{144.6f, 55.4f}, {168.6f, 24.9f}, {173.6f, 49.4f}}}}, "Erzähl Rurik, wo die Pilze stehen.",
		{"Was hast du zu ihnen gesagt? … Das ist schön. Das sage ich meinen auch einmal.", "In einem Jahr kann man darauf sitzen. In zehn kann man darin wohnen."}, S::None, {}, 0, "Drei Pilzgruppen leuchten auf Ruriks neuen Plätzen.", "gemuese:3"},
	{"komma", "Ilka", "Komma macht keinen Punkt", "", {"Komma ist weg. Sonst flattert sie den ganzen Tag um meinen Kopf. Hör einmal, wie still es da oben ist.", "Sie erschrickt leicht und fliegt nie weit. Geh langsam und sag ihren Namen."},
		{{Ask::Find, "Such Komma in der Nähe von Nocthollow.", "«Komma?» rufen", S::Komma, S::None, {{138.6f, 43.9f}}}, {Ask::Find, "Komma ist weitergeflattert, nach Süden zu den Kristallen.", "«Komma?» rufen", S::Komma, S::None, {{153.1f, 22.9f}}}, {Ask::Find, "Sie fliegt im Kreis. Jetzt sitzt sie im Osten, hinter den Häusern.", "Die Hand hinhalten", S::Komma, S::None, {{170.6f, 56.4f}}}}, "Bring Komma zu Ilka zurück.",
		{"Da bist du ja, du halber Satz! … Oh. Du hast jemanden mitgebracht.", "Drei Junge. Darum ist sie herumgeflogen: Sie hat eine Wohnung gesucht. Dann bauen wir eben eine."}, S::Perch, {166.6f, 54.9f}, 0, "Komma und ihre drei Jungen wohnen in einem eigenen Schlag.", "schattenseide:1"},
	{"seiten", "Kasimir", "Vier Seiten ohne Buch", "", {"Die Chronik hat eine Lücke. Seite siebzehn bis zwanzig, herausgerissen, als Nyxar den ersten Schatten warf.", "Papier fault hier nicht. Es muss noch da draussen liegen. Lies es nicht. Oder doch. Aber sag mir dann, wie es ausgeht."},
		{{Ask::Find, "Such die vier Seiten der Chronik in den Höhlen um Nocthollow.", "Seite der Chronik aufheben", S::Page, S::None, {{125.1f, 44.9f}, {142.1f, 71.9f}, {175.6f, 29.4f}, {186.1f, 34.4f}}}}, "Bring Kasimir die vier Seiten.",
		{"Lass sehen … «Einer musste unten bleiben, damit oben Tag sein konnte. Er meldete sich freiwillig. Sein Name war Nyxar.»", "Freiwillig. Und wir haben ihn gefürchtet. Das Buch bleibt ab heute offen liegen. Jeder soll es lesen."}, S::Lectern, {147.1f, 53.4f}, 0, "Die vollständige Chronik liegt offen auf dem Dorfplatz.", "nachteisen:1"},
	{"zwilling", "Morwen", "Ein Stein für den Himmel", "himmel.betreten", {"Es gibt jemanden da oben, der Glas schleift, höre ich. Ich habe hier einen Kristall mit zwei Herzen.", "Eines ist für mich, eines für diese Isaura. Sag ihr, sie soll ihn ins Morgenlicht halten. Ich halte meinen ins Dunkel. Dann sehen wir weiter."},
		{{Ask::Talk, "Bring Isaura in Seraphina den halben Kristall.", "Isaura", S::None, S::None, {}, {"Von unten? Da unten schleift jemand? Und so sauber! Ich bin ein wenig beleidigt.", "Schau! Er leuchtet, obwohl die Sonne auf der anderen Seite steht. Das ist nicht mein Licht. Das ist ihres."}}}, "Erzähl Morwen, was der Kristall getan hat.",
		{"Meiner auch. Mitten in der Nacht, warm und golden. Ich dachte, ich träume.", "Das ist also Morgen. Ich habe ihn zum ersten Mal gesehen. Ich lasse ihn für alle stehen."}, S::Twin, {154.6f, 58.4f}, 0, "In Nocthollow leuchtet ein Kristall mit dem Morgenlicht von Elysara.", "lichtsplitter:2"}};
	for (auto dorf : {bittenSiebenwimpel, bittenWinterruh, bittenAschbrunn, bittenStundenbrunn, bittenHeimholz, bittenEbbe, bittenWindhalm, bittenRosenried, bittenElfendorf, bittenOrkdorf, bittenZwergenstadt}) for (Errand& e : dorf()) a.push_back(std::move(e)); return a; }(); // neue Doerfer nur hinten anhaengen: bitte.folgen zaehlt mit
	return d;
}
int errandOf(const std::string& who) { const auto& E = errands(); for (size_t i = 0; i < E.size(); ++i) if (who == E[i].who) return int(i); return -1; }
static std::string key(int i) { return std::string("bitte.") + errands()[size_t(i)].id; }
int errandState(const Facts& f, int i) { const int s = int(f.get(key(i))), n = int(errands()[size_t(i)].steps.size()); return s >= kErrandDone ? kErrandDone : std::clamp(s, 0, n + 1); }
bool errandOpen(const Facts& f, int i) { const Errand& e = errands()[size_t(i)]; return errandState(f, i) == 0 && (!*e.needs || f.has(e.needs)); }
static int spots(const Facts& f, int i) { return int(f.get(key(i) + ".m")); }
std::string errandTodo(const Facts& f, int i) {
	const Errand& e = errands()[size_t(i)]; const int s = errandState(f, i); if (s == 0) return ""; if (s == kErrandDone) return e.left; if (s > int(e.steps.size())) return e.home; const ErrandStep& q = e.steps[size_t(s - 1)]; std::string t = q.todo;
	if (q.kind == Ask::Find && q.at.size() > 1) { int n = 0; for (size_t k = 0; k < q.at.size(); ++k) n += spots(f, i) >> k & 1; if (!(q.how & kAskAny)) t += " (" + std::to_string(n) + " von " + std::to_string(q.at.size()) + ")"; } if (q.kind == Ask::Hunt) t += " (" + std::to_string(int(f.get(key(i) + ".rat.n"))) + " von " + std::to_string(q.n) + ")"; return t;
}
int errandsDone(const Facts& f, int village) { int n = 0; const auto& E = errands(); for (size_t i = 0; i < E.size(); ++i) n += errandState(f, int(i)) == kErrandDone && (village < 0 || folkDefs()[size_t(folkIndex(E[i].who))].village == village); return n; }
int errandsDone(const Facts& f) { return errandsDone(f, -1); }
bool errandGift(const Errand& e) { return e.gift != Relic::None || e.bleibt; }
static int village(int i) { return folkDefs()[size_t(folkIndex(errands()[size_t(i)].who))].village; }
static int payMats(const Errand& e) { return 2 + e.level / 16; }
std::string errandPay(const Facts&, int i) { const Errand& e = errands()[size_t(i)]; return e.level ? std::to_string(payMats(e)) + " × " + matName(matFor(e.level)) : std::string(); }
static Realm realmOf(int i) { return villages()[size_t(folkDefs()[size_t(folkIndex(errands()[size_t(i)].who))].village)].realm; }
static bool imBerg(V2 a) { return bergKasten(a.x, a.y) && a.x > kLochX0 + .5f; } // Stelle in der Stadt der Zwerge: ihr Boden ist der der Halle, darueber liegt Fels, auf dem weiterhin alles waechst
V3 errandSpot(const World& w, int i, V2 at) { if (imBerg(at)) return {at.x, at.y, landSite("dorf.zwerge")->z + .6f}; /* Torgang, Halle und Bruecken liegen auf einer Hoehe, kF in Hamlets/Zwerg.h */ const Realm r = realmOf(i); float z = folkGround(w, r, at.x, at.y); if (r == Realm::Valley && len(at - V2{layout::kLake.x, layout::kLake.y}) < layout::kLakeR) z = std::max(z, layout::kLake.z); /* das Boot schwimmt */ return {at.x, at.y, z}; }
bool errandSite(Realm r, float x, float y, float m) {
	struct P { Realm r; V2 at; float s; }; static const std::vector<P> all = [] { std::vector<P> v; /* Mattis' Boot auf dem Bock (176, 8) steht absichtlich nicht hier: eine Stelle mehr, und der Wald des alten Tals wuerfelt sich neu (outland_old_plants) */ for (size_t i = 0; i < errands().size(); ++i) { const Errand& e = errands()[i]; if (errandGift(e) && e.gift != Relic::Boat) v.push_back({realmOf(int(i)), e.at, 2.2f}); for (const ErrandStep& s : e.steps) if (s.kind == Ask::Find) for (V2 a : s.at) v.push_back({realmOf(int(i)), a, 1.6f}); } std::erase_if(v, [](const P& q) { return imBerg(q.at); }); return v; }();
	for (const P& p : all) if (p.r == r && len(V2{x, y} - p.at) < p.s + m) return true; return false;
}

// ------------------------------------------------------------------ Ablauf
void Game::errandNext(int pl, int i, V3 at) { // Schritt geschafft: weiter, zurueck oder fertig
	const Errand& e = errands()[size_t(i)]; const int s = errandState(f, i) + 1, n = int(e.steps.size()); f.set(key(i) + ".m", 0); if (s <= n || (s == n + 1 && *e.home)) { f.set(key(i), float(s)); f.set(key(i) + ".rat.n", 0); f.set("bitte.folgen", float(i + 1)); if (s <= n && e.steps[size_t(s - 1)].kind == Ask::Wait && f.has(e.steps[size_t(s - 1)].key)) return errandNext(pl, i, at); emit(EvKind::Step, pl, at, e.title, errandTodo(f, i)); refresh(); return; }
	f.set(key(i), float(kErrandDone)); if (int(f.get("bitte.folgen")) == i + 1) { f.set("bitte.folgen", 0); for (size_t k = 0; k < errands().size(); ++k) if (const int q = errandState(f, int(k)); q > 0 && q < kErrandDone) { f.set("bitte.folgen", float(k + 1)); break; } }
	std::string gain; for (const char* c = e.reward; *c;) { const char* col = std::strchr(c, ':'); const std::string id(c, col); const int k = std::atoi(col + 1); f.add(id, float(k)); gain += (gain.empty() ? "" : ", ") + std::to_string(k) + " " + itemName(id); c = std::strchr(col, ','); if (!c) break; ++c; }
	if (e.level) { gain = errandPay(f, i); for (size_t p = 0; p < players.size(); ++p) if (players[p].used && mod.rpg.stats(*this, int(p))) { mod.tasche.grant(*this, int(p)).mats[matFor(e.level)] += payMats(e); const int L = mod.rpg.level(*this, int(p)); mod.rpg.gain(*this, int(p), levelXp(std::min(L, e.level)) * .35f, 30 * growth(float(std::min(L + 2, e.level))), at); } } // im Gebiet bekommt jeder, der dabei ist
	else if (const Stats* q = mod.rpg.stats(*this, pl)) mod.rpg.gain(*this, pl, levelXp(q->level) * .35f, 30 * growth(float(q->level)), at);
	emit(EvKind::Step, -1, at, e.title, std::string(e.left) + " Dazu bekommst du: " + gain + "."); emit(EvKind::Sound, -1, at, "fertig"); emit(EvKind::Effect, -1, errandGift(e) ? errandSpot(world, i, e.at) : at, "bitte.dank");
	const int v = village(i); const bool neu = hamletOf(size_t(v)) >= 0; const std::string fr = std::string("freund.") + villages()[size_t(v)].id; if (!f.has(fr) && errandsDone(f, v) == (neu ? 3 : 5)) { f.set(fr, 1); int all = 0; for (size_t k = 0; k < villages().size(); ++k) all += hamletOf(k) < 0 && f.has(std::string("freund.") + villages()[k].id);
		if (neu) { mod.tasche.spoils(*this, {Source::Work, "", e.level, 3, at, -1}); mod.tasche.gift(*this, namedAt(fr), e.level, at); } emit(EvKind::Step, -1, at, std::string("Freund von ") + villages()[size_t(v)].name, neu ? "Hier kennt jetzt jeder deinen Namen. Das Dorf hat dir ein Stück aus der eigenen Truhe hingelegt." : all == 2 ? "Zwei Dörfer kennen deinen Namen. Es macht dich stärker: Du trägst ab jetzt ein Licht mehr." : all == 4 ? "Alle vier Dörfer kennen deinen Namen. In drei Welten steht irgendwo ein Teller für dich bereit." : "Hier kennt jetzt jeder deinen Namen."); }
	refresh();
}
bool Game::errandTalk(int pl, const std::string& name, V3 at) { // wahr: das Gespraech ging um eine Bitte
	auto say = [&](const std::vector<const char*>& l) { for (const char* t : l) emit(EvKind::Dialog, pl, at, name, t); }; const auto& E = errands();
	for (size_t k = 0; k < E.size(); ++k) { const int i = int(k), s = errandState(f, i), n = int(E[k].steps.size()); if (s < 1 || s > n + 1) continue; if (s == n + 1) { if (name != E[k].who) continue; say(E[k].thanks); errandNext(pl, i, at); return true; }
		const ErrandStep& q = E[k].steps[size_t(s - 1)]; if (q.kind == Ask::Talk && name == q.key) { say(q.say); errandNext(pl, i, at); return true; }
		if (q.kind == Ask::Give && name == E[k].who) { std::string why; if (payCost(f, q.key, true, &why)) { payCost(f, q.key, false, nullptr); say(q.say); errandNext(pl, i, at); return true; } } }
	const int i = errandOf(name); if (i < 0 || !f.has("gesagt.folk." + name)) return false; const std::string hint = key(i) + ".rat";
	if (errandOpen(f, i)) { say(E[size_t(i)].ask); f.set(key(i), 0); errandNext(pl, i, at); return true; }
	const int s = errandState(f, i); if (s < 1 || s == kErrandDone || int(f.get(hint)) == s) return false; f.set(hint, float(s)); emit(EvKind::Toast, pl, at, errandTodo(f, i)); return false; // einmal je Schritt erinnern, danach wieder plaudern
}
void Game::errandInteracts(int, const AddFn& add) const {
	const auto& E = errands(); for (size_t k = 0; k < E.size(); ++k) { const int i = int(k), s = errandState(f, i); if (s < 1 || s > int(E[k].steps.size())) continue; const ErrandStep& q = E[k].steps[size_t(s - 1)]; if (q.kind != Ask::Find) continue;
		for (size_t j = 0; j < q.at.size(); ++j) if (!(spots(f, i) >> j & 1)) add((key(i) + "." + std::to_string(j)).c_str(), j < q.names.size() ? q.names[j] : q.key, errandSpot(world, i, q.at[j]) + V3{0, 0, .7f}, 2.f, false, .5f, nullptr); }
}
bool Game::errandUse(int pl, const std::string& id, V3 at, bool& ok) {
	if (id.rfind("bitte.", 0) != 0) return false; ok = false; const auto& E = errands(); for (size_t k = 0; k < E.size(); ++k) { const int i = int(k); const std::string K = key(i) + "."; if (id.rfind(K, 0) != 0 || id.size() != K.size() + 1) continue; const int s = errandState(f, i), j = id.back() - '0'; if (s < 1 || s > int(E[k].steps.size())) return true; const ErrandStep& q = E[k].steps[size_t(s - 1)]; if (q.kind != Ask::Find || j < 0 || j >= int(q.at.size()) || (spots(f, i) >> j & 1)) return true;
		int before = 0; for (int b = 0; b < 8; ++b) before += spots(f, i) >> b & 1; if ((q.how & kAskNight && !night()) || (q.how & kAskDay && night())) { emit(EvKind::Toast, pl, at, q.wrong); return true; } if (q.how & kAskOrder && j != before) { if (before) f.set(key(i) + ".m", 0); emit(EvKind::Sound, -1, at, "klang.tief"); emit(EvKind::Toast, pl, at, q.wrong); refresh(); return true; }
		if (q.how & kAskAny) f.set(key(i) + ".w", float(j + 1)); const int m = q.how & kAskAny ? (1 << q.at.size()) - 1 : spots(f, i) | 1 << j; f.set(key(i) + ".m", float(m)); ok = true; emit(EvKind::Sound, -1, at, q.vor || q.nach || q.how ? q.klang : q.look == Relic::Chime || q.look == Relic::Star ? "klang.hoch" : q.look == Relic::DeadLamp ? "klang.mitte" : q.look == Relic::Komma ? "tuch" : "nehmen"); emit(EvKind::Effect, -1, errandSpot(world, i, q.at[size_t(j)]), "bitte.fund", {}, float(int(q.look)));
		if (m == (1 << q.at.size()) - 1) errandNext(pl, i, at); else { emit(EvKind::Toast, pl, at, errandTodo(f, i)); refresh(); } return true; }
	return true;
}
V3 Game::errandGoal(int pl) const { // Ziel der verfolgten Bitte, z < -900: keines
	const int i = int(f.get("bitte.folgen")) - 1; if (i < 0 || i >= int(errands().size())) return {0, 0, -999}; const Errand& e = errands()[size_t(i)]; const int s = errandState(f, i), n = int(e.steps.size()); if (s < 1 || s == kErrandDone) return {0, 0, -999}; const V3 me = players[size_t(pl)].m.p; const char* who = e.who;
	if (s <= n) { const ErrandStep& q = e.steps[size_t(s - 1)]; if (q.kind == Ask::Find && q.how & kAskOrder) { V2 c{}; for (V2 a : q.at) c = c + a * (1.f / float(q.at.size())); return errandSpot(world, i, c); } if (q.kind == Ask::Find) { V3 b{0, 0, -999}; float bd = 1e9f; for (size_t j = 0; j < q.at.size(); ++j) if (!(spots(f, i) >> j & 1)) { const V3 p = errandSpot(world, i, q.at[j]); if (const float d = dist(p, me); d < bd) { bd = d; b = p; } } return b; } if (q.kind == Ask::Talk) who = q.key; if (q.kind == Ask::Buy) { const int t = tradePost(q.key); return t < 0 ? V3{0, 0, -999} : tradePosts()[size_t(t)].p; } if ((q.kind == Ask::Hunt || q.kind == Ask::Wait) && !q.at.empty()) return errandSpot(world, i, q.at[0]); }
	const int k = npcIndex(who); return k < 0 ? V3{0, 0, -999} : npcs[size_t(k)].m.p;
}
void Game::errandHunt(const std::string& key_, V3 at) { // ein Nachtwesen ist vertrieben
	for (size_t k = 0; k < errands().size(); ++k) { const int i = int(k), s = errandState(f, i); if (s < 1 || s > int(errands()[k].steps.size())) continue; const ErrandStep& q = errands()[k].steps[size_t(s - 1)]; if (q.kind != Ask::Hunt || key_ != q.key) continue; f.add(key(i) + ".rat.n", 1); if (int(f.get(key(i) + ".rat.n")) >= q.n) errandNext(0, i, at); else emit(EvKind::Toast, -1, at, errandTodo(f, i)); }
}
void Game::errandBuy(int pl, const std::string& post, V3 at) { // an dieser Stelle wurde gehandelt
	for (size_t k = 0; k < errands().size(); ++k) { const int i = int(k), s = errandState(f, i); if (s < 1 || s > int(errands()[k].steps.size())) continue; const ErrandStep& q = errands()[k].steps[size_t(s - 1)]; if (q.kind != Ask::Buy || post != q.key) continue; const int t = tradePost(post); if (t >= 0) for (const char* w : q.say) emit(EvKind::Dialog, pl, at, tradePosts()[size_t(t)].keeper, w); errandNext(pl, i, at); }
}
void Game::errandTick() { // Schritte, die auf etwas warten
	for (size_t k = 0; k < errands().size(); ++k) { const int i = int(k), s = errandState(f, i); if (s < 1 || s > int(errands()[k].steps.size())) continue; const ErrandStep& q = errands()[k].steps[size_t(s - 1)]; if (q.kind == Ask::Wait && f.has(q.key)) errandNext(0, i, players.empty() ? V3{} : players[0].m.p); }
}
} // namespace aether
