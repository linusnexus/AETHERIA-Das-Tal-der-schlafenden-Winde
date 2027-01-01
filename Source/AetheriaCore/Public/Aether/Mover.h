// Figurenbewegung: Laufen, Springen, Gleiten, Klettern, Schwimmen, Tauchen.
// Bildratenunabhaengig (feste Teilschritte), dieselbe Logik fuer Spieler, Bewohner und Tests.
#pragma once
#include "Aether/World.h"

namespace aether {

struct AETHERIACORE_API Wind {
	V2 dir{.8f, .6f}; float strength = 1; float time = 0;
	float gust(V2 p) const;             // 0..1, gleiche Formel wie AeGust im Shader
	V3 at(V3 p) const;                  // m/s
};
struct Updraft { std::string id; V3 a, b; float r = 5, speed = 7; bool on = true; float swirl = 0; /* > 0: enger Schacht, der Gleiter kreist mit diesem Halbmesser um die Achse */ uint8_t who = 0; /* 1: nur der Gleiter, 2: nur der freie Fall */ };

enum class Move : uint8_t { Ground, Air, Glide, Climb, Mantle, Swim, Slide, Swing, Chute /* in der Talrutsche */, Sit /* auf Bank oder Beckenrand */, Ride /* auf dem Sonnengreif */ };
enum class Ev : uint8_t { Jump, Land, HardLand, Kick, KickPerfect, GlideOpen, GlideClose, Grab, ClimbLeap, Mantle, Splash, Surface, Dive, Respawn, Release, Dash /* Windsprung */, ChuteIn, ChuteOut, Sit, Rise, RideOn, RideOff, WingUp /* hebt ab */, WingDown /* setzt auf */ };
struct MoveEvent { Ev e; V3 p; V3 d; float k = 0; uint8_t mat = 0; };

struct MoveInput {
	V3 wish;                 // gewuenschte Richtung in Weltkoordinaten, Laenge 0..1
	V2 stick;                // Rohwert (x rechts, y vor) fuer Klettern und Gleiten
	V3 look{1, 0, 0};        // Blickrichtung (Tauchen)
	V3 face;                 // gesetzt: Die Figur blickt dorthin und geht auch seitwaerts und rueckwaerts (festgehaltenes Ziel)
	bool sprint = false, walk = false, jump = false /* Druckflanke */, jumpHeld = false, glide = false /* Druckflanke */, drop = false /* Druckflanke: loslassen */, dive = false, dash = false /* Druckflanke */;
};

struct BandPath; struct ChutePath;
struct MoveEnv { const World* world = nullptr; const Wind* wind = nullptr; const std::vector<Updraft>* updrafts = nullptr; float wet = 0; bool gliderUnlocked = true; bool kampf = false; /* im Kampf ist die Figur schneller auf den Beinen */ float ease = 1; /* Ausdauerverbrauch: nach einem Fest geht alles leichter */ const BandPath* band[2] = {}; /* tragende Himmelsbaender */ float sail = 0; /* 1: windfestes Segel, sinkt langsamer, haelt Kurs in Boeen */ int dashes = 1; /* Windspruenge, bis der Fuss wieder Halt braucht */ const ChutePath* chute = nullptr; /* Talrutsche, sobald sie steht */ };

struct AETHERIACORE_API Mover {
	// Jede Konstante einzeln: MSVC lehnt mehrere in einer Erklaerung ab, wenn die Klasse exportiert wird (C2487)
	static constexpr float R = .28f;
	static constexpr float H = 1.72f;
	static constexpr float kStep = .48f;
	static constexpr float kGravity = 14.f;
	static constexpr float kJumpV = 6.05f;
	// Tempo in m/s. Unterwegs gemaechlich, damit die Welt gross bleibt (Wunsch des Nutzers); im Kampf so schnell, wie die Hueter abgestimmt sind
	static constexpr float kLauf = 3.6f, kSprint = 5.6f, kLaufKampf = 4.3f, kSprintKampf = 7.2f, kSprintZehrt = .07f, kSprintZehrtKampf = .035f;
	static constexpr float kDashLen = .19f; // Windsprung: Dauer
	static constexpr float kDashV = 27.f; // Tempo
	static constexpr float kDashSafe = .27f; // so lange trifft nichts
	static constexpr float kDashRest = .42f; // Pause
	static constexpr float kKickLen = 22.f / 60.f;
	// Ausdauer kommt erst nach einer Atempause zurueck, im Stehen und Gehen schneller als im Laufen: leer bis voll rund 9 und 13 Sekunden
	static constexpr float kAtemPause = .9f, kAtemRuhe = .125f, kAtemLauf = .08f, kAtemSitz = .25f, kAtemKampf = .28f; // im Kampf ohne Pause: darauf sind Hueter und Nachtwesen abgestimmt
	float eile = 0; // 0 unterwegs .. 1 im Kampf
	float atemT = 10, atemWar = 1; // seit der letzten Anstrengung (s), Stand im Bild davor: auch Block, Hieb und Kraft setzen die Pause neu
	float atem(float wieSchnell) const { const float ruhig = atemT > kAtemPause ? wieSchnell : 0; return ruhig + (kAtemKampf - ruhig) * eile; }
	V3 p, v; float yaw = 0; Move mode = Move::Air;
	V3 groundN{0, 0, 1}, wallN{-1, 0, 0}; uint8_t groundMat = 0; float groundZ = 0;
	float airTime = 0, modeTime = 0, stamina = 1, breath = 1, kickT = 10.f, bank = 0, pitch = 0, landImpact = 0, grav = 1, /* Schwere, in Nyxars Halle geringer */ updraftK = 0, waterZ = -1e9f;
	bool kickUsed = false, onLadder = false; V3 swingAnchor; float swingRope = 0; V3 kickDir; V3 mantleFrom, mantleTo; V3 lastSafe; V2 climbVel;
	float dashT = 10.f, driveT = -1; int dashLeft = 1; V3 dashDir{1, 0, 0}, drive; // drive: Schwung eines Hiebs, solange driveT laeuft
	float chuteS = 0, chuteV = 0, chuteA = 0, chuteW = 0, chuteFree = 0; // Talrutsche: Weg, Tempo, Winkel auf der Glasur (rechts +) und seine Aenderung. climbVel.x ist hier die Haltung: 1 geduckt, -1 bremst
	V3 seatP, seatFrom; float seatYaw = 0, seatK = 0; bool seatWade = false, rising = false; // Sitzen: Fusspunkt, woher, 0 steht .. 1 sitzt
	bool rideAir = false; float rideV = 0, rideKraft = 1, rideFlap = 0, rideWild = -1, rideBal = 0; // Reiten: in der Luft, Tempo entlang der Bahn, Ausdauer und Schlag des Greifs; erster Ritt: Sekunden (-1: gezaehmt), Gleichgewicht -1..1. p ist der Fusspunkt des Greifs, bank und pitch (Bahnwinkel) gehoeren ihm
	std::vector<MoveEvent> events;

	bool rideHinten = false; void mitreiten(const Mover& lenker), uebernehmen(); // zweiter Sitz: Ort und Haltung kommen Bild fuer Bild vom Lenker (Greif::mitreiter); faellt der weg, lenkt man selbst
	void teleport(V3 pos, float y) { rideHinten = false; p = pos; v = {}; yaw = y; mode = Move::Air; mit = false; lastSafe = pos; airTime = 0; acc = 0; rideAir = false; rideWild = -1; dashT = 10; driveT = -1; dashBuf = 0; chuteV = chuteA = chuteW = 0; }
	void tick(float dt, const MoveInput& in, const MoveEnv& env);
	void swing(V3 anchor) { swingAnchor = anchor; swingRope = std::max(2.4f, dist(anchor, hand()) * .94f); if (mode == Move::Ground || mode == Move::Slide) { v.z = std::max(v.z, 5.2f); p.z += .1f; } set(Move::Swing); kickUsed = false; }
	void release() { if (mode != Move::Swing) return; set(Move::Air); airTime = .2f; kickUsed = false; noGrab = .25f; v = v * 1.06f + V3{0, 0, 1.6f}; emit(Ev::Release, p, v); }
	// Mitfahren: Fahrzeug bewegt sich von a nach b, die Figur bleibt an ihrer Stelle darin. rideP und rideYaw zaehlen mit, damit Standfuesse mitfahren.
	V3 rideP; float rideYaw = 0;
	void ride(const Xf& a, const Xf& b) { const V3 q = b.at(a.toLocal(p)); const float d = wrapPi(yawOf(b.at({1, 0, 0}) - b.p) - yawOf(a.at({1, 0, 0}) - a.p)); rideP += q - p; rideYaw += d; p = q; yaw = wrapPi(yaw + d); }
	bool sit(V3 at, float y, V3 stand, bool wade) { if (mode != Move::Ground) return false; seatP = at; seatFrom = p; seatYaw = y; seatWade = wade; seatK = 0; rising = false; riseTo = stand; v = {}; set(Move::Sit); emit(Ev::Sit, at, yawDir(y), wade ? 1.f : 0.f); return true; }
	void mount(V3 at, float y, bool air, bool wild, float kraft); bool dismount(const World& w); // Ritt.cpp. dismount: nur am Boden, sonst false
	// Bewegtes Land (Fahrt.h): solange mit gilt, laeuft v gegen den Untergrund, und trag() nimmt Ort, Blick und alles Gemerkte in Ruhelage mit. ab() gibt dem Koerper das Tempo des Landes mit
	bool mit = false; void trag(const Fahrt& a, const Fahrt& b); void an(const Fahrt& f), ab(const Fahrt& f); void setz(const Fahrt& f, V3 ruhe, float y); V3 ruhe(const Fahrt& f) const; void folgt(bool auf) { if (mit != auf) mitW = {1e9f, 0, 0}; mit = auf; } /* fremde Figur: steht laut Meldung darauf */ // setz: teleport in Ruhelage; ruhe: wo in Ruhelage steht die Figur
	V3 hand() const { return p + V3{0, 0, 1.75f}; }
	bool grounded() const { return mode == Move::Ground || mode == Move::Slide; }
	V3 center() const { return p + V3{0, 0, H * .5f}; }
private:
	V3 mitR, mitW; /* zuletzt gesetzte Ruhelage und ihr Ort: wer stillsteht, wird nicht gerundet und wandert nicht */ V3 riseTo; float acc = 0, dashBuf = 0, coyote = 0, jumpBuf = 0, grabT = 0, safeT = 0, noGrab = 0; bool kickPending = false, kickPerfect = false;
	std::vector<Contact> cs;
	void step(float dt, const MoveInput& in, const MoveEnv& e, bool first);
	bool probeGround(const World& w, float up, float down, float& z, V3& n, uint8_t& m, uint8_t* flags = nullptr) const;
	void depenetrate(const World& w, float lift);
	bool findWall(const World& w, V3 toward, float reach, V3& n, V3& at, uint8_t& f);
	bool tryMantle(const World& w); bool tryChute(const MoveEnv& e); void slideOn(float dt, const MoveInput& in, const MoveEnv& e); void sitOn(float dt, const MoveInput& in); void rideOn(float dt, const MoveInput& in, const MoveEnv& e, V3 up); void rideHit(const World& w);
	void set(Move m) { if (mode != m) { mode = m; modeTime = 0; rideHinten = false; } } void absprung(V3 f, float seite);
	void emit(Ev ev, V3 at, V3 d = {}, float k = 0, uint8_t m = 0) { events.push_back({ev, at, d, k, m}); }
};

// Folgt einer Wegpunktliste mit normaler Steuereingabe (Bewohner, Tests).
struct AETHERIACORE_API Walker {
	std::vector<V3> path; size_t i = 0; float stuck = 0, best = 1e9f; bool failed = false; bool agile = false; // agile: weicht Hindernissen aus und springt
	void start(std::vector<V3> pts) { path = std::move(pts); i = 0; stuck = 0; best = 1e9f; failed = false; }
	bool done() const { return i >= path.size(); }
	MoveInput drive(const Mover& m, float dt, bool run);
};

} // namespace aether
