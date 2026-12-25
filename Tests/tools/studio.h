// Studio: eine leere Buehne ohne Weltbau, auf der das echte Spiel laeuft (Game::tick, Show::tick, Stage, Frame). Eine Szene sagt, was geschieht;
// zu jedem verlangten Zeitpunkt entsteht eine Datei, die derselbe Zeichner liest wie im Spiel. Anleitung mit Beispielen: Docs/Studio.md
//   SCENE(ring, "Ein Ring am Boden") { s.view({5, -4, 3}, {0, 0, .3f}); s.play([&](StageCtx& c, float) { if (s.hit(.2f)) c.fx.ring(s.at({0, 0, .1f}), {0, 0, 1}, .4f, 3, .4f, .6f, hex(0xffd873)); }); }
#pragma once
#include "Aether/Frame.h"
#include "Aether/FxKit.h"
#include "Aether/Game.h"
#include <map>

namespace aether {
struct Studio;
struct StudioScene { const char* id; void (*run)(Studio&); const char* text; };
std::vector<StudioScene>& studioScenes();
struct StudioReg { StudioReg(const char* id, void (*run)(Studio&), const char* text) { studioScenes().push_back({id, run, text}); } };
#define SCENE(id, text) static void studio_##id(aether::Studio&); static const aether::StudioReg studioReg_##id(#id, studio_##id, text); static void studio_##id([[maybe_unused]] aether::Studio& s)

// Was auf der Befehlszeile steht, geht der Szene vor
struct StudioOrder {
	std::string scene, dir; std::vector<float> times; bool hasEye = false, hasTo = false; V3 eye, to; int w = 1280, h = 720, round = 1; std::map<std::string, float> arg;
	std::string parse(int argc, const char* const* argv); // <szene> <ordner> [Zeiten: 0.2,0.5 oder von:bis:schritt] [kamera x,y,z] [blick x,y,z] [name=wert ...]; liefert den Fehler, leer: in Ordnung
};
enum class Floor : uint8_t { Stone, Meadow, Gravel, Snow, Rock, Marble, Planks, None };

// Alle Orte, die das Studio bekommt, zaehlen in Metern ab der Mitte der Buehne: x vorn, y rechts, z hoch, Boden bei z = 0. Fuer Aufrufe des Kerns macht at() daraus einen Ort der Welt.
struct Studio {
	Game g; Show s; Options o; CamInput ci; MoveInput in; // das Spiel selbst. Eine Szene darf alles daran lesen und stellen
	V3 mid{0, 0, 60}; float t = 0; int step = 0; static constexpr float dt = 1.f / 60.f; // t: Sekunden seit play
	bool press = false, held = false, wave = false, cast = false;                        // Eingaben des Helden, press und wave gelten einen Schritt
	float reach = 90;                                                                    // so weit um die Mitte kommt etwas ins Bild
	StudioOrder order; std::vector<std::string> files; std::string fault;

	explicit Studio(const StudioOrder& q);
	V3 at(V3 p) const { return mid + p; }
	float arg(const char* name, float normal) const { const auto i = order.arg.find(name); return i == order.arg.end() ? normal : i->second; } // name=wert von der Befehlszeile, fuer eigene Schalter der Szene

	// Buehne. Zuerst place oder land, dann Boden und Aufbauten
	void place(V3 world) { bare(world); }                  // Mitte an einen Ort der Welt legen, z. B. kCrown oder kThrone: Luft, Licht und feste Regeln gelten wie dort
	void realm(Realm r) { bare(r == Realm::Sky ? V3{0, 0, 330} : r == Realm::Deep ? V3{0, 0, -120} : V3{0, 0, 60}); }
	void floor(Floor f, float r = 1400);                   // ebener Boden ringsum
	void land(float x, float y, float r = 80);             // Gelaende des Tals um (x, y), ohne Haeuser und Pflanzen
	void world(float x, float y, float r = 70);            // die gebaute Welt mit Haeusern, Pflanzen und Wasser; der Bau dauert einige Sekunden. Gezeigt wird, was naeher als r liegt. z der Mitte ist der begehbare Boden
	void build(const std::function<void(Kit&)>& f);        // Arena, Kulisse, Probestuecke: sichtbar und fest
	void arena(void (*f)(World&));                         // eine Baufunktion des Kerns, z. B. buildCrown oder buildThrone: nur dieser Ort statt der ganzen Welt. Vorher place
	void light(float hour, float rain = 0, float cloud = .2f); // Uhrzeit und Wetter; stunde= und regen= gehen vor

	// Wer spielt
	Player& hero(V3 p = {}, float yaw = 0); void look(const Look& l) { s.pl[0] = Figure(l); }
	void sword(int level = 0);                             // Klinge der Nachtwache in der Hand
	Beast& beast(Kin k, V3 p, float yaw, Mood m, float since = 2); Mob& mob(MobKind k, V3 p, float yaw = kPi);
	template <class A> A& actor(std::unique_ptr<A> a) { A& r = *a; s.actors.push_back(std::move(a)); return r; } // Mitspieler der Buehne wie im Spiel (Hueter, Waffen, Gebiete)
	void drawn(const std::function<void(Geo&)>& f);        // Koerper als gewoehnliches Geo, je Bild neu gerechnet, in Weltkoordinaten

	// Kamera
	void view(V3 eye, V3 to, float fov = 50) { eyeAt = eye; lookAt = to; fovA = fov; game = false; }
	void orbit(V3 to, float dist, float yaw, float pitch, float fov = 40) { view(to + rot(qYaw(rad(yaw)) * qPitch(rad(pitch)), {dist, 0, 0}), to, fov); } // Grad: 0 schaut von vorn (+x), pitch hebt die Kamera
	void gameView() { game = true; }                       // die Kamera des Spiels hinter dem Helden

	// Ablauf
	using Fn = std::function<void(StageCtx&, float)>;
	void times(std::initializer_list<float> q) { if (order.times.empty()) want = q; } // Zeitpunkte, wenn auf der Befehlszeile keine stehen
	void settle(int n) { warm = n; }                       // Schritte vor t = 0 (Stoff, Haar, Belichtung kommen zur Ruhe)
	void play(Fn f = {});                                  // f laeuft in jedem Schritt auf der Buehne; am Ende sind die Dateien geschrieben
	bool hit(float x) const { return step == int(x / dt + .5f); } // wahr in dem einen Schritt, der auf x faellt
private:
	struct Past { int step = 0; FrameHead head; std::vector<Spark> sparks; std::vector<Shape> born; std::vector<PushWave> push; std::vector<BodyDraw> bodies; std::vector<BoneM> bones; std::vector<GhostDraw> ghosts; };
	std::vector<Past> past; std::vector<float> want{0}; V3 eyeAt{6, -5, 2.4f}, lookAt{0, 0, 1}; float fovA = 50, rainK = 0; bool game = false, fresh = true; int warm = 40; Fn fn; Frame frame; std::vector<std::pair<size_t, std::function<void(Geo&)>>> shapes; std::vector<Tri> tris; bool built = false; struct Bound { uint32_t rev = ~0u; const Geo* g = nullptr; V3 mid; float r = -1; }; std::vector<Bound> bounds; std::vector<GeoDraw> near_;
	void bare(V3 at); void solid(); void one(bool live); void aim(float turn = 0); void keep(); void shoot(int n, int view); void near(); size_t part(const char* id);
};
void studioPast(const std::vector<uint8_t>& file, std::vector<int>& steps); // Schritte der Vorgeschichte in einer Datei, fuer Tests
} // namespace aether
using namespace aether;
