// Werkzeugkasten fuer Effekte. Ein Effekt ist gewoehnlicher Code: jetzt etwas zeigen, mit after() staffeln, was folgt.
//   fx.flare(p, 2.2f, .16f, pal.hot); fx.after(.05f, [=](FxKit& f) { f.ring(p, kUp, .4f, 6, .5f, .45f, pal.main); f.slabs(p, 14, 1.8f, 5); });
#pragma once
#include "Aether/Stage.h"

namespace aether {
struct Pal { Col main, hot /* heller Kern */, cold /* Rand, Gegenfarbe */, dark /* Rauch, Schatten */; };
struct Burst { // Vorlage fuer viele Teilchen
	Mote look = Mote::Soft; int pack = 0, mote = -1 /* eigenes Bild des Satzes statt look */; Col c0, c1; float glow = 1, size = .06f, sizeVar = .5f, grow = .2f, life = .7f, lifeVar = .4f, v0 = 2, v1 = 6, cone = kPi /* Oeffnung um die Richtung */, drag = 2, grav = 0, spin = 0, stretch = 0, wind = .3f, curl = 0, orbit = 0, radius = 0 /* Streuung am Anfang */, floor = -1e9f; uint8_t flags = 0;
};
struct AETHERIACORE_API FxKit {
	Stage& st; const Game* g = nullptr; Rng rng{77}; float density = 1 /* Einstellung Effekte */, light = 1; bool reduced = false; int pack = 0 /* Satz fuer eigene Zeichnungen */; std::function<void(const char*, V3, float, float)> sound; // Klang ueber Show
	explicit FxKit(Stage& s) : st(s) {}
	// Zeit
	void after(float s, std::function<void(FxKit&)> f) { st.later.push_back({s, [l = light, f = std::move(f)](FxKit& k) { const float vor = k.light; k.light = l; f(k); k.light = vor; }}); } // laeuft mit der Leuchtstaerke, in der es angemeldet wurde
	void run(float dt);                                                   // faellige Schritte ausfuehren
	bool every(float& acc, float rate, float dt) { acc += rate * dt; if (acc < 1) return false; acc = std::min(acc - 1.f, 16.f); return true; }
	// Teilchen. Zahl richtet sich nach density; core = true faellt nie weg
	void spark(Spark q); void burst(V3 p, V3 dir, int n, const Burst& b, bool core = false);
	void pull(V3 to, float r, int n, float life, const Burst& b);         // sammelt sich von einer Kugelschale zum Punkt: Ansage
	void ringBurst(V3 p, V3 n, float r, int count, const Burst& b);       // aus einem Kreis nach aussen
	// Formen
	Shape& shape(Form f, int look, int packId, V3 p, float s0, float s1, float life, Col c0, Col c1, float glow = 1); // roh, liefert die Form zum Nachstellen
	Shape& own(Form f, int look, V3 p, float s0, float s1, float life, Col c0, Col c1, float glow = 1) { return shape(f, look, pack, p, s0, s1, life, c0, c1, glow); } // Zeichnung aus dem eigenen Satz
	Shape& hold(Form f, int look, int packId, V3 p, float s, float age01, Col c, float glow = 1); // nur dieses Bild, age01 0..1
	// Alle liefern die Form zum Nachstellen: f.beam(a, b, .3f, .6f, c).arg[0] = .1f (Spitze erreicht b nach einem Zehntel), f.arc(...).ease = 0 (gleichmaessig)
	void flare(V3 p, float size, float life, Col c, float glow = 3); Shape& ring(V3 p, V3 n, float r0, float r1, float w, float life, Col c, float glow = 1.6f, Paint k = Paint::RingInk); Shape& wall(V3 p, float r0, float r1, float h, float life, Col c, float glow = 1.2f);
	Shape& beam(V3 a, V3 b, float w, float life, Col c, float glow = 3, Paint k = Paint::BeamHot); void column(V3 p, float h, float w, float life, Col c, float glow = 2); Shape& arc(V3 p, V3 n, V3 mid, float half, float r0, float r1, float w, float life, Col c, float glow = 2, Paint k = Paint::Slash);
	void bolt(V3 a, V3 b, float w, float life, Col c, int branches = 3, float rough = .16f); Shape& dome(V3 p, float r0, float r1, float life, Col c, float glow = 1, Paint k = Paint::Shield); void warp(V3 p, float r0, float r1, float life, float power = 1);
	Shape& decal(V3 p, float r, float life, Col c, Col rim, Paint k = Paint::Scorch, float yaw = 0, float glow = 1); void cracks(V3 p, float r, float life, Col hot, float yaw = 0); void slabs(V3 p, int n, float r, float up, Col c = hex(0x6b6257)); void shards(V3 p, V3 dir, int n, float v, float size, Col c, float glow = .3f);
	void smoke(V3 p, int n, float r, float up, float size, float life, Col c); void dust(V3 p, float r, int n, Col c = hex(0xb9a88a)); // Staubkranz am Boden
	void trail(const std::vector<StripV>& v, Col c, float glow, Paint k = Paint::Slash); void ghost(uint32_t body, float life, Col c, float glow = 1);
	// Licht, Wucht, Klang
	void lamp(V3 p, Col c, float radius, float power, float prio = 2);    // nur dieses Bild
	void blink(V3 p, Col c, float radius, float power, float life);      // klingt von selbst aus
	void push(V3 p, float reach, float power = 1); void kick(float trauma, V3 dir = {}, float fov = 0); void stop(float s); void flash(Col c, float k); void play(const char* id, V3 p, float vol = 1, float pitch = 1) { if (sound) sound(id, p, vol, pitch); }
	float ground(V3 p) const;                                             // Boden unter p, sonst p.z
	V3 onGround(V3 p, float lift = .03f) const { p.z = ground(p) + lift; return p; }
	// Feste Koerper aus einem Stoff: beleuchtet, mit Schatten, fallen auf den Boden. glow > 0: Kanten und Adern gluehen in hot
	enum Stuff { Rock, Ice, Wood, Iron, Crystal, Bone, Cinder /* Glutstein */, Root };
	void spikes(V3 p, V3 dir, int n, float len, float r, float life, Col c, int stuff, Col hot = {1, 1, 1, 1}, float glow = 0); // Dornen, Eiszacken, Knochen: schiessen im Umkreis r aus dem Boden, stehen life Sekunden, ziehen sich zurueck
	void debris(V3 p, V3 dir, int n, float v, float size, Col c, int stuff, Col hot = {1, 1, 1, 1}, float glow = 0);             // Splitter wie shards, aber mit Stoff und Aufprall
	void plates(V3 p, int n, float r, float up, Col c, int stuff, Col hot = {1, 1, 1, 1}, float glow = 0);                       // Schollen wie slabs, mit Stoff
	void band(const std::vector<V3>& mid, float w, Col head, Col tail, float glow, Paint k = Paint::Slash, int packId = 0, uint32_t flags = 0); // Schweif, Peitsche, Faden: Mittellinie alt -> neu, dreht sich zur Kamera
	void rays(V3 p, float r, float life, Col c, float glow = 1.4f);         // Strahlenkranz zur Kamera
};
// Klingenspur fuer alles, was sich bewegt: je Bild den Querschnitt melden (Griff a, Spitze b), draw zeichnet das Band der letzten span Sekunden
struct AETHERIACORE_API FxTrail {
	struct Cut { V3 a, b; double t; }; std::vector<Cut> cuts; float span = .14f;
	void add(V3 a, V3 b, double now); void draw(FxKit& f, Col head, Col tail, float glow = 2.4f, Paint k = Paint::Slash, int packId = 0); void clear() { cuts.clear(); }
};
} // namespace aether
