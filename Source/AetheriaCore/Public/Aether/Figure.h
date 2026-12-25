// Figuren: Koerperbau, Haltung, Fuss- und Handplatzierung, Stoff und Haar. Reine Darstellung, aendert keinen Spielzustand.
// Haltungen sind Zielwerte (Haende relativ zur Schulter, Fuesse relativ zum Stand) und lassen sich frei ueberblenden.
#pragma once
#include "Aether/Toss.h"
#include "Aether/Game.h"
#include "Aether/Motion.h"

namespace aether {

enum class HairStyle : uint8_t { Swept, Bun, Short, Ponytail, Messy, Braids };
struct Look {
	float h = 1.f, head = 1.07f, bulk = 1.f, chest = 1.f, leg = 1.f;   // Proportionen
	Col skin = hex(0xe8b896), hair = hex(0x2d2530), coat = hex(0x5d7f76), lining = hex(0xe6d8b8), shirt = hex(0xe9dfc6), pants = hex(0x4a4650), boots = hex(0x6b4932), trim = hex(0xc63f26), scarf = hex(0xc63f26);
	int iris = 0; HairStyle style = HairStyle::Swept; bool beard = false, glider = false, scarfOn = false, apron = false, bag = false, cape = false, collar = true; int skirt = 0; /* 0 Mantel offen, 1 Rock, 2 kurz */ float skirtLen = .5f; uint32_t seed = 1; int brow = 0;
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
	float squint = 0, teeth = 0, worry = 0, anger = 0, round = 0; // Mimik des neuen Koerpers, siehe Face
	float reach[2] = {0, 0};           // Schulter vor (+) oder zurueck, Meter
};
struct Joints { Xf hip, spine, chest, neck, head, arm[2], fore[2], hand[2], thigh[2], shin[2], foot[2]; V3 shoulder[2], elbow[2], wrist[2], hipJ[2], knee[2], ankle[2]; Xf waist /* zweiter Lendenwirbel, bei der alten Figur wie spine */; float toe[2] = {0, 0}; };

struct FigureInput {
	const FightState* fight = nullptr; const TossState* toss = nullptr; bool blade = false; const Mover* m = nullptr; const CastState* cast = nullptr; const World* world = nullptr; Act act = Act::Stand; bool seated = false, talking = false, using_ = false, looking = false, listening = false;
	V3 lookAt, useAt; bool reach = false; V3 reachAt[2]; /* genaue Handziele beim Handwerk */ V3 wind; float wet = 0, cycle = 0, emote = 0, react = 0; float weave = -1; float haul = -1, carry = 0; V3 haulAt; /* Lichtfaden Hand ueber Hand einholen: Sekunden seit dem Wurf; Paket in beiden Armen 0..1 */ bool weaveScene = false, kite = false; /* Himmelsband: Zeit seit Beginn; Drachenschnur in der Hand */ bool reduced = false, sturdy = false; /* windfestes Segel */
	const Swing* swing = nullptr; // Waffe und Schlag; fehlt es, gilt fight mit dem Schwert
	const Play* play = nullptr;   // Koerpersprache; fehlt es, folgen Treffer und Niederlage aus fight
};

struct Strand { std::vector<V3> p, q; float seg = .06f; };   // Verlet-Kette
struct ClothSim { int cols = 0, rows = 0; bool closed = false; std::vector<V3> p, q, rest; std::vector<float> lx, ly; };

struct AETHERIACORE_API Figure {
	Look look; Pose pose; Joints j; V3 origin; float yaw = 0;
	float gliderOpen = 0; bool sturdy = false; Xf gliderX; float speed = 0;
	V3 grip[2];                        // Weltposition der Handflaechen (Effekte haengen daran)
	Xf blade; bool bladeOn = false; float bladeK = 0; // Klinge der rechten Hand: Griffmitte, +X zur Spitze; bladeK 1 in der Hand, 0 in der Scheide
	Measure ms; Arm arm = Arm::Sword; Grip hold[2];   // Masse; Waffenart und Griffe links, rechts: takeArm
	Xf weapon[2]; float held[2] = {0, 0};             // Lage je Waffe, 1 in der Faust, 0 am Halteplatz
	Xf sheath() const { return {j.hip.at(V3{.06f, -.235f, .05f} * look.h), j.hip.q * lookQuat(V3{-.80f, -.10f, -.58f}, V3{0, -1, 0})}; }
	const ClothSim& coat() const { return cloth; }
	std::vector<std::pair<V3, uint8_t>> steps; // Fussaufsetzer dieses Bildes: Ort und Material
	explicit Figure(const Look& l = {}) : look(l) {}
	void tick(float dt, const FigureInput& in);
	void build(Geo& out, int lod = 0) const;   // Eckpunkte relativ zu origin
	void reset() { started = false; }
	bool grounded() const { return groundedNow; }
	struct Lock { float a0, z0, a1, z1, lift, tip, w, flex; Col c; };
	bool planted(int i) const { return leg[i].on && leg[i].down; } // Fuss steht fest in der Welt
private:
	// Zustand des Schlags, der Abwehr und der Taten
	V3 bladeLocal{1, 0, 0}; float twoK = 0, dashK = 0, aimK = 0; static Pose blend(const Pose& a, const Pose& b, float k); void armed(Pose& T, float dt, const FigureInput& in, float sp);
	Swing sw; Play pl; void readState(const FigureInput& in); uint64_t stateKey(const FigureInput& in) const;
	bool act(Pose& T, float dt, const FigureInput& in, float sp); void hurt(Pose& T, float dt, const FigureInput& in, float sp); // Taten; Treffer und Atem obenauf
	Quat wTarget[2], wPose[2]; V3 wOff[2], wOffV[2]; Quat wLast[2]; float layK[2] = {0, 0}, gapK = 0, reachIn = 0; bool wHas = false, wSnap = false; // Waffe im Raum der Figur und ihr Ausklang
	float runK = 0, tiredK = 0, headLag = 0; V3 shake; Rng dice{1};
	static float bump01(float x) { return std::sin(kPi * std::sqrt(sat(x))); }
	// Schritte: jeder Fuss steht in der Welt, bis er abhebt
	struct Leg { bool on = false, down = true, air = false; V3 at, from, ankle, off; float yaw = 0, yaw0 = 0, roll = 0, toe = 0, u = 1, len = .2f, arc = .05f, z = 0, zTo = 0, pitch = 0; V3 n{0, 0, 1}; Quat q; } leg[2];
	struct Want { bool plant = false, gait = false; V3 at[2]; float roll[2] = {0, 0}, turn[2] = {0, 0}; float tol = .09f, pace = 1, v = 0, spin = 0; V2 dir{1, 0}; } want; float stopT = 9, goT = 9, stopV = 0, gaitV = 0, pelvisLag = 0; V3 hipLag; bool gaitOn = false;
	void stride(Pose& T, float dt, const FigureInput& in, float sp); void feet(const FigureInput& in, float dt);
	V3 ankleAt(int i, V3 at, float z, V3 n, float yawF, float roll, Quat& q) const;
	float haulK = 0, haulT = 0; V3 haulTo; bool started = false, groundedNow = false; Pose last, was; std::vector<float> off, offV; float offT = 1, offD = .2f, dtWas = 1 / 60.f; uint64_t key = 0; float clock = 0, phase = 0, landC = 0, landV = 0, rollT = 9, blink = 2, blinkT = 9, idleT = 0; V3 vSm, aSm, vPrev; float yawPrev = 0, yawRate = 0; Spring lean, bankS, packS, bagS; float kickSide = 1; Move prevMode = Move::Air; float useK = 0, castK = 0, lookK = 0, talkK = 0; V3 lookSm; float pelvisDrop = 0; float turnLag = 0;
	struct FootLock { V3 at; float z = 0; V3 n{0, 0, 1}; bool on = false; float k = 0; } fix[2];
	struct Hold { V3 at, from, to; float t = 1; bool init = false; } grab[4]; int lastHold = 0;
	V3 rideWas; float rideYawWas = 0; bool wasClimb = false; float swapT = 9; V3 swapF[2], swapH[2], lastOrigin;
	ClothSim cloth, cape; Xf legWas[4]; bool legHas = false; Strand tail, tail2, scarf[2], band, ties; Spring3 hairF, hairB; V3 hairOff, hairOffB; float simAcc = 0; float sub = 0;
	void target(Pose& T, float dt, const FigureInput& in);
	void solve(const FigureInput& in, float dt);
	void simulate(float dt, const FigureInput& in);
	void initCloth();
};

} // namespace aether
