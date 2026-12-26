// Tiere mit eigenem Tag: schlafen, aesen, spielen, jagen, warnen, fliehen. Sie leben auch, wenn niemand hinsieht.
// Das Verhalten steht in Fauna.cpp, die Gestalt in FaunaGeo.cpp.
#pragma once
#include "Aether/Realm.h"
#include <functional>
#include <vector>

namespace aether {
struct World; struct Geo; struct Kit; struct BodyCall;

enum class Kin : uint8_t { Chamois, Marmot, Fox, Eagle, Hare, Aurora, Stalker, Count };
enum class Mood : uint8_t { Sleep, Rest, Graze, Drink, Roam, Play, Alert, Call, Flee, Hide, Listen, Stalk, Chase, Pounce, Eat, Threat, Recoil /* weicht nach dem Sprung zurueck */, Lead, Soar, Perch, Count };
AETHERIACORE_API const char* moodName(Mood m); // fuer das Naturbuch, etwa «schlaeft»

struct KinDef {
	const char* key; const char* name; const char* note; Realm realm; float h /* Widerrist */, r, walk, run, turn /* rad/s */, sight, shy /* so nah laesst es ein gehendes Kind heran */, minN /* steilster Boden */, step, leap /* Hoehe */, reach /* Weite des Sprungs */;
	float wake, sleep; /* Stunden; wake > sleep: nachts wach */ float roam; /* Umkreis der Heimat */ float hunger; /* je Stunde */ Kin prey; /* Count: jagt nicht */ Mood watch[3]; /* was es im Naturbuch zu beobachten gibt */
};
AETHERIACORE_API const KinDef& kinDef(Kin k);

struct Beast {
	uint8_t id = 0, herd = 0; Kin kin = Kin::Chamois; Mood mood = Mood::Rest; float scale = 1; bool young = false, away = false /* bis zum naechsten Morgen fort */, ground = true;
	V3 p, v, goal, home; float yaw = 0, want = 0; /* gewollte Richtung */ float t = 0, len = 4; /* Sekunden in dieser Stimmung, Dauer */ float food = .6f, scare = 0, gait = 0, speed = 0, turn = 0; V3 from; /* woher die Angst kommt */ int prey = -1, mate = -1;
	float steerT = 0, hop = -1, hopL = 1, hopH = 0; V3 hopA, hopB; /* Sprung: 0..1 */ float think = 0, stuck = 0, lag = 0, phase = 0, warn = 0; /* verzoegerter Schreck nach einem Warnruf */ int stage = 0; float hp = 6, hurt = 9; bool bit = false; float floor = -1e9f; /* Boden im letzten Bild: daran erkennt es Kanten */ std::vector<V3> trail; /* eigene Spur von daheim bis hier, nur beim Gastgeber */
	V3 np, nv; float nyaw = 0, heard = 0; // Gast: letzte Meldung
	V3 eye() const { return p + V3{0, 0, kinDef(kin).h * scale * 1.15f}; } bool hidden() const { return away || (mood == Mood::Hide && t > .9f && hop < 0); } bool airborne() const { return kin == Kin::Eagle && mood != Mood::Perch; }
};

// ------------------------------------------------------------------ Orte
AETHERIACORE_API const std::vector<V3>& marmotHoles(); constexpr int kHoles = 4; // Baue der Murmeltiere auf dem Hochplateau, Hoehe kommt vom Gelaende
bool faunaSite(float x, float y, float m); void buildFauna(World& w);                               // Baue, Horst, Fuchsbau
AETHERIACORE_API const std::vector<V3>& foxTrail();      // Verstecke, zu denen der Nordlichtfuchs fuehrt

// ------------------------------------------------------------------ Gestalt
struct FaunaView { // geglaettete Haltung, je Tier eine; fuehrt Show
	uint8_t id = 0; float lie = 0, sit = 0, graze = 0, alert = 0, crouch = 0, call = 0, up = 0 /* Maennchen machen */, curl = 0, bristle = 0, fold = 0, run = 0, speed = 0, turn = 0, pitch = 0, roll = 0, yaw = 0, flap = 0, look = 0, beat = 0; V3 at, hop; float seen = 0; bool fresh = true;
	AETHERIACORE_API void step(const Beast& b, float dt);
};
using GroundFn = std::function<float(float x, float y, float z)>; // Boden unter einem Fuss
AETHERIACORE_API void growBeasts(); // Koerper aller Arten im Voraus bauen (rund eine Sekunde), sonst geschieht es beim ersten Anblick
AETHERIACORE_API void beastShape(const Beast& b, const FaunaView& w, float time, V3 look, const GroundFn& ground, float far, Geo& out);
AETHERIACORE_API bool beastBody(const Beast& b, const FaunaView& w, float time, V3 look, const GroundFn& ground, BodyCall& out); // dasselbe Tier als Netz mit Knochen fuer die Buehne
} // namespace aether
