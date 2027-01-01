// Figuren: Koerperbau, Haltung, Fuss- und Handplatzierung, Stoff und Haar. Reine Darstellung, aendert keinen Spielzustand.
// Haltungen sind Zielwerte (Haende relativ zur Schulter, Fuesse relativ zum Stand) und lassen sich frei ueberblenden.
#pragma once
#include "Aether/Toss.h"
#include "Aether/Game.h"
#include <memory>

namespace aether {

enum class HairStyle : uint8_t { Swept, Bun, Short, Ponytail, Messy, Braids };
struct BodyFit;
struct Look {
	float h = 1.f, head = 1.07f, bulk = 1.f, chest = 1.f, leg = 1.f;   // Proportionen
	Col skin = hex(0xe8b896), hair = hex(0x2d2530), coat = hex(0x5d7f76), lining = hex(0xe6d8b8), shirt = hex(0xe9dfc6), pants = hex(0x4a4650), boots = hex(0x6b4932), trim = hex(0xc63f26), scarf = hex(0xc63f26);
	int iris = 0; HairStyle style = HairStyle::Swept; bool beard = false, glider = false, scarfOn = false, apron = false, bag = false, cape = false, collar = true; uint8_t segel = 0; /* Gleiter in einem Stoff des Turms, turmSegel */ int skirt = 0; /* 0 Mantel offen, 1 Rock, 2 kurz */ float skirtLen = .5f; uint32_t seed = 1; int brow = 0;
};
AETHERIACORE_API Look playerLook(int slot);
AETHERIACORE_API Look npcLook(int style);

// Nur floats: Haltungen werden als Zahlenreihe ueberblendet. Drehungen: x Neigung rechts, y Neigung zurueck, z Drehung rechts.
struct Pose {
	V3 hip, bodyR, hipR, spineR, chestR, neckR, headR;
	V3 hand[2], handR[2], elbow[2];    // [0] links, [1] rechts; vor, aussen, oben; Einheit Armlaenge ab Schulter
	V3 foot[2], knee[2]; float footP[2], footY[2], toe[2], shrug[2];
	float curl[2][5]; float handIk[2], footIk[2];
	float open = .93f, smile = .15f, mouth = 0, brow = 0; V2 gaze;
};
struct Joints { Xf hip, spine, chest, neck, head, arm[2], fore[2], hand[2], thigh[2], shin[2], foot[2]; V3 shoulder[2], elbow[2], wrist[2], hipJ[2], knee[2], ankle[2]; };

struct Leine; struct FigureInput {
	const FightState* fight = nullptr; const TossState* toss = nullptr; bool blade = false; Arm arm = Arm::Sword; V3 aim{1, 0, 0}; const Mover* m = nullptr; const CastState* cast = nullptr; const World* world = nullptr; Act act = Act::Stand; bool seated = false, talking = false, using_ = false, looking = false, listening = false;
	V3 lookAt, useAt; bool reach = false; V3 reachAt[2]; /* genaue Handziele beim Handwerk */ V3 wind; float wet = 0, cycle = 0, emote = 0, react = 0; float weave = -1; float haul = -1, carry = 0; V3 haulAt; /* Lichtfaden Hand ueber Hand einholen: Sekunden seit dem Wurf; Paket in beiden Armen 0..1 */ const Leine* leine = nullptr; /* haelt eine Angel, siehe Angeln.h */ bool weaveScene = false, kite = false; /* Himmelsband: Zeit seit Beginn; Drachenschnur in der Hand */ bool reduced = false, sturdy = false; /* windfestes Segel */
};

struct Strand { std::vector<V3> p, q; float seg = .06f; };   // Verlet-Kette
struct ClothSim { int cols = 0, rows = 0; bool closed = false; std::vector<V3> p, q, rest; std::vector<float> lx, ly; };

struct AETHERIACORE_API Figure {
	Look look; Pose pose; Joints j; V3 origin; float yaw = 0;
	float gliderOpen = 0; bool sturdy = false; Xf gliderX; float speed = 0;
	V3 grip[2];                        // Weltposition der Handflaechen (Effekte haengen daran)
	float firm[2] = {0, 0}; bool onStage = false; // Hand liegt an etwas Festem (Waffe, Griff, Werkstueck); onStage: Koerper zeichnet die Buehne (HeroStage.h), hier bleibt nur der Gleiter
	std::shared_ptr<const BodyFit> leib; // der gezeichnete Koerper: die Waffe bleibt in seiner Reichweite (heroReach)
	Xf blade; bool bladeOn = false; float bladeK = 0; // Klinge: Griffmitte, +X zur Spitze; bladeK 1 in der Hand, 0 in der Scheide
	Arm arm = Arm::Sword; Xf blade2; float chainK = 0 /* Kettensichel: so weit ist die Klinge aus der Hand, in Metern */, drawK = 0; // gefuehrte Art; zweite Klinge in der Linken; Bogen: so weit ist die Sehne gezogen
	Xf stow(int which = 0) const; float gripGap() const; // Platz am Koerper; Abstand der zweiten Hand am Schaft
	Xf onHip, onChest, onPack; bool packOn = false; V2 packForm{1, 1} /* Dicke und Laenge der Gleiterrolle als Faktor */; bool calm = false; // von der Buehne: Versatz von Becken und Brust gegen j, Platz der Gleiterrolle im Raum der Brust; calm: steht still und tut nichts
	// Am Fels: Griffpunkt von Hand oder Fuss q (0, 1 Haende, 2, 3 Fuesse; links, rechts) mit Wandnormale; Rueckgabe 0 frei .. 1 fest. unterwegs: der Griff wechselt gerade
	float wallHold(int q, V3& at, V3& n, bool* unterwegs = nullptr) const { at = hold[q].at; n = hold[q].n; if (unterwegs) *unterwegs = hold[q].t < 1; return hold[q].init ? wallK : 0.f; }
	float traegt(int i) const { return schwung[i].last; } // so sehr haelt dieses Bein das Becken unten: steigt und faellt ueber eine Zehntelsekunde, sonst schnellt der Koerper hoch, sobald der Ballen sich loest
	float wallFirm(int q) const { return hold[q].t >= 1 ? 1.f : std::max(1 - smooth(0, .5f, hold[q].t), smooth(.5f, 1, hold[q].t)); } // ein Fuss, der umsetzt, zieht das Becken nicht mehr
	float watch() const { return lookK; } // so sehr folgt der Kopf einem Ziel
	Xf hipAt() const { return j.hip * onHip; } Xf chestAt() const { return j.chest * onChest; } Xf packAt() const;
	Xf sheath() const { const Xf hip = hipAt(); return {hip.at(V3{.06f, -.235f, .05f} * look.h), hip.q * lookQuat(V3{-.80f, -.10f, -.58f}, V3{0, -1, 0})}; }
	const ClothSim& coat() const { return cloth; }
	std::vector<std::pair<V3, uint8_t>> steps; // Fussaufsetzer dieses Bildes: Ort und Material
	explicit Figure(const Look& l = {}) : look(l) {}
	void tick(float dt, const FigureInput& in);
	void build(Geo& out, int lod = 0) const;   // Eckpunkte relativ zu origin
	void reset() { started = false; }
	bool grounded() const { return groundedNow; }
	struct Lock { float a0, z0, a1, z1, lift, tip, w, flex; Col c; };
private:
	void wield(Pose& Q, const Pose& T, const FigureInput& in, float sp, float dt, V3& bd, float& two); void wieldNeu(Pose& Q, const Pose& T, const FigureInput& in, float sp, float dt, V3& bd, float& two); // FigureArmsNeu.cpp
	V3 bladeLocal{1, 0, 0}, bladeLeft{1, 0, 0}, bladeEdge{0, 0, 1}, bladeEdge2{0, 0, 1}; float twoK = 0, dashK = 0, aimK = 0; static Pose blend(const Pose& a, const Pose& b, float k); void armed(Pose& T, float dt, const FigureInput& in, float sp);
	static float bump01(float x) { return std::sin(kPi * std::sqrt(sat(x))); }
	float dreh = 0, haulK = 0, haulT = 0; V3 haulTo; bool started = false, groundedNow = false; Pose delta, last; float offT = 1, offD = .2f; uint32_t key = 0; float clock = 0, phase = 0, landC = 0, landV = 0, rollT = 9, blink = 2, blinkT = 9, idleT = 0; V3 vSm, vPrev; float yawPrev = 0, yawRate = 0; Spring lean, bankS, packS, bagS; float kickSide = 1; Move prevMode = Move::Air; float useK = 0, castK = 0, lookK = 0, talkK = 0; V3 lookSm; float pelvisDrop = 0; float gait = 0, gaitV = 0; V2 gaitD{1, 0}; /* so weit im Schritt, letztes Tempo und Richtung: der Schritt klingt aus */
	struct FootLock { V3 at; float z = 0; V3 n{0, 0, 1}; bool on = false; float k = 0; } fix[2]; struct Schwung { V3 ab, abV, ziel; float last = 1, lastV = 0; } schwung[2]; Spring schrittX, schrittY, schrittV; Spring3 armX[2], zugX, zugH; /* Richtung und Tempo des Schritts, die Haende dabei und der Leib am Fels, weich nachgefuehrt */ /* Fuss in der Luft: Abstand zu seinem Platz im Schritt, dessen Tempo, letzter Platz; so viel Last traegt er */
	struct Hold { V3 at, from, to, n, nf, nt; /* Ort und Wandnormale des Griffs */ float t = 1, T = .14f /* Dauer des Umgreifens */; bool init = false; } hold[4]; /* Haende, dann Fuesse */ int lastHold = 0; float wallK = 0, leapT = 9, wallIn = 0; V3 climbHand, climbFoot; V3 ledge[2]; bool ledgeOn = false;
	V3 rideWas; float rideYawWas = 0; bool wasClimb = false; float swapT = 9; V3 swapF[2], swapH[2], lastOrigin;
	ClothSim cloth, cape; Xf legWas[4]; bool legHas = false; Strand tail, tail2, scarf[2], band, ties; Spring3 hairF, hairB; V3 hairOff, hairOffB; float simAcc = 0;
	void target(Pose& T, float dt, const FigureInput& in);
	void solve(const FigureInput& in, float dt);
	void simulate(float dt, const FigureInput& in);
	void flesh(Geo& out, int lod) const; void sail(Geo& out, int lod) const;
	void initCloth();
};

} // namespace aether
