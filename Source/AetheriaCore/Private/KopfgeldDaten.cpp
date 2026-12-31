// Kopfgelder, nur Daten: die Gesuchten, ihre Zuege, die Reviere rund um die Doerfer. Regeln: Kopfgeld.cpp.
#include "Aether/Kopfgeld.h"
#include "Aether/Game.h"
#include "Aether/Hamlet.h"
#include "Aether/Outer.h"
#include "Aether/Region.h"
#include "Regions/Regions.h"
#include <cstring>

namespace aether {
// ------------------------------------------------------------------ Zuege. Nummer = Bit in KopfZug. Zeichen liegen laenger als bei Huetern: hier kaempfen auch Diener mit
const WKit& kopfKit() {
	static const WKit k = [] {
		WKit q{}; q.id = "kopfgeld"; const int spring = kWNoBlock | kWNoParry;
		auto hit = [](WArea form, float at, float warn, float r1, float bite, float push, int flags) { WHit h; h.form = form; h.at = at; h.warn = warn; h.dur = .13f; h.r1 = r1; h.bite = bite; h.push = push; h.flags = flags; return h; };
		auto zug = [&](const char* key, const char* name, float windup, float active, float recover, float nah, float fern, float gewicht, std::vector<WHit> hits, float leap = 0) { WMove m; m.key = key; m.name = name; m.windup = windup; m.active = active; m.recover = recover; m.near = nah; m.far = fern; m.from = 1; m.weight = gewicht; m.leap = leap; m.hits = std::move(hits); q.moves.push_back(std::move(m)); };
		zug("stampf", "Erdstoss", 1.00f, .20f, .95f, 0, 5.2f, 1.2f, {hit(WArea::Disc, 1.00f, .82f, 4.3f, 1.15f, 9, kWNoParry)});
		{ WHit h = hit(WArea::Wave, 1.15f, .85f, 14, .9f, 6, spring); h.r0 = 1.2f; h.lift = .55f; h.speed = 10.5f; h.n = 2; h.step = .80f; zug("welle", "Totengeläut", 1.15f, .95f, .90f, 0, 13, 1, {h}); }
		{ WHit h = hit(WArea::Strip, .95f, .75f, 3, 1, 7, kWNoParry); h.half = .85f; h.len = 12; h.n = 3; h.spread = {.52f, 0}; zug("faecher", "Drei Furchen", .95f, .25f, .90f, 2, 11, 1, {h}); }
		{ WHit h = hit(WArea::Disc, 1.00f, .95f, 2.3f, .9f, 4, kWAim | kWEach | kWNoParry); h.n = 4; h.step = .50f; zug("regen", "Schwarzer Regen", 1.00f, 1.70f, .80f, 4, 20, 1, {h}); }
		zug("sprung", "Henkersprung", 1.10f, .20f, 1.05f, 5, 17, 1.2f, {hit(WArea::Disc, 1.10f, .90f, 3.7f, 1.3f, 10, kWAim | kWNoParry)}, 3.2f);
		{ WHit h = hit(WArea::Ring, 1.30f, 1.08f, 9, 1.2f, 7, spring); h.r0 = 3.1f; h.lift = 9; zug("ring", "Halsband", 1.30f, .20f, .95f, 0, 9, .9f, {h}); }
		{ WHit h = hit(WArea::Sector, .85f, .68f, 6, 1, 6, 0), r = hit(WArea::Sector, 1.55f, .68f, 6, 1.1f, 8, 0); h.half = r.half = 1.15f; r.turn = kPi; zug("sense", "Doppelte Mahd", .85f, .85f, .85f, 0, 5.6f, 1.3f, {h, r}); }
		return q; }();
	return k;
}
float Mob::windup() const { return zug ? kopfKit().moves[size_t(zug) - 1].windup : mobForm(*this).windup; }

// ------------------------------------------------------------------ Die Gesuchten. Neue nur hinten anhaengen: Mob::mark ist die Nummer plus eins. Farben: kein Zinnober, kein Violett
const std::vector<GesuchtDef>& gesuchte() {
	using P = Plan; using K = NKopf; using B = NBehang; using M = Mat; using Z = NZug; constexpr int U = int(kRegUmbrael), E = int(kRegElysara);
	static const std::vector<GesuchtDef> d = {
		// Kennung, Name, Tat, Rat, Gebiet, Art, Diener, Zahl, Groesse, Leben, Biss, Zuege, Schutz, Gestalt
		{"harrgrim", "Harrgrim, der Laternenfresser", "Elf Laternen in einer Nacht. Von der zwölften hing noch der Griff, und an dem Griff hing eine Hand.", "Er ist langsam, aber er trifft den Boden wie ein Erdrutsch. Spring, wenn die Erde läutet.", 0, MobKind::Stone, MobKind::Soot, 3, 1.75f, 42, 1.05f, kZStampf | kZWelle, false,
			{P::Laeufer, K::Rachen, M::Leather, M::Iron, 0x23262a, 0x5a4a38, 0xffb84a, 0xe0a050, 2, 12, .46f, 5, B::Schlacke, 4, 1.42f, 141, Z::Ohne, kNarben | kKetten | kStandarte}},
		{"grausel", "Grausel, die Kellermutter", "Sie wohnt unter Dielen. Wer es nachts von unten klopfen hört, soll nicht zurückklopfen.", "Ihre Brut hüllt sie in Dunkel. Zuerst die Kleinen, dann die Mutter.", 0, MobKind::Soot, MobKind::Soot, 3, 3.1f, 38, 1.5f, kZSprung | kZRing, true,
			{P::Springer, K::Breitmaul, M::Leather, M::Marble, 0x2c2a26, 0x7a6a52, 0xd8ff8a, 0xa8c870, 9, 10, .50f, 3, B::Fetzen, 8, 1.35f, 142, Z::Ohne, kNarben | kSpiesse}},
		{"krahl", "Krahl Ohnegesicht", "Er sammelt Gesichter. Den Müller hat man am Morgen an seinen Stiefeln erkannt.", "Er hängt hoch und lässt es regnen. Bleib in Bewegung und schlag zu, wenn er sinkt.", 0, MobKind::Moth, MobKind::Moth, 2, 2.3f, 36, 1.35f, kZRegen | kZFaecher, false,
			{P::Schweber, K::Schaedel, M::Leather, M::Marble, 0x1f2328, 0xb8b0a0, 0xffe0a0, 0xd0c8a0, 7, 8, .42f, 2, B::Fetzen, 2, 1.1f, 143, Z::Sicheln, kKetten | kFlammen}},
		{"wurzelzahn", "Wurzelzahn", "Er hebt ganze Lärchen aus der Erde, um an das zu kommen, was darunter begraben liegt.", "Er wühlt drei Furchen auf einmal. Dazwischen ist Platz für genau dich.", 0, MobKind::Stone, MobKind::Soot, 2, 1.9f, 50, 1.1f, kZStampf | kZFaecher | kZSprung, false,
			{P::Laeufer, K::Zange, M::Bark, M::Bark, 0x33291f, 0x6e5a3a, 0xb8e070, 0x90b060, 2, 18, .62f, 4, B::Ranken, 6, 1.5f, 144, Z::Fell, kNarben | kSpiesse}},

		{"morrlaut", "Morrlaut, der Rufer", "Er ruft mit der Stimme derer, die du vermisst. Drei sind ihm in den Nebel gefolgt, einer kam zurück und schweigt.", "Solange seine Greifer leben, fasst ihn keine Klinge. Schlag zuerst die Diener.", 1, MobKind::Greifer, MobKind::Greifer, 3, 2.1f, 58, 1.4f, kZRing | kZSprung, true,
			{P::Stelzer, K::Schaedel, M::Leather, M::Marble, 0x2f3a38, 0xd8dccc, 0xb8ffe0, 0x9fd9c8, 4, 14, .44f, 3, B::Fetzen, 4, .95f, 145, Z::Ohne, kKrone | kKetten}},
		{"irma", "Die blasse Irma", "Ihr Licht führt dich nach Hause. Nur nicht in deines.", "Lauf quer zu ihrem Regen. Wer stehen bleibt, wird gefunden.", 1, MobKind::Irrschein, MobKind::Irrschein, 2, 2.4f, 52, 1.35f, kZRegen | kZWelle, false,
			{P::Schweber, K::Laterne, M::Leather, M::Iron, 0x55605c, 0x20282a, 0x8ff7d0, 0xa8ffe8, 8, 6, .38f, 0, B::Fetzen, 2, 1.1f, 146, Z::Angel, kFlammen | kKetten}},
		{"tangvater", "Tangvater Olm", "Er zieht Boote unter die Sandbank und stapelt sie ordentlich. Die Leute auch.", "Sein Haus auf dem Rücken hält viel aus. Triff ihn, wenn er nach dem Schlag verschnauft.", 2, MobKind::Schlurfer, MobKind::Schlurfer, 2, 1.85f, 74, 1.1f, kZStampf | kZWelle | kZSense, false,
			{P::Laeufer, K::Breitmaul, M::Leather, M::Bark, 0x1e332f, 0x7a8a70, 0x6fe8ff, 0x66c8d8, 2, 12, .50f, 6, B::Tang, 6, 1.5f, 147, Z::Muschel, kNarben | kSpiesse | kKetten}},
		{"salzmaul", "Salzmaul", "Er trinkt Brunnen leer und spuckt sie über die Schlafenden. Am Morgen ist alles weiss.", "Er hält Abstand. Nimm ihm den.", 2, MobKind::Gischt, MobKind::Gischt, 2, 2.1f, 60, 1.15f, kZRegen | kZFaecher | kZRing, false,
			{P::Wurm, K::Schaedel, M::Leather, M::Marble, 0x34505a, 0xf0f4ea, 0xbff4ff, 0xd0f4ff, 11, 14, .55f, 4, B::Tang, 4, 1.25f, 148, Z::Flosse, kNarben | kKrone}},
		{"schnitterin", "Die Schnitterin", "Sie mäht nachts. Kein Halm fehlt auf dem Feld, aber es fehlen zwei Knechte.", "Sie schlägt nach vorn und gleich darauf nach hinten. Weich nur einmal aus, und zwar weit.", 3, MobKind::Sichel, MobKind::Sichel, 2, 2.3f, 62, 1.3f, kZSense | kZFaecher, false,
			{P::Schweber, K::Schaedel, M::Leather, M::Iron, 0x3a4030, 0xe0dcc4, 0xe8ffb0, 0xcfe890, 5, 10, .60f, 4, B::Fetzen, 2, 1.1f, 149, Z::Sicheln, kKrone | kKetten}},
		{"stoppelhans", "Stoppelhans", "Er steht seit Jahren im Feld, und keiner hat ihn aufgestellt. Heute steht er vor deiner Tür.", "Er springt dorthin, wo du bist, nicht dorthin, wo du sein wirst.", 3, MobKind::Halm, MobKind::Halm, 3, 2.5f, 58, 1.45f, kZSprung | kZRegen, true,
			{P::Springer, K::Maske, M::Bark, M::Bark, 0x5a4e28, 0xb8a860, 0xfff2a0, 0xe8d880, 10, 14, .75f, 0, B::Halme, 2, 1.2f, 150, Z::Garbe, kSpiesse | kFlammen}},
		{"dornvogt", "Der Dornenvogt", "Er nimmt Wegzoll. Wer nicht zahlt, wird Teil der Hecke, und die Hecke ist lang.", "Er zieht den Ring eng. Nah an seinem Bauch sticht nichts.", 4, MobKind::Dorn, MobKind::Dorn, 3, 2.2f, 66, 1.3f, kZRing | kZStampf | kZFaecher, true,
			{P::Zecke, K::Zange, M::Bark, M::Bark, 0x1f2a18, 0x54402c, 0xc8f070, 0x9cc860, 4, 34, .62f, 6, B::Ranken, 8, 1.15f, 151, Z::Ohne, kKrone | kSpiesse}},
		{"hagebrecht", "Frau Hagebrecht", "Ihr Garten blüht das ganze Jahr. Frag nicht, womit sie düngt.", "Ihre Ranken schlagen zweimal. Zwischen den Schlägen ist sie blind.", 4, MobKind::Ranke, MobKind::Dorn, 2, 1.85f, 68, 1.2f, kZSense | kZRegen, false,
			{P::Strauch, K::Bluete, M::Bark, M::Bark, 0x2a3820, 0x7a5a38, 0xb0f070, 0xb8e080, 4, 26, .48f, 0, B::Ranken, 0, 1.2f, 152, Z::Ohne, kKetten | kFlammen}},
		{"klirr", "Klirr, der Häuter", "Er trägt seine Beute als Spiegel. Wer hineinsieht, sieht sich ohne Haut.", "Schnell, dünn, ungeduldig. Lass ihn springen und sei nicht dort.", 5, MobKind::Scherbe, MobKind::Scherbe, 2, 1.95f, 70, 1.35f, kZSprung | kZSense, false,
			{P::Laeufer, K::Scherbe, M::Marble, M::Crystal, 0x171d26, 0xc0f0fa, 0xd8fbff, 0xa0e8f8, 4, 18, .70f, 3, B::Splitter, 2, .85f, 153, Z::Ohne, kNarben | kKrone}},
		{"sternbruch", "Sternbruch", "Er fiel vom Himmel und nimmt es allen übel, die unten stehen.", "Seine Splitter speisen ihn. Lösch erst die kleinen Lichter.", 5, MobKind::Splitter, MobKind::Splitter, 3, 2.4f, 64, 1.3f, kZRegen | kZWelle | kZRing, true,
			{P::Schweber, K::Scherbe, M::Marble, M::Crystal, 0x262e38, 0xd8f8ff, 0xe8fcff, 0xb0f0ff, 9, 18, .62f, 5, B::Splitter, 3, 1.2f, 154, Z::Stern, kKetten | kFlammen}},
		{"rimgar", "Rimgar Kaltfaust", "Er friert Reisende in die Wand seiner Höhle, damit er im Winter Gesellschaft hat.", "Alles an ihm ist schwer. Spring über die Welle und schlag, während er den Arm hebt.", 6, MobKind::Huene, MobKind::Reif, 2, 1.85f, 88, 1.1f, kZStampf | kZWelle | kZSprung, false,
			{P::Laeufer, K::Schaedel, M::Leather, M::Crystal, 0x40546a, 0xd0e8fa, 0x9fd8ff, 0xa8dcff, 2, 16, .70f, 6, B::Zapfen, 2, 1.5f, 155, Z::Fell, kKrone | kSpiesse}},
		{"zahnfrost", "Zahnfrost", "Er nagt am Schlaf. Erst an den Zehen, dann am Rest.", "Sein Rudel hält ihn warm. Nimm es ihm.", 6, MobKind::Reif, MobKind::Reif, 3, 2.7f, 72, 1.4f, kZSprung | kZRing | kZRegen, true,
			{P::Springer, K::Breitmaul, M::Leather, M::Crystal, 0x5c7488, 0xf0faff, 0xb8e8ff, 0xb0e0ff, 9, 14, .72f, 4, B::Zapfen, 6, 1.25f, 156, Z::Fell, kNarben | kKetten}},
		{"urm", "Urm, der Aschekriecher", "Er schläft in Kaminen. Wer am Morgen Feuer macht, weckt ihn.", "Seine Kruste ist dick, seine Pausen sind lang.", 7, MobKind::Schlacke, MobKind::Schlacke, 2, 1.8f, 86, 1.15f, kZStampf | kZFaecher | kZRing, false,
			{P::Kriecher, K::Rachen, M::Leather, M::Bark, 0x1e1a1a, 0x5e4c40, 0xffb040, 0xf0a850, 4, 20, .44f, 7, B::Schlacke, 6, 1.4f, 157, Z::Ohne, kNarben | kStandarte | kSpiesse}},
		{"schlotmutter", "Die Schlotmutter", "Drei Schmieden hat sie ausgeblasen. In der vierten sass noch jemand.", "Es regnet Glut. Schau auf den Boden, nicht auf sie.", 7, MobKind::Glut, MobKind::Schlacke, 2, 2.f, 80, 1.15f, kZRegen | kZWelle, true,
			{P::Wurm, K::Keil, M::Leather, M::Bark, 0x2a2220, 0x8a7460, 0xffc050, 0xf0b060, 12, 16, .50f, 8, B::Schlacke, 4, 1.35f, 158, Z::Ohne, kKrone | kFlammen}},
		{"viertelstunde", "Der Herr der letzten Viertelstunde", "Er kommt immer zur gleichen Zeit, und danach hat jemand keine mehr.", "Vorn, dann hinten. Zähl mit.", 8, MobKind::Zeiger, MobKind::Unruh, 3, 1.95f, 92, 1.25f, kZSense | kZRing | kZStampf, false,
			{P::Laeufer, K::Zifferblatt, M::Brass, M::Iron, 0x5a4826, 0x24221f, 0xffe6a8, 0xf0d090, 4, 10, .95f, 4, B::Raeder, 0, 1.f, 159, Z::Ohne, kKrone | kKetten}},
		{"federriss", "Federriss", "Ein Spielzeug, das nicht aufhören wollte. Die Kinder hatten es zu fest aufgezogen.", "Solange die Kleinen ticken, tickt er mit. Halte sie an.", 8, MobKind::Unruh, MobKind::Unruh, 3, 2.6f, 82, 1.4f, kZSprung | kZWelle | kZFaecher, true,
			{P::Springer, K::Zifferblatt, M::Brass, M::Iron, 0x6a5228, 0x2a2622, 0xffe6a8, 0xf0d090, 6, 10, .60f, 2, B::Raeder, 0, 1.2f, 160, Z::Unruh, kNarben | kSpiesse}},

		{"goldneid", "Goldneid", "Er zieht den Schlafenden das Licht aus den Augen und näht es sich in den Mantel.", "Vier Arme, zwei Schläge, ein Moment dazwischen.", E, MobKind::Raeuber, MobKind::Raeuber, 2, 2.05f, 76, 1.3f, kZSense | kZSprung, false,
			{P::Laeufer, K::Maske, M::Leather, M::Marble, 0x6a6e7c, 0xf0dc9c, 0xfff4d0, 0xffe8b0, 6, 12, .52f, 3, B::Fetzen, 5, .85f, 161, Z::Ohne, kKrone | kNarben}},
		{"chorist", "Der verstossene Chorist", "Er singt noch immer. Die Vögel fallen dabei vom Himmel.", "Sein Lied ist ein Ring. Tritt zu ihm hinein.", E, MobKind::Zehrer, MobKind::Zehrer, 3, 2.4f, 70, 1.3f, kZRing | kZWelle | kZRegen, true,
			{P::Schweber, K::Maske, M::Leather, M::Marble, 0x7c8090, 0xfff0c0, 0xfff0c0, 0xffe8b0, 7, 12, .55f, 2, B::Fetzen, 3, 1.15f, 162, Z::Kranz, kKetten | kFlammen}},
		{"modermund", "Modermund", "Er küsst die Toten wach. Lange bleiben sie es nicht, aber lange genug.", "Weg vom Rand seiner Sporen, hin an seinen Stiel.", U, MobKind::Spore, MobKind::Spore, 2, 1.85f, 78, 1.1f, kZRing | kZRegen | kZStampf, false,
			{P::Pilz, K::Hut, M::Leather, M::Bark, 0x1a2626, 0x7a8a60, 0x70ffd0, 0x60e0c0, 4, 14, .45f, 0, B::Sporen, 8, 1.3f, 163, Z::Ohne, kNarben | kSpiesse | kKetten}},
		{"unterschlund", "Der Unterschlund", "Unter dem Boden ist noch ein Boden. Und darunter ist er, und er hört dich gehen.", "Drei Furchen, und dann ragt er offen da.", U, MobKind::Schlund, MobKind::Schlund, 2, 2.f, 80, 1.15f, kZFaecher | kZRegen | kZWelle, false,
			{P::Wurm, K::Schlund, M::Leather, M::Marble, 0x141c20, 0x4a5c60, 0x60f0e0, 0x60e0c0, 13, 18, .55f, 6, B::Sporen, 10, 1.4f, 164, Z::Flosse, kKrone | kKetten}},
	};
	return d;
}
int gesuchtNo(const std::string& id) { const auto& G = gesuchte(); for (size_t i = 0; i < G.size(); ++i) if (id == G[i].id) return int(i); return -1; }
static const GesuchtDef* steckbrief(uint8_t mark) { return mark && mark != kAnfuehrer && size_t(mark) <= gesuchte().size() ? &gesuchte()[size_t(mark) - 1] : nullptr; }
float markSize(uint8_t mark) { const GesuchtDef* d = steckbrief(mark); return d ? d->gross : mark == kAnfuehrer ? 1.38f : 1.f; }
float markFull(uint8_t mark, MobKind k, int level) { const GesuchtDef* d = steckbrief(mark); return d ? d->leben * (1 + .012f * float(std::max(0, level))) : mobFull(k, level) * (mobDef(k).way == MobWay::Heavy ? 1.7f : 3.2f); }
float markBite(uint8_t mark) { const GesuchtDef* d = steckbrief(mark); return d ? d->biss : 1.25f; }
const NightLook* mobLook(const Mob& b) {
	if (const GesuchtDef* d = steckbrief(b.mark)) return &d->look; const NightLook* L = nightLook(b.kind); if (b.mark != kAnfuehrer || !L) return L;
	static const std::vector<NightLook> haupt = [] { std::vector<NightLook> o; for (int k = int(kNightFirst); k < int(MobKind::Count); ++k) { NightLook q = *nightLook(MobKind(k)); q.zier = (k & 1 ? kStandarte : kSpiesse) | kNarben; if (nightLook(MobKind(k))->plan == Plan::Schweber) q.zier = kKetten | kNarben; o.push_back(q); } return o; }(); return &haupt[size_t(b.kind) - size_t(kNightFirst)];
}

// ------------------------------------------------------------------ Doerfer
int brettDoerfer() { return 1 + int(villages().size()); }
const char* brettDorf(int d) { return d <= 0 || d >= brettDoerfer() ? "laerchenfall" : villages()[size_t(d) - 1].id; }
const char* brettName(int d) { return d <= 0 || d >= brettDoerfer() ? "Lärchenfall" : villages()[size_t(d) - 1].name; }
int brettNo(const std::string& dorf) { for (int d = 0; d < brettDoerfer(); ++d) if (dorf == brettDorf(d)) return d; return -1; }
int brettGebiet(int d) { if (d <= 0 || d >= brettDoerfer()) return 0; const VillageDef& V = villages()[size_t(d) - 1]; if (V.realm == Realm::Sky) return kRegElysara; if (V.realm == Realm::Deep) return kRegUmbrael; if (!V.far) return 0; const LandSite* s = landSite(hamlets()[size_t(hamletOf(size_t(d) - 1))].site); return s ? int(s->land) : 0; }
void brettSpanne(int d, int& lo, int& hi) { static constexpr int S[][2] = {{1, 10}, {3, 14}, {2, 12}, {30, 38}, {28, 36}}; d = std::clamp(d, 0, brettDoerfer() - 1); if (d < int(std::size(S))) { lo = S[d][0]; hi = S[d][1]; } else { const RegionDef& R = regions()[size_t(brettGebiet(d))]; lo = R.lo; hi = R.hi; } } // draussen die Spanne des Landes

// ------------------------------------------------------------------ Reviere. Draussen sind es die Lager und Risse der Laender, im Tal, in Elysara und Umbrael eigene Stellen (z folgt dem Boden)
const std::vector<Revier>& reviere(int d) {
	static std::vector<std::vector<Revier>> all; static const std::vector<Revier> leer; if (all.empty()) {
		if (!villagesPlaced()) return leer; std::vector<std::vector<Revier>> o(static_cast<size_t>(brettDoerfer()));
		o[0] = {{"tal.windwurf", "Windwurf am Südweg", {46, -32, 0}, 13}, {"tal.nordwiese", "Nordwiese über dem Lager", {-3, 95, 0}, 13}, {"tal.sommerweide", "Alte Sommerweide", {61, 63, 0}, 13}, {"tal.suedhang", "Südhang unter den Lärchen", {-52, -50, 0}, 13}};
		o[1] = {{"see.geroell", "Geröllfeld am Ostufer", {227, -15, 0}, 13}, {"see.suedufer", "Südufer hinter dem Schilf", {196, -52, 0}, 13}, {"see.kar", "Mulde am Bergsee", {164, 56, 0}, 13}, {"see.kante", "Kante über dem Fall", {126, -56, 0}, 13}};
		o[2] = {{"bach.flutwiese", "Flutwiese am unteren Bach", {-158, 52, 0}, 13}, {"bach.moosgrund", "Moosgrund", {-140, -46, 0}, 13}, {"bach.schwelle", "Schwelle zum Talausgang", {-196, 14, 0}, 13}, {"bach.rodung", "Alte Rodung", {-90, 96, 0}, 13}};
		for (size_t v = 0; v < villages().size(); ++v) { const VillageDef& V = villages()[v]; auto& R = o[v + 1]; if (V.realm == Realm::Sky) R = {{"himmel.obstgarten", "Verwilderter Obstgarten", {367, 124, 0}, 12}, {"himmel.nordrand", "Nordrand der Gärten", {323, 145, 0}, 12}, {"himmel.ostterrasse", "Ostterrasse", {423, 115, 0}, 12}, {"himmel.suedrand", "Südrand der Gärten", {356, 32, 0}, 12}};
			else if (V.realm == Realm::Deep) R = {{"tiefe.pilzhain", "Pilzhain", {94, 94, 0}, 12}, {"tiefe.scherbengrund", "Scherbengrund", {212, 30, 0}, 12}, {"tiefe.stilles.ufer", "Stilles Ufer", {168, 100, 0}, 12}, {"tiefe.kluft", "Rand der Kluft", {129, -8, 0}, 12}};
			else if (V.far) { const LandSite* dorf = landSite(hamlets()[size_t(hamletOf(v))].site); for (const LandSite& s : landSites()) if (dorf && s.land == dorf->land && (!std::strcmp(s.kind, "lager") || !std::strcmp(s.kind, "riss"))) { std::string name = s.id; for (const SiteName& n : regionBook(int(s.land)).sites) if (std::string(n.id) == s.id) name = n.name; R.push_back({s.id, name, {s.p.x, s.p.y, s.z}, s.r}); } } }
		all = std::move(o); }
	return d >= 0 && d < int(all.size()) ? all[size_t(d)] : leer;
}
} // namespace aether
