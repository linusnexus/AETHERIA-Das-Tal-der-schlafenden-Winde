// Darstellung: verbindet Spielzustand mit Figuren, Maschinen, Effekten, Kamera, Licht und Klangereignissen. Aendert keine Spielregeln.
#pragma once
#include "Aether/Figure.h"
#include "Aether/Options.h"

namespace aether {

struct CamState { V3 p; Quat q; float fov = 78; };   // +X der Drehung zeigt nach vorn
struct CamInput { float yaw = 0, pitch = 0, zoom = 0; V2 pan; bool build = false, telescope = false; };
struct Cue { std::string id; V3 p; float vol = 1, pitch = 1; bool flat = false; };         // einmaliger Klang
struct LoopVoice { const char* id; V3 p; float vol = 0, pitch = 1, muffle = 0; bool flat = false; };

enum class Fx : uint8_t { Puff, Stroke, Drop, Ring, Leaf, Streak, Wing, Ice, Band, Ink, Halo, Count };
struct Particle { V3 p, v; float age = 0, life = 1, size = .1f, grow = 0, drag = 1, grav = 0, rot = 0, spin = 0, wind = 0; Col c; Fx k = Fx::Puff; float stretch = 0, floor = -1e9f; uint8_t seed = 0; };
struct Stroke { std::vector<V3> pts; V3 n; float w = .1f, age = 0, life = .5f, reveal = .1f, tear = 1; Col c; Fx k = Fx::Stroke; bool face = false; V3 drift; float grow = 0; uint8_t seed = 0; };

struct AETHERIACORE_API Vfx {
	std::vector<Particle> ps; std::vector<Stroke> st; Rng rng{77}; float density = 1; float glow = 1; bool reduced = false;
	void init(const World& w);
	void effect(const Game& g, const GameEvent& e);
	void move(const Game& g, const Figure& f, const Mover& m, const MoveEvent& e);
	void figure(const Game& g, const Figure& f, const Mover& m, const CastState* c, float dt, float& wetT);
	void ambient(const Game& g, V3 cam, V3 fwd, float dt);
	void tick(const Game& g, float dt);
	void build(const Game& g, const std::vector<Figure>& pl, const CamState& cam, Geo& out) const; // relativ zu out-Ursprung = origin
	V3 origin; std::vector<Light> lights;
	float roofAt(float x, float y) const;
private:
	V3 fallBase; std::vector<V3> smoke; struct Cell { int x = 1 << 30, y = 0; float z = -1e9f; }; std::vector<Cell> roof; float acc[12] = {}; int scan = 0; double echoT = -1; std::vector<V3> trail; mutable Geo rootGeo; mutable float rootKey = -1;
	Particle& add(Fx k, V3 p, V3 v, float life, float size, Col c);
	void ring(V3 p, V3 n, float r0, float r1, float w, float life, Col c, float tear = 1, float a0 = 0, float a1 = kTau, Fx k = Fx::Ring);
	void puffs(V3 p, V3 v, int n, float spread, float size, float life, Col c, float wind = .5f);
	void drops(V3 p, V3 v, int n, float spread, float size = .025f);
	void updateRoof(const Game& g, V3 cam);
};

struct AETHERIACORE_API CamRig {
	float yaw = 0, pitch = -.08f, zoom = .2f; CamState out; bool hideLocal = false; float buildK = 0; V3 focus; bool telescope = false;
	void reset(const Mover& m) { yaw = m.yaw; pitch = -.1f; started = false; }
	void tick(float dt, const Game& g, int pl, const CamInput& in, const Options& o);
	void bump(float k) { shake.v += k; roll.v += k * .6f; }
	V3 aimDir() const { return rot(qYaw(yaw) * qPitch(pitch), {1, 0, 0}); }
private:
	bool started = false; V3 pivot, vLag; float dist = 3.2f, side = 1, sideT = 1, idle = 9, fov = 78, flipT = 0, teleYaw = 0, telePitch = 0, z = 0; Spring shake, roll, fovK; bool wasTele = false; float introK = 0;
};

struct AETHERIACORE_API Show {
	std::vector<Figure> pl, np; Vfx fx; CamRig cam; std::vector<Xf> dynX; std::vector<uint8_t> dynOn; std::vector<Cue> cues; std::vector<LoopVoice> loops; Geo canal, gondola; float muffle = 0, shelter = 0; std::vector<uint8_t> npVisible;
	void init(Game& g);
	void tick(Game& g, int local, float dt, const CamInput& in, const Options& o); // liest g.events, loescht sie nicht
	Xf gondolaX(const Game& g, int i) const { return g.gondolaPose(i); }
private:
	std::vector<int> kind; std::vector<float> wet, sheltP, sheltN; int sh = 0; float noteT = 0; int note = 0, bar = 0; float ambT = 0;
	void dyns(const Game& g); void sounds(const Game& g, int local, float dt, const Options& o); FigureInput input(const Game& g, const Mover& m, float shelt) const;
	void music(const Game& g, float dt);
};

} // namespace aether
