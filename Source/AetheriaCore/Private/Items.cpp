#include "Aether/Berg.h"
#include "Aether/Items.h"
#include "Aether/Game.h"
#include "Aether/Hero.h"
#include "Aether/Heroes.h"
#include "Zeile.h"
#include <algorithm>
#include <cstring>

namespace aether {
template <class E> static size_t ix(E e) { return size_t(e) < size_t(E::Count) ? size_t(e) : 0; }
const char* rarityName(Rarity r) { static const char* n[] = {"Schlicht", "Solide", "Selten", "Kostbar", "Sagenhaft", "Himmelsgewebt"}; return n[ix(r)]; }
Col rarityCol(Rarity r) { static const Col c[] = {hex(0xb9b3a6), hex(0x6fae6a), hex(0x5a9fd8), hex(0xa779d6), hex(0xf0b548), hex(0xe9f2ee)}; return c[ix(r)]; }
const char* slotName(GearSlot s) { static const char* n[] = {"Erste Waffe", "Zweite Waffe", "Kopf", "Brust", "Hände", "Beine", "Erster Talisman", "Zweiter Talisman"}; return n[ix(s)]; }
const char* slotKey(GearSlot s) { static const char* n[] = {"waffe1", "waffe2", "kopf", "brust", "haende", "beine", "talisman1", "talisman2"}; return n[ix(s)]; }
const char* boonName(Boon b) { static const char* n[] = {"Schaden", "Leben", "Ausdauer", "Glück", "Funken", "Erfahrung", "Volltreffer", "Schutz"}; return n[ix(b)]; }
static const char* boonKey(Boon b) { static const char* n[] = {"schaden", "leben", "ausdauer", "glueck", "funken", "erfahrung", "volltreffer", "schutz"}; return n[ix(b)]; }
float boonBase(Boon b) { static const float k[] = {.06f, .06f, .10f, .05f, .12f, .08f, .14f, .05f}; return k[ix(b)]; }
const char* armName(Arm a) { static const char* n[] = {"Schwert", "Zweihänder", "Doppelklingen", "Speer", "Hammer", "Bogen", "Stab", "Sense", "Streitaxt", "Mondringe", "Armbrust", "Klauen", "Kettensichel", "Schwert und Schild"}; static_assert(std::size(n) == size_t(Arm::Count)); return n[ix(a)]; }
const char* armKey(Arm a) { static const char* n[] = {"sword", "great", "twin", "spear", "hammer", "bow", "staff", "scythe", "axe", "rings", "crossbow", "claws", "chain", "shield"}; static_assert(std::size(n) == size_t(Arm::Count)); return n[ix(a)]; }

const std::vector<SetDef>& setDefs() {
	static const std::vector<SetDef> d = {
		{"wander", "Wanderleder", 1, "", Boon::Wind, .08f, Boon::Lore, .08f}, {"saeumer", "Säumerkette", 8, "mahlgast", Boon::Guard, .05f, Boon::Life, .08f}, {"loden", "Nebelloden", 11, "", Boon::Life, .06f, Boon::Wind, .14f},
		{"stein", "Steinplatte", 14, "", Boon::Guard, .07f, Boon::Guard, .08f}, {"tang", "Tangpanzer", 17, "glimmrachen", Boon::Life, .07f, Boon::Guard, .08f}, {"falter", "Falterseide", 18, "", Boon::Luck, .06f, Boon::Crit, .22f},
		{"gras", "Grasläufer", 21, "halmar", Boon::Wind, .14f, Boon::Might, .08f}, {"dorn", "Dornenkleid", 27, "ysra", Boon::Might, .06f, Boon::Crit, .24f}, {"nacht", "Nachtstahl", 31, "nyxar", Boon::Might, .07f, Boon::Life, .12f},
		{"garten", "Gärtnerornat", 32, "", Boon::Lore, .12f, Boon::Sparks, .25f}, {"sonne", "Sonnenplatte", 34, "aurelion", Boon::Guard, .08f, Boon::Might, .12f},
		{"wal", "Walbein", 38, "rippmeister", Boon::Guard, .09f, Boon::Wind, .18f}, {"scherbe", "Scherbenkleid", 39, "skerrin", Boon::Crit, .20f, Boon::Luck, .12f},
		{"firn", "Firnpelz", 45, "firnvater", Boon::Life, .10f, Boon::Guard, .12f}, {"schlacke", "Schlackenpanzer", 53, "vharok", Boon::Guard, .10f, Boon::Might, .14f},
		{"tinte", "Tintenrobe", 58, "tintenmaul", Boon::Lore, .16f, Boon::Crit, .30f}, {"stunde", "Stundenrobe", 60, "orun", Boon::Wind, .20f, Boon::Crit, .32f},
		{"sturm", "Sturmgefieder", 64, "kaelis", Boon::Might, .10f, Boon::Wind, .26f}, {"kristall", "Kristallpanzer", 69, "prismahydra", Boon::Guard, .12f, Boon::Life, .16f}, {"koenig", "Königswehr", 74, "koenig", Boon::Life, .13f, Boon::Might, .16f},
		{"spiegel", "Spiegelkleid", 78, "doppel", Boon::Crit, .30f, Boon::Luck, .18f}, {"finster", "Kleid der Finsternis", 81, "eclipse", Boon::Might, .14f, Boon::Crit, .42f},
		{"mond", "Mondstein", 83, "hungermond", Boon::Guard, .14f, Boon::Wind, .30f}, {"urgewebe", "Urgewebe", 84, "riss", Boon::Life, .15f, Boon::Might, .18f},
		{"motte", "Mondmottenkleid", 92, "velune", Boon::Might, .15f, Boon::Crit, .44f}, {"glocke", "Wehr der Glockentiefe", 96, "ormund", Boon::Guard, .15f, Boon::Life, .20f}, {"krone", "Krone des Waldträgers", 100, "eldorn", Boon::Life, .17f, Boon::Might, .22f}}; return d;
}
const std::vector<RelicDef>& relicDefs() {
	static const std::vector<RelicDef> d = {
		{"mahlgast", Arm::Hammer, "Läuferstein", "Mahlgang", "Ein Mühlstein rollt voraus und mahlt, was in seiner Spur steht, dann kippt er und schlägt auf.", {0xe8b45a, 0xfff0c8, 0x8c9aa0, 0x2c2620}}, {"saeumer", Arm::Spear, "Letzter Saumstab", "Laternenweg", "Sechs Laternen gehen entlang deines Wegs an und bleiben hängen; wer eine berührt, wird getroffen und festgehalten.", {0xffe6a8, 0xffffff, 0x6a8a8a, 0x101818}}, {"eldorn", Arm::Great, "Kernholz", "Drei Jahreszeiten", "Ein Hain wächst aus dem Boden: Er hält mit Wurzeln fest, brennt und zerspringt zuletzt im Frost.", {0xf0a070, 0xfff0d8, 0x7fae5a, 0x1c120c}}, {"velune", Arm::Bow, "Nachtschwinge", "Lichtraub", "Eine Schwinge aus Nacht zieht durch die Reihe; jedes Licht, das sie stiehlt, kehrt als Glanz zu dir zurück.", {0xc86cf0, 0xfff4d6, 0x5a3aa8, 0x0c0818}}, {"heimweh", Arm::Hammer, "Türklopfer", "Heimkehr", "Ein Haus aus Licht fällt auf das Ziel, hält fest, wer darin steht, und schlägt dann die Tür zu.", {0xffbe5c, 0xfff2d0, 0x7a5a3c, 0x1a120c}}, {"ormund", Arm::Hammer, "Klöppel der Ebbe", "Ebbe und Flut", "Erst zieht die Ebbe alles zu dir heran, dann schlägt die Glocke und die Flut wirft es wieder hinaus.", {0x5fd0a8, 0xe8fff4, 0xc89a50, 0x0c2420}},
		{"glimmrachen", Arm::Twin, "Laternenzähne", "Tiefenlicht", "Das Laternenlicht lockt Gegner in seinen Kreis, dann schnappt der Rachen zweimal zu.", {0x3fe0c0, 0xdffff2, 0x2a5fd0, 0x081a22}}, {"thalassa", Arm::Spear, "Gezeitendorn", "Springflut", "Eine Welle läuft hinaus und reisst mit, dann zieht die Ebbe alles zurück vor deine Füsse.", {0x38c8d8, 0xe6feff, 0x1a6aa8, 0x0c2836}}, {"halmar", Arm::Spear, "Halmbrecher", "Halmschneise", "Halme aus Wind schiessen der Reihe nach aus dem Boden, am Ende der Schneise bricht die Bö.", {0xb9e05a, 0xf6ffcc, 0x6fb8e8, 0x26301a}}, {"hortulan", Arm::Hammer, "Kornmass", "Dreifacher Zehnt", "Drei Kornsäcke fliegen im Bogen und platzen dort, wohin du zielst.", {0xc23a6e, 0xffdce8, 0xa8b0b4, 0x260c16}}, {"strohkoenig", Arm::Scythe, "Letzte Garbe", "Krähenmantel", "Dein Mantel springt auf, sieben Krähen suchen ihre Ziele; dann sammelt er sich als Halmwirbel um dich und schlägt zu.", {0xf3e7b3, 0xffffff, 0x3a3f66, 0x0a0a10}}, {"unk", Arm::Staff, "Teichlaterne", "Laternenteich", "Unter dem Ziel breitet sich ein Teich aus, der festhält und zehrt, bis seine Laternen platzen.", {0xffa24a, 0xfff0cf, 0x5a9f4a, 0x14200f}},
		{"hecke", Arm::Twin, "Gärtnerscheren", "Kahlschnitt", "Zwei Scherenblätter schliessen sich vor dir, und wo sie sich treffen, fällt der Schnitt.", {0x58c878, 0xe8ffe6, 0xc8ccd2, 0x10241a}}, {"ysra", Arm::Staff, "Mutterranke", "Rosenkessel", "Unter jedem Gegner in der Nähe bricht eine Ranke auf, hält ihn fest und blüht dann auf.", {0xff8fb8, 0xffe9f1, 0x4fae5a, 0x2a0f1c}}, {"nyxar", Arm::Scythe, "Kronenbruch", "Kronensturz", "Ein Zackenkranz bricht rings um dich aus dem Boden, zersplittert nach aussen und stürzt zur Mitte zurück.", {0x9a6cff, 0xeadcff, 0xd9a23a, 0x120a22}}, {"aurelion", Arm::Great, "Sonnenrad", "Sonnenwende", "Sechs Strahlen des Rades drehen sich um dich und treffen, wen sie überstreichen.", {0xffb42e, 0xfff3c4, 0xff9a2e, 0x3a2410}}, {"trommler", Arm::Hammer, "Donnerschlägel", "Zwei kurz, einer lang", "Drei Schläge laufen als Ringe von dir weg: zwei kurze, dann ein langer, der weit trägt.", {0x6f9cff, 0xf0f4ff, 0xc9a070, 0x161a24}}, {"siebenschnur", Arm::Bow, "Achte Schnur", "Drachensteigen", "Drei Papierdrachen steigen an ihren Schnüren hinaus, schneiden durch alles und werden wieder eingeholt.", {0x8fdcff, 0xfffaf0, 0x3a4270, 0x10121c}},
		{"skerrin", Arm::Bow, "Scherbenflug", "Der zweite Schlag", "Ein Pfeil aus Glas durchschlägt die Reihe, und wo er hinzeigte, stürzen einen Atemzug später die Scherben nach.", {0xd8c8ff, 0xffffff, 0x7fe0e8, 0x1c1830}}, {"reif", Arm::Twin, "Rauh und Reif", "Einer schlägt, einer wartet", "Vor dir bricht das Eis sofort auf, rings um dich erst, wenn niemand mehr damit rechnet.", {0xbfe8ff, 0xffffff, 0x4a7fd6, 0x0e1a2c}}, {"frostine", Arm::Sword, "Letzter Tanz", "Fünf Schritte auf Eis", "Fünf Schnitte zeichnen einen Stern um das Ziel, in seiner Mitte endet der Tanz mit einer Drehung.", {0xa0f0e0, 0xf4fffb, 0xe58fc0, 0x142028}}, {"firnvater", Arm::Great, "Gletscherzunge", "Kalbung", "Ein Eisblock bricht von der Klinge, gleitet durch alles hindurch und zerspringt am Ende.", {0x3f8fe0, 0xdaf2ff, 0x8a9aa8, 0x0c1826}}, {"schlacke", Arm::Hammer, "Schlackenfaust", "Abstich", "Der Schlag sticht den Boden an: Schlacke bricht auf und glüht weiter, wo du stehst.", {0xff8a1e, 0xffe2a0, 0x5a5560, 0x1a1414}}, {"aschenbraut", Arm::Scythe, "Schleierschnitt", "Brennender Schleier", "Ein Schleier aus Glut zieht voraus; wen er streift, der brennt auf, sobald er verglüht, wo immer er dann steht.", {0xff9e6a, 0xfff1dc, 0x9a9aa6, 0x1a181c}},
		{"vharok", Arm::Hammer, "Erster Amboss", "Neu geschmiedet", "Jeder Schlag schmiedet eine andere Waffe aus Weissglut: erst den Hammer, dann die Klinge, dann die Lanze.", {0xffd27a, 0xfffbe6, 0x5a6072, 0x16141a}}, {"zeigerstich", Arm::Spear, "Stundenstachel", "Stunde um Stunde", "Der Stachel springt sechsmal weiter, immer zum nächsten Ziel, und trifft keines zweimal in Folge.", {0xd89a4a, 0xfff0cc, 0x2fc8b0, 0x1c1610}}, {"sandmann", Arm::Staff, "Traumglas", "Sand in die Augen", "Dreimal weht Traumsand in einem breiten Fächer voraus, und wen er trifft, der taumelt im Halbschlaf.", {0xa9b8ff, 0xffffff, 0xe8d09a, 0x141830}}, {"orun", Arm::Sword, "Letzte Stunde", "Noch einmal", "Der Schnitt hält die Getroffenen an, dann holt die Zeit ihn zweimal nach und zieht sie an denselben Ort zurück.", {0x4058e0, 0xfff6dc, 0xe8c060, 0x10142c}}, {"kaelis", Arm::Spear, "Gewitterlanze", "Sturmritt", "Du reitest den Blitz sieben Schritt voraus, triffst, was im Weg steht, und am Ziel schlägt der Donner ein.", {0xe8ff6a, 0xffffff, 0x6a7aa8, 0x14161f}}, {"kantor", Arm::Staff, "Stumme Pfeife", "Generalpause", "Eine Kuppel aus Stille hält fest, was darin steht; dann bricht der zurückgehaltene Akkord los, umso lauter, je mehr Stimmen er hat.", {0x9ab0c8, 0xffffff, 0xd8b060, 0x10141c}},
		{"astrolab", Arm::Bow, "Sternkreis", "Sternbild", "Jeder Gegner in Sicht bekommt seinen Stern, und von Stern zu Stern spannen sich Linien, die schneiden, wen sie berühren.", {0xfff4c0, 0xffffff, 0x3a4ab8, 0x080c20}}, {"prismahydra", Arm::Twin, "Bruchkanten", "Zwei für einen", "Ein Splitter fliegt voraus; wo er trifft, springen zwei kleinere ab, einer kehrt zum Getroffenen zurück, einer sucht das nächste Ziel, und aus jedem noch einmal zwei.", {0xff9ae8, 0xffffff, 0x7ad8ff, 0x1a1030}}, {"koenig", Arm::Great, "Kronenlos", "Krönung", "Die Krone fällt auf den Nächsten und hält ihn nieder; dann zahlt sein Hof: Ein Ring läuft von ihm aus und trifft alle ausser ihm.", {0x8a3ad8, 0xffe9a8, 0xd0a84a, 0x160a24}}, {"silber", Arm::Sword, "Spiegelschliff", "Spiegelbild", "Dein Schnitt trifft vorn; hinter dem Ziel steigt ein Spiegel auf, und aus ihm kommt derselbe Schnitt zu dir zurück.", {0xe8f4ff, 0xffffff, 0x7fe0ff, 0x1a1e26}}, {"doppel", Arm::Sword, "Gegenhand", "Schattenfechten", "Eine zweite Klinge kreist drei Runden um dich, beginnt in deinem Rücken und trifft, wen sie überstreicht.", {0x8a7ab8, 0xe8e0ff, 0x3a3058, 0x0c0a14}}, {"eclipse", Arm::Scythe, "Schwarze Sonne", "Kernschatten", "Die schwarze Sonne zieht alles unter sich zusammen, und wenn sie ganz verfinstert ist, trifft sie umso härter, je näher am Kern.", {0xffb870, 0xfff6e0, 0x5a2a80, 0x050308}}, {"riss", Arm::Sword, "Der erste Schnitt", "Die Naht", "Ein Riss geht zwölf Schritt weit durch die Welt, bleibt offen und hält, wer darin steht; dann schliesst er sich und reisst alle an sich.", {0xf4f4ff, 0xffffff, 0x6a3cff, 0x08060f}},
		// ---- gerippe
		{"gallrich", Arm::Chain, "Darmsaite", "Am Haken", "Der Haken fliegt an der Saite hinaus, verbeisst sich und schleift alles vor deine Füsse; dort schwappt Magensaft hoch.", {0xe8a040, 0xfff0c8, 0xd98a80, 0x2a1410}}, {"rippmeister", Arm::Axe, "Letzte Rippe", "Brustkorb", "Links und rechts wachsen Rippen aus dem Boden, Paar um Paar, dann schliesst sich der Korb über allem, was dazwischen steht.", {0xe8dcb8, 0xfffaf0, 0x7f9a45, 0x241a12}},
		// ---- archiv
		{"zensor", Arm::Shield, "Randnotiz", "Gestrichen", "Vier schwarze Balken fallen quer über den Weg und halten fest, wen sie streichen; dann geht ein langer Strich durch alles, und das Siegel schlägt darauf.", {0xd6c08a, 0xffffff, 0x6a4a32, 0x0a0a0c}}, {"tintenmaul", Arm::Crossbow, "Federkiel", "Letzter Satz", "Der Kiel durchschlägt die Reihe und schreibt dabei eine Zeile, die klebt; am Schluss fällt der Punkt, und aus ihm springen neun Federn.", {0x3a6ad0, 0xe8f0ff, 0xd8b04a, 0x060a1c}},
		// ---- mond
		{"selenar", Arm::Rings, "Ab und Zu", "Halb und halb", "Beide Ringe gehen über dem Ziel als Mond auf und ziehen alles darunter zusammen. Ist er voll, fällt er und springt in zwei Hälften.", {0xa8c4e8, 0xffffff, 0xc8b068, 0x10182c}}, {"hungermond", Arm::Claws, "Gezeitenrisse", "Zubiss", "Drei Risse öffnen sich vor dir, dahinter ist ein Schlund. Was hineinrutscht, wird einmal gebissen, von oben und von unten.", {0xf4f0dc, 0xffffff, 0x8a94a0, 0x16181c}}}; return d;
}
static const char* const kPiece[4] = {"kopf", "brust", "haende", "beine"};
static std::vector<std::string> cut(const std::string& s) { std::vector<std::string> v; size_t a = 0; for (size_t i = 0; i <= s.size(); ++i) if (i == s.size() || s[i] == '.') { v.push_back(s.substr(a, i - a)); a = i + 1; } return v; }
const SetDef* setOf(const std::string& def) { const auto p = cut(def); if (p.size() != 3 || p[0] != "satz") return nullptr; for (const SetDef& s : setDefs()) if (p[1] == s.id) return &s; return nullptr; }
const RelicDef* relicOf(const std::string& def) { const auto p = cut(def); if (p.size() == 2 && p[0] == "werk") for (const RelicDef& r : namedDefs()) if (p[1] == r.boss) return &r; if (p.size() != 2 || p[0] != "eigen") return nullptr; for (const RelicDef& r : relicDefs()) if (p[1] == r.boss) return &r; return nullptr; }
Relik relicId(const std::string& def) { const RelicDef* r = relicOf(def); if (!r) return Relik::None; const auto& N = namedDefs(); return r >= N.data() && r < N.data() + N.size() ? Relik(int(Relik::Count) + int(r - N.data())) : Relik(r - relicDefs().data()); }
static int armOf(const std::string& def) { const auto p = cut(def); if (p.size() == 2 && p[0] == "arm") for (int i = 0; i < int(Arm::Count); ++i) if (p[1] == armKey(Arm(i))) return i; const RelicDef* r = relicOf(def); return r ? int(r->arm) : -1; }
static int pieceOf(const std::string& def) { if (!setOf(def)) return -1; const auto p = cut(def); for (int i = 0; i < 4; ++i) if (p[2] == kPiece[i]) return i; return -1; }
static int charmOf(const std::string& def) { const auto p = cut(def); if (p.size() == 2 && p[0] == "talisman") for (int i = 0; i < kBoons; ++i) if (p[1] == boonKey(Boon(i))) return i; return -1; }

bool Gear::weapon() const { return armOf(def) >= 0; }
Arm Gear::arm() const { return Arm(std::max(0, armOf(def))); }
bool Gear::valid() const { if (level < 1 || level > 130 || plus < 0 || plus > kMaxPlus || size_t(rar) >= size_t(Rarity::Count) || size_t(elem) >= size_t(Elem::Count) || perks.size() > 6) return false; for (const Perk& p : perks) if (size_t(p.b) >= size_t(kBoons) || !(p.roll >= 0 && p.roll <= 1.5f)) return false; return weapon() || pieceOf(def) >= 0 || charmOf(def) >= 0; }
bool Gear::fits(GearSlot s) const { if (s == GearSlot::ArmA || s == GearSlot::ArmB) return weapon(); if (s == GearSlot::CharmA || s == GearSlot::CharmB) return charmOf(def) >= 0; return pieceOf(def) == int(s) - int(GearSlot::Head); }
std::string Gear::name() const {
	static const char* metal[] = {"Lärchenstahl", "Nebeleisen", "Muscheleisen", "Dornstahl", "Windglas", "Firnstahl", "Schlackenstahl", "Stundenbronze", "Sturmsilber", "Leerenglas"}; static const char* piece[] = {"Haube", "Brustteil", "Handschuhe", "Beinschutz"}; static const char* charm[] = {"der Klinge", "des Herzens", "des Windes", "des Sterns", "der Funken", "der Schrift", "des Blitzes", "der Mauer"};
	std::string n; if (const RelicDef* r = relicOf(def)) n = r->name; else if (const int a = armOf(def); a >= 0) n = std::string(armName(Arm(a))) + " aus " + metal[std::clamp((level - 1) / 10, 0, 9)]; else if (const SetDef* s = setOf(def)) n = std::string(s->name) + ", " + piece[std::max(0, pieceOf(def))]; else n = std::string("Talisman ") + charm[std::max(0, charmOf(def))]; if (plus > 0) n += " +" + std::to_string(plus); return n;
}
float Gear::power() const { static const float k[] = {.80f, .90f, 1.f, 1.10f, 1.22f, 1.36f}; return k[ix(rar)] * (1 + .04f * float(plus - 3)); }

const Gear* Pack::find(int id) const { if (id > 0) for (const Gear& g : all) if (g.id == id) return &g; return nullptr; }
Gear* Pack::find(int id) { return const_cast<Gear*>(static_cast<const Pack*>(this)->find(id)); }
int Pack::worn(int id) const { for (int i = 0; i < kSlots; ++i) if (id > 0 && on[size_t(i)] == id) return i; return -1; }
int Pack::pieces(const char* set) const { int n = 0; for (int i = int(GearSlot::Head); i <= int(GearSlot::Legs); ++i) if (const Gear* g = at(GearSlot(i))) if (const SetDef* s = setOf(g->def)) n += !std::strcmp(s->id, set); return n; }
float Pack::boon(Boon b) const {
	float k = 0; for (int i = 0; i < kSlots; ++i) { if (i == (hand ? 0 : 1)) continue; /* die weggesteckte Waffe wirkt nicht */ const Gear* g = at(GearSlot(i)); if (!g) continue; for (const Perk& p : g->perks) if (p.b == b) k += p.roll * boonBase(b); if (charmOf(g->def) == int(b)) k += boonBase(b) * 1.5f * g->power(); }
	for (const SetDef& s : setDefs()) { const int n = pieces(s.id); if (n >= 2 && s.two == b) k += s.twoK; if (n >= 4 && s.four == b) k += s.fourK; } return k;
}

const Pack* Bag::pack(const Game& g, int pl) const { if (pl < 0 || pl >= int(g.players.size())) return nullptr; for (const Pack& p : all) if (p.who == g.players[size_t(pl)].id) return &p; return nullptr; }
static Pack* mine(Bag& b, const Game& g, int pl) { return const_cast<Pack*>(b.pack(g, pl)); }
Pack& Bag::grant(Game& g, int pl) {
	if (Pack* p = mine(*this, g, pl)) return *p; Pack p; p.who = g.players[size_t(pl)].id; auto give = [&](GearSlot s, const std::string& def) { Gear q; q.id = p.next++; q.def = def; q.plus = 3; q.rar = s == GearSlot::ArmA ? Rarity::Rare : Rarity::Solid; p.on[size_t(s)] = q.id; p.all.push_back(std::move(q)); };
	give(GearSlot::ArmA, std::string("arm.") + armKey(startOf(g.f, p.who).arm)); // was im Baukasten gewaehlt wurde, sonst das Schwert
	 for (int i = 0; i < 4; ++i) give(GearSlot(int(GearSlot::Head) + i), std::string("satz.wander.") + kPiece[i]); all.push_back(std::move(p)); return all.back();
}
const Gear* Bag::worn(const Game& g, int pl, GearSlot s) const { const Pack* p = pack(g, pl); return p && s < GearSlot::Count ? p->at(s) : nullptr; }
const Gear* Bag::held(const Game& g, int pl) const { const Pack* p = pack(g, pl); if (!p) return nullptr; const Gear* a = p->at(p->hand ? GearSlot::ArmB : GearSlot::ArmA); return a ? a : p->at(p->hand ? GearSlot::ArmA : GearSlot::ArmB); }
float Bag::boon(const Game& g, int pl, Boon b) const { const Pack* p = pack(g, pl); return p ? p->boon(b) + g.mod.handel.boon(g, pl, b) + g.mod.turm.boon(pl, b) + schatzBoon(g.f, b) : 0.f; }
// Bei gleicher Stufe und blauer Waffe +3 genau 1. Weil sich alles auf die Stufe der Figur bezieht, zaehlt hier nur der Vorsprung oder Rueckstand des Stuecks.
float Bag::deal(const Game& g, int pl, int level) const { const Pack* p = pack(g, pl); if (!p) return 1; const Gear* w = held(g, pl); return (w ? w->power() * std::pow(1.05f, .65f * float(w->level - level)) : .4f) * (1 + boon(g, pl, Boon::Might)); }
float Bag::take(const Game& g, int pl, int level) const { // vier Teile, jedes traegt ein Viertel; nackt trifft alles anderthalbmal so hart
	const Pack* p = pack(g, pl); if (!p) return 1; static const float part[] = {.22f, .38f, .16f, .24f}; float a = 0; for (int i = 0; i < 4; ++i) if (const Gear* q = p->at(GearSlot(int(GearSlot::Head) + i))) a += part[i] * q->power() * std::pow(1.05f, .65f * float(q->level - level));
	return 1.5f / (1 + .5f * std::min(a, 3.f)) / (1 + boon(g, pl, Boon::Life)) * (1 - std::min(.6f, boon(g, pl, Boon::Guard)));
}

float rarityMean(Source s, int level, int rank) {
	static const float at[][2] = {{1, 1.3f}, {5, 1.6f}, {30, 3.0f}, {60, 4.0f}, {90, 4.95f}, {130, 5.4f}}; const float L = clampf(float(level), 1, 130); float m = at[0][1]; for (int i = 1; i < 6; ++i) if (L <= at[i][0]) { m = mix(at[i - 1][1], at[i][1], (L - at[i - 1][0]) / (at[i][0] - at[i - 1][0])); break; }
	static const float off[] = {-1.3f, -.5f, -.45f, -.3f, 0, -.7f}; return m + off[ix(s)] + .12f * float(std::clamp(rank, 1, 5) - 1);
}
Gear Bag::roll(const Spoils& s, float luck, const char* own) {
	Gear q; q.level = std::clamp(s.level + (dice.f() < .3f ? 1 : 0) - (dice.f() < .3f ? 1 : 0), 1, 130); const float x = rarityMean(s.from, s.level, s.rank) + (dice.f() + dice.f() - 1) * 1.1f + std::min(.6f, luck); q.rar = Rarity(std::clamp(int(std::floor(x)), 0, int(Rarity::Count) - 1));
	if (own) { q.def = own; q.rar = std::max(q.rar, Rarity::Rare); q.level = std::clamp(s.level, 1, 130); }
	else if (const float w = dice.f(); w < .30f) q.def = std::string("arm.") + armKey(Arm(int(dice.next() >> 8) % int(Arm::Count)));
	else if (w < .86f) { const auto& S = setDefs(); size_t hi = 0; while (hi + 1 < S.size() && S[hi + 1].level <= s.level + 2) ++hi; const size_t back = std::min<size_t>(hi, size_t(dice.f() * 3)); const SetDef* d = &S[hi - back]; if (s.id != d->from && *d->from) for (size_t i = hi + 1; i-- > 0;) if (!*S[i].from || s.id == S[i].from) { d = &S[i]; break; } q.def = std::string("satz.") + d->id + "." + kPiece[dice.next() >> 9 & 3]; } // Saetze mit Hueter gibt nur dieser Hueter her
	else q.def = std::string("talisman.") + boonKey(Boon(dice.next() >> 7 & 7));
	if (q.weapon() && q.rar >= Rarity::Rare) q.elem = Elem(1 + int(dice.next() >> 8) % (int(Elem::Count) - 1)); std::array<int, kBoons> bag; for (int i = 0; i < kBoons; ++i) bag[size_t(i)] = i; for (int i = 0; i < int(q.rar); ++i) { const int j = i + int(dice.next() >> 8) % (kBoons - i); std::swap(bag[size_t(i)], bag[size_t(j)]); q.perks.push_back({Boon(bag[size_t(i)]), std::round(dice.range(.5f, 1) * 100) / 100}); } return q;
}
Gear Bag::named(const char* def, int level) { Gear q; for (int i = 0; i < 60; ++i) { q = roll({Source::Main, "", level, 5, {}, -1}, .6f, def); if (q.rar >= Rarity(3)) break; } return q; }
void Bag::gift(Game& g, const char* def, int level, V3 at, int pl) {
	if (!g.authority || !def) return; for (int i = 0; i < int(g.players.size()); ++i) { if ((pl >= 0 && i != pl) || !g.players[size_t(i)].used || dist(g.players[size_t(i)].m.p, at) > 80) continue; Drop d; d.id = nextDrop++; d.who = grant(g, i).who; d.gear = named(def, std::max(1, std::min(level, g.mod.rpg.level(g, i)))); d.at = at + V3{.9f, .5f, 0}; d.at.z = std::max(at.z - 3, bodenBei(g.world, d.at + V3{0, 0, 1.5f})) + .35f; g.emit(EvKind::Effect, i, d.at, "tasche.fall", rarityName(d.gear.rar), float(int(d.gear.rar))); drops.push_back(std::move(d)); }
}
static double melt(const Gear& q) { return std::floor(6.0 * double(std::pow(1.05f, float(q.level - 1))) * (1 + int(q.rar)) * (1 + .5 * q.plus)); }
int Bag::put(Game& g, int pl, Gear q) {
	Pack* p = mine(*this, g, pl); if (!p || !q.valid()) return 0; if (int(p->all.size()) >= kBagRoom) { ++p->mats[matFor(q.level)]; g.mod.rpg.gain(g, pl, 0, float(melt(q)), {}); g.emit(EvKind::Toast, pl, g.players[size_t(pl)].m.p, "Die Tasche ist voll. " + q.name() + " wurde zu Funken."); return 0; } q.id = p->next++; const int id = q.id; p->all.push_back(std::move(q)); return id;
}
// Gabe der Zwerge: manchmal steckt ein Rohstoff mehr darin. Wer sie nicht hat, wuerfelt auch nicht, damit alte Wuerfe gleich fallen
static int bonus(Game& g, int pl) { const float k = gabe(g, pl).ore; return k > 0 && g.mod.tasche.dice.f() < k ? 1 : 0; }
void Bag::spoils(Game& g, const Spoils& s) {
	if (!g.authority) return; g.mod.schatz.fund(g, s); static const float chance[] = {.12f, 1, 1, 1, 1, 1}; static const int count[] = {1, 2, 2, 2, 3, 1}; const bool boss = s.from == Source::Field || s.from == Source::Main;
	for (int pl = 0; pl < int(g.players.size()); ++pl) {
		if ((s.pl >= 0 && s.pl != pl) || !g.players[size_t(pl)].used || dist(g.players[size_t(pl)].m.p, s.at) > 80) continue; Pack* p = mine(*this, g, pl); if (!p) continue; const Stats* st = g.mod.rpg.stats(g, pl); const float luck = boon(g, pl, Boon::Luck) * 2 + (st ? .002f * float(st->at(Trait::Luck)) : 0.f); if (dice.f() > chance[ix(s.from)] * (1 + luck)) continue;
		auto fall = [&](Gear q, int i) { const float a = 2.4f * float(i) + 1; Drop d; d.id = nextDrop++; d.who = p->who; d.at = bodenBei(g.world, s.at + yawDir(a) * 1.3f + V3{0, 0, 1.5f}) > s.at.z - 3 ? s.at + yawDir(a) * 1.3f : s.at; d.at.z = std::max(s.at.z - 3, bodenBei(g.world, d.at + V3{0, 0, 1.5f})) + .35f; g.emit(EvKind::Effect, pl, d.at, "tasche.fall", rarityName(q.rar), float(int(q.rar))); d.gear = std::move(q); drops.push_back(std::move(d)); }; int n = 0;
		if (boss) { ++p->mats["rest"]; p->mats[matFor(s.level)] += 2 + s.rank; std::vector<std::string> own; for (const RelicDef& r : relicDefs()) if (s.id == r.boss) own.push_back("eigen." + s.id); for (const SetDef& d : setDefs()) if (s.id == d.from) own.push_back(std::string("satz.") + d.id + "." + kPiece[dice.next() >> 9 & 3]);
			if (!own.empty()) { int& dry = p->luck[s.id]; ++dry; if (dice.f() < .28f + luck * .2f || dry >= kPity) { dry = 0; const std::string& def = own[size_t(dice.next() >> 8) % own.size()]; fall(roll(s, luck, def.c_str()), n++); } } }
		else if (dice.f() < .5f) ++p->mats[matFor(s.level)];
		p->mats[matFor(s.level)] += bonus(g, pl);
		while (n < count[ix(s.from)]) { fall(roll(s, luck), n); ++n; }
	}
	while (drops.size() > 60) { const Drop d = drops.front(); drops.erase(drops.begin()); for (int pl = 0; pl < int(g.players.size()); ++pl) if (g.players[size_t(pl)].id == d.who) put(g, pl, d.gear); }
}
void Bag::tick(Game& g, float dt) {
	for (size_t i = 0; i < drops.size();) { Drop& d = drops[i]; d.t += dt; if (!g.authority) { ++i; continue; } int pl = -1; for (int k = 0; k < int(g.players.size()); ++k) if (g.players[size_t(k)].used && g.players[size_t(k)].id == d.who) pl = k; const float far = pl >= 0 ? dist(g.players[size_t(pl)].m.p, d.at) : 0; if (pl < 0 || (d.t < 300 && far < 90 && (d.t < .8f || far > 1.5f))) { ++i; continue; } // wer weggeht oder lange wartet, verliert nichts
		const Gear q = d.gear; const V3 at = d.at; drops.erase(drops.begin() + std::ptrdiff_t(i)); if (put(g, pl, q)) { g.emit(EvKind::Effect, pl, at, "tasche.nimm", rarityName(q.rar), float(int(q.rar))); g.emit(EvKind::Toast, pl, at, std::string(rarityName(q.rar)) + ": " + q.name()); } }
}

const char* matFor(int level) { static const char* id[] = {"tau", "windglas", "frostkern", "glutsplitter", "sturmsilber", "leerenseide"}; return id[std::clamp((level - 1) / 17, 0, 5)]; }
const char* matName(const std::string& id) { static const char* n[][2] = {{"tau", "Tauperle"}, {"windglas", "Windglas"}, {"frostkern", "Frostkern"}, {"glutsplitter", "Glutsplitter"}, {"sturmsilber", "Sturmsilber"}, {"leerenseide", "Leerenseide"}, {"rest", "Hüterrest"}}; for (const auto& q : n) if (id == q[0]) return q[1]; return ""; }
Forge forgeCost(const Gear& g) { Forge f; f.funken = std::floor(22.0 * double(std::pow(1.05f, float(g.level - 1))) * (g.plus + 1) * (1 + .25 * int(g.rar))); f.mat = matFor(g.level); f.n = 1 + g.plus / 2; f.rest = g.plus >= 6 ? g.plus - 5 : 0; return f; } // ab +7 mit Resten von Huetern

Forge meltGain(const Gear& q) { Forge f; f.funken = melt(q); f.mat = matFor(q.level); f.n = 1 + int(q.rar) / 2; return f; }
bool Bag::order(Game& g, int pl, const std::string& what, int n, V3, float) {
	Pack* p = g.authority ? mine(*this, g, pl) : nullptr; if (!p) return false; const V3 at = g.players[size_t(pl)].m.p; const int L = std::max(1, g.mod.rpg.level(g, pl));
	if (what == "hand") { if (!p->at(p->hand ? GearSlot::ArmA : GearSlot::ArmB)) return false; p->hand ^= 1; return true; }
	for (int i = 0; i < kSlots; ++i) { const GearSlot s = GearSlot(i); int& on = p->on[size_t(i)];
		if (what == std::string("ablegen.") + slotKey(s)) { if (!on || (i < 2 && !p->at(GearSlot(1 - i)))) return false; /* eine Waffe bleibt immer */ on = 0; if (i < 2) p->hand = 1 - i; return true; }
		if (what == std::string("anlegen.") + slotKey(s)) { const Gear* q = p->find(n); if (!q || !q->fits(s) || on == n) return false; if (q->level > L + kWearAhead) { g.emit(EvKind::Toast, pl, at, "Dafür brauchst du Stufe " + std::to_string(q->level - kWearAhead) + "."); return false; } const int old = p->worn(n); if (old >= 0) p->on[size_t(old)] = on; on = n; if (p->on[size_t(p->hand)] == 0) p->hand ^= 1; return true; } }
	Gear* q = p->find(n); if (!q) return false; if (what == "sperren") { q->keep = !q->keep; return true; }
	if (what == "zerlegen") { if (q->keep || p->worn(n) >= 0) return false; const Forge m = meltGain(*q); p->mats[m.mat] += m.n + bonus(g, pl); const float f = float(m.funken); p->all.erase(p->all.begin() + (q - p->all.data())); g.mod.rpg.gain(g, pl, 0, f, at); return true; }
	if (what == "verstaerken") { if (q->plus >= kMaxPlus) return false; if (q->plus >= kFieldPlus && g.mod.handel.at(g, pl, Trade::Smith) < 0) { g.emit(EvKind::Toast, pl, at, "Ab +" + std::to_string(kFieldPlus + 1) + " braucht es eine Werkbank. Jedes Dorf hat eine."); return false; } const Forge c = forgeFor(g, pl, *q); const auto has = [&](const std::string& m, int k) { const auto it = p->mats.find(m); return k <= 0 || (it != p->mats.end() && it->second >= k); }; if (!has(c.mat, c.n) || !has("rest", c.rest)) { g.emit(EvKind::Toast, pl, at, "Dafür fehlen dir Rohstoffe."); return false; } if (!g.mod.rpg.pay(g, pl, c.funken)) { g.emit(EvKind::Toast, pl, at, "Dafür fehlen dir Funken."); return false; } p->mats[c.mat] -= c.n; if (c.rest) p->mats["rest"] -= c.rest; ++q->plus; g.emit(EvKind::Effect, -1, at, "tasche.staerker", rarityName(q->rar), float(q->plus)); return true; }
	return false;
}

// Zeilen: t Figur next hand Plaetze | m Figur Rohstoff n | p Figur Hueter n | g Figur Stueck | d liegendes Stueck
void gearOut(LineOut& w, const Gear& q) { w.n(q.id); w.o += ' ' + q.def; w.n(q.level).n(q.plus).n(int(q.rar)).n(int(q.elem)).n(q.keep).n(int(q.perks.size())); for (const Perk& p : q.perks) w.n(int(p.b)).n(p.roll); }
bool gearIn(LineIn& r, Gear& q) { q.id = r.whole(0, 1 << 30); q.def = r.word(); q.level = r.whole(1, 130); q.plus = r.whole(0, kMaxPlus); q.rar = Rarity(r.whole(0, int(Rarity::Count) - 1)); q.elem = Elem(r.whole(0, int(Elem::Count) - 1)); q.keep = r.whole(0, 1); const int n = r.whole(0, 6); for (int i = 0; i < n && r.ok; ++i) { Perk p; p.b = Boon(r.whole(0, kBoons - 1)); p.roll = float(r.n()); q.perks.push_back(p); } return r.ok && q.valid(); }
void Bag::save(ModLines& l, bool) const {
	for (const Pack& p : all) { const std::string who = lineEsc(p.who); { std::string o = "t " + who; LineOut w{o}; w.n(p.next).n(p.hand); for (int i : p.on) w.n(i); l.push_back(std::move(o)); } for (const auto& [k, n] : p.mats) if (n > 0) { std::string o = "m " + who + ' ' + k; LineOut{o}.n(n); l.push_back(std::move(o)); } for (const auto& [k, n] : p.luck) if (n > 0) { std::string o = "p " + who + ' ' + k; LineOut{o}.n(n); l.push_back(std::move(o)); } for (const Gear& q : p.all) { std::string o = "g " + who; LineOut w{o}; gearOut(w, q); l.push_back(std::move(o)); } }
	for (const Drop& d : drops) { std::string o = "d " + lineEsc(d.who); LineOut w{o}; w.n(d.id).v(d.at); gearOut(w, d.gear); l.push_back(std::move(o)); }
}
bool Bag::read(const ModLines& l, int) {
	auto of = [&](const std::string& who) -> Pack* { for (Pack& p : all) if (p.who == who) return &p; return nullptr; };
	for (const std::string& s : l) { LineIn r{s}; const std::string k = r.word(), who = r.word(); if (!r.ok) return false;
		if (k == "t") { if (of(who)) return false; Pack p; p.who = who; p.next = r.whole(1, 1 << 30); p.hand = r.whole(0, 1); for (int& i : p.on) i = r.whole(0, 1 << 30); if (!r.ok) return false; all.push_back(std::move(p)); continue; }
		if (k == "d") { Drop d; d.who = who; d.id = r.whole(1, 1 << 30); d.at.x = float(r.n()); d.at.y = float(r.n()); d.at.z = float(r.n()); if (!r.ok || !gearIn(r, d.gear)) return false; nextDrop = std::max(nextDrop, d.id + 1); drops.push_back(std::move(d)); if (drops.size() > 80) return false; continue; }
		Pack* p = of(who); if (!p) return false; if (k == "m" || k == "p") { const std::string id = r.word(); const int n = r.whole(0, 1 << 30); if (!r.ok) return false; (k == "m" ? p->mats : p->luck)[id] = n; } else if (k == "g") { Gear q; if (!gearIn(r, q) || q.id < 1 || q.id >= p->next || p->find(q.id) || int(p->all.size()) >= kBagRoom + 10) return false; p->all.push_back(std::move(q)); } else return false; }
	for (Pack& p : all) for (int i = 0; i < kSlots; ++i) { const Gear* q = p.at(GearSlot(i)); if (p.on[size_t(i)] && (!q || !q->fits(GearSlot(i)) || p.worn(q->id) != i)) p.on[size_t(i)] = 0; } return true;
}
uint64_t Bag::sig() const { uint64_t h = 11 + uint64_t(nextDrop) + drops.size() * 7919; auto add = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; }; for (const Pack& p : all) { add(uint64_t(p.next)); add(uint64_t(p.hand)); add(p.all.size()); for (int i : p.on) add(uint64_t(i)); for (const auto& [k, n] : p.mats) add(uint64_t(n) + uint64_t(k[0]) * 31); for (const Gear& q : p.all) add(uint64_t(q.plus * 2 + q.keep)); } return h; }
} // namespace aether
