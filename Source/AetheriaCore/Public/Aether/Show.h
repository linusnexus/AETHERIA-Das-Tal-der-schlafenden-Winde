// Darstellung: verbindet Spielzustand mit Figuren, Maschinen, Effekten, Kamera, Licht und Klangereignissen. Aendert keine Spielregeln.
#pragma once
#include "Aether/Lichterzug.h"
#include "Aether/Aurelion.h"
#include "Aether/Figure.h"
#include "Aether/Greif.h"
#include "Aether/Grove.h"
#include "Aether/Options.h"
#include "Aether/Stage.h"
#include <array>
#include <map>

namespace aether {

struct CamState { V3 p; Quat q; float fov = 78; float scharf = 0, tief = 0; /* Film: so weit weg ist es scharf (m), so stark verschwimmt der Rest 0..1 */ };   // +X der Drehung zeigt nach vorn
inline float viewFov(float fov, float w, float h) { return 2.f * std::atan(std::tan(rad(fov) * .5f) * std::max(1.f, w / h / (16.f / 9.f))) * 180.f / kPi; } // breite Bildschirme sehen mehr, nicht weniger Hoehe
struct CamInput { float yaw = 0, pitch = 0, zoom = 0; V2 pan; bool build = false, telescope = false, title = false; int eye = 0; V3 eyeAt, eyeTo; /* Bauvorschau aus Augenhoehe: 1 vor der Tuer, 2 im Raum */ int talk = -1; /* wer im Gespraech gegenuebersteht */ bool frage = false; /* unten liegt das Antwortblatt */ const CamState* fixed = nullptr; /* steht fest: der Baukasten rechnet sein Bild selbst */ };
struct Ghost { bool on = false, ok = false; int variant = -1, color = 0; std::string kind; V3 p; float yaw = 0; std::vector<V3> path; }; // Bauvorschau
struct Game; AETHERIACORE_API void annexEye(const Game& g, const Ghost& q, int view, V3& at, V3& to);
struct Cue { std::string id; V3 p; float vol = 1, pitch = 1; bool flat = false; double at = 0; float muf = -1; int var = -1; }; // einmaliger Klang; at: geplante Zeit auf Show::now, 0 = sofort; muf: Waende dazwischen 0..1, var: Fassung (beides setzt Show::hark)
struct LoopVoice { const char* id = ""; V3 p; float vol = 0, pitch = 1, muffle = 0; bool flat = false; };
constexpr int kBlastLure = 100; constexpr size_t kLoopSlots = 24, kCueMax = 160; // feste Plaetze der Dauerklaenge (Show::loops und Mixer), Einsaetze je Rechenschritt

// Reihenfolge ist Vertrag mit AeVfx in Shaders/AetherSurface.ush (uv.x = Art * 4 + x, uv.y = Daten * 4 + y; Daten = Zerfall 0..15 + 16 * Saat)
enum class Fx : uint8_t { Puff, Stroke, Drop, Ring, Leaf, Streak, Wing, Ice, Band, Ink, Halo, Stain, Chip, Thread, Weave, Aurora, Sheen, Blade, Flare, Ghost, Shock, Beam, Crescent, Ray, Count }; // Weave, Aurora, Sheen, Ray: uv.y laeuft als Laenge durch, Zustand liegt in der Farbe
struct Particle { V3 p, v; float age = 0, life = 1, size = .1f, grow = 0, drag = 1, grav = 0, rot = 0, spin = 0, wind = 0; Col c; Fx k = Fx::Puff; float stretch = 0, floor = -1e9f; uint8_t seed = 0; };
struct Stroke { std::vector<V3> pts; V3 n; float w = .1f, age = 0, life = .5f, reveal = .1f, tear = 1; Col c; Fx k = Fx::Stroke; bool face = false, hot = false; /* leuchtet selbst */ V3 drift; float grow = 0; uint8_t seed = 0; };

struct Mark { std::vector<V3> pts; Col c; float w = .03f; };                      // Hilfslinie im Raum (Baumodus)

struct AETHERIACORE_API Vfx {
	std::vector<Particle> ps; std::vector<Stroke> st; Rng rng{77}; float density = 1, glow = 1; bool reduced = false;
	V3 origin;                      // Bezugspunkt der Geometrie
	std::vector<Light> lights;      // kurzlebige Lichter dieses Bildes
	float shade = 1;                // 1 Sonne, kleiner im Schatten
	std::vector<Mark> marks;
	struct Wave { int route; float s, age, amp; }; std::vector<Wave> waves; // Wellen im Himmelsband
	V3 push; float pushT = 9;       // Druckwelle im Gras: Mitte und Alter
	void init(const World& w);
	void effect(const Game& g, const GameEvent& e);
	void move(const Game& g, const Figure& f, const Mover& m, const MoveEvent& e);
	void figure(const Game& g, const Figure& f, const Mover& m, const CastState* c, float dt, size_t slot);
	// Nachtwache, siehe VfxFight.cpp
	std::string me; /* Player::id vor diesem Bildschirm, sieht nur die eigene Beute */ void fight(const Game& g, const Figure& f, int pl, bool local, float dt); bool fightEffect(const Game& g, const GameEvent& e); void beasts(const Game& g, V3 cam, float dt); void lure(const Game& g, V3 cam, float dt); Mesh shell; float kickCam = 0; /* Stoss fuer die Kamera, holt Show ab */ struct Blast { int kind = 0; V3 p, d; float k = 1; float pitch = 1; }; /* kind: 0..12 Hiebe, 20 + 4 * Art + 0..3 Nachtwesen, 40..57 Waffenarten, ab kBlastLure Lockfeuer */ std::vector<Blast> blasts; /* Klangausloeser dieses Bildes: Hieb, Einschlag */
	void arms(const Game& g, int local, V3 cam, float dt); // Waffenarten, siehe VfxArms.cpp
	static Xf ringXf(V3 c, V3 axis, float spin); // Mondring in der Luft
	std::vector<V3> tips; // Spitze der Waffe je Spieler, setzt Show
	// Lichtkruege und Wurfbahn, siehe VfxToss.cpp
	bool faunaEffect(const Game& g, const GameEvent& e); void fauna(const Game& g, V3 cam, float dt); struct BeastFx { uint8_t id = 0; Mood mood = Mood::Rest; bool hop = false; float step = 0, paw = 0; std::vector<V3> trail; }; std::vector<BeastFx> bf; // Tiere, siehe VfxFauna.cpp
	bool errandEffect(const Game& g, const GameEvent& e); void errand(const Game& g, V3 cam, float dt); // Bitten der Dorfleute, siehe VfxErrand.cpp
	bool storyEffect(const Game& g, const GameEvent& e); void story(const Game& g, V3 cam, float dt); // Auftakt der Geschichte, siehe VfxStory.cpp
	bool taleEffect(const Game& g, const GameEvent& e); void tale(const Game& g, V3 cam, float dt); struct Shade { std::vector<Vertex> v; std::vector<uint32_t> i; V3 at; float k = 1; }; std::vector<Shade> shades; // Nachklaenge, siehe VfxTale.cpp
	bool nyxEffect(const Game& g, const GameEvent& e); void nyxStomp(const Game& g, V3 p, float k); void nyx(const Game& g, V3 cam, float dt); void nyxBuild(const Game& g, const CamState& cam, Mesh& M) const; // Nyxar, siehe VfxBoss.cpp
	bool aurEffect(const Game& g, const GameEvent& e); void aur(const Game& g, const AurView& v, V3 cam, float dt); void aurBuild(const Game& g, const CamState& cam, Mesh& M) const; void aurGust(const Game& g, V3 p); V3 aurMouth; // Aurelion, siehe VfxAurelion.cpp
	bool rissEffect(const Game& g, const GameEvent& e); void riss(const Game& g, V3 cam, float dt); float rissT = 0; // RissFx.cpp
	bool turmEffect(const Game& g, const GameEvent& e); void turm(const Game& g, V3 cam, float dt); float turmT = 0, wolkeT = 0; // Turm der Winde, siehe TurmFx.cpp
	bool greifEffect(const Game& g, const GameEvent& e); void greif(const Game& g, const GreifSicht& s, const GreifKoerper& k, V3 cam, float dt); bool greifLuft = false; float greifT[3] = {}; // Lichtstaub, Bodenstaub, siehe VfxGreif.cpp
	bool groveEffect(const Game& g, const GameEvent& e); void grove(const Game& g, V3 cam, float dt); struct GroveFx { struct Ring { V3 p; float r0, r1, w, life, t; Col c; }; std::vector<Ring> rings; std::vector<BeamLeg> legs; float yaw[kMirrors] = {}; float t = 1e3f, run = 0; bool seen = false; } gf; // Lichtbaum, siehe VfxGrove.cpp: Lichtbahnen, gezeigte Stellung der Spiegel (setzt Show), Weg der Lichtspitze
	bool tossEffect(const Game& g, const GameEvent& e); void tosses(const Game& g, V3 cam, float dt); struct Aim { float k = 0; bool hot = false; std::vector<V3> pts, rim; V3 end, n{0, 0, 1}; } aim; // aim: Zielbahn der eigenen Figur
	void ambient(const Game& g, V3 cam, V3 fwd, float dt);
	void tick(const Game& g, float dt);
	void unpack(V3 p);                              // Frachtpaket geht auf
	void amboss(V3 p, V3 v) { sparks(p, v, 16, 1.5f, .55f, hex(0xffa040), .022f); } // Hammerschlag in der Hauptschmiede
	void sky(const Game& g, V3 cam, float dt);      // Himmelsband, siehe VfxBand.cpp
	void build(const Game& g, const std::vector<Figure>& pl, const CamState& cam, Geo& out) const; // Eckpunkte relativ zu origin
	void solids(const Game& g, Geo& out) const;     // Wurzeln, Steine: feste Koerper in Weltkoordinaten
	uint32_t solidKey(const Game& g) const;         // aendert sich, wenn solids neu gebaut werden muss
	V3 fall() const { return fallBase; }
	float roofAt(float x, float y) const;           // hoechste Flaeche ueber (x, y), aus dem Umgebungsraster
private:
	V3 fallBase; std::vector<V3> smoke; std::vector<std::pair<V3, float>> hearth; std::vector<float> own; float spoutT = 0; /* Kamine der Doerfer und der eigenen Haeuser */ struct Cell { int x = 1 << 30, y = 0; float z = 1e9f; }; std::vector<Cell> roof; int scan = 0; float acc[40] = {}; void steam(const Game& g, V3 cam, float dt, float D); struct Sheen { V3 p, n; bool ok = false, sea = false; }; std::vector<Sheen> sheen; int scan2 = 0, bandWas = -1; float bandT = 1e3f; void skyBuild(const Game& g, const std::vector<Figure>& pl, const CamState& cam, Mesh& M) const; bool rainEdge = false;
	struct Edge { V3 a, b; float t = 0, k = 1; }; struct FigFx { std::vector<V3> tip[2]; float t = 0, step = 0, drip = 0, wake = 0; std::vector<Edge> edge; uint8_t count = 0; bool swung = false, landed = false, full = false, air = false; float ghost = 0, mote = 0, heat = 0, ping = 9; V3 cord[6], cordV[6]; bool cordOn = false; };
	struct GhostFx { std::vector<V3> p, n; std::vector<uint32_t> i; V3 at; float t = 0, life = .34f; Col c; }; std::vector<GhostFx> ghosts; struct Decal { std::vector<V3> pts; float r = 1, t = 0, life = 1; Col c; uint8_t seed = 0; }; std::vector<Decal> decals; struct Glint { V3 p; Col c; float r = 4, pow = 1, t = 0, life = .2f; }; std::vector<Glint> glints; struct MobFx { uint8_t id = 0; MobSt st = MobSt::Count; float t = 0; }; std::vector<MobFx> mf;
	void flare(V3 p, float size, float life, Col c, float turn = -9); void lring(V3 p, V3 n, float r0, float r1, float w, float life, Col c, float a0 = 0, float a1 = kTau, float rise = 0); void glint(V3 p, Col c, float r, float pow, float life); void beam(V3 p, float h, float w, float life, Col c); void decal(V3 p, float r, float life, Col c, const Game& g); void fightBuild(const Game& g, const std::vector<Figure>& pl, const CamState& cam, Mesh& M) const; std::vector<FigFx> ff; float fire = 0, crowd = 0, dimK = 1; /* crowd: Treffer der letzten Augenblicke; dimK daempft ihre Blitze, damit man die Figur noch sieht */
	struct ArmLater { float t = 0; ArmCue c; V3 p = {}; }; std::vector<ArmLater> later; struct ArmTail { uint32_t id = 0; std::vector<V3> p; Col c; float w = .1f, fade = 0, acc = 0; }; std::vector<ArmTail> armTails; uint32_t armSeen = 0; V3 tipOf(int i, V3 or_) const { return i >= 0 && i < int(tips.size()) && len(tips[size_t(i)]) > 0 ? tips[size_t(i)] : or_; } // Spitze der Waffe je Spieler
	static Col armCol(const Game& g, int pl, Arm a, bool second); void armFire(const Game& g, const ArmCue& c, bool local); void armLand(const Game& g, const ArmLater& L, bool local); void armBuild(const Game& g, const CamState& cam, Mesh& M) const; void armFireNeu(const Game& g, const ArmCue& c, bool local); void armLandNeu(const Game& g, const ArmLater& L, bool local); bool armNoteNeu(const Game& g, const ArmCue& c, bool mine); bool armShotNeu(const Game& g, const ArmShot& s, ArmTail& q, float dt); void armFieldNeu(const Game& g, const ArmField& f, float dt); void armBuildNeu(const Game& g, const CamState& cam, Mesh& M) const; /* die Arten ab der Streitaxt, VfxArmsNeu.cpp */ void bolt(V3 a, V3 b, float w, Col c, Col hot); void burstStar(V3 p, V3 n, float R, int rays, Col a, Col b, float life); void motes(V3 p, int n, float spread, V3 v, float speed, float life, Col a, Col b, float size); void crack(const Game& g, V3 p, float R, int arms, Col hot, V3 along = {}); void impact(const Game& g, V3 p, float R, Col a, Col b, bool local);
	struct PotFx { uint8_t id = 0; float t = 0, gone = 0, acc = 0; std::vector<V3> tail; }; std::vector<PotFx> pf; struct PoolFx { V3 p; float acc = 0; std::vector<V3> pts; }; std::vector<PoolFx> pls; void tossBuild(const Game& g, const CamState& cam, Mesh& M) const;
	float taleT = 1e3f, riseT = 1e3f; void storyBuild(const Game& g, const CamState& cam, Mesh& M) const; void groveBuild(const Game& g, const CamState& cam, Mesh& M) const;
	struct Patch { V3 p; float r = 0; std::vector<V3> pts; bool ok = false; }; std::vector<Patch> patches;
	bool every(int slot, float rate, float dt) { acc[slot] += rate * dt; if (acc[slot] < 1) return false; acc[slot] = std::min(acc[slot] - 1.f, 24.f); return true; }
	Particle& add(Fx k, V3 p, V3 v, float life, float size, Col c);
	Stroke& stroke(std::vector<V3> pts, V3 n, float w, float life, Col c, float reveal = .12f);
	void ring(V3 p, V3 n, float r0, float r1, float w, float life, Col c, float a0 = 0, float a1 = kTau, float rise = 0);
	void puffs(V3 p, V3 v, int n, float spread, float size, float life, Col c, float wind = .5f);
	void drops(V3 p, V3 v, int n, float spread, float size = .025f);
	void chips(V3 p, int n, float up, Col c);
	void sparks(V3 p, V3 v, int n, float spread, float life, Col c, float size = .03f);
	void updateRoof(const Game& g, V3 cam);
};

struct AETHERIACORE_API CamRig {
	float yaw = 0, pitch = -.08f, zoom = .2f; CamState out; bool hideLocal = false; float buildK = 0, eyeK = 0; V3 focus; bool telescope = false;
	void reset(const Mover& m) { yaw = m.yaw; pitch = -.1f; started = false; }
	void recenter() { centerT = .45f; } // Blick wieder in Laufrichtung der Figur
	void tick(float dt, const Game& g, int pl, const CamInput& in, const Options& o);
	void bump(float k) { shake.v += k; roll.v += k * .6f; }
	V3 aimDir() const { return rot(qYaw(yaw) * qPitch(pitch), {1, 0, 0}); }
private:
	bool started = false, mit = false, filmWar = false; V3 pivot, vLag, mitP; float mitY = 0; /* bewegtes Land: so weit war die Figur zuletzt mitgefahren */ float frageK = 0, dist = 3.2f, side = 1, sideT = 1, idle = 9, fov = 78, flipT = 0; Spring shake, roll, fovK; bool wasTele = false, talkZug = false; int wasEye = 0, talkMit = -1; V3 eyePos; V3 introDir; float diveK = 0, chuteK = 0, rideK = 0 /* im Sattel des Greifs */, flugK = 0, titleT = 0, bossK = 0, armK = 0, duelK = 0 /* Zweikampf: weiter neben der Figur */, talkK = 0, talkDreh = 0, lockK = 0, lockTilt = 0, centerT = 0;
};

// Bewegliches Einzelteil mit eigener Geometrie (Gondel, Windrad)
constexpr int kPStep = 28, kPGrove = kPStep + 5, kPHex = kPGrove + 3 /* Pfeiler in vier Bauarten */, kPHalo = kPHex + 4 /* drei Ringe */, kPShard = kPHalo + 3 /* 19 Bruchstuecke des Sonnenrads */, kPSlab = kPShard + kShards, kPArm = kPSlab + 1 /* drei Reifen */, kPWaffe = kPArm + 3 /* Waffen ohne das Schwert */, kPWaffenlicht = kPWaffe + int(Arm::Count) - 1 /* Arten mal sechs Seltenheiten */; // erstes Einzelteil der fuenf Trittsteine im Bergsee, siehe PartId in Show.cpp; danach Spiegelgabel, Spiegelscheibe, Bluete
struct Part { const char* id; Geo geo; std::vector<Xf> at; uint32_t rev = 0; }; // rev steigt, wenn geo neu gebaut wurde

struct HeroStudio;
struct AETHERIACORE_API Show {
	Lichterzug zug;                     // Hochlaub: die Welle der Lichter
	const HeroStudio* studio = nullptr; // Baukasten offen: HeroScene.cpp zeigt die Helden, die eigene Figur tritt zur Seite
	std::vector<Figure> pl, np; std::vector<uint8_t> npVisible; Vfx fx; CamRig cam;
	std::vector<Xf> dynX; std::vector<uint8_t> dynOn;          // Lage und Sichtbarkeit von world.dyn
	float ringLift() const { return kranzT; }  // Segelkranz: 0 Ruhe .. 1 jemand steigt auf
	void closeUp(const Game& g, int local, V3 eye) { cam.out.p = eye; watch(g, local, 0); } // Bilder: Feinheit der Tiere wie aus dieser Naehe
	Ghost ghost; std::vector<Part> parts; Geo canal, night;                 // canal: Wasser in der Rinne; night: Nachtwesen und Beute. Beide in Weltkoordinaten, je Bild neu
	std::vector<Cue> cues; std::vector<LoopVoice> loops; double now = 0; // cues: nur dieses Bild; loops: feste Reihenfolge; now: Musikuhr
	float muffle = 0, shelter = 0, daylight = 1, exposure = 1, under = 0; float roomK = -1, roomS = 0, duck = 0, talk = 0; bool chat = false; /* Gehoer: ertasteter Raum (Hall, Groesse; -1 noch nicht), Musik weicht, jemand spricht; chat: ein Gespraech steht offen, setzt der Aufrufer vor jedem tick */ V3 sight; float sightR = 0; /* Sichtschneise im Laub, siehe AeSight */ std::vector<Light> lights; // kurzlebige Lichter (Kraefte, Falter)
	void note(Cue c) { put(std::move(c)); } // geplanter Ton eines StageActor
	Stage stg; std::vector<std::unique_ptr<StageActor>> actors; void stageTick(const Game& g, int local, float dt, const Options& o); // neue Systeme, siehe Stage.h
	bool titled = false; /* Titelbild: keine eigene Figur */ float lee(bool player, size_t i) const { const auto& v = player ? shP : shN; return i < v.size() ? v[i] : 0.f; } /* Windschutz einer Figur 0..1 */ bool staged = false; Handed handed;                        // staged: Tiere und die zwei ersten Hueter gehen als Koerper mit Knochen auf die Buehne statt nach night (nur der neue Zeichner im Browser)
	void init(Game& g);
	void lotParts(const Game& g); // Grundstuecke in der Naehe
	int drachenAb = -1; void drachenBau(); void drachen(const Game& g); // die Papierdrachen ueber Siebenwimpel (Errands/Drachen.cpp)
	void tick(Game& g, int local, float dt, const CamInput& in, const Options& o); // liest g.events und Mover-Ereignisse, leert sie nicht
	bool geoVisible(const Game& g, const std::string& id) const; // je Bild: auch was gerade in einer anderen Welt liegt, bleibt unsichtbar
private:
	std::vector<int> landAt; int landPart = 0; /* Netze der Grundstuecke: gebaute Stufe samt eigenen Bauten je Los, -9 keines; erstes Einzelteil */
	void turmKlang(const GameEvent& e), rissKlang(const GameEvent& e); // TurmFx.cpp, RissFx.cpp
	void grubeKlang(const GameEvent& e); // GrubeGeo.cpp
	GreifSicht greifS; GreifKoerper greifK; BodyCall greifB; V3 greifBlick; bool greifDa = false; float greifTakt = 0, greifRuhe = 6; void greifen(const Game& g, float dt); void greifZeigen(const Game& g); void greifKlang(const Game& g, const GameEvent& e); // Sonnengreif: Haltung vor den Figuren (der Reiter sitzt darauf), Gestalt in watch
	std::vector<FaunaView> fauna; void wild(const Game& g, float dt); // Tiere: geglaettete Haltung, Gestalt nach night
	struct KidKite { float up = 0; Xf x; V3 hand; } kites[2]; void wave(const Game& g, V3 p, float amp);
	float skyT = 1e3f; int skyRoute = -1; void sky(const Game& g, int local, float dt);
	float haloA[3] = {}, haloV = .05f; void hall(const Game& g, float dt); // Nyxars Halle: Pfeiler und Ringe
	void wheel(const Game& g, float dt); float armA[3] = {.3f, 1.9f, 4.f}, armV = .02f; NyxView nyx; void lord(const Game& g, int local, float dt); AurView aur; void sunLord(const Game& g, int local, float dt); bool aurTune(const Game& g); void aurSound(const Game& g, float dt); float aurF = 0, aurFlash = 9, aurHurt = 0; int aurSeq = -1; AurSt aurSt = AurSt::Sleep; bool bossTune(const Game& g, float dt); float bossNear = 0; int bossBeat = 0; double bossT = 0; void nyxSound(const Game& g, float dt); float nyxF = 0, nyxHurt = 0, nyxFlash = 9; int nyxSeq = -1; NyxSt nyxSt = NyxSt(0); V3 nyxTip; float nyxSpeed = 0;
	void note(const char* id, float vol, float half, double at) { put({id, cam.out.p, vol * 1.55f, std::pow(2.f, half / 12.f), true, at}); }
	float errandT = 0; int errandN = 0; void errand(const Game& g, float dt); std::vector<Figure> echo; std::vector<Mover> echoM; int echoOf = -1; float echoT = 0; void tale(const Game& g, float dt);
	float taleT = 1e3f, riseT = 1e3f; void story(const Game& g, int local, float dt); // Auftakt: Klang im Takt, Steine heben sich, Schnur des Drachens
	float groveT = 1e3f, bloomKey = -1; bool mirrorSet = false; void grove(const Game& g, int local, float dt); // Lichtbaum: Spiegel, Bluete, fliegende Blaetter, Klang
	std::string ghostKey; void ghosts(const Game& g); void toss(const Game& g, int local, float dt);
	float lum[8] = {1, 1, 1, 1, 1, 1, 1, 1}, shadeT = 1; bool first = true; void expose(const Game& g, float dt);
	std::vector<int> kind; std::vector<float> shP, shN; int turn = 0; float noteT = 0, birdT = 3, stepMute = 0; int beat = 0; uint32_t mus = 7; double lastBell = -1;
	float slabT = 0, bridgeT = 0, bridgeV = 0, bridgeKey = -9, gateT = 0, liftT = 0; bool aditSet = false; void adit(const Game& g, float dt); // Saeumerstollen
	static constexpr float kHeld = 1.15f; float heldT = 99, chimeT = 2; int heldBy = -1; V3 heldFrom, kiteUp{0, 0, 1}, swing, swingV, parcelV, parcelAt, homeV; Xf homeX; void parcel(const Game& g, float dt); // Frachtpaket
	static constexpr float kPotTime = 5.f; float wheelA = 0, wheelV = 0, potT = 0, turnCycle = 0, kilnDoor = 1; bool turning = false; void tools(const Game& g); // Toepferscheibe, Ton darauf, Setztuer des Ofens
	static constexpr float kRopeTime = 6.f; float ropeU = .58f, ropeA = 0, ropeV = 0, ropeKey = -9, ropeRun = 0, ropeRest = 0; bool cranking = false; void ropeWalk(const Game& g, float dt); // Seilerbahn: Anteil, Drehwinkel, Tempo
	float kranzT = 0; void sailRing(const Game& g, float dt); // Segelkranz: Anstellung der Segel
	void dyns(const Game& g); void water(const Game& g); void watch(const Game& g, int local, float dt); /* Nachtwache: Klingen, Wesen, Beute, Klaenge */ void sounds(const Game& g, int local, float dt); void music(const Game& g, float dt);
	void cue(std::string id, V3 p, float vol = 1, float pitch = 1, bool flat2d = false) { put({std::move(id), p, vol, pitch, flat2d}); }
	void put(Cue c); void hark(const Game& g, float dt); // Hear.cpp: voller Schritt verdraengt den leisesten Klang, nie Musik; Waende, Raum, Absenken
	std::array<float, kLoopSlots> wallOf{}, wallT{}; std::array<uint8_t, kLoopSlots> wallOn{}; float freeWay[9] = {}, boomK = 0, talkT = 0; int feltN = 0; unsigned loopN = 0; std::map<std::string, int> spoke; // Waende vor den Dauerklaengen, freie Wege ringsum, zuletzt gewaehlte Fassung je Klang
	FigureInput input(const Game& g, const Mover& m, float shelt) const;
};

} // namespace aether
