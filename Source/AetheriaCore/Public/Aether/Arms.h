// Waffen in den Haenden: Arten, Schlaege, Griffe, Halteplaetze und die Bahnen der Schlaege als Schluesselbilder.
// Was ein Schlag trifft, kostet und wie lange er dauert, steht bei den Kampfregeln. Hier steht nur, wie er aussieht.
//
// Ein Schlag laeuft ueber die Phase f: 0..1 Ausholen, 1..2 Schnitt, 2..3 Ausklang (wie FightState::phase). Regeln fuer gute Bahnen:
//   Bild bei 1 (gespannt) und 2 (Ende des Schnitts) sind Pflicht, dazwischen genug Bilder, dass die Waffe nie weiter als rund 110 Grad auf einmal dreht.
//   Zwischen den Bildern laeuft alles glatt durch und haelt nur dort an, wo sich die Richtung umkehrt. Tempo machen `tense` und `snap`, nicht die Bilder.
//   2 bis 2.4 schwingt nach. Bei 3 steht die Grundhaltung. Der Anschluss der Folge beginnt ab 2.25: sein erstes Bild liegt nahe am Ende des Vorgaengers.
//   Das Becken geht der Hand voraus, die Waffe haengt nach: das besorgen `lead` und `lag`. Die Schneide dreht sich von selbst in die Bahn, `edge` ist ein Zuschlag.
#pragma once
#include "Aether/Math.h"

namespace aether {

enum class Arm : uint8_t { Sword, Great, Twin, Spear, Hammer, Bow, Staff, Scythe, Count };
enum class Blow : uint8_t { None, L1, L2, L3, L4, L5, Heavy, Charged, Sprint, Leap, Roll, F1, F2, F3, Count }; // leichte Folge, schwer, geladen, aus dem Sprint, aus der Luft, aus der Rolle, drei Fertigkeiten
AETHERIACORE_API const char* armKey(Arm a);  // sword great twin spear hammer bow staff scythe
AETHERIACORE_API const char* blowKey(Blow b); // l1 .. l5 heavy charged sprint leap roll f1 f2 f3

// ------------------------------------------------------------------ Halten
enum class Holster : uint8_t { HipL, HipR, Back /* Griff ueber der rechten Schulter */, BackL /* ueber der linken */, Waist /* quer hinter dem Guertel */, Count };
// Koordinaten der Waffe: Ursprung in der Mitte der fuehrenden Faust, +X zur Spitze, -Z die Schneide (sie schlaegt voran), Flaechen zu +Y und -Y.
struct Grip {
	bool on = false;                       // diese Hand haelt eine Waffe
	float root = .13f, tip = 1.03f;        // Klinge auf +X: Anfang und Spitze (Spur, Treffer)
	float butt = -.165f;                   // hinteres Ende
	float second = -.115f;                 // Platz der zweiten Hand auf X: hinter der ersten < 0, beim Speer davor > 0
	float lay = .62f;                      // so schraeg darf der Griff in der Faust liegen (rad). 0: starr quer zur Hand
	float curl = .97f;                     // Fingerschluss: dicker Schaft kleiner
	Holster rest = Holster::HipL; float slide = 0, off = 0; // Platz am Koerper; verschoben entlang der Waffe und vom Koerper weg (dicke Ruestung)
};

// ------------------------------------------------------------------ Schluesselbilder
struct StrikeKey { // nur floats, wird als Zahlenreihe gemischt. Vorgabe: Bereitschaft mit dem Schwert
	V3 hand{.46f, .06f, -.40f};                              // fuehrende Hand ab Schulter im Brustraum: vor, aussen, hoch. 1 = ganze Armlaenge
	V3 off{.34f, .20f, -.42f};                               // andere Hand, solange sie frei ist
	V3 elbow{-.55f, .55f, -.62f}, elbow2{-.50f, .60f, -.50f}; // wohin die Ellbogen zeigen: fuehrender Arm, anderer Arm
	V3 dir{.80f, -.26f, .54f}, dir2{.80f, .26f, .54f};       // Waffe im Raum der Figur: vor, rechts, hoch. dir2: Waffe der anderen Hand
	float edge = 0, edge2 = 0;                               // Zuschlag zur Lage der Schneide, um die Laengsachse
	float two = 0, gap = 0;                                  // zweite Hand am Griff 0..1; gap schiebt sie von Grip::second aus entlang der Waffe
	float coil = 0, lean = 0, side = 0;                      // Rumpf: nach rechts gedreht, zurueckgelehnt, nach rechts geneigt
	float nod = 0, turn = 0;                                 // Kopf: hoch, nach rechts. Von selbst schaut er zum Ziel
	V3 hip{0, 0, -.07f};                                     // Becken: vor, rechts, hoch
	V3 foot[2] = {{.24f, .07f, 0}, {-.26f, .10f, 0}};        // links, rechts: vor, aussen, hoch. Ueber .03 hebt der Fuss ab und setzt am neuen Ort auf
	V2 sole[2] = {{0, .10f}, {0, .55f}};                     // Zehen hoch (unter 0 hebt die Ferse, der Ballen bleibt stehen), Zehen nach aussen
	float spin = 0;                                          // ganze Drehung des Koerpers; am Ende ein Vielfaches von 2 pi
	float effort = 0, shout = 0;                             // Gesicht: Anstrengung, offener Mund
};
struct AETHERIACORE_API StrikeAnim {
	struct At { float f = 0; StrikeKey k; }; std::vector<At> key;
	float windup = .12f, active = .12f, recover = .32f;      // Zeiten, fuer die gezeichnet wurde. Die Kampfregel darf davon abweichen
	float tense = 1.7f;                                      // Ausholen: 1 gleichmaessig, hoeher = schnell gespannt, dann gehalten
	float snap = 2.0f;                                       // Schnitt: 1 gleichmaessig, hoeher = schiesst los und laeuft aus
	float lead = .13f, lag = .05f;                           // Becken voraus, Waffe hinterher (Phase)
	float legs = 0;                                          // 0: im Laufen laufen die Beine weiter, 1: der Schlag braucht den ganzen Koerper
	bool air = false;                                        // Fuesse haben waehrend des Schnitts keinen Boden
	std::vector<V2> cut{{1, 2}};                             // Abschnitte, in denen die Schneide zieht
	float path(float phase) const;                           // Phase der Kampfregel -> Stelle auf der Bahn
	StrikeKey at(float f) const;                             // Bild an einer Stelle der Bahn
	V3 plane(float f) const;                                 // Normale der Schnittebene: Schneide = cross(Normale, dir)
	bool cutting(float phase) const { for (V2 c : cut) if (phase >= c.x && phase <= c.y) return true; return false; }
	bool ok() const { return key.size() >= 2; }
	void seal();                                             // nach dem Fuellen: Ablauf und Schnittebenen rechnen
private:
	std::vector<V3> cutN; std::vector<float> run; float out = 1; // Normalen und Ablauf der Schnitte in festen Schritten; Tempo am Anfang des Ausklangs
};
// Schreibt einen Schlag. Was in einem Bild nicht genannt wird, bleibt wie im vorigen.
struct StrikeMaker {
	StrikeAnim a; StrikeKey k;
	explicit StrikeMaker(const StrikeKey& from, float w, float act, float rec) : k(from) { a.windup = w; a.active = act; a.recover = rec; a.key.push_back({0, from}); }
	StrikeMaker& at(float f) { a.key.push_back({f, a.key.back().k}); return *this; }
	StrikeMaker& at(float f, const StrikeKey& all) { a.key.push_back({f, all}); return *this; }
	StrikeKey& now() { return a.key.back().k; }
	StrikeMaker& hand(float fwd, float out, float up) { now().hand = {fwd, out, up}; return *this; }
	StrikeMaker& off(float fwd, float out, float up) { now().off = {fwd, out, up}; return *this; }
	StrikeMaker& elbow(float fwd, float out, float up) { now().elbow = {fwd, out, up}; return *this; }
	StrikeMaker& elbow2(float fwd, float out, float up) { now().elbow2 = {fwd, out, up}; return *this; }
	StrikeMaker& blade(float azDeg, float elDeg) { const float a0 = rad(azDeg), e0 = rad(elDeg); now().dir = {std::cos(e0) * std::cos(a0), std::cos(e0) * std::sin(a0), std::sin(e0)}; return *this; } // Grad: 0 vorn, + rechts; + hoch
	StrikeMaker& blade2(float azDeg, float elDeg) { const float a0 = rad(azDeg), e0 = rad(elDeg); now().dir2 = {std::cos(e0) * std::cos(a0), std::cos(e0) * std::sin(a0), std::sin(e0)}; return *this; }
	StrikeMaker& edge(float deg) { now().edge = rad(deg); return *this; }
	StrikeMaker& two(float w, float gap = 0) { now().two = w; now().gap = gap; return *this; }
	StrikeMaker& torso(float coil, float lean, float side = 0) { now().coil = coil; now().lean = lean; now().side = side; return *this; }
	StrikeMaker& head(float nod, float turn = 0) { now().nod = nod; now().turn = turn; return *this; }
	StrikeMaker& hip(float fwd, float right, float up) { now().hip = {fwd, right, up}; return *this; }
	StrikeMaker& left(float fwd, float out, float up = 0, float toes = 0, float turn = .15f) { now().foot[0] = {fwd, out, up}; now().sole[0] = {toes, turn}; return *this; }
	StrikeMaker& right(float fwd, float out, float up = 0, float toes = 0, float turn = .15f) { now().foot[1] = {fwd, out, up}; now().sole[1] = {toes, turn}; return *this; }
	StrikeMaker& spin(float turns) { now().spin = turns * kTau; return *this; }
	StrikeMaker& face(float effort, float shout = 0) { now().effort = effort; now().shout = shout; return *this; }
	StrikeMaker& cuts(std::vector<V2> c) { a.cut = std::move(c); return *this; }
	StrikeMaker& legs(float w, bool air = false) { a.legs = w; a.air = air; return *this; }
	StrikeMaker& drag(float lead, float lag) { a.lead = lead; a.lag = lag; return *this; }
	StrikeAnim done(float tense = 1.7f, float snap = 2.f) { a.tense = tense; a.snap = snap; a.seal(); return a; }
};

struct ArmHold { // wie eine Waffenart getragen wird
	Grip grip[2]; int main = 1;            // [0] links, [1] rechts; main: fuehrende Hand
	float weight = 1;                      // 1 Schwert, 2 Hammer: traegere Uebergaenge, mehr Nachschwung
	StrikeKey ready, calm, run;            // kampfbereit, entspannt mit gezogener Waffe, im Lauf (nur Arme und Rumpf)
	StrikeKey guard, parry, brace;         // Block, Parade am hoechsten Punkt, Block unter einem Treffer
	StrikeKey charge;                      // Aufladen, voll gespannt
};
struct ArmBook { ArmHold hold; StrikeAnim blow[size_t(Blow::Count)]; bool own = false; }; // own: eigene Datei Private/Arms/<Art>.cpp vorhanden, sonst gilt das Schwert
AETHERIACORE_API const ArmBook& armBook(Arm a);
AETHERIACORE_API const StrikeAnim& strikeAnim(Arm a, Blow b);
inline const ArmHold& armHold(Arm a) { return armBook(a).hold; }

// Was die Figur gerade schlaegt. Fehlt das im FigureInput, leitet die Figur es aus FightState ab.
struct Swing {
	Arm arm = Arm::Sword; Blow blow = Blow::None; float phase = 0; uint8_t count = 0; // count zaehlt Schlaege, damit zweimal derselbe neu beginnt
	float charge = 0;                      // 0..1 gespannt, vor dem Loslassen
	float aim = 0;                         // Hoehe des Ziels in rad, + hinauf: Rumpf und Waffe folgen
	bool drawn = false, ready = false;     // gezogen; ready: kampfbereit statt entspannt
	bool landed = false;                   // Sprungangriff ist unten angekommen
};
} // namespace aether
