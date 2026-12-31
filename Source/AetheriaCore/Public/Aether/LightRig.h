// Licht je Bild: sammelt die Lampen von Welt und Buehne, laesst sie einzeln flackern, sperrt Innenlicht ein, legt Fensterschein nach draussen und ordnet alles ins Raster.
// Die Listen gehen unveraendert in Texturen (Web/bild/lampen.js), gelesen werden sie in Web/bild/glsl/lampen.glsl.
#pragma once
#include "Aether/Ambient.h"
#include "Aether/Cluster.h"
#include "Aether/Glints.h"
#include "Aether/Rooms.h"

namespace aether {
struct Game; struct Show; struct Options; struct GlowLight;

struct LightHead { // 16 vec4, Reihenfolge wie uLampenKopf in lampen.glsl
	V3 eye; float lamps = 0; V3 fw; float rooms = 0; V3 rt; float nearest = 1.5f; V3 up; float zk = 0; // Blickachsen, rt und up schon durch den Oeffnungswinkel geteilt
	V3 gridMid; float gridOn = 0; V3 gridHalf; float cell = 8;                                            // Streulicht: Fenster um das Auge
	float haze = 0 /* Dichte der Lichthoefe je m */, night = 0, rain = 0, time = 0, floorZ = 0, pad[3] = {0, 0, 0};
	float open[6][4] = {}; float spare[2][4] = {}; // Streulicht im Freien +X -X +Y -Y +Z -Z
};
static_assert(sizeof(LightHead) == 256);

struct AETHERIACORE_API LightRig {
	LightHead head; std::vector<LampTex> lamp; std::vector<RoomTex> roomTex; Cluster grid; Rooms rooms; Ambient ambient; Glints glints; bool grain = true; /* Flackern; aus bei reduzierter Bewegung */
	void build(const Game& g, const Show& s, const ClusterView& v, const std::vector<GlowLight>& extra /* nur dieses Bild */, float dt, bool cut); // cut: Kamera gesprungen
	void reset() { *this = LightRig{}; }
	double ms = 0; // Rechenzeit des letzten Aufrufs, nur fuer Messungen gefuellt
private:
	struct Cand { LampTex t; V3 world; float v = 0; int site = -1; bool frei = false; /* Effekt oder Filmlicht: kein Licht des Ortes */ }; std::vector<Cand> cand; std::vector<uint32_t> order; std::vector<Cluster::Ball> balls, rballs; struct Echo { LampTex t; float k = 1; bool seen = false; }; std::vector<Echo> echo; std::vector<V3> glow; double clock = 0; float nightNow = 0; bool started = false; int beat = 0;
};
AETHERIACORE_API float lampFlicker(V3 p, V3 c, double t); // um 1: Flammen zittern, Kristalle atmen, jede Lampe fuer sich
AETHERIACORE_API float lampOn(V3 p, float night);         // Laternen gehen in der Daemmerung einzeln an
} // namespace aether
