#include "Aether/Saga.h"
#include "Aether/Tale.h"
#include "Aether/Folk.h"
#include "Aether/Fernland.h"
#include "Aether/Aurelion.h"
#include "Aether/Boss.h"
#include "Aether/Craft.h"
#include "Aether/Layout.h"
#include "Aether/Story.h"
#include "Aether/Weave.h"
#include "Aether/World.h"
#include <algorithm>
#include <cstring>

namespace aether {
using namespace layout;

const std::vector<ItemDef>& itemDefs() {
	static const std::vector<ItemDef> d = {
		{"drachen.kaputt", "Gebrochener Drachen", "Yunas roter Papierdrachen. Der Querstab fehlt, die Bespannung ist gerissen."},
		{"garn.rot", "Rolle rotes Garn", "Mit Krapp gefärbt, aus dem Lager."},
		{"stoff.rot", "Rote Bespannung", "Leicht, dicht gewebt, in deinem Muster."},
		{"stoffrest", "Stoffstreifen", "Ein Streifen der neuen Bespannung. Reissfest."},
		{"drachen", "Reparierter Drachen", "Er zieht schon in der Hand nach oben."},
		{"flachs", "Flachsbündel", "Vom Flachsboden oder vom Feld hinter dem Lager."},
		{"garn", "Leinengarn", "Gesponnen im Getriebe der Weberei."},
		{"segeltuch", "Segeltuch", "Dicht geschlagen, noch ungeölt."},
		{"segel", "Wetterfestes Segel", "Geölt und gesäumt. Trägt eine Frachtgondel."},
		{"bretter", "Lärchenbretter", "Aurels Zuschnitt, noch harzig."},
		{"seil", "Brückenseil", "Vierfach geschlagen. Hält Fracht und Freunde."},
		{"ton", "Lehm", "Aus der Grube am Bach, noch mit Halmen darin."},
		{"krug", "Tonkrug", "Gebrannt im Flaschenofen. Klingt hell, wenn er gut ist."},
		{"ziegel", "Ziegel", "Rot und dicht. Für Rohre, Rinnen und Dächer."},
		{"gemuese", "Korb Gemüse", "Kohl, Rüben und Bohnen vom Garten am Hang."},
		{"vorrat", "Topf Vorrat", "Eingelegt im Erdkeller. Drei davon machen ein Fest."},
		{"garten.linse", "Linse der Gärtner", "Klares Glas in Messing. Wer hindurchschaut, sieht den Morgen auf dem Kopf."},
		{"lichtsplitter", "Lichtsplitter", "Gestohlenes Laternenlicht, hart geworden. Noch warm."},
		{"schattenseide", "Schattenseide", "Vom Flügel eines Dunkelfalters. Schluckt jeden Schritt."},
		{"nachteisen", "Nachteisen", "Aus dem Herz eines Steinmahrs. Klingt wie eine Glocke unter Wasser."},
	};
	return d;
}
const char* itemName(const std::string& id) { for (const ItemDef& d : itemDefs()) if (id == d.id) return d.name; return "?"; }
const char* patternName(int i) { static const char* n[kPatterns] = {"Windwellen", "Schwalben", "Bergrauten", "Glocken"}; return n[size_t(std::clamp(i, 0, kPatterns - 1))]; }

bool loomTurns(const Facts& f) { return f.get("schuetz") > .25f; }
int storeUsed(const Facts& f) { return int(f.get("flachs") + f.get("garn") + f.get("segeltuch") * 2 + f.get("segel") * 3 + f.get("seil") * 2); }
int storeCap(const Facts& f) { return 24 + 12 * int(f.has("a.regal1")) + 18 * int(f.has("a.regal2")); }

static const char* no(const Facts&) { return nullptr; }
#define FX []([[maybe_unused]] const Facts& f) -> bool
#define WHY []([[maybe_unused]] const Facts& f) -> const char*
#define DO [](Facts & f, int arg)

const std::vector<QuestAct>& questActs() {
	static const std::vector<QuestAct> a = [] { std::vector<QuestAct> v = {
		{"drachen.loesen", FX { return !f.has("drachen.geloest"); }, no, DO { (void)arg; f.set("drachen.geloest", 1); f.set("drachen.kaputt", 1); }},
		{"kurbel", FX { return f.get("schuetz") < 1 || f.get("schuetz") > 0; }, no, DO { f.set("schuetz", arg ? 1.f : 0.f); if (arg) f.set("schuetz.gedreht", 1); }},
		{"garn.nehmen", FX { return !f.has("garn.rot") && !f.has("bespannung.gewebt"); }, no, DO { (void)arg; f.set("garn.rot", 1); }},
		{"bespannung.weben", FX { return f.has("garn.rot") && !f.has("bespannung.gewebt") && loomTurns(f); },
			WHY { return f.has("bespannung.gewebt") ? nullptr : !f.has("garn.rot") ? "Es fehlt eine Rolle rotes Garn aus dem Lager." : "Der Webstuhl steht still. Das Wasserrad bekommt kein Wasser."; },
			DO { f.set("garn.rot", 0); f.set("bespannung.gewebt", 1); f.set("stoff.rot", 1); f.set("stoffrest", 1); f.set("muster", float(1 + std::clamp(arg, 0, kPatterns - 1))); }},
		{"drachen.reparieren", FX { return f.has("drachen.kaputt") && f.has("stoff.rot"); },
			WHY { return f.has("drachen.repariert") || !(f.has("drachen.kaputt") || f.has("stoff.rot")) ? nullptr : !f.has("drachen.kaputt") ? "Der Drachen selbst fehlt noch. Er verschwand hinter dem Wasserfall." : "Es fehlt eine neue Bespannung vom Webstuhl."; },
			DO { (void)arg; f.set("drachen.kaputt", 0); f.set("stoff.rot", 0); f.set("drachen", 1); f.set("drachen.repariert", 1); }},
		{"drachen.steigen", FX { return f.has("drachen"); }, no, DO { (void)arg; f.set("drachen", 0); f.set("drachen.gestiegen", 1); f.set("aufwind.gezeigt", 1); }},
		{"glockenseil.freilegen", FX { return !f.has("glockenseil.frei"); }, no, DO { (void)arg; f.set("glockenseil.frei", 1); }},
		{"zugband.ansehen", FX { return !f.has("zugband.gesehen") && !f.has("zugband.repariert"); }, no, DO { (void)arg; f.set("zugband.gesehen", 1); }},
		{"zugband.reparieren", FX { return f.has("stoffrest") && !f.has("zugband.repariert"); },
			WHY { return f.has("zugband.repariert") ? nullptr : "Das Zugband ist gerissen. Ein fester Stoffstreifen aus der Weberei würde halten."; },
			DO { (void)arg; f.set("stoffrest", 0); f.set("zugband.repariert", 1); }},
		{"glocke.laeuten", FX { return f.has("zugband.repariert") && f.has("glockenseil.frei"); },
			WHY { return !f.has("glockenseil.frei") ? "Das Glockenseil ist im Zugwerk verklemmt." : "Das Seil greift ins Leere. Das Zugband ist gerissen."; },
			DO { (void)arg; f.set("glocke.1", 1); f.set("aufwind.dauerhaft", 1); }},
		{"kloeppel.nehmen", FX { return !f.has("kloeppel") && !f.has("glocke2.kloeppel"); }, no, DO { (void)arg; f.set("kloeppel", 1); }},
		{"kloeppel.haengen", FX { return f.has("kloeppel") && !f.has("glocke2.kloeppel"); }, WHY { return f.has("glocke2.kloeppel") ? nullptr : "Die Glocke ist leer. Ihr Klöppel ist abgerissen und muss irgendwo unten liegen."; }, DO { (void)arg; f.set("kloeppel", 0); f.set("glocke2.kloeppel", 1); }},
		{"glocke2.laeuten", FX { return f.has("glocke2.kloeppel"); }, no, DO { (void)arg; f.set("glocke.2", 1); }},
		{"klang.0", FX { (void)f; return true; }, no, DO { (void)arg; if (f.get("klang") < 3) f.set("klang", 1); }},
		{"klang.1", FX { (void)f; return true; }, no, DO { (void)arg; const float k = f.get("klang"); if (k < 3) f.set("klang", k == 1 ? 2.f : 0.f); }},
		{"klang.2", FX { (void)f; return true; }, no, DO { (void)arg; const float k = f.get("klang"); if (k < 3) f.set("klang", k == 2 ? 3.f : 0.f); }},
		{"glocke3.laeuten", FX { return f.get("klang") >= 3; }, WHY { (void)f; return "Ein steinerner Riegel hält das Joch fest. Die drei Klangsteine im Turm gehören dazu."; }, DO { (void)arg; f.set("glocke.3", 1); }},
		{"flachs.holen", FX { return f.get("flachs.vorrat") >= 1 && storeUsed(f) < storeCap(f); }, WHY { return f.get("flachs.vorrat") < 1 ? "Der Flachs ist aufgebraucht. Auf dem Feld wächst neuer." : "Das Lager ist voll. Zuerst verarbeiten oder Regale bauen."; }, DO { (void)arg; f.add("flachs.vorrat", -1); f.add("flachs", 1); }},
		{"flachs.ernten", FX { return f.get("feld") >= 1 && storeUsed(f) + 3 <= storeCap(f); }, WHY { return f.get("feld") < 1 ? "Der Flachs ist noch nicht reif. Wasser hilft." : "Das Lager ist voll."; }, DO { (void)arg; f.set("feld", .02f); f.add("flachs", 3); }},
		{"garn.spinnen", FX { return f.get("flachs") >= 1 && loomTurns(f); }, WHY { return f.get("flachs") < 1 ? "Es fehlt Flachs vom Flachsboden." : "Die Spindel steht still. Es fehlt Wasser auf dem Rad."; }, DO { (void)arg; f.add("flachs", -1); f.add("garn", f.has("a.spindel") ? 2.f : 1.f); }},
		{"segeltuch.weben", FX { return f.get("garn") >= 2 && loomTurns(f) && storeUsed(f) <= storeCap(f); }, WHY { return f.get("garn") < 2 ? "Es fehlen zwei Rollen Leinengarn." : !loomTurns(f) ? "Der Webstuhl steht still." : "Das Lager ist voll. Ballen stehen schon im Gang."; }, DO { (void)arg; f.add("garn", -2); f.add("segeltuch", 1); }},
		{"segel.naehen", FX { return f.has("glocke.1") && f.get("segeltuch") >= 2; }, WHY { return !f.has("glocke.1") ? "Yuna traut dem Wind noch nicht. Erst muss die Glocke wieder läuten." : "Es braucht zwei Bahnen Segeltuch."; }, DO { (void)arg; f.add("segeltuch", -2); f.add("segel", 1); f.set("segel.erstes", 1); }},
		{"seil.schlagen", FX { return f.get("garn") >= (f.has("a.seile") ? 2.f : 3.f); }, WHY { return f.has("a.seile") ? "Es braucht zwei Rollen Leinengarn." : "Es braucht drei Rollen Leinengarn."; }, DO { (void)arg; f.add("garn", f.has("a.seile") ? -2.f : -3.f); f.add("seil", 1); }},
		{"bretter.nehmen", FX { return f.get("bretter.vorrat") >= 1; }, WHY { return "Aurel hat gerade keine Bretter fertig. Er sägt jeden Tag neue."; }, DO { (void)arg; const float n = std::min(4.f, std::floor(f.get("bretter.vorrat"))); f.add("bretter.vorrat", -n); f.add("bretter", n); }},
	}; v.insert(v.end(), craftActs().begin(), craftActs().end()); return v; }();
	return a;
}
#undef FX
#undef WHY
#undef DO
const QuestAct* questAct(const std::string& id) { for (const QuestAct& a : questActs()) if (id == a.id) return &a; return nullptr; }
bool gleiterFrei(const Facts& f) { return f.has("drachen.gestiegen") || f.has("wind.gleiter") || f.has("turm.betreten") || f.has("glocke.1") || f.has("himmelsband") || f.has("himmel.offen") || f.has("umbrael.betreten"); }
bool questComplete(const Facts& f) { return f.has("glocke.1") && f.has("drachen.gestiegen"); }

QuestStep questStep(const Facts& f, V3 from) { QuestStep q = questStep(f); if (q.far && dist(from, q.there) < dist(from, q.target)) q.target = q.there; return q; }
QuestStep questStep(const Facts& f) {
	const V3 loom = kMill + V3{.8f, -.4f, kMillF2}, bench = kMill + V3{-3.f, -1.5f, kMillF2};
	if (f.has("glocke.1") && f.has("drachen.gestiegen")) {
		if (!f.has("segel.erstes")) return {"segel", "Ein Segel für die Gondel", "Flachs, Garn, Tuch: Webe zwei Bahnen Segeltuch und nähe am Werktisch ein wetterfestes Segel.", f.get("segeltuch") >= 2 ? bench : f.get("garn") >= 2 ? loom : f.get("flachs") >= 1 ? kMill + V3{2.f, 1.f, 0} : kStore + V3{0, .4f, 3.f}};
		if (!f.has("glocke.2")) return f.has("glocke2.kloeppel") ? QuestStep{"glocke2c", "Die Glocke am Ast", "Der Klöppel hängt. Zieh oben auf der Galerie am Seil.", bellGrip(1, 0)} : f.has("kloeppel") ? QuestStep{"glocke2b", "Die Glocke am Ast", "Trag den Klöppel die Treppe um den Stamm hinauf und häng ihn in die Glocke.", bellGrip(1, 0)} : f.has("nord.betreten") ? QuestStep{"glocke2a", "Eine stumme Glocke", "Der Glocke am Ast fehlt der Klöppel. In der Wurzelkammer ist etwas Schweres zwischen die Wurzeln gefallen.", clapperBed().p} : QuestStep{"glocke2", "Zwei ferne Antworten", "Auf der Nordkanzel und der Südkanzel stehen die Schwestern der ersten Glocke. Bergwege führen hinauf, der Wind auch.", kPeakN};
		if (!f.has("glocke.3")) { const int k = int(f.get("klang")); return k >= 3 ? QuestStep{"glocke3c", "Die dritte Glocke", "Das Joch ist frei. Läute die Glocke des Klangturms.", bellGrip(2, 2)} : f.has("sued.betreten") ? QuestStep{"glocke3b", "Drei Klangsteine", "«Das Tal fragt. Die Kammer lauscht. Der Himmel antwortet.» Schlag die Steine in dieser Reihenfolge an.", chimePos(std::clamp(k, 0, 2))} : QuestStep{"glocke3", "Die dritte Glocke", "Auf der Südkanzel wartet der Klangturm. Der Weg zweigt am Südhang ab.", kPeakS}; }
		if (!f.has("himmelsband")) return {"band", "Das Himmelsband", "Alle drei Glocken sind verbunden. Fasse auf der Galerie eines Turms das rote Band.", kTower + V3{-3.8f, 0, 12.f}};
		if (const QuestStep q = storyStep(f); *q.id) return q; if (const QuestStep q = sagaStep(f); *q.id) return q; const QuestStep c = craftStep(f); /* der Thron haelt das Dorf nicht auf */
		if (std::string(c.id) == "frei" && f.has("umbrael.betreten") && !f.has("nyxar.besiegt")) return {"krone", "Die versunkene Krone", "Hinter dem Rosenfeld in Umbrael führt ein Gang in eine Halle. Dort liegt eine zerbrochene Krone, und jemand träumt noch von ihr. Nimm eine Klinge mit.", kThroneFore};
		if (std::string(c.id) == "frei" && f.has("garten.blueht") && !f.has("aurelion.befreit")) return {"aurelion", "Der Gott über den Gärten", f.get("aurelion.stufe") > 0 ? "Aurelion kreist noch über dem Sonnenrad. Er erinnert sich an euren Kampf und beginnt, wo ihr aufgehört habt. Drei Himmelssiegel können ihn befreien." : "Seit der Lichtbaum blüht, führt hinter dem Tempel eine Stiege zum Sonnenrad. Dort schwebt eine Krone ohne Träger. Nimm eine Klinge mit und genug Licht.", kCrownFore}; return c;
	}
	if (f.has("glocke.1")) return {"steigen", "Der letzte Drachen", f.has("drachen") ? "Lass den reparierten Drachen vom Dach der Weberei steigen." : "Yunas Drachen wartet noch auf seine Reparatur.", f.has("drachen") ? kMill + V3{2.4f, -2.f, 11.f} : f.has("drachen.geloest") ? bench : kSluice};
	if (!f.has("drachen.geloest") && !f.has("bespannung.gewebt")) return {"suchen", "Rotes Tuch am Wasserfall", "Der Drachen verschwand hinter dem Wasserfall. Ein Steg führt an der Rinne entlang, von Stein zu Stein geht es auch.", f.has("grotte.betreten") ? kSluice : kLedge};
	if (!f.has("bespannung.gewebt")) {
		if (!loomTurns(f)) return {"schuetz", "Wasser für das Rad", "Öffne das Schütz in der Grotte mit der Kurbel oder mit Wasserlenkung.", kSluice};
		if (!f.has("garn.rot")) return {"garn", "Rotes Garn", "Im Lagerhaus liegen noch Rollen vom letzten Herbst.", kStore + V3{-3.3f, -2.2f, 0}};
		return {"weben", "Eine neue Bespannung", "Webe mit Yuna am Webstuhl und wähle ein Muster.", loom};
	}
	if (!f.has("drachen.repariert")) return f.has("drachen.kaputt") ? QuestStep{"reparieren", "Holz und Tuch", "Setze den Drachen am Werktisch zusammen.", bench} : QuestStep{"suchen2", "Rotes Tuch am Wasserfall", "Der Drachen steckt noch hinter dem Wasserfall im Gitter des Kanals.", kSluice};
	if (!f.has("drachen.gestiegen")) return {"steigen", "Hinauf aufs Dach", "Über die Luke im Dachboden kommst du aufs Dach. Lass den Drachen steigen, dann gibt dir Yuna ihren Gleiter.", kMill + V3{2.4f, -2.f, 11.f}};
	if (!f.has("glockenseil.frei")) return {"turm", "Der Turm über den Wolken", "Spring vom Dach, öffne den Gleiter und flieg in den hellen Aufwind. Er trägt dich bis zum Glockenturm. Im Zugwerk klemmt das Seil.", kTower + V3{.6f, .2f, 4.f}};
	if (!f.has("zugband.repariert")) return {"zugband", "Ein Streifen Stoff", "Das Zugband im Zugwerk ist gerissen. Der Rest der roten Bespannung hält.", kTower + V3{.6f, .2f, 4.f}};
	return {"laeuten", "Läute die Glocke", "Zieh am Seil. Am besten oben auf der Galerie.", kTower + V3{-.45f, 0, 12.f}};
}

// ------------------------------------------------------------------ Ausbau
const std::vector<BranchDef>& upgradeBranches() {
	static const std::vector<BranchDef> b = {
		{"weben", "Weberei", "Aus Flachs wird Garn, aus Garn eine Meisterschaft. Du wählst eine von dreien."},
		{"lager", "Lager und Feld", "Mehr Platz im Haus und Wasser für den Flachs."},
		{"himmel", "Gondeln", "Fracht und Freunde fahren zum Glockenturm."},
		{"ton", "Töpferei", "Krüge und Ziegel für das ganze Dorf."},
		{"garten", "Garten und Keller", "Was Nilo erntet, legt Mira in die Kühle."},
		{"dorf", "Dorfplatz", "Licht, Bänke und eine Tafel, an der alle Platz haben."},
		{"nacht", "Nachtwache", "Aus der Beute der Nacht wird eine bessere Klinge, ein leichterer Schritt und ein sicherer Weg."}};
	return b;
}
const UpgradeDef* upgradeDef(const std::string& id) { for (const UpgradeDef& u : upgradeDefs()) if (id == u.id) return &u; return nullptr; }
int branchBuilt(const Facts& f, const std::string& branch) { int n = 0; for (const UpgradeDef& u : upgradeDefs()) n += branch == u.branch && f.has(u.id); return n; }
int branchTotal(const std::string& branch) { // jede Seite einer Gabelung samt ihren Folgen zaehlt anteilig
	float n = 0; for (const UpgradeDef& u : upgradeDefs()) if (branch == u.branch) { float w = 1; const UpgradeDef* q = &u; for (int i = 0; q && i < 8; ++i) { if (*q->excl) { w = 1.f / (2.f + float(std::count(q->excl, q->excl + std::strlen(q->excl), ','))); break; } q = *q->needs ? upgradeDef(q->needs) : nullptr; } n += w; } return int(n + .5f);
}
const std::vector<UpgradeDef>& upgradeDefs() {
	static const std::vector<UpgradeDef> u = {
		{"a.spindel", "Zweite Spindel", "Aus einem Bündel Flachs werden zwei Rollen Garn.", "", "bretter:3,garn:1", "", "weben"},
		{"a.lehrling", "Fenja lernt weben", "Yuna bringt Fenja das Weben bei. Tagsüber entsteht Segeltuch, solange Garn da ist.", "a.spindel", "garn:3", "", "weben"},
		{"a.windfest", "Meisterschaft: windfeste Segel", "Dein Gleiter sinkt langsamer und liegt ruhiger in Böen.", "a.lehrling", "segel:1,segeltuch:2", "a.muster,a.seile", "weben"},
		{"a.segelkranz", "Segelkranz auf der Windtenne", "Acht Segel drehen den Talwind nach oben. Hier steigst du auf, wann du willst.", "a.windfest", "segeltuch:4,bretter:6,seil:1", "", "weben"},
		{"a.muster", "Meisterschaft: Musterstoffe", "Banner in deinem Muster stehen am Dorfplatz. Davor kannst du es wechseln.", "a.lehrling", "segeltuch:3,garn:2", "a.windfest,a.seile", "weben"},
		{"a.fahnen", "Ein Banner für jedes Haus", "Jedes Haus bekommt seine Farbe. Das Muster wählst du vor der Tür.", "a.muster", "segeltuch:4,garn:2", "", "weben"},
		{"a.seile", "Meisterschaft: Brückenseile", "Aurel dreht Seile auf der Seilerbahn und braucht weniger Garn. Gondeln tragen doppelt.", "a.lehrling", "seil:3", "a.windfest,a.muster", "weben"},
		{"a.haengebruecke", "Hängebrücke am Wasserfall", "Vom Steg quer durchs Becken zum Stollenweg. Der Umweg durchs Dorf entfällt.", "a.seile", "seil:4,bretter:8", "", "weben"},
		{"a.regal1", "Regale in der Lagerhalle", "Platz für zwölf weitere Ballen.", "", "bretter:4", "", "lager"},
		{"a.regal2", "Hochregal auf dem Flachsboden", "Platz für achtzehn weitere Ballen.", "a.regal1", "bretter:8,seil:1", "", "lager"},
		{"a.windrad", "Windrad auf dem Lagerdach", "Pumpt Wasser zum Flachsfeld. Ein Windstoss bringt es in Schwung.", "", "segeltuch:1,bretter:4", "", "lager"},
		{"a.gondel", "Erste Frachtgondel", "Verbindet Dorf und Glockenturm. Trägt Fracht und Fahrgäste.", "", "segel:1,seil:2,bretter:6", "", "himmel"},
		{"a.gondel2", "Zweite Gondel", "Halbiert die Wartezeit an den Stationen.", "a.gondel", "segel:1,bretter:4", "", "himmel"},
		{"a.toepferin", "Ilda übernimmt die Töpferei", "Tagsüber gräbt, dreht und brennt sie selbst, solange Platz im Regal ist.", "ilda.da", "krug:2", "", "ton"},
		{"a.tonrohr", "Tonrohre zum Feld", "Quellwasser läuft vom Keller zu Garten und Flachsfeld. Beides reift schneller.", "", "ziegel:6", "", "ton"},
		{"a.rinnen", "Meisterschaft: glasierte Rinnen", "Drei Ziegel aus einem Klumpen Lehm. Die Töpferei bekommt glasierte Rinnen, Firstziegel und eine Regenkette.", "a.toepferin", "ziegel:6,krug:2", "a.lichtkrug,a.kacheln", "ton"},
		{"a.rutsche", "Talrutsche", "Eine glasierte Rinne vom Hochplateau bis in den Weiher. Oben hinsetzen, unten nass werden.", "a.rinnen", "ziegel:12,bretter:8,seil:2", "", "ton"},
		{"a.lichtkrug", "Meisterschaft: Lichtkrüge", "Ein Splitter Licht in gebranntem Ton. Wirf ihn, und wo er zerspringt, weicht die Nacht.", "a.toepferin", "krug:6,garn:1", "a.rinnen,a.kacheln", "ton"},
		{"a.wurfbahn", "Wurfbahn am Weiher", "Ein Rad voller Tonscheiben. Wer gut wirft, verdient sich Lichtsplitter. Deine Tasche fasst drei Krüge mehr.", "a.lichtkrug", "bretter:6,seil:3,ziegel:4", "", "ton"},
		{"a.kacheln", "Meisterschaft: Kacheln", "Ein Kachelofen wärmt den Trockenboden. Die Ware trocknet doppelt so schnell, auch wenn es regnet.", "a.toepferin", "ziegel:8,bretter:2", "a.rinnen,a.lichtkrug", "ton"},
		{"a.badehaus", "Badehaus am Südweg", "Heisses Wasser aus dem Brennofen. Wer durchgewärmt ist, klettert leichter und erholt sich nachts schneller.", "a.kacheln", "ziegel:12,bretter:10,krug:2", "", "ton"},
		{"a.garten", "Nilo und Mira im Garten", "Nilo giesst und erntet, Mira legt im Erdkeller Vorrat ein.", "", "krug:2", "", "garten"},
		{"a.kuehlrinne", "Kühlrinne im Erdkeller", "Ziegelrinnen führen Quellwasser unter den Borden durch. Das Gewölbe bleibt immer kalt.", "", "ziegel:4,seil:1", "", "garten"},
		{"a.laternen", "Laternen am Dorfweg", "Der Weg vom Platz zur Zimmerei leuchtet nachts.", "", "bretter:3,seil:1", "", "dorf"},
		{"a.bank", "Bänke und Tisch am Platz", "Abends sitzen alle zusammen.", "", "bretter:4", "", "dorf"},
		{"a.tafel", "Die lange Tafel", "Ein zweiter Tisch und Laternen am Dorfplatz. Hier haben alle Platz.", "a.bank", "bretter:4,krug:4", "", "dorf"},
		{"a.schliff", "Nachteisen in der Schneide", "Jeder Hieb trifft härter, und die Lichtwelle wird breiter.", "", "lichtsplitter:6,nachteisen:1", "", "nacht"},
		{"a.morgenklinge", "Morgenklinge", "Bergschlag und Sturzklinge werfen eigenes Licht. Die Schneide brennt wie der erste Sonnenstrahl.", "a.schliff", "lichtsplitter:12,nachteisen:3,schattenseide:2", "", "nacht"},
		{"a.windsohlen", "Windsohlen", "Zwei Windsprünge hintereinander, auch in der Luft.", "", "schattenseide:3,garn:1", "", "nacht"},
		{"a.daemmerfutter", "Dämmerfutter im Mantel", "Du trägst zwei Lichter mehr.", "", "schattenseide:4,garn:2", "", "nacht"},
		{"a.wachlaternen", "Wachlaternen am Stollenweg", "Von der Töpferei bis zum Stollen brennt Licht. Kein Wesen wagt sich dort auf den Weg.", "", "lichtsplitter:8,bretter:4", "a.lockfeuer", "nacht"},
		{"a.lockfeuer", "Lockfeuer am Erlenrain", "Wer nachts die Schale entzündet, ruft drei Wellen Wesen. Sie lassen mehr fallen als alle anderen.", "", "lichtsplitter:8,ziegel:2", "a.wachlaternen", "nacht"},
	};
	return u;
}
bool payCost(Facts& f, const std::string& cost, bool dry, std::string* why) {
	auto each = [&](auto&& fn) { size_t i = 0; while (i < cost.size()) { const size_t c = cost.find(':', i), e = std::min(cost.find(',', i), cost.size()); fn(cost.substr(i, c - i), float(std::atoi(cost.substr(c + 1, e - c - 1).c_str()))); i = e + 1; } };
	bool ok = true; each([&](const std::string& k, float n) { if (f.get(k) + 1e-3f < n) { if (ok && why) *why = std::string("Es fehlt: ") + std::to_string(int(n - f.get(k))) + " × " + itemName(k); ok = false; } });
	if (ok && !dry) each([&](const std::string& k, float n) { f.add(k, -n); }); return ok;
}
static std::string plainName(const UpgradeDef& u) { const std::string n = u.name; const size_t c = n.find(": "); return c == std::string::npos ? n : n.substr(c + 2); } // ohne «Meisterschaft: »
bool upgradeBarred(const Facts& f, const UpgradeDef& u) { for (const UpgradeDef& o : upgradeDefs()) if (f.has(o.id) && (std::string(",") + u.excl + ",").find("," + std::string(o.id) + ",") != std::string::npos) return true; const UpgradeDef* q = *u.needs ? upgradeDef(u.needs) : nullptr; return q && upgradeBarred(f, *q); }
bool upgradeCan(const Facts& f, const UpgradeDef& u, std::string* why) {
	if (f.has(u.id)) { if (why) *why = "Bereits gebaut."; return false; }
	if (*u.needs && !f.has(u.needs)) { if (why) *why = "Zuerst muss der Ofen rauchen."; if (why) for (const UpgradeDef& o : upgradeDefs()) if (std::string(o.id) == u.needs) *why = "Zuerst: " + plainName(o); return false; }
	std::string ex = u.excl; for (const UpgradeDef& o : upgradeDefs()) if (f.has(o.id) && ("," + ex + ",").find("," + std::string(o.id) + ",") != std::string::npos) { if (why) *why = "Du hast " + plainName(o) + " gewählt"; return false; }
	Facts c = f; return payCost(c, u.cost, true, why);
}
bool upgradeBuy(Facts& f, const UpgradeDef& u) { if (!upgradeCan(f, u, nullptr)) return false; payCost(f, u.cost, false, nullptr); f.set(u.id, 1); return true; }

// ------------------------------------------------------------------ Gespraeche
std::vector<DialogLine> talk(Facts& f, const std::string& npc, float hour, float rain, bool loomOn) {
	std::vector<DialogLine> d; if (sagaTalk(f, npc, d) || mirrorTalk(f, npc, d)) return d; if (folkTalk(f, npc, hour, rain, d) || turmWacheTalk(f, npc, hour, d) || fernTalk(f, npc, hour, d)) return d; auto say = [&](const char* t) { d.push_back({npc, t}); }; auto once = [&](const char* k) { const std::string key = std::string("gesagt.") + k; if (f.has(key)) return false; f.set(key, 1); return true; };
	if (f.has("a.fahnen")) for (int i = 2; i < kBanners; ++i) if (npc == bannerDef(i).owner) { // zum Muster vor der eigenen Tuer, einmal je Muster
		const int p = bannerPattern(f, i); if (!once((std::string("fahne.") + std::to_string(i) + "." + std::to_string(p)).c_str())) break; static const char* t[5][kPatterns] = {
			{"Windwellen vor der Weberei. Meine Finger zählen bei jedem Schritt mit.", "Schwalben! Die ziehen im Herbst fort und stehen im Frühling wieder am Balkon.", "Bergrauten verzeihen keinen falschen Faden. Schön, dass du dich getraut hast.", "Glocken. Wenn der Wind dreht, sieht es aus, als läuteten sie."},
			{"Die Wellen an unserem Lager hab ich mitgewebt. Die dritte von oben ist meine.", "Nilo sagt, die Schwalben sehen aus wie Pfeile. Er versteht nichts davon.", "Rauten sind schwer. Ich hab zweimal aufgetrennt, aber das sieht man nicht. Oder?", "Glocken am Lager! Jetzt denken alle, hier gibt es Essen."},
			{"Wellen vor der Zimmerei. Fast wie Maserung, nur weicher.", "Schwalben nisten unter meinem Vordach. Jetzt hängen sie auch davor.", "Rauten. Sauberer Verband, könnte von mir sein.", "Glocken? Gut. Dann höre ich wenigstens mit den Augen, wann Mittag ist."},
			{"Die Wellen sieht man schon vom Garten aus. Da finde sogar ich im Nebel heim.", "Schwalben am Haus bringen Besuch. Das sagte meine Mutter, und dann kamst du.", "Bergrauten! Wie die Decke, unter der Nilo geboren ist.", "Glocken am Wohnhaus. Jetzt fehlt nur noch, dass jemand pünktlich zum Essen kommt."},
			{"Wellen, wie der Rand einer Schale vor dem Brand. Das passt.", "Schwalben. Bei uns im Süden malte man sie auf die Krüge.", "Rauten ritze ich morgen in den nächsten Krug. Darf ich?", "Glocken vor dem Ofen. Er brummt ja auch."}}; say(t[i - 2][p]); break; }
	if (taleTalk(f, npc, d) || storyTalk(f, npc, d)) return d; const bool night = hour < 6 || hour > 21;
	if (npc == "Yuna") {
		if (!f.has("yuna.getroffen")) {
			f.set("yuna.getroffen", 1);
			if (f.has("drachen.kaputt")) { say("Du hast ihn … Zeig her. Der Querstab ist hin, und die Bespannung auch."); say("Das war der letzte, der hier oben noch fliegen konnte. Vielleicht kann er es wieder."); }
			else { say("Das war der letzte, der hier oben noch fliegen konnte."); say("Er ist hinter den Wasserfall getrieben. Früher führte der Steg an der Rinne bis dorthin."); }
			if (f.has("glocke.1")) say("Und die Glocke … das warst du? Ich habe sie seit meiner Kindheit nicht mehr gehört.");
			else if (f.has("zugband.gesehen")) say("Du warst schon im Turm? Das Zugband … mein Grossvater hat es aus rotem Drachenstoff gewebt. Ich könnte das auch, wenn der Webstuhl liefe.");
		}
		else if (f.has("glocke.1") && once("yuna.glocke")) { say("Hörst du das? Der Wind bleibt. Seit der Glocke dreht er nicht mehr."); say("Jetzt kann ich Segel nähen, die eine Gondel tragen. Bring mir Segeltuch, zwei Bahnen reichen."); f.set("aufwind.dauerhaft", 1); }
		else if (f.has("glocke.2") && once("yuna.glocke2")) { say("Heute morgen klang es vom Norden her. Hell, wie Harz riecht."); say("Mein Grossvater hat erzählt, dort oben hüte jemand die Samen aller Höfe."); }
		else if (f.has("himmelsband") && once("yuna.band")) { say("Gold, Perlmutt, Blau. Genau die Bindung, die auf dem ältesten Musterblatt steht. Ich hielt sie immer für einen Scherz."); say("Du hast den Himmel gewebt. Und ich zähle hier Schussfäden."); }
		else if (f.has("glocke.3") && once("yuna.glocke3")) say("Die Südglocke hat den Webstuhl mitschwingen lassen. Der Schuss lag danach gerader als je zuvor.");
		else if (f.has("drachen.repariert") && !f.has("drachen.gestiegen")) say("Nicht hier unten. Geh durch die Dachluke, dort oben greift ihn der Wind.");
		else if (f.has("bespannung.gewebt") && !f.has("drachen.repariert")) say(f.has("drachen.kaputt") ? "Leg den Drachen auf den Werktisch, ich halte die Leisten." : "Die Bespannung ist fertig. Jetzt fehlt nur der Drachen selbst.");
		else if (loomOn && once("yuna.rattern")) { say("Warte. Hörst du die Welle? …"); say("Sie dreht sich. Sie dreht sich wirklich! Bring mir rotes Garn aus dem Lager, dann weben wir."); }
		else if (f.has("garn.rot") && loomOn) say("Setz dich zu mir. Du wählst das Muster, ich halte den Schlag.");
		else if (f.has("garn.rot")) say("Schönes Garn. Aber ohne Wasser auf dem Rad schlägt hier nichts.");
		else if (f.has("drachen.geloest") && !loomOn) say("Hinter dem Gitter liegt das Schütz. Wenn das Wasser läuft, läuft auch der Webstuhl.");
		else if (f.has("fest") && once("yuna.fest")) { say(f.has("a.lehrling") ? "Fenja, setz dich her. Wer mit mir webt, isst mit mir." : "Ich habe das blaue Tischtuch gesucht. Es lag seit zwanzig Jahren im selben Schrank."); say("Hör mal. So laut war der Platz lange nicht."); }
		else if (f.has("laube") && once("yuna.laube")) say("Die Ranken über der Tafel kreuzen sich wie Kette und Schuss. Hast du das so bestellt?");
		else if (f.has("ilda.da") && once("yuna.ilda")) { say("Ilda ist zurück! Wir haben als Kinder in ihrem Lehm gebadet."); say("Sie sagt, sie sei nur wegen des Ofens da. Das glaubt ihr hier niemand."); }
		else if (f.has("segel.erstes") && once("yuna.segel")) { say("Fühl mal den Saum. Das hält auch Hagel aus."); say("Fenja schaut mir seit Tagen über die Schulter. Ich glaube, sie will es lernen."); }
		else if (f.has("stollen.schieber") && once("yuna.krone")) say("Die Bänder an der Windkrone hat meine Mutter gewebt. Vom Balkon sehe ich sie wieder fliegen.");
		else if (f.has("a.segelkranz") && once("yuna.segelkranz")) say("Meine Grossmutter hat vom Segelkranz erzählt. Ich dachte, sie meint einen Tanz.");
		else if (f.has("a.windfest") && once("yuna.windfest")) say("Doppelte Kettfäden, gewachste Nähte. Dein Segel flattert jetzt weniger als meine Hände.");
		else if (f.has("a.haengebruecke") && once("yuna.haengebruecke")) say("Von der Brücke aus sieht man, woher unser Wasser kommt. Ich war zweimal dort und bin zweimal nass zurückgekommen.");
		else if (f.has("a.badehaus") && once("yuna.badehaus")) { say("Früher haben wir im Lehm gebadet. Jetzt sitze ich am Rand und bekomme die Farbe von den Fingern."); say("Der Vorhang im Durchgang ist von mir. Die helle Welle unten ist der Südweg."); }
		else if (f.has("a.lehrling") && once("yuna.lehrling")) say("Fenja schlägt noch zu fest an. Genau wie ich damals.");
		else if (rain > .3f) say("Bei Regen klingt das Dach wie tausend kleine Webstühle.");
		else if (night) say("Du bist noch wach? Vom Balkon sieht man nachts das Licht im Turm.");
		else say(f.has("drachen.gestiegen") ? "Vom Balkon aus sehe ich den Aufwind jetzt immer. Als hätte er eine Farbe." : "Am Rand des Wasserfalls hängt etwas Rotes. Siehst du es?");
	}
	else if (npc == "Aurel") {
		if (once("aurel.erst")) { say("Aurel. Zimmermann, Dachdecker, Brückenflicker. Je nachdem, was gerade wackelt."); say("Bretter liegen auf der Werkbank, nimm, was du brauchst. Der Bauplatz oben am Hang ist frei. Bau, wo du willst, aber lass mir eine Tür und einen Weg."); }
		else if (f.has("steg.schaden")) say("Der Regen hat wieder zwei Bohlen am Steg gelöst. Ich bin gleich oben.");
		else if (f.has("nacht.hinweis") && once("aurel.klinge")) { say("Die Klingen dort an der Wand gehörten der Nachtwache. Nimm dir eine, es ist genug da."); say("Russlinge fressen Licht. Bleib bei den Laternen, oder schlag zu und spring rechtzeitig weg."); }
		else if (f.has("a.morgenklinge") && once("aurel.morgenklinge")) { say("Ich habe sie bei Tagesanbruch gehärtet. Seither muss ich die Augen zukneifen, wenn du sie ziehst."); say("Leg sie bitte nicht neben meinen Hobel. Der ist eifersüchtig."); }
		else if (f.has("lockfeuer.mal") && once("aurel.lockfeuer")) { say("Drei Wellen? Ich habe das Feuer bis hierher gesehen und die Tür zugemacht."); say("Mit genug Splittern im Beutel kannst du die Schale jede Nacht wieder anzünden."); }
		else if (f.has("a.wachlaternen") && once("aurel.wachlaternen")) { say("Zehn Pfosten, zehn Laternen. Jetzt gehe sogar ich nachts bis zum Stollen."); say("Die Falter setzen sich ausserhalb des Lichts ins Gras und schauen beleidigt."); }
		else if ((f.has("nachteisen") || f.has("a.schliff")) && once("aurel.nachteisen")) { say("Nachteisen! Das klingt wie eine Glocke unter Wasser. Mein Urgrossvater hat daraus Schneiden gelegt."); say("Schau bei den Plänen unter Nachtwache. Aus Splittern, Seide und Eisen mache ich dir etwas Brauchbares."); }
		else if (f.has("glocke.1") && once("aurel.glocke")) say("Als sie geläutet hat, ist mir der Hobel aus der Hand gefallen. Im Turm sind übrigens alle Balken nummeriert. Von meiner Grossmutter.");
		else if (f.has("himmelsband") && once("aurel.band")) { say("Keine Pfosten, keine Balken, und es trägt. Ich bin zweimal darauf gehüpft. Erzähl das niemandem."); say("Den Schlitten habe ich aus altem Lärchenholz gebaut. Setz dich ruhig dazu, wenn er vorbeikommt."); }
		else if (f.has("nord.betreten") && once("aurel.nord")) say("Du warst im Lärchenturm? Keine einzige Schraube. Der Baum trägt das Haus, nicht umgekehrt.");
		else if (f.has("fest") && once("aurel.fest")) { say("Die Tafel wackelt nicht. Ich habe es dreimal geprüft."); say(f.has("ilda.da") ? "Ilda bekommt den Platz neben mir. Sie brennt mit meinen Abschnitten, das verbindet." : "Greif zu, solange noch etwas da ist."); }
		else if (f.has("ofen.lief") && once("aurel.ofen")) { say("Der alte Flaschenofen zieht noch? Mein Vater hat die Ringe geschmiedet, damit er nicht reisst."); say("Abschnitte habe ich genug. Leg sie ins Schürloch, dafür sind sie da."); }
		else if (f.has("stollen.laternen") && once("aurel.laternen")) { say("Vierzehn Laternen hängen jetzt im Berg. Damit niemand mehr die Stufen im Dunkeln zählt."); say("Bei der dritten im Schacht ist mir der Hammer hinuntergefallen. Er kam von selbst wieder hoch."); }
		else if (f.has("stollen.auf") && once("aurel.stollen")) { say("Du hast die Platte gehoben? Mein Grossvater hat zwei Sommer lang daran gegraben."); say(f.has("stollen.schieber") ? "Und der Schacht zieht wieder. Morgen nach dem Mittag hänge ich dort Laternen auf." : "Hinter der Kluft kommt noch ein Eisentor. Das klemmte schon zu seiner Zeit."); }
		else if (f.has("a.haengebruecke") && once("aurel.haengebruecke")) { say("Neunundzwanzig Meter, und sie schwingt nur, wenn Nilo darauf steht."); say("Die Bohle in der Mitte knarrt. Das ist Absicht. So hört man, wenn jemand kommt."); }
		else if (f.has("a.segelkranz") && once("aurel.segelkranz")) { say("Acht Masten in acht Löcher. Sie passten auf den Fingerbreit, als hätte jemand Mass genommen."); say("Wenn es dich oben hinausträgt, schau nach dem dritten Mast von links. Der knarzt."); }
		else if (f.has("a.seile") && once("aurel.seile")) { say("Drei Litzen, links gedreht, rechts geschlagen. Dann hält das Seil sich selbst fest."); say("Nach dem Mittag stehe ich an der Kurbel. Leg Garn ins Lager, dann hängt abends ein Seil im Schuppen."); }
		else if (f.has("a.badehaus") && once("aurel.badehaus")) { say("Lärche fault nicht, auch nicht im Dampf. Über dem First zieht er ab, das war die Hauptarbeit."); say("Ich selbst wasche mich im Bach. Schau nicht so. Vielleicht am Sonntag."); }
		else if (f.has("a.rutsche") && once("aurel.rutsche")) { say("Das Hängewerk in der Wand habe ich am Seil gebaut. Unter mir war sehr viel Luft."); say("Um die Lärche stehen die Böcke frei. Dem Baum habe ich kein einziges Loch gebohrt."); }
		else if (f.has("a.wurfbahn") && once("aurel.wurfbahn")) { say("Die Nabe stammt von einem alten Karren. Auf der Strasse lief sie nie so ruhig."); say("Nach einer Weile dreht das Rad zurück. Das war Fenjas Einfall. Meiner war der Trog."); }
		else if (f.has("gebaut") && once("aurel.bau")) say("Hab mir deinen Anbau angesehen. Die Schwelle sitzt. Gute Arbeit.");
		else if (rain > .3f) say("Hör auf die Rinnen. Wenn sie gurgeln, sitzt Laub drin.");
		else say(f.get("bretter.vorrat") >= 1 ? "Frisch gesägt. Riechst du das Harz?" : "Morgen sind wieder Bretter da.");
	}
	else if (npc == "Mira") {
		if (once("mira.erst")) { say("Ich bin Mira. Ich trage Briefe, wo früher Gondeln fuhren."); say("Klopf ruhig an, wenn du uns besuchst. Wenn niemand da ist: Der Schlüssel liegt unter dem Blumentopf."); f.set("eingeladen", 1); }
		else if (f.has("glocke.1") && !f.has("mira.abkuerzung")) { say("Du kommst vom Turm? Und der Weg über den Südhang trägt?"); say("Dann gehe ich ihn ab heute. Das spart mir einen halben Tag. Ich merke mir das."); f.set("mira.abkuerzung", 1); }
		else if (f.has("mira.abkuerzung") && once("mira.dank")) say("Deine Abkürzung hält. Oben im Turm lag noch ein Brief von 1911. Ich habe ihn zugestellt.");
		else if (f.has("himmelsband") && once("mira.band")) { say("Von Turm zu Turm in unter einer Minute! Früher waren das zwei Tage und ein Paar Schuhe."); say("Wenn du das Band umlenkst, wartet das alte, bis der Letzte unten ist. So viel Anstand haben nicht alle Brücken."); }
		else if (f.has("paket.zahl") && once("mira.paket")) { say("Post, die vom Himmel kommt, und niemand muss steigen. Eigentlich sollte ich beleidigt sein."); say("Den Brief habe ich im Lagerhaus an die Schnur gehängt. Da ist noch viel Platz."); }
		else if (f.get("paket.zahl") >= 4 && once("mira.briefe")) { say("Vier Briefe, vier Himmelsrichtungen. Ich antworte allen."); say("Vom Spiegelsee schreiben sie von rechts nach links. Man muss die Seite ins Wasser halten."); }
		else if (f.has("himmelsband") && f.get("handel") >= 3 && once("mira.handel")) say("Seit der Schlitten fährt, tauschen die Höfe wieder. Schau ins Lager, da steht jeden Tag etwas Neues.");
		else if (f.has("fest") && once("mira.fest")) { say("Heute trage ich nichts. Höchstens Teller."); say("Wir machen das jetzt jede Woche, solange der Keller etwas hergibt. Abgemacht?"); }
		else if (f.has("ofen.lief") && !f.has("ilda.da") && once("mira.rauch")) say("Den Rauch sieht man bis zum Südweg. Wer dort unterwegs ist, wird sich wundern.");
		else if (f.has("krone.korb") && once("mira.korb")) { say("Oben auf der Windkrone steht mittags ein Korb. Ich lege Briefe hinein und nehme Garn heraus."); say("Vom Hirten am Seeufer kenne ich nur die Handschrift. Er macht sehr schöne Achter."); }
		else if (f.has("stollen.bruecke") && f.has("stollen.schieber") && once("mira.stollen")) say("Durch den Berg statt um ihn herum! Ab heute gehe ich mittags hinauf. Die Briefe bleiben trocken, und ich auch.");
		else if (f.has("a.garten") && once("mira.garten")) say("Einlegen ist wie Briefe sortieren. Alles braucht seinen Topf, und wehe, man vergisst den Deckel.");
		else if (f.has("vorrat.erster") && once("mira.vorrat")) { say("Du hast den Keller wieder in Betrieb genommen? Früher stand dort zu Neujahr alles voll."); say("Mit drei Töpfen könnte man die ganze Strasse an einen Tisch holen."); }
		else if (f.has("sued.betreten") && once("mira.sued")) say("Der Klangturm! Als Kind habe ich dort an die Steine geklopft. Von unten nach oben, sonst schimpft er.");
		else if (f.has("a.badehaus") && once("mira.badehaus")) { say("Vierhundert Stufen am Tag, und abends stehen meine Füsse im warmen Wasser."); say("Ilda redet dort mehr als sonst in einer Woche. Verrat ihr nicht, dass ich es gesagt habe."); }
		else if (f.has("a.rutsche") && once("mira.rutsche")) { say("Hinauf trage ich die Post weiterhin zu Fuss."); say("Über den Rückweg reden wir nicht. Aber trocken war er nicht."); }
		else if (f.has("a.lichtkrug") && once("mira.lichtkrug")) { say("Auf dem Heimweg habe ich gestern einen fallen lassen. Aus Versehen."); say("Ich stand dann eine Weile in dem Licht und wollte gar nicht weiter."); }
		else if (f.has("a.gondel") && once("mira.gondel")) say("Mit der Gondel trage ich nur noch Briefe. Die Kisten fliegen selbst.");
		else if (rain > .3f) say("Nasse Briefe liest niemand gern. Ich warte kurz.");
		else say(hour > 18 ? "Feierabend. Meine Füsse kennen jeden Stein hier." : "Lager, Weberei, Zimmerei. Und das alles bergauf.");
	}
	else if (npc == "Nilo") {
		if (f.has("paket.ab") && !f.has("paket.zahl") && once("nilo.drachenpost")) { say("Da oben hängt ein Paket an einem Drachen! Es klingelt sogar!"); say("Es kreist den ganzen Tag über dem Dorf und fliegt am Abend wieder heim. Kommst du mit dem Lichtfaden dran?"); }
		else if (f.has("paket.zahl") && once("nilo.paket")) say("Du hast es einfach aus dem Himmel gezogen! Darf ich beim nächsten mitziehen?");
		else if (f.has("himmelsband") && once("nilo.band")) { say("Hast du gesehen, wie die Dohlen drunter durch sind? Mein Drachen wollte sofort hinterher!"); }
		else if (f.has("fest") && once("nilo.fest")) say("Ich darf so lange wach bleiben, wie Kerzen brennen. Hat Mira gesagt!");
		else if (f.has("stollen.schieber") && once("nilo.stollen")) { say("Im Schacht kann man Zettel loslassen, und sie kommen oben heraus!"); say("Auf meinem stand «Hallo». Auf Fenjas stand «Hallo zurück»."); }
		else if (f.has("a.segelkranz") && once("nilo.segelkranz")) say("Ich hab meinen Hut in den Segelkranz geworfen. Er ist noch nicht zurück.");
		else if (f.has("a.haengebruecke") && once("nilo.haengebruecke")) say("Auf der Brücke kann man den Wasserfall trinken! Man muss nur den Mund aufmachen.");
		else if (f.has("a.badehaus") && once("nilo.badehaus")) say("Im Becken liegt ein Drachen unter Wasser! Wenn man die Füsse bewegt, fliegt er.");
		else if (f.has("a.rutsche") && once("nilo.rutsche")) say("Wer sich duckt, ist schneller! Ich habe Fenja einen ganzen Atemzug abgenommen.");
		else if (f.has("a.wurfbahn") && once("nilo.wurfbahn")) say("Ziel dahin, wo die Scheibe hinwill! Nicht dahin, wo sie ist. Das hat mich elf Krüge gekostet.");
		else if (f.has("a.garten") && once("nilo.garten")) say("Die Bohnen sind schon grösser als Fenja. Ich giesse sie extra viel.");
		else if (f.has("ofen") && once("nilo.ofen")) say("Der Ofen faucht! Durch das kleine Loch in der Tür sieht man alles leuchten.");
		else if (f.has("glocke.1") && once("nilo.glocke")) say("Wir haben Drachen an alle Zäune gehängt! Der grüne ist meiner.");
		else if (once("nilo.erst")) say("Kannst du in der Luft treten? Mach nochmal! Nochmal!");
		else if (f.has("drachen.gestiegen") && once("nilo.drachen")) say("Ich hab ihn gesehen! Er ist einfach stehen geblieben, da oben!");
		else say(rain > .3f ? "Pfützen!" : "Fenja zählt immer viel zu schnell.");
	}
	else if (npc == "Fenja") {
		if (f.has("himmelsband") && once("fenja.band")) { say("Drei Fäden. Über, unter, über. Ich habe mitgezählt, bis es zu war."); say("Nachts leuchtet es bis in mein Zimmer."); }
		else if (f.has("paket.zahl") && once("fenja.paket")) { say("Jeden Tag eins. Kurz vor zehn, wenn der Schatten vom Dach am Brunnen steht."); say("Der Drachen findet allein zurück. Ich winke ihm immer."); }
		else if (f.has("fest") && once("fenja.fest")) say("Sieben Laternen, zwölf Teller und eine Wespe. Die Wespe habe ich nicht eingeladen.");
		else if (f.has("stollen.schieber") && once("fenja.stollen")) say("Zweihundertdreiundfünfzig Stufen. Nilo kam auf zweihundertachtzig. Er hat beim Hüpfen mitgezählt.");
		else if (f.has("a.segelkranz") && once("fenja.segelkranz")) say("Vier von den acht Segeln habe ich gesäumt. Rate, welche.");
		else if (f.has("a.haengebruecke") && once("fenja.haengebruecke")) say("Hunderteinundzwanzig Bohlen. Drei davon sind neu, die riechen anders.");
		else if (f.has("a.badehaus") && once("fenja.badehaus")) say("Ich halte den Atem an, bis der Dampf am Fenster eine ganze Figur gemalt hat. Gestern war es ein Fuchs.");
		else if (f.has("a.rutsche") && once("fenja.rutsche")) say("Zweihundertacht Stösse. Man hört jeden einzelnen, wenn man den Mund hält. Nilo hält ihn nie.");
		else if (f.has("a.wurfbahn") && once("fenja.wurfbahn")) say("Ich zähle mit. Dreimal nacheinander getroffen, dann gilt alles doppelt. Nilo schafft zwei.");
		else if (f.has("laube") && once("fenja.laube")) say("Ich habe zugeschaut. Die Blätter gingen auf wie lauter kleine Hände.");
		else if (f.has("a.lehrling") && once("fenja.weben")) say("Yuna sagt, ich höre den Schlag schon, bevor er kommt.");
		else if (once("fenja.erst")) say("Unter der Brücke sind Fische. Und hinter dem Wasserfall singt etwas. Ehrlich.");
		else if (loomOn && once("fenja.rad")) say("Das Rad dreht sich! Ich habe zwölf Schaufeln gezählt. Oder sechzehn.");
		else say(f.has("glocke.1") ? "Wenn die Glocke läutet, zeigen alle Drachen in dieselbe Richtung." : "Früher hingen hier überall Drachen, sagt Yuna.");
	}
	else if (npc == "Ilda") {
		if (once("ilda.erst")) { say("Ilda. Das ist mein Ofen, den du da angeheizt hast."); say("Als er kalt wurde, bin ich gegangen. Vom Pass aus habe ich den Rauch gesehen und bin umgekehrt. Mit nassen Schuhen."); say("Wenn du mir zwei Krüge lässt, übernehme ich die Werkstatt. Sag Aurel Bescheid, er führt die Liste."); }
		else if (f.has("fest") && once("ilda.fest")) { say("Zwanzig Jahre lang habe ich allein gegessen und es Ruhe genannt."); say("Aurel redet beim Kauen. Ich hatte vergessen, wie schön das ist."); }
		else if (f.has("a.toepferin") && once("ilda.werkstatt")) say("Morgens Lehm, mittags Scheibe, abends Feuer. Schau ruhig zu, ich drehe nicht schneller, wenn man klatscht.");
		else if (f.has("ofen") && f.get("ofen") < 1) say("Hör hin. Wenn er faucht, ist er zu kalt. Wenn er brummt, stimmt es.");
		else if (f.has("ofen")) say("Finger weg von der Tür. Wer zu früh schaut, bekommt Scherben.");
		else if (f.has("stollen.bruecke") && once("ilda.stollen")) say("Meine Krüge gingen früher durch den Stollen, auf Eseln, in Heu. Zwei von zehn kamen ganz an. Die acht anderen liegen vermutlich noch in der Kluft.");
		else if (f.has("laube") && once("ilda.laube")) say("Wurzeln, Lehm, Wasser. Du redest mit denselben Sachen wie ich, nur schneller.");
		else if (f.has("a.tonrohr") && once("ilda.rohr")) say("Meine Rohre unter dem Garten. Man sieht sie kaum. Genau so soll es sein.");
		else if (f.has("a.badehaus") && once("ilda.badehaus")) { say("Mein Ofen hat zwanzig Jahre lang den Himmel geheizt. Jetzt heizt er das Becken."); say("Auf dem Grund liegt ein Drachen. Der rote Scherben stammt von meinem ersten Krug. Er war hässlich, aber er hielt."); }
		else if (f.has("a.kacheln") && once("ilda.kacheln")) { say("Jede dritte Kachel hat ein Bild. Die anderen zwei sind da, damit man es sieht."); say("Leg die Hand darauf. So fühlt sich Geduld an."); }
		else if (f.has("a.rutsche") && once("ilda.rutsche")) { say("Zweihundertacht Halbschalen, und in jeder steckt ein Daumenabdruck von mir."); say("Unten bremst das Wasser. Oben bremst niemand. Überleg es dir vorher."); }
		else if (f.has("a.rinnen") && once("ilda.rinnen")) { say("Kupfer gibt Grün, Kobalt gibt Blau, der Rest ist Geduld."); say("Glasierte Ziegel dürfen dünner sein. Aus einem Klumpen hole ich jetzt drei."); }
		else if (f.has("a.wurfbahn") && once("ilda.wurfbahn")) { say("Du kannst sie alle zerschlagen. Im Trog dreht das Rad sich neue."); say("Zwanzig Jahre lang habe ich gezittert, dass mir nichts zerbricht. Jetzt freue ich mich auf das Klirren."); }
		else if (f.has("a.lichtkrug") && once("ilda.lichtkrug")) { say("Einen guten Krug wirft man nicht. Die hier schon."); say("Ich brenne sie so dünn, dass das Licht selbst die Risse macht. Sie stehen auf dem Bord neben der Tür."); }
		else if (f.get("krug") >= kJugCap - 1) say("Das Regal ist voll. Töpfe sind zum Füllen da, nicht zum Zählen.");
		else if (f.get("ton") < 1 && !loftUsed(f)) say("Kein Lehm im Trog, keine Arbeit. Die Grube liegt unten am Bach.");
		else if (rain > .3f) say("Bei Regen trocknet nichts. Aber die Grube füllt sich, das gleicht sich aus.");
		else if (night) say("Das Nordfenster sieht zum Dorf. Ich zähle die Lichter, bis ich einschlafe.");
		else say("Ein guter Krug klingt. Klopf ruhig an einen, sie halten das aus.");
	}
	return d;
}

} // namespace aether
