#include "Aether/Tale.h"
#include "Aether/Isles.h"
#include "Aether/Hollow.h"
#include "Aether/Bath.h"
#include "Aether/Berg.h"
#include "Aether/Chute.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Heroes.h"
#include "Aether/Layout.h"
#include "Aether/Weave.h"

namespace aether {
void hamletDrafts(std::vector<Updraft>& U); // Hamlets/Fahrwerk.cpp
using namespace layout;

// ------------------------------------------------------------------ Orte mit Geschichte
struct Lore { const char* id; const char* label; V3 p; const char* text; const char* learn; };
static const std::vector<Lore>& lores() {
	static const std::vector<Lore> l = {
		{"hochwasser", "Marken lesen", kMill + V3{4.5f, -2.2f, kMillF3 + .6f}, "Vier Kerben im Stuhl: 1868, 1911, 1953, 1987. Beim höchsten Wasser stand der Bach bis unters Dach.", ""},
		{"wartungsrad", "Wartungsrad ansehen", kMill + V3{1.f, -2.6f, 1.2f}, "Ein Handrad am Wellenfuss. Auf der Nabe steht «Nicht ölen. Zuhören.»", ""},
		{"balken", "Balken lesen", kTower + V3{2.f, .8f, 4.9f}, "Jeder Balken trägt eine Nummer und ein Zimmermannszeichen. Es ist dasselbe wie an Aurels Werkbank.", ""},
		{"glockennamen", "Inschrift lesen", kTower + V3{.9f, .9f, 13.2f}, "Auf dem Rand stehen Namen: Lärchenfall, Firnau, Obermoos, Zweiseen. Drei davon kennt niemand mehr.", ""},
		{"glockennamen2", "Inschrift lesen", bellPos(1) - norm(flat(bellPos(1) - kPeakN)) * 1.2f - V3{0, 0, .6f}, "Vier Namen, vom Baumharz halb verschlossen: Lärchenfall, Arvenrain, Oberluft, Salzboden. Man muss die Buchstaben fühlen.", ""},
		{"glockennamen3", "Inschrift lesen", kPeakS + V3{.75f, .5f, kTopS + 1.6f}, "Lärchenfall, Ockergrund, Dreistegen, Nebelfuhr. Neben jedem Namen steht eine Note.", ""},
		{"samen", "Schubladen ansehen", kPeakN + V3{-2.75f, 2.75f, kNorthH + 1.2f}, "Dreiundsechzig Schubladen. Auf jeder steht ein Hof und ein Jahr. Eine ist leer: «Lärchenfall, für später.»", ""},
		{"windkarte", "Windkarte ansehen", kPeakS + V3{1.9f, -1.1f, 6.f}, "Drei Türme, mit rotem Garn verbunden. Am Rand: «Wer alle drei weckt, muss nicht mehr durchs Tal.»", ""},
		{"klangspruch", "Inschrift lesen", chimePos(0) + V3{.9f, -.5f, .3f}, "«Das Tal fragt. Die Kammer lauscht. Der Himmel antwortet.» Darunter drei Striche, von unten nach oben.", ""},
		{"seegrund", "Grundstein ansehen", kLake + V3{3.f, -2.f, -4.f}, "Ein behauener Schwellstein. Hier stand ein Haus, bevor der See kam.", ""},
		{"saite", "Saite berühren", kGrotto + V3{-9.f, -1.4f, 1.6f}, "Eine einzelne Saite, quer durch den Spalt gespannt. Sie stimmt den Luftzug, der zum Turm steigt.", ""},
		{"kraft.echo", "Stimmgabel aufheben", kTower + V3{-2.1f, .5f, 8.8f}, "Die Stimmgabel der Glöcknerin. Zieh sie über das Armband, und verborgene Wege antworten.", "echo"},
		{"kraft.glut", "Glimmen zwischen den Steinen", kGrotto + V3{4.f, -3.2f, .7f}, "Rotgoldene Falter kriechen aus dem Moos und setzen sich auf deine Finger.", "glut"},
		{"kraft.frost", "Blaues Eis berühren", kSummit + V3{-1.5f, -1.f, .6f}, "Im Gipfeleis steckt ein sechsstrahliger Kristall. Die Kälte geht mit, ohne zu beissen.", "frost"},
		{"kraft.wurzel", "Hand auf die alte Wurzel legen", kPeakN + V3{-3.f, 2.f, .5f}, "Unter der Nordkanzel verzweigt sich eine einzige Wurzel durch den halben Berg. Sie hört zu.", "wurzel"},
		{"stollen.stein", "Wegstein lesen", {96.9f, -14.8f, kAdZ + .8f}, "Drei Kerben, drei Stunden bis zum See. Darunter hat jemand eine vierte geritzt und «mit Esel» danebengeschrieben.", ""},
		{"stollen.tafel", "Tafel lesen", {104.9f, -19.85f, kAdZ + 1.4f}, "«Wer nach uns saumt: Die Seile spannt man vom Wasser hinauf zum Himmel. Wasser, Baum, Drachen, Stern. Andersherum legt sich die Brücke schlafen.»", ""},
		{"krone.stein", "Stein auf der Windkrone lesen", {kShaftC.x + 7.5f, kShaftC.y - 5.35f, kShaftTop + .7f}, "«253 Stufen. Wer hinaufgeht, hat Zeit. Wer hinaufwill, hat Tuch.»", ""},
		{"bahn.alt", "Alte Bodenplatte ansehen", kWalkE + V3{-.6f, 0, .4f}, "Zwölf Schritte Wiese und eine Platte aus Lärche. Hier haben sie die Seile für alle Gondeln des Tals gedreht. Im Holz steckt noch ein eiserner Haken.", ""},
		{"wache.alt", "Alte Feuerstelle ansehen", kLure + V3{-.9f, 1.2f, .5f}, "Russ sitzt tief in den Steinen. Hier brannte das Feuer der Nachtwache. Wer Wache hatte, zog die Wesen zu sich, damit die anderen schlafen konnten.", ""},
		{"tenne.alt", "Alte Windtenne ansehen", kTenne + V3{.9f, .6f, .1f}, "Hier haben sie den Leinsamen in den Wind geworfen, bis nur noch die Körner lagen. Die acht Löcher im Kreis sind älter. Da standen einmal Masten.", ""},
		{"kraft.stein", "Ockeradern nachfahren", kPeakS + V3{3.f, -2.f, .5f}, "Der Fels der Südkanzel summt. In den Fugen glühen winzige ockerfarbene Minerale.", "stein"},
		{"kraft.faden", "Goldenen Faden aufnehmen", kTower + V3{3.2f, -3.4f, 13.f}, "Der erste Glockenschlag hat einen Faden aus dem Licht gelöst. Er wartet auf eine Hand.", "faden"},
	};
	return l;
}

static const std::vector<Spot>& dayPlan(const std::string& n, const Facts& f) {
	const float H = kPi * .5f; static const V3 kStallKeep = Xf{kStall, qYaw(kStallYaw)}.at({0, .85f, 0});
	static const std::vector<Spot> yuna = {{6.f, "web.wohnen", Act::Sit, kMill + V3{-2.4f, -.75f, kMillF1 + .45f}, -H}, {7.f, "web.stube", Act::Weave, kMill + V3{.8f, -.5f, kMillF2 + .45f}, H}, {12.f, "web.balkon", Act::Look, kMill + V3{.6f, -5.0f, kMillF2}, -.5f}, {13.f, "web.stube", Act::Weave, kMill + V3{.8f, -.5f, kMillF2 + .45f}, H}, {15.2f, "faerberei", Act::Work, {12.9f, 22.2f, 21.95f}, H}, {18.f, "web.wohnen", Act::Sit, kMill + V3{-2.4f, -.75f, kMillF1 + .45f}, -H}, {19.f, "platz", Act::Talk, kSquare + V3{-1.6f, -1.4f, 0}, .4f}, {21.3f, "web.wohnen", Act::Sleep, kMill + V3{3.6f, -3.1f, kMillF1 + .48f}, kPi}};
	static const std::vector<Spot> aurel = {{6.f, "zim.eg", Act::Saw, kCarp + V3{2.4f, -.45f, 0}, H}, {9.5f, "zim.hof", Act::Work, kCarp + V3{5.9f, -.7f, 0}, -.3f}, {12.f, "platz", Act::Talk, kSquare + V3{1.5f, -1.5f, 0}, 2.7f}, {13.f, "zim.eg", Act::Work, kCarp + V3{-2.35f, -1.3f, 0}, kPi}, {16.5f, "bauplatz", Act::Look, kPlot + V3{-1.f, 1.f, 0}, -1.f}, {18.f, "zim.eg", Act::Saw, kCarp + V3{2.4f, -.45f, 0}, H}, {19.f, "platz", Act::Talk, kSquare + V3{1.5f, -1.5f, 0}, 2.7f}, {21.f, "zim.og", Act::Sleep, kCarp + V3{3.6f, -1.8f, 3.48f}, kPi}};
	static const std::vector<Spot> mira1 = {{6.5f, "haus.eg", Act::Sit, kHome + V3{-2.f, -.15f, .45f}, -H}, {7.5f, "markt", Act::Stand, kStallKeep, kStallYaw - H}, {9.f, "web.osttuer", Act::Stand, kMill + V3{6.4f, 1.2f, 0}, kPi}, {10.f, "markt", Act::Stand, kStallKeep, kStallYaw - H}, {12.f, "platz", Act::Talk, kSquare + V3{0, .2f - 3.6f, 0}, H}, {13.f, "bruecke.4", Act::Look, {.9f, .9f, 21.4f}, 0}, {16.f, "lag.eg", Act::Work, kStore + V3{-3.f, .9f, 0}, kPi}, {18.5f, "platz", Act::Talk, kSquare + V3{0, -3.4f, 0}, H}, {20.f, "haus.eg", Act::Sit, kHome + V3{-2.f, -.15f, .45f}, -H}, {21.8f, "haus.og", Act::Sleep, kHome + V3{2.5f, -1.4f, 3.18f}, kPi}};
	static const std::vector<Spot> mira2 = [] { std::vector<Spot> s = mira1; s[5] = {12.6f, "turm.vor", Act::Read, kTower + V3{-5.2f, 1.f, 0}, 0}; return s; }();
	static const std::vector<Spot> nilo1 = {{7.f, "haus.eg", Act::Sit, kHome + V3{-2.45f, -1.9f, .45f}, H}, {8.f, "platz", Act::Play, kSquare, 0}, {10.f, "bruecke.4", Act::Look, {-.1f, 1.4f, 21.4f}, kPi}, {11.f, "probefeld", Act::Play, kTestField, 0}, {12.5f, "haus.eg", Act::Sit, kHome + V3{-2.45f, -1.9f, .45f}, H}, {13.5f, "platz", Act::Play, kSquare, 0}, {16.f, "radsteg.1", Act::Look, {25.6f, 13.1f, 22.1f}, .9f}, {17.f, "platz", Act::Play, kSquare, 0}, {19.f, "haus.eg", Act::Sit, kHome + V3{-2.45f, -1.9f, .45f}, H}, {20.5f, "haus.og", Act::Sleep, kHome + V3{-2.5f, -1.65f, 3.18f}, 0}};
	static const std::vector<Spot> nilo2 = [] { std::vector<Spot> s = nilo1; s[1].hour = 9.5f; s[1] = {8.f, "zim.hof", Act::Hang, kCarp + V3{6.3f, 8.2f, .9f}, 0}; s[2].hour = 10.5f; return s; }();
	auto kid2 = [](std::vector<Spot> s) { for (Spot& q : s) { if (q.act == Act::Sit) q.off += V3{.95f, 0, 0}; else if (q.act == Act::Look) q.off += V3{.1f, .9f, 0} * (q.node[0] == 'b' ? -1.f : .4f); else if (q.act == Act::Hang) q.off += V3{-.5f, 2.6f, .82f}; else if (q.act == Act::Sleep) q.off += V3{0, .34f, 0}; } return s; };
	static const std::vector<Spot> fenja1 = kid2(nilo1), fenja2 = kid2(nilo2);
	static const std::vector<Spot> fenja3 = [] { std::vector<Spot> s = fenja2; for (Spot& q : s) if (q.hour > 9.9f && q.hour < 12.f) q = {q.hour, "web.stube", Act::Work, kMill + V3{-.35f, .3f, kMillF2}, 0}; return s; }();
	static const std::vector<Spot> ilda = {{6.f, "topf.kammer", Act::Sit, kPott + V3{-3.55f, -1.35f, kPottF1 + .44f}, kPi}, {7.f, "grube", Act::Dig, kClay + V3{-.35f, -.55f, .2f}, 1.1f}, {9.f, "topf.scheibe", Act::Turn, kThrow + V3{0, -.60f, .52f}, H}, {12.f, "platz", Act::Talk, kSquare + V3{2.7f, -2.6f, 0}, 2.2f}, {13.f, "topf.scheibe", Act::Turn, kThrow + V3{0, -.60f, .52f}, H}, {15.f, "topf.gestell", Act::Work, kPott + V3{1.9f, 2.1f, kPottF1}, H}, {16.f, "ofen.vor", Act::Work, kKiln + V3{.35f, -2.75f, 0}, H}, {17.6f, "ofen.schuer", Act::Look, kKiln + V3{1.75f, 2.55f, 0}, -2.1f}, {19.f, "platz", Act::Talk, kSquare + V3{2.7f, -2.6f, 0}, 2.2f}, {21.2f, "topf.kammer", Act::Sleep, kPott + V3{-3.65f, 1.75f, kPottF1 + .48f}, 0}};
	static const std::vector<Spot> mira3 = [] { std::vector<Spot> s = mira2; for (Spot& q : s) if (q.hour == 16.f) q = {16.f, "keller.innen", Act::Work, kKeller + V3{.46f, -.35f, 0}, 0}; return s; }(), mira4 = [] { std::vector<Spot> s = mira1; for (Spot& q : s) if (q.hour == 16.f) q = {16.f, "keller.innen", Act::Work, kKeller + V3{.46f, -.35f, 0}, 0}; return s; }();
	auto bed = [H](std::vector<Spot> s) { for (Spot& q : s) if (q.hour == 13.5f) q = {13.5f, "garten.2", Act::Dig, kBeet + V3{-.6f, -.95f, 0}, H}; return s; }; static const std::vector<Spot> nilo3 = bed(nilo1), nilo4 = bed(nilo2);
	auto berg = [](std::vector<Spot> s) { for (size_t i = 0; i < s.size(); ++i) if (s[i].hour == 13.f || s[i].hour == 12.6f) s[i] = {12.6f, "krone.sicht", Act::Read, V3{107.7f, -16.9f, 70.5f}, kPi}; return s; }; static const std::vector<Spot> mira5 = berg(mira1), mira6 = berg(mira4); static const std::vector<Spot> aurel2 = [] { std::vector<Spot> s = aurel; for (Spot& q : s) if (q.hour == 13.f) q = {13.f, "stollen.schleuse", Act::Work, kAdGate + V3{-1.25f, .95f, 0}, 0}; else if (q.hour == 16.5f) q.hour = 16.8f; return s; }();
	if (f.has("stollen.auf") && f.has("stollen.bruecke") && f.has("stollen.schieber")) { if (n == "Mira") return f.has("a.garten") ? mira6 : mira5; if (n == "Aurel" && !f.has("stollen.laternen")) return aurel2; }
	static const std::vector<Spot> aurel3 = [] { std::vector<Spot> s = aurel; for (Spot& q : s) if (q.hour == 13.f) q = {13.f, "bahn.kurbel", Act::Crank, kWalkE + V3{.12f, 0, 0}, kPi}; return s; }();
	const bool b = f.has("glocke.1"), garden = f.has("a.garten"); if (n == "Yuna") return yuna; if (n == "Aurel") return f.has("a.seile") ? aurel3 : aurel; if (n == "Ilda") return ilda; if (n == "Mira") return f.has("mira.abkuerzung") ? (garden ? mira3 : mira2) : garden ? mira4 : mira1;
	if (const bool bahn = f.has("a.wurfbahn"); (bahn || f.has("a.rutsche")) && (n == "Nilo" || n == "Fenja")) { // Wurfbahn: vorn am Steg zuschauen, der Standplatz bleibt frei. Rutsche: nach dem Mittag auf dem Steg am Weiher stehen, wo die Rutschenden landen; spaeter Bruecke oder Segelkranz
		static std::vector<Spot> ru[2][2][12]; const bool fe = n == "Fenja"; const int x = f.has("a.haengebruecke") ? 2 : f.has("a.segelkranz") ? 1 : 0, v = (fe ? (f.has("a.lehrling") ? 2 : b ? 1 : 0) : int(b) + 2 * int(garden)) + 4 * x; std::vector<Spot>& s = ru[bahn][fe][v];
		if (s.empty()) { Facts g; for (const char* a : {"glocke.1", "a.garten", "a.lehrling", "a.haengebruecke", "a.segelkranz"}) if (f.has(a)) g.set(a, 1); s = dayPlan(n, g); const V3 nilo = bahn ? V3{26.52f, -15.25f, kPond.z + .34f} : V3{26.92f, -16.95f, kPond.z + .34f}, fen = bahn ? V3{27.08f, -15.45f, kPond.z + .34f} : V3{27.42f, -16.55f, kPond.z + .34f}; const bool beet = !fe && garden; for (size_t i = 0; i < s.size(); ++i) if (s[i].hour == 13.5f) { if (beet) { s.insert(s.begin() + ptrdiff_t(i) + 1, {14.5f, "weiher.steg", Act::Look, nilo, -.35f}); break; } s[i] = {13.5f, "weiher.steg", Act::Look, fe ? fen : nilo, -.35f}; break; } if (x) for (Spot& q : s) q.hour = q.hour == 15.7f ? 16.4f : q.hour > 17 && q.hour < 17.5f ? 17.8f : q.hour; } return s; }
	if (f.has("a.segelkranz") && !f.has("a.haengebruecke") && (n == "Nilo" || n == "Fenja")) { // vormittags beim Segelkranz stehen und den Fliegenden nachschauen
		static std::vector<Spot> sk[2][4]; const bool fe = n == "Fenja"; const int v = fe ? (f.has("a.lehrling") ? 2 : b ? 1 : 0) : int(b) + 2 * int(garden); std::vector<Spot>& s = sk[fe][v]; if (s.empty()) { s = fe ? (v == 2 ? fenja3 : v ? fenja2 : fenja1) : (v == 3 ? nilo4 : v == 2 ? nilo3 : v ? nilo2 : nilo1); for (Spot& q : s) if (q.hour == 16.f) q = {15.7f, "tenne.vor", Act::Look, kTenne + (fe ? V3{1.45f, -3.9f, 0} : V3{-1.5f, -4.05f, 0}), fe ? 1.9f : 1.2f}; else if (q.hour == 17.f) q.hour = 17.2f; } return s; }
	if (f.has("a.haengebruecke") && (n == "Nilo" || n == "Fenja")) { // nachmittags von der Haengebruecke auf den Wasserfall schauen
		static std::vector<Spot> hb[2][4]; const bool fe = n == "Fenja"; const int v = fe ? (f.has("a.lehrling") ? 2 : b ? 1 : 0) : int(b) + 2 * int(garden); std::vector<Spot>& s = hb[fe][v]; if (s.empty()) { s = fe ? (v == 2 ? fenja3 : v ? fenja2 : fenja1) : (v == 3 ? nilo4 : v == 2 ? nilo3 : v ? nilo2 : nilo1); const V3 d = norm(flat(kSpanS - kSpanN)); for (Spot& q : s) if (q.hour == 16.f) q = {15.7f, fe ? "hbr.2" : "hbr.3", Act::Look, spanAt(fe ? .40f : .46f) + V3{-d.y, d.x, 0} * .34f, .1f}; else if (q.hour == 17.f) q.hour = 17.3f; } return s; }
	if (n == "Nilo") return b ? (garden ? nilo4 : nilo2) : garden ? nilo3 : nilo1; return f.has("a.lehrling") ? fenja3 : b ? fenja2 : fenja1;
}

const std::vector<Spot>& schedule(const std::string& n, const Facts& f) { // mit dem Badehaus sitzen Ilda, Mira und Yuna abends am Beckenrand
	const std::vector<Spot>& s = dayPlan(n, f); const int k = n == "Ilda" ? 0 : n == "Mira" ? 1 : n == "Yuna" ? 2 : -1; if (k < 0 || !f.has("a.badehaus")) return s; static std::map<const std::vector<Spot>*, std::vector<Spot>> memo; std::vector<Spot>& o = memo[&s]; if (!o.empty()) return o; o = s;
	const Spot bad{k == 0 ? 19.f : k == 1 ? 20.f : 20.1f, "bad.becken", Act::Soak, kBath + V3{k == 0 ? -2.55f : k == 1 ? -1.55f : -.55f, kPoolY0 - .15f, -kPoolDeep}, kPi * .5f}; if (k == 2) { for (size_t i = 0; i < o.size(); ++i) if (o[i].act == Act::Sleep) { o.insert(o.begin() + ptrdiff_t(i), bad); break; } } else for (Spot& q : o) if (q.hour == bad.hour) q = bad; return o;
}

const Spot& npcSpot(const std::string& n, const Facts& f, float hour) { const auto& s = schedule(n, f); size_t k = s.size() - 1; for (size_t i = 0; i < s.size(); ++i) if (hour >= s[i].hour) k = i; return s[k]; }

// ------------------------------------------------------------------ Aufbau
void Game::init(bool withAO) {
	world.build(withAO); baseTris = world.col.count(); baseDoors = world.doors.size(); baseDyn = world.dyn.size(); baseNav = world.nav.n.size(); baseLights = world.lights.size(); for (const NavNode& n : world.nav.n) baseLinks.push_back(n.to);
	for (size_t i = 0; i < world.canal.size(); ++i) water.s.push_back(i ? water.s.back() + dist(world.canal[i].p, world.canal[i - 1].p) : 0.f); water.lvl.assign(96, 0.f);
	doorOpen.assign(baseDoors, 0); doorWant.assign(baseDoors, 0); f.set("flachs.vorrat", 8); f.set("bretter.vorrat", 6); f.set("feld", .55f); f.set("ton.vorrat", 3); f.set("garten", .8f); { const int b = doorIndex("weberei.balkon"); if (b >= 0) { doorWant[size_t(b)] = 1; doorOpen[size_t(b)] = 1; } }
	struct N { const char* n; float h; uint8_t style; }; static const N ns[] = {{"Yuna", .97f, 1}, {"Aurel", 1.04f, 2}, {"Mira", .95f, 3}, {"Nilo", .72f, 4}, {"Fenja", .76f, 5}, {"Ilda", .94f, 6}};
	for (const N& q : ns) { Npc n; n.name = q.n; n.height = q.h; n.style = q.style; n.w.agile = true; npcs.push_back(std::move(n)); }
	for (size_t i = 0; i < folkDefs().size(); ++i) { const FolkDef& d = folkDefs()[i]; Npc n; n.name = d.name; n.height = d.height; n.style = uint8_t(kFolkStyle + i); n.w.agile = true; if (d.village >= 0 && villages()[size_t(d.village)].far) { n.home = std::string(villages()[size_t(d.village)].id) + "." + d.home; n.day = hamletDay(int(i)); } else if (d.village >= 0) { n.home = std::string(villages()[size_t(d.village)].id) + ".h" + std::to_string(d.house); n.day = folkDay(int(i), n.home, villageHouse(size_t(d.village), size_t(d.house)), villages()[size_t(d.village)].houses[size_t(d.house)].kind, d.bed); } npcs.push_back(std::move(n)); }
	for (Npc& n : npcs) if (n.folk() < 0 || !n.day.empty()) npcPlace(n);
	mirrorPeople(*this); turmWache(*this); fernLeute(*this);
	mod.each([&](auto& m) { m.init(*this); });
	syncUpdrafts(); rebuild(); lastStep = questStep(f).id; bornFauna();
}
int Game::addPlayer(const std::string& id, const std::string& name) {
	for (size_t i = 0; i < players.size(); ++i) if (players[i].id == id) { players[i].used = true; players[i].name = name; return int(i); }
	Player p; p.id = id; p.name = name; p.m.teleport(kMill + V3{-.9f + .7f * float(players.size()), -5.1f, kMillF2 + .02f}, -.12f); p.ready = true; players.push_back(std::move(p)); return int(players.size()) - 1;
}
static int dueSpot(const std::vector<Spot>& s, float hour) { int k = int(s.size()) - 1; for (size_t i = 0; i < s.size(); ++i) if (hour >= s[i].hour) k = int(i); return k; }
void Game::npcPlace(Npc& n) { // ohne Weg an den Platz, der jetzt dran ist
	const auto& s = n.day.empty() ? schedule(n.name, f) : n.day; const int k = dueSpot(s, hour); const Spot& q = s[size_t(k)]; const int nd = world.nav.find(q.node); if (nd < 0) return; n.spot = k; n.m.teleport(world.nav.n[size_t(nd)].p + V3{0, 0, .05f}, q.yaw); n.act = q.act; n.arrived = n.hasSeat = n.seated = true; n.leaving = false; n.w.start({}); n.enter = n.m.p; n.homeNode = nd; n.seat = npcStand(q, true); if (n.act == Act::Play) n.hasSeat = false; else n.m.p = n.seat; n.yaw = q.yaw;
}
void Game::npcByClock(Npc& n) { if (!n.day.empty() && (n.spot != dueSpot(n.day, hour) || !n.arrived || !n.seated)) npcPlace(n); }
// Jedes fertige Haus nimmt Leute auf, in der Reihenfolge, in der gebaut wurde.
void Game::settle() {
	size_t k = 0; std::vector<Npc*> pool; for (Npc& n : npcs) if (const int i = n.folk(); i >= 0 && folkDefs()[size_t(i)].village < 0) pool.push_back(&n);
	auto lodge = [&](Npc& n, const Annex& a, int kind, int bed) { const std::string home = "anbau" + std::to_string(a.id); if (n.home == home + "/" + std::to_string(bed)) return; n.home = home + "/" + std::to_string(bed); n.day = folkDay(n.folk(), home, {a.p, qYaw(a.yaw)}, kind, bed); const std::string key = "zuzug." + n.name; const int road = world.nav.find("weg.suedweg.30"); if (!authority || f.has(key) || road < 0) { npcPlace(n); return; }
		f.set(key, 1); n.m.teleport(world.nav.n[size_t(road)].p + V3{0, 0, .05f}, 2.4f); n.spot = -1; n.homeNode = road; n.act = Act::Walk; n.arrived = n.hasSeat = n.seated = n.leaving = false; n.w.start({}); emit(EvKind::Step, -1, a.p, n.name + " zieht ein", std::string(folkDefs()[size_t(n.folk())].job) + ". Vom Südweg her kommt jemand mit einem Bündel."); };
	for (const Annex& a : annexes) if (a.variant >= kAnnexFirstHome && a.t >= kPhaseDone) { const int kind = a.variant - kAnnexFirstHome; for (size_t b = 0; b < homePlan(kind).beds.size() && k < pool.size(); ++b, ++k) lodge(*pool[k], a, kind, int(b)); }
	for (; k < pool.size(); ++k) if (!pool[k]->day.empty()) { pool[k]->day.clear(); pool[k]->home.clear(); pool[k]->arrived = pool[k]->hasSeat = pool[k]->seated = false; pool[k]->w.start({}); }
}
void Game::tickFolk() {
	for (size_t v = 0; v < villages().size(); ++v) { const VillageDef& V = villages()[v]; const std::string key = std::string("dorf.") + V.id; if (f.has(key)) continue; const V3 c = villageMid(v); for (size_t i = 0; i < players.size(); ++i) if (const Player& p = players[i]; p.used && (V.far ? hamletRand(v, p.m.p) < 34 : distXY(p.m.p, c) < 19 && std::fabs(p.m.p.z - c.z) < 9)) { f.set(key, 1); emit(EvKind::Step, int(i), p.m.p, V.name, V.hello); break; } }
	if (hour >= 7 && hour < 8 && f.get("zuzug.tag") < day + 1) { f.set("zuzug.tag", day + 1); int n = 0; for (const Annex& a : annexes) n += a.variant == kAnnexKinds - 1 && a.t >= kPhaseDone; if (n && f.get("bretter") < 40) { f.add("bretter", float(n)); emit(EvKind::Toast, -1, kStore, n == 1 ? "Aus dem Werkhaus kommt ein frisches Brett." : "Aus den Werkhäusern kommen " + std::to_string(n) + " frische Bretter."); } }
}
int Game::npcIndex(const std::string& n) const { for (size_t i = 0; i < npcs.size(); ++i) if (npcs[i].name == n) return int(i); return -1; }
int Game::doorIndex(const std::string& id) const { for (size_t i = 0; i < world.doors.size(); ++i) if (world.doors[i].id == id) return int(i); return -1; }
MoveEnv Game::env() const { MoveEnv e; e.world = &world; e.wind = &wind; e.updrafts = &updrafts; e.ease = f.has("wohl") ? .6f : 1.f; e.wet = std::max(wet * .8f, rain); e.sail = (f.has("a.windfest") ? 1.f : 0.f) + (f.has("samen.alle") ? .8f : 0.f); e.dashes = f.has("a.windsohlen") ? 2 : 1; if (f.has("a.rutsche")) e.chute = &chutePath(); int k = 0; for (int r : {bandRoute(), bandOld()}) if (bandCarries(r)) e.band[k++] = &bandPath(r); return e; }

MoveEnv Game::env(int pl) const { MoveEnv e = env(); const Gabe& q = gabe(*this, pl); e.ease *= q.ease; e.sail += q.sail; return e; }

// ------------------------------------------------------------------ Zeit und Himmel
float Game::sun() const { const float a = (hour - 6.f) / 13.6f; return smooth(-.03f, .1f, a) * (1 - smooth(.92f, 1.03f, a)); }
V3 Game::sunDir() const {
	const bool d = hour > 5.4f && hour < 20.2f; const float a = d ? (hour - 5.4f) / 14.8f * kPi : std::fmod(hour + 24.f - 20.2f, 24.f) / 9.2f * kPi; const float el = std::max(.06f, std::sin(a) * (d ? .92f : .75f)); const float az = d ? -1.15f + 2.3f * (a / kPi) + kPi * .5f : -.9f + 1.8f * (a / kPi) + kPi * .5f; // Sonne wandert von Osten ueber Sueden (-Y) nach Westen
	return norm(V3{std::sin(az) * 0.f + std::cos(a) * .95f, -std::sin(a) * .55f - .32f, el});
}

void Game::tickWeather(float dt) {
	weatherT -= dt; if (authority && weatherT <= 0) {
		Rng r(uint32_t(seed + uint32_t(time * .1))); if (weather == Weather::Clear) { weather = Weather::Cloudy; weatherT = 55; f.set("wetter.regenfolgt", 1); } else if (weather == Weather::Cloudy && f.has("wetter.regenfolgt")) { weather = Weather::Rain; weatherT = r.range(150, 210); f.set("wetter.regenfolgt", 0); } else if (weather == Weather::Rain) { weather = Weather::Cloudy; weatherT = 40; f.set("steg.schaden", 1); } else { weather = Weather::Clear; weatherT = r.range(280, 460); }
	}
	rain = damp(rain, weather == Weather::Rain ? 1.f : 0.f, .22f, dt); cloud = damp(cloud, weather == Weather::Clear ? .25f : weather == Weather::Cloudy ? .75f : 1.f, .12f, dt); wet = sat(wet + dt * (rain > .15f ? rain * .05f : -.006f * (.3f + sun())));
	wind.time = float(time); wind.strength = damp(wind.strength, .85f + .75f * rain + .25f * cloud, .3f, dt); const float a = .62f + .16f * std::sin(float(time) * .011f); wind.dir = {std::cos(a), std::sin(a)};
}

// ------------------------------------------------------------------ Wasser: Schuetz -> Rinne -> Rad -> Welle -> Webstuhl
void Game::tickWater(float dt) {
	const float open = f.get("schuetz"); const int n = int(water.lvl.size()); const float L = water.s.back(), dx = L / float(n); int sub = std::max(1, int(std::ceil(dt / .1f))); const float h = dt / float(sub);
	for (int k = 0; k < sub; ++k) { float in = open; for (int i = 0; i < n; ++i) { float& l = water.lvl[size_t(i)]; const float v = 1.9f + .9f * l; const float q = l * v; const float c = l; l = sat(l + (in * 2.4f - q) * h / dx); if (l < .004f) l = 0; in = c * v / 2.4f; } }
	const float jet = water.lvl.back(); const float torque = jet * .95f - water.omega * .82f - (water.omega > .02f ? .06f : 0.f); water.omega = std::max(0.f, water.omega + torque * dt * .42f); water.wheel += water.omega * dt; const float ph = water.loom; water.loom += water.omega * dt * 1.15f * smooth(.25f, .5f, water.omega); water.beat = std::floor(ph) != std::floor(water.loom); if (water.beat) { ++water.beats; emit(EvKind::Sound, -1, kMill + V3{.8f, .5f, kMillF2 + 1.f}, "webschlag", {}, water.omega); }
	// Schwimmer: treibt mit der Wasserfront
	if (f.has("schuetz.gedreht")) { const int i = std::clamp(int(water.floatS / dx), 0, n - 1); if (water.lvl[size_t(i)] > .12f) water.floatS = std::min(water.floatS + dt * 1.75f, L - 1.2f); }
	if (jet > .05f && int(water.wheel * 16 / kTau) != int((water.wheel - water.omega * dt) * 16 / kTau)) emit(EvKind::Sound, -1, kWheel, "schaufel", {}, jet);
	if (!f.has("rad.lief") && water.running()) { f.set("rad.lief", 1); emit(EvKind::Step, -1, kWheel, "Das Wasserrad dreht sich", "Welle und Webstuhl laufen an."); for (Npc& q : npcs) if (q.name == "Yuna") q.react = 5.f; }
}

// ------------------------------------------------------------------ Bewohner
// Wer steht, steht auf dem Boden: die Hoehe kommt aus der Welt, nicht aus dem Tagesplan. Sitzende und Liegende bleiben auf ihrer Moebelhoehe.
V3 Game::npcStand(const Spot& s, bool fest) const {
	if (s.act == Act::Sit || s.act == Act::Soak || s.act == Act::Sleep || s.act == Act::Weave || s.act == Act::Turn || s.act == Act::Play) return s.off; const RayHit r = world.col.ray(s.off + V3{0, 0, 1.9f}, {0, 0, -1}, 4.f, true, fest);
	if (s.act == Act::Dine) if (const RayHit b = world.col.ray(s.off - V3{0, 0, .1f}, {0, 0, -1}, .6f, true, fest); b.hit && b.n.z > .6f && b.p.z < s.off.z - .3f) return {s.off.x, s.off.y, (r.hit && std::fabs(r.p.z - s.off.z) < .15f ? r.p.z : s.off.z) - .36f}; // der Platz ist auf der Bank angegeben; von dort oben faende der Fuss an niedrigen Tischen die Tischplatte statt den Boden
	return r.hit && r.n.z > .6f ? V3{s.off.x, s.off.y, r.p.z} : s.off;
}
void Game::npcSchedule(Npc& n, float dt) {
	const auto& s = n.day.empty() ? schedule(n.name, f) : n.day; const int k = dueSpot(s, hour); Spot sp = s[size_t(k)]; int key = k;
	if (n.folk() >= 0 || n.style >= kTurmWache) { float d = 1e9f; for (const Player& p : players) if (p.used) d = std::min(d, dist(p.m.p, n.m.p)); if (d > 130) { n.in = {}; npcByClock(n); return; } } // niemand schaut zu: kein Weg noetig
	if (n.folk() >= 0) {
		const bool out = n.home.empty() || std::string(sp.node).rfind(n.home.substr(0, n.home.find('/')) + ".", 0) != 0; if (const int v = folkDefs()[size_t(n.folk())].village; v >= 0 && villages()[size_t(v)].far) { if (!sp.dry && rainAt(n.m.p) > .5f) { sp = hamletWet(n.folk()); key = 88; } } else if (rain > .5f && out && realmAt(n.m.p) == Realm::Valley) { sp = s[0]; key = 0; }
		if (f.has("fest") && folkDefs()[size_t(n.folk())].village < 0 && (rain < .5f || f.has("laube"))) { const float a = 1.05f * float(n.folk()); sp = {hour, "platz", Act::Talk, kSquare + yawDir(a) * 3.3f, wrapPi(a + kPi)}; key = kFeastSpot; } }
	if (n.name == "Aurel" && f.has("steg.schaden") && hour > 6.5f && hour < 20 && rain < .3f) { sp = {hour, "steg.1", Act::Repair, {88.4f, 19.6f, 28.6f}, .6f}; key = 90; }
	if (rain > .5f && (sp.act == Act::Play || sp.act == Act::Hang || (n.name == "Mira" && sp.act == Act::Look))) { sp = {hour, "lag.eg", Act::Look, kStore + V3{n.name == "Fenja" ? 1.1f : n.name == "Nilo" ? 0.f : -.8f, -1.9f, 0}, -kPi * .5f}; key = 91; }
	const bool kid = n.name == "Nilo" || n.name == "Fenja", fresh = band.scene && band.t > bandTimes(true).meet && band.t < 150; if (kid && f.has("himmelsband") && rain < .3f && hour > 7.5f && hour < 19 && (sp.act == Act::Hang || (fresh && (sp.act == Act::Play || sp.act == Act::Look)))) { sp = {hour, "platz", Act::Look, kSquare + (n.name == "Nilo" ? V3{-4.4f, 2.6f, 0} : V3{-1.9f, 4.4f, 0}), .6f}; key = kKiteSpot; } // Drachen steigen lassen
	if (n.folk() < 0 && !n.mirror() && f.has("fest") && (rain < .5f || f.has("laube"))) { sp = feastSpot(n); key = kFeastSpot; }
	const int nd = world.nav.find(sp.node); if (nd < 0) return;
	if (key != n.spot) { n.spot = key; if (n.arrived && n.hasSeat && n.seated) n.leaving = true; n.arrived = false; n.hasSeat = n.seated = false; n.act = Act::Walk; n.w.start({}); n.wait = -1; }
	if (n.leaving) { n.in = {}; const V3 d = n.enter - n.m.p; if (len(d) < .06f) { n.leaving = false; n.m.mode = Move::Air; n.m.v = {}; } return; }
	if (!n.arrived && n.wait < 0) { n.wait = 0; const int from = n.homeNode >= 0 && dist(world.nav.n[size_t(n.homeNode)].p, n.m.p) < 9.f ? n.homeNode : world.nav.nearest(n.m.p); n.homeNode = -1; std::vector<V3> pts; for (int i : world.nav.route(from, nd)) pts.push_back(world.nav.n[size_t(i)].p); n.w.start(std::move(pts)); }
	if (!n.arrived) {
		if (n.talk > 0) { n.in = {}; return; }
		n.in = n.w.drive(n.m, dt, n.name == "Nilo" || n.name == "Fenja"); if (n.w.failed) { ++n.w.i; n.w.failed = false; n.w.stuck = 0; n.w.best = 1e9f; if (!n.w.done()) n.m.teleport(n.w.path[n.w.i] + V3{0, 0, .05f}, n.m.yaw); }
		if (n.w.done()) { n.arrived = true; n.homeNode = nd; n.yaw = sp.yaw; n.wait = 0; n.act = sp.act == Act::Play ? Act::Play : Act::Walk; n.w.start({}); if (sp.act != Act::Play) { n.hasSeat = true; n.seated = false; n.seat = npcStand(sp); } }
		return;
	}
	n.wait += dt; n.in = {};
	if (n.hasSeat && !n.seated) { // die letzten Schritte zum Platz laufen, dann sanft einnehmen
		const float d = distXY(n.m.p, n.seat); if (d < .3f || n.wait > 6.f || (n.wait > .8f && len(flat(n.m.v)) < .15f)) { n.seated = true; n.enter = n.m.p; n.act = sp.act; n.wait = 0; } else { n.in.wish = norm(flat(n.seat - n.m.p)) * clampf(d * 1.5f, .3f, 1.f); n.in.walk = true; } return; }
	if (n.act == Act::Repair && n.wait > 40) { f.set("steg.schaden", 0); emit(EvKind::Toast, -1, n.m.p, "Aurel hat den Steg repariert."); }
	if (n.act == Act::Play && n.talk <= 0) { // Fangen: Ziele rund um den Platz
		if (n.w.done() || n.w.stuck > 1.2f) { Rng r(uint32_t(time * 97) + uint32_t(n.style) * 31); const float a = r.range(0, kTau), d = r.range(1.6f, 4.2f); V3 t = sp.off + yawDir(a) * d; t.z = bergInnen(sp.off) ? bodenBei(world, t) : world.terrain.height(t.x, t.y); n.w.start({t}); } n.in = n.w.drive(n.m, dt, true); n.in.wish *= .85f; Rng r(uint32_t(time * 60) + n.style); if (r.f() < .006f && n.m.grounded()) n.in.jump = n.in.jumpHeld = true; if (n.w.failed) n.w.start({}); }
}
void Game::tickNpcs(float dt) {
	const MoveEnv e = env();
	for (Npc& n : npcs) {
		if (!npcHere(n)) continue; n.talk = std::max(0.f, n.talk - dt); n.react = std::max(0.f, n.react - dt); if (authority && !mod.saga.holds(n.name) && !mod.film.spielt(n.name) && !mod.grube.haelt(n.name)) npcSchedule(n, dt); n.looking = false; float bd = mod.saga.holds(n.name) ? 7.f : 4.2f; for (const Player& p : players) if (p.used) { const float d = dist(p.m.p, n.m.p); if (d < bd) { bd = d; n.looking = true; n.lookAt = p.m.p + V3{0, 0, 1.5f}; } } if (!n.looking && (parcel.who >= 0 || n.name == "Nilo" || n.name == "Fenja") && parcelThere() && distXY(parcel.p, n.m.p) < 30 && world.shelter(n.m.p + V3{0, 0, 1}) < .5f) { n.looking = true; n.lookAt = parcel.p; } if (realmAt(n.m.p) == Realm::Valley && story.answer > kAnswer.fourth && story.answer < kAnswer.end - 2) { n.looking = true; n.lookAt = story.answer < kAnswer.fifth + .5f ? kSkyLook : kLedge + V3{0, 0, 8}; } if (n.act == Act::Sleep) n.looking = false; if (n.react > 2.6f) { n.looking = true; n.lookAt = kMill + V3{1.f, -2.3f, kMillF2 + 1.8f}; } mod.film.richten(*this, n);
		if (!authority) continue; // Gast: Lage kommt vom Gastgeber
		if ((n.arrived && n.hasSeat && n.seated) || n.leaving) { n.m.v = {}; n.m.p += clampLen((n.leaving ? n.enter : n.seat) - n.m.p, 1.5f * dt); float ty = n.leaving ? yawOf(n.enter - n.m.p) : n.yaw; if (n.talk > 0 && n.looking && n.shown() == Act::Talk) ty = yawOf(n.lookAt - n.m.p); n.m.yaw = wrapPi(n.m.yaw + wrapPi(ty - n.m.yaw) * (1 - std::exp(-6 * dt))); n.m.mode = Move::Ground; n.m.groundN = {0, 0, 1}; n.m.groundZ = n.m.p.z; }
		else { if (n.talk > 0) { n.in = {}; } n.m.tick(dt, n.in, e); n.m.events.clear(); n.m.stamina = 1; if (n.talk > 0 && n.looking) n.m.yaw = wrapPi(n.m.yaw + wrapPi(yawOf(n.lookAt - n.m.p) - n.m.yaw) * (1 - std::exp(-6 * dt))); }
	}
}

// ------------------------------------------------------------------ Tueren
void Game::tickDoors(float dt) {
	for (size_t i = 0; i < doorOpen.size(); ++i) {
		const Door& d = world.doors[i]; bool near = false; for (const Npc& n : npcs) if (n.act == Act::Walk && npcHere(n) && std::fabs(n.m.p.z - (d.center.z - 1.05f)) < 1.2f && distXY(n.m.p, d.center) < 1.5f) near = true;
		const float t = doorWant[i] || near ? 1.f : 0.f; const float o = doorOpen[i]; if (o == t) continue; const float nx = t > o ? std::min(t, o + dt * 2.6f) : std::max(t, o - dt * 2.1f); if (nx < o) { bool blocked = false; for (const Player& p : players) if (p.used && std::fabs(p.m.p.z - (d.center.z - 1.05f)) < 1.5f && distXY(p.m.p, d.center) < .62f) blocked = true; if (blocked) continue; }
		if (o == 0) emit(EvKind::Sound, -1, d.center, "tuer.auf"); if (nx == 0) emit(EvKind::Sound, -1, d.center, "tuer.zu"); doorOpen[i] = nx; boxesDirty = true;
	}
}
void Game::syncUpdrafts() {
	updrafts.clear(); const bool perm = f.has("aufwind.dauerhaft"); updrafts.push_back({"glocke", kUpA, kUpB, 7, 13, perm || std::fmod(float(time), 60.f) < 40.f || (kiteT >= 0 && kiteT < 60)}); updrafts.push_back({"wasserfall", {84.f, -11.f, 23.f}, {93.f, -14.f, 66.f}, 4.5f, 6.5f, true}); updrafts.push_back({"see", {168.f, 60.f, 74.f}, {212.f, 88.f, 158.f}, 6.f, 9.f, true});
	updrafts.push_back({"nord", {-20.f, 118.f, 46.f}, {-66.f, 188.f, 112.f}, 7.f, 9.f, true}); updrafts.push_back({"sued", {-30.f, -95.f, 42.f}, {-80.f, -182.f, 106.f}, 7.f, 9.f, true});
	updrafts.push_back({"schacht", kShaftC, {kShaftC.x, kShaftC.y, kShaftTop + 10.f}, 6.6f, 9.f, f.has("stollen.schieber"), 2.35f}); updrafts.push_back({"kranz", kTenne - V3{0, 0, .3f}, kTenne + V3{0, 0, kKranzLift}, 5.6f, 8.f, f.has("a.segelkranz"), 2.1f});
	for (Updraft& u : updrafts) if (u.swirl <= 0) for (V3* q : {&u.a, &u.b}) q->z = std::max(q->z, world.terrain.height(q->x, q->y) + 1.f);
	skyDrafts(f, updrafts); deepDrafts(f, updrafts); taleDrafts(f, world, updrafts); samenDrafts(f, world, updrafts); mod.turm.drafts(updrafts); mod.fernland.drafts(*this, updrafts); hamletDrafts(updrafts);
}

// ------------------------------------------------------------------ Produktion
void Game::tickProduction(float dt) {
	windmillV = damp(windmillV, f.has("a.windrad") ? .35f + .8f * wind.gust({3.f, 37.f}) * wind.strength : 0.f, .25f, dt); windmill += windmillV * dt * 2.f; produce(dt * hoursPerSec, false);
}
// Eine Zeitspanne in Spielstunden, hoechstens eine Viertelstunde. Beim Schlafen laeuft sie in Schritten durch.
void Game::produce(float dh, bool skip) {
	const float grow = .035f + .05f * std::max(rain, wet > .6f ? .5f : 0.f) + (f.has("a.windrad") ? .05f * sat(std::fabs(windmillV)) : 0.f) + (f.has("a.tonrohr") ? .04f : 0.f); f.set("feld", sat(f.get("feld") + dh * grow)); tickCraft(dh, skip); craftWork(dh, skip); aditWork(dh, skip); mod.each([&](auto& m) { m.hours(*this, dh, skip); });
	prodT += dh; if (prodT < 1.f) return; prodT -= 1.f; const bool work = hour > 7 && hour < 18; if (work && f.get("bretter.vorrat") < 8) f.add("bretter.vorrat", 1); if (int(hour) % 3 == 0 && f.get("flachs.vorrat") < 8) f.add("flachs.vorrat", 1);
	if (f.has("a.lehrling") && hour > 9 && hour < 17 && int(hour) % 2 == 0 && water.running()) { if (act(-1, "segeltuch.weben") && !skip) emit(EvKind::Sound, -1, kMill, "fertig"); }
	if (f.has("a.seile") && hour > 13.5f && hour < 16.5f && f.get("garn") >= 4 && storeUsed(f) <= storeCap(f) && act(-1, "seil.schlagen") && !skip) emit(EvKind::Sound, -1, kCrankC, "fertig"); // Aurel an der Kurbel, zwei Rollen bleiben immer liegen
}

// ------------------------------------------------------------------ Gondel
// An beiden Stationen dreht sich der Einstieg zur Plattform: im Dorf nach Norden, am Turm zur Galerie.
Xf Game::gondolaPose(int i) const { const float t = i ? 1.f - gondola : gondola, side = f.has("a.gondel2") ? (i ? -1.f : 1.f) : 0.f; const V3 p = gondelLine(t, side); const float way = yawOf(gondelLine(1) - gondelLine(0)), yaw = mix(mix(0.f, way, smooth(.012f, .05f, t)), -kPi * .5f, smooth(.95f, .988f, t)); const float sway = std::sin(float(time) * 1.1f + float(i)) * .03f * (gondolaWait > 0 ? .1f : 1.f); return {p - V3{0, 0, kGondelHang}, qYaw(yaw) * qRoll(sway)}; }
void Game::tickGondola(float dt) {
	if (!f.has("a.gondel")) return; const int cars = f.has("a.gondel2") ? 2 : 1; const Xf a0[2] = {gondolaPose(0), gondolaPose(1)}; const Xf& a = a0[0]; if (gondolaWait > 0) { gondolaWait -= dt; if (gondolaWait <= 0) emit(EvKind::Sound, -1, a.p, "gondel.los"); }
	else { const float v = .017f * smooth(0, .06f, gondola + .012f) * smooth(0, .06f, 1.012f - gondola); gondola = sat(gondola + float(gondolaDir) * v * dt); if ((gondolaDir > 0 && gondola >= 1) || (gondolaDir < 0 && gondola <= 0)) { gondolaDir = -gondolaDir; gondolaWait = f.has("a.gondel2") ? 7.f : 14.f; emit(EvKind::Sound, -1, a.p, "gondel.halt"); if (gondolaDir < 0) f.add("fracht.turm", f.has("a.seile") ? 2.f : 1.f); } }
	for (int i = 0; i < cars; ++i) { const Xf b = gondolaPose(i); for (Player& p : players) if (p.used && gondolaHolds(a0[i], p.m.p)) p.m.ride(a0[i], b); } boxesDirty = true;
}

// ------------------------------------------------------------------ Drachen
bool Game::kiteVisible() const { return !f.has("drachen.geloest") || kiteT >= 0 || kiteTale(); }
Xf Game::kitePose() const {
	if (kiteTale()) return kiteTalePose(); const float t = float(time); auto sway = [&](float a) { return qYaw(std::sin(t * 1.3f) * .25f * a) * qRoll(std::sin(t * 2.1f + 1) * .35f * a); };
	if (kiteT >= 0) { // steigt vom Dach und zeichnet den Aufwind nach
		const V3 r = kMill + V3{2.4f, -2.f, 12.5f}; const float s = kiteT < 6 ? 0.f : sat((kiteT - 6) / 26.f); const V3 u0 = kUpA + V3{4, -3, 16}; V3 p = kiteT < 6 ? mix(r, u0, smooth(0, 1, kiteT / 6)) + V3{0, 0, std::sin(kiteT / 6 * kPi) * 4} : mix(u0, kUpB, s); const float a = kiteT * 1.4f; if (kiteT > 6) p += V3{std::cos(a) * 3.f, std::sin(a) * 3.f, std::sin(a * .7f) * 1.5f}; return {p, lookQuat(norm(kUpB - kUpA), {0, 0, 1}) * qPitch(.5f) * sway(1)}; }
	if (intro && introT < 5.6f) { // Vorspann: Boee reisst ihn von der Laerche, er streicht nah an der Kamera vorbei und verschwindet hinter dem Wasserfall
		const V3 a = kKiteTree + V3{0, 0, 15.f}; if (introT < .9f) return {a + V3{std::sin(t * 17) * .06f, 0, std::sin(t * 13) * .05f}, qYaw(.4f) * qPitch(.9f + .3f * std::sin(t * 9)) * sway(1)};
		const V3 b = introEye(2.1f), w = norm(V3{95, -8, 46} - b), n = b + w * 2.3f + V3{-.1f, -.55f, .35f}; if (introT < 2.1f) { const float u = (introT - .9f) / 1.2f, e = u * (.45f + .55f * u); const V3 c = b + V3{-4.f, -6.5f, 3.4f}; return {mix(mix(a, c, e), mix(c, n, e), e), qYaw(.4f - 1.2f * e) * qPitch(.9f - .5f * e) * qRoll(std::sin(u * 9) * .7f)}; }
		const float u = sat((introT - 2.1f) / 2.5f), e = u * (.35f + .65f * u); const V3 p1 = n + w * 17.f + V3{0, 0, 6}, p2{76.f, -6.f, 50.f}, p3 = kLedge + V3{-4.f, -3.f, 9.f}; const V3 q = mix(mix(mix(n, p1, e), mix(p1, p2, e), e), mix(mix(p1, p2, e), mix(p2, p3, e), e), e); return {q + V3{0, std::sin(u * 12) * 1.1f, std::sin(u * 10) * .8f} * smooth(0, .25f, u), qYaw(-.8f + .95f * smooth(0, .3f, u)) * qPitch(.4f + .4f * std::sin(u * 9)) * qRoll(std::sin(u * 12) * 1.1f)}; }
	return {kKiteGrotto, qYaw(1.2f) * qPitch(1.15f) * qRoll(.35f + .08f * std::sin(t * 2.3f))};
}

// ------------------------------------------------------------------ Handlungen
bool Game::act(int pl, const char* id, int arg) {
	const QuestAct* a = questAct(id); if (!a) return false; if (std::string(id) == "bespannung.weben" || std::string(id) == "segeltuch.weben" || std::string(id) == "garn.spinnen") if (!water.running()) { if (pl >= 0) emit(EvKind::Toast, pl, {}, loomTurns(f) ? "Das Wasser ist noch unterwegs. Das Rad läuft gleich an." : a->why(f) ? a->why(f) : ""); return false; }
	if (!a->can(f)) { const char* w = a->why(f); if (w && pl >= 0) emit(EvKind::Toast, pl, {}, w); return false; } a->apply(f, arg); return true;
}
bool Game::buy(int pl, const std::string& id) { for (const UpgradeDef& u : upgradeDefs()) if (id == u.id) { std::string why; if (!upgradeCan(f, u, &why)) { emit(EvKind::Toast, pl, {}, why); return false; } if (id == "a.wurfbahn") for (const Annex& a : annexes) if (distXY(a.p, wheelPose(world, 0).p) < 6 || distXY(a.p, (wheelPose(world, 0).p + throwStand()) * .5f) < 5) { emit(EvKind::Toast, pl, {}, "Ein Anbau steht dort, wo das Scheibenrad hinkommt. Räume ihn zuerst ab."); return false; } if (id == "a.badehaus") for (const Annex& a : annexes) if (bathFoot(a.p.x, a.p.y, 3.6f)) { emit(EvKind::Toast, pl, {}, "Ein Anbau steht dort, wo das Badehaus hinkommt. Räume ihn zuerst ab."); return false; } upgradeBuy(f, u); if (id == "a.badehaus") f.set("bad.warm", kBathKeep); if (id == "a.lichtkrug") f.set("lichtkrug", 5); refresh(); emit(EvKind::Upgrade, -1, {}, u.name, u.text); return true; } return false; }

void Game::interacts(int pl, std::vector<Interact>& out) const {
	out.clear(); if (pl < 0 || pl >= int(players.size())) return; const Player& P = players[size_t(pl)]; const V3 pp = P.m.p + V3{0, 0, 1.f}; const bool reitet = P.m.mode == Move::Ride; // vom Sattel aus geht nur eines: absitzen
	auto add = [&](const std::string& id, std::string label, V3 p, float r = 1.7f, bool hold = false, float prio = 0, const char* why = nullptr) { if (dist(pp, p) < r + .6f && (!reitet || id == "greif.ab")) out.push_back({id, std::move(label), why ? why : "", p, r, hold, why == nullptr, prio}); };
	auto quest = [&](const char* id, const char* label, V3 p, float r = 1.7f, float prio = 0) { const QuestAct* a = questAct(id); if (a->can(f)) add(id, label, p, r, false, prio); else if (const char* w = a->why(f)) add(id, label, p, r, false, prio - .5f, w); };
	for (size_t i = 0; i < world.doors.size(); ++i) { const Door& d = world.doors[i]; const bool locked = d.id == "wohnhaus.tuer" && !f.has("eingeladen") && !doorWant[i]; add("tuer." + d.id, locked ? "Anklopfen" : doorWant[i] ? "Tür schliessen" : "Tür öffnen", d.center, 1.35f, false, -.2f); }
	for (const Npc& n : npcs) if (n.act != Act::Sleep && npcHere(n) && !mod.grube.haelt(n.name)) add("reden." + n.name, "Mit " + n.name + " sprechen", n.m.p + V3{0, 0, 1.f * n.height}, 1.9f, false, .15f);
	bathInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	regionInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	tossInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	craftInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); }, [&](const char* id, const char* l, V3 p, float r, float pr) { quest(id, l, p, r, pr); });
	taleInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	storyInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	nyxInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	aurInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	errandInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	groveInteracts(pl, [&](const char* id, const char* l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); });
	{ const ModAdd q = [&](const std::string& id, const std::string& l, V3 p, float r, bool h, float pr, const char* w) { add(id, l, p, r, h, pr, w); }; mod.each([&](const auto& m) { m.interacts(*this, pl, q); }); }
	if (!f.has("drachen.geloest")) add("drachen.loesen", "Drachenschnur lösen", kKiteGrotto, 1.9f, false, 1.f);
	for (int i = 0; i < kBanners; ++i) if (bannerUp(f, i)) add("fahne." + std::to_string(i), std::string("Banner: Muster «") + patternName((bannerPattern(f, i) + 1) % kPatterns) + "» aufziehen", bannerAt(world, i) + V3{0, 0, 1.2f}, 1.5f, false, -.1f);
	{ const float s = f.get("schuetz"); add("schuetz", s < 1.f && f.get("schuetz.zu") <= 0 ? "Schütz aufkurbeln (halten)" : "Schütz zukurbeln (halten)", {kSluice.x - .3f, kSluice.y + .3f, 28.95f}, 1.6f, true, .4f); }
	if (f.has("garn.rot") || f.has("bespannung.gewebt")) {} else add("garn.nehmen", "Rotes Garn nehmen", kStore + V3{-3.9f, -2.1f, 1.1f}, 1.7f, false, .6f);
	const V3 loom = kMill + V3{.8f, -.1f, kMillF2 + .9f}, bench = kMill + V3{-3.6f, -1.5f, kMillF2 + .9f};
	if (!f.has("bespannung.gewebt")) quest("bespannung.weben", "Rote Bespannung weben", loom, 1.9f, .8f); else quest("segeltuch.weben", "Segeltuch weben (2 Garn)", loom, 1.9f, .3f);
	if (!f.has("drachen.repariert")) quest("drachen.reparieren", "Drachen reparieren", bench, 1.8f, .8f); else { quest("segel.naehen", "Segel nähen (2 Segeltuch)", bench, 1.8f, .4f); }
	if (f.has("drachen.repariert")) quest("seil.schlagen", "Brückenseil schlagen", kMill + V3{-3.6f, -.2f, kMillF2 + .9f}, 1.4f, .2f);
	if (f.has("a.seile") && f.has("drachen.repariert")) quest("seil.schlagen", "Brückenseil schlagen (2 Garn)", kCrankC + V3{.2f, 0, -.2f}, 1.8f, .4f);
	quest("garn.spinnen", "Garn spinnen (1 Flachs)", kMill + V3{2.3f, -2.4f, 1.f}, 1.7f, .2f); quest("flachs.holen", "Flachsbündel nehmen", kStore + V3{.6f, -1.2f, 3.6f}, 2.1f, .2f); quest("flachs.ernten", "Flachs ernten", kField + V3{0, 0, .8f}, 3.4f, .1f); quest("bretter.nehmen", "Bretter nehmen", kCarp + V3{-3.2f, -1.2f, .95f}, 1.9f, .2f);
	if (f.has("drachen")) { const V3 r = P.m.p - kMill; if (r.z > kMillF3 + 1.2f && std::fabs(r.x) < 6.2f && std::fabs(r.y) < 5.2f && world.shelter(P.m.p + V3{0, 0, .3f}) < .7f) add("drachen.steigen", "Drachen steigen lassen", pp, 2.f, false, 2.f); }
	const V3 zug = kTower + V3{-.1f, 0, 5.2f}; if (!f.has("glockenseil.frei")) add("glockenseil.freilegen", "Verklemmtes Glockenseil freilegen", zug, 2.1f, false, .8f); else if (!f.has("zugband.repariert")) { if (f.has("stoffrest")) add("zugband.reparieren", "Zugband mit Stoffstreifen flicken", zug, 2.1f, false, .8f); else if (!f.has("zugband.gesehen")) add("zugband.ansehen", "Gerissenes Zugband ansehen", zug, 2.1f, false, .8f); }
	for (float z : {1.4f, 5.4f, 9.4f, 13.3f}) if (std::fabs(pp.z - kTower.z - z) < 1.6f && (z != 5.4f || f.has("zugband.repariert"))) quest("glocke.laeuten", f.has("glocke.1") ? "Glocke läuten" : "Am Glockenseil ziehen", kTower + V3{-.45f, 0, z}, 1.7f, .5f);
	if (dist(pp, kPeakN) < 16) { const Xf bed = clapperBed(); if (!f.has("kloeppel") && !f.has("glocke2.kloeppel")) add("kloeppel.nehmen", "Klöppel aus den Wurzeln heben", bed.p + V3{0, 0, .5f}, 1.9f, false, .8f); const V3 g = bellGrip(1, 0); if (!f.has("glocke2.kloeppel")) quest("kloeppel.haengen", "Klöppel einhängen", g, 1.9f, .8f); else quest("glocke2.laeuten", "Glocke läuten", g, 1.9f, .6f); }
	if (dist(pp, kPeakS) < 18) { for (int i = 0; i < 3; ++i) add("klang." + std::to_string(i), "Klangstein anschlagen", chimePos(i), 1.6f, false, .4f); for (int l = 0; l < 3; ++l) { const V3 g = bellGrip(2, l); if (std::fabs(pp.z - g.z) < 1.6f) quest("glocke3.laeuten", f.has("glocke.3") ? "Glocke läuten" : "Am Glockenseil ziehen", g, 1.6f, .3f); } }
	if (f.has("glocke.1") || f.has("glocke.2") || f.has("glocke.3")) for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) if (a != b && dist(pp, bandEnd(a)) < 14) { const char* w = bandWhy(a, b); if (w && !*w) continue; const BandPost q = bandPost(a, b); add("band.weben." + std::to_string(a) + std::to_string(b), f.has("himmelsband") ? "Himmelsband hierher umleiten" : "Das Himmelsband weben", q.base + q.dir() * .9f + V3{0, 0, 1.f}, 1.5f, false, .7f, w); }
	add("fernrohr", "Durch das Fernrohr schauen", kTower + V3{-3.75f, 3.45f, 13.4f}, 1.4f, false, .6f); add("ausbau", "Ausbaupläne", kCarp + V3{2.6f, .4f, .9f}, 1.8f, false, .1f);
	for (const Lore& l : lores()) { if ((f.has("a.seile") && std::string(l.id) == "bahn.alt") || (f.has("a.segelkranz") && std::string(l.id) == "tenne.alt") || (f.has("a.lockfeuer") && std::string(l.id) == "wache.alt")) continue; if (*l.learn && f.has("p." + P.id + ".kraft." + l.learn)) continue; if (std::string(l.learn) == "faden" && !f.has("glocke.1")) continue; add(l.id, l.label, l.p, 1.8f, false, *l.learn ? .9f : -.1f); }
	if (f.has("paket.zahl")) add("briefe", "Briefe aus der Ferne lesen", kLetters - V3{0, 0, .55f}, 2.f, false, -.1f);
	if (f.has("a.gondel")) for (float t : {0.f, 1.f}) add(t > 0 ? "gondel.ruf1" : "gondel.ruf0", "Gondel rufen", gondelLine(t) - V3{0, 0, kGondelHang - .9f}, 3.f, false, -.3f);
	if (f.has("a.lockfeuer") && lureWave() <= 0) add("lockfeuer", "Lockfeuer entzünden (1 Lichtsplitter)", kLure + V3{0, 0, 1.4f}, 2.1f, false, .6f, lureWhy());
	if (!f.has("p." + P.id + ".klinge")) add("klinge.nehmen", mod.waffen.arm(*this, pl) == Arm::Sword ? "Klinge der Nachtwache nehmen" : "Waffe der Nachtwache nehmen", bladeRack(int(size_t(pl) % 4)).p, 2.f, false, .7f);
	for (const Furn& q : furn) { if (q.kind == "bett") add("schlafen", "Bis zum Morgen ruhen", q.p + V3{0, 0, .6f}, 1.6f, false, .1f); if (q.kind == "lampe") add("licht." + std::to_string(q.id), f.has("licht.f" + std::to_string(q.id)) ? "Laterne löschen" : "Laterne anzünden", q.p + V3{0, 0, .4f}, 1.3f, false, .1f); }
}
const Interact* Game::best(int pl, std::vector<Interact>& buf) const {
	interacts(pl, buf); if (buf.empty()) return nullptr; const Player& P = players[size_t(pl)]; const V3 c = P.m.p + V3{0, 0, 1.1f}, fw = yawDir(P.m.yaw), aim = norm(flat(P.aim), fw); const Interact* b = nullptr; float bs = 1e9f;
	for (const Interact& i : buf) { const V3 d = i.p - c; const float D = len(d); if (D > i.r + .3f) continue; if (D > .9f && i.id.rfind("reden", 0) != 0 && i.id.rfind("tuer", 0) != 0) { const RayHit h = world.col.ray(c, d, D - .55f, true); if (h.hit) continue; } const V3 u = norm(flat(d), aim); const float s = D - i.prio - .7f * dot(u, aim) - .3f * dot(u, fw); if (s < bs) { bs = s; b = &i; } } return b;
}

void Game::useHold(int pl, const std::string& id, float dt) {
	if (id.rfind("spiegel.", 0) == 0 && id.size() == 9) { turnMirror(pl, std::clamp(id[8] - '0', 0, kMirrors - 1), dt); return; } if (id != "schuetz") return; const float dir = f.get("schuetz.zu") > 0 ? -1.f : 1.f; const float o = f.get("schuetz"), n = sat(o + dir * dt * .34f); if (n != o) { f.set("schuetz", n); f.set("schuetz.gedreht", 1); f.add("kurbel.winkel", dir * dt * 5.f); if (int(o * 14) != int(n * 14)) emit(EvKind::Sound, -1, {kSluice.x, kSluice.y + .3f, 28.95f}, "kurbel"); }
	if (n >= 1 && o < 1) emit(EvKind::Step, -1, kSluice, "Das Schütz ist offen", "Der rote Schwimmer zeigt dir, wohin das Wasser fliesst."); (void)pl;
}

float Game::holdShare(const std::string& id) const { if (id == "schuetz") { const float o = f.get("schuetz"); return f.get("schuetz.zu") > 0 ? 1 - o : o; } float k = -1; mod.each([&](const auto& m) { if (k < 0) k = m.heldShare(*this, id); }); return k < 0 ? -1.f : sat(k); }
bool Game::use(int pl, const std::string& id, int arg) {
	if (pl < 0 || pl >= int(players.size())) return false; Player& P = players[size_t(pl)]; auto snd = [&](const char* s, V3 p) { emit(EvKind::Sound, -1, p, s); };
	if (id.rfind("reise.", 0) == 0) { bool ok = false; regionUse(pl, id, P.m.p, ok); return ok; } // von der Karte aus
	std::vector<Interact> buf; interacts(pl, buf); const Interact* it = nullptr; for (const Interact& i : buf) if (i.id == id) it = &i; if (!it) return false; const V3 at = it->p; P.emote = 1.f; // nur, was wirklich in Reichweite ist
	if (!it->enabled) { emit(EvKind::Toast, pl, at, it->why); return false; }
	if (id.rfind("tuer.", 0) == 0) { const int d = doorIndex(id.substr(5)); if (d < 0) return false; if (world.doors[size_t(d)].id == "wohnhaus.tuer" && !f.has("eingeladen")) { snd("klopfen", at); f.set("eingeladen", 1); bool home = false; for (const Npc& n : npcs) if (n.name == "Mira" && dist(n.m.p, kHome) < 7) home = true; emit(EvKind::Dialog, pl, at, home ? "Mira" : "", home ? "Komm herein, es ist offen!" : "Niemand da. Unter dem Blumentopf liegt der Schlüssel, daran ein Zettel: «Für Gäste.»"); } doorWant[size_t(d)] = !doorWant[size_t(d)]; return true; }
	if (id.rfind("reden.", 0) == 0) { const int n = npcIndex(id.substr(6)); if (n < 0) return false; Npc& N = npcs[size_t(n)]; N.talk = 7.f; N.emote = 1; if (errandTalk(pl, N.name, N.m.p)) return true; for (const DialogLine& l : talk(f, N.name, hour, rain, water.running())) emit(EvKind::Dialog, pl, N.m.p, l.who, l.text); return true; }
	if (id == "schuetz") { const float s = f.get("schuetz"); f.set("schuetz.zu", s >= 1.f ? 1.f : s <= 0.f ? 0.f : f.get("schuetz.zu")); P.holdUse = true; P.holdId = id; return true; }
	if (id == "bespannung.weben" && arg < 0) { emit(EvKind::Pattern, pl, at, id); return true; }
	if (id == "glocke.laeuten") { const bool first = !f.has("glocke.1"); if (!act(pl, "glocke.laeuten")) return false; ringBell(0); snd("glocke1", bellPos(0)); if (first) { emit(EvKind::Step, -1, at, "Die erste Glocke läutet", "Ein dauerhafter Aufwind verbindet Turm und Dorf. Aus der Ferne antworten zwei Stimmen."); emit(EvKind::Effect, -1, kTower + V3{0, 0, 14}, "glocke"); } return true; }
	if (id.rfind("band.weben.", 0) == 0 && id.size() == 13) return weaveBand(pl, id[11] - '0', id[12] - '0');
	for (int b = 1; b < 3; ++b) if (id == (b == 1 ? "glocke2.laeuten" : "glocke3.laeuten")) { const char* k = b == 1 ? "glocke.2" : "glocke.3"; const bool first = !f.has(k); if (!act(pl, id.c_str())) return false; ringBell(b); snd(b == 1 ? "glocke2" : "glocke3", bellPos(b)); if (first) { emit(EvKind::Effect, -1, bellPos(b), "glocke"); const bool all = f.has("glocke.1") && f.has("glocke.2") && f.has("glocke.3"); emit(EvKind::Step, -1, at, b == 1 ? "Die Glocke der Nordkanzel" : "Die Glocke der Südkanzel", all ? "Drei Glocken, ein Klang. Das rote Band an deinem Handgelenk zieht zum nächsten Turm." : f.has("glocke.1") ? "Der erste Turm antwortet. Eine Stimme fehlt noch." : "Weit im Osten müsste eine dritte Stimme antworten. Der Turm dort schweigt."); } return true; }
	if (id.rfind("klang.", 0) == 0) { const int i = id[6] - '0'; const float was = f.get("klang"); if (!act(pl, id.c_str())) return false; static const char* tone[3] = {"klang.tief", "klang.mitte", "klang.hoch"}; snd(tone[std::clamp(i, 0, 2)], at); emit(EvKind::Effect, -1, at, "klang"); const float now = f.get("klang"); if (was >= 3) return true; if (now >= 3) { snd("seil", bellGrip(2, 2)); emit(EvKind::Step, -1, at, "Drei Steine, ein Akkord", "Über dir springt ein Riegel auf. Das Joch der Glocke ist frei."); } else emit(EvKind::Toast, pl, at, now > was ? (now < 2 ? "Der Ton bleibt in den Mauern stehen. Weiter oben summt etwas mit." : "Zwei Töne stehen im Turm. Der letzte fehlt ganz oben.") : was > 0 ? "Der Klang bricht ab. Von unten nach oben, sagt die Inschrift." : "Der Ton verklingt. Ihm fehlt ein Grund, auf dem er stehen kann."); return true; }
	if (id == "drachen.steigen") { if (!act(pl, "drachen.steigen")) return false; kiteT = 0; emit(EvKind::Step, -1, at, "Der Drachen steigt", "Er zeichnet einen verborgenen Aufwind nach. Folge ihm mit dem Gleiter."); snd("tuch", at); return true; }
	if (id == "klinge.nehmen") { f.set("p." + players[size_t(pl)].id + ".klinge", 1); players[size_t(pl)].fight.idle = 0; snd("klinge.ziehen", at); if (mod.waffen.arm(*this, pl) == Arm::Sword) emit(EvKind::Step, pl, at, "Eine Klinge der Nachtwache", "Leicht wie ein Lineal, und die Schneide hält das Licht fest. Nachts wirst du sie brauchen."); else emit(EvKind::Step, pl, at, "Eine Waffe der Nachtwache", "Sie liegt in der Hand, als hätte sie gewartet, und hält das Licht fest. Nachts wirst du sie brauchen."); return true; }
	if (id == "lockfeuer") { if (!lureStart(pl)) return false; snd("ofen.an", at); return true; }
	if (id == "fernrohr") { emit(EvKind::Telescope, pl, at, id); f.set("fernrohr", 1); return true; }
	if (id == "ausbau") { emit(EvKind::Pattern, pl, at, id); return true; }
	if (id == "schlafen") { if (mod.grund.ownAt(at, 1)) return mod.grund.rest(*this, pl, at); skipTo(6.6f); refresh(); emit(EvKind::Toast, -1, at, "Ein neuer Morgen in Lärchenfall."); return true; }
	if (id.rfind("fahne.", 0) == 0) { const int i = std::atoi(id.c_str() + 6), n = (bannerPattern(f, i) + 1) % kPatterns; f.set("fahne." + std::to_string(i), float(n + 1)); snd("tuch", at); emit(EvKind::Toast, pl, at, std::string("«") + patternName(n) + "» hängt jetzt " + bannerDef(i).where + "."); for (Npc& q : npcs) if (q.name == bannerDef(i).owner && npcHere(q) && dist(q.m.p, at) < 12) q.emote = 1; refresh(); return true; }
	if (bool ok = false; bathUse(pl, id, at, ok)) { refresh(); return ok; }
	if (bool ok = false; regionUse(pl, id, at, ok)) { refresh(); return ok; }
	if (bool ok = false; taleUse(pl, id, at, ok)) { refresh(); return ok; }
	if (bool ok = false; storyUse(pl, id, at, ok)) { refresh(); return ok; }
	if (bool ok = false; nyxUse(pl, id, at, ok)) { refresh(); return ok; }
	if (bool ok = false; aurUse(pl, id, at, ok)) { refresh(); return ok; }
	if (bool ok = false; errandUse(pl, id, at, ok)) return ok;
	if (bool ok = false; groveUse(pl, id, at, ok)) { refresh(); return ok; }
	if (bool ok = false; tossUse(pl, id, at, ok)) { refresh(); return ok; }
	{ bool mine = false, ok = false; mod.each([&](auto& m) { if (!mine) mine = m.use(*this, pl, id, arg, at, ok); }); if (mine) { if (ok && it->hold) { P.holdUse = true; P.holdId = id; } refresh(); return ok; } }
	if (id.rfind("licht.", 0) == 0) { const std::string k = "licht.f" + id.substr(6); f.set(k, f.has(k) ? 0.f : 1.f); refresh(); return true; }
	if (id.rfind("gondel.ruf", 0) == 0) { const float t = id.back() == '1' ? 1.f : 0.f; const bool two = f.has("a.gondel2"); bool rider = false; for (int i = 0; i < (two ? 2 : 1); ++i) { const Xf c = gondolaPose(i); for (const Player& q : players) rider |= q.used && gondolaHolds(c, q.m.p); } if (gondolaWait > 0 && (std::fabs(gondola - t) < .02f || (two && std::fabs(1 - gondola - t) < .02f))) { gondolaWait = std::min(gondolaWait, 5.f); emit(EvKind::Toast, pl, at, "Die Gondel fährt gleich ab. Steig ein."); } else if (two || (t > gondola) == (gondolaDir > 0)) { gondolaWait = 0; emit(EvKind::Toast, pl, at, "Die Gondel ist unterwegs."); } else if (rider) emit(EvKind::Toast, pl, at, "Es fährt gerade jemand mit. Danach kommt die Gondel zu dir."); else { gondolaDir = t > gondola ? 1 : -1; gondolaWait = 0; emit(EvKind::Toast, pl, at, "Die Gondel ist unterwegs."); } return true; }
	for (const Lore& l : lores()) if (id == l.id) { emit(EvKind::Dialog, pl, at, "", l.text); f.set(std::string("fund.") + l.id, 1); if (*l.learn) for (int k = 0; k < int(Power::Count); ++k) if (std::string(powerDef(Power(k)).key) == l.learn) learn(pl, Power(k)); return true; }
	if (id == "briefe") { const int n = int(f.get("paket.zahl")); snd("nehmen", at); for (int i = std::max(0, n - 3); i < n; ++i) emit(EvKind::Dialog, pl, at, "", std::string("Ein Brief ") + parcelGift(i).from + ": " + parcelGift(i).letter); return true; } // die letzten drei, der neueste zuletzt
	if (bool ok = false; craftUse(pl, id, at, ok)) { refresh(); return ok; }
	if (!act(pl, id.c_str(), arg)) return false; refresh();
	if (id == "drachen.loesen") { snd("tuch", at); emit(EvKind::Step, pl, at, "Yunas Drachen", "Der Querstab ist gebrochen, die Bespannung gerissen. Yuna weiss Rat."); }
	else if (id == "garn.nehmen") { snd("nehmen", at); emit(EvKind::Toast, pl, at, "Rolle rotes Garn eingesteckt."); }
	else if (id == "bespannung.weben") { snd("fertig", at); emit(EvKind::Step, pl, at, std::string("Muster «") + patternName(arg) + "»", "Die Bespannung ist fertig. Ein Streifen Stoff bleibt übrig, er wandert in deine Tasche."); const int y = npcIndex("Yuna"); if (y >= 0) { npcs[size_t(y)].react = 2.5f; npcs[size_t(y)].emote = 1; } }
	else if (id == "drachen.reparieren") { snd("knoten", at); emit(EvKind::Step, pl, at, "Der Drachen ist repariert", "Yuna spannt den Stoff, du verknotest die Schnur. Ab aufs Dach."); }
	else if (id == "glockenseil.freilegen") { snd("seil", at); emit(EvKind::Step, pl, at, "Das Glockenseil ist frei", f.has("stoffrest") ? "Das Zugband daneben ist gerissen. In deiner Tasche steckt ein Streifen roter Stoff." : "Das Zugband daneben ist gerissen, gewebt aus rotem Drachenstoff. In der Weberei steht ein Webstuhl."); f.set("zugband.gesehen", 1); }
	else if (id == "zugband.ansehen") emit(EvKind::Dialog, pl, at, "", "Altes Drachentuch, rot gewebt, sauber gerissen. Ein neuer Streifen aus der Weberei würde halten.");
	else if (id == "zugband.reparieren") { snd("knoten", at); emit(EvKind::Step, pl, at, "Das Zugband hält", "Jetzt greift das Seil. Läute die Glocke."); }
	else if (id == "kloeppel.nehmen") { snd("nehmen", at); emit(EvKind::Step, pl, at, "Der Klöppel", "Schwer wie ein Kind. Er gehört in die Glocke draussen am Ast, zwei Treppen höher."); }
	else if (id == "kloeppel.haengen") { snd("knoten", at); emit(EvKind::Step, pl, at, "Der Klöppel hängt", "Die Lärche knarrt, als hätte sie darauf gewartet. Zieh am Seil."); }
	else if (id == "segel.naehen") { snd("fertig", at); emit(EvKind::Step, pl, at, "Wetterfestes Segel", "Yuna streicht mit dem Daumen über den Saum. Es trägt."); }
	else { snd(id == "seil.schlagen" ? "seilzug" : "nehmen", at); if (id == "seil.schlagen" && dist(P.m.p, kWalkE) < 4) emit(EvKind::Effect, -1, kCrankC, "seilbahn"); emit(EvKind::Toast, pl, at, std::string(id == "garn.spinnen" ? "Leinengarn gesponnen" : id == "segeltuch.weben" ? "Eine Bahn Segeltuch gewebt" : id == "seil.schlagen" ? "Brückenseil geschlagen" : id == "bretter.nehmen" ? "Lärchenbretter genommen" : "Flachs eingelagert") + ". Lager " + std::to_string(storeUsed(f)) + "/" + std::to_string(storeCap(f)) + "."); }
	return true;
}

// ------------------------------------------------------------------ Kollision beweglicher Dinge
void Game::syncBoxes() {
	uint64_t wach = 0; for (const WardenFight& w : mod.hueter.fights) wach |= 1ull << (w.who & 63); if (wach != wacheHueter) { wacheHueter = wach; boxesDirty = true; }
	if (!boxesDirty) return; boxesDirty = false; auto& B = world.col.boxes; B.clear();
	for (size_t i = 0; i < world.doors.size(); ++i) { const Door& d = world.doors[i]; DynBox b; b.c = d.center; b.h = d.half; b.q = qYaw(d.yaw); b.on = doorOpen[i] < .3f; b.flags = kTriThin | kTriNoClimb; B.push_back(b); }
	for (const Root& r : roots) if (r.t > 2.2f) { const int N = 14; const bool wall = r.n.z < .45f; for (int i = 0; i < N; ++i) { const float t0 = float(i) / float(N), t1 = float(i + 1) / float(N); auto P = [&](float t) { V3 p = mix(r.a, r.b, t); if (!wall) p.z += std::sin(t * kPi) * dist(r.a, r.b) * .07f - .06f; return p; }; const V3 a = P(t0), b = P(t1); DynBox x; x.c = (a + b) * .5f; x.h = wall ? V3{len(b - a) * .5f, .42f, .1f} : V3{len(b - a) * .5f + .03f, .62f, .09f}; x.q = lookQuat(b - a, wall ? r.n : V3{0, 0, 1}); x.mat = uint8_t(Mat::Bark); x.flags = uint8_t((wall ? kTriLadder : kTriNone) | kTriMoving); B.push_back(x); } }
	for (const Ice& i : ice) { DynBox x; x.c = i.p - rot(i.q, V3{0, 0, .05f}); x.h = {i.r * .86f, i.r * .86f, .06f}; x.q = i.q; x.mat = uint8_t(Mat::Glass); x.flags = kTriNoClimb | kTriMoving; B.push_back(x); }
	for (const StoneUp& s : stones) { DynBox x; x.c = s.p + V3{0, 0, s.h * .5f - .4f}; x.h = {.95f, .95f, s.h * .5f + .4f}; x.q = qYaw(s.yaw); x.mat = uint8_t(Mat::Rock); x.flags = kTriMoving; B.push_back(x); }
	bandBoxes(B); liftBoxes(*this, B); if (kilnHot(f)) { DynBox x; x.c = kKiln + V3{0, -2.13f, 1.05f}; x.h = {.68f, .07f, 1.05f}; x.mat = uint8_t(Mat::Stone); x.flags = kTriNoClimb; B.push_back(x); } // Setztuer zu, solange es drinnen heiss ist
	aditBoxes(B); if (hallNear) nyxBoxes(nyx, time, B); if (crownNear) aurBoxes(aur, time, B); mod.each([&](const auto& m) { m.boxes(*this, B); });
	if (f.has("a.gondel")) for (int i = 0; i < (f.has("a.gondel2") ? 2 : 1); ++i) { const Xf g = gondolaPose(i); auto box = [&](V3 c, V3 h) { DynBox x; x.c = g.at(c); x.h = h; x.q = g.q; x.mat = uint8_t(Mat::Floor); x.flags = kTriThin | kTriNoClimb | kTriMoving; B.push_back(x); }; box({0, 0, -.06f}, {1.45f, .95f, .06f}); box({1.42f, 0, .45f}, {.04f, .95f, .45f}); box({-1.42f, 0, .45f}, {.04f, .95f, .45f}); box({0, -.92f, .45f}, {1.45f, .04f, .45f}); for (float x : {-1.03f, 1.03f}) box({x, .92f, .45f}, {.38f, .04f, .45f}); }
}

// ------------------------------------------------------------------ Takt
void Game::tick(float dt) {
	dt = std::min(dt, .1f); tickFern(dt); time += dt; hour += dt * hoursPerSec; if (hour >= 24) { hour -= 24; day += 1; } if (intro) { const float o = introT; introT += dt; if (introT > 6) intro = false; if (o < 4.5f && introT >= 4.5f && authority && !players.empty()) { const int y = npcIndex("Yuna"); if (y >= 0) { Npc& N = npcs[size_t(y)]; N.talk = 6; N.emote = 1; for (const DialogLine& l : talk(f, N.name, hour, rain, water.running())) emit(EvKind::Dialog, 0, players[0].m.p, l.who, l.text); } } } if (kiteT >= 0) { kiteT += dt; if (kiteT > 60) kiteT = -1; }
	for (int b = 0; b < 3; ++b) { bellT[b] += dt; bellSwing[b] = damp(bellSwing[b], 0, .16f, dt); } tickWeather(dt); tickWater(dt); tickDoors(dt); tickGondola(dt); tickBand(dt); liftTick(*this, dt); hookTick(); syncUpdrafts(); tickPowers(dt); tickAdit(dt); tickParcel(dt); tickStory(dt); tickTale(dt); tickGrove(dt); tickFauna(dt); if (authority) { tickFolk(); errandTick(); }
	bool phase = false; for (Annex& a : annexes) { const float o = a.t; a.t += dt; for (float x : {kPhaseBase, kPhaseFrame, kPhaseDone}) if (o < x && a.t >= x) { phase = true; emit(EvKind::Sound, -1, a.p, "bau"); if (x == kPhaseDone) { f.set("gebaut", 1); if (a.variant >= kAnnexFirstHome) emit(EvKind::Step, -1, a.p, "Das Haus steht", "Eingerichtet ist es schon. Jetzt fehlen nur noch Leute."); else emit(EvKind::Step, -1, a.p, "Dein Anbau steht", "Einrichten: Baumodus öffnen und Möbel wählen."); } } }
	if (phase) rebuild(); if (authority) tickProduction(dt); if (!phase) refresh(); syncBoxes(); tickNpcs(dt); const MoveEnv all = env();
	mod.each([&](auto& m) { m.tick(*this, dt); }); tickBoss(dt); tickAurelion(dt); tickFight(dt); tickToss(dt); tickBath(dt); tickRegions(dt);
	for (size_t i = 0; i < players.size(); ++i) { Player& p = players[i]; if (!p.used || !fernDa(p.m.p)) continue; p.emote = std::max(0.f, p.emote - dt * 1.4f); if (p.holdUse && p.holdId != "schuetz" && p.holdId.rfind("spiegel.", 0) != 0) { bool on = false; mod.each([&](auto& m) { if (!on) on = m.hold(*this, int(i), p.holdId, dt); }); p.holdUse = on; } else if (p.holdUse) { const bool mir = p.holdId.rfind("spiegel.", 0) == 0; const V3 hp = mir ? mirrorDef(p.holdId.back() - '0').c - V3{0, 0, 2.f} : V3{kSluice.x - .3f, kSluice.y + .3f, 28.f}; if (dist(p.m.p, hp) > (mir ? kMirrorHold : 3.f)) p.holdUse = false; else useHold(int(i), p.holdId, dt); } if (p.ready) { MoveInput q = p.in; const FightState& F = p.fight; if (F.down > 0) q = {}; else if (F.busy()) { q.wish = {}; q.sprint = false; if (F.t < strikeDef(F.cur).windup + strikeDef(F.cur).active) q.jump = false; } else if (F.charge > .15f) { q.wish *= .42f; q.sprint = false; } const V3 from = p.m.p; MoveEnv e = all; { const Gabe& ga = gabe(*this, int(i)); e.ease *= ga.ease; e.sail += ga.sail; } if (warmth(int(i)) > 0) { e.ease = std::min(e.ease, .6f); e.wet = 0; } p.m.tick(dt, q, e); if (sqr(p.m.p.x) + sqr(p.m.p.y) > sqr(280.f)) regionHold(int(i), from, dt); mod.greif.grenzen(*this, int(i), from, dt); mod.turm.druck(*this, int(i), dt); mod.fernland.druck(*this, int(i), dt); } if (!f.has("grotte.betreten") && p.m.p.x > 100 && p.m.p.x < 126 && std::fabs(p.m.p.y - 4) < 14 && p.m.p.z > 26 && p.m.p.z < 34) { f.set("grotte.betreten", 1); emit(EvKind::Step, int(i), p.m.p, "Hinter dem Wasserfall", "Eine einzelne Saite klingt im Luftzug."); } for (int b = 1; b < 3; ++b) { const char* k = b == 1 ? "nord.betreten" : "sued.betreten"; if (!f.has(k) && dist(p.m.p, (b == 1 ? kPeakN : kPeakS) + V3{0, 0, 5}) < 11) { f.set(k, 1); emit(EvKind::Step, int(i), p.m.p, b == 1 ? "Der Lärchenturm" : "Der Klangturm", b == 1 ? "Jemand hat ein Haus um einen Baum gebaut. Oder der Baum hat es zugelassen." : "Der Stein ist warm, und wenn der Wind dreht, summt er."); } } if (!f.has("turm.betreten") && dist(p.m.p, kTower + V3{0, 0, 6}) < 9) { f.set("turm.betreten", 1); emit(EvKind::Step, int(i), p.m.p, "Der erste Glockenturm", f.has("drachen.gestiegen") ? "Der Aufwind hat dich getragen." : "Du bist früher hier, als irgendwer erwartet hätte."); } }
	mod.greif.mitreiter(*this, dt);
	if (authority) tickRides(dt); const QuestStep q = questStep(f); if (lastStep != q.id) lastStep = q.id;
}

} // namespace aether
